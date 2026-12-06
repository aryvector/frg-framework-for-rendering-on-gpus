#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
# Lesson 121, App B as it stands after Step 18 (no shadow ray yet: one miss record): built and run as RunApps does,
# for the line it logs about its binding table.  bash step18.sh > step18.out 2>&1
set -u
source /opt/vulkan14/env.sh   # validation layer 1.4.357
WORK=SCRATCH; rm -rf "$WORK"; mkdir -p "$WORK"
python3 /home/you/frgtools/unmark.py ${MAINTAINERS}/lessons/121/answer/b "$WORK" 18 > /dev/null
cp /home/you/gpud-course/Apps/121b/expected.spec "$WORK/"
echo "==== 121b after Step 18"
flock SCRATCH bash /home/you/frgtools/refapp.sh "$WORK" 2>&1 | sed "s|$WORK/||g" \
    | awk '/^ +(Why this matters|Hint)$/ {skip = 1; next} skip && /^             / {next} {skip = 0; print}' | grep -v '^$'
echo "exit: ${PIPESTATUS[0]}"
grep -hs "INFO  *Ball  " "$WORK/Build/run.log" | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
rm -rf "$WORK"
