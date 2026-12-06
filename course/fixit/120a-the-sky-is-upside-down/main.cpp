// fixit 120a - "The sky is upside down." Run it, read what it reports, and fix Camera.hpp; leave main.cpp as it is.
// main.cpp asks the colleague's RayDirection about three pixels of a 64 x 64 frame: the top row's middle, whose ray
// must point up, the bottom row's, down, and the left column's, to the left. It passes when all three do.
#include "Camera.hpp"

#include <cstdio>

int main()
{
    const colleague::Dir top = colleague::RayDirection(32, 0, 64, 64), bottom = colleague::RayDirection(32, 63, 64, 64),
                         left = colleague::RayDirection(0, 32, 64, 64);
    std::printf("the top row's ray:     y %+.3f (it must point up, y above 0)\n", top.y);
    std::printf("the bottom row's ray:  y %+.3f (down, y below 0)\n", bottom.y);
    std::printf("the left column's ray: x %+.3f (left, x below 0)\n", left.x);
    if (top.y > 0.f && bottom.y < 0.f && left.x < 0.f) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: a ray points the wrong way\n");
    return 1;
}
