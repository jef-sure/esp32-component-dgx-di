#!/usr/bin/env python3
"""
touch_check worked through with nobody at the computer: the program made by the Makefile run with no window, the mouse
played by a script of DGX (DGX_HOST_SCRIPT, docs/host-window-en.md of DGX), and what it tells in its log compared with
what was done to it. Three runs at the same time, each from the menu: the calibration, the gestures, the pad.

    make check                                  (or: python3 check.py build-host/touch_check build-host)

The mouse is one finger: the gestures and the tasks of the pad for more are left out by the program itself. The
places are those of the computer's board (main/board_computer.c), a glass of 480x272, 95x54 mm, and of the pages of
main/touch_check.c on it: a page laid out anew there is laid out anew here.
"""
import math
import os
import re
import subprocess
import sys

W, H, MM_W, MM_H = 480, 272, 95, 54
BUTTONS_Y = H - 8 - 28  # the row of buttons at the bottom of a page: 56 high, 8 above the edge
MENU = {"calibration": 83, "gestures": 239, "pad": 395}  # its three buttons across
GO_ON = (W // 2, BUTTONS_Y)
SHIFT = (4, 3)  # the mouse of the calibration beside each target by so much: what it has to find and take away


class Script:
    """The steps of a mouse, one after another, each at its time in ms after the window was made."""

    def __init__(self, page):
        self.at, self.lines = 1500, []  # the program started, its menu shown
        self.tap(MENU[page], BUTTONS_Y)

    def step(self, what):
        self.lines.append(f"{self.at} mouse {what}")

    def wait(self, ms):
        self.at += ms

    def press(self, x, y, ms):
        """down at a place for so long, then up"""
        self.step(f"down {round(x)} {round(y)}")
        self.wait(ms)
        self.step("up")

    def drag(self, points, ms):
        """down at the first of the points, along them for so long, a while at the last, up"""
        self.step("down %d %d" % tuple(map(round, points[0])))
        for x, y in points[1:]:
            self.wait(ms // len(points))
            self.step(f"move {round(x)} {round(y)}")
        self.wait(60)
        self.step("up")

    def tap(self, x, y):
        """a button clicked, and the next page there: the program waits 300 ms for no finger first"""
        self.press(x, y, 120)
        self.wait(900)


def line(x0, y0, x1, y1, steps=15):
    return [(x0 + (x1 - x0) * i / steps, y0 + (y1 - y0) * i / steps) for i in range(steps + 1)]


def calibration():
    s = Script("calibration")
    s.tap(*GO_ON)
    x, y = (34, 240, 445), (34, 136, 237)  # the targets an eighth of the smaller side in from the edges, and the middles
    order = ((0, 0), (2, 0), (2, 2), (0, 2), (1, 0), (2, 1), (1, 2), (0, 1), (1, 1))
    for _ in range(3):
        for i, j in order:
            s.press(x[i] + SHIFT[0], y[j] + SHIFT[1], 650)  # taken after 100 ms, its place for 400
            s.wait(500)
        s.wait(1500)  # the rings of the round shown
    s.tap(*GO_ON)
    s.drag(line(120, 120, 360, 150), 400)  # the trace of the finger, then: under the finger
    s.wait(300)
    s.tap(122, BUTTONS_Y)
    return s


def check_calibration(log):
    made = re.findall(r"RESULT calibration: (.*)", log)
    if not made:
        return ["no calibration made"]
    number = lambda name: int(re.search(rf"\.{name} = (-?\d+)", made[-1]).group(1))
    wrong = []
    if number("flags") != 0 or number("rounds") != 3 or not number("knots_x") or not number("knots_y"):
        wrong.append(f"the glass as it lies, three rounds, points along both axes: not in {made[-1]}")
    if not 10 * max(SHIFT) - 5 <= number("off_tenths") <= 10 * max(SHIFT) + 5 or number("left_tenths") > 5:
        wrong.append(f"the mouse {max(SHIFT)} pixels beside the targets: {number('off_tenths') / 10} found, {number('left_tenths') / 10} left")
    if "RESULT the trace under the finger" not in log:
        wrong.append("the trace of the finger not told")
    return wrong


def gestures():
    s = Script("gestures")
    s.tap(*GO_ON)
    # the arrows of gestures[] of touch_check.c, in thousandths of the display; the long press a place alone
    for g in ((500, 4, 500, 420), (500, 996, 500, 580), (4, 650, 350, 650), (996, 650, 650, 650), (500, 780, 500, 400),
              (500, 400, 500, 780), (700, 620, 300, 620), (300, 620, 700, 620), (500, 620)):
        p = [v * ((H if i % 2 else W) - 1) / 1000 for i, v in enumerate(g)]
        if len(p) == 2:
            s.press(*p, 900)
        else:
            s.drag(line(*p), 300)
        s.wait(2100)  # the verdict 1200 ms, no finger for 300, the next one drawn
    return s


def check_gestures(log):
    wrong = [] if "RESULT gestures: 9 of 9" in log else ["not 9 of 9: " + (re.findall(r"RESULT gestures: .*", log) or ["no result"])[-1]]
    return wrong + [t for t in re.findall(r"gesture \d+ \(.*", log) if "try" in t and "try 1: ok" not in t]


def pad():
    s = Script("pad")
    s.tap(*GO_ON)
    mm = lambda x, y: (x * W / MM_W, H - y * H / MM_H)  # millimetres from the left and from the bottom
    cx, cy = mm(17, 17)
    arm = 9 * W / MM_W  # out on an arm of the cross, whose radius is 13 mm
    held = ((cx, cy - arm), (cx, cy + arm), (cx - arm, cy), (cx - arm * 0.8, cy + arm * 0.8), mm(MM_W / 2 + 12, 8), mm(MM_W / 2 - 12, 8))
    for place in held:
        s.press(*place, 900)  # held 300 ms to count, "done" shown for 900 from then
        s.wait(1100)
    s.drag([(cx + arm * math.sin(a * math.pi / 12), cy - arm * math.cos(a * math.pi / 12)) for a in range(26)], 1000)
    s.wait(1100)
    return s


def check_pad(log):
    wrong = [] if "RESULT pad: 7 of 7" in log else ["not 7 of 7: " + (re.findall(r"RESULT pad.*", log) or ["no result"])[-1]]
    return wrong + [t for t in re.findall(r"pad task \d+: .*", log) if "ok" not in t and "left out" not in t]


def main(program, work):
    runs = []
    for make, check in ((calibration, check_calibration), (gestures, check_gestures), (pad, check_pad)):
        s, name = make(), make.__name__
        script, log = (os.path.join(work, f"check-{name}.{end}") for end in ("script", "log"))
        with open(script, "w") as f:
            f.write("\n".join(s.lines) + "\n")
        env = {**os.environ, "SDL_VIDEODRIVER": "dummy", "DGX_HOST_SCRIPT": script, "DGX_HOST_QUIT_MS": str(s.at + 1500)}
        with open(log, "w") as f:
            runs.append((name, check, log, s.at, subprocess.Popen([program], env=env, stdout=f, stderr=subprocess.STDOUT)))
    failed = False
    for name, check, log, ms, run in runs:
        try:
            code = run.wait(timeout=ms / 1000 + 60)
        except subprocess.TimeoutExpired:
            run.kill()
            code = "none, it did not end"
        with open(log, errors="replace") as f:
            wrong = check(f.read())
        if code:
            wrong.append(f"the exit code: {code}")
        failed = failed or bool(wrong)
        print(f"{name}: " + ("ok" if not wrong else "FAILED, " + "; ".join(wrong) + f" (its log: {log})"))
    sys.exit(failed)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(os.path.abspath(sys.argv[1]), sys.argv[2])
