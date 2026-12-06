// Lesson 129, Step 8 station 3: why the steps are added to a float's bits as uint32_t, not as int32_t.
// The bits of -0.0f are 0x80000000, the smallest int32_t; a normal component of -1 takes 256 from them.
// g++ -std=c++20 -O1 -fsanitize=undefined -fno-sanitize-recover=undefined -I COURSE/frg/include
//     -I COURSE/frg/src/RayTracing ub129.cpp COURSE/frg/src/RayTracing/ShadowRays.cpp -o ub129 && ./ub129 > ub.out
// (-fsanitize=undefined stops the program at any undefined behaviour; it ran to its last line.)
#include <RayTracing/ShadowRays.hpp>

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>

using namespace FRG::RayTracing;

int main()
{
    int32_t sum = 0;
    const int32_t bits = std::bit_cast<int32_t>(-0.0f);
    const bool over = __builtin_add_overflow(bits, int32_t(-256), &sum);   // asks, without doing the overflowing sum
    std::printf("the bits of -0.0f as an int32_t: %d; less 256, as an int32_t: %s\n", bits, over ? "overflows" : "fits");
    std::printf("as uint32_t: 0x%08X less 256 wraps to 0x%08X\n", std::bit_cast<uint32_t>(-0.0f),
                std::bit_cast<uint32_t>(-0.0f) + uint32_t(int32_t(-256)));
    const Vec3 o = OffsetRayOrigin({-0.0f, 1.0f, 1.0f}, {-1.0f, 0.0f, 0.0f});
    std::printf("OffsetRayOrigin((-0, 1, 1), (-1, 0, 0)): x %.9g (-kOffsetFloatScale is %.9g), y %.9g, z %.9g\n", o[0],
                -kOffsetFloatScale, o[1], o[2]);
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const Vec3 q = OffsetRayOrigin({nan, -nan, 1.0f}, {1.0f, -1.0f, 0.0f});
    std::printf("OffsetRayOrigin of a NaN coordinate: %s, %s; OffsetLift(NaN): %s\n", std::isnan(q[0]) ? "NaN" : "a number",
                std::isnan(q[1]) ? "NaN" : "a number", std::isnan(OffsetLift(nan)) ? "NaN" : "a number");
    std::printf("no undefined behaviour reported\n");
    return 0;
}
