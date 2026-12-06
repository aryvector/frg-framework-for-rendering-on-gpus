// fixit 143a - "The light leaves the glass backwards." Run it, read what it reports, and fix Refract.hpp; leave main.cpp
// as it is. main.cpp sends rays through the top face of a block of glass, index 1.5, whose outward normal is +y: two from
// the air above, going in, and two from the glass below, coming out, one of them past the critical angle. It passes when
// every ray that should pass comes out on the far side at Snell's angle, and the one past the critical angle does not.
#include "Refract.hpp"

#include <cmath>
#include <cstdio>

int main()
{
    const double pi = 3.14159265358979323846, toRad = pi / 180.0;
    struct Case { const char* name; double degrees; bool fromAbove; };
    const Case cases[4] = {{"going in, 30 degrees", 30.0, true}, {"going in, 60 degrees", 60.0, true},
                           {"coming out, 20 degrees", 20.0, false}, {"coming out, 50 degrees", 50.0, false}};
    const colleague::Vec up{0.0, 1.0, 0.0};
    int wrong = 0;
    for (const Case& c : cases)
    {
        const double a = c.degrees * toRad;
        // The ray travels towards the face: downwards from above, upwards from below, leaning along +x.
        const colleague::Vec d{std::sin(a), c.fromAbove ? -std::cos(a) : std::cos(a), 0.0};
        const double eta = c.fromAbove ? 1.0 / 1.5 : 1.5;
        const double s = eta * std::sin(a);
        const bool shouldPass = s < 1.0;
        colleague::Vec out{};
        const bool passed = colleague::Refract(d, up, eta, out);
        bool right = passed == shouldPass;
        if (!shouldPass)
            std::printf("%-23s past the critical angle: %s\n", c.name, passed ? "passed through" : "reflects totally");
        else if (!passed)
            std::printf("%-23s should pass, at %.1f degrees: reflects totally\n", c.name, std::asin(s) / toRad);
        else
        {
            const bool farSide = c.fromAbove ? out.y < 0.0 : out.y > 0.0;
            const double angle = std::acos(std::fabs(out.y) / std::sqrt(colleague::Dot(out, out))) / toRad;
            right = farSide && std::fabs(angle - std::asin(s) / toRad) < 0.01;
            std::printf("%-23s %s at %.1f degrees, Snell's %.1f\n", c.name, farSide ? "leaves on the far side" : "turns back",
                        angle, std::asin(s) / toRad);
        }
        if (!right) std::printf("  <- wrong\n");
        wrong += !right;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of the 4 rays wrong\n", wrong);
    return 1;
}
