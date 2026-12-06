// fixit 105a - "The fade ends too soon." Run it, read what it reports, and fix Coverage.hpp; leave main.cpp as it is.
// main.cpp takes the five pixels of the foliage that Lesson 105's checks look at, works out each one's alpha as the
// lesson's shader does, and compares the colleague's MaskFor with the mask Lesson 105's frame shows there: the number
// of the four samples that came out green. It passes when all five agree.
#include "Coverage.hpp"

#include <algorithm>
#include <bitset>
#include <cmath>
#include <cstdio>

int main()
{
    struct Pixel { int x, y; unsigned kept; };   // kept: of four samples, as the resolved colour of Lesson 105's frame shows
    const Pixel pixels[5] = {{31, 31, 4u}, {28, 18, 3u}, {23, 18, 2u}, {27, 14, 1u}, {21, 11, 0u}};
    int wrong = 0;
    for (const Pixel& p : pixels)
    {
        const float d = std::hypot(float(p.x) + 0.5f - 32.0f, float(p.y) + 0.5f - 32.0f);   // gl_FragCoord is the centre
        const float alpha = std::clamp((20.0f - d) / 8.0f, 0.0f, 1.0f);
        const uint32_t mask = colleague::MaskFor(alpha, 4u);
        const unsigned got = unsigned(std::bitset<32>(mask).count());
        std::printf("pixel (%2d, %2d): alpha %.3f, mask %s, %u kept, the frame shows %u%s\n", p.x, p.y, alpha,
                    std::bitset<4>(mask).to_string().c_str(), got, p.kept, got == p.kept ? "" : "   <- wrong");
        wrong += got == p.kept ? 0 : 1;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 5 pixels keep the wrong number of samples\n", wrong);
    return 1;
}
