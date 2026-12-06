#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 77's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
# app, built and run as RunApps does (frgtools/refapp.sh: the reference framework, the five stages, the spec of
# Apps/77a or Apps/77b). First each app as it is, then every variant.  bash appvariants.sh > appvariants.out 2>&1
# Each build and run takes /tmp/work-0/app.lock itself: do not run this script under the lock as well.
# ONLY=a01 runs that variant alone (and no reference); FINALS=DIR takes the finished apps from DIR/a and DIR/b, not
# from ../answer (the maintainer's working copies, before the answer was split into steps).
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/appvariants77
SPECS=${SPECS:-$COURSE/Apps}
rm -rf "$WORK"; mkdir -p "$WORK"

run() {   # $1 name, $2 app (a or b), $3 patch or empty
    local d=$WORK/$1
    mkdir -p "$d"
    if [[ -n "${FINALS:-}" ]]; then cp -r "$FINALS/$2/Source" "$d/"; else
        python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null; fi
    cp "$SPECS/77$2/expected.spec" "$d/"
    echo "==== $1"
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
    # The app's own lines about what it measured and checked (the times differ from run to run).
    grep -hsE "sums (right|wrong)|median of the runs|reads a texel|differ" "$d/Build/run.log" \
        | sed -E 's/^[0-9:.]* +(INFO|ERROR) +[A-Za-z]+ +//; s/ +[A-Za-z]+\.cpp:[0-9]+$//'
    rm -rf "$d"   # the binary and its output: the disk is small
}

if [[ -n "${ONLY:-}" ]]; then
    for p in "$HERE"/variants/${ONLY}*.patch; do n=$(basename "$p" .patch); run "$n" "${n:0:1}" "$p"; done
    exit 0
fi
for x in a b; do [[ -d "${FINALS:-$ANSWER}/$x/Source" || -d "$ANSWER/$x/Source" ]] && run reference-$x $x ""; done
for p in "$HERE"/variants/*.patch; do
    name=$(basename "$p" .patch)
    run "$name" "${name:0:1}" "$p"
done
