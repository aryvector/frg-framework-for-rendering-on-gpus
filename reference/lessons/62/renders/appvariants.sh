#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 62's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
# app, built and run as RunApps does (frgtools/refapp.sh: the reference framework, the five stages, the spec of
# Apps/62a or Apps/62b). First each app as it is, then every variant; last, four runs with the course's GPU asked for
# subgroups 4 lanes wide (llvmpipe's LP_NATIVE_VECTOR_WIDTH=128, with Mesa's shader cache off: Lesson 62, Step 6).
#   bash appvariants.sh > appvariants.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/appvariants62
rm -rf "$WORK"; mkdir -p "$WORK"

run() {   # $1 name, $2 app (a or b), $3 patch or empty, then the environment's assignments, if any
    local name=$1 app=$2 patch=$3; shift 3
    local d=$WORK/$name
    mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$app" "$d" > /dev/null
    cp "$COURSE/Apps/62$app/expected.spec" "$d/"
    echo "==== $name"
    [[ $# -gt 0 ]] && echo "Environment: $*"
    if [[ -n "$patch" ]]; then
        sed -n '1,2p' "$patch"
        (cd "$d" && patch -s -p1 < "$patch") || { echo "the patch does not apply"; return; }
    fi
    # refapp's own lines; the paragraphs under a failed check (Why this matters, Hint) are left out.
    env "$@" flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" 2>&1 \
        | sed "s|$d/||g" \
        | awk '/^ +(Why this matters|Hint)$/ {skip = 1; next} skip && /^             / {next} {skip = 0; print}' \
        | grep -v '^$'
    echo "exit: ${PIPESTATUS[0]}"
    grep -hs "Sparkle  *subgroups: \|Setup failed" "$d/Build/run.log" | sed 's/^[0-9:.]* *[A-Z]* *//' | cut -c1-150
    # The finished apps' captures: renders/counts.py reads App B's.
    case "$name" in reference-a|reference-b) cp "$d/Output/RunApps/capture.png" "$HERE/$name.png" ;; esac
    # App B's edge pixel, (46, 18), as the capture holds it: the reference, one sample, and the shader's own encoding.
    case "$name" in reference-b|m01-*|g05-*)
        python3 -c "from PIL import Image; import sys; print('pixel (46, 18) of the capture:', Image.open(sys.argv[1]).convert('RGB').getpixel((46, 18)))" \
            "$d/Output/RunApps/capture.png" ;; esac
}

W4=(MESA_SHADER_CACHE_DISABLE=true LP_NATIVE_VECTOR_WIDTH=128)
run reference-a a ""
run reference-b b ""
for p in "$HERE"/variants/*.patch; do
    name=$(basename "$p" .patch)
    case "${name:0:1}" in a|r|d) app=a ;; *) app=b ;; esac
    run "$name" "$app" "$p"
done
run reference-a-4-wide a "" "${W4[@]}"
run reference-b-4-wide b "" "${W4[@]}"
run a08-place-from-local-index-4-wide a "$HERE/variants/a08-place-from-local-index.patch" "${W4[@]}"
run a10-eight-written-in-4-wide a "$HERE/variants/a10-eight-written-in.patch" "${W4[@]}"
