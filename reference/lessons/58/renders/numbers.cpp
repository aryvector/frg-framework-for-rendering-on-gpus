// Lesson 58's numbers that the page and the two specs quote, worked out on the CPU from the same data the apps make
// (the sky of App A's MakeSky and the heights of App B's MakeHeights, their lines copied from the answer), with the
// course's Common/CpuRandom.hpp.   python numbers.py <your course folder> > numbers.out
#include <Common/CpuRandom.hpp>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <vector>

int main()
{
    // App A: the sky, as Starfinder::MakeSky makes it with the defaults (--seed 58, --stars 1200).
    const uint32_t kSky = 484u;
    std::vector<uint32_t> sky(kSky * kSky, 0u);
    for (uint32_t y = 0; y < kSky; ++y)
        for (uint32_t x = 0; x < kSky; ++x)
        {
            const uint32_t sum = x + y, middle = kSky - 1u;
            const uint32_t d = sum > middle ? sum - middle : middle - sum;
            sky[y * kSky + x] = d < 150u ? (150u - d) * 6u : 0u;
        }
    auto star = [&](uint32_t x, uint32_t y, uint32_t peak) {
        for (int dy = -3; dy <= 3; ++dy)
            for (int dx = -3; dx <= 3; ++dx)
            {
                const int px = static_cast<int>(x) + dx, py = static_cast<int>(y) + dy;
                const uint32_t d2 = static_cast<uint32_t>(dx * dx + dy * dy);
                if (d2 > 9u || px < 0 || py < 0 || px >= static_cast<int>(kSky) || py >= static_cast<int>(kSky))
                    continue;
                uint32_t& v = sky[static_cast<uint32_t>(py) * kSky + static_cast<uint32_t>(px)];
                v = std::max(v, peak * 4u / (4u + 3u * d2));
            }
    };
    FRG::Common::CpuRandom random(58u);
    uint32_t brightestRandom = 0u;
    for (uint32_t s = 0; s < 1200u; ++s)
    {
        const uint32_t x = random.Below(kSky);
        const uint32_t y = random.Below(kSky);
        const uint32_t u = random.Below(1000u);
        brightestRandom = std::max(brightestRandom, 400u + u * u * u / 80000u);
        star(x, y, 400u + u * u * u / 80000u);
    }
    star(97u, 352u, 15000u);
    star(482u, 141u, 16383u);
    std::printf("App A: the brightest random star's peak: %u\n", brightestRandom);
    std::printf("App A: brightness at (85, 352), the decoy's ring check: %u\n", sky[352u * kSky + 85u]);
    std::printf("App A: brightness at (482, 141), the brightest star: %u\n", sky[141u * kSky + 482u]);
    std::printf("App A: brightness at (470, 141), the ring check: %u\n", sky[141u * kSky + 470u]);

    // App B: the heights, as Ribbons::MakeHeights makes them with --seed 58; edges in pixels, y = 488 - total.
    const uint32_t kBands = 64u, kColumns = 121u;
    FRG::Common::CpuRandom r(58u);
    std::vector<uint32_t> h(kColumns * kBands);
    for (uint32_t band = 0; band < kBands; ++band)
    {
        uint32_t v = 1u + r.Below(11u);
        for (uint32_t column = 0; column < kColumns; ++column)
        {
            if (column > 0u)
                v = std::clamp(v + r.Below(3u), 2u, 12u) - 1u;
            h[column * kBands + band] = v;
        }
    }
    auto below = [&](uint32_t column, uint32_t band) {
        uint32_t t = 0u;
        for (uint32_t k = 0; k < band; ++k) t += h[column * kBands + k];
        return t;
    };
    uint32_t smallest = ~0u, tallest = 0u;
    for (uint32_t c = 0; c < kColumns; ++c) { smallest = std::min(smallest, below(c, 64u)); tallest = std::max(tallest, below(c, 64u)); }
    std::printf("App B: column totals from %u to %u\n", smallest, tallest);
    const uint32_t looks[][2] = {{65u, 0u}, {66u, 0u}, {52u, 40u}, {53u, 40u}, {3u, 63u}, {4u, 63u}};
    for (const auto& l : looks)
        std::printf("App B: column %u (x = %u), band %u: from y = %u up to %u (%u under it, %u its own)\n", l[0],
                    16u + 4u * l[0], l[1], 488u - below(l[0], l[1]), 488u - below(l[0], l[1] + 1u), below(l[0], l[1]),
                    h[l[0] * kBands + l[1]]);
    std::printf("App B: column 0's first 16 heights:");
    for (uint32_t k = 0; k < 16u; ++k) std::printf(" %u", h[k]);
    std::printf("\n");
    return 0;
}
