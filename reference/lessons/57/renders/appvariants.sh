#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 57's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
# app, built and run as RunApps does (frgtools/refapp.sh: the reference framework, the five stages, the spec of
# Apps/57a or Apps/57b). First each app as it is, then every variant; a variant whose result can change from run to run
# (a race, or what shared memory held: it is listed in RACES) is run three times.  bash appvariants.sh > appvariants.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/l57var
RACES=" b01-bins-not-zeroed b02-no-first-barrier b03-no-second-barrier b05-shared-add-not-atomic b06-buffer-add-not-atomic "
rm -rf "$WORK"; mkdir -p "$WORK"

run() {   # $1 name, $2 app (a or b), $3 patch or empty, $4 the run's number when it is repeated
    local d=$WORK/$1
    rm -rf "$d"; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null
    cp "$COURSE/Apps/57$2/expected.spec" "$d/"
    echo "==== $1${4:+, run $4 of 3}"
    if [[ -n "$3" ]]; then
        sed -n '1,2p' "$3"
        (cd "$d" && patch -s -p1 < "$3") || { echo "the patch does not apply"; return; }
    fi
    # refapp's own lines; the paragraphs under a failed check (Why this matters, Hint) are left out.
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" 2>&1 \
        | sed "s|$d/||g" \
        | awk '/^ +(Why this matters|Hint)$/ {skip = 1; next} skip && /^             / {next} {skip = 0; print}' \
        | grep -v '^$'
    echo "exit: ${PIPESTATUS[0]}"
    grep -hs -e "case [0-9]* x [0-9]*:" -e "the sweep:" "$d/Build/run.log" | sed 's/^[0-9:.]* *INFO *//'
    rm -rf "$d"   # the build and the capture are not kept: disk
}

run reference-a a ""
run reference-b b ""
for p in "$HERE"/variants/*.patch; do
    name=$(basename "$p" .patch)
    if [[ "$RACES" == *" $name "* ]]; then
        for r in 1 2 3; do run "$name" "${name:0:1}" "$p" "$r"; done
    else
        run "$name" "${name:0:1}" "$p"
    fi
done
