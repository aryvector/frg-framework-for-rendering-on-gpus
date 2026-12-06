#!/usr/bin/env bash
# Lesson 77: the two finished apps' own measurements, run three times each with the reference framework, as RunApps
# runs them, to show how much the times move on this machine. Before each run, the machine's load (the number of
# processes wanting its 2 cores, averaged over the last minute, from /proc/loadavg).   bash times.sh > times.out
# Each build and run takes /tmp/work-0/app.lock itself.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=/tmp/work-0/times77
rm -rf "$WORK"; mkdir -p "$WORK"
source /opt/vulkan14/env.sh
for x in a b; do
    d=$WORK/$x
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$x" "$d" > /dev/null
    cp /home/you/gpud-course/Apps/77$x/expected.spec "$d/"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null || { echo "77$x did not build"; exit 1; }
    for run in 1 2 3; do
        echo "== 77$x, run $run; load $(cut -d' ' -f1 /proc/loadavg) on $(nproc) cores"
        flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$d/Output/run$run" > "$d/run$run.log" 2>&1
        echo "exit: $?"
        grep -hE "median of the runs" "$d/run$run.log" | sed -E 's/^[0-9:.]* +INFO +[A-Za-z]+ +//; s/ +[A-Za-z]+\.cpp:[0-9]+$//'
    done
done
