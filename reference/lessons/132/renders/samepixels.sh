#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 132, Step 7: mistakes that changed as many pixels as another one. Are they the same pixels, the same colours?
# Each variant of variants/*.patch made in App A as appvariants.sh makes it, built and run as RunApps does
# (frgtools/refapp.sh), its capture kept; then the captures of each pair compared pixel by pixel.
#   bash samepixels.sh > samepixels.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
W=/tmp/work-0/samepixels132; rm -rf "$W"; mkdir -p "$W"
for name in a02-right-moon-unshifted a03-shift-max a09-from-point-tmin-0 a27-no-offset-function \
            a13-no-depth-bias a14-constant-bias-only a17-less-or-equal-no-bias; do
    d=$W/$name
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/a" "$d" > /dev/null
    cp /home/you/gpud-course/Apps/132a/expected.spec "$d/"
    (cd "$d" && patch -s -p1 < "$HERE/variants/$name.patch") || { echo "$name: the patch does not apply"; continue; }
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" > "$d/refapp.txt" 2>&1
    echo "$name: refapp exit $?, $(grep -c . "$d/refapp.txt") lines"
    cp "$d/Output/RunApps/capture.png" "$W/$name.png" 2>/dev/null || echo "$name: no capture"
    rm -rf "$d"
done
python3 - "$W" "$HERE" <<'PY'
import sys
from PIL import Image
w, here = sys.argv[1], sys.argv[2]
def load(path): return Image.open(path).convert('RGB')
for a, b in (('a02-right-moon-unshifted', 'a03-shift-max'), ('a09-from-point-tmin-0', 'a27-no-offset-function'),
             ('a13-no-depth-bias', 'a14-constant-bias-only'), ('a13-no-depth-bias', 'a17-less-or-equal-no-bias')):
    p, q, r = load(f'{w}/{a}.png'), load(f'{w}/{b}.png'), load(f'{here}/reference-a.png')
    pd, qd, rd = list(p.getdata()), list(q.getdata()), list(r.getdata())
    print(f'{b} against {a}: {sum(x != y for x, y in zip(pd, qd))} pixels differ between them; '
          f'{sum(x != z for x, z in zip(pd, rd))} and {sum(y != z for y, z in zip(qd, rd))} differ from the reference app')
PY
rm -rf "$W"
