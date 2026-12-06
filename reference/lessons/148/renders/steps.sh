#!/usr/bin/env bash
# Lesson 148: the apps as they stand after single steps (unmark.py ANSWER DIR K), each built and run as RunApps does
# (frgtools/refapp.sh, the reference framework, layer 1.4.357 on lavapipe), with every region check's value, passing or
# not (regions.py; the bars line counts lit pixels only once Step 19 draws the bars), the third panel's grain where App B's second panel is checked (thirdpanel), and the app's own log
# lines the page quotes.  bash steps.sh > steps.out 2>&1
set -u
source /opt/vulkan14/env.sh
HERE=$(cd "$(dirname "$0")" && pwd); WORK=/tmp/work-0/steps148; rm -rf "$WORK"; mkdir -p "$WORK"
for s in a11 a12 b16 b17 b18 b19; do
    app=${s:0:1}; k=${s:1}; d=$WORK/$s; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$app" "$d" "$k" > /dev/null
    cp /home/you/gpud-course/Apps/148$app/expected.spec "$d/"
    echo "==== App ${app^^} after Step $k"
    bash /home/you/frgtools/refapp.sh "$d" 2>&1 | grep -E "passing|exit code" | sed 's/   Add --verbose.*//'
    grep -hoE "(subgroups: [0-9]+ lanes|[0-9]+ lamps; [0-9]+ reservoirs of 16 bytes|[0-9]+ parts of [0-9]+ reservoirs, [0-9]+ bytes)" "$d/Build/run.log" | sed 's/^/log: /'
    python3 "$HERE/regions.py" "$d/expected.spec" "$d/Output/RunApps/capture.png"
    [[ $app == b ]] && python3 -c "
import sys, numpy as np
from PIL import Image
b = np.asarray(Image.open(sys.argv[1]).convert('RGB')).astype(np.float64).sum(axis=2) / 3.0 / 255.0
print('third panel, region (692, 20) to (752, 80): spread %.4f' % b[20:80, 692:752].std())
print('bars, lit pixels of 112 in rows 170 and 210: %d, %d' % tuple(int((abs(b[y, 904:1016] - 0.2) > 0.02).sum()) for y in (170, 210)))" "$d/Output/RunApps/capture.png"
done
rm -rf "$WORK"; echo "steps exit 0"
