#!/usr/bin/env bash
# Lesson 153's measurements: bash make.sh COURSE SHADERS > make.out 2> words.out
# (COURSE: the course folder, for the checker; SHADERS: the folder of the app's portable.comp and coopmat.comp,
# /tmp/bundle/reference_apps/lesson153.) The course's own checker, tools/verify/coopmat/build153.cpp, built with g++ and
# run on this machine's GPU with the reference app's portable.comp and coopmat.comp, compiled by glslangValidator and
# checked by spirv-val; then with portable.comp changed one way at a time. The picture shown on the page goes to
# 153-given.png here. Needs the maintainer's files (the reference app); a learner's course does not have them.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d); C=$1; S=$2
g++ -std=c++20 -O2 "$C/tools/verify/coopmat/build153.cpp" -o "$B/check" -lvulkan 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
fold86() {   # lines longer than 86 characters broken at a space, the rest indented two more: the page shows 86 a line
    python3 -c "
import sys, textwrap
for line in sys.stdin.read().splitlines():
    lead = len(line) - len(line.lstrip())
    print(textwrap.fill(line, 86, subsequent_indent=' ' * (lead + 2), break_long_words=False, break_on_hyphens=False) if line.strip() else line)"
}
spv() {   # name, source: compile for Vulkan 1.3, validate, and say which cooperative-matrix instructions it holds
    glslangValidator -V --target-env vulkan1.3 "$2" -o "$B/$1.spv" > "$B/glslang.log" 2>&1 || { cat "$B/glslang.log"; exit 1; }
    spirv-val --target-env vulkan1.3 "$B/$1.spv" > "$B/val.log" 2>&1 && local val="spirv-val passes" || local val="spirv-val FAILS"
    local ops=$(spirv-dis "$B/$1.spv" | grep -o 'OpCooperativeMatrix[A-Za-z]*KHR' | sort -u | tr '\n' ' ')
    echo "  $(basename "$2"): $val; ${ops:-no cooperative-matrix instructions}" | fold86
}
echo "the reference app's shaders, compiled with glslangValidator for Vulkan 1.3:"
spv portable "$S/portable.comp"
spv coopmat "$S/coopmat.comp"
run() {   # title: run the checker in B, where portable.spv and coopmat.spv are
    echo "$1"
    # The checker's own lines, indented; the file name of its picture left out, and a validation message cut to its VUID
    # and the capability it names.
    (cd "$B" && ./check given 2>&1 | grep -v 'Loader Message' | grep -v 'image from the' | sed 's/^  /    /' \
        | sed -E 's/VALIDATION: Validation Error: \[ (VUID-[^ ]+) \].*(SPIR-V Capability [A-Za-z0-9]+ was declared).*(shaderFloat16).*/VALIDATION: \1\n      \2, but not enabled: \3/' \
        | fold86) || true
}
run "1. as written"
python3 - "$B" <<'PY'
from PIL import Image; import sys
im = Image.frombytes('RGBA', (256, 128), open(sys.argv[1] + '/given.raw', 'rb').read()).convert('RGB')
im.resize((512, 256), Image.NEAREST).save(sys.argv[1] + '/153-given.png')
PY
cp "$B/153-given.png" "$D/153-given.png"
variant() {   # title, from, to: portable.comp with one change
    python3 -c "
import sys; s = open(sys.argv[1]).read(); assert s.count(sys.argv[2]) == 1, sys.argv[2]
open(sys.argv[3], 'w').write(s.replace(sys.argv[2], sys.argv[4]))" "$S/portable.comp" "$2" "$B/changed.comp" "$3"
    glslangValidator -V --target-env vulkan1.3 "$B/changed.comp" -o "$B/portable.spv" > "$B/glslang.log" 2>&1 || { cat "$B/glslang.log"; exit 1; }
    run "$1"
}
variant "2. B read transposed" "b.v[k * 16u + col]" "b.v[col * 16u + k]"
variant "3. A's rows 15 apart, not 16" "a.v[row * 16u + k]" "a.v[row * 15u + k]"
variant "4. the sum kept in fp16" "  float sum = 0.0;
  for (uint k = 0u; k < 16u; ++k) sum += float(a.v[row * 16u + k]) * float(b.v[k * 16u + col]);
  c.v[row * 16u + col] = sum;" "  float16_t sum = float16_t(0.0);
  for (uint k = 0u; k < 16u; ++k) sum += a.v[row * 16u + k] * b.v[k * 16u + col];
  c.v[row * 16u + col] = float(sum);"
rm -rf "$B"
