// Lesson 09's checks for maintainer/tools/traces.py 09. A shader lesson: its code blocks are GLSL, a formula and shell
// commands, which renders/variants.py lists in NOT_CODE (make.py, claims.py and turn/variants.py render and run them, on Windows).
// What this file checks:
//   byhand_blocks_are_the_files: each GLSL block on the page is, character for character, part of the answer
//     shaders/step-9.frag (its declarations, Step 5; its main, Step 9's answer), the file the simulation, make.py,
//     claims.py and turn/variants.py ran.
//   the other byhand_ traces: every number the page works out by arithmetic, from the page's own formulas, and every
//     measured number the page quotes, found in the run that measured it (make.out, claims.out, turn/variants.out).
#include "trace_support.hpp"

#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {
const std::string L = FRGP_REPO "/reference/lessons/09/";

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

bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
double Deg(double rad) { return rad * 180.0 / std::acos(-1.0); }
double Rad(double deg) { return deg * std::acos(-1.0) / 180.0; }
int Stored(double v01) { return static_cast<int>(std::lround(v01 * 255.0)); }   // 0 to 1, as the picture stores it

const std::string Make = ReadFile(L + "renders/make.out");
const std::string Claims = ReadFile(L + "renders/claims.out");
const std::string Variants = ReadFile(L + "turn/variants.out");
bool In(const std::string& out, const std::string& text) { return out.find(text) != std::string::npos; }
} // namespace

TRACE(byhand_blocks_are_the_files)
{
    const std::string answer = ReadFile(L + "shaders/step-9.frag");
    const size_t main = answer.find("void main()\n");
    CHECK(main != std::string::npos);
    CHECK(HasBlock(answer.substr(0, main)));        // Step 5: the declarations, up to main
    CHECK(HasBlock(answer.substr(main)));           // Step 9's answer: main, to the end of the file
    // Step 9's hint names the four vectors' sources as the answer has them
    CHECK(In(answer, "normalize(pc.u_light.xyz - v_world)") && In(answer, "normalize(pc.u_camera.xyz - v_world)"));
    // the variants the answer's list names are made from this same file
    CHECK(In(ReadFile(L + "turn/variants.py"), "REF = (H.parent / 'shaders' / 'step-9.frag').read_text()"));
}

TRACE(byhand_step2_normal_and_dot)
{
    // N = (0, 1, 0), L = (0.6, 0.8, 0): both length 1, dot 0.8, the cosine of 36.9 degrees
    CHECK(Near(std::sqrt(0.6 * 0.6 + 0.8 * 0.8), 1.0, 1e-12));
    const double d = 0 * 0.6 + 1 * 0.8 + 0 * 0;
    CHECK(Near(d, 0.8, 1e-12) && Near(Deg(std::acos(d)), 36.9, 0.05));
    // the sphere's normal is its point: v_normal and v_world agree at every pixel of it (claims.py section 1)
    CHECK(In(Claims, "1. sphere pixels: 11420; of them with any green (v_normal and v_world more than 0.001 apart): 0"));
    // the figure: tilted by 60 degrees, twice the surface, half the light
    CHECK(Near(std::cos(Rad(60)), 0.5, 1e-12) && Near(1 / std::cos(Rad(60)), 2.0, 1e-12));
}

TRACE(byhand_step3_half_brightness)
{
    auto half = [](double n) { return Deg(std::acos(std::pow(0.5, 1.0 / n))); };
    CHECK(std::lround(half(10)) == 21 && std::lround(half(32)) == 12 && std::lround(half(128)) == 6);
}

TRACE(byhand_step4_blend)
{
    // the figure: two unit normals 30 degrees apart, blended halfway: cos 15 long, and that to the 32nd
    CHECK(Near(std::cos(Rad(15)), 0.966, 0.0005) && Near(std::pow(0.966, 32), 0.33, 0.005));
    // the low sphere's edges, 15 to 41 degrees, the longest 41.4; halfway along it cos 20.7 = 0.935
    CHECK(In(Make, "   14.87  ring") && In(Make, "   41.41  diagonal"));
    CHECK(In(Make, "halfway along the 41.41-degree edges the blend is cos(20.70) = 0.9354 long"));
    CHECK(Near(41.41 / 2, 20.7, 0.01) && Near(std::cos(Rad(20.7)), 0.935, 0.0005));
    CHECK(In(Make, "length-low.png shortest blended normal 0.9353 longest 0.9996"));    // 1.0 only at the vertices
    // the two pictures and the fine sphere
    CHECK(In(Make, "pixel (152, 109) normalised (255, 255, 255) not normalised (255, 168, 168)"));
    CHECK(In(Make, "low sphere: pixels differing by more than 12 levels without normalize: 1719"));
    CHECK(In(Make, "fine sphere: pixels differing by more than 12 levels without normalize: 0"));
    CHECK(In(Make, "length-fine.png shortest blended normal 0.9988"));
    // the Deeper box: the pixel this page calls the highlight's centre
    CHECK(In(Make, "pixel (152, 109): highlight term 0.855; the term is largest (255) at pixel (150, 104), 5.4 pixels away; "
                   "blended normal 0.9761 long there"));
}

