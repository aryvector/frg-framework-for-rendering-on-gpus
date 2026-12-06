#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 90's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
# app, built and run as RunApps does (frgtools/refapp.sh: the reference framework, the five stages, the spec of Apps/90a
# or Apps/90b). For each app: the app as it is, then every variant of it. A variant whose name is in RACES is run four
# more times: what it draws depends on the order in which a workgroup's invocations run, or on when the GPU runs a frame.
#   bash appvariants.sh a > appvariants.out 2>&1; bash appvariants.sh b >> appvariants.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/appvariants90
# CELLS: variants whose map is printed cell by cell, with each row's colours.
CELLS=" reference-a a05-culled-in-the-mesh-shader a14-no-guard-past-the-end "
RACES=" a06-no-barrier-before-the-launch a07-no-barrier-after-the-zero a09-zero-by-every-invocation a10-zero-by-the-last-invocation b17-written-after-the-submit "
mkdir -p "$WORK"

seen() {   # what a capture shows that the checks' lines do not say: $1 app, $2 capture, $3 --cells or nothing
    [[ -f "$2" ]] || return
    if [[ $1 == a ]]; then python3 "$HERE/map_a.py" "$2" ${3:-}
    else python3 "$HERE/regions.py" "$2" 0,416,512,512 0,464,512,512 64,272,256,320 | tr '\n' ';' | sed 's/;$/\n/; s/;/; /g'; fi
}

run() {   # $1 name, $2 app (a or b), $3 patch or empty
    local d=$WORK/$1
    mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null
    cp "$COURSE/Apps/90$2/expected.spec" "$d/"
    echo "==== $1"
    # A race's runs: Mesa's shader cache off (as make.sh), so each shader is compiled for the vector width this run has.
    if [[ "$RACES" == *" $1 "* ]]; then export MESA_SHADER_CACHE_DISABLE=true; else unset MESA_SHADER_CACHE_DISABLE; fi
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
    # What the app logged of its launch, what the capture shows, and every VUID the layer named, once each.
    grep -hs "Bunny .* maintenance4\|Bunny .* a launch of\|Meadow .* a launch of" "$d/Build/run.log" \
        | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
    seen "$2" "$d/Output/RunApps/capture.png" "$([[ "$CELLS" == *" $1 "* ]] && echo --cells)"
    local ids
    ids=$(grep -o 'VUID-[A-Za-z0-9_-]*' "$d/Build/run.log" 2>/dev/null | sort -u | tr '\n' ' ')
    [[ -n "$ids" ]] && echo "VUIDs: $ids"
    if [[ "$RACES" == *" $1 "* && -x "$d/Build/app" ]]; then
        for again in 2 3 4 5; do
            rm -rf "$d/again"; mkdir -p "$d/again"
            # shellcheck disable=SC2046
            flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$d/again" --output_image "$d/again/capture.png" \
                $(sed -n 's/^args[[:space:]]\{1,\}//p' "$d/expected.spec" | head -1) > "$d/again.log" 2>&1
            local code=$? checks="no capture, no check"
            # the same checks of the picture as run 1's stage 5, on this run's capture
            [[ -f "$d/again/capture.png" ]] && checks=$(cd "$COURSE" && ./shadertool.sh --check-image "$d/again/capture.png" --spec "$d/expected.spec" | grep -o '[0-9]* of [0-9]* passing')
            echo "run $again: exit code $code; validation $(grep -o 'validation o[nf]*' "$d/again.log" | head -1 | cut -d' ' -f2); $checks; $(seen "$2" "$d/again/capture.png")"
        done
    fi
    # The captures the page's figures read (diagrams.py); then the build goes: the disk is small.
    case "$1" in reference-a|reference-b) cp "$d/Output/RunApps/capture.png" "$HERE/$1.png" ;; esac
    rm -rf "$d/Build/app" "$d/Output" "$d/again"
}

# "a" or "b": that app as it is, then each of its variants. Other names: only those variants.
for arg in "$@"; do
    if [[ $arg == a || $arg == b ]]; then
        run "reference-$arg" "$arg" ""
        for p in "$HERE"/variants/$arg*.patch; do run "$(basename "$p" .patch)" "$arg" "$p"; done
    else
        run "$arg" "${arg:0:1}" "$HERE/variants/$arg.patch"
    fi
done
rm -rf "$WORK"
