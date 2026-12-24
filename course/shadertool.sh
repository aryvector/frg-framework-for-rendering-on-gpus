#!/usr/bin/env bash
# shadertool.sh --file shader.frag [--vert v.vert] [other flags]
# Builds shadertool on first use, and again when its source has changed (a git pull that brings a fixed shadertool), then
# runs it from YOUR current directory, so relative paths (your shader, a spec, --out) mean what you typed.
course=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
. "$course/frg/EngineEnv.sh"
tool=$course/shadertool exe=$course/shadertool/build/shadertool
[[ -n ${VULKAN_SDK:-} && -d $VULKAN_SDK/bin ]] && export PATH="$VULKAN_SDK/bin:$PATH"   # its glslangValidator and spirv-val
if [[ ! -x $exe ]]; then
    echo "building shadertool (first run only; GLFW is built too if it is not installed)..."
elif [[ -n $(find "$tool/src" "$tool/CMakeLists.txt" "$course/tools/course/Progress.hpp" -newer "$exe" -print -quit) ]]; then
    echo "building shadertool again: its source has changed since the last build..."
else
    exec "$exe" "$@"
fi
log=${TMPDIR:-/tmp}/shadertool-build-$UID.log
if ! frg_cmake "$tool" "$tool/build" > "$log" 2>&1; then
    printf '\n  shadertool did not build. The lines that matter:\n\n'
    grep -iE 'error|not found|undefined reference' "$log"
    printf '\n  Full log: %s\n  If the lines above do not explain it, see docs/LINUX-SETUP.md, "If something still fails".\n' "$log"
    exit 1
fi
touch "$exe"      # CMake leaves an unchanged program's time alone
exec "$exe" "$@"
