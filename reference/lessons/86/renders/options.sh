#!/usr/bin/env bash
# Lesson 86's two finished apps with the options their READMEs name: each run's exit code, the lines of ERROR or
# hazard in its log, and what the app logged.  bash options.sh > options.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
W=/tmp/work-0/options86; rm -rf "$W"
source /opt/vulkan14/env.sh
for x in a b; do
    d=$W/$x; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$x" "$d" > /dev/null
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null 2>&1 || { echo "86$x did not build"; exit 1; }
done
run() {   # $1 app, the rest its options
    local x=$1; shift
    flock /tmp/work-0/app.lock "$W/$x/Build/app" --output_folder "$W/$x/out" "$@" > "$W/$x/run.log" 2>&1
    echo "==== 86$x $*: exit code $?; lines of ERROR or hazard: $(grep -c -E ' ERROR |SYNC-HAZARD|hazard detected' "$W/$x/run.log")"
    grep -h "Rampart .* the pyramid kept\|Lookout .* the queries saw\|InvalidArgument" "$W/$x/run.log" | grep -v "Setup failed" \
        | sed 's/^[0-9:.]* *[A-Z]* *//; s/ *([A-Za-z]*\.cpp:[0-9]*) *[A-Za-z]*\.cpp:[0-9]*$//; s/ *[A-Za-z]*\.cpp:[0-9]*$//' | tail -2
}
run a --wall 3.5
run a --wall 9
run a --wall 13
run a --first_level 0
run a --first_level 4
run a --frames 3
run a --width 256
run b --frames 1
run b --frames 3
run b --frames 2 --wall 9
run b --frames 2 --threshold 1000
run b --frames 2 --wall 2
rm -rf "$W"
