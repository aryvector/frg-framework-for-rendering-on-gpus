#!/usr/bin/env bash
# Lesson 113: builds stumbles.cpp against the course's doctest and prints the messages it logged, and doctest's count of the two tests:
# bash stumbles.sh COURSE > stumbles.out
set -u
D=$(cd "$(dirname "$0")" && pwd); C=$(cd "${1:-/home/you/gpud-course}" && pwd); B=$(mktemp -d)
g++ -std=c++20 -I "$C/frg/third_party" "$D/stumbles.cpp" -o "$B/stumbles" || exit 1
"$B/stumbles" | grep -E '^TEST CASE:|: (ERROR|WARNING): |^  logged: |^\[doctest\] test cases:' | sed 's|^.*/stumbles.cpp:|stumbles.cpp:|'
rm -rf "$B"
