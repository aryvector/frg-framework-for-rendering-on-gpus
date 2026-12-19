// Lesson 19's checks for maintainer/tools/traces.py 19. A shader lesson: its code blocks are GLSL, a formula and shell
// commands, which renders/variants.py lists in NOT_CODE. What this file checks:
//   byhand_blocks_are_the_files: each GLSL block on the page is, character for character, a file that was compiled and
//     run against both specs (shaders/step-10.frag, and Step 10's declarations as turn/variants.py ran them); each
//     command names a spec that exists; each @terminal range shows the lines the page's text says it shows.
//   the other byhand_ traces: every number the page works out by arithmetic, from the page's own formulas and GLSL's
//     definitions, and every measured number and pass count the page quotes, against renders/make.out,
//     turn/variants.out, turn/layouts.out and the two specs.
#include "trace_support.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace {
const std::string L = FRGP_REPO "/reference/lessons/19/";
const std::string C = FRGP_REPO "/course/";

std::string ReadFile(const std::string& path)
{
    std::ifstream f(path);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

std::vector<std::string> Lines(const std::string& text)
{
    std::vector<std::string> v;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) v.push_back(line);
    return v;
}

std::string Trim(std::string s)
{
    while (!s.empty() && (s.back() == '\n' || s.back() == ' ')) s.pop_back();
    while (!s.empty() && s.front() == '\n') s.erase(0, 1);
    return s;
}

