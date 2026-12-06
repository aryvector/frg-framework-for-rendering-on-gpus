#!/usr/bin/env bash
# Lesson 86: the two finished apps on the same city, at the wall's two heights, beside the CPU's model of it
# (model.py). What each app logged: App A, what its pyramid kept; App B, what its queries counted.
#   bash versus.sh > versus.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
W=/tmp/work-0/versus86; rm -rf "$W"
source /opt/vulkan14/env.sh
for x in a b; do
    d=$W/$x; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$x" "$d" > /dev/null
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null 2>&1 || { echo "86$x did not build"; exit 1; }
done
for wall in 5 9; do
    echo "==== the wall $wall high"
    python3 "$HERE/model.py" --wall $wall 2> /dev/null
    echo "-- App A, finished: --wall $wall"
    flock /tmp/work-0/app.lock "$W/a/Build/app" --wall $wall --output_folder "$W/a/out" > "$W/a/run.log" 2>&1
    echo "exit code $?; lines of ERROR or hazard in the log: $(grep -c -E ' ERROR |SYNC-HAZARD|hazard detected' "$W/a/run.log")"
    grep -h "Rampart .* the pyramid kept" "$W/a/run.log" | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
    echo "-- App B, finished: --frames 2 --wall $wall"
    flock /tmp/work-0/app.lock "$W/b/Build/app" --frames 2 --wall $wall --output_folder "$W/b/out" > "$W/b/run.log" 2>&1
    echo "exit code $?; lines of ERROR or hazard in the log: $(grep -c -E ' ERROR |SYNC-HAZARD|hazard detected' "$W/b/run.log")"
    grep -h "Lookout .* the queries saw\|Lookout .* samples seen" "$W/b/run.log" | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//' | fold -s -w 110
done
rm -rf "$W"
