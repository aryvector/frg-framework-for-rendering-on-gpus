// fixit 102a - "The stripes go flat." Run it, read what it reports, and fix Rates.hpp; leave main.cpp as it is.
// main.cpp makes Lesson 102's frame, 128 x 128: flat colour, a grey gradient across, horizontal stripes and vertical
// stripes, each two pixels, one quadrant each, rounded to 8 bits as previous_frame.png is (without its speck,
// which none of the five tiles holds). It asks the colleague's
// TileRate for five tiles and compares each with the rate Lesson 102's checks expect. It passes when all five agree.
#include "Rates.hpp"

#include <cmath>
#include <cstdio>
#include <string>

int main()
{
    colleague::Frame f;
    f.width = f.height = 128;
    f.luma.resize(128u * 128u);
    for (int y = 0; y < 128; ++y)
        for (int x = 0; x < 128; ++x)
        {
            float r, g, b;
            if (y < 64 && x < 64) { r = 102.0f; g = 153.0f; b = 204.0f; }
            else if (y < 64) { r = g = b = std::round(255.0f * (0.2f + 0.4f * float(x - 64) / 63.0f)); }
            else { r = g = b = (((x < 64 ? y : x) - 64) / 2 % 2 == 0) ? 204.0f : 51.0f; }
            f.luma[size_t(y) * 128u + size_t(x)] = (0.2126f * r + 0.7152f * g + 0.0722f * b) / 255.0f;
        }
    struct Want { const char* what; int tx, ty; unsigned rate; };
    const Want want[5] = {{"flat colour", 3, 3, 10u}, {"the gradient", 11, 3, 5u}, {"horizontal stripes", 3, 11, 0u},
                          {"vertical stripes", 11, 11, 0u}, {"the flat tile at the edge", 7, 7, 10u}};
    int wrong = 0;
    for (const Want& w : want)
    {
        const unsigned got = colleague::TileRate(f, w.tx, w.ty);
        std::printf("tile (%2d, %2d), %-26s rate %2u, expected %2u%s\n", w.tx, w.ty, (std::string(w.what) + ":").c_str(), got, w.rate,
                    got == w.rate ? "" : "   <- wrong");
        wrong += got == w.rate ? 0 : 1;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 5 tiles at the wrong rate\n", wrong);
    return 1;
}
