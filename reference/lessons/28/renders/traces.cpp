// Lesson 28's checks for maintainer/tools/traces.py 28. A shader lesson: its code blocks are GLSL, a formula and shell
// commands, which renders/variants.py lists in NOT_CODE (measure28.py, claims.py and turn/variants.py render and run them).
// What this file checks:
//   byhand_blocks_are_the_files: each GLSL block on the page is, character for character, a file that ran: the floor's
//     renders/floor.frag (Step 7, the course's copy too), and the answer shaders/step-13.frag's declarations (Step 10)
//     and main (Step 13).
//   the other byhand_ traces: every number the page works out by arithmetic, from the page's own formulas (a model of
//     the filter below, in double precision), and every measured number it quotes, found in the run that measured it
//     (make.out, precision.out, claims.out, turn/variants.out), the specs' own lines, the quoted words of the Vulkan
//     specification in quotes.excerpt.txt, and every claim about another lesson inside the step it cites.
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

namespace {
const std::string L = FRGP_REPO "/reference/lessons/28/";
const std::string C = FRGP_REPO "/course/";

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
// Braces kept out of string literals, which traces.py's brace count would miscount: @( is {, @) is }.
std::string Br(std::string s)
{
    for (size_t at; (at = s.find("@(")) != std::string::npos;) s.replace(at, 2, std::string(1, char(123)));
    for (size_t at; (at = s.find("@)")) != std::string::npos;) s.replace(at, 2, std::string(1, char(125)));
    return s;
}
bool In(const std::string& out, const std::string& text) { return out.find(text) != std::string::npos; }
std::string Flat(std::string s);
// For other lessons' text: line breaks and runs of spaces do not count, so a reflow changes nothing.
bool Says(const std::string& text, const std::string& words) { return In(Flat(text), Flat(words)); }

// Words with all runs of white space made one space: for text that the page or the specification wraps.
std::string Flat(std::string s)
{
    s = std::regex_replace(s, std::regex("\\s+"), " ");
    return s;
}
// The specification's adoc source with its markup taken off: [eq]#x#, pname:, ename:, code:, _x_, must: and should:.
std::string Unmark(std::string s)
{
    s = std::regex_replace(s, std::regex("\\[eq\\]#([^#]*)#"), "$1");
    s = std::regex_replace(s, std::regex("\\b(pname|ename|sname|slink|code):"), "");
    s = std::regex_replace(s, std::regex("\\b(must|should|can|may):"), "$1");
    s = std::regex_replace(s, std::regex("\\b_([a-z]+)_\\b"), "$1");
    s = std::regex_replace(s, std::regex(Br("\\@(lambda\\@)")), "λ");
    return Flat(s);
}

const std::string Page = ReadFile(L + "lesson.md");
const std::string PageFlat = Flat(Page);
const std::string Make = ReadFile(L + "renders/make.out");
const std::string Precision = ReadFile(L + "renders/precision.out");
const std::string Claims = ReadFile(L + "renders/claims.out");
const std::string Variants = ReadFile(L + "turn/variants.out");
const std::string Quotes = Unmark(ReadFile(L + "renders/quotes.excerpt.txt"));
const std::string Spec = ReadFile(C + "shader-specs/lesson28.spec");
const std::string Spec64 = ReadFile(C + "shader-specs/lesson28-6x4.spec");

// The numbers after a row's name, in the first table after the header line that starts with `header`.
std::vector<double> Row(const std::string& out, const std::string& header, const std::string& name)
{
    size_t at = out.find(header);
    if (at == std::string::npos) return {};
    std::istringstream s(out.substr(at));
    std::string line;
    std::getline(s, line);
    while (std::getline(s, line)) {
        if (line.rfind("==", 0) == 0) break;
        std::istringstream w(line);
        std::string first;
        w >> first;
        if (first != name) continue;
        std::vector<double> v;
        double x;
        while (w >> x) v.push_back(x);
        return v;
    }
    return {};
}

// One run of turn/variants.out: from its "== name" line to the next "==".
std::string Run(const std::string& name)
{
    size_t at = Variants.find("== " + name + "\n");
    if (at == std::string::npos) return "";
    size_t end = Variants.find("\n== ", at + 1);
    return Variants.substr(at, end == std::string::npos ? std::string::npos : end - at);
}

// The filter on one axis, as Step 11 writes it: the texel number before the clamp, the weight, and the channel's exact
// value (16 + 32 × the texel number, blended), for pixel x of a picture `pixels` wide over a texture `size` texels wide.
struct Axis { double p; int i0, i1; double a; double value; };
int Clamp(int i, int n) { return std::min(std::max(i, 0), n - 1); }
double Channel(int i) { return 16.0 + 32.0 * i; }
Axis Linear(int x, int size, int pixels = 256, double shift = 0.5)
{
    Axis r{};
    r.p = (x + 0.5) / pixels * size - shift;
    r.i0 = static_cast<int>(std::floor(r.p));
    r.i1 = r.i0 + 1;
    r.a = r.p - r.i0;
    r.value = Channel(Clamp(r.i0, size)) * (1 - r.a) + Channel(Clamp(r.i1, size)) * r.a;
    return r;
}
int RoundHalfUp(double v) { return static_cast<int>(std::floor(v + 0.5)); }

// The text of Step k of lesson nn, from its heading to the next heading.
std::string StepText(const std::string& nn, int k)
{
    const std::string md = ReadFile(FRGP_REPO "/reference/lessons/" + nn + "/lesson.md");
    const std::string head = "## Step " + std::to_string(k) + " ·";
    size_t at = md.find(head);
    if (at == std::string::npos) return "";
    const size_t e1 = md.find("\n## ", at + head.size()), e2 = md.find("\n# ", at + head.size());
    const size_t end = std::min(e1, e2);                         // the next step or part, not a "#version" line
    return md.substr(at, end == std::string::npos ? std::string::npos : end - at);
}
} // namespace

