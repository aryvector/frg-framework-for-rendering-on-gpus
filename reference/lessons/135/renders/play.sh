#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 135, Step 19's "Then play": App A, finished, run as RunApps runs it but with one option changed, and a few
# of its pixels read back: the furnace's walls (20, 20), the strip (20, 245), and the spread of the uniform band
# (100, 188) to (150, 198) and of the sky half's ball, its top band, (350, 50) to (400, 72).  bash play.sh > play.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
D=/tmp/work-0/play135
for opts in "" "--samples 4" "--max_bounces 1"; do
    rm -rf "$D"; mkdir -p "$D"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/a" "$D" > /dev/null
    cp /home/you/gpud-course/Apps/135a/expected.spec "$D/"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$D" $opts > "$D/refapp.txt" 2>&1
    echo "==== App A ${opts:-as it is}: $(grep -E 'of [0-9]+ passing' "$D/refapp.txt" | sed 's/^ *//')"
    grep -h "the scene\|the plan\|furnace's answer" "$D/Output/RunApps/Furnace.log" | sed 's/^[0-9:.]* *INFO *Furnace *//; s/ *Furnace.cpp:[0-9]*$//; s/^/  log: /'
    python3 - "$D/Output/RunApps/capture.png" <<'PY'
import sys
from PIL import Image
import numpy as np
im = np.asarray(Image.open(sys.argv[1]).convert('RGB')).astype(float)
br = im.sum(2) / 765
print('  the walls (20, 20):', tuple(int(v) for v in im[20, 20]), '  the strip (20, 245):', tuple(int(v) for v in im[245, 20]))
print(f"  spread: the uniform band {br[188:198, 100:150].std():.4f}, the sky half's ball {br[50:72, 350:400].std():.4f}")
PY
done
rm -rf "$D"
