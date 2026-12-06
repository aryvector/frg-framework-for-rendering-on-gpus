#!/usr/bin/env bash
# Lesson 146, App B: (1) the finished reference app's own log lines about its lamps and its reservoirs, run as RunApps
# runs it; (2) why frame 0 checks nothing: the same app with the six reservoirs made on purpose tried in frame 0 too,
# before any lamp is lit, run for one frame (the copied spec's args line changed to --frames 1).  bash frame0.sh > frame0.out 2>&1
set -u
source /opt/vulkan14/env.sh
HERE=$(cd "$(dirname "$0")" && pwd)
COURSE=/home/you/gpud-course
d=/tmp/work-0/frame0-146
rm -rf "$d"; mkdir -p "$d"
python3 /home/you/frgtools/unmark.py "$HERE/../answer/b" "$d" > /dev/null
cp "$COURSE/Apps/146b/expected.spec" "$d/"
echo "==== 1. the reference app, 4 frames: its log"
flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" 2>&1 | grep -E 'passing|exit code'
grep -hoE "frame [0-9]+: [0-9]+ lamps lit, [0-9]+ slots waiting|frame [0-9]+'s [0-9]+ reservoirs checked: [0-9]+ with a problem" "$d/Build/run.log"
echo "==== 2. the six reservoirs tried in frame 0 too, before any lamp is lit; --frames 1"
python3 - "$d/Source/ReservoirDebug.cpp" <<'PY'
import sys
p = sys.argv[1]; s = open(p).read()
a = "    if (frame == 0u)\n        return 0u;\n"
b = "    if (auto read = reservoirs_->Invalidate(); !read)"
assert s.count(a) == 1 and s.count(b) == 1
s = s.replace(a, "").replace(b, "    if (frame == 0u)\n        return tiles;\n" + b)
open(p, "w").write(s)
PY
sed -i 's/--frames 4/--frames 1/' "$d/expected.spec"   # the copy only: one frame, so the capture is frame 0
flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" 2>&1 \
    | awk '/^ +(Why this matters|Hint)$/ {skip = 1; next} skip && /^             / {next} {skip = 0; print}' | grep -v '^$'
rm -rf "$d"
echo "frame0 exit 0"
