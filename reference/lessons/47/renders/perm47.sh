#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 47, Step 12: perm47.cpp on a file with no read permission and a missing file, as root and as nobody.
#   bash perm47.sh > perm47.out
set -eu
cd "$(dirname "$0")"; W=$(mktemp -d); chmod 755 "$W"
g++ -std=c++20 perm47.cpp -o "$W/perm"
echo x > "$W/locked"; chmod 000 "$W/locked"
echo "== as $(id -un): the file locked (mode $(stat -c %a "$W/locked")), and a file none that is not there"
"$W/perm" "$W/locked" "$W/none"
echo "== the same, as nobody (setpriv --reuid=nobody --regid=nogroup --clear-groups)"
setpriv --reuid=nobody --regid=nogroup --clear-groups "$W/perm" "$W/locked" "$W/none"
rm -rf "$W"
