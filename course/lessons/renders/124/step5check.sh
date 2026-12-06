#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
# Lesson 124, Step 5: the plan's check on the plans measured there: bash step5check.sh COURSE > step5check.out
# COURSE is the course folder (its frg/include and frg/src/RayTracing/Pch.hpp); the code is the lesson's answer file.
set -eu
D=$(cd "$(dirname "$0")" && pwd); C=${1:?the course folder}; B=$(mktemp -d)
g++ -std=c++20 -O1 -Wall -Wextra -I "$C/frg/include" -I "$C/frg/src/RayTracing" "$D/step5check.cpp" \
    "${MAINTAINERS}/lessons/124/answer/src/RayTracing/HitRecordPlan.cpp" -o "$B/s5"
"$B/s5"
rm -rf "$B"
