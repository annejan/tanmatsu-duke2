#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
#
# Writes the scripts of this folder: input for a run with nobody at the keys.
# Copy one to script.txt in the game's folder on the card (components/duke2/
# port/dk_script.h has the format). Take it away after the run.
#   tools/autotest/make.py
import os

SPACE, ENTER, ESC, UP, DOWN, LEFT, RIGHT, CTRL, ALT = 57, 28, 1, 72, 80, 75, 77, 29, 56
F1, F2, F3 = 59, 60, 61
P_A, P_B, P_Y, P_START, P_BACK, P_LB, P_RB = 1, 2, 8, 16, 32, 64, 128
P_UP, P_DOWN, P_LEFT, P_RIGHT = 1024, 2048, 4096, 8192


class Script:
    def __init__(self, name, about):
        self.name, self.t = name, 0
        self.lines = ["# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer", "# SPDX-License-Identifier: MIT", "#"]
        self.lines += ["# " + a for a in about] + ["# Written by make.py."]

    def at(self, ms, what):
        self.t += ms
        self.lines.append(f"{self.t} {what}")

    def key(self, ms, code):
        self.at(ms, f"key {code}")

    def hold(self, ms, code, how_long):
        self.at(ms, f"down {code}")
        self.at(how_long, f"up {code}")

    def pad(self, ms, buttons):
        self.at(ms, f"pad {buttons}")
        self.at(80, "pad 0")

    def shot(self, ms):
        self.at(ms, "shot")

    # Space goes through the first screens and the menus to level 1, and does
    # nothing there: so it does not matter how many first screens there are.
    def to_level_1(self):
        self.at(8000, f"key {SPACE}")
        for _ in range(15):
            self.key(1000, SPACE)

    def write(self):
        # The end is only for a game that does not leave by itself.
        self.at(3000, "quit")
        self.at(8000, "end")
        path = os.path.join(os.path.dirname(os.path.abspath(__file__)), self.name + ".txt")
        with open(path, "w") as f:
            f.write("\n".join(self.lines) + "\n")
        print(path, self.t // 1000, "s")


s = Script("play", ["play: level 1 with keys and with the gamepad, save, restore, the options, the",
                    "level's end (not in a release build), level 2, and the power button's quit."])
s.to_level_1()
s.shot(4000)
s.hold(500, RIGHT, 1800)
s.shot(300)
for _ in range(4):
    s.key(400, ALT)
s.at(200, f"down {RIGHT}")
for _ in range(6):
    s.hold(500, CTRL, 250)
    s.key(200, ALT)
s.shot(100)
s.at(500, f"up {RIGHT}")
s.key(500, F2)
s.shot(1200)
s.key(300, ENTER)
for c in (20, 18, 31, 20):  # test
    s.key(300, c)
s.shot(300)
s.key(300, ENTER)
s.shot(4000)
s.pad(500, P_LB)
s.shot(1500)
s.pad(300, P_A)
s.shot(5000)
s.at(300, f"pad {P_RIGHT}")
s.at(1500, f"pad {P_RIGHT | P_A}")
s.at(300, f"pad {P_RIGHT | P_B}")
s.shot(300)
s.at(700, "pad 0")
s.pad(500, P_Y)
s.shot(1500)
s.pad(300, P_BACK)
s.pad(2000, P_START)
s.shot(800)
s.pad(300, P_START)
s.at(1500, "test 1")
s.shot(8000)
for _ in range(12):
    s.key(1000, SPACE)
s.shot(5000)
s.write()

s = Script("tour", ["tour: the four episodes from the first level to the last, with their bonus", "screens, and the end of the last one. For a test build: a release build stays in level 1."])
s.to_level_1()
for episode in range(4):
    for level in range(8):
        s.at(5000, f"down {RIGHT}")
        for _ in range(4):
            s.key(500, ALT)
            s.hold(300, CTRL, 200)
        s.at(100, f"up {RIGHT}")
        s.shot(100)
        if level == 7 and episode == 3:
            break
        s.at(200, "test 1" if level < 7 else f"test {12 + episode}")
        for _ in range(14):
            s.key(1000, SPACE)
s.at(200, "test 3")
s.at(200, "test 1")
s.shot(6000)
for _ in range(16):
    s.key(1500, ENTER)
s.shot(1000)
s.write()

s = Script("demo", ["demo: nobody touches the game. The films and the story, then the recorded game", "of four levels: the log must name episode 5, level 1 to 4."])
s.at(8000, f"key {SPACE}")
for i in range(20):
    s.shot(28000)
s.write()
