// fixit 132a - "The shadow ray starts on the facet after all." Run it, read what it reports, and fix Shift.hpp; leave
// main.cpp as it is. main.cpp takes one triangle of Lesson 132's 224, on the unit sphere, with its vertex normals, and
// shifts points on it; it passes when each moves out towards the sphere, and ends no further outside the sphere than
// it was inside it on the facet: the tangent planes lie just outside the sphere.
#include "Shift.hpp"

#include <cmath>
#include <cstdio>

int main()
{
    auto onSphere = [](float theta, float phi) {
        return colleague::Vec3{std::sin(theta) * std::cos(phi), std::sin(theta) * std::sin(phi), std::cos(theta)};
    };
    const float pi = 3.14159265f;
    // Ring 3 to 4 of 8, segment 0 to 1 of 16: vertex (j, i) at polar angle pi j / 8, azimuth 2 pi i / 16.
    const colleague::Vec3 A = onSphere(pi * 3 / 8, 0.0f), B = onSphere(pi * 4 / 8, 0.0f), C = onSphere(pi * 3 / 8, 2 * pi / 16);
    int wrong = 0;
    const float points[][3] = {{1.0f / 3, 1.0f / 3, 1.0f / 3}, {0.6f, 0.2f, 0.2f}, {0.2f, 0.6f, 0.2f}};
    for (const auto& w : points)
    {
        const colleague::Vec3 p{w[0] * A[0] + w[1] * B[0] + w[2] * C[0], w[0] * A[1] + w[1] * B[1] + w[2] * C[1],
                                w[0] * A[2] + w[1] * B[2] + w[2] * C[2]};
        const colleague::Vec3 s = colleague::Shift(p, A, B, C, A, B, C, w[0], w[1], w[2]);   // a unit sphere's normals are its points
        const float before = std::sqrt(colleague::Dot(p, p)), after = std::sqrt(colleague::Dot(s, s));
        std::printf("at (%.2f, %.2f, %.2f): %.5f from the centre on the facet, %.5f shifted\n", w[0], w[1], w[2], before, after);
        if (!(after > before + 1e-4f)) { std::printf("  it did not move out towards the sphere\n"); ++wrong; }
        if (after - 1.0f > 1.0f - before) { std::printf("  it moved further outside the sphere than the facet is inside\n"); ++wrong; }
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of the shifts are not Hanika's\n", wrong);
    return 1;
}
