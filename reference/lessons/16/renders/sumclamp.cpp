// Lesson 16, Step 10, the rule "no sum is formed": does any of Test16Mapped.cpp's eleven MakeMappedRange calls in its
// arithmetic tests tell the reference end from "a sum, then a check against the memory's size"? Pure arithmetic, no
// Vulkan: the reference's rounding, with the end found either way.   cl /nologo /std:c++20 /EHsc /W3 sumclamp.cpp && sumclamp
#include <cstdint>
#include <cstdio>
using U = uint64_t; const U WHOLE = ~U(0);
struct R { U offset, size; };
R make(U memorySize, U offset, U size, U atomSize, bool sumThenClamp) {
    const U atom = atomSize ? atomSize : 1u; R r{offset / atom * atom, 0};
    if (offset >= memorySize) { r.size = 0; return r; }
    if (size == WHOLE) { r.size = WHOLE; return r; }
    U end = sumThenClamp ? (offset + size > memorySize ? memorySize : offset + size)
                         : (size > memorySize - offset ? memorySize : offset + size);
    U rounded = end; if (U rest = end % atom; rest) rounded = atom - rest > memorySize - end ? memorySize : end + (atom - rest);
    r.size = rounded - r.offset; return r;
}
int main() {
    const U top = ~U(0) - 1u;
    const U cases[][4] = {{4096,100,50,64},{4096,128,64,64},{4096,70,1,64},{4096,4000,96,64},{4090,4050,40,64},{4096,100,WHOLE,64},
                          {4096,4090,1000,64},{4096,5000,WHOLE,64},{top,~U(0)-10u,5,64},{4096,101,7,1},{4096,101,7,0}};
    int same = 0, n = 0;
    for (auto& c : cases) { R a = make(c[0],c[1],c[2],c[3],false), b = make(c[0],c[1],c[2],c[3],true); ++n; same += a.offset==b.offset && a.size==b.size; }
    std::printf("Test16Mapped.cpp's MakeMappedRange cases: %d of %d give the same range with a sum, then a clamp\n", same, n);
    R a = make(4096, 100, ~U(0) - 50u, 64, false), b = make(4096, 100, ~U(0) - 50u, 64, true);
    std::printf("a size that wraps (2^64 - 51 at 100 of 4096): no sum ends at %llu; sum then clamp ends at %llu\n",
                (unsigned long long)(a.offset + a.size), (unsigned long long)(b.offset + b.size));
}
