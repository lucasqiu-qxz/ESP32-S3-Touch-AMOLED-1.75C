"""One registry for firmware selection, dependencies, order and the build report."""
from dataclasses import dataclass
from pathlib import Path
import re
import zlib

FRAME = 466 * 466 * 2  # One RGB565 canvas
MAX_APPS = 24  # Six page indicators fit inside the circular footer.


@dataclass(frozen=True)
class App:
    title: str
    header: str
    cls: str
    icon: str = ""
    color: str = "blue"
    glyph: str = ""
    resident: int = 0  # PSRAM kept after leaving the app, excluding its icon
    foreground: int = 0  # Additional PSRAM while the app is open


APPS = {
    "focus": App("番茄钟", "focus", "FocusApp", "Pomodoro"),
    "motion": App("运动", "motion", "MotionApp", "Motion"),
    "touch": App("触摸", "touch", "TouchApp", "Crosshair"),
    "sketch": App("画板", "sketch", "SketchApp", "DrawPanel", resident=FRAME),
    "calc": App("计算器", "calculator", "CalculatorApp", "Calculator"),
    "buttons": App("按键", "buttons", "ButtonApp", "Button Test"),
    "watch": App("秒表", "stopwatch", "StopwatchApp", color="RGB565(43,181,195)"),
    "settings": App("设置", "settings", "SettingsApp", "Settings"),
    "audio": App("声音", "audio", "AudioApp", "MusicPlayer"),
    "clips": App("动画", "animation", "AnimationApp", color="RGB565(103,83,229)",
                 foreground=240 * 240 + 16384),
    "speed": App("码表", "speed", "SpeedApp", color="RGB565(241,96,51)", resident=7200 * 8),
    # Wallpaper, largest upload, preview canvas and JPEG validation canvas.
    "album": App("相册", "album", "AlbumApp", color="RGB565(86,113,229)",
                 resident=FRAME, foreground=3 * 1024 * 1024 + 2 * FRAME),
    "farm": App("我的农场", "farm", "FarmApp", color="RGB565(88,188,107)"),
    "pet": App("我的宠物", "pet", "PetApp", color="RGB565(255,220,145)"),
    "counter": App("计数器", "counter", "CounterApp", color="cyan", glyph="数"),
}


def select(value):
    ids = value.replace(",", " ").split()
    if ids == ["all"]:
        ids = [key for key in APPS if key != "counter"]
    if not ids or len(ids) > MAX_APPS or len(set(ids)) != len(ids):
        raise ValueError(f"custom_apps needs 1..{MAX_APPS} unique IDs")
    for key in ids:
        if key not in APPS or not re.fullmatch("[a-z][a-z0-9_]{0,14}", key):
            raise ValueError("Unknown application: " + key)
        if not 1 <= len(APPS[key].title) <= 4:
            raise ValueError("Use one to four characters for " + key)
        for size in (APPS[key].resident, APPS[key].foreground):
            if not isinstance(size, int) or size < 0:
                raise ValueError("Invalid PSRAM byte count for " + key)
    if "settings" not in ids:
        raise ValueError("custom_apps must include settings so hidden apps can be restored")
    return ids


def features(ids):
    flags = [f"#define DESK_{k.upper()} {int(k in ids)}" for k in APPS]
    flags.append(f"#define DESK_PHONE {int('speed' in ids or 'album' in ids)}")
    return "#pragma once\n" + "\n".join(flags) + "\n"


def registry(ids):
    # A separate NVS key per ordered profile prevents stale hidden items or
    # an old full installation from changing a newly flashed home screen.
    key = zlib.crc32(",".join(ids).encode("ascii"))
    lines = ["#pragma once", '#include "desktop_features.hpp"', '#include "factory_icons.hpp"']
    for name in ids:
        lines.append(f'#include "desktop/apps/{APPS[name].header}.hpp"')
    lines += ["namespace desk {", f'inline constexpr char layoutKey[] = "grid_{key:08x}";']
    for name in ids:
        lines.append(f"inline {APPS[name].cls} app_{name};")
    lines.append("inline const Entry apps[] = {")
    for name in ids:
        app = APPS[name]
        glyph = f'"{app.glyph}"' if app.glyph else "nullptr"
        icon = "icons::" + app.icon.replace(" ", "") if app.icon else f"nullptr, {app.color}, {glyph}"
        lines.append(f'    {{"{name}", "{app.title}", app_{name}, {icon}}},')
    lines += ["};", "} // namespace desk"]
    return "\n".join(lines) + "\n"


def font_source(root, ids):
    base = root / "src/desktop"
    paths = [base / name for name in ("main.cpp", "app.hpp", "home.hpp", "layout.hpp")]
    paths += [base / "apps" / (APPS[key].header + ".hpp") for key in ids]
    if "album" in ids or "speed" in ids:
        paths.append(base / "phone.hpp")
    if "focus" in ids:
        paths.append(root / "src/focus.hpp")
    for name, directory in [("farm", "garden"), ("pet", "pixpet")]:
        if name in ids:
            paths.extend((root / "lib" / directory).glob("*.hpp"))
    return registry(ids) + "\n".join(path.read_text(encoding="utf8") for path in paths)


def write(path: Path, content):
    data = content.encode("utf8")
    if not path.exists() or path.read_bytes() != data:
        path.write_bytes(data)