TRACE(byhand_blocks_are_the_files)
{
    const std::string floorFrag = ReadFile(L + "renders/floor.frag");
    CHECK(HasBlock(floorFrag));                                              // Step 7's box: the floor, whole
    CHECK(floorFrag == ReadFile(C + "lessons/renders/28/floor.frag"));     // the copy the learner has
    const std::string answer = ReadFile(L + "shaders/step-13.frag");
    const size_t at = answer.find("void main()");
    CHECK(at != std::string::npos);
    CHECK(HasBlock(answer.substr(0, at)));                                   // Step 10's declarations
    CHECK(HasBlock(answer.substr(at)));                                      // Step 13's answer, main
    CHECK(In(Page, "It is `lessons/renders/28/floor.frag`."));
}

TRACE(byhand_step1_two_filters)
{
    const std::string H = "== texels.png magnified to 256 x 256";
    const auto xs = Row(Make, H, "x"), nearest = Row(Make, H, "nearest"), linear = Row(Make, H, "linear");
    CHECK(xs.size() == 15 && nearest.size() == 15 && linear.size() == 15);
    CHECK(In(Make, "clamp to edge: nearest and linear, red along row 100"));   // "Along row 100, the red channel"
    for (size_t k = 0; k < xs.size() && k < nearest.size() && k < linear.size(); ++k) {
        const int x = static_cast<int>(xs[k]);
        CHECK(nearest[k] == Channel(x / 32));                // nearest: column floor(s × 8), 32 pixels to a texel
        CHECK(linear[k] == RoundHalfUp(Linear(x, 8).value)); // linear: the exact blend, a half rounded up
    }
    // nearest keeps a red for 32 pixels and jumps 32 levels; linear climbs one level a pixel, flat for 16 at each end
    for (int x = 0; x < 16; ++x) CHECK(Linear(x, 8).value == 16.0);
    for (int x = 240; x < 256; ++x) CHECK(Linear(x, 8).value == 240.0);
    for (int x = 16; x < 239; ++x) CHECK(Near(Linear(x + 1, 8).value - Linear(x, 8).value, 1.0, 1e-9));
    CHECK(Channel(1) - Channel(0) == 32.0);
    CHECK(Near(Linear(239, 8).value, 239.5, 1e-9));          // Step 5 says why pixel 239 shows 240
    CHECK(linear[11] == 240 && xs[11] == 239);
    CHECK(256 / 8 == 32 && 32 / 2 == 16);
}

TRACE(byhand_step2_centres)
{
    // the figure: a sample at 1.8 texels. From centres 1.3: texels 1 and 2, 70% and 30%; without the half 20% and 80%
    const double p = 1.8 - 0.5;
    CHECK(Near(p, 1.3, 1e-12) && std::floor(p) == 1 && Near(p - std::floor(p), 0.3, 1e-12));
    CHECK(std::floor(1.8) == 1 && Near(1.8 - std::floor(1.8), 0.8, 1e-12));
    // floor and frac, the page's examples
    CHECK(std::floor(1.3) == 1 && std::floor(-0.3) == -1);
    CHECK(Near(1.3 - std::floor(1.3), 0.3, 1e-12) && Near(-0.3 - std::floor(-0.3), 0.7, 1e-12));
    // the centre of column i is at (i + 0.5) / 8; u runs 0 to 8 across an image 8 wide
    for (int i = 0; i < 8; ++i) CHECK(Near((i + 0.5) / 8 * 8 - 0.5, i, 1e-12));
    // the quoted words
    CHECK(In(Quotes, "i_0 &= \\left\\lfloor u - shift \\right\\rfloor"));
    CHECK(In(Quotes, "i_1 &= i_0 + 1"));
    CHECK(In(Quotes, Br("\\alpha &= \\mathbin@(frac@)\\left(u - shift\\right)")));
    CHECK(In(Quotes, Br("where: @(empty@):: shift = 0.5 ifdef::VK_NV_corner_sampled_image[] for conventional images")));
    CHECK(In(Quotes, Br("\\mathbin@(frac@)(x) = x - \\left\\lfloor x \\right\\rfloor")));
    CHECK(In(PageFlat, "where \"shift = 0.5\" for an ordinary image"));
}

TRACE(byhand_step3_four_texels)
{
    // the figure: α = 0.3, β = 0.6; weights 0.28, 0.12, 0.42, 0.18, adding up to 1
    const double a = 0.3, b = 0.6;
    CHECK(Near((1 - a) * (1 - b), 0.28, 1e-12) && Near(a * (1 - b), 0.12, 1e-12));
    CHECK(Near((1 - a) * b, 0.42, 1e-12) && Near(a * b, 0.18, 1e-12));
    CHECK(Near((1 - a) * (1 - b) + a * (1 - b) + (1 - a) * b + a * b, 1.0, 1e-12));
    // three mixes are the sum; across then down is down then across
    auto mix = [](double x, double y, double t) { return x * (1 - t) + y * t; };
    const double t00 = 80, t10 = 112, t01 = 17, t11 = 203;
    const double sum = (1 - a) * (1 - b) * t00 + a * (1 - b) * t10 + (1 - a) * b * t01 + a * b * t11;
    CHECK(Near(mix(mix(t00, t10, a), mix(t01, t11, a), b), sum, 1e-9));
    CHECK(Near(mix(mix(t00, t01, b), mix(t10, t11, b), a), sum, 1e-9));
    CHECK(mix(3, 7, 0) == 3 && mix(3, 7, 1) == 7);
    CHECK(In(Quotes, Br("w_@(i_0@) &= (1-\\alpha)")) && In(Quotes, Br("w_@(j_1@) &= (\\beta)")));
}

