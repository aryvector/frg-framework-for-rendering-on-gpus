#!/usr/bin/env bash
# Lesson 90: do the task and mesh shaders need #version 460? Each compiled as the reference app has it, then at 450.
# Needs the maintainer's reference app for its argument: bash glsl450.sh REFERENCE_APP_FOLDER > glsl450.out
set -u
R=$1; T=$(mktemp -d)
for f in shader.task shader.mesh; do
    cp "$R/$f" "$T/460.${f#shader.}"
    sed 's/^#version 460$/#version 450/' "$R/$f" > "$T/450.${f#shader.}"
done
cd "$T"
for f in 460.task 450.task 460.mesh 450.mesh; do
    printf '%s, first line "%s": ' "$f" "$(head -1 "$f")"
    if out=$(glslangValidator -V --target-env vulkan1.3 "$f" -o "$f.spv" 2>&1); then echo "compiled, $(stat -c %s "$f.spv") bytes of SPIR-V"
    else echo "refused:"; echo "$out" | sed 's/^/    /'; fi
done
glslangValidator --version | head -1
rm -rf "$T"
