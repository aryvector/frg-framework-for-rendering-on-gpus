// Lesson 07's checks for maintainer/tools/traces.py 07. A shader lesson: its code blocks are GLSL and shell commands, which
// renders/variants.py lists in NOT_CODE (make.py, claims.py and turn/variants.py render and run them). What this file
// checks:
//   byhand_blocks_are_the_files: each GLSL block on the page is, character for character, the file that make.py,
//     claims.py or turn/variants.py rendered (road.vert, checks.frag, rate.frag's lines, turn/grid.frag).
//   the other byhand_ traces: every number the page works out by arithmetic (not by a render), from the page's own
//     formulas. The measured numbers are in make.out, claims.out and turn/variants.out.
#include "trace_support.hpp"

#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {
const std::string L = FRGP_REPO "/reference/lessons/07/";

std::string ReadFile(const std::string& path)
{
    std::ifstream f(path);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

// The fenced blocks of lesson.md, each with its lines' trailing spaces and its first and last blank lines dropped.
std::vector<std::string> PageBlocks()
{
    std::vector<std::string> blocks;
    std::istringstream md(ReadFile(L + "lesson.md"));
    std::string line, cur;
    bool in = false;
    while (std::getline(md, line)) {
        if (line.rfind("```", 0) == 0) {
            if (in) blocks.push_back(cur);
            in = !in;
            cur.clear();
            continue;
        }
        if (in) {
            while (!line.empty() && line.back() == ' ') line.pop_back();
            cur += line + "\n";
        }
    }
    return blocks;
}

std::string Trim(std::string s)
{
    while (!s.empty() && (s.back() == '\n' || s.back() == ' ')) s.pop_back();
    while (!s.empty() && s.front() == '\n') s.erase(0, 1);
    return s;
}

bool HasBlock(const std::string& text)
{
    for (const auto& b : PageBlocks())
        if (Trim(b) == Trim(text)) return true;
    return false;
}

bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
double Row(double ndcY) { return (ndcY + 1.0) * 128.0; }          // pixels from the top, of 256
double NdcOfRow(int row) { return (row + 0.5) / 128.0 - 1.0; }     // the centre of a pixel row, y from -1 to +1
} // namespace

TRACE(byhand_blocks_are_the_files)
{
    CHECK(HasBlock(ReadFile(L + "renders/road.vert")));
    CHECK(HasBlock(ReadFile(L + "renders/checks.frag")));
    CHECK(HasBlock(ReadFile(L + "turn/grid.frag")));
    // Step 4's three lines are rate.frag's, word for word (the rest of rate.frag is checks.frag's declarations)
    const std::string rate = ReadFile(L + "renders/rate.frag");
    CHECK(rate.find("    // how much v_uv.y changes from one pixel to the one below\n"
                    "    float down = abs(dFdy(v_uv.y));\n"
                    "    out_color = vec4(vec3(down * 20.0), 1.0);\n") != std::string::npos);
    CHECK(HasBlock("// how much v_uv.y changes from one pixel to the one below\n"
                   "float down = abs(dFdy(v_uv.y));\n"
                   "out_color = vec4(vec3(down * 20.0), 1.0);\n"));
    // Step 3's line in words is fragw.frag's
    CHECK(ReadFile(L + "renders/fragw.frag").find("out_color = vec4(vec3(gl_FragCoord.w), 1.0);") != std::string::npos);
    // the right-hand pair differs from the left only by noperspective (Step 2 and its box)
    CHECK(ReadFile(L + "renders/road-np.vert").find("layout(location = 0) noperspective out vec2 v_uv;") != std::string::npos);
    CHECK(ReadFile(L + "renders/checks-np.frag").find("layout(location = 0) noperspective in vec2 v_uv;") != std::string::npos);
}

