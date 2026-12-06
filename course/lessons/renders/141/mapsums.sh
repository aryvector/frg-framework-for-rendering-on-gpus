#!/usr/bin/env bash
# Lesson 141, App B's map on the CPU (mapsums.cpp): bash mapsums.sh > mapsums.out. Needs g++ and glm; no GPU.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/mapsums.cpp" -o "$B/mapsums"
"$B/mapsums"
rm -rf "$B"
