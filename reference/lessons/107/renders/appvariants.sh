#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 107's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
# app, built and run as RunApps does (frgtools/refapp.sh: the reference framework, the five stages, the spec of
# Apps/107a or Apps/107b). First each app as it is, then every variant.
#   bash appvariants.sh > appvariants.out 2>&1      (with names: only those; a41-no-range-rule, a42-no-ids-rule and
#   a43-draw-from-byte-zero were added after the first run, by bash appvariants.sh NAME... >> appvariants.out 2>&1)
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/appvariants107
[[ $# -gt 0 ]] || rm -rf "$WORK"; mkdir -p "$WORK"

run() {   # $1 name, $2 app (a or b), $3 patch or empty
    local d=$WORK/$1
    mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null
    cp "$COURSE/Apps/107$2/expected.spec" "$d/"
    echo "==== $1"
    if [[ -n "$3" ]]; then
        sed -n '1,2p' "$3"
        (cd "$d" && patch -s -p1 < "$3") || { echo "the patch does not apply"; return; }
    fi
    # refapp's own lines, each cut at 230 characters; the paragraphs under a failed check (Why this matters, Hint) and
    # the lines the layer's debug printf always says as the instance and the device are made (App B) are left out.
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" 2>&1 \
        | sed "s|$d/||g" \
        | awk '/^ +(Why this matters|Hint)$/ {skip = 1; next} skip && /^             / {next} {skip = 0; print}' \
        | grep -v '^$' | grep -v 'DebugPrintf logs to the Information\|validation is adjusting settings' | cut -c1-230
    echo "exit: ${PIPESTATUS[0]}"
    # What the app logged of its findings, every VUID the layer named and every hazard, once each.
    grep -hsE "the draws read back|the shader printed" "$d/Build/run.log" | sed -E 's/^[0-9:.]+ +INFO +[A-Za-z]+ +//; s/ +[A-Za-z]+\.cpp:[0-9]+$//' | head -6
    local ids
    ids=$(grep -o 'VUID-[A-Za-z0-9_-]*' "$d/Build/run.log" 2>/dev/null | sort -u | tr '\n' ' ')
    [[ -n "$ids" ]] && echo "VUIDs: $ids"
    ids=$(grep -oE '[A-Z_]+ hazard detected' "$d/Build/run.log" 2>/dev/null | sort -u | tr '\n' ' ')
    [[ -n "$ids" ]] && echo "hazards: $ids"
    grep -hs "Debug Printf message was truncated" "$d/Build/run.log" | head -1 | cut -c1-230
    case "$1" in reference-a|reference-b) cp "$d/Output/RunApps/capture.png" "$HERE/$1.png" ;;
                 b03-print-every-pixel|b04-print-when-near|b23-no-int64-feature)   # three logs the page reads
                     grep -v "INFO  *\(Steps\|Shader\|Arguments\)" "$d/Build/run.log" | sed "s|$d/||g" | cut -c1-400 > "$HERE/log-$1.txt" ;; esac
    rm -rf "$d/Build" "$d/Output"   # the disk: nothing of a variant is kept but what was printed
}

if [[ $# -gt 0 ]]; then
    for name in "$@"; do run "$name" "${name:0:1}" "$HERE/variants/$name.patch"; done
    exit 0
fi
run reference-a a ""
run reference-b b ""
for p in "$HERE"/variants/*.patch; do
    name=$(basename "$p" .patch)
    run "$name" "${name:0:1}" "$p"
done
echo "appvariants exit 0"
