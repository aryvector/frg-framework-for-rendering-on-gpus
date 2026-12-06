#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 68's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
# app, built and run as RunApps does (frgtools/refapp.sh: the reference framework, the five stages, the spec of
# Apps/68a or Apps/68b). First each app as it is, and each app over 3 frames, then every variant.
#   bash appvariants.sh > appvariants.out 2>&1
# ONLY="name ..." runs only those variants, and no reference: a variant added after the full run is appended with
#   ONLY=a25-every-read-by-texture bash appvariants.sh >> appvariants.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/appvariants68
rm -rf "$WORK"; mkdir -p "$WORK"

run() {   # $1 name, $2 app (a or b), $3 patch or empty, then options for the app
    local name=$1 app=$2 patchfile=$3; shift 3
    local d=$WORK/$name
    mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$app" "$d" > /dev/null
    cp "$COURSE/Apps/68$app/expected.spec" "$d/"
    echo "==== $name"
    if [[ -n "$patchfile" ]]; then
        sed -n '1,2p' "$patchfile"
        (cd "$d" && patch -s -p1 < "$patchfile") || { echo "the patch does not apply"; return; }
    fi
    [[ $# -gt 0 ]] && echo "Options: $*"
    # refapp's own lines; the paragraphs under a failed check (Why this matters, Hint) are left out.
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" "$@" 2>&1 \
        | sed "s|$d/||g" \
        | awk '/^ +(Why this matters|Hint)$/ {skip = 1; next} skip && /^             / {next} {skip = 0; print}' \
        | grep -v '^$'
    echo "exit: ${PIPESTATUS[0]}"
    # Captures the page's figure reads.
    case "$name" in reference-a|a30-sampler-repeats|reference-b|b30-triangle-list)
        cp "$d/Output/RunApps/capture.png" "$HERE/$name.png" 2>/dev/null ;; esac
}

if [[ -n "${ONLY:-}" ]]; then
    for name in $ONLY; do run "$name" "${name:0:1}" "$HERE/variants/$name.patch"; done
    exit 0
fi
run reference-a a ""
run reference-a-3-frames a "" --frames 3
run reference-b b ""
run reference-b-3-frames b "" --frames 3
for p in "$HERE"/variants/*.patch; do
    name=$(basename "$p" .patch)
    run "$name" "${name:0:1}" "$p"
done
