#!/bin/bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
# Step 15's page reason, measured: App B with the depth store left until Step 18 (as the page had it before 23 November).
# Runs the course's real appsim on a copy of the answer whose store line is marked step 18; prints Steps 15 to 18.
set -e
HERE=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d)
cp -r "$HERE/../answer" "$W/answer"
F="$W/answer/b/Source/Shaders/accumulate.comp"
python3 - "$F" <<'PY'
import sys
p = sys.argv[1]; lines = open(p).read().split('\n')
i = lines.index("    // This frame's depth, as a depth buffer holds it: z / w.")
assert lines[i - 2] == '//@@ step 15', lines[i - 2]
lines[i - 2] = '//@@ step 18'
open(p, 'w').write('\n'.join(lines))
PY
mkdir -p "$W/imgs"
python3 ${MAINTAINERS}/lessonkit/appsim.py "${1:-/home/you/gpud-course}" 147 "$W/answer" "$W/out" | grep -E 'step 1[5-8] '
echo '--- step 15, RunApps:'; sed -n '1,12p' "$W/out/step-15.txt"
rm -rf "$W"
