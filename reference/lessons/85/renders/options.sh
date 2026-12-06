#!/usr/bin/env bash
# Lesson 85's two finished apps with the options their READMEs name: each run's exit code, the lines of ERROR or
# hazard in its log, what the app logged, and from its capture: App A's tally length (the pixels of FFB000 along row 496),
# App B's pixel at a birch (270, 335) and at the ground (200, 440), the season's colours.  bash options.sh > options.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
W=/tmp/work-0/options85; rm -rf "$W"
source /opt/vulkan14/env.sh
for x in a b; do
    d=$W/$x; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$x" "$d" > /dev/null
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null 2>&1 || { echo "85$x did not build"; exit 1; }
done
run() {   # $1 app, the rest its options
    local x=$1; shift
    flock /tmp/work-0/app.lock "$W/$x/Build/app" --output_folder "$W/$x/out" --output_image "$W/$x/out/capture.png" "$@" > "$W/$x/run.log" 2>&1
    echo "==== 85$x $*: exit code $?; lines of ERROR or hazard: $(grep -c -E ' ERROR |SYNC-HAZARD|hazard detected' "$W/$x/run.log")"
    grep -h "the culling kept\|InvalidArgument" "$W/$x/run.log" | grep -v "Setup failed" \
        | sed 's/^[0-9:.]* *[A-Z]* *//; s/ *([A-Za-z]*\.cpp:[0-9]*) *[A-Za-z]*\.cpp:[0-9]*$//; s/ *[A-Za-z]*\.cpp:[0-9]*$//' | tail -2
    [[ -f "$W/$x/out/capture.png" ]] && python3 -c "
from PIL import Image; import sys
im = Image.open(sys.argv[1]).convert('RGB'); x = sys.argv[2]
if x == 'a': print('tally:', sum(1 for i in range(512) if im.getpixel((i, 496)) == (255, 176, 0)), 'pixels')
else: print('birch', im.getpixel((270, 335)), 'ground', im.getpixel((200, 440)))" "$W/$x/out/capture.png" $x
    rm -f "$W/$x/out/capture.png"
}
run a
run a --frames 2
run a --seed 7
run a --frames 2 --seed 7
run a --frames 5
run a --width 256
run b
run b --frames 1
run b --frames 2
run b --frames 3
run b --frames 4
run b --frames 9
run b --frames 3 --seed 7
run b --height 256
rm -rf "$W"
