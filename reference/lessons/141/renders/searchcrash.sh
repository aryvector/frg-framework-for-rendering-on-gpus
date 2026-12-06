#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# App B's two searches written as Lesson 137 wrote them, a low and a high end meeting, in place of the search by halves:
# the finished reference app (../answer/b, unmarked) changed in its shader only, built against the reference framework
# and run as RunApps runs it (frgtools/refapp.sh). Three forms: uint ends, int ends, and uint ends with the loop kept
# from unrolling. On the course's GPU each run ended with exit code 139.  bash searchcrash.sh > searchcrash.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=/tmp/work-0/searchcrash141
rm -rf "$WORK"; mkdir -p "$WORK"
for form in uint int dont_unroll; do
    d=$WORK/$form
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/b" "$d" > /dev/null
    cp /home/you/gpud-course/Apps/141b/expected.spec "$d/"
    python3 - "$d/Source/Shaders/weights.comp" "$form" <<'PY'
import sys
p, form = sys.argv[1], sys.argv[2]
s = open(p).read()
T = 'int' if form == 'int' else 'uint'
U = '' if form == 'int' else 'u'
attr = '[[dont_unroll]] ' if form == 'dont_unroll' else ''
def search(name, args, n, entry):
    return (f'uint {name}({args})\n{{\n    {T} low = 0{U}, high = {T}({n}) - 1{U};\n    {attr}while (low < high)\n    {{\n'
            f'        const {T} middle = (low + high) / 2{U};\n        if ({entry} > u) high = middle; else low = middle + 1{U};\n'
            f'    }}\n    return uint(low);\n}}')
old_row = s[s.index('uint FindRow(float u)'):s.index('uint FindColumn(uint row, float u)')].rstrip() 
old_col = s[s.index('uint FindColumn(uint row, float u)'):s.index('vec3 MapDirection(inout uint rng)')].rstrip()
s = s.replace(old_row, search('FindRow', 'float u', 'kHeight', 'marginal.cdf[middle]'))
s = s.replace(old_col, search('FindColumn', 'uint row, float u', 'kWidth', 'rows.cdf[row * kWidth + uint(middle)]'))
if form == 'dont_unroll':
    s = s.replace('#version 450\n', '#version 450\n#extension GL_EXT_control_flow_attributes : require\n', 1)
open(p, 'w').write(s)
PY
    echo "==== $form"
    sed -n '/^uint FindRow/,/^}/p' "$d/Source/Shaders/weights.comp"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" 2>&1 | grep -E '^\[|exit code|passing' | sed "s|$d/||g"
    rm -rf "$d"
done
rm -rf "$WORK"
echo "searchcrash exit 0"
