#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
#
# Random keys in each of the 32 levels, on the PC, from a fixed seed. The
# levels are reached with saved games that this script makes.
#   tools/tests/random_keys.py <dkhost> <data folder> <work folder> <seed> <seconds a level>
import os
import random
import shutil
import struct
import subprocess
import sys

exe, data, work, seed, secs = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4]), int(sys.argv[5])
KEYS = [77] * 5 + [75] * 3 + [72] * 2 + [80] + [29] * 5 + [56] * 6  # right, left, up, down, jump, fire
bad = 0
for episode in range(4):
    for level in range(8):
        out = os.path.join(work, f"{episode + 1}{level + 1}")
        shutil.rmtree(out, ignore_errors=True)
        os.makedirs(out)
        weapon = (level + seed) % 4
        with open(os.path.join(out, "NUKEM2.-S1"), "wb") as f:
            f.write(struct.pack("<8H", weapon, 9, 64 if weapon == 3 else 32, 1 + (level + seed) % 3, episode, level, 0, 0))
            f.write(bytes(30) + struct.pack("<I", 1000))
        with open(os.path.join(out, "NUKEM2.-NM"), "wb") as f:
            f.write(b"level".ljust(144, b"\0"))
        r = random.Random(seed * 100 + episode * 8 + level)
        t, lines, down = 0, [], set()

        def e(ms, what):
            global t
            t += ms
            lines.append(f"{t} {what}")

        for _ in range(12):
            e(1000, "key 57")
        e(6000, "key 61")
        e(1500, "key 28")
        e(4000, "shot")
        end = t + secs * 1000
        while t < end:
            k = r.choice(KEYS)
            if k in down:
                e(r.randint(20, 300), f"up {k}")
                down.discard(k)
            else:
                e(r.randint(20, 300), f"down {k}")
                down.add(k)
                if k in (75, 77) and 152 - k in down:
                    e(5, f"up {152 - k}")
                    down.discard(152 - k)
        e(10, "shot")
        e(10, "end")
        script = os.path.join(out, "script.txt")
        with open(script, "w") as f:
            f.write("\n".join(lines) + "\n")
        env = dict(os.environ, DKHOST_FAST="1", ASAN_OPTIONS="detect_leaks=0")
        p = subprocess.run([exe, data, out, "100000", script], env=env, capture_output=True, text=True, errors="replace")
        log = p.stdout + p.stderr
        with open(os.path.join(out, "log.txt"), "w") as f:
            f.write(log)
        os.remove(os.path.join(out, "sound-44100-s16-stereo.raw"))
        name = f"Episode {episode + 1} level {level + 1},"
        if p.returncode != 0 or name not in log or "runtime error" in log or "Sanitizer" in log:
            bad += 1
            print(name, "FAILED, see", out)
print("random keys:", 32 - bad, "of 32 levels ok")
sys.exit(bad != 0)