TRACE(byhand_step4_edges)
{
    // at the left edge u − 0.5 is below 0 and i0 is −1; clamp makes it 0, repeat 7
    const Axis left = Linear(0, 8);
    CHECK(left.p < 0 && left.i0 == -1 && Clamp(left.i0, 8) == 0);
    CHECK(((left.i0 % 8) + 8) % 8 == 7);
    CHECK(Linear(15, 8).i0 == -1 && Linear(16, 8).i0 == 0);           // the first 16 pixels read column −1 and 0
}

TRACE(byhand_step5_arithmetic)
{
    // the machine: lavapipe on Windows 11, the device vulkaninfo names (claims.out); glslang 16.4.0
    CHECK(In(Page, "GPU, Mesa's lavapipe on Windows 11, `llvmpipe (LLVM 21.1.7, 256 bits)`, at three sizes:"));
    CHECK(In(Claims, "  deviceName        = llvmpipe (LLVM 21.1.7, 256 bits)\n"));
    CHECK(In(Claims, "(Glslang Version: 11:16.4.0)"));
    // Windows only: no Linux command or word left on the page
    CHECK(!In(Page, "Linux") && !std::regex_search(Page, std::regex("\\.sh\\b")) && !In(Page, "./shadertool"));
    // the scripts run shadertool.bat; claims.py ships and so names no maintainer path
    CHECK(In(ReadFile(L + "renders/measure28.py"), "'shadertool.bat'") && In(ReadFile(L + "renders/precision.py"), "'shadertool.bat'"));
    CHECK(!In(ReadFile(L + "renders/claims.py"), "C:/") && !In(ReadFile(L + "renders/.noship"), "claims.py"));
    CHECK(In(Make, "256 x 256: 14239 of 65536 pixels differ, by at most 1 in a channel"));
    CHECK(In(Make, "250 x 250: 6331 of 62500 pixels differ, by at most 1 in a channel"));
    CHECK(In(Make, "171 x 171: 3641 of 29241 pixels differ, by at most 1 in a channel"));
    // the course's GPU rounds a half up: 16.5 to 17 at pixel 16, 239.5 to 240 at pixel 239 (Step 1's row)
    CHECK(Near(Linear(16, 8).value, 16.5, 1e-12) && Near(Linear(239, 8).value, 239.5, 1e-12));
    const auto xs = Row(Make, "== texels.png magnified", "x"), lin = Row(Make, "== texels.png magnified", "linear");
    CHECK(xs.size() > 11 && xs[3] == 16 && lin[3] == 17 && xs[11] == 239 && lin[11] == 240);
    // more than half a texel from the edges, the exact red at pixel x is x + 0.5
    for (int x = 16; x < 240; ++x) CHECK(Near(Linear(x, 8).value, x + 0.5, 1e-9));
    // the Deeper box
    CHECK(In(Precision, "256 x 256: GPU largest 0.000 of a level (0 pixels above 0.002); by hand largest 0.500"));
    CHECK(In(Precision, "256 x 256: largest 0.502 of a level"));
    CHECK(Near(128.0 / 255, 0.502, 0.0005) && 127.0 / 255 < 0.5 && 0.5 < 128.0 / 255);   // a half, to steps of 1/255
    CHECK(In(Precision, "250 x 250: largest 0.561 of a level") && In(Precision, "171 x 171: largest 0.561 of a level"));
    CHECK(224 * 256 == 57344 && In(Precision, "red differs at 7728 of 57344"));
    CHECK(In(Precision, "above the half, x even, by hand stored x+1, GPU stored x+1: 20960"));
    CHECK(In(Precision, "above the half, x odd, by hand stored x+1, GPU stored x+1: 17152"));
    CHECK(In(Precision, "below the half, x even, by hand stored x+0, GPU stored x+1: 48"));
    CHECK(In(Precision, "below the half, x odd, by hand stored x+0, GPU stored x+1: 16"));
    CHECK(In(Precision, "exactly the half, x even, by hand stored x+0, GPU stored x+1: 7664"));
    CHECK(In(Precision, "exactly the half, x odd, by hand stored x+1, GPU stored x+1: 11504"));
    CHECK(20960 + 17152 + 48 + 16 + 7664 + 11504 == 57344);       // the GPU made every one x + 1
    CHECK(7664 + 11504 == 19168 && 20960 + 17152 == 38112 && 48 + 16 == 64);
    CHECK(7664 + 64 == 7728);
    CHECK(Near(0.561 - 0.5, 0.06, 0.0015));
    CHECK(Near(32.0 / 512, 0.0625, 1e-12) && 1 << 8 == 256);
    CHECK(Near(0.5 + 32.0 / 512, 0.5625, 1e-12) && 0.561 <= 0.5625);      // the measured 0.561 fits rounded weights
    CHECK(Near(32.0 / 256, 0.125, 1e-12));                                  // cut to 1/256: up to 0.125 of a level
    // 4 bits, 1/16 steps: a rounded weight is up to 1/32 out (reached), 1 level of the 32; a cut one less than 1/16,
    // under 2 levels. Each of the two stores (the sampler's whole level, the picture's) is within 0.5 when it goes to
    // the nearest level, and under 1 when it may go to either of the two closest (fundamentals.adoc 1755-1759). The
    // largest whole difference is the largest integer within the sum (or under it, for a strict bound).
    auto maxWhole = [](double bound, bool strict) { return strict ? std::ceil(bound) - 1 : std::floor(bound); };
    const double rounded = 32.0 / 32, cut = 32.0 / 16;
    CHECK(maxWhole(rounded + 0.5 + 0.5, false) == 2);           // rounded weights, nearest stores: 2
    CHECK(maxWhole(cut + 0.5 + 0.5, true) == 2);                // cut weights, nearest stores: 2 as well
    CHECK(maxWhole(rounded + 1 + 1, true) == 2);                // rounded weights, either-level stores: 2
    CHECK(maxWhole(cut + 1 + 1, true) == 3);                    // cut weights, either-level stores: 3
    CHECK(In(Quotes, "returns one of the two unsigned binary integer values with exactly b bits which are closest to the "
                     "floating-point value r. Implementations should round to nearest."));
    CHECK(In(Quotes, "where the number of fraction bits retained is specified by VkPhysicalDeviceLimits::subTexelPrecisionBits."));
    CHECK(In(Quotes, "Sub-texel values calculated during image sampling will snap to these locations when generating the "
                     "filtered results."));
    CHECK(In(PageFlat, "\"Sub-texel values calculated during image sampling will snap to these [[locations]] when generating "
                       "the filtered results\""));
    CHECK(In(PageFlat, "\"the number of fraction bits retained is specified by\" `subTexelPrecisionBits`"));
    CHECK(In(Claims, "subTexelPrecisionBits                           = 8"));
    CHECK(In(Quotes, "Sub-texel values calculated during image sampling will snap to these locations"));
    CHECK(In(Quotes, "Implementations should round to nearest."));
    CHECK(In(Quotes, "returns one of the two unsigned binary integer values with exactly b bits which are closest"));
    CHECK(In(Quotes, Br("| subTexelPrecisionBits | - | 4 (@(core@)) + 8 (@(limit2022@), @(limit1_4@)) | min")));
    CHECK(In(Quotes, ":limit1_4: Vulkan 1.4"));
    CHECK(In(Spec, "texel (i, j) = rgb(16 + 32 i, 16 + 32 j, 96)"));
}

