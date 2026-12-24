"""Serial regression for the 1.75C desktop. Run with the home page visible."""
import argparse
from datetime import datetime
import re
from pathlib import Path
import time

from test_pomodoro import board_port, check

ORDER = "focus,motion,touch,sketch,calc,buttons,watch,settings,audio,clips,speed,album,farm,pet"
COMPACT = "album,pet,speed,settings"


def center(n, i):
    x = 233 if n == 1 or (n == 3 and i == 2) else 142 + i % 2 * 182
    return x, 204 if n <= 2 else 124 + i // 2 * 170


class Desktop:
    def __init__(self, port):
        self.port = port
        time.sleep(0.25)
        port.reset_input_buffer()

    def exchange(self, command, end="END"):
        self.port.write((command + "\n").encode("ascii"))
        result = []
        until = time.monotonic() + 4
        while time.monotonic() < until:
            line = self.port.readline().decode("utf8", errors="replace").strip()
            if not line:
                continue
            if "Guru Meditation" in line or line == "BUSY" or line.startswith("DESKTOP "):
                raise RuntimeError(line)
            result.append(line)
            if line.startswith(end):
                return result
        raise TimeoutError((command, result))

    def status(self, **expected):
        for _ in range(20):
            lines = self.exchange("?")
            values = {}
            for line in lines:
                if not line.startswith(("UI ", "HOME ", "MEM ", "TIMER status ", "IMU ", "AUDIO playing=", "CLIP format=", "SPEED ", "ALBUM ", "FARM ", "PET ", "NET ")):
                    continue
                for tok in line.split():
                    if "=" in tok:
                        k, v = tok.split("=", 1)
                        values[k] = int(v) if k != "checksum" and v.isdecimal() else v
            if values.get("busy") == 0:
                check(values, **expected)
                return values
            time.sleep(.04)
        raise TimeoutError("Transition did not finish")

    def drag(self, x, y, ex, ey):
        return self.exchange(f"@{x} {y} {ex} {ey}", "INPUT")

    def tap(self, x, y):
        return self.drag(x, y, x, y)

    def restore_date(self, date):
        """Keep a manually selected day. The USB status omits time of day."""
        now = datetime.now()
        day = str(date) if date else now.strftime("%Y%m%d")
        self.exchange("DATE " + day + now.strftime("%H%M%S"), "DATE OK")

    def back(self):
        if self.status()["exit"] == "tap":
            self.tap(233,433)
        else:
            self.drag(233,433,233,275)

    def frame(self, path, command="!"):
        """Save the device's raw RGB565 framebuffer for bench inspection."""
        for attempt in range(3):
            try:
                return self._frame(path, command)
            except (TimeoutError, ValueError):
                if attempt == 2:
                    raise
                time.sleep(.3)
                self.port.reset_input_buffer()
                print(f"Retrying frame {path.name}", flush=True)

    def _frame(self, path, command):
        header = self.exchange(command, "FRAME ")[-1]
        size = int(header.split()[1])
        buf = bytearray()
        while len(buf) < size:
            chunk = self.port.read(min(size - len(buf), 4096))
            if not chunk:
                raise TimeoutError(f"Short frame {len(buf)}/{size}")
            buf.extend(chunk)
        if self.port.readline().strip() != b"END" or size != 466 * 466 * 2:
            raise ValueError("Frame not received intact")
        path.write_bytes(buf)


