#!/usr/bin/env bash
# Lesson 152: every region check's value in each step's picture, as the app simulation captured it (the course's
# lessons/images/152a-step-K.png and 152b-step-K.png), read as RunApps reads a region (regions.py). The page's "What you
# see now" quotes these for checks that pass, which RunApps' own output does not print.
# bash steps.sh COURSE > steps.out   (COURSE: the course folder; it runs nothing on the GPU)
set -eu
HERE=$(cd "$(dirname "$0")" && pwd); C=$1
for k in 8 9 10 11 12 13; do
    echo "step $k (152a): $(python3 "$HERE/regions.py" "$C/Apps/152a/expected.spec" "$C/lessons/images/152a-step-$k.png")"
done
for k in 14 15 16 17 18 19; do
    echo "step $k (152b): $(python3 "$HERE/regions.py" "$C/Apps/152b/expected.spec" "$C/lessons/images/152b-step-$k.png")"
done
echo "steps exit 0"