TRACE(byhand_step6_no_half)
{
    CHECK(In(Make, "65212 of 65536 pixels differ, by at most 16; red along row 100:"));
    const std::string H = "== the same by hand without the half-texel shift";
    const auto xs = Row(Make, H, "x"), gpu = Row(Make, H, "GPU"), no = Row(Make, H, "no");
    CHECK(xs.size() == 4 && gpu.size() == 4);
    // "no shift" is two words: Row reads "shift" as the name's end, so read the row by hand
    const std::string line = Make.substr(Make.find("  no shift"), 40);
    std::istringstream w(line.substr(std::string("  no shift").size()));
    std::vector<double> ns;
    double v;
    while (w >> v) ns.push_back(v);
    CHECK(ns.size() == 4);
    for (size_t k = 0; k < ns.size() && k < gpu.size() && k < xs.size(); ++k) {
        CHECK(ns[k] - gpu[k] == 15 || ns[k] - gpu[k] == 16);                     // 15 or 16 once stored
        const int x = static_cast<int>(xs[k]);
        CHECK(Near(Linear(x, 8, 256, 0.0).value - Linear(x, 8).value, 16.0, 1e-9));   // 16 levels too high, exactly
        CHECK(Near(Linear(x, 8, 256, 0.0).value, Linear(x + 16, 8).value, 1e-9));     // the colour 16 pixels on
    }
    (void)no;
}

TRACE(byhand_step7_floor)
{
    CHECK(In(Quotes, "If λ is less than or equal to zero, the texture is said to be magnified, and the filter mode within a "
                     "mip level is selected by the magFilter in the sampler. If λ is greater than zero, the texture is said to "
                     "be minified, and the filter mode within a mip level is selected by the minFilter in the sampler."));
    CHECK(In(PageFlat, "\"If λ is less than or equal to zero, the texture is said to be magnified, and the filter mode within "
                       "a mip level is selected by the magFilter in the sampler. If λ is greater than zero, the texture is said "
                       "to be minified, and the filter mode within a mip level is selected by the minFilter\""));
    // checks.png: a checkerboard of 4-texel squares, the two greys 30 and 230
    CHECK(In(Claims, "64 x 64 texels; colours: rgb(30, 30, 30): 2048, rgb(230, 230, 230): 2048"));
    CHECK(In(Claims, "row 0, run lengths: 4 4 4 4 4 4 4 4 4 4 4 4 4 4 4 4\n"));
    CHECK(In(Claims, "texels that are not 230 where x/4 + y/4 is even and 30 where it is odd: 0\n"));
    CHECK(ReadFile(C + "shader-specs/checks.png") == ReadFile(L + "renders/checks.png"));   // measure28.py's copy
    // the five samplers' options, as make.out ran them
    CHECK(In(Make, "nearest        --filter nearest --no-mips"));
    CHECK(In(Make, "linear-nomips  --filter linear --no-mips"));
    CHECK(In(Make, "trilinear      --filter linear "));
    CHECK(In(Make, "anisotropy16   --filter linear --anisotropy 16"));
    CHECK(In(Make, "magnearest     --mag-filter nearest --min-filter linear --mip-filter linear"));
    // the five lines as the page gives them, typed from a folder laid out as the course's: each picture is the run above's
    CHECK(In(Page, "At a command prompt in your course folder, draw it with each sampler; each line\nwrites `floor.png` "
                   "there, so open it after each one:"));
    // each of the page's five lines, whole, with the options make.out's rows ran; measure28.py types the page's own
    // lines (read from lesson.md), five of them, and each drew its row's picture
    const std::string head = "\nshadertool.bat --file lessons/renders/28/floor.frag --headless --out floor.png --size 256 256 "
                             "--texture shader-specs/checks.png ";
    CHECK(In(Page, head + "--filter nearest --no-mips\n"));
    CHECK(In(Page, head + "--filter linear --no-mips\n"));
    CHECK(In(Page, head + "--mag-filter nearest --min-filter linear --mip-filter linear\n"));
    CHECK(In(Page, head + "--filter linear\n"));
    CHECK(In(Page, head + "--filter linear --anisotropy 16\n"));
    CHECK(In(ReadFile(L + "renders/measure28.py"), "(HERE.parent / 'lesson.md').read_text(encoding='utf-8').splitlines() if l.startswith(PREFIX)"));
    CHECK(In(Make, "  lines on the page: 5\n"));
    for (const char* name : {"nearest       ", "linear-nomips ", "magnearest    ", "trilinear     ", "anisotropy16  "})
        CHECK(In(Make, std::string("  ") + name + " exit code 0; the same picture: yes\n"));
    // shadertool's --filter sets the mip filter too, so --filter linear is linear between levels (its src/shadertool.cpp)
    CHECK(In(ReadFile(C + "shadertool/src/shadertool.cpp"),
             "const std::string& mipName = sampling.mip.empty() ? sampling.filter : sampling.mip;"));
}

