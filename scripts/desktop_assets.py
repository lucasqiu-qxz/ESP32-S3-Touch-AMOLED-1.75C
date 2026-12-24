"""Generate only assets and app registrations needed by this desktop build."""
import os
import hashlib
import json
import zlib
import sys
from pathlib import Path

Import("env")

root = Path(env.subst("$PROJECT_DIR"))
sys.path.insert(0, str(root / "scripts"))
import desktop_font
import desktop_report
from desktop_profile import APPS, features, font_source, registry, select, write

out = Path(env.subst("$BUILD_DIR"))
out.mkdir(parents=True, exist_ok=True)
selected = select(os.environ.get("AMOLED_APPS", env.GetProjectOption("custom_apps")))
# PlatformIO does not scan headers generated outside src/ during dependency discovery.
libs = list(env.GetProjectOption("lib_deps", []))
if "album" in selected or "speed" in selected:
    libs.append("WiFi")
if "album" in selected or "pet" in selected:
    libs.append("LittleFS")
env.GetProjectConfig().set("env:" + env["PIOENV"], "lib_deps", libs)
print("Desktop apps: " + ", ".join(selected))
write(out / "desktop_features.hpp", features(selected))
write(out / "desktop_selection.hpp", registry(selected))
if "audio" not in selected:
    env.AddBuildMiddleware(lambda node: None, "*es8311_driver.c")
icons = {APPS[key].icon for key in selected if APPS[key].icon}
report = json.loads((root / "reverse/20261031/evidence.json").read_text(encoding="utf8"))
image = (root / "firmware" / report["image"]).read_bytes()
if hashlib.sha256(image).hexdigest() != report["sha256"]:
    raise ValueError("Unexpected factory image. Check reverse/20261031/evidence.json")
drom = report["segments"][0]
lines = ["#pragma once", "#include <stdint.h>", "namespace icons {"]
for icon in report["icons"]:
    if icon["name"] not in icons:
        continue
    offset = int(drom["offset"], 16) + int(icon["pixels"], 16) - int(drom["address"], 16)
    raw = image[offset:offset + 112 * 112 * 4]
    if hashlib.sha256(raw).hexdigest() != icon["sha256"]:
        raise ValueError("Icon data mismatch: " + icon["name"])
    name = icon["name"].replace(" ", "")
    payload = zlib.compress(raw, 9)
    lines.append("inline constexpr uint8_t " + name + "Data[] = {")
    for pos in range(0, len(payload), 64):
        lines.append(",".join(map(str,payload[pos:pos+64]))+",")
    lines.append("};")
    lines.append(f"inline constexpr desk::Icon {name}({name}Data, sizeof({name}Data));")
lines.append("}")
write(out / "factory_icons.hpp", "\n".join(lines))
env.Append(CPPPATH=[str(out)])

source = font_source(root, selected)
if "pet" in selected:
    import pixpet_table
    source += pixpet_table.generate(out)
rows = desktop_font.generate(root, out / "desktop_glyphs.hpp", source, "speed" in selected)
if "clips" in selected:
    import animation_assets
    animation_assets.generate(root, out / "clips.hpp")

if "album" in selected or "speed" in selected:
    profile = (root / "mobile/index.html").read_text(encoding="utf8")
    if "pet" not in selected:
        import re
        profile = re.sub(r"<!--meal-->.*?<!--/meal-->", "", profile, flags=re.S)
    if "album" not in selected:
        profile = '<meta charset="utf-8"><a href="/ride.csv">下载行程 CSV</a>'
    elif "speed" not in selected:
        profile = "\n".join(s for s in profile.splitlines() if "/ride.csv" not in s)
    write(out / "phone_profile.hpp", '#pragma once\ninline constexpr char profile[] = R"GPS(' + profile + ')GPS";\n')

desktop_report.install(env, root, out, selected, rows)
