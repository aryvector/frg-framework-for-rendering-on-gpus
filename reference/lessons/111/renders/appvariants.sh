#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 111's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
# app, built and run as RunApps does (frgtools/refapp.sh: the reference framework, the five stages, the spec of
# Apps/111a or Apps/111b). First each app as it is, then every variant.
#   bash appvariants.sh > appvariants.out 2>&1       (with names: only those variants, to append: >> appvariants.out;
#   reference-a or reference-b first among the names, and each variant after it is also compared with it whole)
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=${WORK:-/tmp/work-0/appvariants111}
[[ $# -gt 0 ]] || rm -rf "$WORK"; mkdir -p "$WORK"

run() {   # $1 name, $2 app (a or b), $3 patch or empty
    local d=$WORK/$1
    mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null
    cp "$COURSE/Apps/111$2/expected.spec" "$d/"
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
    # What the app logged of its counts, the first error it logged, and every VUID the layer named, once each.
    grep -hs "Embers .* subgroups of [0-9]*" "$d/Build/run.log" | tail -1 | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
    grep -hs "Toybox .* kept [0-9]*" "$d/Build/run.log" | tail -1 | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
    grep -hs " ERROR " "$d/Build/run.log" | head -2 | sed 's/^[0-9:.]* *ERROR *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//' | cut -c1-300
    local ids
    ids=$(grep -o 'VUID-[A-Za-z0-9_-]*' "$d/Build/run.log" 2>/dev/null | sort -u | tr '\n' ' ')
    [[ -n "$ids" ]] && echo "VUIDs: $ids"
    grep -o 'READ_AFTER_WRITE\|WRITE_AFTER_READ\|WRITE_AFTER_WRITE\|SYNC-HAZARD-[A-Z_-]*' "$d/Build/run.log" 2>/dev/null | sort | uniq -c | sed 's/^ */hazards: /'
    # The captures the page's figures read (diagrams.py).
    case "$1" in reference-a|reference-b) cp "$d/Output/RunApps/capture.png" "$HERE/$1.png" ;; esac
    [[ -f "$d/Output/RunApps/capture.png" ]] && cp "$d/Output/RunApps/capture.png" "$WORK/$1.png"
    # The whole capture against the reference app's of this run (the checks read only a few pixels).
    if [[ -n "$3" && -f "$WORK/$1.png" && -f "$WORK/reference-$2.png" ]]; then
        python3 -I - "$WORK/$1.png" "$WORK/reference-$2.png" <<'PY'
import sys
from PIL import Image
a = Image.open(sys.argv[1]).convert("RGB"); b = Image.open(sys.argv[2]).convert("RGB")
pa = a.tobytes(); pb = b.tobytes()
unlike = sum(1 for i in range(0, len(pa), 3) if pa[i:i + 3] != pb[i:i + 3])
most = max((abs(x - y) for x, y in zip(pa, pb)), default=0)
print(f"against the reference's capture: {unlike} of {a.width * a.height} pixels unlike, the largest difference in a channel {most}")
PY
    fi
    rm -rf "$d/Build/app" "$d/Build"/*.o   # the disk is small: the binary goes once it has run
}

if [[ $# -gt 0 ]]; then
    for name in "$@"; do
        case "$name" in
            reference-a|reference-b) run "$name" "${name: -1}" "" ;;
            *) run "$name" "${name:0:1}" "$(ls "$HERE"/variants/"$name"*.patch | head -1)" ;;
        esac
    done
    exit 0
fi
run reference-a a ""
run reference-b b ""
for p in "$HERE"/variants/*.patch; do
    name=$(basename "$p" .patch)
    run "$name" "${name:0:1}" "$p"
done
