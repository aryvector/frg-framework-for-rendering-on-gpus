#!/usr/bin/env bash
# Run b10 (texture() in place of textureLod(..., 0.0) in App B's ao.comp) passes every check. Why: in a compute shader
# glslang compiles texture() to a sample at an explicit level 0, the same instruction textureLod gives. Both shaders
# compiled, their sampling instructions printed, and the two modules compared.   bash texture.sh > texture.out
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
T=$(mktemp -d)
python3 /home/you/frgtools/unmark.py "$HERE/../answer/b" "$T/ref" > /dev/null
cp -r "$T/ref" "$T/b10"
(cd "$T/b10" && sed -n '3,$p' "$HERE/variants/b10-texture-implicit.patch" | patch -s -p1)
glslangValidator --version | head -1
for v in ref b10; do
    glslangValidator --target-env vulkan1.3 -V "$T/$v/Source/Shaders/ao.comp" -o "$T/$v.spv" > /dev/null || { echo "$v did not compile"; exit 1; }
    echo "== $v: $(grep -o 'texture[A-Za-z]*(cobbles[^)]*)' "$T/$v/Source/Shaders/ao.comp")"
    spirv-dis --no-header --no-color "$T/$v.spv" | grep -E 'OpImageSample' | sed 's/^ *//'
done
cmp -s "$T/ref.spv" "$T/b10.spv" && echo "the two modules: identical" || echo "the two modules: different"
rm -rf "$T"
