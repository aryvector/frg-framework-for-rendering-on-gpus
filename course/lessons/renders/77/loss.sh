#!/usr/bin/env bash
# Lesson 77: what the two loss panels of the finished App A measure, in shadertool's own words. The picture is the
# simulation's capture of the finished app (the page's own picture of Step 12); the two checks are App A's, with ranges
# no picture can meet, so that shadertool prints what it measured.   bash loss.sh > loss.out
set -eu
C=${1:-/home/you/gpud-course}
S=$(mktemp)
grep -E '^(lesson|render) ' "$C/Apps/77a/expected.spec" > "$S"
cat >> "$S" <<'SPEC'

region 288 184 496 312 mean 2 3
title the mean of the packed row's loss panel (asked for 2 to 3, so that it is printed)

region 288 352 496 480 spread 2 3
title the spread of the BC1 row's loss panel (asked for 2 to 3, so that it is printed)
SPEC
"$C/shadertool/build/shadertool" --check-image "$C/lessons/images/77a-step-12.png" --spec "$S" 2>&1 | grep -v '^ *hint' || true
rm -f "$S"