TRACE(byhand_step8_spread)
{
    // half the pixels at 30 and half at 230: mean 130, standard deviation 100
    const double mean = (30.0 + 230.0) / 2, sd = std::sqrt(((30 - mean) * (30 - mean) + (230 - mean) * (230 - mean)) / 2);
    CHECK(mean == 130.0 && Near(sd, 100.0, 1e-12));
    CHECK(In(Make, "of the rows near the horizon (rows 116 to 123) and of rows near the bottom (rows 224 to 255)"));
    CHECK(123 - 116 + 1 == 8 && 255 - 224 + 1 == 32);                    // eight rows and the bottom 32
    CHECK(In(Make, "--filter nearest --no-mips                                 far  100.0   near  100.0"));
    CHECK(In(Make, "--filter linear --no-mips                                  far   74.3   near   83.4"));
    CHECK(In(Make, "--filter linear                                            far    0.0   near   83.4"));
    CHECK(In(Make, "--filter linear --anisotropy 16                            far    6.5   near   83.4"));
    CHECK(In(Make, "--mag-filter nearest --min-filter linear --mip-filter linear far    0.0   near  100.0"));
    CHECK(In(ReadFile(L + "renders/measure28.py"), "v = [sum(im.getpixel((x, y))) / 3"));   // brightness: mean of r, g, b
    CHECK(In(ReadFile(L + "renders/measure28.py"), "statistics.pstdev(v)"));
}

TRACE(byhand_step9_anisotropy)
{
    CHECK(In(Quotes, "The particular scheme for anisotropic texture filtering is implementation-dependent."));
    CHECK(In(Claims, "maxSamplerAnisotropy                            = 16"));
    CHECK(In(Claims, "samplerAnisotropy                       = true"));
    // the Deeper box
    CHECK(In(Quotes, "The result is 1.0 if the comparison evaluates to true, and 0.0 otherwise."));
    CHECK(In(Quotes, "a component-wise minimum or maximum, respectively, of the components of the set of texels with "
                     "non-zero weights."));
    CHECK(In(Quotes, "[[VUID-VkSamplerCreateInfo-pNext-06726]] If the <<features-samplerFilterMinmax, "
                     "samplerFilterMinmax>> feature is not enabled"));
    CHECK(In(Quotes, "operation is an OpImage*Dref* instruction"));
    CHECK(In(Claims, "vec4(texture(u_shadow, vec3(v_uv, 0.5))): OpImageSampleDrefImplicitLod"));   // sampler2DShadow
    CHECK(In(Quotes, "magFilter or minFilter equal to VK_FILTER_LINEAR and reductionMode equal to either "
                     "VK_SAMPLER_REDUCTION_MODE_MIN or VK_SAMPLER_REDUCTION_MODE_MAX is used to sample a VkImageView "
                     "as a result of this command, then the image view's <<resources-image-view-format-features,format "
                     "features>> must contain VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_MINMAX_BIT"));
    const std::string hdr = ReadFile(C + "frg/include/Resources/Sampler.hpp");
    CHECK(In(hdr, Br("bool        compareEnable@(false@);")));
    CHECK(In(hdr, "std::vector<void*>   extensionStructs;        ///< VkSamplerReductionModeCreateInfo"));
    CHECK(!In(hdr, "FilterMinmax") && !In(ReadFile(C + "frg/include/Devices/Device.hpp"), "SetSamplerFilterMinmax"));
    CHECK(In(ReadFile(C + "frg/include/Devices/Device.hpp"), "AddExtensionStruct"));
}

TRACE(byhand_step11_formula)
{
    // the table: p is −0.5 at the left edge and 7.5 at the right
    CHECK(0.0 * 8 - 0.5 == -0.5 && 1.0 * 8 - 0.5 == 7.5);
    // the floor bullet: p = −0.42 at pixel 2; floor −1, a conversion to int 0, and then a negative weight
    const Axis two = Linear(2, 8);
    CHECK(Near(two.p, -0.421875, 1e-12) && two.i0 == -1 && static_cast<int>(two.p) == 0);
    CHECK(two.p - static_cast<int>(two.p) < 0);
    // the clamp: −1 and one past the last are the address mode's; w − 1 is the last
    CHECK(Linear(250, 8).i1 == 8 && Clamp(8, 8) == 7 && Clamp(-1, 8) == 0);
    // (40, 210) and (210, 40): α and β differ
    CHECK(Near(Linear(40, 8).a, 0.765625, 1e-12) && Near(Linear(210, 8).a, 0.078125, 1e-12));
}

