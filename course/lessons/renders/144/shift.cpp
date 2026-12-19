// Lesson 144, Step 9's rule "the direction number is a uint32_t, unsigned": the direction numbers and SobolDimension1(3)
// worked out with the first direction number as `auto v = 1 << 31` (an int), as `uint32_t v = 1 << 31` and as
// `uint32_t v = 1u << 31`.
//     cl /nologo /std:c++20 /O1 shift.cpp && shift > shift.out      (in a shell where cl runs: a VS Developer prompt)
#include <cstdint>
#include <cstdio>

template <class V> void Show(const char* name, V v)
{
    uint32_t r = 0u;                                   // SobolDimension1(3): bits 0 and 1 set, so v_0 ^ v_1
    const uint32_t v0 = uint32_t(v);
    r ^= uint32_t(v);
    v ^= v >> 1;
    const uint32_t v1 = uint32_t(v);
    r ^= uint32_t(v);
    std::printf("%-24s v_0 0x%08x  v_1 0x%08x  SobolDimension1(3) 0x%08x = %.4f\n", name, v0, v1, r, r / 4294967296.0);
}

int main()
{
    auto a = 1 << 31;                                  // an int: the most negative one
    uint32_t b = 1 << 31;                              // the int stored in a uint32_t: 0x80000000
    uint32_t c = 1u << 31;
    Show("auto v = 1 << 31", a);
    Show("uint32_t v = 1 << 31", b);
    Show("uint32_t v = 1u << 31", c);
}
