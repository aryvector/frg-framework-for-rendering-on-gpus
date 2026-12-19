#!/usr/bin/env bash
R="$(cd "$(dirname "$0")/../../.." && pwd)"   # the reference folder
# Lesson 75: the reference app's shader compiled with and without buffer_reference_align = 16, and the two SPIR-V
# disassemblies compared. Needs the maintainer's reference app (reference/reference_apps/lesson75): align.sh > align.txt
REF=$R/reference_apps/lesson75/shader.comp
T=$(mktemp -d)
cp "$REF" "$T/with.comp"
sed 's/, buffer_reference_align = 16//' "$REF" > "$T/without.comp"
echo "lines naming buffer_reference_align: with $(grep -c buffer_reference_align "$T/with.comp"), without $(grep -c buffer_reference_align "$T/without.comp")"
for v in with without; do
    glslangValidator -V --target-env vulkan1.3 "$T/$v.comp" -o "$T/$v.spv" > /dev/null || echo "$v: did not compile"
    spirv-dis "$T/$v.spv" > "$T/$v.txt"
done
echo "the loads through a reference, with:"
grep -o 'OpLoad %[A-Za-z0-9_]* %[0-9]* Aligned [0-9]*' "$T/with.txt" | sed 's/^/    /'
if diff -q "$T/with.txt" "$T/without.txt" > /dev/null; then echo "without: the same SPIR-V, instruction for instruction"
else echo "without: the SPIR-V differs:"; diff "$T/with.txt" "$T/without.txt" | sed 's/^/    /'; fi
rm -rf "$T"
