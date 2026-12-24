"""USB checks for the feeding, income, sorting and festival screens using a RAM-only save."""
import argparse
import time
from pathlib import Path
from test_desktop import Desktop, board_port, center


def exercise(ui, frames=None):
    if not __debug__:
        raise RuntimeError("Run with assertions enabled")
    start = ui.status()
    if start['app'] == 'home':
        ui.tap(*center(start['apps'], start['order'].split(',').index('pet')))
    real = ui.status(app='pet', trial=0, valid=1, timing=0)
    if not real['date']:
        raise RuntimeError("Set the board date first so the test can restore it")

    def tap(x, y, page, **values):
        ui.tap(x, y)
        return ui.status(screen=page, trial=1, valid=1, **values)

    def capture(name):
        if frames:
            time.sleep(.15)
            ui.frame(frames / (name + '.rgb'))

    ui.exchange('PET TEST', 'PET MODE')
    try:
        ui.status(trial=1)
        ui.exchange('PET FIXTURE', 'PET DATA')
        ui.status(current=0, rate=10)
        tap(233, 180, 9)
        tap(309, 380, 29, sort=2, desc=0)
        for key in (3, 0, 1, 2):
            tap(177, 88, 29, sort=key, sheet=0)
            tap(307, 88, 29, desc=1)
            if key in (3, 1):
                capture('total' if key == 3 else 'quality')
            tap(307, 88, 29, desc=0)
        tap(146, 151, 9, current=0, slot=0)
        tap(152, 380, 0)
        ui.exchange('DATE 20261225120000', 'DATE OK')
        tap(373, 206, 32)
        time.sleep(.6)
        tap(128, 305, 32, food=109)
        capture('rice')
        for full, rate in [(20, 50), (40, 50), (60, 80), (80, 100), (100, 150)]:
            tap(314, 380, 32, full=full, rate=rate, love=0, tries=0)
            time.sleep(2.52)
            status = ui.status(phase=2)
            print('satiety, rate, frames, gap(ms)', full, rate, status['mealframes'], status['mealgap'], flush=True)
        tap(338, 305, 32, food=0, qty=15)
        capture('full')
        tap(314, 380, 32, qty=15, full=100, love=0, phase=2)
        tap(152, 380, 32)
        time.sleep(.6)
        money = tap(233, 337, 36, knocks=999)['tokens']
        tap(233, 191, 7)
        time.sleep(.35)
        tap(155, 230, 7, knocks=1000, base=2, tokens=money+1, fraction=50)
        time.sleep(.36)
        tap(155, 230, 7, knocks=1001, base=2, tokens=money+4, fraction=50)
        time.sleep(1.68)
        capture('drum')
        tap(233, 381, 36)
        tap(233, 381, 0)
        capture('room')
        tap(351, 337, 14)
        tap(343, 279, 1)
        cash = tap(233, 54, 42, dress=0, pool=16)['tokens']
        capture('pet')
        tap(278, 136, 42, dress=1)
        capture('outfits')
        for _ in range(3):
            cash -= 888
            tap(233, 318, 42, tokens=cash, current=0, hatched=72)
        tap(233, 318, 42, tokens=cash)
        tap(354, 128, 42, pool=17, dress=1)
        tap(188, 136, 42, dress=0)
        prize = tap(233, 318, 0, tokens=cash-10000)
        assert prize['current'] in (59, 60, 61)
        print('PASS sorting, moods, full guard, 1000/1001 and Christmas/New Year pools')
    finally:
        ui.exchange('PET NORMAL', 'PET MODE')
        ui.restore_date(real['date'])
        ui.status(trial=0, valid=1, errors=0, **{k: real[k] for k in
                  ('current','slot','knocks','books','wins','tokens','seen','level','xp','gyms','date','screen')})
        if start['app'] == 'home':
            ui.back()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('port')
    parser.add_argument('--frames', type=Path)
    args = parser.parse_args()
    if args.frames:
        args.frames.mkdir(parents=True, exist_ok=True)
    with board_port(args.port) as port:
        exercise(Desktop(port), args.frames)
