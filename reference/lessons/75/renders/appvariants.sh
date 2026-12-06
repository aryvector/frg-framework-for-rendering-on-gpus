#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 75's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
# app, built and run as RunApps does (frgtools/refapp.sh: the reference framework, the five stages, the spec of
# Apps/75a or Apps/75b). First each app as it is, then every variant.  bash appvariants.sh > appvariants.out 2>&1
# With names (bash appvariants.sh a20-default-culling ... >> appvariants.out 2>&1): only those variants, appended.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/appvariants75
[[ $# -eq 0 ]] && rm -rf "$WORK"; mkdir -p "$WORK"

run() {   # $1 name, $2 app (a or b), $3 patch or empty
    local d=$WORK/$1
    mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null
    cp "$COURSE/Apps/75$2/expected.spec" "$d/"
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
    # The captures the page's figures and the models read.
    case "$1" in reference-a|reference-b|a15-one-sample) cp "$d/Output/RunApps/capture.png" "$HERE/$1.png" ;; esac
}

if [[ $# -gt 0 ]]; then
    for name in "$@"; do rm -rf "${WORK:?}/$name"; run "$name" "${name:0:1}" "$HERE/variants/$name.patch"; done
    exit 0
fi
run reference-a a ""
run reference-b b ""
for p in "$HERE"/variants/*.patch; do
    name=$(basename "$p" .patch)
    run "$name" "${name:0:1}" "$p"
done
# The two ring mistakes once more: a race would show as a different picture from run to run.
run b06-in-place-again b "$HERE/variants/b06-in-place.patch"
run b07-ring-of-one-again b "$HERE/variants/b07-ring-of-one.patch"
