// fixit 140a - "Two corners the lamp lights alike." Run it, read what it reports, and fix Lamp.hpp; leave main.cpp as it
// is. main.cpp averages 65,536 of the colleague's samples at four floor points and compares each with the exact value,
// albedo x emission x the form factor from the point to the lamp; it passes when every point is within 1%.
#include "Lamp.hpp"

#include <cmath>
#include <cstdio>

namespace
{

// The form factor from a point to a rectangle a by b in a parallel plane at height c, the point under one corner.
double CornerFactor(double a, double b, double c)
{
    const double A = a / c, B = b / c, sa = std::sqrt(1.0 + A * A), sb = std::sqrt(1.0 + B * B);
    return (A / sa * std::atan(B / sa) + B / sb * std::atan(A / sb)) / (2.0 * 3.14159265358979323846);
}

// Signed, so a corner's rectangle can be added or taken away: the point at the origin, a corner at (x, z).
double Signed(double x, double z, double c)
{
    const double f = CornerFactor(std::fabs(x), std::fabs(z), c);
    return (x < 0) == (z < 0) ? f : -f;
}

// The exact light the floor point (x, 0, z) sends up: four corners added and taken away.
double Exact(double x, double z)
{
    const double h = colleague::kHalf, c = colleague::kHeight;
    const double F = Signed(h - x, h - z, c) - Signed(-h - x, h - z, c) - Signed(h - x, -h - z, c) + Signed(-h - x, -h - z, c);
    return double(colleague::kAlbedo) * colleague::kEmission * F;
}

} // namespace

int main()
{
    const float points[4][2] = {{0.0f, 0.0f}, {0.5f, 0.0f}, {-0.99f, -0.99f}, {0.99f, -0.99f}};
    int wrong = 0;
    for (int k = 0; k < 4; ++k)
    {
        const float x = points[k][0], z = points[k][1];
        uint32_t state = 1234u + uint32_t(k);
        double sum = 0.0;
        for (int s = 0; s < 65536; ++s) sum += colleague::NextEventSample(x, z, state);
        const double mean = sum / 65536.0, exact = Exact(x, z), off = (mean - exact) / exact;
        const bool right = std::fabs(off) <= 0.01;
        std::printf("(%5.2f, %5.2f): %.4f, exact %.4f, off by %+.2f%%%s\n", double(x), double(z), mean, exact, 100.0 * off,
                    right ? "" : "  <- more than 1%");
        wrong += !right;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of the 4 points %s more than 1%% off\n", wrong, wrong == 1 ? "is" : "are");
    return 1;
}
