"""Read-only reconstruction for the specific 20261031 merged vendor image."""
import base64
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess

HERE = Path(__file__).resolve().parent
IMAGE = HERE.parents[1] / "firmware/ESP32-S3-Touch-AMOLED-1.75C_FactoryOnly_20261031.bin"
DIGEST = "775d5177b25eba91cb932868182a2fee5ded363b58fe4ded61231ac92783a816"
OUT = HERE / "build"
SYMBOLS = {
    0x42013E70: "register_button_test", 0x42015364: "register_crosshair",
    0x4201F780: "register_motion",
    0x42009AD8: "idf_main_task",
    0x4200B894: "nvs_init_inferred", 0x4200B93C: "nvs_erase_inferred",
    0x4201A5AC: "mount_spiffs", 0x4201C958: "motion_start_sensor",
    0x4201F998: "refresh_boot_loading", 0x4201FA00: "install_app_lambda",
    0x4201FB8C: "loading_timer", 0x4201FC18: "startup_failure",
    0x4201FE5C: "app_main", 0x42024F88: "scan_music_library",
    0x4202B6E8: "imu_accel_range", 0x4202B744: "imu_accel_odr",
    0x4202B79C: "imu_gyro_odr", 0x4202B7F4: "imu_init",
    0x4202B9A0: "imu_temperature", 0x4202B9E8: "imu_read",
    0x4202BC50: "imu_write_reg", 0x4202BEA4: "pomo_refresh",
    0x4202C358: "pomo_build_ui", 0x4202C8CC: "pomo_button",
    0x4202C9A8: "pomo_save", 0x4202CA08: "pomo_timeout",
    0x4202CA68: "pomo_init", 0x4202CB40: "pomo_snapshot",
    0x4202CBB0: "pomo_start", 0x4202CC30: "pomo_pause",
    0x4202CCA0: "pomo_reset", 0x4202CCE8: "pomo_skip",
    0x4202CD48: "pomo_select", 0x4202CD8C: "pomo_duration",
    0x4202CDA0: "pomo_set_duration", 0x4202DB00: "audio_fft_task",
    0x42030DF0: "ui_diagnostics", 0x42045664: "audio_start",
    0x4204C16C: "status_monitor", 0x42053064: "init_registry",
    0x42053820: "install_app", 0x42054B28: "add_theme",
    0x42054D38: "begin_phone", 0x4206B394: "start_display",
    0x4206B904: "refresh_first_frame",
}


def tool(name):
    exe = "xtensa-esp-elf-" + name
    path = shutil.which(exe)
    if path:
        return path
    directory = Path.home() / ".platformio/packages/toolchain-xtensa-esp-elf/bin"
    for suffix in ("", ".exe"):
        if (directory / (exe + suffix)).is_file():
            return directory / (exe + suffix)
    raise FileNotFoundError("Add the PlatformIO Xtensa toolchain to PATH: " + exe)


def configure_s3():
    # The generic Espressif toolchain may otherwise default to big-endian Xtensa.
    config = Path(tool("objdump")).resolve().parents[1] / "lib/xtensa_esp32s3.so"
    if config.is_file():
        os.environ["XTENSA_GNU_CONFIG"] = str(config)


def z(data):
    return data.split(b"\0", 1)[0].decode("utf-8")


def word(data, pos):
    return struct.unpack_from("<I", data, pos)[0]


def parse_image(data, start):
    if data[start] != 0xe9 or data[start + 23] != 1:
        raise ValueError("Expected an ESP image with appended digest")
    pos, checksum, segments = start + 24, 0xef, []
    for _ in range(data[start + 1]):
        addr, size = struct.unpack_from("<II", data, pos)
        pos += 8
        segments.append((addr, pos, size))
        for byte in data[pos:pos+size]:
            checksum ^= byte
        pos += size
    pos = (pos | 15) + 1
    if checksum != data[pos-1] or hashlib.sha256(data[start:pos]).digest() != data[pos:pos+32]:
        raise ValueError(f"Image checksum or digest mismatch at {start:#x}")
    return segments, pos + 32


