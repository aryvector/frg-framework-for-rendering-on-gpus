#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh
# Lesson 96, Step 10: where GLSL asks for `flat` on a whole number passed from the vertex shader to the fragment
# shader. Two small shaders, each compiled without it (glslangValidator, the compiler shaderc is built on).
#   bash flat.sh > flat.out 2>&1
set -u
B=$(mktemp -d)
glslangValidator --version | head -1
printf '#version 460\nlayout(location = 0) in vec3 position;\nlayout(location = 2) in uint place;\nlayout(location = 1) out uint outPlace;\nvoid main() { outPlace = place; gl_Position = vec4(position, 1.0); }\n' > "$B/noflat.vert"
printf '#version 460\nlayout(location = 1) in uint place;\nlayout(location = 0) out uint outPlace;\nvoid main() { outPlace = place + 1u; }\n' > "$B/noflat.frag"
for f in noflat.vert noflat.frag; do
    echo "==== $f: the whole number without flat"
    (cd "$B" && glslangValidator -V "$f" -o "$f.spv" 2>&1 | grep -v '^$'; echo "exit code ${PIPESTATUS[0]}")
done
rm -rf "$B"
