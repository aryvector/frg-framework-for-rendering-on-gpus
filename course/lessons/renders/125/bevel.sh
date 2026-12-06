#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
# Lesson 125, App B: what the floor's shader works out at the pixel of the check "A tile's far bevel mirrors the
# horizon", (265, 273). The finished reference app, with one line added at the end of floor.frag's main that writes
# three of its values as the colour: red 0.5 + 0.5 (n . V), green 0.5 + 0.5 of the y of reflect(-V, n), the ray the
# app sends, blue 0.5 + 0.5 of the y of reflect(V, n), run b02's wrong ray. Built and run as RunApps does
# (frgtools/refapp.sh); the picture's checks fail, as they must, and the capture is read.  bash bevel.sh > bevel.out 2>&1
set -u
source /opt/vulkan14/env.sh
WORK=SCRATCH; rm -rf "$WORK"; mkdir -p "$WORK"
python3 /home/you/frgtools/unmark.py ${MAINTAINERS}/lessons/125/answer/b "$WORK" > /dev/null
cp /home/you/gpud-course/Apps/125b/expected.spec "$WORK/"
python3 - "$WORK/Source/Shaders/floor.frag" <<'P'
import sys
p = sys.argv[1]; t = open(p).read().rstrip()
assert t.endswith('}')
line = '    outColour = vec4(0.5 + 0.5 * dot(n, V), 0.5 + 0.5 * reflect(-V, n).y, 0.5 + 0.5 * reflect(V, n).y, 1.0);\n'
open(p, 'w').write(t[:-1] + line + '}\n')
print('added to floor.frag, last in main:'); print(line, end='')
P
flock SCRATCH bash /home/you/frgtools/refapp.sh "$WORK" 2>&1 | grep '^\[\|passing'
echo "exit: ${PIPESTATUS[0]}"
echo "validation errors: $(grep -c 'Validation Error\|ERROR' "$WORK/Build/run.log")"
python3 - "$WORK/Output/RunApps/capture.png" <<'P'
import sys
from PIL import Image
r, g, b = Image.open(sys.argv[1]).convert('RGB').getpixel((265, 273))
print(f'pixel (265, 273) is rgb({r}, {g}, {b})')
for name, c in (('n . V', r), ('y of reflect(-V, n)', g), ('y of reflect(V, n)', b)):
    print(f'    {name}: {c / 255 * 2 - 1:+.2f}  (one step of the colour is 0.008)')
P
rm -rf "$WORK"
