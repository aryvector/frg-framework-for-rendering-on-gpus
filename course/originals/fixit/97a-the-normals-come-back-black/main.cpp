// fixit 97a - "The normals come back black." Run it, read what it reports, and fix Normals.hpp; leave main.cpp as it is.
// main.cpp takes Lesson 97's four layers' normals, writes each with the colleague's Pack into what an RGBA8 UNORM target
// keeps of a value (held to 0 to 1, rounded to 1/255), and reads it back with Unpack. It passes when every normal comes
// back within 1 degree of the one written.
#include "Normals.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

int main()
{
    using colleague::Vec3;
    const Vec3 normals[4] = {{0.0f, 0.0f, -1.0f}, {0.5f, 0.0f, -0.866f}, {-0.5f, 0.3f, -0.812f}, {0.0f, -0.6f, -0.8f}};
    const char* names[4] = {"grey", "red", "green", "blue"};
    int wrong = 0;
    for (int k = 0; k < 4; ++k)
    {
        Vec3 n = normals[k];
        const float length = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
        for (float& c : n) c /= length;
        Vec3 stored = colleague::Pack(n);
        for (float& c : stored) c = std::round(std::clamp(c, 0.0f, 1.0f) * 255.0f) / 255.0f;   // what UNORM8 keeps
        const Vec3 back = colleague::Unpack(stored);
        const float backLength = std::sqrt(back[0] * back[0] + back[1] * back[1] + back[2] * back[2]);
        float cosine = backLength > 0.0f ? (n[0] * back[0] + n[1] * back[1] + n[2] * back[2]) / backLength : -2.0f;
        const float degrees = cosine >= -1.0f ? std::acos(std::min(1.0f, cosine)) * 57.29578f : 180.0f;
        const bool ok = backLength > 0.0f && degrees < 1.0f;
        wrong += ok ? 0 : 1;
        std::printf("%-5s (%6.3f, %6.3f, %6.3f) came back (%6.3f, %6.3f, %6.3f), length %.3f%s\n", names[k], n[0], n[1], n[2], back[0],
                    back[1], back[2], backLength, ok ? "" : "   <- wrong");
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 4 normals wrong\n", wrong);
    return 1;
}
