#!/usr/bin/env bash
# App A's boats and their verdicts, worked out apart from the app (no GPU): bash cover112.sh > cover112.out
set -eu
D=$(cd "$(dirname "$0")" && pwd); C=${COURSE:-/home/you/gpud-course}; B=$(mktemp -d)
g++ -std=c++20 -O1 -I "$C/frg/include" -I "$C/frg/third_party" "$D/cover112.cpp" -o "$B/cover112"
"$B/cover112"
rm -rf "$B"
