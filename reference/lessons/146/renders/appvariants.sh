#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 146's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
# app, built and run as RunApps does (frgtools/refapp.sh: the reference framework, the five stages, the spec of
# Apps/146a or Apps/146b). First each app as it is, then every variant.  bash appvariants.sh > appvariants.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/appvariants146
SHOTS=${SHOTS:-}   # a folder to keep every capture in, when set
rm -rf "$WORK"; mkdir -p "$WORK"

run() {   # $1 name, $2 app (a or b), $3 patch or empty
    local d=$WORK/$1
    mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null
    cp "$COURSE/Apps/146$2/expected.spec" "$d/"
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
    # How many pixels differ from the reference app's capture (the reference runs first), and the app's own lines
    # about its reservoirs (App B).
    [[ -f "$d/Output/RunApps/capture.png" && -f "$HERE/reference-$2.png" ]] && python3 -c "
import sys, numpy as np
from PIL import Image
a = np.asarray(Image.open(sys.argv[1]).convert('RGB')); b = np.asarray(Image.open(sys.argv[2]).convert('RGB'))
print('pixels that differ from the reference capture:', int((a != b).any(axis=2).sum()), 'of', a.shape[0] * a.shape[1])" "$d/Output/RunApps/capture.png" "$HERE/reference-$2.png"
    grep -rhoE "frame [0-9]+'s [0-9]+ reservoirs checked: [0-9]+ with a problem|the first, reservoir [0-9]+, problems [0-9]+" "$d/Build/run.log" "$d/Output" 2>/dev/null | sort -u | sed 's/^/log: /'
    # The captures the page shows.
    case "$1" in reference-a|reference-b|b04-no-guard)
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