TRACE(byhand_step1_corners)
{
    // near corners: w = 2.5 - 1.5 * 1 = 1; far: w = 2.5 - 1.5 * (-1) = 4
    const double wNear = 2.5 - 1.5 * 1.0, wFar = 2.5 - 1.5 * -1.0;
    CHECK(wNear == 1.0 && wFar == 4.0);
    CHECK(Near(0.9 / wFar, 0.225, 1e-12));
    CHECK(Near(Row(0.9 / wNear), 243.2, 1e-9) && Near(Row(0.9 / wFar), 156.8, 1e-9));
    // rows whose centres lie between 156.8 and 243.2: 157 to 242
    int first = -1, last = -1;
    for (int r = 0; r < 256; ++r)
        if (r + 0.5 > 156.8 && r + 0.5 < 243.2) { if (first < 0) first = r; last = r; }
    CHECK(first == 157 && last == 242);
    // the far edge is a quarter as wide as the near one
    CHECK(Near((2 * 0.9 / wFar) / (2 * 0.9 / wNear), 0.25, 1e-12));
}

TRACE(byhand_step2_builtins)
{
    CHECK(std::floor(2.7) == 2.0);
    CHECK(std::fmod(5.0, 2.0) == 1.0);
}

TRACE(byhand_step3_one_over_w)
{
    const int rows[] = {160, 180, 200, 220, 240};
    const int greys[] = {72, 116, 160, 205, 249};
    const double fragW[] = {0.282, 0.455, 0.627, 0.804, 0.976};
    const double fromVert[] = {0.282, 0.456, 0.629, 0.803, 0.977};
    for (int i = 0; i < 5; ++i) {
        CHECK(Near(greys[i] / 255.0, fragW[i], 0.0005));
        CHECK(Near(NdcOfRow(rows[i]) / 0.9, fromVert[i], 0.0005));     // y = 0.9 / w, so 1 / w = y / 0.9
    }
    for (int i = 1; i < 5; ++i) CHECK(greys[i] - greys[i - 1] == 44 || greys[i] - greys[i - 1] == 45);
    // the box: row 160's centre at y = 0.254, w = 3.54
    CHECK(Near(NdcOfRow(160), 0.254, 0.0005) && Near(0.9 / NdcOfRow(160), 3.54, 0.005));
    // z = distance - 1, so z / w = 1 - 1 / w: 183.1 of 255 at row 160
    CHECK(Near((1.0 - NdcOfRow(160) / 0.9) * 255.0, 183.1, 0.05));
}

TRACE(byhand_step4_derivatives)
{
    CHECK(Near(0.34 - 0.30, 0.04, 1e-12));                 // the figure's P1 minus P0
    // v_uv.y = (z + 1) / 2, with w = 2.5 - 1.5 z and y = 0.9 / w on the screen. Change of v_uv.y over one pixel row,
    // 1/128 of y, worked numerically, against the box's formula 0.3 / (128 y^2), at the near and far edges.
    auto v = [](double y) { double w = 0.9 / y, z = (2.5 - w) / 1.5; return (z + 1.0) / 2.0; };
    auto perPixel = [&](double y) { double h = 1e-6; return (v(y + h) - v(y - h)) / (2 * h) / 128.0; };
    for (double y : {0.9, 0.5, 0.225}) CHECK(Near(perPixel(y), 0.3 / (128.0 * y * y), 1e-9));
    const double nearEdge = 0.3 / (128.0 * 0.9 * 0.9), farEdge = 0.3 / (128.0 * 0.225 * 0.225);
    CHECK(Near(nearEdge, 0.003, 0.0002) && Near(farEdge, 0.046, 0.0005));
    CHECK(Near(farEdge / nearEdge, 16.0, 1e-9));           // w four times as large, w squared sixteen
    // the greys read back: grey / 255 / 20
    CHECK(Near(15 / 255.0 / 20.0, 0.003, 0.0002) && Near(233 / 255.0 / 20.0, 0.046, 0.0005));
}

