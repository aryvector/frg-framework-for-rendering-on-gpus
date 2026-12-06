#!/usr/bin/env bash
[ -z "${VULKAN14:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # Vulkan headers 1.4.357 on the maintainer machine
# Lesson 114's hints (Steps 8 and 9) say what g++ warns about; this compiles warnings.cpp to an object to show it.
#     bash warnings.sh > warnings.out 2>&1
# MinGW's g++ is a Windows compiler but it is not MSVC: MSVC's warnings were not checked.
set -u
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d); cd "$D"
run() { echo "\$ $*"; "$@" -c warnings.cpp -o "$B/w.o" 2>&1; echo "exit code $?"; echo; }
g++ --version | head -1
x86_64-w64-mingw32-g++ --version | head -1
echo
run g++ -std=c++20 -Wall -Wextra
run g++ -std=c++20 -Wall -Wextra -Wconversion
run x86_64-w64-mingw32-g++ -std=c++20 -Wall -Wextra -I /opt/vulkan14/include
rm -rf "$B"
