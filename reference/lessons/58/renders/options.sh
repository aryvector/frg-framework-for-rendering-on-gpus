#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 58, App A with a target smaller than its sky: Setup must refuse it.  bash options.sh > options.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
d=/tmp/work-0/options58; rm -rf "$d"; mkdir -p "$d"
python3 /home/you/frgtools/unmark.py "$HERE/../answer/a" "$d" > /dev/null
flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null 2>&1 || { echo "58a did not build"; exit 1; }
echo "==== 58a --width 400 --height 400"
flock /tmp/work-0/app.lock "$d/Build/app" --width 400 --height 400 --output_folder "$d/out" > "$d/run.log" 2>&1
echo "exit code $?"
grep -E "failed|ERROR" "$d/run.log" | sed 's/^[0-9:.]* *//; s/  [A-Za-z]*\.cpp:[0-9]*$//' | head -4
