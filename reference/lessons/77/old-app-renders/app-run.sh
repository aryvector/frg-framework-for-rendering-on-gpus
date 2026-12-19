#!/usr/bin/env bash
R="$(cd "$(dirname "$0")/../../.." && pwd)"   # the reference folder
# Lesson 77: the reference app run on a scratch course (run_reference_apps.sh's copy), the lines of its log that carry
# the benchmark: app-run.sh SCRATCH_COURSE > app-run.txt
set -u
S=$1
cp $R/reference_apps/lesson77/* "$S/apps/lesson77/"
(cd "$S" && FRG_NO_RECORD=1 ./RunApps.sh 77 > /dev/null 2>&1)
grep "Lesson77" "$S/apps/lesson77/build/run.log" | sed 's/^[0-9:.]*  [A-Z]*  *Lesson77  *//; s/ *main\.cpp:[0-9]*$//'
