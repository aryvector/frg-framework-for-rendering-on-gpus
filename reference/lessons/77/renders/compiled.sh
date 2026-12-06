#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 77: what llvmpipe compiled for the intensity kernels of make.sh's cases 2 and 3, from lavapipe's own print of
# each compute shader's final NIR (GALLIVM_DEBUG=ir): bash compiled.sh > compiled.out
# For each kernel: whether a loop is left, how many float multiplies and adds it holds, any ffma, and whether the loop
# reads the push constant on each pass. The LLVM IR made from it, and what LLVM did next, is not printed by this build.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure77.cpp" -o "$B/m77" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
echo "the NIR lavapipe compiled for each kernel (GALLIVM_DEBUG=ir):"
echo "  the count    FMAs  a loop  fmul  fadd  ffma  the push constant read on each pass"
for mode in 0 1; do
    for k in 4 16 64 256 1024; do
        GALLIVM_DEBUG=ir "$B/m77" ir $mode $k > /dev/null 2> "$B/ir.txt"
        python3 - "$B/ir.txt" "$k" "$mode" <<'P'
import re, sys
text = open(sys.argv[1]).read()
nir = text[text.index('shader: MESA_SHADER_COMPUTE'):]
nir = nir[:nir.index('; ModuleID')] if '; ModuleID' in nir else nir
loop = re.search(r'\n\s*loop \{(.*?)\n    \}', nir, re.S)
count = lambda op, t: len(re.findall(r'= ' + op + r' ', t))
reads = loop is not None and '@load_ubo' in loop.group(1)
print(f'  {"in the code" if sys.argv[3] == "0" else "pushed":11s}{int(sys.argv[2]):5d}  {"yes" if loop else "no":6s}  '
      f'{count("fmul", nir):4d}  {count("fadd", nir):4d}  {count("ffma", nir):4d}  {"yes" if reads else "no" if loop else "no loop"}')
P
    done
done
rm -rf "$B"