TRACE(byhand_step5_what_arrives)
{
    // the camera at (0, 1.2, 3.5) and the light at (3, 4, 2) when the checks draw; one stored level is 4 / 255 = 0.016
    CHECK(In(Claims, "2. u_camera at pixel (128, 128): rgb(0, 76, 223), so .xyz is (0.00, 1.19, 3.50) within 0.02"));
    CHECK(In(Claims, "2. u_light at pixel (128, 128): rgb(191, 255, 128), so .xyz is (3.00, 4.00, 2.01) within 0.02"));
    CHECK(Near(76 * 4 / 255.0, 1.2, 0.02) && Near(223 * 4 / 255.0, 3.5, 0.02));
    CHECK(Near(191 * 4 / 255.0, 3.0, 0.02) && Near(128 * 4 / 255.0, 2.0, 0.02));
    // v_uv may be left out: the same picture, nothing from the validation layer
    CHECK(In(Claims, "nouv.frag: exit code 0, validation messages: 0"));
    CHECK(In(Claims, "3. the answer and the answer without v_uv: pixels identical"));
    // members after the last one read may be left out: the answer without the last four, same picture, 10 of 10
    CHECK(In(Claims, "lines removed: 4\nnolast.frag: exit code 0, validation messages: 0\nnolast.frag checks: 10 of 10 passing."));
    CHECK(In(Claims, "3. the answer and the answer without the last four members: pixels identical"));
    // without u_mvp: u_mvp is a mat4, 16 floats, 64 bytes; each vec4 member 16 bytes, so u_camera and u_light read
    // bytes 0 to 15 and 16 to 31, u_mvp's first two columns (a mat4 is stored column by column)
    CHECK(16 * 4 == 64 && 4 * 4 == 16);
    CHECK(In(Make, "nomvp.frag: render exit code 0 with --strict; validation messages (lines with [vulkan:): 0"));
    CHECK(In(Make, "nomvp.frag: validation layer loaded for that run: yes"));
    CHECK(In(Make, "nomvp.frag: 6 of 10"));
    CHECK(In(Make, "no u_mvp in the block: pixel (147, 77) (20, 8, 8), pixel (100, 174) (20, 8, 8)"));
    CHECK(In(Make, "VK_LAYER_KHRONOS_validation Khronos Validation Layer 1.4.357"));
    // the Deeper box's command: shadertool.bat --dump-defaults DIR writes out its vertex shaders (claims.py section 8)
    CHECK(In(Claims, "> shadertool.bat --dump-defaults defaults\n") && In(Claims, "wrote defaults/default_mesh.vert"));
    CHECK(In(Claims, "exit code 0; files in defaults: default.frag, default_mesh.vert, default_quad.vert"));
}

TRACE(byhand_step6_commands)
{
    // the view command, as typed on Windows, from a folder laid out as the course's: the same picture as make.py's
    CHECK(In(Claims, "> shadertool.bat --file yours.frag --geometry sphere-low --headless --size 256 256 --out mine.png\n"));
    CHECK(In(Claims, "mine.png and make.py's lit-low.png: pixels identical"));
    // without --headless and --out it opens a window instead (claims.py section 7)
    CHECK(In(Claims, "still running after 8 seconds: yes\nshadertool.exe: has a window: True"));
    // the check command, as typed on Windows: the answer passes all ten
    CHECK(In(Claims, "> shadertool.bat --file yours.frag --check shader-specs/lesson09.spec --verbose\n  10 of 10 passing.\nexit code 0"));
}

TRACE(byhand_step7_formula)
{
    // the lit side's pixel (147, 77): N . L = 0.92 and N . H = 0.84 there (claims.py section 4, within 0.01)
    CHECK(In(Claims, "4. pixel (147, 77): N . L = +0.92, N . H = +0.84 (within 0.01)"));
    // one stored level of (x + 1) / 2 is 2 / 255 of x, so 0.92 means 0.92 within half of that, 0.004
    for (double nl : {0.916, 0.92, 0.924}) {
        const double spec = std::pow(0.84, 32);
        CHECK(spec < 0.004);                                           // under one level of 255
        CHECK(std::abs(Stored((0.1 + nl) * 0.8 + spec) - 210) <= 2);   // rgb(210, 79, 79), measured
        CHECK(std::abs(Stored((0.1 + nl) * 0.3 + spec) - 79) <= 1);
    }
    CHECK(Near(210 / (0.8 * 255), 1.03, 0.005));                       // the test table's "the material times about 1.03"
    CHECK(In(Variants, "(147, 77): (210, 79, 79)"));
}

