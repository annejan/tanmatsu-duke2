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
echo "$([ $failed = 0 ] && echo 'all ok' || echo 'FAILED'): $work"
exit $failed
