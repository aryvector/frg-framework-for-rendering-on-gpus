"""Lesson 54, Step 11's rule "each level's bytes are compared at its offset, that level's bytes only": where the sample's
S8_UINT image (13 x 7, the whole chain, 2 layers) has padding, by the header's rule (each level starts at the end of the
one before rounded up to 4, for a stencil format; one byte a texel), and which random bytes the answer's test puts there
(std::mt19937 seeded 54, each byte the low 8 bits of one number, as answer/MyTests.cpp makes them). CPU only.
    python3 padding.py > padding.out
"""


class Mt19937:
    """std::mt19937, as the C++ standard defines it (checked below against the standard's 10000th value)."""

    def __init__(self, seed):
        self.mt = [seed & 0xFFFFFFFF] + [0] * 623
        for i in range(1, 624):
            self.mt[i] = (1812433253 * (self.mt[i - 1] ^ (self.mt[i - 1] >> 30)) + i) & 0xFFFFFFFF
        self.i = 624

    def __call__(self):
        if self.i >= 624:
            for k in range(624):
                y = (self.mt[k] & 0x80000000) | (self.mt[(k + 1) % 624] & 0x7FFFFFFF)
                self.mt[k] = self.mt[(k + 397) % 624] ^ (y >> 1) ^ (0x9908B0DF if y & 1 else 0)
            self.i = 0
        y = self.mt[self.i]
        self.i += 1
        y ^= y >> 11
        y ^= (y << 7) & 0x9D2C5680
        y ^= (y << 15) & 0xEFC60000
        y ^= y >> 18
        return y & 0xFFFFFFFF


check = Mt19937(5489)
for _ in range(9999):
    check()
assert check() == 4123659995, "not std::mt19937: the standard's 10000th value of the default seed is 4123659995"

width, height, layers, levels = 13, 7, 2, 4
end, total, gaps = 0, 0, []
print("S8_UINT 13 x 7, 2 layers, the whole chain (1 byte a texel, levels aligned to 4):")
for k in range(levels):
    start = (end + 3) // 4 * 4
    if start != end:
        gaps.append((end, start))
    size = max(1, width >> k) * max(1, height >> k) * layers
    print(f"  level {k}, {max(1, width >> k)} x {max(1, height >> k)}: bytes {start} to {start + size}")
    end = start + size
rng = Mt19937(54)
data = [rng() & 0xFF for _ in range(end)]
for a, b in gaps:
    print(f"  padding, bytes {a} to {b}: the random bytes there are {', '.join(str(x) for x in data[a:b])}")
