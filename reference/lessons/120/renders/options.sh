#!/usr/bin/env bash
# Lesson 120's App B run with the options its README suggests, and with values it refuses.
# bash options.sh > options.out 2>&1   (the picture of --fisheye_fov 360 goes to fisheye360.png, for the page)
set -u
source /opt/vulkan14/env.sh
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=/tmp/work-0/options120; rm -rf "$WORK"; mkdir -p "$WORK"
d=$WORK/b; mkdir -p "$d"
python3 /home/you/frgtools/unmark.py "$HERE/../answer/b" "$d" > /dev/null
flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null 2>&1 || echo "120b did not build"
go() {   # the options
    echo "==== 120b $*"
    flock /tmp/work-0/app.lock timeout 120 "$d/Build/app" --output_folder "$d/Output/options" \
        --output_image "$d/Output/options/capture.png" "$@" > "$d/run.log" 2>&1
    echo "exit code: $?"
    grep -h "ERROR" "$d/run.log" | sed 's/^[0-9:.]* *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//' | head -4
    grep -h "INFO  *Lens  " "$d/run.log" | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
}
go --pinhole_fov 180
go --fisheye_fov 0
go --fisheye_fov 360 --width 768 --height 384
cp "$d/Output/options/capture.png" "$HERE/fisheye360.png"
cp "$HERE/fisheye360.png" /home/you/gpud-course/lessons/images/120-fisheye360.png
go --pinhole_fov 120 --yaw 90 --width 768 --height 384
rm -rf "$WORK"
