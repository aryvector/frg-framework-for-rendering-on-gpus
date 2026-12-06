// Lesson 02's checks for traces.py. The page's code blocks are GLSL and shell commands (variants.py NOT_CODE): the GLSL
// is rendered by claims.py (claims.out, section 4) and turn/variants.py. What is checked here is the arithmetic the page
// states, and the C++ of Step 10's "Need a reminder?" box. None of these is page code, so every trace is a byhand_ one.
#include "trace_support.hpp"
#include <cmath>

static bool near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
// A float in 0 to 1 stored as a byte, as an 8-bit picture stores it: clamped, times 255, rounded to nearest.
static int stored(double c) { return (int)std::lround(std::fmin(1.0, std::fmax(0.0, c)) * 255.0); }

TRACE(byhand_step1_pixels)
{
    CHECK(1920 * 1080 == 2073600);                       // "about two million pixels"
    CHECK(near(1920.0 * 1080 * 60 / 1e6, 124.4, 0.1));  // "about 124 million colours ... every second"
}

TRACE(byhand_step3_800)
{
    CHECK(near(255.5 / 800.0, 0.32, 0.005));            // the right edge's centre over 800
    CHECK(stored(255.5 / 800.0) == 81);                  // "which is 81 of 255"
    CHECK(stored(0.5 / 800.0) == 0);                     // the left edge: almost none
}

TRACE(byhand_step4_rtx4090)
{
    CHECK(near(16384.0 * 2 * 2.52e9 / 1e12, 82.6, 0.05)); // 82.6 TFLOPS in float
    CHECK(2.0 / 128.0 == 1.0 / 64.0);                      // two double units for every 128 float lanes
    CHECK(near(82.6 / 64.0, 1.29, 0.005));                 // 1.29 TFLOPS in double
}

TRACE(byhand_step10_bytes)
{
    CHECK(near(128.0 / 255.0, 0.502, 0.0005));          // "128 of 255 is 0.502"
    CHECK(near(128.0 / 255.0, 0.50196, 0.000005));      // the reminder box: "0.50196"
    CHECK(stored(0.502) == 128);                         // vec4(1.0, 0.502, 0.0, 1.0) stores the same green
    CHECK(near((255.0 + 128.0 + 0.0) / 3.0, 127.7, 0.05)); // the mean-brightness check: 127.7
    CHECK(near(127.6667 / 255.0, 0.501, 0.0005));        // "about 0.501"
}

TRACE(byhand_step10_reminder)
{
    int a = 7 / 2;
    CHECK(a == 3);                                       // "7 / 2 is 3"
    int b = 128 / 255;
    CHECK(b == 0);                                       // "128 / 255 is 0"
    double c = 128.0 / 255;
    CHECK(near(c, 0.50196, 0.000005));                  // "128.0 / 255 is 0.50196"
}

TRACE(byhand_step12_answer)
{
    const double r = 1.0, g = 128.0 / 255.0;           // the orange in 0 to 1
    double t = 255.5 / 256.0;                            // the last column's centre
    CHECK(near(t, 0.998, 0.0005));
    CHECK(stored(r * t) == 255 && stored(g * t) == 128);  // rgb(255, 128, 0) at the right edge
    t = 128.5 / 256.0;                                   // column 128
    CHECK(near(t, 0.502, 0.0005));
    CHECK(stored(r * t) == 128 && stored(g * t) == 64);   // rgb(128, 64, 0) halfway
    t = 64.5 / 256.0;                                    // column 64
    CHECK(stored(r * t) == 64 && stored(g * t) == 32);    // rgb(64, 32, 0) a quarter of the way
    CHECK(near(255.5 / 255.0, 1.002, 0.0005));          // "255.5 / 255 = 1.002"
}