TRACE(byhand_step8_questions)
{
    // 1. the light at 45 degrees
    const double r = 1 / std::sqrt(2.0);
    CHECK(Near(r, 0.7071, 0.00005) && Near(std::cos(Rad(45)), r, 1e-12));
    CHECK(0 * 1 + 1 * 1 + 0 * 0 == 1);                                 // unnormalised
    // 2. below the horizon: -0.7071, clamped to 0
    CHECK(std::max(0.0, -r) == 0.0);
    // 3. the dark side's red, green and blue
    CHECK(Near(0.1 * 0.8, 0.08, 1e-12) && Near(0.08 * 255, 20.4, 1e-9) && Stored(0.08) == 20);
    CHECK(Near(0.1 * 0.3 * 255, 7.65, 1e-9) && Stored(0.03) == 8);
    CHECK(In(Make, "pixel (100, 174) normalised (20, 8, 8)"));
    // 4. |L + V| for L = (0, 1, 0), V = (1, 0, 0): root 2, which is 2 cos(90 / 2)
    CHECK(Near(std::sqrt(2.0), 1.4142, 0.00005) && Near(2 * std::cos(Rad(45)), std::sqrt(2.0), 1e-12));
    CHECK(Near(1 / std::sqrt(2.0), 0.7071, 0.00005));
    // 5. the highlight's edge
    CHECK(Near(std::cos(Rad(12)), 0.978, 0.0005));
    CHECK(Near(std::log(0.978), -0.0222, 0.00005) && Near(32 * std::log(0.978), -0.712, 0.0005));
    CHECK(Near(std::pow(0.978, 32), 0.49, 0.005));
    CHECK(Near(std::pow(0.978, 24), 0.59, 0.005) && Near(std::pow(0.978, 40), 0.41, 0.005));
    // 6. a short normal
    CHECK(Near(std::log(0.935), -0.0672, 0.00005) && Near(32 * std::log(0.935), -2.15, 0.005));
    CHECK(Near(std::pow(0.935, 32), 0.116, 0.0005) && Near(std::pow(0.935, 32), 1.0 / 8, 0.01));
    CHECK(Near(1 - 0.935, 0.065, 1e-12));                              // 6.5 per cent short
    CHECK(Near(std::pow(0.976, 32), 0.46, 0.005) && std::pow(0.976, 32) < 0.5);
}

