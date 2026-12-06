#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 41's measurements: measure41.cpp built against the reference engine, as verify_engine.sh builds the tests.
#   bash make.sh COURSE > make.out
set -eu
cd "$(dirname "$0")"; R=$PWD; C=$1; H=${MAINTAINERS}/engine_reference
W=$(mktemp -d)
cp -r "$C/frg/include" "$W/include"; cp -r "$H/include/." "$W/include/"; cp "$H/refimpl.cpp" "$W/refimpl.cpp"
(cd "$C/frg" && g++ -std=c++20 -O1 -I "$W/include" -I third_party -I tests tests/TestMain.cpp tests/TestCraft.cpp "$R/measure41.cpp" \
    "$W/refimpl.cpp" -DFRG_HAS_SHADERC=1 -lshaderc -o "$W/m" -pthread -lvulkan 2> "$W/build.log") || { grep -m8 -A3 error "$W/build.log"; exit 1; }
run() { FRG_NO_RECORD=1 timeout 600 "$W/m" -r=plain 2>&1 | grep -E "^(==|  )" | grep -v -E "^  (ok|[0-9]+ of)"; }
run
rm -rf "$W"
