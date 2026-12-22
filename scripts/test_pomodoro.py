"""Exercise the 1.75C bench build over USB. Test edits stay in RAM."""
import argparse
import time

import serial


def check(values, **expected):
    for key, value in expected.items():
        if values.get(key) != value:
            raise AssertionError(f"Expected {key}={value}, got {values}")


def receive(port, prefix, timeout=3):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        line = port.readline().decode("ascii", errors="replace").strip()
        if not line:
            continue
        print(line, flush=True)
        if line.startswith(("SAVE_FAILED", "Guru Meditation", "TOUCH ")):
            raise RuntimeError(f"Unexpected event during test: {line}")
        if line.startswith(prefix + " "):
            fields = dict(item.split("=", 1) for item in line.split() if "=" in item)
            return {k: int(v) if v.isdecimal() else v for k, v in fields.items()}
    raise TimeoutError(f"No {prefix} from {port.port}")


def exercise(port):
    def command(key, event="button", **expected):
        port.write(key.encode("ascii"))
        state = receive(port, "TIMER " + event)
        check(state, **expected)
        return state

    initial = command("?", "status", run=0, test=0)
    board = receive(port, "BOARD")
    check(board, screen=1, touch="CST9217", nvs=1, imu=1)
    try:
        command("T", "test", test=1, phase=0, left=5000, done=0)
        command("4", total=65000)
        command("2", total=5000)
        command("3", run=1)
        time.sleep(1)
        paused = command("3", run=0)
        if not 3200 < paused["left"] < 4500:
            raise AssertionError("Unexpected time remaining after pause")
        time.sleep(0.5)
        command("?", "status", run=0, left=paused["left"])
        command("3", run=1)
        time.sleep(0.5)
        command("1", run=0, left=5000)
        for i, phase in enumerate([1, 0, 1, 0, 1, 0, 2, 0], 1):
            start = command("3", run=1, test=1)
            end = receive(port, "TIMER timeout", timeout=7)
            check(end, run=0, phase=phase, left=5000, rounds=((i + 1) // 2) % 4, done=i)
            elapsed = (end["up"] - start["up"]) % (2**32)
            if abs(elapsed - 5000) > 150:
                raise AssertionError(f"Expected 5000 ms, got {elapsed} ms")
        command("3", run=1)
        command("5", phase=1, run=0, rounds=1, done=8)
        command("5", phase=0, run=0, rounds=1, done=8)
    finally:
        restored = command("N", "normal", test=0)
    check(restored, **{k: v for k, v in initial.items() if k != "up"})
    command("?", "status", test=0)
    final = receive(port, "BOARD")
    check(final, screen=1, touch="CST9217", nvs=1, imu=1)
    if final["ticks"] == board["ticks"]:
        raise AssertionError("No motion timestamp change")
    print("PASS: timer controls, 8 real timeouts, skip, restored session and board status")


def board_port(name):
    # Match monitor_dtr/monitor_rts. On the S3 USB-JTAG port, releasing
    # both asserted lines on close can reset the running application.
    connection = serial.Serial(port=None, baudrate=115200, timeout=0.25, write_timeout=1)
    connection.dtr = True
    connection.rts = False
    connection.port = name
    return connection


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", help="USB serial port, e.g. COM9")
    args = parser.parse_args()
    with board_port(args.port) as connection:
        time.sleep(0.25)
        connection.reset_input_buffer()
        exercise(connection)
