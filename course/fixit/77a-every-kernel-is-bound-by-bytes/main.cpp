// fixit 77a - "Which kernels are bound by bytes?" Run it, read what it reports, and fix Roofline.hpp; leave main.cpp as
// it is.
// The roofs are Lesson 77's, measured on the course's GPU for its kernel of one float an invocation with the count of
// FMAs in the shader's code: 29.89 GB/s and 283.29 GFLOP/s, so the two meet at 9.5 FLOPs a byte (the bytes roof is
// that kernel's, not the GPU's: vec4 loads moved 34.59 GB/s). main.cpp asks the colleague's roofline about three
// kernels of 16 Mi elements, 8 bytes an element, whose answers Lesson 77 measured, and passes when every answer is
// right.
#include "Roofline.hpp"

#include <cmath>
#include <cstdio>

int main()
{
    const double bytesPerSecond = 29.89e9, flopsPerSecond = 283.29e9, elements = 16.0 * 1024 * 1024;
    struct Case { const char* name; double fmas; bool bytesBound; };
    const Case cases[3] = {{"4 FMAs an element", 4, true}, {"64 FMAs an element", 64, false}, {"1024 FMAs an element", 1024, false}};
    int wrong = 0;
    for (const Case& c : cases)
    {
        const colleague::Kernel k{elements * c.fmas * 2.0, elements * 8.0};
        const double intensity = colleague::Intensity(k);
        const double attainable = colleague::Attainable(k, bytesPerSecond, flopsPerSecond);
        const bool bound = colleague::BytesBound(k, bytesPerSecond, flopsPerSecond);
        const double wantIntensity = c.fmas * 2.0 / 8.0;
        const bool right = std::fabs(intensity - wantIntensity) < 1e-9 * wantIntensity && bound == c.bytesBound;
        std::printf("%s: intensity %.4f FLOPs a byte (%.2f expected), attainable %.2f GFLOP/s, %s%s\n", c.name, intensity, wantIntensity,
                    attainable / 1e9, bound ? "bytes-bound" : "arithmetic-bound", right ? "" : "  (wrong)");
        wrong += right ? 0 : 1;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 3 kernels placed on the wrong side, or with the wrong intensity\n", wrong);
    return 1;
}
