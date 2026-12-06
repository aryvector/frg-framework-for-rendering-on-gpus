#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 50's measurements: measure50.cpp built against the reference engine, as verify_engine.sh builds the tests,
# with Test50FormatSupport.cpp, whose agreement test's MESSAGE line (how many images, how many refused) ends the output.
#   bash make.sh COURSE
set -eu
cd "$(dirname "$0")"; C=$1; H=${MAINTAINERS}/engine_reference; W=$(mktemp -d)
cp -r "$C/frg/include" "$W/include"; cp -r "$H/include/." "$W/include/"; cp "$H/refimpl.cpp" "$W/refimpl.cpp"
cd "$C/frg"
g++ -std=c++20 -I "$W/include" -I third_party -I tests tests/TestMain.cpp tests/TestCraft.cpp tests/Test50FormatSupport.cpp "$OLDPWD/measure50.cpp" "$W/refimpl.cpp" \
    -DFRG_HAS_SHADERC=1 -lshaderc -o "$W/m" -pthread -lvulkan 2> "$W/build.log" || { grep -m8 error "$W/build.log"; exit 1; }
FRG_NO_RECORD=1 "$W/m" -r=plain -tc="Lesson 50 measurements" 2>&1 | grep -E "^(==|  )" | grep -v -E "^  (ok|[0-9]+ of)"
echo "== the agreement test (Test50: CheckImageSupport refuses what the validation layer would object to), its MESSAGE"
FRG_NO_RECORD=1 "$W/m" -r=console -tc="CheckImageSupport refuses what the validation layer would object to" 2>&1 \
    | grep -E "MESSAGE: |^\[doctest\] (test cases|assertions)" | sed -E 's/^.*MESSAGE: /  /; s/^\[doctest\] /  /'
rm -rf "$W"
