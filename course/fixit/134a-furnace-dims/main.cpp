// fixit 134a - "The furnace dims with every sample." Run it, read what it reports, and fix Pixel.hpp; leave main.cpp as
// it is. main.cpp asks the colleague's PixelRadiance for three pixels whose answers are known: a furnace pixel of one
// sample, the same pixel of four, and a pixel of four samples that all see only the sky. It passes when each is right.
#include "Pixel.hpp"

#include <cmath>
#include <cstdio>

int main()
{
    using colleague::Path;
    using colleague::Rgb;
    using colleague::Step;
    // The furnace: every wall emits 0.2 and reflects (0.8, 0.5, 0.2); 4 bounces, so each path finds 5 walls.
    const Step wall{true, {0.2f, 0.2f, 0.2f}, {0.8f, 0.5f, 0.2f}};
    const Path furnacePath(5, wall);
    const Rgb sky{0.3f, 0.5f, 1.0f};
    Rgb furnace{};                                                   // E (1 - a^5) / (1 - a), each channel
    for (int c = 0; c < 3; ++c) furnace[c] = 0.2f * (1.0f - std::pow(wall.albedo[c], 5.0f)) / (1.0f - wall.albedo[c]);
    struct Case { const char* name; std::vector<Path> samples; Rgb want; };
    const Case cases[3] = {{"the furnace, 1 sample ", {furnacePath}, furnace},
                           {"the furnace, 4 samples", {furnacePath, furnacePath, furnacePath, furnacePath}, furnace},
                           {"the sky, 4 samples    ", std::vector<Path>(4, Path{Step{}}), sky}};
    int wrong = 0;
    for (const Case& k : cases)
    {
        const Rgb got = colleague::PixelRadiance(k.samples, sky, 4u);
        bool right = true;
        for (int c = 0; c < 3; ++c) right = right && std::fabs(got[c] - k.want[c]) <= 1e-5f;
        std::printf("%s: (%.4f, %.4f, %.4f); it should be (%.4f, %.4f, %.4f)%s\n", k.name, got[0], got[1], got[2],
                    k.want[0], k.want[1], k.want[2], right ? "" : "  <- wrong");
        wrong += !right;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of the 3 pixels %s wrong\n", wrong, wrong == 1 ? "is" : "are");
    return 1;
}