// The fenced blocks of lesson.md, each with its lines' trailing spaces dropped.
std::vector<std::string> PageBlocks()
{
    std::vector<std::string> blocks;
    std::string cur;
    bool in = false;
    for (std::string line : Lines(ReadFile(L + "lesson.md"))) {
        if (line.rfind("```", 0) == 0) {
            if (in) blocks.push_back(Trim(cur));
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
bool OnPage(const std::string& text)
{
    for (const auto& b : PageBlocks()) if (b == Trim(text)) return true;
    return false;
}

bool Has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }
bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
double Round(double v, int places) { const double p = std::pow(10.0, places); return std::round(v * p) / p; }
int Store(double v) { return static_cast<int>(std::floor(std::min(std::max(v, 0.0), 1.0) * 255.0 + 0.5)); }   // a UNORM byte
double Clamp01(double v) { return std::min(std::max(v, 0.0), 1.0); }
double X(double column, double width = 320.0) { return (column + 0.5) / width; }   // gl_FragCoord.x over the width

const std::vector<std::string> kMake = Lines(ReadFile(L + "renders/make.out"));
// make.out lines a to b (1-based, as @terminal counts them), joined
std::string MakeLines(int a, int b)
{
    std::string s;
    for (int i = a; i <= b; ++i) s += kMake[i - 1] + "\n";
    return s;
}

// turn/variants.out: for each variant, its pass counts, its failing list and its pixels line.
struct Variant { std::string counts, failing, pixels; };
std::map<std::string, Variant> Variants()
{
    std::map<std::string, Variant> v;
    std::string cur;
    const auto lines = Lines(ReadFile(L + "turn/variants.out"));
    for (size_t i = 0; i < 22; ++i) {                                 // the answer and its ten variants, two lines each
        const std::string& line = lines[i];
        if (line[0] != ' ') {
            cur = Trim(line.substr(0, 32));
            const auto f = line.find("  failing: ");
            std::string counts = line.substr(32, f - 32);
            while (!counts.empty() && counts.front() == ' ') counts.erase(0, 1);
            v[cur].counts = Trim(counts);
            v[cur].failing = line.substr(f + 11);
        } else if (Has(line, "pixels:")) v[cur].pixels = Trim(line.substr(line.find("pixels:")));
    }
    return v;
}
} // namespace

TRACE(byhand_blocks_are_the_files)
{
    // the held answer is shaders/step-10.frag, the file make.py and turn/variants.py run
    const std::string answer = ReadFile(L + "shaders/step-10.frag");
    CHECK(OnPage(answer));
    // Step 10's declarations: the given file turn/variants.py ran (its first part, with the answer's #extension line
    // added after #version), which passes 7 of 7 and 1 of 1
    std::string given = ReadFile(L + "turn/variants/the_given_declarations_with_the_answer_main.frag");
    given = given.substr(0, given.find("void main()"));
    const std::string ext = "#extension GL_KHR_shader_subgroup_arithmetic : require   // for subgroupAdd; basic comes with it\n";
    CHECK(Has(given, ext));
    given.erase(given.find(ext), ext.size());
    CHECK(OnPage(given));
    CHECK(ReadFile(L + "turn/variants/the_given_declarations_with_the_answer_main.frag").substr(
              ReadFile(L + "turn/variants/the_given_declarations_with_the_answer_main.frag").find("void main()")) ==
          answer.substr(answer.find("void main()")));
    CHECK(Has(ReadFile(L + "turn/variants.out"), "the given declarations, answer main  7 of 7 passing.  narrow: 1 of 1 passing.  failing: []"));
    // the commands: both specs exist, and each command is on the page
    CHECK(OnPage("shadertool.bat --file yours.frag --check shader-specs/lesson19.spec --verbose\n"
                 "shadertool.bat --file yours.frag --check shader-specs/lesson19-narrow.spec --verbose"));
    CHECK(OnPage("shadertool.bat --file yours.frag --check shader-specs/lesson19.spec --verbose"));
    CHECK(OnPage("shadertool.bat --file yours.frag --check shader-specs/lesson19-narrow.spec --verbose"));
    CHECK(!ReadFile(C + "shader-specs/lesson19.spec").empty() && !ReadFile(C + "shader-specs/lesson19-narrow.spec").empty());
    // the @terminal ranges show what the text around them says
    const std::string md = ReadFile(L + "lesson.md");
    for (const char* r : {"1-4", "6-12", "14-16", "17-18", "19-21", "22-30", "37-40", "13-13", "31-36"})
        CHECK(Has(md, std::string("@terminal renders/make.out ") + r + "\n"));
    CHECK(kMake[0].rfind("device:", 0) == 0 && kMake[3].rfind("subgroup ops:", 0) == 0);     // 1-4: --info
    CHECK(kMake[5].rfind("subgroupSupportedStages", 0) == 0 && kMake[11].rfind("maxSubgroupSize", 0) == 0);   // 6-12
    CHECK(kMake[12].rfind("step-10.frag, compiled as shadertool does", 0) == 0);                // 13
    CHECK(kMake[14].rfind("ERROR:", 0) == 0 && kMake[15] == "GL_KHR_shader_subgroup_arithmetic"); // 15-16 (14 its heading)
    CHECK(kMake[16].rfind("gl_SubgroupInvocationID, row 100", 0) == 0 && kMake[17].rfind("gl_SubgroupInvocationID, row 101", 0) == 0);
    CHECK(kMake[18] == "pixels by active lanes in their subgroup:" && kMake[20].rfind("pixels in a subgroup with fewer", 0) == 0);
    CHECK(kMake[21].rfind("far corners at 1.9", 0) == 0 && kMake[29].rfind("far corners at 10", 0) == 0);
    CHECK(kMake[30].rfind("== LP_NATIVE_VECTOR_WIDTH=512", 0) == 0 && Has(kMake[35], "exited with 3221225477"));
    CHECK(kMake[36].rfind("pixels that differ", 0) == 0 && kMake[39].rfind("    [(0, 1)", 0) == 0);
}

TRACE(byhand_step1_add_figure)
{
    // the add figure: x for pixels 80 to 83 of a picture 320 wide, two rows; lanes 0 to 3 are 80, 81, 80, 81
    CHECK(Round(X(80), 4) == 0.2516 && Round(X(81), 4) == 0.2547 && Round(X(82), 4) == 0.2578 && Round(X(83), 4) == 0.2609);
    const double sum = 2 * (X(80) + X(81) + X(82) + X(83));
    CHECK(Near(sum, 2.05, 1e-12));
    CHECK(Round(sum / 8, 3) == 0.256);
    // the lane order the figure uses (0, 1, 0, 1 / 4, 5, 4, 5 across... ) is Step 3's: row 100 reads 0 1 4 5, row 101 2 3 6 7
    CHECK(kMake[16] == "gl_SubgroupInvocationID, row 100 x 160 to 167: [0, 1, 4, 5, 0, 1, 4, 5]");
    CHECK(kMake[17] == "gl_SubgroupInvocationID, row 101 x 160 to 167: [2, 3, 6, 7, 2, 3, 6, 7]");
    // the figure's eight values are, lane by lane, columns 80 81 80 81 82 83 82 83
    const std::string d = ReadFile(L + "diagrams.py");
    CHECK(Has(d, "xs = ['0.2516', '0.2547', '0.2516', '0.2547', '0.2578', '0.2609', '0.2578', '0.2609']"));
}

TRACE(byhand_step2_operations)
{
    CHECK(kMake[0] == "device: llvmpipe (LLVM 21.1.7, 256 bits)");
    CHECK(kMake[2] == "subgroup size: 8");
    CHECK(kMake[3] == "subgroup ops: basic vote arithmetic ballot shuffle shuffle_relative clustered quad");   // all eight
    // the stages: fragment, compute, task and mesh, not vertex; smallest and largest both 8
    const std::string stages = MakeLines(6, 10);
    CHECK(Has(stages, "count = 4") && Has(stages, "FRAGMENT") && Has(stages, "COMPUTE") && Has(stages, "TASK") && Has(stages, "MESH"));
    CHECK(!Has(stages, "VERTEX"));
    CHECK(kMake[10] == "minSubgroupSize = 8" && kMake[11] == "maxSubgroupSize = 8");
    // the extension left out: glslang names the function and the extension
    CHECK(Has(kMake[14], "'subgroupAdd' : required extension not requested"));
    // Lesson 06, Step 4's table: Basic is bit 0, Quad the last of bits 4 to 7
    const std::string l06 = ReadFile(FRGP_REPO "/reference/lessons/06/lesson.md");
    CHECK(Has(l06, "| 0 | 1 | `Basic` |") && Has(l06, "| 4 to 7 | 16 to 128 | `Shuffle`, `ShuffleRelative`, `Clustered`, `Quad` |"));
    CHECK(Has(l06, "## Step 4 · A set of bits deserves a type"));
    // Lesson 18, Step 2's words on #extension, which the page repeats
    CHECK(Has(ReadFile(FRGP_REPO "/reference/lessons/18/lesson.md"), "`require` makes the compiler stop with an error if it does not"));
}

TRACE(byhand_step3_lanes)
{
    // the groups figure's lane numbers are the measured ones: [[0, 1, 4, 5], [2, 3, 6, 7]]
    CHECK(Has(ReadFile(L + "diagrams.py"), "ids = [[0, 1, 4, 5], [2, 3, 6, 7]]"));
    CHECK(Has(ReadFile(L + "turn/variants.out"), "row 100, x 160 to 163: [0, 1, 4, 5]   x 80 to 83: [0, 1, 4, 5]"));
    CHECK(Has(ReadFile(L + "turn/variants.out"), "pixels (80 to 83, 100 to 101) share one subgroup: yes - its active lanes: 8 - its neighbours differ: yes"));
}

TRACE(byhand_step4_partfull)
{
    // 1: 40, 2: 108, ..., 8: 62728; part-full 1 to 7 of 8
    const int counts[9] = {0, 40, 108, 117, 216, 200, 318, 273, 62728};
    CHECK(kMake[19] == "    1: 40, 2: 108, 3: 117, 4: 216, 5: 200, 6: 318, 7: 273, 8: 62728");
    int part = 0;
    for (int k = 1; k <= 7; ++k) part += counts[k];
    CHECK(part == 1272);
    CHECK(part + counts[8] == 64000 && 320 * 200 == 64000);
    CHECK(kMake[20] == "pixels in a subgroup with fewer than 8 lanes: 1272 of 64000");
    // the Deeper box: the corner sweep
    CHECK(Has(kMake[21], "1.9: 264 part-full"));
    CHECK(Has(kMake[22], "2.1: 1152 part-full") && kMake[23] == "    nearest the long edge: 216; nearest the two lines from the corner: 936");
    CHECK(216 + 936 == 1152);
    CHECK(Has(kMake[24], "at 3: 1272 part-full") && Has(kMake[25], "long edge: 0;"));
    CHECK(Has(kMake[26], "4.5: 1832 part-full") && Has(kMake[27], "long edge: 0;"));
    CHECK(kMake[28] == "far corners at 6: 0 part-full pixels" && kMake[29] == "far corners at 10: 0 part-full pixels");
    // clip space: corners (-1,-1), (3,-1), (-1,3); long edge x + y = 2 meets x = 2 at (2, 0) and y = 2 at (0, 2)
    CHECK(3 + -1 == 2 && -1 + 3 == 2 && 2 + 0 == 2 && 0 + 2 == 2);
    // Lesson 18, Step 2 gives those corners
    CHECK(Has(ReadFile(FRGP_REPO "/reference/lessons/18/lesson.md"), "puts the three in clip space at (-1, -1), (3, -1) and (-1, 3)"));
    // the helpers box: 40 pixels counted 1
    CHECK(counts[1] == 40);
}

TRACE(byhand_step5_counts)
{
    CHECK(kMake[36] == "pixels that differ, divided by subgroupAdd(1.0) or by gl_SubgroupSize: 1264");
    CHECK(kMake[37] == "    all in part-full subgroups: yes");
    CHECK(kMake[38] == "part-full pixels that come out the same either way: 8");
    CHECK(1272 - 1264 == 8);
    // "at the left edge": the eight are in columns 0 to 3
    CHECK(kMake[39] == "    [(0, 1), (0, 6), (0, 7), (1, 6), (1, 7), (2, 6), (2, 7), (3, 7)]");
}

TRACE(byhand_step8_reduction)
{
    // the formula block, line by line, is what shaders/step-10.frag computes
    const std::string frag = ReadFile(L + "shaders/step-10.frag");
    CHECK(Has(frag, "float x = gl_FragCoord.x / pc.u_resolution.x;"));
    CHECK(Has(frag, "float sum   = subgroupAdd(x);") && Has(frag, "float lanes = subgroupAdd(1.0);"));
    CHECK(Has(frag, "float mean  = sum / lanes;") && Has(frag, "out_color = vec4(mean, mean * 0.5, 1.0 - mean, 1.0);"));
    std::string formula;
    for (const auto& b : PageBlocks()) if (b.rfind("x      = gl_FragCoord.x / W", 0) == 0) formula = b;
    CHECK(Has(formula, "x      = gl_FragCoord.x / W                  this pixel's own value; W = pc.u_resolution.x, 320 in the checks\n"));
    CHECK(Has(formula, "sum    = x[0] + x[1] + ... + x[n-1]          over the n active lanes of its subgroup; every lane gets it\n"));
    CHECK(Has(formula, "n      = 1 + 1 + ... + 1                     the same lanes again, each giving 1\n"));
    CHECK(Has(formula, "mean   = sum / n\n") && Has(formula, "colour = (mean, mean / 2, 1 − mean)"));
    CHECK(Lines(formula).size() == 5);
    CHECK(Has(ReadFile(C + "shader-specs/lesson19.spec"), "render size 320 200"));   // W = 320 in the checks
    // the ramp's ends at 320 wide
    CHECK(Round(X(0), 4) == 0.0016 && Round(X(319), 4) == 0.9984);
    // the mean moves no channel by more than 2 levels
    CHECK(Has(ReadFile(L + "turn/variants.out"), "the answer against the ramp, the largest change in any channel of any pixel: 2 level(s)"));
    // the partfull figure: 6 of 8 lanes, x = 0.6 each
    CHECK(Near(6 * 0.6, 3.6, 1e-12) && Near(3.6 / 6, 0.6, 1e-12) && Near(3.6 / 8, 0.45, 1e-12));
    const std::string d = ReadFile(L + "diagrams.py");
    CHECK(Has(d, "'0.6 six times: 3.6'") && Has(d, "'3.6 / 6 = 0.6: the mean, right'") && Has(d, "'3.6 / 8 = 0.45: too dark'"));
}

TRACE(byhand_step9_questions)
{
    // each @question's answer and tolerance, as the page states them
    const std::string md = ReadFile(L + "lesson.md");
    for (const char* q : {"@question 3 0.1\n", "@question 0.6266 0.0005\n", "@question 5.05 0.005\n", "@question 161 0.5\n",
                          "@question 0.875 0.005\n", "@question 0.625 0.01\n"})
        CHECK(Has(md, q));
    // Q1: column 165 is the second of the block from 164, row 101 the lower row: lane 3; row 101 from 160 reads 2 3 6 7 2 3 6 7
    const int row101[8] = {2, 3, 6, 7, 2, 3, 6, 7};
    CHECK(row101[165 - 160] == 3);
    CHECK(row101[164 - 160] == 2 && row101[167 - 160] == 7);          // the same from 164
    CHECK(4 + (165 - 164) == 5 && std::fabs(5 - 3) > 0.1);            // row by row: 4 to 7 below, 5 is not accepted
    // Q2
    CHECK(Near(X(200), 0.6266, 0.00005));
    CHECK(Near(200.0 / 320, 0.625, 1e-12) && std::fabs(0.625 - 0.6266) > 0.0005);
    CHECK(Round(X(80), 4) == 0.2516);
    // Q3
    const double sum = 2 * (X(200) + X(201) + X(202) + X(203));
    CHECK(200.5 + 201.5 + 202.5 + 203.5 == 808 && Near(sum, 5.05, 1e-12));
    CHECK(Near(2 * 806.0 / 320, 5.0375, 1e-12) && std::fabs(5.0375 - 5.05) > 0.005);
    CHECK(Near(sum / 2, 2.525, 1e-12));
    CHECK(Has(ReadFile(L + "turn/variants.out"), "pixels (200 to 203, 100 to 101) share one subgroup: yes - its active lanes: 8"));
    // Q4
    CHECK(Near(sum / 8, 0.63125, 1e-12) && Round(sum / 8 * 255, 1) == 161.0 && Store(sum / 8) == 161);
    CHECK(Round(0.6266 * 255, 1) == 159.8 && Store(X(200)) == 160);
    CHECK(Has(ReadFile(L + "turn/variants.out"), "the answer at (200, 100): (161, 80, 94)   the ramp there: (160, 80, 95)"));
    CHECK(Has(ReadFile(C + "shader-specs/lesson19.spec"), "pixel 80 100 rgb 64 32 191 tol 16") &&
          Has(ReadFile(C + "shader-specs/lesson19.spec"), "pixel 240 100 rgb 192 96 63 tol 16"));
    // Q5
    CHECK(Near(7.0 / 8, 0.875, 1e-12) && Round(8.0 / 7, 3) == 1.143);
    // Q6: the sum undivided, about 8x, each channel clamped; averaged over x from 0 to 1 by a fine sum
    double r = 0, g = 0, b = 0, ru = 0, gu = 0, bu = 0;
    const int n = 1000000;
    for (int i = 0; i < n; ++i) {
        const double x = (i + 0.5) / n;
        r += Clamp01(8 * x); g += Clamp01(4 * x); b += Clamp01(1 - 8 * x);
        ru += 8 * x; gu += 4 * x; bu += 1 - 8 * x;
    }
    r /= n; g /= n; b /= n; ru /= n; gu /= n; bu /= n;
    CHECK(Near(r, 0.9375, 1e-6) && Near(g, 0.875, 1e-6) && Near(b, 0.0625, 1e-6));
    CHECK(Near((r + g + b) / 3, 0.625, 1e-6));
    CHECK(Near((ru + gu + bu) / 3, 1.0, 1e-6));                      // with no clamp: red's 8x and blue's -8x cancel
    CHECK(Has(ReadFile(L + "turn/variants.out"), "(200, 100): (255, 255, 0)}, mean brightness 0.6238"));   // measured: 0.624
    CHECK(Has(ReadFile(C + "shader-specs/lesson19.spec"), "mean 0.40 0.43"));
    // the ramp's own brightness, (x + x/2 + 1 - x) / 3 averaged, is 0.417: not within 0.01 of 0.625
    CHECK(Round((1 + 0.25) / 3, 3) == 0.417 && std::fabs(0.417 - 0.625) > 0.01);
}

TRACE(byhand_step10_task_checks)
{
    const std::string spec = ReadFile(C + "shader-specs/lesson19.spec");
    const std::string narrow = ReadFile(C + "shader-specs/lesson19-narrow.spec");
    CHECK(Has(spec, "render size 320 200"));
    CHECK(Has(spec, "pixel 256 53 rgb 204 102 51 tol 16"));
    // (256, 53): the only active lane, so its mean is its own x, and the colour is the ramp's
    CHECK(Has(ReadFile(L + "turn/variants.out"), "pixel (256, 53): active lanes in its subgroup 1 - the answer there: (204, 102, 51)"));
    CHECK(Store(X(256)) == 204 && Store(X(256) / 2) == 102 && Store(1 - X(256)) == 51);
    // the ramp's mean brightness 0.417, the undivided sum's 0.624
    CHECK(Round((1 + 0.25) / 3, 3) == 0.417);
    CHECK(Has(spec, "requires OpGroupNonUniformFAdd") && Has(spec, "forbids OpBranchConditional") && Has(spec, "forbids BuiltIn.SubgroupSize"));
    // the narrow spec: 32 wide, so a column is 255 / 32, about 8 levels of red, from the next; the quad at (12, 100)
    CHECK(Has(narrow, "render size 32 200") && Has(narrow, "region 12 100 14 102 spread 0 0.0001"));
    CHECK(Store(X(13, 32)) - Store(X(12, 32)) == 8);
    // On your GPU, the Deeper box: computed in turn/layouts.out (every alignment, full and every straight-edge cut)
    const std::string lay = ReadFile(L + "turn/layouts.out");
    int worstFull = 0, worstCut = 0;
    std::string worstFullRow, worstCutRow;
    for (const auto& line : Lines(lay)) {
        for (size_t at = line.find("full "); at != std::string::npos; at = line.find("full ", at + 1)) {
            if (!std::isdigit(static_cast<unsigned char>(line[at + 5]))) continue;
            const int f = std::stoi(line.substr(at + 5));
            const int c = std::stoi(line.substr(line.find("cut ", at) + 4));
            if (f > worstFull) { worstFull = f; worstFullRow = line.substr(0, 30); }
            if (c > worstCut) { worstCut = c; worstCutRow = line.substr(0, 30); }
        }
    }
    CHECK(worstFull == 13 && worstCut == 15);
    CHECK(Has(worstFullRow, "32 by 2") && Has(worstCutRow, "32 by 2"));
    CHECK(Has(lay, "1 row(s): full, up to 41 columns"));
    CHECK(Has(lay, "2 row(s): full, up to 41 columns; cut by a straight edge, up to 35 columns"));
    CHECK(Has(lay, "4 row(s): full, up to 41 columns; cut by a straight edge, up to 32 columns"));
    double bmin = 1, bmax = 0;
    for (const auto& line : Lines(lay)) {
        const auto at = line.find(" to 0.");
        if (at == std::string::npos || !Has(line, "(the check: 0.40 to 0.43)")) continue;
        bmin = std::min(bmin, std::stod(line.substr(at - 6, 6)));
        bmax = std::max(bmax, std::stod(line.substr(at + 4, 6)));
    }
    CHECK(bmin == 0.4165 && bmax == 0.4173 && bmin >= 0.40 && bmax <= 0.43);
    int quads = 0;
    for (const auto& line : Lines(lay)) quads += Has(line, "colours in the quad: 1 (spread 0 when 1)");
    CHECK(quads == 7);
    for (const char* l : {"32 lanes, 8 by 4", "32 lanes, 4 by 8", "32 lanes, 16 by 2", "64 lanes, 8 by 8", "64 lanes, 16 by 4", "64 lanes, 32 by 2"})
        CHECK(Has(lay, l));
    // the spec's why lines say the same widths
    CHECK(Has(spec, "a full subgroup up to 41 pixels wide, or one cut by a straight edge up to 32 pixels wide in blocks of 1, 2 or 4 rows"));
    CHECK(!Has(spec, "38 pixels"));
    // Lesson 02, Step 5's table: 32 for Nvidia, 32 or 64 for AMD, Intel 8 to 32
    const std::string l02 = ReadFile(FRGP_REPO "/reference/lessons/02/lesson.md");
    CHECK(Has(l02, "| Nvidia, every generation so far | 32 |") && Has(l02, "| AMD RDNA | 32 or 64") &&
          Has(l02, "16 or 32 / 8, 16 or 32"));
}

TRACE(byhand_step10_mistakes)
{
    auto v = Variants();
    CHECK(v.size() == 11);
    CHECK(v["the answer"].counts == "7 of 7 passing.  narrow: 1 of 1 passing." && v["the answer"].failing == "[]");
    // no subgroup add
    auto& n = v["no subgroup add: the ramp alone"];
    CHECK(n.counts == "6 of 7 passing.  narrow: 0 of 1 passing.");
    CHECK(Has(n.failing, "['The sum is a subgroup reduction', 'narrow: Every pixel of one quad gets the same colour'") && Has(n.failing, "spread 0.0026"));
    // undivided
    auto& u = v["the sum left undivided"];
    CHECK(u.counts == "4 of 7 passing.  narrow: 1 of 1 passing.");
    CHECK(Has(u.pixels, "(80, 100): (255, 255, 0), (240, 100): (255, 255, 0)") && Has(u.pixels, "mean brightness 0.6238"));
    // 32
    auto& d32 = v["divided by 32.0"];
    CHECK(d32.counts == "3 of 7 passing.  narrow: 1 of 1 passing.");
    CHECK(Has(d32.pixels, "(80, 100): (16, 8, 239)") && Has(d32.pixels, "(256, 53): (6, 3, 249)") && Has(d32.pixels, "mean brightness 0.3541"));
    CHECK(Round(65 / 4.0, 0) == 16);                                  // a quarter of the answer's 65
    // 8
    auto& d8 = v["divided by 8.0"];
    CHECK(d8.counts == "6 of 7 passing.  narrow: 1 of 1 passing." && d8.failing == "['A pixel in a part-full subgroup matches the ramp']");
    CHECK(Has(d8.pixels, "(256, 53): (26, 13, 229)"));
    CHECK(Store(X(256) / 8) == 26 && Store(X(256) / 16) == 13 && Store(1 - X(256) / 8) == 229);   // an eighth of its value
    const std::string vo = ReadFile(L + "turn/variants.out");
    CHECK(Has(vo, "divided by 8.0 against divided by gl_SubgroupSize, the two pictures: identical"));
    CHECK(Has(vo, "divided_by_8_0 against the answer: 1264 pixels differ (1264 in part-full subgroups), by up to 223 levels"));
    CHECK(32 / 8 == 4);                                               // a full subgroup of 32: 32 values over 8, four times the mean
    CHECK(Has(ReadFile(L + "lesson.md"), "four times the mean in every full subgroup\n  (arithmetic: 32 values over 8;"));
    // gl_SubgroupSize
    auto& ds = v["divided by gl_SubgroupSize"];
    CHECK(ds.counts == "5 of 7 passing.  narrow: 1 of 1 passing.");
    CHECK(ds.failing == "['A pixel in a part-full subgroup matches the ramp', \"The count does not read the subgroup's width\"]");
    // x drawn
    auto& xd = v["the mean worked out, x drawn"];
    CHECK(xd.counts == "7 of 7 passing.  narrow: 0 of 1 passing." && Has(xd.failing, "spread 0.0026"));
    CHECK(Has(vo, "the_mean_worked_out_x_drawn against the answer: 49791 pixels differ (779 in part-full subgroups), by up to 2 levels"));
    // running totals
    auto& rt = v["running totals"];
    CHECK(rt.counts == "7 of 7 passing.  narrow: 0 of 1 passing." && Has(rt.failing, "spread 0.0011"));
    CHECK(Has(vo, "running_totals against the answer: 41955 pixels differ (598 in part-full subgroups), by up to 2 levels"));
    // clusters
    auto& cl = v["clusters of 4 lanes"];
    CHECK(cl.counts == "6 of 7 passing.  narrow: 1 of 1 passing." && cl.failing == "['A pixel in a part-full subgroup matches the ramp']");
    CHECK(Has(cl.pixels, "(256, 53): (51, 26, 204)"));
    CHECK(Store(X(256) / 4) == 51 && Store(X(256) / 8) == 26 && Store(1 - X(256) / 4) == 204);   // a quarter of its value
    CHECK(Has(vo, "clusters_of_4_lanes against the answer: 57835 pixels differ (1007 in part-full subgroups), by up to 191 levels; "
                  "by more than 8 levels: 571 (571 in part-full subgroups); by more than 16: 446; in full subgroups by up to 1 levels"));
    // the guard
    auto& tq = v["the division guarded with ?:"];
    CHECK(tq.counts == "6 of 7 passing.  narrow: 1 of 1 passing." && tq.failing == "['The shader is branch-free']");
    // the extension left out
    auto& ex = v["the extension line left out"];
    CHECK(Has(ex.counts, "no check ran: ERROR:") && Has(ex.counts, "required extension not requested: GL_KHR_shader_subgroup_arithmetic"));
    // "every mistake measured fails at least one check": every variant but the answer has a failure or did not compile
    for (const auto& [name, var] : v)
        if (name != "the answer") CHECK(var.failing != "[]" || Has(var.counts, "no check ran"));
}

TRACE(byhand_step11_table)
{
    const std::string spec = ReadFile(C + "shader-specs/lesson19.spec");
    for (const char* t : {"title The averaged ramp matches the ramp", "title And at the other end",
                          "title Overall brightness is unchanged by the averaging", "title The sum is a subgroup reduction",
                          "title The shader is branch-free", "title A pixel in a part-full subgroup matches the ramp",
                          "title The count does not read the subgroup's width"})
        CHECK(Has(spec, t));
    int titles = 0;
    for (const auto& line : Lines(spec)) titles += line.rfind("title ", 0) == 0;
    CHECK(titles == 7);
    const std::string narrow = ReadFile(C + "shader-specs/lesson19-narrow.spec");
    CHECK(Has(narrow, "title Every pixel of one quad gets the same colour") && Has(narrow, "lesson T19 Subgroup operations, drawn narrow"));
    CHECK(Has(spec, "lesson L19 Subgroup operations"));
}

TRACE(byhand_deeper)
{
    CHECK(kMake[12] == "step-10.frag, compiled as shadertool does (--target-env vulkan1.3): SPIR-V 1.6");
    CHECK(kMake[31] == "subgroup size: 16");
    // at 512 bits every shader drawn crashed before writing a picture, the ramp with no subgroup operation among them
    const char* drawn[4] = {"groups.frag (counts the active lanes)", "size.frag (reads gl_SubgroupSize)",
                            "ramp.frag (no subgroup operation)", "step-10.frag (the answer)"};
    for (int i = 0; i < 4; ++i)
        CHECK(kMake[32 + i] == std::string(drawn[i]) + ": shadertool exited with 3221225477 (0xC0000005), no picture");
    const std::string ramp = ReadFile(L + "renders/ramp.frag");
    CHECK(!Has(ramp.substr(ramp.find("void main()")), "subgroup"));   // extension lines only, no operation in main
    CHECK(3221225477u == 0xC0000005u);                                // STATUS_ACCESS_VIOLATION
    const std::string md = ReadFile(L + "lesson.md");
    // The box's two sentences, whole, built from the 512-bit run's lines (make.out 31-36): the size --info reports,
    // every draw's exit code (one code, no picture, the ramp among them), and the halving worked from that size with a
    // subgroup of 8 active lanes, the most the default run counted (make.out:20). Each wrong version below must fail.
    auto boxHolds = [](const std::string& page, std::vector<std::string> run) {
        if (run.size() < 36 || run[31].rfind("subgroup size: ", 0) != 0) return false;
        const int size = std::stoi(run[31].substr(15));
        const std::string tail = ": shadertool exited with ";
        const auto at = run[32].find(tail);
        if (at == std::string::npos) return false;
        const std::string code = run[32].substr(at + tail.size(), run[32].find(" (", at) - at - tail.size());
        const std::string hex = run[32].substr(run[32].find("(0x", at) + 1, 10);
        bool ramp = false;
        for (int i = 32; i < 36; ++i) {
            if (run[i].find(tail + code + " (" + hex + "), no picture") == std::string::npos) return false;
            ramp = ramp || run[i].rfind("ramp.frag (no subgroup operation)", 0) == 0;
        }
        if (!ramp || std::stoul(code) != std::stoul(hex, nullptr, 16) || hex != "0xC0000005") return false;
        if (8.0 / size != 0.5) return false;                         // "halve": 8 values over the size read
        return Has(page,
            "Set to 512 bits, `--info`\nreports " + std::to_string(size) + ". What a fragment shader's subgroups then hold "
            "could not be seen: at that width `shadertool` crashed before\nwriting a picture on every shader it was given, "
            "the plain ramp with no subgroup operation among them (exit code\n" + code + ", which is " + hex +
            ", an access violation: the program touched memory it may not, Lesson 15). If\n`gl_SubgroupSize` read " +
            std::to_string(size) + " there, a shader that divided by it would halve the mean wherever a subgroup had 8 "
            "active\nlanes (arithmetic: 8 values over " + std::to_string(size) + "), and the checks would catch it. "
            "The run at 512 bits:\n\n@terminal renders/make.out 31-36\n\nThe course always runs at the default.\n@end");
    };
    CHECK(boxHolds(md, kMake));
    CHECK(Has(kMake[19], "8: 62728") && !Has(kMake[19], "9:"));    // at the default, at most 8 active lanes
    {   // wrong versions
        auto run = kMake; run[34] = "ramp.frag (no subgroup operation): shadertool exited with 0 (0x00000000), a picture";
        CHECK(!boxHolds(md, run));                                    // one draw that worked: "every shader" is false
        run = kMake; run[31] = "subgroup size: 32";
        CHECK(!boxHolds(md, run));                                    // another size: 16 and "halve" are false
        run = kMake; for (int i = 32; i < 36; ++i) run[i].replace(run[i].find("3221225477 (0xC0000005)"), 23, "3221226356 (0xC0000374)");
        CHECK(!boxHolds(md, run));                                    // another crash: not an access violation
        std::string page = md; page.replace(page.find("wherever a subgroup had 8 active\nlanes"), 38, "in every full subgroup");
        CHECK(!boxHolds(page, kMake));                                // E1's wording: 8 of 16 lanes is part-full
        page = md; page.replace(page.find("The run at 512 bits:"), 20, "The course always runs at the default:");
        CHECK(!boxHolds(page, kMake));                                // G1: the block read as the default's output
        page = md; page.replace(page.find("every shader it was given"), 25, "every shader it drew");
        CHECK(!boxHolds(page, kMake));                                // S4: none of the draws finished
    }
    // Step 2's box: plain vulkaninfo is what make.py runs for the lines shown; the SDK's vulkaninfoSDK prints the same
    CHECK(Has(md, "does not print. Type `vulkaninfo`; the Vulkan SDK also has it as `vulkaninfoSDK`, which prints the same "
                  "subgroup lines\non the course's machine."));
    CHECK(Has(ReadFile(L + "renders/make.py"), "VI = subgroup_lines('vulkaninfo')"));
    CHECK(kMake.back().rfind("vulkaninfoSDK prints the same subgroup lines as vulkaninfo (", 0) == 0 && Has(kMake.back(), "): yes"));
    CHECK(Has(kMake[kMake.size() - 2], "vulkaninfoSDK"));
    // Lesson 12, Step 1's Deeper box: the variable changes the size reported
    CHECK(Has(ReadFile(FRGP_REPO "/reference/lessons/12/lesson.md"), "`LP_NATIVE_VECTOR_WIDTH=512` set, the same command reports\n`512 bits` and a subgroup size of 16"));
}
