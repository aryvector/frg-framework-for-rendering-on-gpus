#!/usr/bin/env bash
# Lesson 70, Step 15: builds resetrace.c and runs it without and with the barrier after the reset, under validation
# layer 1.4.357 with its synchronization checks.   bash resetrace.sh > resetrace.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
[ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh
OUT=$(mktemp -d)
gcc -std=c11 -Wall "$HERE/resetrace.c" -o "$OUT/resetrace" -lvulkan || exit 1
echo '$ ./resetrace'; "$OUT/resetrace"
echo '$ ./resetrace barrier'; "$OUT/resetrace" barrier
rm -rf "$OUT"
