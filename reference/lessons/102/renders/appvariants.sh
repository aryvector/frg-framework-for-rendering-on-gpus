#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 102's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
# app, built and run as RunApps does (frgtools/refapp.sh: the reference framework, the five stages, the spec of
# Apps/102a or Apps/102b), on the course's GPU, where the rates are emulated. First each app as it is, then every variant.
#   bash appvariants.sh > appvariants.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/appvariants102
[[ $# -gt 0 ]] || rm -rf "$WORK"; mkdir -p "$WORK"

run() {   # $1 name, $2 app (a or b), $3 patch or empty, then the app's extra options
    local extra=("${@:4}")
    local d=$WORK/$1
    mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null
    cp "$COURSE/Apps/102$2/expected.spec" "$d/"
    echo "==== $1"
    if [[ -n "$3" ]]; then
        sed -n '1,2{/^---/q;p}' "$3"
        (cd "$d" && patch -s -p1 < "$3") || { echo "the patch does not apply"; return; }
    fi
    # refapp's own lines; the paragraphs under a failed check (Why this matters, Hint) are left out.
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" "${extra[@]}" 2>&1 \
        | sed "s|$d/||g" \
        | awk '/^ +(Why this matters|Hint)$/ {skip = 1; next} skip && /^             / {next} {skip = 0; print}' \
        | grep -v '^$'
    echo "exit: ${PIPESTATUS[0]}"
    # How the app applied the rates, and every VUID the layer named, once each.
    grep -hs "Spotlight .* rates:\|Mandala .* rates:" "$d/Build/run.log" | tail -1 \
        | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
    # App B's count of the tiles at each rate, from its own log.
    grep -hs "Mandala .*rate image:" "$d/Build/run.log" | tail -1 \
        | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
    local ids
    ids=$(grep -o 'VUID-[A-Za-z0-9_-]*' "$d/Build/run.log" 2>/dev/null | sort -u | tr '\n' ' ')
    [[ -n "$ids" ]] && echo "VUIDs: $ids"
    grep -ohs 'READ_AFTER_WRITE hazard\|WRITE_AFTER_READ hazard\|WRITE_AFTER_WRITE hazard\|SYNC-HAZARD-[A-Z_-]*' "$d/Build/run.log" | sort -u | sed 's/^/hazard: /'
    # The captures the page's figures read (diagrams.py).
    case "$1" in reference-a|reference-b) cp "$d/Output/RunApps/capture.png" "$HERE/$1.png" ;; esac
    rm -rf "$d/Build/app"
}

# With names given, only those variants (appended to appvariants.out by hand: bash appvariants.sh NAME... >> ...).
if [[ $# -gt 0 ]]; then
    for name in "$@"; do run "$name" "${name:0:1}" "$HERE/variants/$name.patch"; done
    exit 0
fi
run reference-a a ""
run reference-b b ""
# The same two apps told to emulate (--vrs emulate): on this GPU both choices end in the emulation.
run reference-a-emulate a "" --vrs emulate
run reference-b-emulate b "" --vrs emulate
for p in "$HERE"/variants/*.patch; do
    name=$(basename "$p" .patch)
    run "$name" "${name:0:1}" "$p"
done