TRACE(byhand_step7_band)
{
    CHECK(Near(0.3 - 0.25, 0.05, 1e-12) && 0.0 - 0.25 == -0.25);   // d at 0.3 from the centre, and at the centre
    CHECK(Near(0.205 - 0.195, 0.01, 1e-12));                      // Lesson 04's band: a hundredth of the picture
    CHECK(Near(0.01 * 64, 0.64, 1e-12) && Near(0.01 * 256, 2.56, 1e-12) && Near(0.01 * 1024, 10.24, 1e-12));
    // Going deeper: at 45 degrees d changes by cos 45 = 0.71 of a pixel each way, summed 1.41; around a circle
    // abs(cos) + abs(sin) averages 4 / pi
    const double pi = std::acos(-1.0);
    CHECK(Near(std::cos(pi / 4), 0.71, 0.005) && Near(2 * std::cos(pi / 4), 1.41, 0.005));
    double sum = 0;
    const int n = 1000000;
    for (int i = 0; i < n; ++i) { double a = 2 * pi * (i + 0.5) / n; sum += std::fabs(std::cos(a)) + std::fabs(std::sin(a)); }
    CHECK(Near(sum / n, 4 / pi, 1e-9) && Near(4 / pi, 1.27, 0.005));
}

TRACE(byhand_measured_lines)
{
    // Step 7: "between 1.0 and 1.44 pixels at every size", from make.out's three fwidth lines
    const std::string make = ReadFile(L + "renders/make.out");
    CHECK(make.find("64: fixed band 0.64 pixels; fwidth band from 1.05 to 1.44, mean 1.28") != std::string::npos);
    CHECK(make.find("256: fixed band 2.56 pixels; fwidth band from 1.01 to 1.42, mean 1.27") != std::string::npos);
    CHECK(make.find("1024: fixed band 10.24 pixels; fwidth band from 1.00 to 1.42, mean 1.27") != std::string::npos);
    // Step 13's answer: the mirror count, "at most one level of 255 in any colour channel"
    const std::string claims = ReadFile(L + "renders/claims.out");
    CHECK(claims.find("both floor, colours differ: 7 pixels, by at most 1 of 255 in a channel") != std::string::npos);
    CHECK(claims.find("floor on one side, black (no floor) on the other: 86 pixels, in 86 rows") != std::string::npos);
}

TRACE(byhand_step10_and_12_pixels)
{
    // Step 10: Step 9's coordinate on 384 by 256 draws radius 0.25 of each side: 192 by 128
    CHECK(2 * 0.25 * 384 == 192 && 2 * 0.25 * 256 == 128);
    // the checks' pixels on a 384 by 256 picture, disc of radius 64 pixels round (192, 128); a pixel's centre is +0.5
    auto out = [](int x, int y) { return std::hypot(x + 0.5 - 192.0, y + 0.5 - 128.0) - 64.0; };   // pixels outside
    CHECK(262 - 192 == 70 && out(262, 128) > 6.0);                                    // outside the round disc
    CHECK(std::pow((262.5 - 192) / 96.0, 2) + std::pow(0.5 / 64.0, 2) < 1.0);       // inside the oval
    CHECK(Near(out(256, 128), 0.5, 0.005));                                           // half a pixel outside
    CHECK(Near(out(255, 136), 0.07, 0.005));                                          // 0.07 outside
    const double pi = std::acos(-1.0);
    const double area = pi / 16 * 256.0 / 384.0;
    CHECK(Near(area, 0.131, 0.0005) && area > 0.10 && area < 0.174);
}

TRACE(byhand_step13)
{
    CHECK(Near(2.3 - std::floor(2.3), 0.3, 1e-12));
    // v_uv.x = 1/2 is x = 0 on the screen, pixel 128.0 of 256: centres 127.5 and 128.5 are half a pixel from it
    const double line = (0.0 + 1.0) * 128.0;
    CHECK(line == 128.0 && 128.0 - 127.5 == 0.5 && 128.5 - 128.0 == 0.5);
}
