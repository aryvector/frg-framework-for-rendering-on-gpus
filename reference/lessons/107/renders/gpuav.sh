#!/usr/bin/env bash
# Lesson 107, Step 7: App A made without drawIndirectFirstInstance (variants/a37-no-first-instance-feature.patch), and
# App A as it is, each run by hand with the layer's GPU-assisted validation switched on from outside
# (VK_LAYER_GPUAV_ENABLE=1), as RunApps runs App A otherwise: --frames 2 --mistake count. For each run: the exit code,
# the layer's errors (each different one once, with how many times it came), and what the framework said at the end.
# Then App B with the fireflies' buffer address forced 4 bytes past a multiple of 64 (offset.sh's own edit), as it is
# and with the fireflies not rounded up (variant b28), each run the same way with --frames 2: the GPU-assisted checks
# compare each load's address with its Aligned operand (VUID-RuntimeSpirv-PhysicalStorageBuffer64-06315). An address
# in an error is printed as 0x... and its last hex digit: the rest varies from run to run.
#   bash gpuav.sh > gpuav.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/gpuav107
rm -rf "$WORK"; mkdir -p "$WORK"
source /opt/vulkan14/env.sh   # validation layer 1.4.357

run() {   # $1 name, $2 patch or empty
    local d=$WORK/$1
    python3 /home/you/frgtools/unmark.py "$ANSWER/a" "$d" > /dev/null
    cp "$COURSE/Apps/107a/expected.spec" "$d/"
    echo "==== $1, VK_LAYER_GPUAV_ENABLE=1: --frames 2 --mistake count"
    if [[ -n "$2" ]]; then (cd "$d" && patch -s -p1 < "$2") || { echo "the patch does not apply"; return; }; fi
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null
    mkdir -p "$d/Output/gpuav"
    VK_LAYER_GPUAV_ENABLE=1 flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$d/Output/gpuav" \
        --output_image "$d/Output/gpuav/capture.png" --frames 2 --mistake count > "$d/Build/gpuav.log" 2>&1
    echo "exit code $?"
    grep -cE "^[0-9:.]+ +ERROR +Validation" "$d/Build/gpuav.log" | sed 's/^/the layer'"'"'s errors: /'
    grep -E "^[0-9:.]+ +ERROR +Validation" -A1 "$d/Build/gpuav.log" | grep -v '^--$' \
        | sed -E 's/^[0-9:.]+ +ERROR +Validation +//; s/ +[A-Za-z]+\.cpp:[0-9]+$//; s/^ +/    /' | paste - - | sort | uniq -c | sed 's/\t/\n       /'
    grep -E "^[0-9:.]+ +WARNING +Validation +vkCreateInstance" "$d/Build/gpuav.log" | sed -E 's/^[0-9:.]+ +WARNING +Validation +/a warning: /; s/ +[A-Za-z]+\.cpp:[0-9]+$//'
    grep -E "the draws read back|Finished:|The validation layer reported" "$d/Build/gpuav.log" | sed -E 's/^[0-9:.]+ +[A-Z]+ +[A-Za-z]+ +//; s/ +[A-Za-z]+\.cpp:[0-9]+$//'
    grep -h "validation errors" "$d"/Output/gpuav/*.txt 2>/dev/null | sed 's/^ */the run'"'"'s summary: /'
    (cd "$COURSE" && ./shadertool.sh --check-image "$d/Output/gpuav/capture.png" --spec "$d/expected.spec") 2>&1 \
        | grep -E "FAILED|passing" | sed 's/^ *//; s/   Add --verbose.*//'
}

run a37-no-first-instance-feature "$HERE/variants/a37-no-first-instance-feature.patch"
run reference-a ""

SKEW_PY=$(sed -n "/^SKEW_PY='/,/^'$/p" "$HERE/offset.sh" | sed '1d;$d')   # offset.sh's edit, word for word
run_b() {   # $1 name, $2 skew, $3 patch or empty
    local d=$WORK/$1
    python3 /home/you/frgtools/unmark.py "$ANSWER/b" "$d" > /dev/null
    echo "==== $1, VK_LAYER_GPUAV_ENABLE=1: --frames 2"
    if [[ -n "$3" ]]; then sed -n '1p' "$3"; (cd "$d" && patch -s -p1 < "$3") || { echo "the patch does not apply"; return; }; fi
    python3 -c "$SKEW_PY" "$d/Source/Fireflies.cpp" "$2" || return
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null || { echo "did not build"; return; }
    mkdir -p "$d/Output/gpuav"
    VK_LAYER_GPUAV_ENABLE=1 flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$d/Output/gpuav" \
        --output_image "$d/Output/gpuav/capture.png" --frames 2 > "$d/Build/gpuav.log" 2>&1
    echo "exit code $?"
    grep -h "offset.sh:" "$d/Build/gpuav.log" | sed -E 's/^[0-9:.]+ +INFO +[A-Za-z]+ +//; s/ +[A-Za-z]+\.cpp:[0-9]+$//'
    grep -cE "^[0-9:.]+ +ERROR +Validation" "$d/Build/gpuav.log" | sed 's/^/the layer'"'"'s errors: /'
    grep -E "^[0-9:.]+ +ERROR +Validation" "$d/Build/gpuav.log" \
        | sed -E 's/^[0-9:.]+ +ERROR +Validation +//; s/ +[A-Za-z]+\.cpp:[0-9]+$//; s/0x[0-9a-f]*([0-9a-f])\b/0x...\1/g' \
        | sort | uniq -c
    grep -o "VUID-[A-Za-z0-9_-]*" "$d/Build/gpuav.log" | sort | uniq -c
    grep -h "Shader validation error occurred at" "$d/Build/gpuav.log" | sed -E 's|.*/Source/|    at Source/|' | sort | uniq -c
    grep -E "Finished:|The validation layer reported" "$d/Build/gpuav.log" | sed -E 's/^[0-9:.]+ +[A-Z]+ +[A-Za-z]+ +//; s/ +[A-Za-z]+\.cpp:[0-9]+$//'
}
run_b reference-b-skew-4 4 ""
run_b b28-not-rounded-skew-4 4 "$HERE/variants/b28-not-rounded.patch"
rm -rf "$WORK"
