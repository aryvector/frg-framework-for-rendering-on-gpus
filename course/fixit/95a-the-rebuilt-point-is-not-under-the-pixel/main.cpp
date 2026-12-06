// fixit 95a - "The rebuilt point is not under the pixel." Run it, read what it reports, and fix Rebuild.hpp; leave main.cpp
// as it is. main.cpp takes Lesson 95's floor triangle 6, the pixels of a 160 x 120 picture that it covers, and rebuilds
// each pixel's point with the colleague's PointAt. A point the pixel shows lies on the triangle's plane, the floor (y 0),
// and projects back onto the pixel. It passes when every one does, to a hundredth of a pixel.
#include "Rebuild.hpp"

#include <cmath>
#include <cstdio>

int main()
{
    using namespace colleague;
    const std::array<Vec3, 3> tri = {Vec3{-1.0f, 0.0f, 2.3333333f}, Vec3{-0.3333333f, 0.0f, 2.3333333f}, Vec3{-1.0f, 0.0f, 3.6666667f}};
    const Vec2 size{160.0f, 120.0f};
    int pixels = 0, wrong = 0;
    for (int y = 0; y < 120; ++y)
        for (int x = 0; x < 160; ++x)
        {
            const Vec2 px{float(x) + 0.5f, float(y) + 0.5f};   // the pixel's centre, as gl_FragCoord gives it
            // the pixel inside the triangle on the screen: all three edge functions the same sign
            Vec2 s[3];
            for (int k = 0; k < 3; ++k) s[k] = OnScreen(Project(tri[k]), size);
            auto edge = [&](Vec2 a, Vec2 b) { return (b.x - a.x) * (px.y - a.y) - (b.y - a.y) * (px.x - a.x); };
            const float e0 = edge(s[0], s[1]), e1 = edge(s[1], s[2]), e2 = edge(s[2], s[0]);
            if (!((e0 > 0 && e1 > 0 && e2 > 0) || (e0 < 0 && e1 < 0 && e2 < 0))) continue;
            ++pixels;
            const Vec3 p = PointAt(px, tri, size);
            const Vec2 back = OnScreen(Project(p), size);
            const bool ok = std::abs(p.y) < 1e-4f && std::abs(back.x - px.x) < 0.01f && std::abs(back.y - px.y) < 0.01f;
            if (!ok && ++wrong <= 4)
                std::printf("pixel (%d, %d): rebuilt point (%.3f, %.3f, %.3f), which projects to (%.2f, %.2f)\n", x, y, p.x, p.y, p.z, back.x,
                            back.y);
        }
    std::printf("%d pixels of triangle 6, %d of them rebuilt wrong\n", pixels, wrong);
    if (pixels > 0 && wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL\n");
    return 1;
}
