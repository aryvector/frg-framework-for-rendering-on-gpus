#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 57, Step 3: App A at 500 x 512, where the last group of every row of groups has 4 columns of picture and 12
# columns past its edge, 192 invocations, run twice: as it is (those 192 return after the barrier) and with the return
# moved before the barrier (after the tile is filled, so the tile is the same). Each run as RunApps runs it, with --width 500; then the two
# pictures compared pixel by pixel.  bash early_return.sh > early_return.out 2>&1
set -u
echo "validation layer: $(grep -o '"api_version": "[0-9.]*"' /opt/vulkan14/share/vulkan/explicit_layer.d/VkLayer_khronos_validation.json) (/opt/vulkan14, which refapp.sh loads)"
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=/tmp/work-0/earlyreturn57
rm -rf "$WORK"; mkdir -p "$WORK"
RETURN='    if (p.x >= size.x || p.y >= size.y)
        return;                                 // after the barrier: every invocation of the group reached it
'
for how in after before; do
    d=$WORK/$how
    mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/a" "$d" > /dev/null
    cp /home/you/gpud-course/Apps/57a/expected.spec "$d/"
    if [[ $how == before ]]; then
        python3 - "$d/Source/Shaders/glow.comp" "$RETURN" <<'EOF'
import sys
path, ret = sys.argv[1], sys.argv[2]
s = open(path).read()
assert s.count(ret) == 1 and s.count('    barrier();') == 1
s = s.replace(ret, '')
s = s.replace('    barrier();', '    const ivec2 p = ivec2(gl_GlobalInvocationID.xy);\n' + ret.replace('after the barrier: every invocation of the group reached it', 'BEFORE the barrier: in the last group of each row of groups, the 12 columns past the edge, 192 invocations, never reach it') + '    barrier();', 1)
s = s.replace('    const ivec2 p = ivec2(gl_GlobalInvocationID.xy);\n    const ivec2 here', '    const ivec2 here', 1)
open(path, 'w').write(s)
EOF
    fi
    echo "== the return $how the barrier, 500 x 512 (glow.comp around the barrier:)"
    grep -n -B1 -A2 "barrier();" "$d/Source/Shaders/glow.comp" | sed 's/^/  /'
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --width 500 2>&1 | grep -E '^\[|exit code|Validation|SYNC|image is' | sed 's/^/  /'
    grep -h -o "Instance created.*validation o[nf]*" "$d/Build/run.log" | sed 's/^/  /'
    # Counted as RunApps.sh counts them, and as the framework logs a layer message (ERROR, category Validation).
    echo "  validation messages and hazards in the log: $(grep -c -E 'ERROR +Validation|Validation Error|SYNC-HAZARD|hazard detected' "$d/Build/run.log")"
done
python3 - "$WORK/after/Output/RunApps/capture.png" "$WORK/before/Output/RunApps/capture.png" <<'EOF'
import sys
from PIL import Image
a, b = (Image.open(p).convert('RGB') for p in sys.argv[1:3])
print(f'the two pictures: {a.size[0]} x {a.size[1]} and {b.size[0]} x {b.size[1]}')
pa, pb = a.load(), b.load()
n = sum(1 for y in range(a.size[1]) for x in range(a.size[0]) if pa[x, y] != pb[x, y])
print(f'pixels that differ: {n} of {a.size[0] * a.size[1]}')
EOF
