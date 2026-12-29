#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
#
# A power cut at every byte of a save, and a card that is full, on the PC.
#   tools/tests/cut_saves.py <dkhost> <folder with NUKEM2.CMP> <empty work folder>
# The save goes to DUKE2-S1.NEW first and to NUKEM2.-S1 after that. For every
# length at which either file can be cut off, the game starts again: it must
# have the old save or the new one, whole.

import os
import resource
import shutil
import signal
import struct
import subprocess
import sys

exe, data, work = sys.argv[1:4]
OLD = struct.pack("<8H", 0, 9, 32, 1, 0, 1, 0, 0) + bytes(30) + struct.pack("<I", 1111)


def run(folder, script, full=False):
    path = os.path.join(folder, "script.txt")
    with open(path, "w") as f:
        f.write(script)

    def limit():
        signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
        resource.setrlimit(resource.RLIMIT_FSIZE, (0, 0))

    env = dict(os.environ, DKHOST_FAST="1", ASAN_OPTIONS="detect_leaks=0")
    p = subprocess.run([exe, data, folder, "1000", path], env=env, capture_output=True, text=True, errors="replace",
                       preexec_fn=limit if full else None)
    return p.stdout + p.stderr


def fresh(name):
    folder = os.path.join(work, name)
    shutil.rmtree(folder, ignore_errors=True)
    os.makedirs(folder)
    return folder


def put(folder, name, content):
    if content is not None:
        with open(os.path.join(folder, name), "wb") as f:
            f.write(content)


def get(folder, name):
    try:
        with open(os.path.join(folder, name), "rb") as f:
            return f.read()
    except FileNotFoundError:
        return None


# The .NEW file as the port writes it: from a run that cannot write the file
# after it.
def whole_new():
    folder = fresh("make")
    os.mkdir(os.path.join(folder, "NUKEM2.-S1"))  # the second write fails
    run(folder, SAVE)
    n = get(folder, "DUKE2-S1.NEW")
    assert n is not None and len(n) == 62, "no DUKE2-S1.NEW"
    return n


def steps(*lines):
    t, out = 0, []
    for ms, what in lines:
        t += ms
        out.append(f"{t} {what}")
    return "\n".join(out) + "\n"


START = [(1000, "key 28")] * 7 + [(1500, "key 28"), (1500, "key 28")]
SAVE = steps(*START, (6000, "key 60"), (900, "key 28"), (500, "key 30"), (500, "key 28"), (3000, "shot"), (100, "end"))
QUIT = steps((300, "end"))

new = whole_new()
NEW = new[:50]
bad = 0
for k in range(len(new) + 1):
    folder = fresh("cut")
    put(folder, "NUKEM2.-S1", OLD)
    put(folder, "DUKE2-S1.NEW", new[:k])
    run(folder, QUIT)
    want = NEW if k == len(new) else OLD
    if get(folder, "NUKEM2.-S1") != want or get(folder, "DUKE2-S1.NEW") is not None:
        bad += 1
        print("first file cut at", k, "FAILED")
for k in [None] + list(range(len(NEW) + 1)):
    folder = fresh("cut")
    put(folder, "NUKEM2.-S1", None if k is None else NEW[:k])
    put(folder, "DUKE2-S1.NEW", new)
    run(folder, QUIT)
    if get(folder, "NUKEM2.-S1") != NEW or get(folder, "DUKE2-S1.NEW") is not None:
        bad += 1
        print("second file cut at", k, "FAILED")
print("cut at", len(new) + len(NEW) + 3, "places,", bad, "failed")

folder = fresh("full")
put(folder, "NUKEM2.-S1", OLD)
put(folder, "NUKEM2.-NM", b"old game".ljust(144, b"\0"))
# The limit is on a file's size: every write fails, as on a full card.
log = run(folder, SAVE, full=True)
ok = get(folder, "NUKEM2.-S1") == OLD and get(folder, "NUKEM2.-NM").startswith(b"old game") and "could not be written" in log
print("full card:", "the old save is whole" if ok else "FAILED")
sys.exit(bad != 0 or not ok)
