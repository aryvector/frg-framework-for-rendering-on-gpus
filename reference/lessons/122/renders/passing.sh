#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# The variants that pass every check (appvariants.out), run again with their captures kept: how many pixels each
# changed against its reference app's picture, by any amount and by more than 12 levels in a channel.
#   bash passing.sh > passing.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=/tmp/work-0/passing122; rm -rf "$WORK"; mkdir -p "$WORK"
run() {   # $1 name, $2 app; the capture kept as $WORK/$1.png
    local d=$WORK/$1; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$2" "$d" > /dev/null
    cp /home/you/gpud-course/Apps/122$2/expected.spec "$d/"
    [[ -f "$HERE/variants/$1.patch" ]] && (cd "$d" && patch -s -p1 < "$HERE/variants/$1.patch")
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" > "$d.log" 2>&1
    cp "$d/Output/RunApps/capture.png" "$WORK/$1.png"; rm -rf "$d"
}
for v in reference-a a03-normal-after-report a12-geometry-not-opaque; do run $v a; done
for v in reference-b b01-whole-height-steps b02-no-halving b06-entry-under-ground-ignored b22-recursion-depth-1; do run $v b; done
python3 - "$WORK" <<'PY'
import sys
import numpy as np
from PIL import Image
w = sys.argv[1]
load = lambda n: np.asarray(Image.open(f'{w}/{n}.png').convert('RGB')).astype(int)
for app, names in (('a', ['a03-normal-after-report', 'a12-geometry-not-opaque']),
                   ('b', ['b01-whole-height-steps', 'b02-no-halving', 'b06-entry-under-ground-ignored', 'b22-recursion-depth-1'])):
    ref = load(f'reference-{app}')
    for n in names:
        d = np.abs(load(n) - ref).max(axis=2)
        print(f'{n}: {int((d > 0).sum())} pixels changed, {int((d > 12).sum())} by more than 12 levels, the most {int(d.max())}')
PY
rm -rf "$WORK"
