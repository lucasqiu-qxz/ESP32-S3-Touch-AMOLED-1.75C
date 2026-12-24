"""V7 USB regression. Run from home with the four-app build and no active focus timer."""
from pathlib import Path
import argparse
import time
from test_desktop import Desktop, board_port, center


def exercise(ui, frames):
    if not __debug__:
        raise RuntimeError("Run with assertions enabled")
    home = ui.status(app="home", compiled=4, apps=4)
    order = home["order"].split(",")

    def launch(app):
        ui.tap(*center(4, order.index(app)))
        return ui.status(app=app)

    def go(x, y, screen, **values):
        ui.tap(x, y)
        return ui.status(screen=screen, valid=1, trial=1, **values)

    def capture(name):
        if frames:
            time.sleep(.12)
            ui.frame(frames / (name + ".rgb565"))

    def redeem(code, mask):
        go(351, 337, 14)
        go(343, 215, 3)
        go(233, 325, 31)
        for digit in code:
            i = int(digit)-1 if digit != "0" else 10
            go(133+i%3*100, 139+i//3*57, 31)
        if mask == 1 and not ui.status()["claims"]:
            if frames:
                time.sleep(2.8)
            capture("code")
        result = go(333, 310, 31, claims=mask)
        for page in [3, 14, 0]:
            go(233, 381, page)
        return result

    # Real HTTP parser over the ESP's loopback socket. No files added to gallery.
    launch("album")
    assert "saved" in ui.exchange("MEAL", "HTTP-END")
    ui.back()
    before = launch("pet")
    assert before["valid"] and not before["trial"] and not before["timing"]
    ui.exchange("PET TEST", "PET MODE")
    try:
        ui.status(trial=1, photo=1, imu=1)
        for n in (1, 2):
            assert redeem("888888", 0)["tokens"] == n*1000000
        result = redeem("731025", 1)
        assert result["current"] == 12 and result["count"] == 1 and result["owned"] == 0
        capture("duck")
        go(351, 337, 14)
        go(123, 215, 2)
        go(345, 115, 2)
        go(316, 291, 2)  # unowned festival cell must not open hidden ID 12
        go(233, 381, 14)
        go(233, 381, 0)
        assert redeem("731025", 1)["count"] == 1
        assert redeem("661819", 5)["books"] == 3
        go(373, 206, 32)
        time.sleep(.65)
        ui.status(phase=2)
        capture("meal")
        go(88, 211, 41)
        assert "saved" in ui.exchange("MEAL", "HTTP-END")
        go(233, 397, 32)
        ui.status(food=3)
        capture("photo")
        go(314, 380, 40)
        capture("market")
        go(300, 320, 32, qty=3, tokens=1999940)
        go(314, 380, 32, qty=2, full=32)
        go(314, 380, 32, qty=2, full=32)
        time.sleep(2.5)
        print("Eating frames / 2.4 s",ui.status(phase=2)["mealframes"], flush=True)
        go(152, 380, 32)
        time.sleep(.55)
        ui.status(screen=0)
        assert redeem("520887", 7)["current"] == 13
        capture("pig")
        print("PASS meal upload, hidden IDs, duplicate claims, skill books and eating", flush=True)
        go(373, 206, 32)
        time.sleep(.6)
        for success in (False, True):
            for attempt in range(32):
                start = ui.status(phase=2, trial=1)
                if start["full"] == 100:
                    # Random challenges may not trigger before the satiety cap.
                    # Retry in a fresh trial without waiting 15 minutes for decay.
                    ui.exchange("PET NORMAL", "PET MODE")
                    ui.exchange("PET TEST", "PET MODE")
                    ui.status(trial=1, screen=0, claims=0)
                    redeem("888888", 0)
                    assert redeem("520887", 2)["current"] == 13
                    go(373, 206, 32)
                    time.sleep(.6)
                    start = ui.status(phase=2, trial=1, full=0)
                go(314, 380, 32, qty=start["qty"]-1)
                time.sleep(2.52)
                state = ui.status()
                if state["phase"] == 8:
                    break
            else:
                raise AssertionError("Event did not occur")
            if not success:
                capture("shake")
            until = time.monotonic()+18
            while time.monotonic() < until:
                if success:
                    ui.exchange("PET SHAKE", "PET PULSE")
                time.sleep(.19)
                if ui.status()["phase"] != 8:
                    break
            level = state["bond"]
            xp = state["love"] + (12 if success else -1)
            if xp >= 20+10*(level-1):
                xp -= 20+10*(level-1)
                level += 1
            ui.status(bond=level, love=max(0,xp), tries=start["tries"]+1)
            if success:
                capture("win")
            time.sleep(2)
        print("PASS natural drain and simulated shake pulses, reward and penalty", flush=True)

        go(152, 380, 32)
        time.sleep(.55)
        ui.exchange("DATE 20261225120000", "DATE OK")
        go(351, 337, 14)
        go(343, 279, 1)
        go(233, 54, 42)
        capture("christmas-pool")
        cash = go(354, 128, 42)["tokens"]
        capture("new-year-pool")
        prize = go(233, 318, 0, tokens=cash-10000)
        assert prize["current"] in (59, 60, 61)
        print("PASS overlap, pool selection and a New Year companion", flush=True)

        ui.exchange("PET FIXTURE", "PET DATA")
        go(233, 337, 36, knocks=999)
        capture("lock")
        go(233, 280, 36)
        go(233, 191, 7)
        time.sleep(.2)
        go(155, 230, 7, knocks=1000)
        go(233, 381, 36)
        money = go(233, 280, 37)["tokens"]
        go(146, 137, 39)
        go(312, 320, 37, tokens=money-200, lot0=1)
        go(146, 137, 38)
        capture("plans")
        go(146, 115, 39)
        go(312, 320, 37, tokens=money-680, lot0=2, built=0)
        assert go(146, 137, 37)["work"] <= 50
        if frames:
            time.sleep(1.6)
        capture("city")
        for _ in range(5):
            ui.tap(146, 137)
        ui.status(tokens=money-680, built=1)
        go(205, 137, 38)
        go(146, 115, 39)
        go(312, 320, 37, tokens=money-814)
        for _ in range(12):
            ui.tap(146, 137)
        ui.status(built=2, work=0)
        go(233, 381, 36)
        go(233, 381, 0)
        print("PASS 999 lock, 1000 unlock, land, timed build and upgrade", flush=True)

        go(351, 337, 14)
        capture("bag")
        go(233, 151, 33)
        go(233, 319, 34)
        go(151, 306, 34, tokens=money-914)
        go(315, 306, 33)
        for i in range(6):
            if go(121+112*(i%3), 174+79*(i//3), 33)["hat"]:
                break
        ui.status(hat=i+1)
        capture("hats")
        go(233, 381, 14)
        go(123, 215, 2)
        for page in [19, 35, 2]:
            ui.drag(340, 220, 114, 220)
            ui.status(screen=page)
            if page == 35:
                capture("dex")
        go(233, 381, 14)
        go(233, 381, 0)
        go(115, 337, 23)
        go(233, 191, 24)
        go(233, 191, 26)
        go(146, 151, 5)
        go(145, 247, 5, action=1, round=1)
        go(145, 247, 5, round=1)
        time.sleep(.19)
        capture("action")
        time.sleep(1.4)
        ui.status(action=0, round=1)
        print("PASS draw, wear, dex categories and battle input lock", flush=True)
    finally:
        ui.exchange("PET NORMAL", "PET MODE")
        ui.restore_date(home["date"])
        ui.status(trial=0, valid=1, **{k:before[k] for k in
                  ("current","slot","knocks","books","wins","tokens","seen","level","xp","gyms")})
        ui.back()
        ui.status(app="home", errors=0, order=home["order"])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port")
    parser.add_argument("--frames", type=Path)
    args = parser.parse_args()
    if args.frames:
        args.frames.mkdir(parents=True, exist_ok=True)
    with board_port(args.port) as port:
        exercise(Desktop(port), args.frames)
