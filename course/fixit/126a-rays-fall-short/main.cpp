// fixit 126a - "The occlusion rays fall short." Run it, read what it reports, and fix Hemisphere.hpp; leave main.cpp
// as it is. main.cpp asks the colleague's Direction for sixteen samples: u the middle of each sixteenth, as Lesson 126's
// shader has it, and v a quarter turn more each time (the shader's v is a van der Corput number instead, but a
// direction's length does not depend on v). It passes when every direction is one long, and above the floor.
#include "Hemisphere.hpp"

#include <cmath>
#include <cstdio>

int main()
{
    int wrong = 0;
    for (int i = 0; i < 16; ++i)
    {
        const float u = (float(i) + 0.5f) / 16.f, v = std::fmod(0.25f * float(i), 1.f);
        const colleague::Vec3 d = colleague::Direction(u, v);
        const float length = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        const bool right = std::fabs(length - 1.f) < 1e-5f && d.z > 0.f;
        if (!right || i % 4 == 0)
            std::printf("sample %2d, u %.4f: length %.4f, so a ray of tmax 0.3 reaches %.4f\n", i, u, length, 0.3f * length);
        wrong += !right;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 16 directions are not one long\n", wrong);
    return 1;
}
