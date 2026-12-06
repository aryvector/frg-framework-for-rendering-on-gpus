#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 48's measurements: measure48.cpp built against the reference engine, as verify_engine.sh builds the tests.
#   bash make.sh COURSE
set -eu
cd "$(dirname "$0")"; C=$1; H=${MAINTAINERS}/engine_reference; W=$(mktemp -d)
cp -r "$C/frg/include" "$W/include"; cp -r "$H/include/." "$W/include/"; cp "$H/refimpl.cpp" "$W/refimpl.cpp"
cd "$C/frg"
g++ -std=c++20 -I "$W/include" -I third_party -I tests tests/TestMain.cpp tests/TestCraft.cpp "$OLDPWD/measure48.cpp" "$W/refimpl.cpp" \
    -DFRG_HAS_SHADERC=1 -lshaderc -o "$W/m" -pthread -lvulkan 2> "$W/build.log" || { grep -m8 error "$W/build.log"; exit 1; }
FRG_NO_RECORD=1 "$W/m" -r=plain -tce="*no mip levels" 2>&1 | grep -E "^(==|  )" | grep -v -E "^  (ok|[0-9]+ of)"
# The view of no mip levels in a process of its own, so that a crash in that call cannot stop the rest.
( FRG_NO_RECORD=1 "$W/m" -r=plain -tc="*no mip levels" > "$W/zero.log" 2>&1; exit $? ) 2> /dev/null || true
grep -E "^(==|  ours)" "$W/zero.log"
printf "  the validation layer: %s\n" "$(grep -o "VUID-[A-Za-z0-9]*-[A-Za-z0-9]*-[0-9]*" "$W/zero.log" | sort -u | tr "\n" " " | sed "s/ $//")"
grep -o "vkCreateImageView returned.*\|\*\*\* stack smashing detected \*\*\*" "$W/zero.log" | sed "s/^/  then: /"
rm -rf "$W"
