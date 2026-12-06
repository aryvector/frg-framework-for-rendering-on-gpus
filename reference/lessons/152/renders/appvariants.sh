#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 152's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
# app, built and run as RunApps does (frgtools/refapp.sh: the reference framework, the five stages, the spec of
# Apps/152a or Apps/152b). First each app as it is, then every variant.  bash appvariants.sh > appvariants.out 2>&1
# (BASE=folder: the working copies BASE/152a and BASE/152b, Source and expected.spec, in place of the answers and the course.)
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/appvariants152
SHOTS=${SHOTS:-}   # a folder to keep every capture in, when set
rm -rf "$WORK"; mkdir -p "$WORK"

run() {   # $1 name, $2 app (a or b), $3 patch or empty
    local d=$WORK/$1
    mkdir -p "$d"
    if [[ -n "${BASE:-}" ]]; then cp -r "$BASE/152$2/Source" "$d/"; else python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null; fi
    cp "${BASE:-$COURSE/Apps}/152$2/expected.spec" "$d/"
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
    # Every region check's value, passing or not (regions.py).
    [[ -f "$d/Output/RunApps/capture.png" ]] && python3 "$HERE/regions.py" "$d/expected.spec" "$d/Output/RunApps/capture.png"
    # The captures the page shows.
    case "$1" in reference-a|reference-b)
        cp "$d/Output/RunApps/capture.png" "$HERE/$1.png" ;; esac
    [[ -n "$SHOTS" && -f "$d/Output/RunApps/capture.png" ]] && cp "$d/Output/RunApps/capture.png" "$SHOTS/$1.png"
    rm -rf "$d"
}

if [[ -z "${ONLY:-}" ]]; then run reference-a a ""; run reference-b b ""; fi
for p in "$HERE"/variants/${ONLY:-*}.patch; do   # ONLY: a glob of variant names, to run a few
    name=$(basename "$p" .patch)
    run "$name" "${name:0:1}" "$p"
done
rm -rf "$WORK"
echo "appvariants exit 0"
