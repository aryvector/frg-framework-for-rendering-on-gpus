#!/usr/bin/env bash
# build.sh - build FRG and its apps, from this folder.
#
#   ./build.sh          FRG and every app in apps/ (Release), then FRG installed into install/ for other projects
#   ./build.sh check    the same, then the first app in apps/ runs offscreen for three frames: it must end with exit
#                       code 0 and write its picture
#
# Needs CMake, a C++20 compiler (GCC 13 or newer), and the Vulkan headers, loader and shaderc: your system's packages, or
# the Vulkan SDK with VULKAN_SDK set. Each app ends up in build/apps/NAME/NAME, with its Source/ (its shaders) beside it.
cd "$(dirname "${BASH_SOURCE[0]}")" || exit 1
stop() { printf '\n  %s\n\n' "$1"; exit 1; }
command -v cmake >/dev/null || stop "CMake is not found. Install your system's cmake package."

echo "[1/3] configuring with CMake"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release || stop "The build stopped: the lines above say why."
echo "[2/3] building FRG and the apps, Release"
cmake --build build --config Release --parallel "$(nproc)" || stop "The build stopped: the lines above say why."
echo "[3/3] installing FRG into install/"
cmake --install build --config Release --prefix install || stop "The build stopped: the lines above say why."
if [[ ${1:-} != check ]]; then
    printf '\n  Built. The apps are in build/apps; FRG is installed in install/.\n\n'
    exit 0
fi

app=
for d in apps/*/; do [[ -f $d/CMakeLists.txt ]] && { app=$(basename "$d"); break; }; done
[[ -n $app ]] || stop "There is no app in apps/ to run."
exe=build/apps/$app/$app
[[ -x $exe ]] || stop "$app was built, but its program is not found in build/apps/$app."
out=$PWD/build/check
rm -rf "${out:?}"; mkdir -p "$out"
echo "[check] running $app offscreen for three frames"
"$exe" --frames 3 --output_folder "$out" --output_image "$out/check.png"
rc=$?
(( rc )) && stop "$app ended with exit code $rc. Its log and run summary are in build/check."
[[ -f $out/check.png ]] || stop "$app ran, but wrote no picture to build/check/check.png."
printf '\n  PASS: FRG built, and %s ran and drew its picture, build/check/check.png.\n\n' "$app"
