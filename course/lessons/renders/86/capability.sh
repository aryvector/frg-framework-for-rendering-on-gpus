#!/usr/bin/env bash
# Lesson 86: the SPIR-V capabilities pyramid.comp declares, as written (each image of levels named by a constant) and
# with levels[k] indexed by the loop's k (variants/a14-dynamic-index.patch), compiled by glslangValidator.
#   bash capability.sh > capability.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
source /opt/vulkan14/env.sh
W=$(mktemp -d)
python3 /home/you/frgtools/unmark.py "$HERE/../answer/a" "$W/as-written" > /dev/null
python3 /home/you/frgtools/unmark.py "$HERE/../answer/a" "$W/dynamic" > /dev/null
(cd "$W/dynamic" && patch -s -p1 < "$HERE/variants/a14-dynamic-index.patch")
glslangValidator --version | head -1
for v in as-written dynamic; do
    echo "==== pyramid.comp, $v"
    grep -n "levels\[" "$W/$v/Source/Shaders/pyramid.comp" | sed 's/^/    /'
    glslangValidator -V "$W/$v/Source/Shaders/pyramid.comp" -o "$W/$v.spv" > /dev/null && spirv-dis "$W/$v.spv" | grep "OpCapability" | sed 's/^ */    /'
done
rm -rf "$W"
