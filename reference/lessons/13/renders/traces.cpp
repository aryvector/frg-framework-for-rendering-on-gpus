// Lesson 13's checks for maintainer/tools/traces.py 13. A shader lesson: its code blocks are GLSL, two formulas, machine code
// and shell commands, which renders/variants.py lists in NOT_CODE (make.py, checks.py, claims.py, the simulation and
// turn/variants.py render and run them). What this file checks:
//   byhand_blocks_are_the_files: each GLSL block on the page is, character for character, part of the file that ran
//     (renders/live4.frag, renders/ctl32.frag, the answer shaders/step-9.frag), and the two machine-code lines are
//     make.out's.
//   the other byhand_ traces: every number the page works out by arithmetic, from the page's own formulas, and every
//     measured number the page quotes, found in the run that measured it (make.out, checks.out, claims.out,
//     turn/variants.out).
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {
const std::string L = FRGP_REPO "/reference/lessons/13/";

std::string ReadFile(const std::string& path)
{
    std::ifstream f(path);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

// The fenced blocks of lesson.md, each with its lines' trailing spaces dropped.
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

bool In(const std::string& out, const std::string& text) { return out.find(text) != std::string::npos; }
bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
const double Pi = std::acos(-1.0);

const std::string Make = ReadFile(L + "renders/make.out");
const std::string Checks = ReadFile(L + "renders/checks.out");
const std::string Claims = ReadFile(L + "renders/claims.out");
const std::string Variants = ReadFile(L + "turn/variants.out");

// Step 3's rule
int Rounded(int vgprs) { return (vgprs + 7) / 8 * 8; }
int Waves(int vgprs) { return std::min(8, 512 / Rounded(vgprs)); }

// Step 7's formula at one pixel, for lights first..last-1 at an angle step of `step` radians; `size` is what the
// position is divided by. Returns the sum of the terms.
double Light(int px, int py, int first = 0, int last = 8, double step = 0.7853982, double size = 200.0)
{
    const double u = (px + 0.5) / size, v = (py + 0.5) / size;
    double sum = 0.0;
    for (int i = first; i < last; ++i) {
        const double a = step * i;
        const double dx = u - (0.5 + 0.35 * std::cos(a)), dy = v - (0.5 + 0.35 * std::sin(a));
        sum += std::exp(-(dx * dx + dy * dy) * 120.0);
    }
    return sum;
}
int Level(double x) { return static_cast<int>(std::lround(std::min(1.0, x) * 255.0)); }   // as the picture stores it
} // namespace

TRACE(byhand_blocks_are_the_files)
{
    // Step 5: live4.frag from its Wave line to the end; ctl32.frag's loop line
    const std::string live4 = ReadFile(L + "renders/live4.frag");
    CHECK(live4.find("float Wave(") != std::string::npos && HasBlock(live4.substr(live4.find("float Wave("))));
    const std::string ctl = ReadFile(L + "renders/ctl32.frag");
    const std::string loop = "    for (int i = 0; i < 32; ++i) { float w = Wave(p, float(i)); s += w * w; }   // 32 sines, one sum live";
    CHECK(In(ctl, loop + "\n") && HasBlock(loop));
    // live32 is live4 with 32 for 4; ctl32 is live32 with its two loops made one
    const std::string live32 = ReadFile(L + "renders/live32.frag");
    CHECK(In(live32, "float v[32];") && In(live32, "s += v[i] * v[32 - 1 - i];") && !In(ctl, "float v["));
    // Step 5: the store and the reload, as make.out printed them
    CHECK(In(Make, "a spill:  460:\tvmovdqa\t%ymm0, 2432(%rsp)") && In(Make, "reloaded: 26ec:\tvmovaps\t2432(%rsp), %ymm0"));
    CHECK(HasBlock("460:\tvmovdqa\t%ymm0, 2432(%rsp)\n26ec:\tvmovaps\t2432(%rsp), %ymm0"));
    // Step 9: the declarations (the answer up to main) and the answer's main
    const std::string answer = ReadFile(L + "shaders/step-9.frag");
    const size_t main = answer.find("void main()\n");
    CHECK(main != std::string::npos);
    CHECK(HasBlock(answer.substr(0, main)));
    CHECK(HasBlock(answer.substr(main)));
    // the variants the answer's list names are made from this same file
    CHECK(In(ReadFile(L + "turn/variants.py"), "REF = (H.parent / 'shaders' / 'step-9.frag').read_text()"));
}

TRACE(byhand_step1_to_4_occupancy)
{
    CHECK(Near(4 / 8.0, 0.5, 1e-12));                                      // four waves resident: 50%
    // Step 3's table
    CHECK(Rounded(96) == 96 && Waves(96) == 5 && Near(5 / 8.0, 0.625, 1e-12));
    CHECK(Rounded(100) == 104 && Waves(100) == 4);
    CHECK(Rounded(128) == 128 && Waves(128) == 4);
    CHECK(Rounded(498) == 504 && Waves(498) == 1 && Near(1 / 8.0, 0.125, 1e-12));
    CHECK(512 / 498 == 1);                                                 // the blog's division, unrounded
    // Step 4: 100 to 96 crosses a step, 100 to 98 does not
    CHECK(Waves(96) == 5 && Rounded(98) == 104 && Waves(98) == 4);
    // the figure's caption
    const std::string fig = ReadFile(L + "diagrams.py");
    CHECK(In(fig, "'96 VGPRs: 5 waves; 100 round up to 104: 4 waves; 128: 4'"));
    CHECK(In(fig, "return min(8, 512 // alloc)") && In(fig, "alloc = (v + 7) // 8 * 8"));
}

TRACE(byhand_step5_counts)
{
    CHECK(In(Make, "live4       instructions  375; stack stores before the pixel loop 13, inside it   0"));
    CHECK(In(Make, "ctl32       instructions 1604; stack stores before the pixel loop 14, inside it   9"));
    CHECK(In(Make, "live32      instructions 1752; stack stores before the pixel loop 31, inside it  66"));
    CHECK(In(Make, "array       instructions  387; stack stores before the pixel loop 17, inside it   0"));
    CHECK(In(Make, "accumulate  instructions  387; stack stores before the pixel loop 17, inside it   0"));
    CHECK(In(Make, "the loop: from the jmp at 39e to the jmp back at 27fb"));
    CHECK(0x460 > 0x39e && 0x26ec < 0x27fb);                                 // both inside the loop
    CHECK(In(Make, "array and accumulate, compared without addresses (which differ from run to run):\n    the same machine code"));
    // the device: Mesa 25.2.8 on LLVM 21.1.7, 256-bit vectors; the same counts in make.py's second run
    CHECK(In(Make, "llvmpipe (LLVM 21.1.7, 256 bits)") && In(Make, "driverInfo         = Mesa 25.2.8"));
    CHECK(In(Make, "\na second run: the same counts\n"));
    // Going deeper: the listing printed on every run, each shader drawn twice, with no cache switch set
    CHECK(!In(ReadFile(L + "renders/make.py"), "MESA_SHADER_CACHE"));
    // the system and the date the page names (Step 5, Going deeper)
    const std::string page = ReadFile(L + "lesson.md");
    CHECK(Make.rfind("run on 3 December 2026\nthe system: Microsoft Windows 11 ", 0) == 0);
    CHECK(In(page, "Measured on the course's machine (Windows 11;") && In(page, "The last run was on 3 December 2026."));
    // Going deeper: with no console window lavapipe printed nothing; with a hidden one, the machine code
    CHECK(In(Make, "live4 again, with a console that has no window: 0 lines on stderr, with a hidden window: "));
    CHECK(!In(Make, "with a hidden window: 0\n"));
    // Going deeper: before the loop, eight of lavapipe's own in every shader, and 5 and 23 constants
    for (const char* s : {"live4       instructions", "ctl32       instructions", "ctl32nopair instructions",
                          "live32      instructions", "array       instructions", "accumulate  instructions"}) {
        const size_t at = Make.find(s);
        CHECK(at != std::string::npos && Make.find("other 8", at) < Make.find("instructions", at + 30));
    }
    CHECK(In(Make, "live4       instructions  375; stack stores before the pixel loop 13, inside it   0\n      before the loop: constants 5, other 8"));
    CHECK(In(Make, "%ymm0\n      the loop: from the jmp at 39e to the jmp back at 27fb\n      before the loop: constants 23, other 8"));
}

TRACE(byhand_step5_deeper_ctl32)
{
    // 5.0 - 0.25 k for k = 0 to 31: eleven pairs that differ only in sign, 2.0 at k = 12 and -2.0 at k = 28
    int pairs = 0;
    for (int a = 0; a < 32; ++a)
        for (int b = a + 1; b < 32; ++b)
            if (5.0 - 0.25 * a == -(5.0 - 0.25 * b) && 5.0 - 0.25 * a != 0) ++pairs;
    CHECK(pairs == 11);
    CHECK(5.0 - 0.25 * 12 == 2.0 && 5.0 - 0.25 * 28 == -2.0);
    // with 0.3: no pair (a + b would have to be 100 / 3)
    int pairs3 = 0;
    for (int a = 0; a < 32; ++a)
        for (int b = a + 1; b < 32; ++b)
            if (Near(5.0 - 0.3 * a, -(5.0 - 0.3 * b), 1e-9)) ++pairs3;
    CHECK(pairs3 == 0);
    // seven of the nine read back by a subtraction; with 0.3, nothing stored inside the loop
    CHECK(In(Make, "inside, first read back by: vmovaps 2, vsubps 7"));
    // 32 float-to-int conversions in ctl32's code, one in each sine's range reduction
    CHECK(In(Make, "ctl32       instructions 1604") && Make.find("float-to-int conversions: 32", Make.find("ctl32       instructions"))
                                                         < Make.find("ctl32nopair instructions"));
    CHECK(In(Make, "ctl32nopair instructions 1615; stack stores before the pixel loop 12, inside it   0"));
    CHECK(In(ReadFile(L + "renders/ctl32nopair.frag"), "(5.0 - 0.3 * k)"));
}

TRACE(byhand_step7_formula)
{
    CHECK(Near(169.5 / 200, 0.8475, 1e-12) && Near(100.5 / 200, 0.5025, 1e-12));
    CHECK(Near(Pi / 4, 0.7853982, 5e-8) && Near(7 * Pi / 4, 5.4978, 0.00005));
    CHECK(Near(0.5 + 0.35 * std::cos(0.0), 0.85, 1e-12) && Near(0.5 + 0.35 * std::sin(0.0), 0.5, 1e-12));
    // a sum of exactly 1: blue 127.5; the check pixels read 127 and 128
    CHECK(Near(0.5 * 255, 127.5, 1e-12) && Level(0.8) == 204 && Level(1.0) == 255);
    // light 1 below light 0: a positive sin, and rows count down
    CHECK(0.5 + 0.35 * std::sin(Pi / 4) > 0.5);
    // the widths: 0.30 at 0.1, under 0.01 at 0.2; the middle: e^-14.7, under one level
    CHECK(Near(std::exp(-1.2), 0.30, 0.005) && std::exp(-120 * 0.04) < 0.01 && Near(120 * 0.04, 4.8, 1e-12));
    CHECK(Near(120 * 0.35 * 0.35, 14.7, 1e-9) && 8 * std::exp(-14.7) * 255 < 0.5);
    CHECK(Level(Light(100, 100)) == 0);
    // the formula gives the spec's pixels
    const int px[6][2] = {{169, 100}, {149, 149}, {29, 100}, {149, 50}, {159, 124}, {100, 100}};
    const int red[6] = {255, 255, 255, 255, 59, 0};
    for (int k = 0; k < 6; ++k) CHECK(std::abs(Level(Light(px[k][0], px[k][1])) - red[k]) <= 1);
    CHECK(In(Variants, "the answer                     8 of 8 passing."));
}

TRACE(byhand_step8_questions)
{
    // 1. light 1's x, and cos 45 taken as radians
    CHECK(Near(0.5 + 0.35 * std::cos(Pi / 4), 0.7475, 0.00005) && Near(0.35 * 0.7071, 0.2475, 0.00005));
    CHECK(Near(std::cos(45.0), 0.5253, 0.00005) && Near(0.5 + 0.35 * std::cos(45.0), 0.6839, 0.00005));
    CHECK(Near(0.7475 * 200, 149.5, 1e-9));
    CHECK(In(Variants, "degrees, not radians           3 of 8 passing."));                        // fails five
    // 2. a tenth away; not squared; the measured length variant
    CHECK(Near(std::exp(-1.2), 0.301, 0.0005) && Near(std::exp(-12.0), 0.000006, 0.0000005));
    CHECK(Near(std::hypot(0.8475 - 0.85, 0.5025 - 0.5), 0.0035, 0.00005));
    CHECK(In(Variants, "the distance, not its square   5 of 8 passing.") && In(Variants, "\x7b(169, 100): (167, 133, 83)"));
    // 3. between two lights
    CHECK(Near(159.5 / 200, 0.7975, 1e-12) && Near(124.5 / 200, 0.6225, 1e-12));
    const double d0 = std::pow(0.7975 - 0.85, 2) + std::pow(0.6225 - 0.5, 2);
    const double c1 = 0.5 + 0.35 * std::cos(Pi / 4);
    const double d1 = std::pow(0.7975 - c1, 2) + std::pow(0.6225 - c1, 2);
    CHECK(Near(d0, 0.017763, 0.0000005) && Near(d1, 0.018123, 0.0000005));
    CHECK(Near(-120 * 0.017763, -2.132, 0.0005) && Near(-120 * 0.018123, -2.175, 0.0005));
    CHECK(Near(std::exp(-120 * 0.017763), 0.1187, 0.00005) && Near(std::exp(-120 * 0.018123), 0.1136, 0.00005));
    CHECK(Near(0.1187 + 0.1136, 0.2323, 1e-12) && Near(0.2323 * 255, 59.2, 0.05));
    CHECK(Near(Light(159, 124), std::exp(-120 * d0) + std::exp(-120 * d1), 0.00005));          // the others are far
    CHECK(std::lround(0.2323 * 255 * 0.8) == 47 && std::lround(0.2323 * 255 * 0.5) == 30);
    CHECK(In(Variants, "(159, 124): (59, 47, 30)"));
    // 4. the brighter of the two
    CHECK(Near(0.119 * 255, 30.3, 0.05) && std::abs(59 - 30) > 6);
    CHECK(In(Variants, "max instead of +=              7 of 8 passing.") && In(Variants, "(159, 124): (30, 24, 15)"));
    // 5. light 0 twice
    CHECK(Near(Light(169, 100, 0, 1), 0.999, 0.0005));
    CHECK(Near(2 * 0.999 * 0.8 * 255, 407.6, 0.05) && Near(2 * 0.999 * 255, 509, 1));
    const double twice = Light(169, 100, 0, 9);                                                 // i = 0 to 8
    CHECK(Near(twice * 0.5 * 255, 254.7, 0.05) && std::lround(twice * 0.5 * 255) == 255);
    CHECK(In(Variants, "a loop to i <= 8               6 of 8 passing.") && In(Variants, "\x7b(169, 100): (255, 255, 255)"));
    CHECK(In(Variants, "(159, 124): (89, 72, 45)"));
    // 6. 82 registers
    CHECK(Rounded(82) == 88 && Near(512.0 / 88, 5.8, 0.05) && Waves(82) == 5);
    CHECK(Near(512.0 / 82, 6.2, 0.05) && 512 / 82 == 6 && Rounded(80) == 80 && Waves(80) == 6);
}

TRACE(byhand_step9_spec_and_mistakes)
{
    const std::string spec = ReadFile(FRGP_REPO "/course/shader-specs/lesson13.spec");
    CHECK(In(spec, "render size 200 200"));
    CHECK(In(spec, "pixel 169 100 rgb 255 204 127 tol 8") && In(spec, "pixel 149 149 rgb 255 204 128 tol 8"));
    CHECK(In(spec, "pixel 29 100 rgb 255 204 127 tol 8") && In(spec, "pixel 149 50 rgb 255 204 127 tol 8"));
    CHECK(In(spec, "pixel 159 124 rgb 59 47 30 tol 6") && In(spec, "pixel 100 100 rgb 0 0 0 tol 4"));
    CHECK(In(spec, "requires GLSL.Exp") && In(spec, "forbids OpTypeArray"));
    // light 0's check pixel is its centre to within half a pixel: the centre is at 170.0, 100.0
    CHECK(Near(0.85 * 200, 170.0, 1e-9) && Near(170.0 - 169.5, 0.5, 1e-12));
    // the mistakes, from turn/variants.out
    CHECK(In(Variants, "the eight terms in an array    7 of 8 passing.  failing: ['No array of terms waits to be added']"));
    CHECK(In(Variants, "= instead of +=                4 of 8 passing."));
    // = instead of +=: only light 7's check pixel is lit
    CHECK(In(Variants, "pixels: \x7b(169, 100): (0, 0, 0), (149, 149): (0, 0, 0), (29, 100): (0, 0, 0), (149, 50): (255, 204, 127)"));
    CHECK(In(Variants, "a loop to i < 7                7 of 8 passing.") && In(Variants, "(149, 50): (0, 0, 0), (159, 124): (59, 47, 30)"));
    CHECK(In(Variants, "a loop from i = 1              6 of 8 passing.") && In(Variants, "\x7b(169, 100): (0, 0, 0), (149, 149): (255, 204, 128)"));
    CHECK(In(Variants, "(159, 124): (29, 23, 14)"));
    // degrees: light 0 at angle 0 either way; light 6, at 270 radians, about 12 pixels above light 0's centre
    const double x6 = (0.5 + 0.35 * std::cos(270.0)) * 200, y6 = (0.5 + 0.35 * std::sin(270.0)) * 200;
    CHECK(Near(x6, 170.0, 1.5) && Near(100.0 - y6, 12, 0.5));
    CHECK(In(Variants, "\x7b(169, 100): (255, 255, 205)"));                                          // too bright
    CHECK(In(Variants, "no minus in the exp            2 of 8 passing."));
    CHECK(In(Variants, "(159, 124): (255, 255, 255), (100, 100): (255, 255, 255)\x7d"));
    CHECK(In(Variants, "divided by 256                 3 of 8 passing."));
    CHECK(Near(0.5 * 256, 128, 1e-12) && 0.35 * 256 > 0.35 * 200);                                // round (128, 128), larger
    CHECK(In(Variants, "the position not divided       3 of 8 passing."));
    // not divided: pixel (0, 0) is at (0.5, 0.5), the middle; every other pixel is 0.65 or more from a light, under e^-50
    double nearest = 1e9;
    for (int y = 0; y < 200; ++y)
        for (int x = 0; x < 200; ++x) {
            if (x == 0 && y == 0) continue;
            for (int i = 0; i < 8; ++i) {
                const double a = 0.7853982 * i;
                nearest = std::min(nearest, std::hypot(x + 0.5 - (0.5 + 0.35 * std::cos(a)), y + 0.5 - (0.5 + 0.35 * std::sin(a))));
            }
        }
    CHECK(Near(nearest, 0.65, 0.0005) && -120 * 0.65 * 0.65 < -50);
    CHECK(Level(Light(0, 0, 0, 8, 0.7853982, 1.0)) == 0);
    CHECK(In(Variants, "a loop of one pass, i < 1      4 of 8 passing."));
    CHECK(In(Variants, "\x7b(169, 100): (255, 204, 127), (149, 149): (0, 0, 0), (29, 100): (0, 0, 0), (149, 50): (0, 0, 0), (159, 124): (30, 24, 15)"));
    CHECK(In(Variants, "the size written in, 200       8 of 8 passing."));
    CHECK(In(Variants, "the int not converted          8 of 8 passing."));
    // "no pixel differs" for the array, 200 and the int, and only for those
    const std::string none = "against the answer at 200 x 200: no pixel differs";
    int count = 0;
    for (size_t at = Variants.find(none); at != std::string::npos; at = Variants.find(none, at + 1)) ++count;
    CHECK(count == 3);
}

TRACE(byhand_step9_block_cut)
{
    // the block may stop at u_resolution, the last member the answer reads: still 8 of 8 (claims.py section 2)
    CHECK(In(Claims, "== 2. the block cut after u_resolution\n  lines removed: 3\n  the block's members left: 4"));
    CHECK(In(Claims, "vec2  u_resolution;   // the picture's size in pixels\n    \x7d pc;\n  8 of 8 passing."));
    const std::string answer = ReadFile(L + "shaders/step-9.frag");
    CHECK(!In(answer, "pc.u_mouse") && !In(answer, "pc.u_time") && !In(answer, "pc.u_frame") && In(answer, "pc.u_resolution"));
}

TRACE(byhand_step10_checks)
{
    CHECK(In(Claims, "%1 = OpExtInstImport \"GLSL.std.450\""));
    CHECK(In(Claims, "== step-9.frag\n  import line: %1 = OpExtInstImport \"GLSL.std.450\"\n  exp lines: 1\n    %64 = OpExtInst %float %1 Exp %63\n  OpTypeArray lines: 0"));
    CHECK(In(Claims, "== array.frag") && In(Claims, "= OpTypeArray %float %uint_8"));
    // the eight terms kept: an array fails one check, two vec4s and eight floats pass all eight
    CHECK(In(Checks, "  array       7 of 8 passing.\n              FAILED  No array of terms waits to be added"));
    CHECK(In(Checks, "  twovec4     8 of 8 passing.") && In(Checks, "  eightfloats 8 of 8 passing."));
    CHECK(In(Checks, "  answer      8 of 8 passing."));
}
