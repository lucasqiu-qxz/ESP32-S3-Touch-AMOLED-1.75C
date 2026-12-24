"""V7 regression using an isolated save and the current four-app order."""
from pathlib import Path
import argparse
import csv
import time
from test_desktop import Desktop, board_port, center, COMPACT


def exercise(ui, frames, minute):
    if not __debug__:
        raise RuntimeError("Run without -O to enable the bench assertions")
    def capture(name):
        if frames:
            ui.frame(frames / (name + ".rgb565"))

    initial = ui.status(app="home", pages=1, compiled=4, edit=0)
    order = initial["order"].split(",")
    assert sorted(order) == sorted(COMPACT.split(","))
    def launch(name):
        ui.tap(*center(4, order.index(name)))
        return ui.status(app=name)

    def set_date(stamp):
        ui.exchange("DATE " + stamp, "DATE OK")

    old = initial["exit"]
    tap = ui.tap
    def go(x, y, screen, **values):
        tap(x, y)
        return ui.status(screen=screen, valid=1, trial=1, **values)

    def back(screen):
        return go(233, 381, screen)

    def fixture():
        ui.exchange("PET FIXTURE", "PET DATA")
        return ui.status(owned=12, count=6, current=0, valid=1, trial=1, screen=0)

    def play(x=145, y=247):
        for _ in range(100):
            s = ui.status(valid=1, trial=1)
            if s["action"]:
                time.sleep(.25)
                continue
            if not s["hp"] or not s["enemy"]:
                return s
            tap(x, y)
        raise AssertionError("Duel did not finish")

    before = launch("pet")
    if before["timing"] or before["trial"] or not before["valid"]:
        raise RuntimeError("Finish the active session before the temporary save")
    ui.exchange("PET TEST", "PET MODE")
    try:
        ui.status(trial=1, eggs=1, owned=0)
        go(233, 184, 1)
        set_date("20261216235959")
        ui.status(festive=0)
        time.sleep(1.1)
        ui.status(festive=1)
        capture("shop")
        go(315, 306, 0, eggs=0, owned=1, skill0=0, skill1=255, seen=1)
        set_date("20270108000000")
        # Reach the 100% band before checking base pay and buying the second egg.
        go(373, 206, 32, full=0, rate=10)
        time.sleep(.6)
        go(128, 305, 32, food=109)
        for full in (20, 40, 60, 80):
            go(314, 380, 32, full=full, love=0)
            time.sleep(2.52)
            ui.status(phase=2)
        go(152, 380, 32)
        time.sleep(.55)
        go(233, 337, 36, festive=0, rate=100)
        go(233, 191, 7)
        time.sleep(.2)
        tap(233, 96)
        ui.drag(155, 220, 310, 220)
        ui.status(knocks=0)
        tap(155, 230)
        tap(310, 260)
        ui.status(knocks=1, tokens=1, blocked=1, combo=1)
        time.sleep(.29)
        go(310, 260, 7, tokens=2, knocks=2, combo=2)
        time.sleep(.30)
        animation=ui.status(tokens=2, knocks=2)
        assert animation["beatframes"]>=4
        print("Drum frames", animation["beatframes"], "peak gap (ms)", animation["peakgap"], flush=True)
        if frames:
            tap(310, 260)
            capture("drum")
        time.sleep(.75)
        ui.status(combo=0)
        back(36)
        back(0)
        go(351, 337, 14)
        go(123, 193, 2)
        go(292, 54, 19)
        go(233, 218, 19)
        go(233, 170, 20, move=0)
        back(19)
        back(14)
        go(343, 193, 3)
        for _ in range(2):
            go(337, 154, 3, tokens=103+bool(frames))
        back(14)
        go(233, 279, 4)
        go(233, 301, 4, timing=1)
        time.sleep(.5)
        left = go(233, 301, 4, timing=0)["remaining"]
        assert 0 < left < 60000
        if minute:
            tap(233, 301)
            ui.back()
            ui.status(app="home")
            time.sleep(left/1000+1)
            launch("pet")
            ui.status(timing=0, remaining=0, minutes=1)
            go(351, 337, 14)
            go(343, 193, 3)
            for _ in range(2):
                go(337, 253, 3, tokens=105+bool(frames))
        back(14)
        go(343, 279, 1)
        go(151, 306, 1, eggs=1)
        go(315, 306, 0, hatched=2, eggs=0)
        print("PASS hatch, rhythm, fast tap guard, locked dex, focus, exchange", flush=True)

        start = fixture()
        if minute and frames:
            time.sleep(2.9)
        go(233, 44, 30, nickname=0)
        capture("rename")
        tap(83, 145)
        tap(123, 319)
        tap(83, 145)
        go(314, 380, 0, nickname=128)
        go(233, 44, 30)
        tap(233, 319)
        go(152, 380, 0, nickname=128)
        capture("room")
        go(233, 150, 9)
        capture("stats")
        go(309, 380, 29, sheets=12, sheet=0)
        capture("switch")
        ui.drag(330, 190, 111, 190)
        ui.status(screen=29, sheet=1)
        go(320, 151, 9, current=1, slot=1, nickname=0)
        go(309, 380, 29, sheet=1)
        ui.drag(100, 190, 345, 190)
        go(146, 151, 9, current=0, slot=0, nickname=128)
        for page in (17, 16, 15, 9):
            ui.drag(340, 218, 120, 218)
            ui.status(screen=page)
        go(233, 313, 16)
        capture("base")
        back(9)
        go(110, 313, 17)
        capture("skills")
        go(145, 247, 20)
        capture("detail")
        go(152, 380, 17)
        back(9)
        go(356, 313, 15)
        capture("training")
        go(145, 382, 12)
        cost = start["tokens"]-5000
        assert go(312, 320, 15, tokens=cost)["nature"] != start["nature"]
        go(210, 194, 12)
        go(312, 320, 15, spent=100, tokens=cost-100)
        go(311, 382, 9)
        go(152, 380, 0)
        go(351, 337, 14)
        capture("bag")
        go(123, 193, 2)
        capture("book")
        go(338, 381, 2, sheet=1)
        capture("festive")
        go(128, 381, 2, sheet=0)
        go(150, 193, 10)
        capture("list")
        go(320, 151, 9, slot=1, shiny=1)
        go(356, 313, 15)
        go(233, 163, 12)
        go(312, 320, 15, spent=100, tokens=cost-200)
        go(311, 382, 9)
        go(152, 380, 0)
        capture("shiny")
        go(351, 337, 14)
        go(123, 279, 8, male=0, female=1)
        capture("nest")
        go(156, 198, 22)
        capture("pick")
        go(146, 221, 8, male=2)
        go(156, 198, 22)
        go(146, 151, 8, male=0)
        go(314, 380, 12)
        capture("confirm")
        go(154, 320, 8, born=0, count=6, tokens=cost-200)
        go(314, 380, 12)
        go(312, 320, 9, born=1, count=5, tokens=cost, spent=0, level=1, skill0=0, skill1=255, nickname=0)
        go(152, 380, 0)
        print("PASS radar, train, roster, nest, refund and starter", flush=True)

        for grade, price in enumerate([100, 100000, 10000000]):
            trial = fixture()
            go(351, 337, 14)
            go(343, 279, 1)
            go(292, 54, 1)
            go(121+112*grade, 115, 1, grade=grade)
            if grade==1:
                capture("lottery")
            draw = go(151, 306, 20, tokens=trial["tokens"]-price, books=1)
            m=draw["move"]
            assert m>0 and draw["seen"] & (1 << m)
            go(314, 380, 18)
            go(233, 130, 20, move=m)
            go(152, 380, 18)
            go(233, 381, 1, grade=grade, drawing=1)
            go(315, 306, 18)
            go(233, 381, 1, grade=grade, drawing=1)
            back(14)
            back(0)
            if m not in [trial["skill"+str(i)] for i in range(4)]:
                go(233, 150, 9)
                go(110, 313, 17)
                go(145, 247, 20)
                go(314, 380, 18)
                go(233, 130, 20, move=m)
                go(314, 380, 12)
                go(154, 320, 20, books=1)
                go(314, 380, 12)
                go(312, 320, 17, skill0=m, books=0)
        print("PASS three skill pools, inventory, cancel and equip", flush=True)
        fixture()
        go(115, 337, 23)
        go(233, 280, 25)
        capture("pvp")
        back(23)
        go(233, 191, 24)
        go(233, 191, 26)
        capture("maps")
        for i in range(6):
            encounter = go(146+i%2*174, 151+i//2*70, 5, round=0)
            assert [1,5,13,25,43,68][i] <= encounter["foelevel"] <= [4,12,24,42,67,99][i]
            back(26)
        encounter = go(146, 151, 5)
        capture("arena")
        go(145, 247, 5, round=1, pp=encounter["pp"]-1)
        result = play()
        assert result["earned"] and result["xp"]==result["earned"] and result["wins"]==102
        back(26)
        back(24)
        go(233, 280, 27)
        go(233, 120, 27, gyms=0)
        go(125, 120, 5, foelevel=4)
        assert play()["gyms"]==1
        back(27)
        capture("gyms")
        back(24)
        back(23)
        back(0)
        go(351, 337, 14)
        go(233, 193, 6)
        capture("awards")
        go(292, 54, 28, gyms=1)
        capture("badges")
        go(174, 54, 6)
        for _ in range(2):
            tap(338, 381)
        go(150, 274, 13, sheet=2)
        back(6)
        back(14)
        go(123, 193, 2)
        go(292, 54, 19)
        go(338, 381, 19, sheet=1)
        capture("dex")
        for grade in (1, 2, 0):
            go(121+112*grade, 115, 19, grade=grade, sheet=0)
        go(174, 54, 2)
        go(150, 193, 10)
        go(146, 221, 9, slot=2, level=11)
        go(152, 380, 0)
        go(115, 337, 23)
        go(233, 191, 24)
        go(233, 191, 26)
        go(146, 151, 5)
        assert play()["screen"]==21
        capture("lesson")
        go(145, 247, 12, level=12, learn=4)
        go(312, 320, 9, skill0=4, learn=255)
        print("PASS PVP placeholder, wild encounters, PP, XP, gyms, badges, lesson", flush=True)

        fixture()
        ui.status(full=0, rate=10, fraction=0)
        for grade, price in [(1,100000), (2,10000000)]:
            go(351, 337, 14)
            go(343, 279, 1)
            ui.tap(233 if grade==1 else 345, 115)
            balance = ui.status(grade=grade)["tokens"]
            ui.tap(151, 306)
            ui.status(tokens=balance-price)
            ui.tap(315, 306)
            pending = ui.status(screen=11, valid=1)["pending"]
            assert pending<12
            if grade==1:
                capture("overflow")
                ui.tap(233, 381)
                ui.tap(312, 320)
                table = Path(__file__).resolve().parents[1] / "docs/ai/pets.csv"
                with table.open(encoding="utf-8-sig", newline="") as source:
                    tier = list(csv.reader(source))[pending+1][2]
                refund = {"普通":50, "稀有":50000, "史诗":5000000}[tier]
                ui.status(tokens=balance-price+refund//10, pending=12, fraction=0)
            else:
                ui.tap(320, 291)
                ui.tap(312, 320)
                ui.status(current=pending, slot=5, count=6, tokens=balance-price, pending=12)
        print("PASS 6 slots, salvage, replacement, rare and epic pricing", flush=True)
    finally:
        if ui.status()["app"]=="home":
            launch("pet")
        ui.exchange("PET NORMAL", "PET MODE")
        ui.restore_date(initial["date"])
        ui.status(trial=0, valid=1, **{k:before[k] for k in
                  ("owned","tokens","eggs","rare","epic","current","slot","wins","minutes","born","knocks","books","seen","level","xp","gyms","skill0","skill1","skill2","skill3")})
        ui.back()
    print("PASS restored", ui.status(app="home",errors=0,order=initial["order"],exit=old))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port")
    parser.add_argument("--frames",type=Path)
    parser.add_argument("--minute",action="store_true")
    args=parser.parse_args()
    if args.frames:
        args.frames.mkdir(parents=True,exist_ok=True)
    with board_port(args.port) as port:
        exercise(Desktop(port),args.frames,args.minute)