TRACE(byhand_step12_questions)
{
    // Question 1: pixel (100, 100), α
    const Axis q1 = Linear(100, 8);
    CHECK(Near(100.5 / 32, 3.140625, 1e-12) && Near(q1.p, 2.640625, 1e-12) && q1.i0 == 2 && q1.i1 == 3);
    CHECK(Near(q1.a, 0.640625, 1e-12) && Near(q1.a, 0.6406, 0.005));
    CHECK(Near(80 * (1 - q1.a) + 112 * q1.a, 100.5, 1e-9) && RoundHalfUp(100.5) == 101);
    CHECK(In(Spec, "pixel 100 100 rgb 101 101 96 tol 1\ntitle Inside the image, both channels are blended"));
    const Axis q1n = Linear(100, 8, 256, 0.0);
    CHECK(Near(q1n.a, 0.140625, 1e-12) && q1n.i0 == 3 && Near(q1n.value, 116.5, 1e-9));
    CHECK(Near(1 - q1.a, 0.359, 0.0005) && Near(80 * q1.a + 112 * (1 - q1.a), 91.5, 1e-9));
    // Question 2: texels-6x4.png, red at (100, 100)
    const Axis q2 = Linear(100, 6), q2g = Linear(100, 4);
    CHECK(Near(100.5 / 256 * 6, 2.35546875, 1e-12) && Near(q2.p, 1.85546875, 1e-12) && q2.i0 == 1 && q2.i1 == 2);
    CHECK(Near(q2.a, 0.855, 0.0005) && Near(1 - q2.a, 0.145, 0.0005));
    CHECK(Near(q2.value, 75.375, 1e-9) && Near(16 + 32 * 1.85546875, 75.375, 1e-12) && Near(q2.value, 75.375, 0.6));
    CHECK(Near(q2g.p, 1.0703, 0.00005) && Near(q2g.value, 50.25, 1e-9));
    CHECK(In(Spec64, "pixel 100 100 rgb 75 50 96 tol 1"));
    CHECK(In(Run("size.x and size.y swapped"), "6x4: 0 of 1 passing, (100, 100) (50, 75, 96)"));
    CHECK(Near(Linear(100, 8).p, 2.64, 0.001) && Near(Linear(100, 8).value, 100.5, 1e-9));   // a hard-coded 8
    CHECK(Near(Linear(100, 6, 256, 0.0).value, 91.375, 1e-9));
    // Question 3: (40, 210), green mixed down with α
    const Axis q3a = Linear(40, 8), q3b = Linear(210, 8);
    CHECK(Near(210.5 / 32, 6.578125, 1e-12) && Near(q3b.p, 6.078125, 1e-12) && q3b.i0 == 6 && q3b.i1 == 7);
    CHECK(Channel(6) == 208 && Channel(7) == 240);
    CHECK(Near(208 + 32 * q3b.a, 210.5, 1e-9) && Near(208 + 32 * q3a.a, 232.5, 1e-9));
    CHECK(In(Spec, "pixel 40 210 rgb 41 211 96 tol 1\ntitle Near the left, far down"));
    CHECK(In(Run("the mix down with the x weight"), "(40, 210) (41, 233, 96)"));
    CHECK(233 - 211 == 22 && Near(q3a.value, 40.5, 1e-9));
    // Question 4: (5, 100), α before the clamp
    const Axis q4 = Linear(5, 8);
    CHECK(Near(5.5 / 32, 0.171875, 1e-12) && Near(q4.p, -0.328125, 1e-12) && q4.i0 == -1 && q4.i1 == 0);
    CHECK(Near(q4.a, 0.671875, 1e-12) && Near(q4.a, 0.6719, 0.005) && q4.value == 16.0);
    CHECK(Near(1 - q4.a, 0.328, 0.0005));
    CHECK(Near(0 * (1 - q4.a) + 16 * q4.a, 10.75, 1e-9) && Near(1 - q4.a, 0.33, 0.005) && Near(q4.a, 0.67, 0.005));
    CHECK(In(Run("the first texel not clamped"), "(5, 100) (11, 68, 64)"));
    CHECK(Near(16 * (1 - q4.p) + 48 * q4.p, 5.5, 1e-9) && Near(16 - 0.328125 * 32, 5.5, 1e-9));   // int(): columns 0, 1
    CHECK(In(Run("int() in place of floor"), "(5, 100) (5, 101, 96)"));
    CHECK(Near(240 * (1 - q4.a) + 16 * q4.a, 89.5, 1e-9));
    CHECK(In(Run("repeat in place of clamp"), "(5, 100) (90, 101, 96)"));
    CHECK(In(Spec, "pixel 5 100 rgb 16 101 96 tol 1\ntitle The first half texel holds the edge colour"));
    // Question 5: (250, 100), i1 before the clamp
    const Axis q5 = Linear(250, 8);
    CHECK(Near(250.5 / 32, 7.828125, 1e-12) && Near(q5.p, 7.328125, 1e-12) && q5.i0 == 7 && q5.i1 == 8);
    CHECK(q5.value == 240.0 && Near(240 * (1 - 0.328125), 161.25, 1e-9));
    CHECK(In(Run("the second texel not clamped"), "(250, 100) (161, 68, 64)"));
    CHECK(In(Run("clamped to size, not size - 1"), "(250, 100) (161, 68, 64)"));
    CHECK(In(Spec, "pixel 250 100 rgb 240 101 96 tol 1\ntitle So does the last"));
    // Question 6: (48, 100) without the half
    const Axis q6 = Linear(48, 8, 256, 0.0), q6h = Linear(48, 8);
    CHECK(Near(48.5 / 32, 1.515625, 1e-12) && Near(q6.a, 0.515625, 1e-12) && Near(q6.a, 0.5156, 0.005));
    CHECK(Near(q6.value, 64.5, 1e-9) && Near(q6h.p, 1.015625, 1e-12) && Near(q6h.a, 0.015625, 1e-12));
    CHECK(Near(q6h.value, 48.5, 1e-9) && RoundHalfUp(48.5) == 49);
    const auto xs = Row(Make, "== the same by hand without", "x"), gpu = Row(Make, "== the same by hand without", "GPU");
    CHECK(xs.size() > 1 && xs[1] == 48 && gpu[1] == 49 && In(Make, "  no shift     32   64   96  129"));
}

