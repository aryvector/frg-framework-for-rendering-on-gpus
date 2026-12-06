#!/usr/bin/env bash
# Lesson 153: the answer's ToHalf and FromHalf against numpy's float16 (IEEE 754 binary16, round to nearest even).
#   bash halfcheck.sh > halfcheck.out
# FromHalf: every finite half pattern. ToHalf: random float bit patterns within +-65504 (seed 1), and every point exactly
# halfway between two neighbouring positive halves.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
python3 - "$D/../answer/main.cpp" "$B/half.hpp" <<'PY'
import sys
s = open(sys.argv[1]).read(); a = s.index('uint16_t ToHalf'); b = s.index('// The input image')
open(sys.argv[2], 'w').write('#include <cstdint>\n#include <cstring>\n' + s[a:b])
PY
cat > "$B/t.cpp" <<'CPP'
#include "half.hpp"
#include <cstdio>
#include <random>
int main(int, char** argv) {
    std::FILE* f = std::fopen(argv[1], "w");
    for (uint32_t h = 0; h < 65536; ++h) { if (((h >> 10) & 0x1F) == 0x1F) continue; const float v = FromHalf(uint16_t(h)); uint32_t x; std::memcpy(&x, &v, 4); std::fprintf(f, "%u %u\n", h, x); }
    std::fclose(f);
    std::FILE* g = std::fopen(argv[2], "w"); std::mt19937 r(1);
    for (int i = 0; i < 2000000; ++i) { const uint32_t x = r(); float v; std::memcpy(&v, &x, 4); if (!(v == v) || v > 65504.f || v < -65504.f) continue; std::fprintf(g, "%u %u\n", x, ToHalf(v)); }
    for (uint32_t h = 0; h < 0x7BFF; ++h) { const float mid = (FromHalf(uint16_t(h)) + FromHalf(uint16_t(h + 1))) / 2; uint32_t x; std::memcpy(&x, &mid, 4); std::fprintf(g, "%u %u\n", x, ToHalf(mid)); }
    std::fclose(g);
}
CPP
g++ -std=c++20 -O1 -I "$B" "$B/t.cpp" -o "$B/t"
"$B/t" "$B/from.txt" "$B/to.txt"
python3 - "$B/from.txt" "$B/to.txt" <<'PY'
import sys, numpy as np
f = np.loadtxt(sys.argv[1], dtype=np.uint32)
want = f[:, 0].astype(np.uint16).view(np.float16).astype(np.float32).view(np.uint32)
print(f'FromHalf: {len(f)} finite half patterns, {int((want != f[:, 1]).sum())} differ from numpy')
t = np.loadtxt(sys.argv[2], dtype=np.uint32)
want = t[:, 0].view(np.float32).astype(np.float16).view(np.uint16)
print(f'ToHalf: {len(t)} floats, {int((want != t[:, 1].astype(np.uint16)).sum())} differ from numpy')
PY
rm -rf "$B"
