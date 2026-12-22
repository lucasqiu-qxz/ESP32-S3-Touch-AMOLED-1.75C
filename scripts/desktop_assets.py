"""Embed original ARGB8888 launcher icons from the local, verified Waveshare image."""
import hashlib
import json
import zlib
import sys
from pathlib import Path

Import("env")

root = Path(env.subst("$PROJECT_DIR"))
report = json.loads((root / "reverse/20261031/evidence.json").read_text(encoding="utf8"))
image = (root / "firmware" / report["image"]).read_bytes()
if hashlib.sha256(image).hexdigest() != report["sha256"]:
    raise ValueError("Unexpected factory image. Check reverse/20261031/evidence.json")
drom = report["segments"][0]
lines = ["#pragma once", "#include <stdint.h>", "namespace icons {"]
for icon in report["icons"]:
    if icon["name"] not in {"Pomodoro", "Motion", "Crosshair", "DrawPanel",
                             "Calculator", "Button Test", "Settings", "MusicPlayer"}:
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
target = Path(env.subst("$BUILD_DIR")) / "factory_icons.hpp"
target.parent.mkdir(parents=True, exist_ok=True)
content = "\n".join(lines).encode("ascii")
if not target.exists() or target.read_bytes() != content:
    target.write_bytes(content)
env.Append(CPPPATH=[str(target.parent)])

sys.path.insert(0, str(root / "scripts"))
import desktop_font
import animation_assets
desktop_font.generate(root, target.parent / "desktop_glyphs.hpp")
animation_assets.generate(root, target.parent / "clips.hpp")

profile = (root / "mobile/index.html").read_text(encoding="utf8")
phone = target.parent / "phone_profile.hpp"
data = ('#pragma once\ninline constexpr char profile[] = R"GPS(' + profile + ')GPS";\n').encode()
if not phone.exists() or phone.read_bytes() != data:
    phone.write_bytes(data)
