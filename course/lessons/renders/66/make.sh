#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 66's measurements: bash make.sh COURSE > make.out 2> words.out
# First measure66.cpp, in plain Vulkan with synchronization validation: barriers between two uses of one image. Then
# Lesson 36's measure36.cpp, built against the reference engine with the barrier into PRESENT_SRC_KHR given the
# destination stage BOTTOM_OF_PIPE, the stage the specification's note on presenting recommends (spec357.txt), and again
# with NONE, Lesson 36's mistake, as the control: 8 frames presented with each, under the course's layer (1.4.357) and
# then under the system's layer 1.3.275 (Ubuntu's, its manifest set
# aside when the course moved to 1.4.357; a copy of it here names its library by full path, so that LD_LIBRARY_PATH's
# 1.4.357 library is not loaded in its place). Each run's "layer loaded" line is the library the loader opened
# (glibc's LD_DEBUG) and its manifest's api_version. words.out holds the layer's message for each kind of error.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d); C=$1; H=${MAINTAINERS}/engine_reference
g++ -std=c++20 -O1 "$D/measure66.cpp" -o "$B/m66" -lvulkan -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m66" 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
L="$B/l275"; mkdir "$L"
sed 's#"library_path": "libVkLayer_khronos_validation.so"#"library_path": "/usr/lib/x86_64-linux-gnu/libVkLayer_khronos_validation.so"#' \
    /usr/share/vulkan/explicit_layer.d/VkLayer_khronos_validation.json.system-1.3.275 > "$L/VkLayer_khronos_validation.json"
grep -q '"/usr/lib/x86_64-linux-gnu/libVkLayer_khronos_validation.so"' "$L/VkLayer_khronos_validation.json"
frames() {   # frames W LABEL MANIFEST-FOLDER: the frames, then which layer library was loaded, and its manifest's version
    VK_LAYER_PATH=$3 LD_DEBUG=files LD_DEBUG_OUTPUT="$1/ld" FRG_M36_LABEL="$2" FRG_NO_RECORD=1 timeout 300 "$1/m" -r=plain 2>&1 |
        grep -E "^(==|  )" | grep -v -E "^  (ok|[0-9]+ of)" || true
    local so; so=$(cat "$1"/ld.* | grep -o 'calling init: [^ ]*libVkLayer_khronos_validation.so' | sort -u | sed 's/^calling init: //'); rm -f "$1"/ld.*
    echo "  layer loaded: ${so:-none}, manifest api_version $(grep -o '"api_version": *"[0-9.]*"' "$3"/VkLayer_khronos_validation.json | grep -o '[0-9][0-9.]*')"
}
present() {   # present STAGE: the reference with the PRESENT_SRC_KHR row's destination stage STAGE, its frames under both layers
    local W="$B/$1"; mkdir "$W"
    python3 - "$H/refimpl.cpp" "$W/refimpl.cpp" "$1" <<'PY2'
import sys; src, dst, stage = sys.argv[1:]; s = open(src).read()
old = 'case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR: m.dstStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;'
assert s.count(old) == 1; open(dst, 'w').write(s.replace(old, f'case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR: m.dstStage = VK_PIPELINE_STAGE_2_{stage};'))
PY2
    cp -r "$C/frg/include" "$W/include"; cp -r "$H/include/." "$W/include/"
    (cd "$C/frg" && g++ -std=c++20 -I "$W/include" -I third_party -I tests tests/TestMain.cpp tests/TestCraft.cpp "$D/../36/measure36.cpp" \
        "$W/refimpl.cpp" -DFRG_HAS_SHADERC=1 -lshaderc -o "$W/m" -pthread -lvulkan 2> "$W/build.log") || { grep -m8 -A3 error "$W/build.log" >&2; exit 1; }
    frames "$W" "present stage ${1%_BIT}, layer 1.4.357" "$VK_LAYER_PATH"
    frames "$W" "present stage ${1%_BIT}, layer 1.3.275" "$L"
}
present BOTTOM_OF_PIPE_BIT
present NONE
rm -rf "$B"
