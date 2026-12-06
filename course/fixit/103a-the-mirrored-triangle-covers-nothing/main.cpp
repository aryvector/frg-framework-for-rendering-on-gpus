// fixit 103a - "The mirrored triangle covers nothing." Run it, read what it reports, and fix Coverage.hpp; leave main.cpp
// as it is. main.cpp counts the pixels of a 32 x 32 grid that the colleague's Overlaps covers for Lesson 103's ordinary
// triangle, and for the same triangle mirrored left to right. A mirror image covers as many pixels as the original: it
// passes when both cover 96, as Lesson 103 measured for the original.
#include "Coverage.hpp"

#include <cstdio>

int Count(colleague::Vec2 a, colleague::Vec2 b, colleague::Vec2 c)
{
    int n = 0;
    for (int y = 0; y < 32; ++y)
        for (int x = 0; x < 32; ++x)
            n += colleague::Overlaps(a, b, c, {float(x), float(y)}, {float(x + 1), float(y + 1)}) ? 1 : 0;
    return n;
}

int main()
{
    const colleague::Vec2 a{4.0f, 12.0f}, b{14.0f, 12.5f}, c{6.5f, 27.0f};
    auto mirror = [](colleague::Vec2 v) { return colleague::Vec2{32.0f - v.x, v.y}; };
    const int original = Count(a, b, c), mirrored = Count(mirror(a), mirror(b), mirror(c));
    std::printf("the ordinary triangle covers %d pixels\n", original);
    std::printf("mirrored left to right:      %d pixels\n", mirrored);
    if (original == 96 && mirrored == 96) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: both should cover 96\n");
    return 1;
}
