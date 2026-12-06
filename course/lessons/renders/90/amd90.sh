#!/usr/bin/env bash
# Reads amd-90b-24nov.png, the learner's capture, which stays in the maintainers' folder beside this script.
# Lesson 90, App B: the learner's capture of App B WITHOUT the x-axis cap, on an AMD Radeon RX 9070 XT under Windows
# (run of 24 November, "AMD proprietary driver, 26.10.1 (LLPC)"), checked here against App B's spec.
#   bash amd90.sh > amd90.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
COURSE=/home/you/gpud-course
cd "$COURSE" && ./shadertool.sh --check-image "$HERE/amd-90b-24nov.png" --spec Apps/90b/expected.spec
echo "exit: $?"
