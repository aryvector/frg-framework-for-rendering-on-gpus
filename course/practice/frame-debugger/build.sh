#!/usr/bin/env bash
# Builds the frame-debugger practice program. Then:  ./practice --bug 1 --out bug1.png
cd "$(dirname "${BASH_SOURCE[0]}")" || exit 1
. ../../frg/EngineEnv.sh
frg_find_compiler && frg_find_vulkan || exit 1
"$FRG_CXX" -std=c++20 -O1 "${FRG_VK[@]}" Practice.cpp -o practice "${FRG_LINK[@]}" -ldl || exit 1
printf '\n  built practice - try:  ./practice --bug 1 --out bug1.png\n'
