#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 76's two reference apps, run for the values the page and the specs quote that their own runs do not keep:
#  - App A with trace.patch (one more log line a frame: the tiles wanted, loaded and evicted), --frames 88, and the
#    history of the tiles the checks read, worked out from those lines by trace_tiles.py;
#  - App B at --frames 9 and --frames 11: every line it logs of its levels, the checks of its spec, and the spread of
#    the near floor's brightness (rows 400 to 511), the region the near floor's check reads.
#   bash trace.sh > trace.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
C=/home/you/gpud-course
W=/tmp/work-0/trace76; rm -rf "$W"
d=$W/a; mkdir -p "$d"
python3 /home/you/frgtools/unmark.py "$HERE/../answer/a" "$d" > /dev/null
cp "$C/Apps/76a/expected.spec" "$d/"
(cd "$d" && patch -s -p1 < "$HERE/trace.patch") || { echo "trace.patch does not apply"; exit 1; }
echo "==== 76a with trace.patch, --frames 88"
flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" 2>&1 | grep -E "passing|FAILED|exit code"
python3 "$HERE/trace_tiles.py" "$d/Build/run.log"
for frames in 9 11; do
    d=$W/b$frames; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/b" "$d" > /dev/null
    sed "s/^args --frames 9$/args --frames $frames/" "$C/Apps/76b/expected.spec" > "$d/expected.spec"
    echo "==== 76b --frames $frames"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" 2>&1 | grep -E "passing|FAILED|exit code"
    grep -E "Glass +(the glass|the texture|level [0-9]+|the mip tail)" "$d/Build/run.log" \
        | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
    python3 -c "
from PIL import Image; import statistics as s
im = Image.open('$d/Output/RunApps/capture.png').convert('RGB')
b = [sum(im.getpixel((x, y))) / 3 / 255 for y in range(400, 512) for x in range(512)]
print(f'near floor, rows 400 to 511: mean brightness {s.mean(b):.4f}, spread {s.pstdev(b):.4f}')"
done
