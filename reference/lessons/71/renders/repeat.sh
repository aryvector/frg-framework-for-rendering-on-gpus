#!/usr/bin/env bash
# Lesson 71: each race put in on purpose, three runs each, as the learner makes them: the finished reference app (built
# with the reference framework) started with --mistake, then its capture checked against the app's expected.spec with
# the course's shadertool. Prints, for each run: the exit code; each hazard the validation layer reported (its kind,
# the call and the resource); App B's report; the capture's MD5; and the checks' summary line.
#   bash repeat.sh > repeat.out 2>&1   (APP=a or APP=b: that app only, for a run made in two pieces, appended in order)
set -u
APP=${APP:-ab}
source /opt/vulkan14/env.sh
HERE=$(cd "$(dirname "$0")" && pwd)
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/repeat71
mkdir -p "$WORK"
for x in a b; do
    [[ $APP == *$x* ]] || continue
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$x" "$WORK/$x" > /dev/null
    cp "$COURSE/Apps/71$x/expected.spec" "$WORK/$x/"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$WORK/$x" --build-only > /dev/null || { echo "71$x did not build"; exit 1; }
done
once() {   # $1 app, $2 mistake, $3 run
    local out=$WORK/$1-$2-$3
    flock /tmp/work-0/app.lock "$WORK/$1/Build/app" --mistake "$2" --output_folder "$out" > "$out.log" 2>&1
    local rc=$?
    echo "-- 71$1 --mistake $2, run $3: exit code $rc"
    grep -o '^.*hazard detected\. Shader stage [A-Z_]* [a-z ]* Vk[A-Za-z]* 0x[0-9a-f]*\(\[[a-z]*\]\)\?' "$out.log" \
        | sed 's/^.*ERROR *Validation *//; s/ 0x[0-9a-f]*//' | sed 's/^/   /'
    if [[ $3 == 1 ]]; then   # the first run's reports in full: each ERROR line of the layer and the lines under it
        awk '/^[0-9][0-9]:[0-9][0-9]:/ {show = ($2 == "ERROR" && $3 == "Validation")} show' "$out.log" \
            | sed 's/^[0-9:.]* *ERROR *Validation *//; s/ *refimpl\.cpp:[0-9]*$//; s/^ *//; s/0x[0-9a-f]*/0x.../g' | fold -s -w 100 | sed 's/ *$//; s/^/      /'
    fi
    grep -h ' ring ' "$out.log" | sed 's/^[0-9:.]* *INFO *Lanterns *//; s/ *Lanterns\.cpp:[0-9]*$//; s/^/   /'
    local png
    png=$(ls "$out"/*_frame0000.png 2>/dev/null | head -1)
    if [[ -n "$png" ]]; then
        echo "   capture $(md5sum < "$png" | cut -c1-12)"
        (cd "$COURSE" && ./shadertool.sh --check-image "$png" --spec "$WORK/$1/expected.spec") | grep 'passing' | sed 's/   Add --verbose.*//; s/^ */   /'
    fi
}
if [[ $APP == *a* ]]; then for m in none scene tiles mean tree; do for r in 1 2 3; do once a "$m" "$r"; done; done; fi
if [[ $APP == *b* ]]; then for m in none subject detector total; do for r in 1 2 3; do once b "$m" "$r"; done; done; fi
