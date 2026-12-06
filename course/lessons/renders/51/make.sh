#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
# Lesson 51's measurements: measure51.cpp built against the reference engine, as verify_engine.sh builds the tests.
#   bash make.sh COURSE
set -eu
[ -f /opt/vulkan14/env.sh ] && source /opt/vulkan14/env.sh   # the 1.4.357 loader and validation layer, as the tests use them: without it no layer is found
cd "$(dirname "$0")"; C=$1; H=${MAINTAINERS}/engine_reference; W=$(mktemp -d)
cp -r "$C/frg/include" "$W/include"; cp -r "$H/include/." "$W/include/"; cp "$H/refimpl.cpp" "$W/refimpl.cpp"
cd "$C/frg"
g++ -std=c++20 -I "$W/include" -I third_party -I tests tests/TestMain.cpp tests/TestCraft.cpp "$OLDPWD/measure51.cpp" "$W/refimpl.cpp" \
    -DFRG_HAS_SHADERC=1 -lshaderc -o "$W/m" -pthread -lvulkan 2> "$W/build.log" || { grep -m8 error "$W/build.log"; exit 1; }
FRG_NO_RECORD=1 "$W/m" -r=plain 2>&1 | grep -E "^(==|  )" | grep -v -E "^  (ok|[0-9]+ of)"
rm -rf "$W"