TRACE(byhand_step13_answer_and_mistakes)
{
    const std::string a = Run("the answer");
    CHECK(In(a, "13 of 13 passing;  6x4: 1 of 1 passing, (100, 100) (75, 50, 96)"));
    CHECK(In(a, "against the GPU's own linear filter: 14239 of 65536 pixels differ, by at most 1"));
    struct M { const char* run; const char* counts; const char* pixel; };
    const M ms[] = {
        {"no half texel: p = v_uv * size", "5 of 13 passing;  6x4: 0 of 1", "(100, 100) (117, 117, 96)"},
        {"int() in place of floor", "10 of 13 passing;  6x4: 1 of 1", "(5, 100) (5, "},
        {"the first texel not clamped", "10 of 13 passing;  6x4: 1 of 1", "(5, 100) (11, "},
        {"the second texel not clamped", "10 of 13 passing;  6x4: 1 of 1", "(250, 100) (161, "},
        {"clamped to size, not size - 1", "10 of 13 passing;  6x4: 1 of 1", "(250, 100) (161, "},
        {"the mix down with the x weight", "10 of 13 passing;  6x4: 0 of 1", "(40, 210) (41, 233, "},
        {"every weight from the other axis", "9 of 13 passing;  6x4: 0 of 1", "(40, 210) (18, 233, 96)"},
        {"top-right and bottom-left swapped", "9 of 13 passing;  6x4: 0 of 1", "(40, 210) (18, 233, 96)"},
        {"the weights the wrong way round", "6 of 13 passing;  6x4: 0 of 1", "(100, 100) (92, 92, 96)"},
        {"one texel only, no mixes", "6 of 13 passing;  6x4: 0 of 1", "(100, 100) (80, 80, 96)"},
        {"texture() with the bound sampler", "5 of 13 passing;  6x4: 0 of 1", "FAILED  No filtered sample is used"},
        {"repeat in place of clamp", "7 of 13 passing;  6x4: 1 of 1", "(5, 100) (90, "},
        {"a hard-coded 8", "12 of 13 passing;  6x4: 0 of 1 passing, (100, 100) (101, 101, 96)",
         "FAILED  The shader asks the texture its size"},
        {"size.x and size.y swapped", "13 of 13 passing;  6x4: 0 of 1 passing, (100, 100) (50, 75, 96)",
         "against the GPU's own linear filter: 14239 of 65536 pixels differ, by at most 1"},
    };
    for (const M& m : ms) {
        const std::string r = Run(m.run);
        CHECK(!r.empty() && In(r, m.counts) && In(r, m.pixel));
    }
    CHECK(In(Variants, "== every weight from the other axis, against top-right and bottom-left swapped, the whole picture\n"
                       "  700 of 65536 pixels differ, by at most 1"));
    CHECK(Channel(2) == 80);                                   // one texel only: column 2 at (100, 100)
    CHECK(In(Run("a hard-coded 8"), "against the GPU's own linear filter: 14239 of 65536 pixels differ, by at most 1"));
}

TRACE(byhand_step14_tests_table)
{
    // the table's pixels, as the spec reads them, and what the model gives there
    CHECK(In(Spec, "pixel 210 40 rgb 211 41 96 tol 1\ntitle Near the right, high up"));
    CHECK(In(Spec, "pixel 100 5 rgb 101 16 96 tol 1\ntitle The top edge too"));
    CHECK(In(Spec, "pixel 100 250 rgb 101 240 96 tol 1\ntitle And the bottom"));
    CHECK(In(Spec, "pixel 3 3 rgb 16 16 96 tol 1\ntitle The top-left corner is the first texel"));
    CHECK(In(Spec, "pixel 252 252 rgb 240 240 96 tol 1\ntitle The bottom-right corner is the last"));
    CHECK(In(Spec, "requires OpImageFetch\ntitle The texels are read by number"));
    CHECK(In(Spec, "requires OpImageQuerySizeLod\ntitle The shader asks the texture its size"));
    CHECK(In(Spec, "forbids OpImageSampleImplicitLod\ntitle No filtered sample is used"));
    CHECK(In(Spec, "forbids OpImageSampleExplicitLod\ntitle Not even an explicit-level sample"));
    // what each read compiles to: Step 13's "a texel fetch, a size query, and neither of the instructions ... become"
    CHECK(In(Claims, "texture(u_tex, v_uv): OpImageSampleImplicitLod"));
    CHECK(In(Claims, "textureLod(u_tex, v_uv, 0.0): OpImageSampleExplicitLod"));
    CHECK(In(Claims, "texelFetch(u_tex, ivec2(1, 2), 0): OpImage OpImageFetch"));
    CHECK(In(Claims, "vec4(textureSize(u_tex, 0), 0.0, 1.0): OpImage OpImageQuerySizeLod"));
    CHECK(In(Spec, "render size 256 256"));
    CHECK(In(Spec, "texture texels.png filter nearest nomips address clamp clamp"));          // the bound sampler: nearest
    CHECK(In(Spec64, "texture texels-6x4.png filter nearest nomips address clamp clamp"));
    CHECK(Linear(5, 8).value == 16 && Linear(250, 8).value == 240 && Linear(3, 8).value == 16 && Linear(252, 8).value == 240);
    CHECK(Near(Linear(40, 8).a, 0.77, 0.005) && Near(Linear(210, 8).a, 0.08, 0.005));
    CHECK(RoundHalfUp(Linear(40, 8).value) == 41 && RoundHalfUp(Linear(210, 8).value) == 211);
    int pixels = 0, checks = 0;
    std::istringstream s(Spec);
    std::string line;
    while (std::getline(s, line)) {
        if (line.rfind("pixel ", 0) == 0) ++pixels;
        if (line.rfind("pixel ", 0) == 0 || line.rfind("requires ", 0) == 0 || line.rfind("forbids ", 0) == 0) ++checks;
    }
    CHECK(pixels == 9 && checks == 13);                        // thirteen checks, nine of them pixels
}

