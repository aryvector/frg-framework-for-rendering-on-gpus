#!/usr/bin/env bash
# Lesson 152: the reference app with synchronization validation on (VK_LAYER_ENABLES, as Lesson 109 sets it), and the same
# app with no barrier after any dispatch; a control with a hazard the layer does report proves it is on.
#   bash syncval.sh SCRATCH_COURSE > syncval.out
# SCRATCH_COURSE: a copy of the course with the reference engine, as appsim.py makes one. Each app is built by RunApps.sh,
# then run on its own, in its own process.
set -u
W=$1; A=$W/apps/lesson152; REF=/tmp/bundle/reference_apps/lesson152; T=$(mktemp -d)
cp /home/you/gpud-course/apps/lesson152/{README.md,expected.spec} "$A/"
cp "$REF/shader.comp" "$A/shader.comp"
one() {   # title, python replacement (or nothing)
    cp "$REF/main.cpp" "$A/main.cpp"
    [ -n "$2" ] && python3 -c "$2" "$A/main.cpp"
    (cd "$W" && FRG_NO_RECORD=1 ./RunApps.sh 152 > "$T/runapps.txt" 2>&1)
    VK_LAYER_ENABLES=VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT timeout 300 "$A/build/app" --out "$T/$3.png" > "$T/$3.log" 2>&1
    local code=$?
    local hz=$(grep -o 'SYNC-HAZARD-[A-Z-]*' "$T/$3.log" | sort | uniq -c | sed 's/^ *//' | tr '\n' ' ' | sed 's/ $//')
    local same="the picture differs from the unchanged app's"
    cmp -s "$T/$3.png" "$T/ref.png" && same="the picture the same as the unchanged app's, to the byte"
    [ "$3" = ref ] && same="the picture kept to compare"
    echo "$1"
    echo "    exit code $code; synchronization hazards reported: ${hz:-none}"
    echo "    $same"
}
one "1. the reference app, unchanged" "" ref
one "2. no barrier after any dispatch" "
import sys; p = sys.argv[1]; s = open(p).read(); a = '            vkCmdPipelineBarrier2(cb, &dependency);\n'
assert s.count(a) == 1; open(p, 'w').write(s.replace(a, ''))" nobarrier
one "3. control: the frame copied without its transition, in GENERAL" "
import sys; p = sys.argv[1]; s = open(p).read()
a = '        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);\n'
b = 'vkCmdCopyImageToBuffer(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,'
assert s.count(a) == 1 and s.count(b) == 1
open(p, 'w').write(s.replace(a, '').replace(b, 'vkCmdCopyImageToBuffer(cb, image.Handle(), VK_IMAGE_LAYOUT_GENERAL,'))" control
rm -rf "$T"
