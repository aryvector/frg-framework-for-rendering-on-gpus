#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 77: the loop lavapipe kept in each of the two intensity kernels at 256 FMAs, from its own print of each compute
# shader's final NIR (GALLIVM_DEBUG=ir), as compiled.sh reads it: bash loops.sh > loops.out
# The first is the kernel with the count in the code, the second the one with the count pushed. @load_ubo is how this
# print names a read of the push constants.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure77.cpp" -o "$B/m77" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
for mode in 0 1; do
    GALLIVM_DEBUG=ir "$B/m77" ir $mode 256 > /dev/null 2> "$B/ir.txt"
    python3 - "$B/ir.txt" "$mode" <<'P'
import re, sys
text = open(sys.argv[1]).read()
nir = text[text.index('shader: MESA_SHADER_COMPUTE'):]
nir = nir[:nir.index('; ModuleID')] if '; ModuleID' in nir else nir
loop = re.search(r'\n(    loop \{.*?\n    \})', nir, re.S)
if loop is None: raise SystemExit('loops.sh: no loop in the print')
print('== 256 FMAs, the count ' + ('in the code' if sys.argv[2] == '0' else 'pushed') + ': the loop')
for line in loop.group(1).split('\n'):
    print(line.rstrip())
P
done
rm -rf "$B"
