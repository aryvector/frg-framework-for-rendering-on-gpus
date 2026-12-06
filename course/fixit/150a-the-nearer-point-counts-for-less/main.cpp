// fixit 150a - "The nearer point counts for less." Run it, read what it reports, and fix Jacobian.hpp; leave main.cpp as
// it is. main.cpp asks the colleague's Jacobian about a point s on a ceiling 0.3 above the floor, seen from two floor
// points, and checks it against a measurement: the solid angle of a tiny patch around s, facing down, added up over
// 100 x 100 cells from each floor point, the one divided by the other. It passes when every answer agrees to 0.1%.
#include "Jacobian.hpp"

#include <cmath>
#include <cstdio>

// The solid angle of a square patch of side 0.001 centred on s, facing down, seen from p: each cell's area x cos at the
// cell / distance squared.
double SolidAngle(colleague::Point p, colleague::Point s)
{
    const int n = 100;
    const double side = 0.001, cell = side / n;
    double sum = 0.0;
    for (int i = 0; i < n; ++i)
        for (int k = 0; k < n; ++k)
        {
            const colleague::Point c{s.x - side / 2 + (i + 0.5) * cell, s.y, s.z - side / 2 + (k + 0.5) * cell};
            const double d = colleague::Distance(p, c);
            sum += cell * cell * ((c.y - p.y) / d) / (d * d);
        }
    return sum;
}

int main()
{
    struct Case { const char* what; colleague::Point here, there, s; };
    const Case cases[4] = {{"the same point, here and there", {0.2, 0, 0}, {0.2, 0, 0}, {0.3, 0.3, 0.1}},
                           {"here nearer than there", {-0.15, 0, 0}, {0.85, 0, 0}, {0.1, 0.3, 0}},
                           {"here farther than there", {0.85, 0, 0}, {-0.15, 0, 0}, {0.1, 0.3, 0}},
                           {"both as far, either side", {-0.4, 0, 0.1}, {0.6, 0, 0.1}, {0.1, 0.3, 0.1}}};
    int wrong = 0;
    for (const Case& c : cases)
    {
        const double j = colleague::Jacobian(c.here, c.there, c.s);
        const double measured = SolidAngle(c.here, c.s) / SolidAngle(c.there, c.s);
        const bool right = std::fabs(j / measured - 1.0) < 1e-3;
        std::printf("%-32s J %.4f, measured %.4f%s\n", c.what, j, measured, right ? "" : "  <- wrong");
        wrong += !right;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 4 Jacobians wrong\n", wrong);
    return 1;
}
