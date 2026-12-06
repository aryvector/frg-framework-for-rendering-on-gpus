#!/usr/bin/env bash
export FRG_NO_RECORD=1   # verification never writes to anyone's progress
# Proves the engine's tests against the reference implementation.
# Usage: verify_engine.sh <course root>
#   Assembles ONE directory: the course's headers as shipped (include/<Module>/), with the
#   reference template headers laid over them, and refimpl.cpp beside them.
#   Everything compiles from there, so every #include resolves to the same file.
#   (An earlier version compiled refimpl.cpp from this bundle's folder, where a
#   quoted include found the bundle's copy of a header while other headers found
#   the assembled copy — two definitions of one template in one translation unit.)
set -eu
C=$1; H=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d)
cp -r "$C/frg/include" "$W/include"
cp -r "$H/include/." "$W/include/"   # the reference template headers, laid over the shipped ones
cp "$H/refimpl.cpp" "$W/refimpl.cpp"
cd "$C/frg"
# Lesson 21 compiles GLSL with shaderc: link it when present, as TestEngine does.
SHADERC=""
if [[ -f /usr/include/shaderc/shaderc.hpp ]]; then SHADERC="-DFRG_HAS_SHADERC=1 -lshaderc"; fi
if ! g++ -std=c++20 -I "$W/include" -I third_party -I tests tests/TestMain.cpp tests/TestCraft.cpp tests/TestBonus.cpp \
       tests/Test[0-9]*.cpp "$W/refimpl.cpp" $SHADERC -o "$W/t" -pthread -lvulkan 2> "$W/build.log"; then
    echo "  BUILD FAILED — first errors:"; grep -m5 "error" "$W/build.log"; exit 1
fi
"$W/t" -r=plain | grep -E "passing|FAILED"
