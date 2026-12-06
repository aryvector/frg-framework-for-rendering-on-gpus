#!/usr/bin/env bash
# Lesson 154: every shader of both finished apps compiled with glslangValidator (Vulkan 1.3 target) and checked with
# spirv-val; light.frag twice, as the emulation and with DEVICE_RATES (the GPU's path, which this machine cannot run).
# bash shaders.sh > shaders.out
set -u
source /opt/vulkan14/env.sh
HERE=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d)
for app in a b; do python3 /home/you/frgtools/unmark.py "$HERE/../answer/$app" "$W/$app" > /dev/null; done
check() {   # $1 shader, $2 label, $3 extra flags
    if glslangValidator --target-env vulkan1.3 $3 -o "$W/x.spv" "$1" > "$W/log" 2>&1 && spirv-val --target-env vulkan1.3 "$W/x.spv" >> "$W/log" 2>&1
    then echo "$2: compiled, spirv-val ok"; else echo "$2: FAILED"; cat "$W/log"; fi
}
for f in "$W"/a/Source/Shaders/* "$W"/b/Source/Shaders/*; do
    app=$(basename "$(dirname "$(dirname "$(dirname "$f")")")")
    check "$f" "154$app $(basename "$f")" ""
done
check "$W/b/Source/Shaders/light.frag" "154b light.frag with DEVICE_RATES" "-DDEVICE_RATES=1"
rm -rf "$W"
echo "shaders exit 0"
