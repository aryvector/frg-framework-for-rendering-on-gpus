#!/usr/bin/env bash
# Lesson 142: the reference app's own log lines, from a real RunApps run on a scratch course with the reference engine
# (run_reference_apps.sh): bash runlog.sh COURSE > runlog.out. The times and source lines are taken out.
set -eu
out=$(bash /tmp/bundle/run_reference_apps.sh "$1" 142)
echo "$out" | grep -q "lesson 142: all five stages passed" || { echo "$out" >&2; exit 1; }
W=$(echo "$out" | sed -n 's/.*(scratch copy: \(.*\))$/\1/p')
grep -E ' INFO +Lesson142 ' "$W/apps/lesson142/build/run.log" | sed -E 's/^[0-9:.]+ +INFO +Lesson142 +//; s/ +main\.cpp:[0-9]+$//'
rm -rf "$(dirname "$W")"
