#!/usr/bin/env bash
# Lesson 75: the addresses not rounded up, seen by the layer's GPU-assisted validation. Each app as offset.sh makes it
# (the buffer's address forced SKEW bytes past a multiple of 64, offset.sh's own edit), run by hand as RunApps runs it
# but with GPU-assisted validation switched on from outside (VK_LAYER_GPUAV_ENABLE=1) and 2 frames. The GPU-assisted
# checks see each shader's loads and stores through an address, and compare the address with the instruction's
# Aligned operand (VUID-RuntimeSpirv-PhysicalStorageBuffer64-06315). For each run: the exit code, where offset.sh
# says the data went, the layer's errors (each different one once, with how many times it came; an address printed
# as 0x... and its last hex digit: the rest varies from run to run), the VUID, and what the framework said at the end.
#   bash gpuav.sh > gpuav.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
WORK=/tmp/work-0/gpuav75
rm -rf "$WORK"; mkdir -p "$WORK"
source /opt/vulkan14/env.sh   # validation layer 1.4.357
SKEW_PY=$(sed -n "/^SKEW_PY='/,/^'$/p" "$HERE/offset.sh" | sed '1d;$d')   # offset.sh's edit, word for word

run() {   # $1 name, $2 app (a or b), $3 skew, $4 patch or empty
    local d=$WORK/$1
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null
    echo "==== $1, VK_LAYER_GPUAV_ENABLE=1: --frames 2"
    if [[ -n "$4" ]]; then sed -n '1p' "$4"; (cd "$d" && patch -s -p1 < "$4") || { echo "the patch does not apply"; return; }; fi
    local file=$d/Source/Orrery.cpp; [[ $2 == b ]] && file=$d/Source/Soup.cpp
    python3 -c "$SKEW_PY" "$file" "$2" "$3" || return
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

run reference-a-skew-4 a 4 ""
run a23-pool-not-rounded-skew-4 a 4 "$HERE/variants/a23-pool-not-rounded.patch"
run reference-b-skew-4 b 4 ""
run b16-soup-not-rounded-skew-4 b 4 "$HERE/variants/b16-soup-not-rounded.patch"
run b16-soup-not-rounded-skew-8 b 8 "$HERE/variants/b16-soup-not-rounded.patch"
rm -rf "$WORK"
echo "gpuav exit 0"
