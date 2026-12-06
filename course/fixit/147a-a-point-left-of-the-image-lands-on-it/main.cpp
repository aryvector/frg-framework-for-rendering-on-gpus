// fixit 147a - "A point left of the image lands on it." Run it, read what it reports, and fix Nearest.hpp; leave
// main.cpp as it is. main.cpp asks for the nearest pixel, in an image 128 pixels wide, of seven positions: two left of
// the image, four on it and one right of it. It passes when every nearest pixel, and whether it is on the image, is right.
#include "Nearest.hpp"

#include <cstdio>

int main()
{
    struct Case { float p; int nearest; bool on; };
    const Case cases[7] = {{-1.3f, -1, false}, {-0.7f, -1, false}, {-0.4f, 0, true}, {0.3f, 0, true},
                           {63.5f, 64, true}, {127.4f, 127, true}, {127.6f, 128, false}};
    int wrong = 0;
    for (const Case& c : cases)
    {
        const int n = colleague::NearestPixel(c.p);
        const bool on = colleague::OnScreen(c.p, 128);
        const bool right = n == c.nearest && on == c.on;
        std::printf("%7.1f: nearest %4d, %s%s\n", double(c.p), n, on ? "on the image " : "off the image", right ? "" : "  <- wrong");
        wrong += !right;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of the 7 positions wrong\n", wrong);
    return 1;
}
