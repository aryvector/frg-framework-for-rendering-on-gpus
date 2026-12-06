#!/usr/bin/env bash
# Lesson 125, Step 10's rule: the two raster shaders compiled at #version 450. bash glsl.sh SHADERS > glsl.out
# (SHADERS: the reference app's folder, /tmp/bundle/reference_apps/lesson125; a learner's course does not have it.)
set -u
B=$(mktemp -d)
for f in scene.vert arrow.frag; do
    sed 's/^#version 460$/#version 450/' "$1/$f" > "$B/$f"
    echo "glslangValidator -V --target-env vulkan1.2 $f   (its first line: $(head -1 "$B/$f"))"
    (cd "$B" && glslangValidator -V --target-env vulkan1.2 "$f" -o "$f.spv" 2>&1 | sed '/^$/d'; echo "exit code ${PIPESTATUS[0]}")
done
rm -rf "$B"
