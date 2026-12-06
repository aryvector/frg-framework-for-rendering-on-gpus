#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 154, App A: the states after Steps 9, 10 and 11, which RunApps stops at stage 3 (bounce.comp is Step 12's),
# built against the reference framework and run by hand with the spec's arguments; each one's log lines of its own and
# whether the validation layer said anything. The pictures go to stepruns/step-K.png.   bash stepruns.sh > stepruns.out
set -u
HERE=$(cd "$(dirname "$0")" && pwd); W=/tmp/work-0/stepruns154; rm -rf "$W"; mkdir -p "$W" "$HERE/stepruns"
for k in 9 10 11; do
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/a" "$W/$k" "$k" > /dev/null
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$W/$k" --build-only > /dev/null 2>&1 || { echo "step $k: build failed"; continue; }
    flock /tmp/work-0/app.lock "$W/$k/Build/app" --output_folder "$W/$k/out" --output_image "$HERE/stepruns/step-$k.png" \
        --width 1024 --height 640 --frames 3 > "$W/$k/run.log" 2>&1
    echo "step $k: exit code $?, $(grep -c 'ERROR' "$W/$k/run.log") ERROR lines"
    grep "  Courtyard  " "$W/$k/run.log" | sed 's/^.*Courtyard  *//; s/  *Courtyard.cpp:[0-9]*$//' | sort -u
done
rm -rf "$W"
