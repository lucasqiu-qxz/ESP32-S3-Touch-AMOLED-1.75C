"""Compile the C++ models for Xtensa. Compare timer state changes to the original blocks."""
import json
import re
import struct
import subprocess
from recover import HERE, OUT, inspect, make_elf, make_viewer, tool, word

STATE = 0x3fcace28
SECONDS = 0x3fcace1c
# Exclude timer API calls and the surrounding critical sections.
BLOCKS = [(0x4202ca16, 0x4202ca5d), (0x4202cd01, 0x4202cd3e)]


def decode(start, end):
    code = subprocess.check_output(
        [tool("objdump"), "-D", "-b", "binary", "-m", "xtensa", "--no-show-raw-insn",
         "--adjust-vma=0x42000020", f"--start-address={start:#x}", f"--stop-address={end:#x}",
         OUT/"text.bin"], text=True)
    steps = {}
    for pc, op, args in re.findall(r"^([0-9a-f]+):\s+(\S+)\s+(.+)$", code, re.M):
        steps[int(pc, 16)] = (op.removesuffix(".n"), args.split(" (")[0].split(", "))
    return steps


def interpret(block, code, initial, durations, text):
    """Integer subset used by the two straight-line/forward-branch blocks only."""
    pc, end = block
    regs = {}
    memory = {STATE+i*4: v for i, v in enumerate(initial)}
    memory.update({SECONDS+i*4: v for i, v in enumerate(durations)})
    following = dict(zip(code, [*list(code)[1:], end]))
    while pc != end:
        op, args = code[pc]
        dst = args[0]
        next_pc = following[pc]
        if op == "l32r":
            regs[dst] = word(text, int(args[1],0)-0x42000020)
        elif op in ("l8ui","l32i","s8i","s32i"):
            addr = regs[args[1]] + int(args[2],0)
            old = memory[addr]
            if op == "l8ui":
                regs[dst] = old & 255
            elif op == "l32i":
                regs[dst] = old
            elif op == "s8i":
                memory[addr] = (old & ~255) | (regs[dst] & 255)
            else:
                memory[addr] = regs[dst]
        elif op in ("beqz","bnez","bgei","j"):
            take = (op == "j" or (op == "beqz" and not regs[dst]) or
                    (op == "bnez" and regs[dst]) or
                    (op == "bgei" and regs[dst] >= int(args[1],0)))
            if take:
                next_pc = int(args[-1],0)
                if not pc < next_pc <= end:
                    raise ValueError(f"Unexpected branch at {pc:#x}")
        elif op == "movi":
            regs[dst] = int(args[1],0)
        elif op in ("slli","addi","addx4","sub"):
            a = regs[args[1]]
            b = regs[args[2]] if args[2] in regs else int(args[2],0)
            regs[dst] = {"slli": lambda: a << b, "addi": lambda: a+b,
                         "addx4": lambda: 4*a+b, "sub": lambda: a-b}[op]() & 0xffffffff
        else:
            raise ValueError(f"Unsupported instruction at {pc:#x}: {op}")
        pc = next_pc
    return tuple(memory[STATE+i*4] for i in range(7))


def verify_elf(raw, segs):
    """Compare each payload at the corresponding virtual address in the ELF32 section table."""
    elf = (OUT/"factory-analysis.elf").read_bytes()
    if elf[:6] != b"\x7fELF\x01\x01" or struct.unpack_from("<H", elf, 18)[0] != 94:
        raise ValueError("Expected a little-endian Xtensa ELF32 file")
    table = word(elf, 32)
    stride, count = struct.unpack_from("<HH", elf, 46)
    mapped = {}
    for i in range(count):
        kind, flags, addr, pos, length = struct.unpack_from("<5I", elf, table+i*stride+4)
        if kind == 1 and flags & 2:  # SHT_PROGBITS, SHF_ALLOC
            mapped[addr] = elf[pos:pos+length]
    if len(mapped) != len(segs):
        raise ValueError("Wrong number of ELF segments")
    for addr, offset, length in segs:
        if mapped.get(addr) != raw[offset:offset+length]:
            raise ValueError(f"Missing or incorrect ELF payload at {addr:#x}")


def verify():
    raw, segs, report = inspect()
    if json.loads((HERE/"evidence.json").read_text(encoding="utf-8")) != json.loads(json.dumps(report)):
        raise ValueError("Stale evidence.json. Run recover.py again.")
    make_elf(raw, segs, report)
    verify_elf(raw, segs)
    print("Images, evidence and six ELF segment addresses and payloads OK")
    obj = OUT/"cases.o"
    subprocess.run([tool("g++"), "-std=c++17", "-Wall", "-Wextra", "-Werror", "-Os", "-c",
                    "-I", HERE/"src", HERE/"tests/cases.cpp", "-o", obj], check=True)
    if obj.read_bytes()[:6] != b"\x7fELF\x01\x01":
        raise ValueError("Expected a little-endian 32-bit ESP32-S3 object")
    print("Xtensa C++17 static assertions: boot, sensor and timer OK")
    matrix = OUT/"cases.bin"
    subprocess.run([tool("objcopy"), "-O", "binary", "-j", ".timer_cases", obj, matrix], check=True)
    cases = matrix.read_bytes()
    if len(cases) != 96*72:
        raise ValueError(f"Unexpected test matrix length: {len(cases)}")
    blocks = [decode(*b) for b in BLOCKS]
    text = (OUT/"text.bin").read_bytes()
    covered = set()
    starts = {}
    verified = []
    for i, case in enumerate(struct.iter_unpack("<18I", cases)):
        skip, seconds = case[0], case[1:4]
        before, after = case[4:11], case[11:18]
        key = (seconds, before[4], before[0], before[1])
        if starts.setdefault(key, before) != before:
            raise ValueError("Timeout and skip must start with identical fields")
        covered.add((*key, skip))
        expected = interpret(BLOCKS[skip], blocks[skip], before, seconds, text)
        if expected != after:
            raise ValueError(f"Case {i}: {before} -> {after}, original block gave {expected}")
        verified.append(dict(seconds=seconds, skip=skip, before=before, after=expected))
    expected_cases = {(durations, rounds, phase, run, skip)
                      for durations in (report["pomodoro"]["default_seconds"], (5, 61, 3600))
                      for rounds in range(4) for phase in range(3)
                      for run in range(2) for skip in range(2)}
    if covered != expected_cases:
        raise ValueError("Compiled cases do not cover all intended combinations")
    make_viewer(raw, segs, report, verified)
    print("96/96 timer transitions match the two original Xtensa blocks")


if __name__ == "__main__":
    verify()
