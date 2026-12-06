#!/usr/bin/env bash
# Lesson 142, App B's band times: the finished reference app (../answer/b, unmarked) built once against the reference
# framework, then run three times as RunApps runs it (the spec's args); each run's log lines for the bands, frames 1 and
# 2 reading the times of frames 0 and 1 (the times and source columns taken out).  bash times.sh > times.out 2>&1
set -u
source /opt/vulkan14/env.sh
HERE=$(cd "$(dirname "$0")" && pwd)
d=/tmp/work-0/times142; rm -rf "$d"; mkdir -p "$d"
python3 /home/you/frgtools/unmark.py "$HERE/../answer/b" "$d" > /dev/null
cp /home/you/gpud-course/Apps/142b/expected.spec "$d/"
flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null || { echo "142b did not build"; exit 1; }
ARGS=$(sed -n 's/^args[[:space:]]\{1,\}//p' "$d/expected.spec" | head -1)
for run in 1 2 3; do
    echo "== run $run"
    # shellcheck disable=SC2086
    flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$d/Output" --output_image "$d/times.png" $ARGS > /dev/null 2>&1 \
        || { echo "exit $?"; continue; }
    grep -E 'INFO +VariancePoster +(band|the timer)' "$d/Output/VariancePoster.log" | sed -E 's/^[0-9:.]+ +INFO +VariancePoster +//; s/ +VariancePoster\.cpp:[0-9]+$//'
done
rm -rf "$d"
echo "times exit 0"