def test_layout(ui, capture):
    """Use a default layout, then restore its order and visibility."""
    if ui.status()["order"] == COMPACT:
        ui.exchange("@142 124 142 124 600", "INPUT")
        ui.status(edit=1)
        ui.drag(142, 124, 324, 124)
        ui.status(order="pet,album,speed,settings")
        ui.drag(324, 124, 142, 124)
        ui.status(order=COMPACT)
        for x, y, expected in [(185,85,"pet,speed,settings"), (185,85,"speed,settings"),
                               (185,165,"settings"), (276,165,"settings")]:
            ui.tap(x,y)
            ui.status(order=expected, pages=1)
            capture("layout-" + str(len(expected.split(","))))
        ui.tap(233,36)
        ui.tap(233,204)
        ui.status(app="settings")
        ui.tap(233,226)
        for i in range(4):
            ui.tap(233,114+i*62)
        ui.status(order=COMPACT, apps=4)
        ui.back()
        ui.status(app="home", page=1, edit=0)
        print("PASS compact layouts 4/3/2/1, locked settings and restore",flush=True)
        return
    ui.status(app="home", page=1, edit=0, order=ORDER)
    ui.exchange("@142 124 142 124 600", "INPUT")
    ui.status(edit=1, order=ORDER)
    capture("edit")
    ui.drag(142, 124, 324, 124)
    ui.status(order=ORDER.replace("focus,motion", "motion,focus"))
    ui.drag(324, 124, 142, 124)
    ui.status(order=ORDER)
    ui.exchange("@324 294 439 173 0 560", "INPUT")
    ui.status(page=2, order=ORDER.replace("sketch,calc,buttons", "calc,buttons,sketch"))
    ui.exchange("@324 124 27 294 0 560", "INPUT")
    ui.status(page=1, order=ORDER.replace("touch,sketch", "sketch,touch"))
    ui.drag(142, 294, 324, 294)
    ui.status(order=ORDER)
    ui.tap(185, 85)
    ui.status(apps=13, order=ORDER[6:])
    ui.tap(233, 36)
    ui.status(edit=0)
    ui.drag(345, 160, 102, 163)
    ui.status(page=2)
    ui.tap(142, 294)
    ui.status(app="settings")
    ui.tap(233, 226)
    capture("manage")
    ui.tap(233, 114)
    ui.status(apps=14, order=ORDER)
    ui.tap(334, 373)
    ui.tap(233, 300)
    ui.status(apps=14, order=ORDER)
    ui.back()
    ui.status(app="home", page=2)
    ui.drag(102, 163, 345, 160)
    ui.status(app="home", page=1, edit=0, order=ORDER)
    print("PASS edit, drag across pages, hide, restore and settings lock", flush=True)


def test_ride(ui, capture):
    """Exercise the board's socket server without a phone. Requires an empty trip."""
    def get(path):
        lines = ui.exchange("GET " + path, "HTTP-END")
        if "HTTP/1.1 200 OK" not in lines:
            raise AssertionError(lines)
        return lines[:-1]

    ui.status(app="speed", ap=1, dhcp=1, ip="192.168.4.1", sta=0, fixes=0, kmh=0)
    ui.tap(233, 100)
    ui.status(ap=1, view=1, fresh=0)
    if not any("ride.csv" in line for line in get("/")):
        raise AssertionError("Missing export link")
    if get("/info")[-1] != "DIAL/1":
        raise AssertionError("Incompatible companion protocol")
    if not re.fullmatch(r"DIAL-[0-9A-F]{4}", get("/device")[-1]):
        raise AssertionError("Invalid device identifier")
    ui.status(sta=0, linked=0, checks=0, minute=1440)
    for seconds in ["", "-1", "12x", "86400", "999999999999"]:
        if get("/clock?s=" + seconds)[-1] != "ignored":
            raise AssertionError(seconds)
    ui.status(minute=1440, fresh=0, fixes=0)
    if get("/clock?s=86398")[-1] != "ok":
        raise AssertionError("Clock sync failed")
    ui.status(minute=1439, fresh=0, fixes=0)
    time.sleep(2.1)
    ui.status(minute=0, fresh=0, fixes=0)
    for query, reply in [
        ("t=0&v=0&a=10", "ok"), ("v=10&t=1&a=5", "ok"), ("v=99&t=1&a=4", "ignored"),
        ("v=15&t=0.5&a=4", "ignored"), ("v=10&t=2&a=4&m=564", "ok"),
    ]:
        if get("/fix?" + query)[-1] != reply:
            raise AssertionError(query)
    ui.status(view=0, fresh=1, fixes=3, kmh=36, metres="15.00", seconds="2.00", avg="27.0", top="36.0", minute=564)
    capture("gps")
    ui.tap(233, 214)
    ui.status(view=2)
    capture("trip")
    rows = get("/ride.csv")
    if rows[-4:] != ["elapsed_s,kmh,accuracy_m", "0.000,0.0,10", "1.000,36.0,5", "2.000,36.0,4"]:
        raise AssertionError(rows)
    get("/fix?v=10&t=3&a=100")
    ui.status(fresh=0, fixes=3, minute=564)
    get("/fix?v=5&t=4&a=8")
    ui.status(fresh=1, fixes=4, metres="15.00")
    time.sleep(3.6)
    ui.status(fresh=0, kmh=0, minute=564)
    get("/fix?v=5&t=5&a=8")
    ui.status(fresh=1, fixes=5, metres="15.00", seconds="2.00")
    ui.tap(307, 350)
    ui.status(view=3)
    ui.tap(157, 283)
    ui.status(view=2, fixes=5)
    ui.tap(307, 350)
    ui.tap(309, 283)
    ui.status(view=0, fresh=0, fixes=0, kmh=0, metres="0.00", top="0.0", minute=564)
    for t, speed, kmh in [(1, 0.49, 0), (2, 0.5, 2), (3, 1.4, 5)]:
        if get(f"/fix?v={speed}&t={t}&a=35")[-1] != "ok":
            raise AssertionError(speed)
        ui.status(fresh=1, fixes=t, kmh=kmh)
    ui.tap(233, 214)
    ui.tap(307, 350)
    ui.tap(309, 283)
    ui.status(view=0, fixes=0, fresh=0, kmh=0)
    print("PASS HTTP loopback, independent clock, midnight, walking speeds, stale data, CSV, clear", flush=True)


