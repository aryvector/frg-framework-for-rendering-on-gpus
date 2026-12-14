// fixit 151a - "The corners come out dark." Run it, read what it reports, and fix Blur.hpp; leave main.cpp as it is.
// main.cpp blurs a flat grey image, 0.5 everywhere, 16 x 16 pixels, once with gap 1 and once with gap 4, and reads five
// pixels: the centre, the middle of an edge, a corner, and two pixels near a corner. A flat image must stay flat, to the
// border. It passes when every pixel read is 0.5.
#include "Blur.hpp"

#include <cmath>
#include <cstdio>

int main()
{
    const int n = 16;
    const std::vector<float> flat(size_t(n) * n, 0.5f);
    std::vector<float> out(flat.size());
    struct Where { const char* what; int x, y; };
    const Where places[5] = {{"the centre", 8, 8}, {"the middle of the top edge", 8, 0}, {"a corner", 0, 0},
                             {"one in from the corner", 1, 1}, {"two in from the corner", 2, 2}};
    int wrong = 0;
    for (int step : {1, 4})
    {
        colleague::Blur(flat, out, n, n, step);
        std::printf("gap %d\n", step);
        for (const Where& w : places)
        {
            const float v = out[size_t(w.y) * n + w.x];
            const bool right = std::fabs(v - 0.5f) < 1e-6f;
            std::printf("  %-28s (%2d, %2d): %.4f%s\n", w.what, w.x, w.y, double(v), right ? "" : "  <- wrong");
            wrong += !right;
        }
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 10 pixels are not 0.5\n", wrong);
    return 1;
}
