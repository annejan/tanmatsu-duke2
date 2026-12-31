#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
#
# Everything that can be tested without the badge: the same game and port code
# on a PC, with the address and undefined-behaviour sanitizers, on a clock that
# jumps. About a minute.
#   tools/tests/run.sh <folder with NUKEM2.CMP and NUKEM2.F1 to F5> [work folder]
set -uo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
data=$(realpath "$1")
work=${2:-$(mktemp -d)}
mkdir -p "$work" || exit 1
export DKHOST_FAST=1 ASAN_OPTIONS=detect_leaks=0
failed=0

cmake -S "$root/host" -B "$root/build-asan" -DSANITIZE=ON > "$work/cmake.log" && make -C "$root/build-asan" -j2 > "$work/make.log" 2>&1 || {
    tail -20 "$work/make.log"
    exit 1
}
game=$root/build-asan/dkhost

# name, a text for grep -E and how often it must be in the log
check() {
    local n
    n=$(grep -cE "$2" "$work/$1.log")
    if [ "$n" -lt "$3" ] || grep -qE 'runtime error|Sanitizer|NOT saved|could not' "$work/$1.log"; then
        echo "$1: FAILED ($n of $3: $2), see $work/$1.log"
        failed=1
    else
        echo "$1: ok ($n)"
    fi
}
for s in play tour demo; do
    rm -rf "${work:?}/$s"
    "$game" "$data" "$work/$s" 2000 "$root/tools/autotest/$s.txt" > "$work/$s.log" 2>&1 || failed=1
done
check play 'Saved in place 1: test|Episode 1 level 2' 2
check tour 'Episode [1-4] level [1-8]' 32
check demo 'Episode 5 level [1-4]' 4
"$root/tools/tests/cut_saves.py" "$game" "$data" "$work/cuts" || failed=1
"$root/tools/tests/random_keys.py" "$game" "$data" "$work/keys" 1 60 || failed=1
# Quick taps: in the options, two presses down and A, all in one moment, must do
# what slow ones do (another kind of effects; a key held for 300 ms repeats), with the pad and with the keys.
taps() {
    {
        for t in $(seq 8000 1000 23000); do echo "$t key 57"; done
        echo "27000 key 59"
        local t=30000 what
        for what in "${@:3}"; do echo "$t $what"; t=$((t + $2)); done
        echo "34000 quit"
    } > "$work/taps-$1.txt"
    rm -rf "${work:?}/taps-$1"
    "$game" "$data" "$work/taps-$1" 60 "$work/taps-$1.txt" > "$work/taps-$1.log" 2>&1 || failed=1
}
taps none 0
taps slow 100 'pad 2048' 'pad 0' 'pad 2048' 'pad 0' 'pad 1' 'pad 0'
taps pad 0 'pad 2048' 'pad 0' 'pad 2048' 'pad 0' 'pad 1' 'pad 0'
taps keys 0 'down 80' 'up 80' 'down 80' 'up 80' 'down 28' 'up 28'
if ! cmp -s "$work/taps-none/NUKEM2.-GT" "$work/taps-slow/NUKEM2.-GT" &&
    cmp "$work/taps-slow/NUKEM2.-GT" "$work/taps-pad/NUKEM2.-GT" &&
    cmp "$work/taps-slow/NUKEM2.-GT" "$work/taps-keys/NUKEM2.-GT"; then
    echo "quick taps: ok"
else
    echo "quick taps: FAILED, see $work/taps-*"
    failed=1
fi
# settings.txt at the start, the volume that the game then starts with (-1: the
# launcher's) and the file after the quit
printf '1000 quit\n' > "$work/quit.txt"
settings() {
    rm -rf "${work:?}/settings" && mkdir "$work/settings"
    [ -z "$2" ] || printf "$2" > "$work/settings/settings.txt"
    for _ in 1 2; do "$game" "$data" "$work/settings" 20 "$work/quit.txt" > "$work/settings.log" 2>&1 || failed=1; done
    if grep -qx "host: volume $3" "$work/settings.log" && [ "$(cat "$work/settings/settings.txt")" = "$(printf "$4")" ]; then
        echo "settings, $1: ok"
    else
        echo "settings, $1: FAILED, see $work/settings"
        failed=1
    fi
}
settings 'no file' '' -1 'version 2\npicture 0'
settings "0.1.0's fixed volume" 'volume 100\npicture 1\n' -1 'version 2\npicture 1'
settings 'a volume set in 0.1.0' 'volume 80\npicture 0\n' 80 'version 2\nvolume 80\npicture 0'
settings 'silence' 'volume 0\npicture 0\n' 0 'version 2\nvolume 0\npicture 0'
settings '100 set in this version' 'version 2\nvolume 100\npicture 0\n' 100 'version 2\nvolume 100\npicture 0'
echo "$([ $failed = 0 ] && echo 'all ok' || echo 'FAILED'): $work"
exit $failed