def test(ui, captures=None, sound=False, layout=False, ride=False):
    def capture(name):
        if captures:
            ui.frame(captures / (name + ".rgb565"))

    def back(page, swipe=False):
        ui.back()
        ui.status(app="home", page=page)

    initial = ui.status(app="home", page=1, display=1, touch="CST9217", edit=0)
    if "run" in initial:
        check(initial,run=0,test=0)
    print("Desktop ready", initial, flush=True)
    visible = initial["order"].split(",")
    check(initial, apps=len(visible), pages=(len(visible)+3)//4)
    if len(set(visible)) != len(visible) or "settings" not in visible:
        raise AssertionError("Invalid layout")
    if ride and "speed" not in visible:
        raise AssertionError("Enable speed in settings to run --ride")
    if sound and "audio" not in visible:
        raise AssertionError("Enable audio in settings to run --sound")
    if layout:
        test_layout(ui, capture)
    ui.drag(140, 120, 103, 125)
    ui.status(app="home", page=1)
    ui.drag(142, 124, 140, 297)
    ui.status(app="home", page=1)
    for page in range(1, initial["pages"]+1):
        names = visible[4*(page-1):4*page]
        if page > 1:
            ui.drag(345, 160, 102, 163)
            ui.status(app="home", page=page)
        capture(f"page{page}")
        for i, name in enumerate(names):
            ui.tap(*center(len(names), i))
            time.sleep(.18)
            state = ui.status(app=name, page=page)
            capture(name)
            if name == "motion":
                time.sleep(.3)
                newer = ui.status(ok=1)
                if state["ticks"] == newer["ticks"]:
                    raise AssertionError("IMU timestamp stalled")
                print("IMU", newer["ticks"], newer["a"], newer["g"], newer["temp"])
            if name == "touch":
                ui.drag(123, 190, 338, 224)
                ui.status(app="touch")
            if name == "audio" and sound:
                ui.tap(233, 245)
                time.sleep(.45)
                if ui.status(playing=1, error=0)["sent"] == 0:
                    raise AssertionError("No I2S frames")
                ui.tap(233, 245)
                ui.status(playing=0, error=0)
            if name == "clips":
                # Checksums of all 36 index planes as decoded by Windows WIC.
                for kind, expected in (("TIF","7817fe15"), ("GIF","0514185d")):
                    ui.tap(122 if kind == "TIF" else 344, 363)
                    start = time.monotonic()
                    while time.monotonic()-start < 7:
                        st = ui.status(format=kind, ok=1, playing=1)
                        if st["loops"] > 0:
                            break
                        time.sleep(.12)
                    if st["loops"] == 0 or st["checksum"] != expected:
                        raise AssertionError(f"Wrong decoded clip: {st}")
                    print("PASS 36 frames", kind, st["checksum"], flush=True)
                    ui.tap(233, 363)
                    paused = ui.status(playing=0)
                    time.sleep(.2)
                    ui.status(frame=paused["frame"])
                    if kind == "GIF":
                        capture("ribbon")
                    ui.tap(233, 363)
                    ui.status(playing=1)
            if name == "speed":
                ui.status(ap=1, view=0)
                if ride:
                    test_ride(ui, capture)
            if name == "pet":
                if ui.exchange("CHECK PET","PET ")[-1] != "PET PASS":
                    raise AssertionError("Step detection, hatching or battle settlement failed")
                print("PASS isolated pet state and battles", flush=True)
            if name == "calc":
                for x, y in [(116, 135), (116, 192), (350, 306), (194, 306)]:
                    ui.tap(x, y)
                if "CALC key== value=9" not in ui.tap(350, 363):
                    raise AssertionError("7 + 2 failed")
                ui.tap(116, 135)
            back(page, i % 2)
            print("PASS open/exit", name, flush=True)
    ui.drag(370, 200, 120, 206)
    ui.status(app="home", page=1)
    ui.drag(120,200,370,206)
    ui.status(app="home", page=initial["pages"])
    ui.drag(370,200,120,206)
    current = ui.status(app="home", page=1, order=initial["order"], errors=0)
    if visible[:2] != ["focus", "motion"] or len(visible)<3:
        check(current, **{k: initial[k] for k in ("phase", "run", "left", "rounds", "done", "light") if k in initial})
        print("PASS visible apps and paging. Skipped dedicated timer test (requires focus and motion in slots 1-2).")
        return
    ui.exchange("T", "TIMER test")
    try:
        ui.tap(142, 124)
        ui.status(app="focus", test=1)
        for running in (False, True):
            ui.tap(346, 300)
            ui.status(total=65000)
            if running:
                ui.tap(233, 300)
                ui.status(run=1)
            ui.tap(169, 383)
            ui.status(run=0, left=5000, total=5000)
        print("PASS RESET after editing or starting", flush=True)
        ui.tap(233, 300)
        ui.status(run=1)
        back(1, True)
        ui.tap(324, 124)
        ui.status(app="motion", run=1)
        time.sleep(5.2)
        ui.status(app="motion", phase=1, run=0, done=1)
        back(1)
        ui.tap(142, 124)
        ui.status(app="focus", phase=1, left=5000, done=1)
        back(1)
    finally:
        ui.exchange("N", "TIMER normal")
    state = ui.status(app="home", page=1, test=0)
    check(state, order=initial["order"], errors=0)
    check(state, **{k: initial[k] for k in ("phase", "run", "left", "rounds", "done", "light")})
    print("PASS visible apps, swipe, snap back, background focus and session restore", state)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port")
    parser.add_argument("--sound", action="store_true", help="Play and stop the speaker test")
    parser.add_argument("--layout", action="store_true", help="Reorder and hide apps, then restore the default layout")
    parser.add_argument("--ride", action="store_true", help="Start the AP and test an empty trip with local HTTP requests")
    parser.add_argument("--frames", type=Path, help="Optional directory for raw screen captures")
    args = parser.parse_args()
    if args.frames:
        args.frames.mkdir(parents=True, exist_ok=True)
    with board_port(args.port) as port:
        test(Desktop(port), args.frames, args.sound, args.layout, args.ride)
