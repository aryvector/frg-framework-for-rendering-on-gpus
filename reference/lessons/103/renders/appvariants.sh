#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 103's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
# app, built and run as RunApps does (frgtools/refapp.sh: the reference framework, the five stages, the spec of
# Apps/103a or Apps/103b). First each app as it is, then every variant.  bash appvariants.sh > appvariants.out 2>&1
# Names given as arguments run only those variants.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/appvariants103
rm -rf "$WORK"; mkdir -p "$WORK"

run() {   # $1 name, $2 app (a or b), $3 patch or empty
    local d=$WORK/$1
    mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null
    cp "$COURSE/Apps/103$2/expected.spec" "$d/"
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
    grep -hs "conservative rasterization:" "$d/Build/run.log" | sed 's/^[0-9:.]* *INFO *//' | head -1
    # Each reference run's picture, and the app's own log under the name RunApps gives it, are kept beside this script.
    case "$1" in reference-a|reference-b) cp "$d/Output/RunApps/capture.png" "$HERE/$1.png"; cp "$d"/Output/RunApps/*.log "$HERE/" ;; esac
    [[ -n "${KEEP:-}" && -f "$d/Output/RunApps/capture.png" ]] && cp "$d/Output/RunApps/capture.png" "$KEEP/$1.png"   # KEEP=folder: every capture kept there
    rm -rf "$d/Build" "$d/Output"   # the disk is shared: each variant's program and captures go once it has run
}

if [[ $# -gt 0 ]]; then
    for name in "$@"; do
        case "$name" in
            reference-a|reference-b) run "$name" "${name: -1}" "" ;;
            *) run "$name" "${name:0:1}" "$HERE/variants/$name.patch" ;;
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
