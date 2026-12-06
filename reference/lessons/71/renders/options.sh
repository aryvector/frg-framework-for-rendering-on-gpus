#!/usr/bin/env bash
# Lesson 71: the apps' option --mistake as the command line sees it: --help's line for it, and a name not in its table.
# Uses the apps repeat.sh builds (the finished reference apps).  bash options.sh > options.out 2>&1
set -u
source /opt/vulkan14/env.sh
WORK=/tmp/work-0/repeat71
[[ -x "$WORK/a/Build/app" && -x "$WORK/b/Build/app" ]] || { echo "run repeat.sh first"; exit 1; }
for x in a b; do
    echo "== 71$x --help, the lines about --mistake"
    flock /tmp/work-0/app.lock "$WORK/$x/Build/app" --help --output_folder "$WORK/options-$x" > "$WORK/help-$x.txt" 2>&1
    echo "exit code $?"
    grep -A2 -- '--mistake' "$WORK/help-$x.txt"
    echo "== 71$x --mistake nothing"
    flock /tmp/work-0/app.lock "$WORK/$x/Build/app" --mistake nothing --output_folder "$WORK/options-$x" > "$WORK/bad-$x.txt" 2>&1
    echo "exit code $?"
    sed 's/^[0-9:.]* *[A-Z]* *[A-Za-z]* *//; s/  *[A-Za-z]*\.cpp:[0-9]*$//' "$WORK/bad-$x.txt"
done
