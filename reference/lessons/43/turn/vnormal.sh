#!/usr/bin/env bash
# Lesson 43, Step 11: the answer with an input the quad's vertex shader does not write, v_normal at location 1,
# declared and never read.
# bash vnormal.sh COURSE > vnormal.out   (validation layer 1.4.357: /opt/vulkan14/env.sh)
source /opt/vulkan14/env.sh
export FRG_NO_RECORD=1
C=$1; H=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d)
sed 's|^layout(location = 0) out vec4 out_color;|layout(location = 1) in vec3 v_normal;\nlayout(location = 0) out vec4 out_color;|' "$H/../shaders/step-11.frag" > "$W/vnormal.frag"
echo "== $(vulkaninfo --summary 2>/dev/null | grep -E 'VK_LAYER_KHRONOS_validation' | tr -s ' ')"
echo "== $(vulkaninfo --summary 2>/dev/null | grep -E 'deviceName|apiVersion' | tr -s ' \t' ' ' | tr '\n' ';')"
grep -n "v_normal" "$W/vnormal.frag"
cd "$W" && "$C/shadertool.sh" --file vnormal.frag --check "$C/shader-specs/lesson43.spec" 2>&1
echo "exit $?"
rm -rf "$W"