TRACE(byhand_step9_pixels)
{
    // the side facing away, (100, 174): N . L negative; the dark edge, (82, 163): N . H negative too
    CHECK(In(Claims, "4. pixel (100, 174): N . L = -0.40"));
    CHECK(In(Claims, "4. pixel (82, 163): N . L = -0.58, N . H = -0.22"));
    // the rim, (163, 106): the normal about 14 degrees from H (not from pixel (152, 109), whose normal is itself
    // acos(0.855^(1/32)) = 5.7 degrees from H)
    CHECK(In(Make, "pixel (163, 106): highlight term 0.384, so the normal is 13.9 degrees from H"));
    // the answer's list of mistakes, from turn/variants.out
    CHECK(In(Variants, "the answer                     10 of 10 passing."));
    CHECK(In(Variants, "N left unnormalised            8 of 10 passing.") && In(Variants, "{(152, 109): (255, 168, 168)"));
    CHECK(In(Variants, "L the wrong way round          4 of 10 passing."));
    CHECK(In(Variants, "(100, 174): (228, 165, 165)") && In(Variants, "(147, 77): (20, 8, 8)}"));      // lit, and dark
    // L left unnormalised: the light (3, 4, 2) is 5.39 from the sphere's centre, so from a point of the unit sphere
    // L is 4.4 to 6.4 long; the lit side and the rim come out white
    CHECK(Near(std::sqrt(9.0 + 16 + 4), 5.39, 0.005) && Near(5.385 - 1, 4.4, 0.05) && Near(5.385 + 1, 6.4, 0.05));
    CHECK(In(Variants, "L left unnormalised            7 of 10 passing."));
    CHECK(In(Variants, "L left unnormalised            7 of 10 passing.  failing: ['The lit side has the diffuse colour', \"The highlight's rim"));
    {
        const size_t at = Variants.find("L left unnormalised");
        const size_t end = Variants.find("H not normalised");
        CHECK(at != std::string::npos && end > at);
        const std::string row = Variants.substr(at, end - at);       // its line and its pixels line
        CHECK(In(row, "(163, 106): (255, 255, 255), (147, 77): (255, 255, 255)}"));
    }
    CHECK(In(Variants, "VK_LAYER_KHRONOS_validation Khronos Validation Layer 1.4.357") && In(Variants, "deviceName = llvmpipe"));
    CHECK(In(Variants, "H not normalised               7 of 10 passing."));
    CHECK(In(Variants, "(163, 106): (255, 255, 255), (147, 77): (255, 255, 255)}"));                 // rim and lit side white
    CHECK(In(Make, "length(L + V) on the visible sphere: 1.654 to 1.845"));                            // longer than 1
    CHECK(In(Variants, "no max on the diffuse          8 of 10 passing.") && In(Variants, "(100, 174): (0, 0, 0)"));
    CHECK(In(Variants, "no max inside the pow          9 of 10 passing.") && In(Variants, "(82, 163): (0, 0, 0)"));
    CHECK(In(Variants, "a max around the pow           10 of 10 passing."));
    CHECK(In(Make, "max around the pow instead of inside: pixels differing from the answer at all: 0"));
    CHECK(In(Variants, "(163, 106): (255, 200, 200)") && In(Variants, "(163, 106): (255, 153, 153)"));
    CHECK(In(Variants, "(163, 106): (255, 174, 174)"));
    CHECK(In(Variants, "highlight times the material   8 of 10 passing.") && In(Variants, "{(152, 109): (255, 134, 134)"));
}

TRACE(byhand_step10_and_deeper)
{
    CHECK(In(Make, "low sphere covers 17.4% of the frame; mean 0.046; ambient 1.0 mean 0.107"));
    CHECK(In(Make, "pixel (147, 77) normalised (210, 79, 79)"));
    // the Deeper box's machine: Windows 11 (the runs' paths and tools), llvmpipe (LLVM 21.1.7, 256 bits), Vulkan 1.4.318
    CHECK(In(Make, "deviceName = llvmpipe (LLVM 21.1.7, 256 bits)") && In(Make, "apiVersion = 1.4.318"));
    CHECK(In(Claims, "== the machine\nsystem: Windows-11-"));
    CHECK(Make.rfind("system: Windows-11-", 0) == 0 && Variants.rfind("system: Windows-11-", 0) == 0);
    // "every output on this page is from Windows": the page's five pictures (Linux-made files) are pixel for pixel
    // what measure.py makes from the Windows renders; the outcome's picture and text: claims.py section 5
    for (const char* n : {"lit-low", "nonorm-low", "length-low", "ndotl", "specular"})
        CHECK(In(Make, std::string("09-") + n + ".png as measure.py writes it from these renders, and the course's "
                       "lessons/images/09-" + n + ".png: pixels identical"));
    CHECK(In(Claims, "its output and sim/step-9.txt, blank lines and its \"[shadertool] wrote\" line aside: the same"));
    CHECK(In(Claims, "its .frg_check.png and the page picture 09-step-9.png: pixels identical"));
    CHECK(In(Claims, "deviceName = llvmpipe (LLVM 21.1.7, 256 bits)") && In(Variants, "deviceName = llvmpipe (LLVM 21.1.7, 256 bits)"));
    // the four compiled-shader checks: dot is OpDot, normalize and pow are OpExtInst calls into GLSL.std.450, no branch
    CHECK(In(Claims, "OpDot %float") && In(Claims, "OpExtInst %v3float %1 Normalize") && In(Claims, "OpExtInst %float %1 Pow"));
    CHECK(In(Claims, "OpBranchConditional lines: 0"));
    CHECK(In(ReadFile(L + "renders/claims.py"), "['glslangValidator', '-V', str(A),"));
    // Going deeper: Blinn against Phong
    CHECK(In(Make, "specular.png: pixels at half brightness or more: 393"));
    CHECK(In(Make, "phong32.png: pixels at half brightness or more: 118"));
    CHECK(In(Make, "phong10.png: pixels at half brightness or more: 375"));
    CHECK(In(Make, "phong8.png: pixels at half brightness or more: 466"));
    // "matching them takes three to four times the exponent": Phong with 8 to 10 covers about Blinn-32's spot
    CHECK(32 / 10.0 >= 3 && 32 / 8.0 <= 4 && 375 < 393 && 393 < 466);
}
