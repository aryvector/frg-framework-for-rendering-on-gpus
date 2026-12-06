#!/usr/bin/env bash
# App A as RunApps does not run it: without its faults, three frames, the reference framework (frgtools/refapp.sh's
# build). Prints the check's lines from the app's log.  bash byhand.sh > byhand.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
D=/tmp/work-0/byhand112; rm -rf "$D"; mkdir -p "$D"
python3 /home/you/frgtools/unmark.py "$HERE/../answer/a" "$D" > /dev/null
flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$D" --build-only > /dev/null 2>&1 || { echo "did not build"; exit 1; }
source /opt/vulkan14/env.sh
flock /tmp/work-0/app.lock "$D/Build/app" --frames 3 --output_folder "$D/Output" --output_image "$D/Output/capture.png" > "$D/run.log" 2>&1
echo "Apps/112a/Build/app --frames 3: exit code $?"
grep -E "INFO +Harbour |ERROR" "$D/run.log" | sed -E 's/^[0-9:.]* +//; s/ +[A-Za-z]+\.cpp:[0-9]+$//'
rm -rf "$D"
