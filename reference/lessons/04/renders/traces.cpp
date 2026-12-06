// Lesson 04's traces. The page's code is GLSL (variants.py NOT_CODE says where each block runs); what is here is the
// page's arithmetic, worked again in C++ with GLSL's definitions, so every number the prose quotes has a check.
#include "trace_support.hpp"
#include <algorithm>
#include <cmath>

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static double Smoothstep(double e0, double e1, double x)   // GLSL's definition (Going deeper, "Why smoothstep curves")
{
    double t = std::clamp((x - e0) / (e1 - e0), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}
static int Level(double v) { return static_cast<int>(std::lround(std::clamp(v, 0.0, 1.0) * 255.0)); }   // a UNORM byte

TRACE(byhand_step1)
{
    CHECK(Level(255.5 / 800.0) == 81);                             // Lesson 02's fixed width, at the 256-pixel picture's edge
    CHECK(64 + 16 + 16 == 96);                                     // u_resolution starts at byte 96
    CHECK(96 + 8 == 104 && 104 + 8 == 112 && 112 + 4 == 116);      // u_mouse, u_time, u_frame
    CHECK(Near(64.5 / 256.0, 0.252, 0.0005) && Near(192.5 / 256.0, 0.752, 0.0005));   // the uv of column 64, row 192
}

TRACE(byhand_step2)
{
    CHECK(Near(std::hypot(0.8 - 0.5, 0.9 - 0.5), 0.5, 1e-12));   // distance(vec2(0.5, 0.5), vec2(0.8, 0.9))
    CHECK(256 * 256 == 65536);
}

TRACE(byhand_step3)
{
    CHECK(Smoothstep(0.195, 0.205, 0.19) == 0.0);
    CHECK(Near(Smoothstep(0.195, 0.205, 0.1975), 0.156, 0.0005) && Near(1.0 - Smoothstep(0.195, 0.205, 0.1975), 0.844, 0.0005));
    CHECK(Near(Smoothstep(0.195, 0.205, 0.2), 0.5, 1e-9));
    CHECK(Near(Smoothstep(0.195, 0.205, 0.2025), 0.844, 0.0005) && Near(1.0 - Smoothstep(0.195, 0.205, 0.2025), 0.156, 0.0005));
    CHECK(Smoothstep(0.195, 0.205, 0.21) == 1.0);
    CHECK(Near((0.205 - 0.195) * 256.0, 2.56, 1e-9));            // the band, in pixels
}

TRACE(byhand_step4)
{
    double u = 128.5 / 256.0, v = 128.5 / 256.0;                   // pixel (128, 128), where make.out reads two.png
    double red = 1.0 - Smoothstep(0.19, 0.21, std::hypot(u - 0.4, v - 0.5));
    double blue = 1.0 - Smoothstep(0.19, 0.21, std::hypot(u - 0.6, v - 0.5));
    double r = red * 1.0 + blue * 0.2, g = red * 0.2 + blue * 0.2, b = red * 0.2 + blue * 1.0;
    CHECK(red == 1.0 && blue == 1.0);
    CHECK(Near(r, 1.2, 1e-9) && Near(g, 0.4, 1e-9) && Near(b, 1.2, 1e-9));
    CHECK(Level(r) == 255 && Level(g) == 102 && Level(b) == 255); // make.out: (255, 102, 255)
    double aspect = 128.0 / 64.0;
    CHECK(aspect == 2.0);
    CHECK(0.5 / aspect == 0.25);                                   // the unmoved centre, as a fraction of the width
}

TRACE(byhand_step5)
{
    CHECK(std::hypot(3.0, 4.0) == 5.0);                            // length(vec2(3.0, 4.0))
}

TRACE(byhand_step6)
{
    CHECK(Near(0.5 / 256.0, 0.002, 0.0005) && Near(255.5 / 256.0, 0.998, 0.0005));
    CHECK(0.5 / 256.0 == 1.0 / 512.0);
    CHECK(Near(255.0 / 512.0, 0.5, 0.01));                         // half a colour level
    CHECK(0.5 / 4.0 == 1.0 / 8.0);                                 // four pixels wide: an eighth
    int byWidth[4], mapped[4];
    for (int i = 0; i < 4; ++i) { byWidth[i] = Level((i + 0.5) / 4.0); mapped[i] = Level((i + 0.5 - 0.5) / (4.0 - 1.0)); }
    CHECK(byWidth[0] == 32 && byWidth[1] == 96 && byWidth[2] == 159 && byWidth[3] == 223);   // make.out: step8.frag
    CHECK(mapped[0] == 0 && mapped[1] == 85 && mapped[2] == 170 && mapped[3] == 255);        // make.out: step9.frag
}

TRACE(byhand_deeper)
{
    CHECK(64 + 16 + 16 + 8 + 8 + 4 + 4 == 120 && 116 + 4 == 120);  // the block is 120 bytes
    CHECK(120 + 8 == 128);                                         // shadertool pushes 128
}
