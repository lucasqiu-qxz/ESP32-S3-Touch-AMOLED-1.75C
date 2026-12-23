"""Show measured image/static data separately from the dynamic framebuffer budget."""
import csv
import hashlib
import json
import re
from desktop_profile import APPS, FRAME, MAX_APPS, select, write

PSRAM = 8 * 1024 * 1024
ICON = 112 * 112 * 4


def budget(ids, rows):
    usage = {
        "画布": FRAME,
        "桌面缓存": FRAME * min(3, (len(ids) + 3) // 4),
        "解压图标": sum(ICON for key in ids if APPS[key].icon),
        "字形": rows * 580,
    }
    for key in ids:
        if APPS[key].resident:
            usage[f"{APPS[key].title}常驻 ({key})"] = APPS[key].resident
    # Foreground-only memory is released on leave, so just one peak is live.
    usage["前台峰值预算"] = max(APPS[key].foreground for key in ids)
    return usage


def check_elf(path, ids):
    """Verify actual linked desk::app_* objects, including incremental builds."""
    from elftools.elf.elffile import ELFFile
    with path.open("rb") as f:
        elf = ELFFile(f)
        symbols = elf.get_section_by_name(".symtab")
        if symbols is None:
            raise ValueError("Unstripped firmware.elf required for application check")
        linked = set()
        for sym in symbols.iter_symbols():
            match = re.fullmatch(r"_ZN4desk\d+app_([a-z0-9_]+)E", sym.name)
            if match and sym["st_shndx"] != "SHN_UNDEF":
                linked.add(match[1])
        if linked != set(ids):
            raise ValueError(f"Compiled apps {sorted(linked)} do not match {ids}. Clean and rebuild.")
        return sum(s.data_size for s in elf.iter_sections()
                   if s.name in (".dram0.data", ".dram0.bss", ".noinit"))


def partition(path):
    with path.open(encoding="utf8") as f:
        for row in csv.reader(f, skipinitialspace=True):
            if row and row[0].strip() == "app0":
                return int(row[3], 0), int(row[4], 0)
    raise ValueError("Missing app0 in partitions.csv")


def install(env, root, out, ids, rows):
    usage = budget(ids, rows)
    peak = sum(usage.values())
    if peak > PSRAM:
        raise ValueError(f"Desktop buffers require {peak} bytes, PSRAM has {PSRAM}")
    offset, limit = partition(root / "partitions.csv")
    if int(env.GetProjectOption("board_upload.offset_address"), 0) != offset:
        raise ValueError("Upload offset must match app0")

    def report(source, target, env):
        ram = check_elf(out / "firmware.elf", ids)
        image = (out / "firmware.bin").read_bytes()
        metrics = {
            "应用镜像 · BIN": [len(image), limit],
            "静态 RAM · ELF": [ram, int(env.BoardConfig().get("upload.maximum_ram_size"))],
            "PSRAM · 缓冲预算": [peak, PSRAM],
        }
        model = dict(frame=FRAME, glyphs=usage["字形"], capacity=PSRAM, maxApps=MAX_APPS,
                     costs={k: [a.resident + (ICON if a.icon else 0), a.foreground]
                            for k, a in APPS.items()})
        data = dict(ids=ids, metrics=metrics, buffers=usage, model=model, full=select("all"),
                    sha256=hashlib.sha256(image).hexdigest(),
                    apps={key: spec.title for key, spec in APPS.items()})
        html = (root / "scripts/memory.html.in").read_text(encoding="utf8")
        write(out / "memory.html", html.replace("__BUILD_DATA__", json.dumps(data, ensure_ascii=False)))
        write(out / "memory.json", json.dumps(data, indent=2, ensure_ascii=False))
        print("Desktop memory: " + str(out / "memory.html"))
        for name, (used, maximum) in metrics.items():
            if used > maximum:
                raise ValueError(f"{name}: {used} > {maximum}")

    image = "$BUILD_DIR/${PROGNAME}.bin"
    env.Depends(image, ["scripts/desktop_report.py", "scripts/desktop_profile.py", "scripts/memory.html.in"])
    env.AddPostAction(image, report)
    env.AddPreAction("upload", report)
