#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 47's measurements: measure47.cpp built against the reference engine, as verify_engine.sh builds the tests.
#   bash make.sh COURSE
set -eu
cd "$(dirname "$0")"; C=$1; H=${MAINTAINERS}/engine_reference; W=$(mktemp -d)
cp -r "$C/frg/include" "$W/include"; cp -r "$H/include/." "$W/include/"; cp "$H/refimpl.cpp" "$W/refimpl.cpp"
cd "$C/frg"
g++ -std=c++20 -I "$W/include" -I third_party -I tests tests/TestMain.cpp tests/TestCraft.cpp "$OLDPWD/measure47.cpp" "$W/refimpl.cpp" \
    -DFRG_HAS_SHADERC=1 -lshaderc -o "$W/m" -pthread -lvulkan 2> "$W/build.log" || { grep -m8 error "$W/build.log"; exit 1; }
FRG_NO_RECORD=1 "$W/m" -r=plain 2>&1 | grep -E "^(==|  )" | grep -v -E "^  (ok|[0-9]+ of)"
echo "== the same rounds, with Mesa's own shader cache in a new, empty folder"
echo "   (MESA_SHADER_CACHE_DIR)"
D=$(mktemp -d); MESA_SHADER_CACHE_DIR=$D FRG_NO_RECORD=1 "$W/m" -r=plain 2>&1 | grep -E "^  round"
echo "  afterwards the folder holds $(find "$D" -type f | wc -l) files, $(du -sk "$D" | cut -f1) KiB"; rm -rf "$D"
echo "== and with Mesa's own shader cache turned off (MESA_SHADER_CACHE_DISABLE=true)"
MESA_SHADER_CACHE_DISABLE=true FRG_NO_RECORD=1 "$W/m" -r=plain 2>&1 | grep -E "^  round"
rm -rf "$W"
