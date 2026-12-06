#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Reads amd-143b-24nov.png, the learner's capture, which stays in the maintainers' folder beside this script
# (${MAINTAINERS}/lessons/143/renders/): it is not part of the course.
# Lesson 143, App B: which normal the closest hit reads. amd-143b-24nov.png is the learner's capture of App B on an AMD
# Radeon RX 9070 XT (Windows, 24 November), made by the shader of before this run, which wrote the normal for every
# candidate, also one whose report the ray's range then refused. Here the finished app (../answer/b, unmarked) is built
# and run as RunApps does (frgtools/refapp.sh), four ways: as it is (the normal written only for a report inside
# [gl_RayTminEXT, gl_RayTmaxEXT]); with the two guards taken out (the shader of before, run b20); with the guards out
# and a ball behind the ray not reported at all, its normal still written; and with the guards out and a ball behind
# the ray neither reported nor written. The last two differ only in that one write. For each: every region check's value
# (regions.py), and how far the picture is from the AMD capture (the mean of |difference| over every pixel and colour,
# in 8-bit levels, and the pixels where some colour is more than 8 levels off).  bash attribute.sh > attribute.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
COURSE=/home/you/gpud-course
WORK=SCRATCH
rm -rf "$WORK"; mkdir -p "$WORK"
run() {   # $1 name, $2 python edit of shapes.rint (empty: none)
    local d=$WORK/$1
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/b" "$d" > /dev/null
    cp "$COURSE/Apps/143b/expected.spec" "$d/"
    echo "==== $1"
    if [[ -n "$2" ]]; then
        python3 - "$d/Source/Shaders/shapes.rint" "$2" <<'PY'
import sys
p, edits = sys.argv[1], sys.argv[2]
s = open(p).read()
for pair in edits.split('|||'):
    old, new = pair.split('>>>')
    old, new = old.replace('\\n', '\n'), new.replace('\\n', '\n')
    assert s.count(old) == 1, old
    s = s.replace(old, new)
open(p, 'w').write(s)
PY
    fi
    flock SCRATCH bash /home/you/frgtools/refapp.sh "$d" 2>&1 | grep -E 'passing|exit code'
    python3 "$HERE/regions.py" "$d/expected.spec" "$d/Output/RunApps/capture.png"
    python3 - "$d/Output/RunApps/capture.png" "$HERE/amd-143b-24nov.png" <<'PY'
import sys
from PIL import Image
a = Image.open(sys.argv[1]).convert('RGB'); b = Image.open(sys.argv[2]).convert('RGB')
pa, pb = a.tobytes(), b.tobytes()
diffs = [abs(x - y) for x, y in zip(pa, pb)]
far = sum(1 for i in range(0, len(diffs), 3) if max(diffs[i:i + 3]) > 8)
print('against the AMD capture: mean |difference| %.3f levels; pixels more than 8 levels off: %d of %d'
      % (sum(diffs) / len(diffs), far, len(diffs) // 3))
PY
}
G1='        if (!(t >= gl_RayTminEXT && t <= gl_RayTmaxEXT))\n            return;   // a report that would be refused (or a NaN): write no attribute for it\n>>>'
G2='    if (!(t >= gl_RayTminEXT && t <= gl_RayTmaxEXT))\n        return;   // behind the ray, past a nearer hit, or a NaN: write no attribute for it\n>>>'
run guarded ""
run unguarded "$G1|||$G2"
run unguarded-behind-not-reported "$G1|||$G2|||    reportIntersectionEXT(t, kBall);\n>>>    if (t < 0.0)\n        return;   // the normal is written; only the report is left out\n    reportIntersectionEXT(t, kBall);\n"
run unguarded-behind-neither-written-nor-reported "$G1|||$G2|||    normal = (oc + t * d) / ball.w;\n>>>    if (t < 0.0)\n        return;   // neither the normal nor the report\n    normal = (oc + t * d) / ball.w;\n"
echo "==== the AMD capture itself"
python3 "$HERE/regions.py" "$COURSE/Apps/143b/expected.spec" "$HERE/amd-143b-24nov.png"
(cd "$COURSE" && ./shadertool.sh --check-image "$HERE/amd-143b-24nov.png" --spec Apps/143b/expected.spec) | grep -E 'FAILED|passing'
