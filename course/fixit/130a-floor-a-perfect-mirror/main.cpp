// fixit 130a - "The floor is a perfect mirror everywhere." Run it, read what it reports, and fix Fresnel.hpp; leave
// main.cpp as it is. main.cpp asks the colleague's Fresnel for camera rays meeting the floor from straight above to
// nearly flat, and passes when it starts at 0.3 looking straight down and grows towards 1 as the ray grazes.
#include "Fresnel.hpp"

#include <cmath>
#include <cstdio>

int main()
{
    const colleague::Vec3 up{0.0f, 0.0f, 1.0f};
    float before = -1.0f;
    int wrong = 0;
    for (int degrees : {0, 30, 60, 80, 89})                           // from the normal: 0 straight down, 89 grazing
    {
        const float a = float(degrees) * 3.14159265f / 180.0f;
        const colleague::Vec3 dir{std::sin(a), 0.0f, -std::cos(a)};   // down towards the floor
        const float f = colleague::Fresnel(dir, up);
        std::printf("%2d degrees from the normal: F = %.3f\n", degrees, f);
        if (degrees == 0 && std::fabs(f - 0.3f) > 0.001f) { std::printf("  straight down, F should be F0, 0.3\n"); ++wrong; }
        if (degrees > 0 && f <= before) { std::printf("  F should grow as the ray grazes\n"); ++wrong; }
        before = f;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of the answers are not Schlick's\n", wrong);
    return 1;
}
