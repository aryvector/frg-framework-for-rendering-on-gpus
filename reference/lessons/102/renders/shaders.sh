#!/usr/bin/env bash
# Lesson 102: every shader of both apps compiled to Vulkan 1.3 SPIR-V with glslangValidator and checked by spirv-val
# (the framework itself compiles them with shaderc when the app runs); street.frag and petal.frag twice, with no define
# (the emulation, which the course's GPU runs) and with DEVICE_RATES defined (the GPU's path, which no GPU here runs).
#   bash shaders.sh > shaders.out 2>&1
set -u
source /opt/vulkan14/env.sh
HERE=$(cd "$(dirname "$0")" && pwd)
W=$(mktemp -d)
for x in a b; do python3 /home/you/frgtools/unmark.py "$HERE/../answer/$x" "$W/$x" > /dev/null; done
check() {   # $1 file, $2 a define or empty
    local f=$1 out=$W/out.spv def=() label="$(basename "$1")"
    [[ -n "$2" ]] && { def=(-D"$2"=1); label="$label with $2"; }
    if glslangValidator -V --target-env vulkan1.3 "${def[@]}" "$f" -o "$out" > "$W/log" 2>&1 && spirv-val --target-env vulkan1.3 "$out" >> "$W/log" 2>&1; then
        echo "$label: compiled, spirv-val ok"
    else
        echo "$label: FAILED"; cat "$W/log"
    fi
}
for f in "$W"/a/Source/Shaders/rates.comp "$W"/a/Source/Shaders/street.vert "$W"/a/Source/Shaders/street.frag \
         "$W"/b/Source/Shaders/petal.vert "$W"/b/Source/Shaders/petal.frag; do
    check "$f" ""
done
check "$W"/a/Source/Shaders/street.frag DEVICE_RATES
check "$W"/b/Source/Shaders/petal.frag DEVICE_RATES
echo "glslangValidator: $(glslangValidator --version | head -1); spirv-val: $(spirv-val --version | head -1)"
rm -rf "$W"
