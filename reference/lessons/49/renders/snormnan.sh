#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 49, Step 9: FloatToSnorm without its NaN check. The reference engine with that one line taken out, against
# Lesson 49's tests.   bash snormnan.sh COURSE > snormnan.out
set -eu
C=$1; H=/tmp/bundle/engine_reference; W=$(mktemp -d -p "${TMPDIR:-/tmp}")
cp -r "$C/frg/include" "$W/include"; cp -r "$H/include/." "$W/include/"
LINE='    if (std::isnan(value)) return 0;'
NEXT='    const double r = std::clamp(double(value), -1.0, 1.0) * double((int64_t(1) << (bits - 1u)) - 1);'
python3 - "$H/refimpl.cpp" "$W/mut.cpp" "$LINE" "$NEXT" <<'PY'
import sys
src, dst, line, nxt = sys.argv[1:]
t = open(src).read()
a = line + '\n' + nxt
assert t.count(a) == 1, 'the check before FloatToSnorm\'s product is not in refimpl.cpp once'
open(dst, 'w').write(t.replace(a, nxt))
PY
cd "$C/frg"
g++ -std=c++20 -O0 -I "$W/include" -I third_party -I tests tests/TestMain.cpp tests/TestCraft.cpp tests/Test49Formats.cpp "$W/mut.cpp" \
    -DFRG_HAS_SHADERC=1 -lshaderc -o "$W/t" -pthread -lvulkan 2> "$W/build.log" || { grep -m5 error "$W/build.log"; exit 1; }
echo "== FloatToSnorm without its NaN check"
FRG_NO_RECORD=1 "$W/t" -r=plain 2>&1 | grep -E "^  (FAILED|[0-9]+ of)|FloatToSnorm|nan" | head -20
rm -rf "$W"
