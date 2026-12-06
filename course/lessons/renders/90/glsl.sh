#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 90: four things the compiler says of App A's shaders (glslangValidator, compiling for Vulkan 1.3).
#   bash glsl.sh > glsl.out 2>&1
set -u
D=$(cd "$(dirname "$0")" && pwd); T=$(mktemp -d)
python3 /home/you/frgtools/unmark.py "${MAINTAINERS}/lessons/90/answer/a" "$T/a" > /dev/null
S=$T/a/Source/Shaders; cd "$T"
compile() { glslangValidator -V --target-env vulkan1.3 "$1" -o "$1.spv" 2>&1 | grep -v "^$1$" | grep -v '^$' | sed 's/^/    /'; [[ -f "$1.spv" ]] && echo "    compiled, $(stat -c %s "$1.spv") bytes of SPIR-V"; }
echo "1. bunny.frag without its #extension GL_EXT_mesh_shader line:"
grep -v "GL_EXT_mesh_shader" "$S/bunny.frag" > noext.frag; compile noext.frag
echo "2. bunny.mesh declaring max_vertices = 25, max_primitives = 32, and writing the map's cell at vertices 25 to 28:"
sed 's/max_vertices = 29, max_primitives = 34/max_vertices = 25, max_primitives = 32/' "$S/bunny.mesh" > small.mesh; compile small.mesh
echo "3. the three shaders as they are, #version 460, then with #version 450:"
for f in task mesh frag; do
    cp "$S/bunny.$f" "v460.$f"; sed 's/^#version 460$/#version 450/' "$S/bunny.$f" > "v450.$f"
    for v in v460 v450; do echo "  bunny.$f, $(head -1 $v.$f):"; compile "$v.$f"; done
done
echo "4. bunny.task without its EmitMeshTasksEXT line:"
grep -v "EmitMeshTasksEXT" "$S/bunny.task" > nolaunch.task; compile nolaunch.task
glslangValidator --version | head -1
rm -rf "$T"
