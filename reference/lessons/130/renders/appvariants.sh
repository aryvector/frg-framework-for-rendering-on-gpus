#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 130's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
# app, built and run as RunApps does (frgtools/refapp.sh: the reference framework, the five stages, the spec of
# Apps/130a or Apps/130b). First each app as it is, then every variant.  bash appvariants.sh > appvariants.out 2>&1
# With names given, only those variants: bash appvariants.sh NAME... >> appvariants.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
SPECS=${SPECS:-$COURSE/Apps}          # where 130a/expected.spec and 130b/expected.spec are read from
KEEP=${KEEP:-}                        # a folder to keep every capture in, as NAME.png (empty: only the page's)
WORK=/tmp/work-0/appvariants130
[[ $# -gt 0 ]] || rm -rf "$WORK"; mkdir -p "$WORK"

run() {   # $1 name, $2 app (a or b), $3 patch or empty
    local d=$WORK/$1
    rm -rf "$d"; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null
    cp "$SPECS/130$2/expected.spec" "$d/"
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
    # What the app itself logged (its category is its name), and every VUID the layer named, once each.
    grep -hs "INFO  *\(Mirrors\|Neon\)  " "$d/Build/run.log" | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
    local ids
    ids=$(grep -o 'VUID-[A-Za-z0-9_-]*' "$d/Build/run.log" 2>/dev/null | sort -u | tr '\n' ' ')
    [[ -n "$ids" ]] && echo "VUIDs: $ids"
    if [[ -f "$d/Output/RunApps/capture.png" ]]; then
        [[ -n "$KEEP" ]] && cp "$d/Output/RunApps/capture.png" "$KEEP/$1.png"
        # The captures the page shows: kept here, and copied to the course's lessons/images as 130-NAME.png.
        case "$1" in
            reference-a|reference-b|b14-data-in-lobe-records|b19-strips-reversed)
                cp "$d/Output/RunApps/capture.png" "$HERE/$1.png"
                cp "$d/Output/RunApps/capture.png" "$COURSE/lessons/images/130-$1.png" ;;
        esac
    fi
    rm -rf "$d/Build" "$d/Output"   # the disk is shared: nothing of a variant is kept but its lines above
}

if [[ $# -gt 0 ]]; then
    for name in "$@"; do
        if [[ "$name" == reference-? ]]; then run "$name" "${name: -1}" ""; else run "$name" "${name:0:1}" "$HERE/variants/$name.patch"; fi
    done
    exit 0
fi
run reference-a a ""
[[ -d "$ANSWER/b" ]] && run reference-b b ""
for p in "$HERE"/variants/*.patch; do
    name=$(basename "$p" .patch)
    run "$name" "${name:0:1}" "$p"
done
