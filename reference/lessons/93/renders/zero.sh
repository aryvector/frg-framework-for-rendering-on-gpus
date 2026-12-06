#!/usr/bin/env bash
# Lesson 93, Step 9: bash zero.sh COURSE DRAWGENERATION_CPP > zero.out
# COURSE: the course folder (frg/include, frg/src/GpuDriven/Pch.hpp); DRAWGENERATION_CPP: the lesson's code. No GPU needed.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 -I "$1/frg/include" -I "$1/frg/src/GpuDriven" "$D/zero.cpp" "$2" -o "$B/zero"
"$B/zero"
rm -rf "$B"