TRACE(byhand_other_lessons)
{
    // every claim the page makes about another lesson, found inside the step it cites (C4.3, C4.4)
    const std::string B = FRGP_REPO "/reference/lessons/";
    CHECK(Says(StepText("26", 1), "a texel is one element of an image, as"));                       // texel
    CHECK(Says(StepText("26", 1), Br("@(@(mip levels|")) && Says(StepText("26", 1), "halvings"));           // mip level
    CHECK(Says(StepText("26", 1), "the full picture, then each halving"));                                   // level 0 too
    CHECK(Says(StepText("26", 10), Br("@(@(sampler|")) && Says(StepText("26", 10), "It holds no image data"));
    CHECK(Says(StepText("26", 10), "*Anisotropic filtering*") && Says(StepText("26", 10), "`samplerAnisotropy`"));
    CHECK(Says(StepText("26", 21), "DeviceBuilder& SetSamplerAnisotropy(bool enabled);"));
    CHECK(Says(StepText("26", 22), "A `SamplerDesc` describes a sampler") && Says(StepText("26", 22), "fifteen setters of `SamplerBuilder`"));
    const std::string s26 = ReadFile(B + "26/answer/src/Resources/Sampler.cpp");
    const size_t a22 = s26.find("//@@ step 22"), a23 = s26.find("//@@ step 23");
    CHECK(a22 != std::string::npos && a23 != std::string::npos);
    const std::string step22 = s26.substr(a22, a23 - a22);
    CHECK(In(step22, "SamplerBuilder& SamplerBuilder::SetMagFilter(Filter filter)"));
    CHECK(In(step22, "SamplerBuilder& SamplerBuilder::SetMinFilter(Filter filter)"));
    CHECK(Says(StepText("26", 23), "std::vector<std::string> MissingSamplerSupport("));
    CHECK(Says(StepText("26", 24), "Core::Result<Sampler> Build(const Devices::Device& device) const;"));
    CHECK(Says(StepText("26", 24), "FeatureUnsupported: this device was made without SetSamplerAnisotropy(true)"));
    CHECK(Says(StepText("27", 1), "rgb(16 + 32 i, 16 + 32 j, 96)") && Says(StepText("27", 1), "is at (i + 0.5)/8"));
    CHECK(Says(StepText("27", 1), "calls them (s, t)") && Says(StepText("27", 1), "the column is `floor(s * 8)`"));
    CHECK(Says(StepText("27", 1), "`texture(u_tex, uv)` reads it at `uv`"));
    CHECK(Says(StepText("27", 2), "*Linear filtering*") && Says(StepText("27", 2), "*Repeat* makes\ncolumn -1 the far side's column 7"));
    CHECK(Says(StepText("27", 2), "@terminal renders/make.out 22-23"));                           // measured
    CHECK(Says(StepText("27", 3), "`v_uv`\nruns from (0, 0) at the top-left corner of the picture to (1, 1) at the bottom right"));
    CHECK(Says(StepText("27", 4), Br("@(@(address mode|")) && Says(StepText("27", 4), "set per axis"));
    CHECK(Says(StepText("27", 6), "`texelFetch(u_tex, ivec2(i, j), 0)` reads texel (i, j) of mip level 0"));
    CHECK(Says(StepText("27", 6), "no address\nmode") && Says(StepText("27", 6), "`textureSize(u_tex, 0)` gives the size"));
    CHECK(Says(StepText("27", 6), "calls such a number out\nof bounds, and says an application must not read there"));
    CHECK(Says(StepText("02", 2), "`layout(location = 0) out vec4 out_color;` | an output: four numbers the shader hands on"));
    CHECK(Says(StepText("02", 6), "SPIR-V is the binary form a shader is compiled to for Vulkan"));
    CHECK(Says(StepText("03", 8), "`clamp(x, low, high)` gives `x` kept between `low` and `high`"));
    CHECK(Says(StepText("04", 5), "| `mix(a, b, t)` | `a * (1 - t) + b * t`"));
    CHECK(Says(StepText("04", 6), "the first centre is at 0.5"));
    CHECK(Says(StepText("04", 6), "one of the 256 values a channel's byte holds"));
    CHECK(Says(StepText("07", 2), "`floor(x)` is the whole number\nat or below `x`"));
    CHECK(Says(StepText("07", 4), Br("@(@(derivative|")) && Says(StepText("07", 4), "two by two neighbouring pixels"));
    CHECK(Says(StepText("10", 30), "DeviceBuilder::AddExtensionStruct") && Says(StepText("10", 30), "merged into that one"));
    CHECK(Says(StepText("14", 8), "`ivec2(3, -1)` holds the `int`s 3 and -1") && Says(StepText("14", 8), "rounds towards zero"));
    CHECK(Says(StepText("17", 7), Br("@(@(descriptor|")) && Says(StepText("17", 7), "a set number and a binding number"));
    CHECK(Says(StepText("29", 2), "λ is 0 at one texel a pixel, 1 at two"));                                // λ's example
    CHECK(Says(StepText("07", 6), "`textureLod` (you give the level)"));                                    // textureLod
    CHECK(Says(StepText("27", 9), "layout(push_constant) uniform PC") && Says(StepText("27", 9),
          "layout(set = 0, binding = 0) uniform sampler2D u_tex;"));                                       // 27's declarations
    CHECK(Says(StepText("27", 2), "A *full-screen pass* is one draw that covers the whole picture"));        // floor.frag's comment
    CHECK(Says(StepText("29", 2), "How fast the coordinate moves") && Says(StepText("29", 3), "The GPU's λ, measured"));
    CHECK(In(ReadFile(B + "29/lesson.md"), "title: Mipmaps and LOD selection"));
    CHECK(In(ReadFile(B + "30/lesson.md"), "title: Descriptors in practice"));
    CHECK(In(ReadFile(B + "31/lesson.md"), "title: Descriptor writing and update"));
    CHECK(!ReadFile(FRGP_REPO "/reference/fixits/27a/page.md").empty());                                    // the warm-up's fixit
}
