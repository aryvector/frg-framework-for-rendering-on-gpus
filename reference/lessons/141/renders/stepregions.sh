#!/usr/bin/env bash
# Lesson 141: every region check's value, passing or not, in each step's capture that the app simulation kept
# (lessons/images/141a-step-K.png, 141b-step-K.png, made by appsim.py with the answer at that step): bash stepregions.sh COURSE > stepregions.out
set -eu
D=$(cd "$(dirname "$0")" && pwd)
for f in "$1"/lessons/images/141[ab]-step-*.png; do
    n=$(basename "$f" .png); app=${n%%-step-*}
    echo "$n: $(python3 "$D/regions.py" "$1/Apps/$app/expected.spec" "$f")"
done
