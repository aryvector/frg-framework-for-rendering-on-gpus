#!/usr/bin/env bash
# Lesson 115's two finished apps run with the options their READMEs suggest, and with one the first refuses.
# bash options.sh > options.out 2>&1   (the picture of --links 16 goes to links16.png, for the page)
set -u
source /opt/vulkan14/env.sh
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=/tmp/work-0/options115; rm -rf "$WORK"; mkdir -p "$WORK"
go() {   # $1 app (a or b), then the options
    local x=$1 d=$WORK/$1; shift
    echo "==== 115$x $*"
    timeout 120 "$d/Build/app" --output_folder "$d/Output/options" --output_image "$d/Output/options/capture.png" "$@" > "$d/run.log" 2>&1
    echo "exit code: $?"
    grep -h "ERROR" "$d/run.log" | sed 's/^[0-9:.]* *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//' | head -4
    grep -h "INFO  *\(Chain\|Planet\)  " "$d/run.log" | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
}
for x in a b; do
    d=$WORK/$x; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$x" "$d" > /dev/null
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null 2>&1 || echo "115$x did not build"
done
go a --links 7
go a --links 22
go a --links 16
cp "$WORK/a/Output/options/capture.png" "$HERE/links16.png"
cp "$HERE/links16.png" /home/you/gpud-course/lessons/images/115-links16.png
go a --eye_angle 40
go a --links 6 --width 640 --height 360
go b --lamp_angle 120 --width 500 --height 300
go b --tilt 0 --spin 0 --width 500 --height 300
go b --lamp_angle 250 --width 800 --height 450
rm -rf "$WORK"