def spiffs(partition):
    """This image uses 4096-byte blocks, 256-byte pages and 4 bytes of metadata."""
    indexes = {}
    for p in range(0, len(partition), 256):
        if p % 4096 == 0:  # object lookup page
            continue
        obj, span, flags = struct.unpack_from("<HHB", partition, p)
        if flags == 0xf8:
            indexes.setdefault(obj & 0x7fff, {})[span] = p
    files = []
    for oid, spans in sorted(indexes.items()):
        first = spans[0]
        name = z(partition[first+13:first+45])
        size = word(partition, first+8)
        content = bytearray()
        for i in range(len(spans)):
            # Bytes 0..48 of the first index page contain the file header.
            for j in range(49 if i == 0 else 8, 255, 2):
                page = struct.unpack_from("<H", partition, spans[i]+j)[0]
                if page == 0xffff:
                    break
                p = page * 256
                if struct.unpack_from("<HHB", partition, p) != (oid, len(content)//251, 0xfc):
                    raise ValueError(f"Wrong data page {page} for {name}")
                content.extend(partition[p+5:p+256])
        if not size <= len(content) < size + 251:
            raise ValueError(f"Wrong file length for {name}")
        files.append(dict(path=name, bytes=size, index=hex(first),
                          sha256=hashlib.sha256(content[:size]).hexdigest()))
    return files


def inspect():
    data = IMAGE.read_bytes()
    if hashlib.sha256(data).hexdigest() != DIGEST:
        raise ValueError("Wrong build. Do not apply these addresses to another firmware.")
    parse_image(data, 0)
    parts = {}
    for p in range(0x8000, 0x8c00, 32):
        magic, kind, sub, base, size, label, flags = struct.unpack_from("<HBBII16sI", data, p)
        if magic != 0x50aa:
            break
        parts[z(label)] = dict(offset=base, size=size, type=kind, subtype=sub)
    app = parts["factory"]["offset"]
    segments, end = parse_image(data, app)
    desc = data[app+32:app+288]
    if word(desc, 0) != 0xabcd5432:
        raise ValueError("Missing esp_app_desc")

    def read(va, n=4):
        for a, start, length in segments:
            if a <= va and va+n <= a+length:
                return data[start+va-a:start+va-a+n]
        raise ValueError(f"Not mapped: {va:#x}")

    def literal(pc, reg):
        inst = read(pc, 3)
        if inst[0] != reg*16+1:
            raise ValueError(f"Expected L32R into a{reg} at {pc:#x}")
        pool = ((pc+3) & ~3) + (int.from_bytes(inst[1:], "little") - 65536)*4
        return word(read(pool), 0)

    def call(pc):
        op = word(read(pc), 0) & 0xffffff
        if op & 63 != 0x25:
            raise ValueError(f"Expected CALL8 at {pc:#x}")
        return (pc & ~3) + 4 + ((op >> 6) - (0x40000 if op & 0x800000 else 0))*4

    def percent(pc):
        ins = read(pc, 3)
        if ins[:2] == b"\xc2\xa0":  # MOVI a12, small positive constant
            return ins[2]
        if ins[0] & 0x8f == 0x0c and ins[1] & 15 == 12:  # MOVI.N a12
            return (ins[0] & 0x70) | (ins[1] >> 4)
        raise ValueError(f"Expected progress in a12 at {pc:#x}")

    # Anchors were identified manually. Values are read from the instructions and pools.
    stages = []
    # Each row identifies the string load, percent immediate and refresh call.
    for pc, value_pc, dest in [
        (0x420206b9, 0x420206c4, 0x420206ca), (0x4202076c, 0x4202076f, 0x42020776),
        (0x420207c8, 0x420207cb, 0x420207d2), (0x4202081c, 0x4202081f, 0x42020826),
        (0x42020f54, 0x42020f57, 0x42020f5e), (0x420210d0, 0x420210d3, 0x420210da),
        (0x42021279, 0x4202127c, 0x42021283), (0x420212c5, 0x420212c8, 0x420212cf),
        (0x42021360, 0x42021363, 0x4202136b),
    ]:
        if call(dest) != 0x4201f998:
            raise ValueError(f"Wrong startup call at {dest:#x}")
        stages.append(dict(pc=hex(pc), message=z(read(literal(pc, 11), 64)), percent=percent(value_pc),
                           call=hex(dest)))
    apps = []
    for pc in [0x42021158, 0x42021194, 0x420211d0, 0x4202120c,
               0x42021248, 0x42021294, 0x420212e0, 0x4202131c]:
        if call(pc+10) != 0x4201fa00:
            raise ValueError(f"Wrong installation target at {pc:#x}")
        apps.append(dict(name=z(read(literal(pc, 12), 32)), get_app=hex(call(pc-6)),
                         call=hex(pc+10)))
    if call(0x4202111a) != 0x4201fa00:
        raise ValueError("Unexpected registry installation target")

    def three(addr):
        return struct.unpack("<3I", read(addr, 12))

    # The three startup table entries each take a name and a factory function.
    # Their registry container is also loaded by initAppFromRegistry.
    registered = []
    shared = literal(0x4205316b, 7)
    for init, ref in zip(three(0x3c537ec8), (0x42013d81, 0x42015275, 0x4201f691)):
        if literal(ref, 5) != shared:
            raise ValueError("Registry container mismatch")
        registered.append(dict(name=z(read(literal(init+3, 8), 32)), initializer=hex(init),
                               factory=hex(literal(init+6, 6)), container=hex(shared)))
    icons = []
    # The constructor passes name in a11 and lv_image_dsc_t* in a12.
    for name_pc, icon_pc in [(0x1291b,0x12920), (0x1419c,0x14199), (0x21afd,0x21afa),
                             (0x230cd,0x230ca), (0x2d692,0x2d68f), (0x2be0a,0x2be07),
                             (0x1c6d7,0x1c6da), (0x247a7,0x247aa), (0x3d3c5,0x3d3c2),
                             (0x31da7,0x31daa)]:
        name = z(read(literal(0x42000000 + name_pc, 11), 32))
        dsc = literal(0x42000000 + icon_pc, 12)
        magic, fmt, flags, w, h, stride, reserved, n, pixels = struct.unpack("<BBHHHHHII", read(dsc, 20))
        if (magic, fmt, flags, w, h, n) != (25, 16, 0, 112, 112, 50176) or stride not in (0, 448):
            raise ValueError(f"Cannot interpret icon {name}")
        icons.append(dict(name=name, ref=hex(0x42000000 + icon_pc), descriptor=hex(dsc),
                          pixels=hex(pixels), sha256=hashlib.sha256(read(pixels, n)).hexdigest()))
    model = parts["model"]["offset"]
    blocks = {}
    for i in range(word(data, model+36)):
        pos = model+40+i*40
        blocks[z(data[pos:pos+32])] = (word(data, pos+32), word(data, pos+36))
    rel, size = blocks["_MODEL_INFO_"]
    storage = parts["storage"]
    report = dict(
        image=IMAGE.name, sha256=DIGEST, partitions=parts,
        version=z(desc[16:48]), project=z(desc[48:80]), idf=z(desc[112:144]),
        compiled=z(desc[96:112])+" "+z(desc[80:96]), original_elf_digest=desc[144:176].hex(),
        app_bytes=end-app, entry=hex(word(data, app+4)), app_main=hex(call(0x42009b8b)),
        segments=[dict(address=hex(a), offset=hex(o), size=hex(n)) for a, o, n in segments],
        stages=stages, registry_exclusions=[z(read(literal(p, 11), 32)) for p in (0x420210e9, 0x420210ff)],
        registry_entries=registered, registry_install=hex(0x4202111a), explicit_apps=apps, icons=icons,
        pomodoro=dict(default_seconds=three(literal(0x4202ca8d, 9)), max_seconds=three(literal(0x4202cac3, 11)),
                      keys=[z(read(k, 16)) for k in three(literal(0x4202c9e5, 8))],
                      rgb=[f"#{color:06x}" for color in three(literal(0x4202beac, 9))],
                      save_delay_us=literal(0x4202ce2c, 12)),
        imu=dict(bus_hz=literal(0x4202b82a, 8), register_pairs=[hex(literal(pc, 8)) for pc in
                 (0x4202b8d0, 0x4202b910, 0x4202b93f)], gravity=struct.unpack("<f",struct.pack("<I",literal(0x4202ba9f,8)))[0]),
        sources=[m[0].decode() for m in re.finditer(rb'\./(?:components|main)/[a-zA-Z0-9_./-]+\.(?:cpp|c)(?=\x00)', data[app:app+0x11000])],
        model=z(data[model+4:model+36]), model_info=data[model+rel:model+rel+size].decode().strip(),
        files=spiffs(data[storage["offset"]:storage["offset"]+storage["size"]]),
        labels={hex(k): v for k,v in SYMBOLS.items()})
    return data, segments, report


def make_viewer(data, segments, report, verified_cases=None):
    OUT.mkdir(exist_ok=True)
    icons = []
    base, offset, size = segments[0]
    for icon in report["icons"]:
        rel = int(icon["pixels"], 16) - base
        if not 0 <= rel <= size - 50176:
            raise ValueError("Icon outside DROM")
        pixels = data[offset+rel:offset+rel+50176]
        icons.append(dict(icon, raw=base64.b64encode(pixels).decode("ascii")))
    model = dict(icons=icons, stages=report["stages"], apps=report["explicit_apps"],
                 registry=report["registry_entries"], registryInstall=report["registry_install"],
                 cases=verified_cases)
    template = (HERE/"viewer.html.in").read_text(encoding="utf-8")
    html = template.replace("__REPORT__", json.dumps(model).replace("<", r"\u003c"))
    (OUT/"index.html").write_text(html, encoding="utf-8")


def make_elf(data, segments, report):
    # A navigation ELF, with hand-assigned names. No reconstructed DWARF or relinking.
    configure_s3()
    OUT.mkdir(exist_ok=True)
    names = [".drom", ".dram0", ".text", ".dram1", ".iram", ".rtc"]
    args = [tool("objcopy"), "-I", "binary", "-O", "elf32-xtensa-le", "-B", "xtensa",
            "--rename-section", ".data=.text,alloc,load,readonly,code,contents",
            "--change-section-address", f".data={segments[2][0]:#x}", "--set-start", report["entry"]]
    for name, (a, o, n) in zip(names, segments):
        path = OUT / (name[1:] + ".bin")
        path.write_bytes(data[o:o+n])
        if name != ".text":
            flags = "readonly,code" if name == ".iram" else "data"
            args.extend(["--add-section", f"{name}={path.name}", "--change-section-address", f"{name}={a:#x}",
                         "--set-section-flags", f"{name}=alloc,load,{flags},contents"])
    symbols = dict(SYMBOLS)
    for app in report["explicit_apps"]:
        symbols[int(app["get_app"], 16)] = "get_" + app["name"]
    for pc, name in sorted(symbols.items()):
        args.extend(["--add-symbol", f"{name}=.text:{pc-segments[2][0]:#x},global,function"])
    subprocess.run(args + ["text.bin", "factory-analysis.elf"], check=True, cwd=OUT)
    # Start decoding again after padding, instead of treating padding bytes as instructions.
    blocks = [(0x9b74,0x9ba2),(0x1fe5c,0x1fefb),(0x206b9,0x2071f),(0x20720,0x2076b),(0x2076c,0x207c8),
              (0x207c8,0x20829),(0x20f54,0x20f61),(0x210ba,0x210ce),(0x210d0,0x210e0),
              (0x210e2,0x210fa),(0x210fc,0x2113e),(0x21140,0x21149),(0x2114b,0x21165),
              (0x21360,0x2136e),(0x21575,0x21587),(0x2159f,0x215b0),
              (0x1ca9c,0x1cae2),(0x2b864,0x2b885),(0x2b8c9,0x2b8e8),(0x2b905,0x2b981),
              (0x2b9a0,0x2b9e0),(0x2b9e8,0x2baef),(0x2bb3d,0x2bb4c),(0x2bc01,0x2bc50),
              (0x210d9c,0x210da6),(0x210da8,0x210db7),(0x2dc4a,0x2dc84),
              (0x2c8cc,0x2c916),(0x2c919,0x2c94b),(0x2c94e,0x2c957),
              (0x2c958,0x2c99a),(0x2c9a8,0x2ca06),(0x2ca08,0x2ca68),(0x2ca68,0x2caa0),
              (0x2caa1,0x2cb40),(0x2cce8,0x2cd46),(0x2cda0,0x2ce03),(0x2ce05,0x2ce3b)]
    for item in report["icons"]:
        pc = int(item["ref"], 16) - 0x42000000
        blocks.append((pc,pc+3))
    for app in report["explicit_apps"][1:]:
        pc = int(app["call"], 16) - 0x42000000
        blocks.append((pc-16,pc+3))
    for entry in report["registry_entries"]:
        pc = int(entry["initializer"], 16) - 0x42000000
        blocks.append((pc, pc+9))
    with (OUT/"selected.asm").open("w", encoding="utf-8") as out:
        for start, end in sorted(blocks):
            subprocess.run([tool("objdump"), "-d", "--start-address="+hex(start+0x42000000),
                            "--stop-address="+hex(end+0x42000000), "factory-analysis.elf"],
                           cwd=OUT, stdout=out, check=True)


if __name__ == "__main__":
    raw, sections, info = inspect()
    (HERE/"evidence.json").write_text(json.dumps(info, ensure_ascii=False, indent=2)+"\n", encoding="utf-8")
    make_viewer(raw, sections, info)
    print(info["version"], info["app_main"], len(info["files"]), "files")
    make_elf(raw, sections, info)
    print(OUT/"factory-analysis.elf")
