#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 154, App B: the finished app (../answer/b, unmarked) built once against the reference framework, then run as
# RunApps runs it, with --faults none and with --faults planted; the check's log line of each (and, once, the app's lines
# on maintenance4 and the rates), and how many pixels of the
# view (the left 512 x 512) and of the maps differ between the two captures.   bash faults.sh > faults.out
set -u
HERE=$(cd "$(dirname "$0")" && pwd); W=/tmp/work-0/faults154; rm -rf "$W"; mkdir -p "$W"
python3 /home/you/frgtools/unmark.py "$HERE/../answer/b" "$W/b" > /dev/null
cp /home/you/gpud-course/Apps/154b/expected.spec "$W/b/"
flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$W/b" --build-only > /dev/null 2>&1 || { echo "build failed"; exit 1; }
for f in none planted; do
    flock /tmp/work-0/app.lock "$W/b/Build/app" --output_folder "$W/$f" --output_image "$W/$f.png" --width 768 --height 512 \
        --frames 3 --faults $f > "$W/$f.log" 2>&1
    echo "--faults $f: exit code $?"
 [[ $f == none ]] && grep -E "Thrifty  .*(maintenance4|rates:)" "$W/$f.log" | sed 's/^.*Thrifty  *//; s/  *Thrifty.cpp:[0-9]*$//'
    grep "frame 1's list" "$W/$f.log" | sed 's/^.*Thrifty  *//; s/  *Thrifty.cpp:[0-9]*$//'
done
python3 - "$W" <<'PY'
import sys
import numpy as np
from PIL import Image
a = np.asarray(Image.open(sys.argv[1] + '/none.png').convert('RGB'))
b = np.asarray(Image.open(sys.argv[1] + '/planted.png').convert('RGB'))
d = (a != b).any(axis=2)
print(f'pixels that differ: the view {int(d[:, :512].sum())} of {512 * 512}; the maps {int(d[:, 512:].sum())}')
PY
rm -rf "$W"
