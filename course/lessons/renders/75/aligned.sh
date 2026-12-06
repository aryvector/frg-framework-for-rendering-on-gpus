#!/usr/bin/env bash
# Lesson 75: what buffer_reference_align = 16 tells the driver. Each finished shader that reads through a reference is
# compiled (glslangValidator, Vulkan 1.3 SPIR-V) and disassembled (spirv-dis); printed: every load or store through a
# reference, with the access chain before it, whose member index says which field it is (Node: 0 next, 1 orbit, 2 size,
# 3 phase, 4 speed, 5 colour). "Aligned N" is the compiler's word to the driver that the address is a multiple of N.
#   bash aligned.sh > aligned.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
W=$(mktemp -d)
for x in a b; do python3 /home/you/frgtools/unmark.py "$HERE/../answer/$x" "$W/$x" > /dev/null; done
glslangValidator --version | head -1
for s in a/Source/Shaders/orrery.vert a/Source/Shaders/trail.vert a/Source/Shaders/orrery.frag \
         b/Source/Shaders/soup.comp b/Source/Shaders/soup.vert; do
    echo "==== $(basename "$s")"
    glslangValidator -V --target-env vulkan1.3 "$W/$s" -o "$W/out.spv" > /dev/null || { echo "did not compile"; continue; }
    spirv-dis "$W/out.spv" | grep -B1 "Aligned" | grep -v '^--' | sed -E 's/^ +//'
done
rm -rf "$W"
