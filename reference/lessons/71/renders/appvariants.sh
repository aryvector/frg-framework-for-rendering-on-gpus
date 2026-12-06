#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 71's two apps, run as RunApps runs them (frgtools/refapp.sh: the reference framework, the five stages, the spec
# of Apps/71a or Apps/71b), with the reference framework: first each finished app as it is; then each with every value
# of its --mistake option, the races put in on purpose; then every mistake of variants/*.patch (written by
# make_variants.py), made in the finished app, some of them run with the option their patch names ("Run with:").
#   bash appvariants.sh > appvariants.out 2>&1
# PART=refs, PART=a or PART=b runs one part only (the references and their --mistake runs; App A's patches; App B's),
# for a run made in pieces, each appended to appvariants.out in that order; no PART runs all three.
set -u
PART=${PART:-all}
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/appvariants71
mkdir -p "$WORK"

run() {   # $1 name, $2 app (a or b), $3 patch or empty, $4 the app's options or empty
    local d=$WORK/$1
    rm -rf "$d"; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null
    cp "$COURSE/Apps/71$2/expected.spec" "$d/"
    echo "==== $1"
    if [[ -n "$3" ]]; then
        sed -n '/^Mistake: /p; /^Topic: /p; /^Run with: /p' "$3"
        (cd "$d" && patch -s -p1 < "$3") || { echo "the patch does not apply"; return; }
    elif [[ -n "$4" ]]; then
        echo "Run with: $4"
    fi
    # refapp's own lines; the paragraphs under a failed check (Why this matters, Hint) are left out.
    # shellcheck disable=SC2086
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" $4 2>&1 \
        | sed "s|$d/||g" \
        | awk '/^ +(Why this matters|Hint)$/ {skip = 1; next} skip && /^             / {next} {skip = 0; print}' \
        | grep -v '^$'
    echo "exit: ${PIPESTATUS[0]}"
    grep -hs " ring " "$d/Build/run.log" | sed 's/^[0-9:.]* *INFO *//; s/ *Lanterns\.cpp:[0-9]*$//'
    case "$1" in reference-a*|reference-b*) cp "$d/Output/RunApps/capture.png" "$HERE/$1.png" ;; esac
}

if [[ $PART == all || $PART == refs ]]; then
    run reference-a a "" ""
    run reference-b b "" ""
    for m in scene tiles mean tree; do run "reference-a-$m" a "" "--mistake $m"; done
    for m in subject detector total; do run "reference-b-$m" b "" "--mistake $m"; done
fi
for p in "$HERE"/variants/*.patch; do
    name=$(basename "$p" .patch)
    [[ $PART == all || $PART == "${name:0:1}" ]] || continue
    [[ -z ${ONLY:-} || $name == "$ONLY" ]] || continue   # ONLY=name: that one variant (one added after a run)
    rm -rf "${WORK:?}/$name"
    run "$name" "${name:0:1}" "$p" "$(sed -n 's/^Run with: //p' "$p" | head -1)"
done
