// Lesson 43's checks for maintainer/tools/traces.py 43. A shader lesson: its code blocks are GLSL, formulas and shell commands,
// which renders/variants.py lists in NOT_CODE (the simulation, commands.py, measure43.py and turn/variants.py run them).
// What this file checks:
//   byhand_blocks_are_the_files: Step 11's declarations and answer are, character for character, the answer
//     shaders/step-11.frag, split at `void main()`; measure43.py draws the same lines; the commands are the ones
//     commands.py typed.
//   the other byhand_ traces: every number the page works out, from the page's own formulas (in float, as the GPU and
//     numpy's float32 round); every measured number it quotes, found in the run that measured it (make.out,
//     commands.out, turn/variants.out, turn/picture.out, turn/questions.out, turn/vnormal.out, turn/nearplane.out,
//     turn/piccmp.out, the spec); every quote
//     of the specification, found in renders/spec-1.4.357.txt; every claim about another lesson, found in it.
// The page's prose is checked folded (line breaks and runs of spaces made one space), so a sentence may wrap anywhere.
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

namespace {
const std::string L = FRGP_REPO "/reference/lessons/";
const std::string C = FRGP_REPO "/course/";

std::string ReadFile(const std::string& path)
{
    std::ifstream f(path, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    std::string t = s.str();
    t.erase(std::remove(t.begin(), t.end(), '\r'), t.end());
    return t;
}
bool In(const std::string& out, const std::string& text) { return out.find(text) != std::string::npos; }
int Count(const std::string& s, const std::string& what)
{
    int n = 0;
    for (size_t at = s.find(what); at != std::string::npos; at = s.find(what, at + 1)) ++n;
    return n;
}
std::string Fold(std::string t)
{
    std::string o;
    for (char c : t) {
        if (c == '\n' || c == '\t') c = ' ';
        if (c == ' ' && !o.empty() && o.back() == ' ') continue;
        o += c;
    }
    return o;
}

const std::string Page = ReadFile(L + "43/lesson.md");
const std::string Flat = Fold(Page);
bool Says(const std::string& sentence) { return In(Flat, Fold(sentence)); }
const std::string Make = ReadFile(L + "43/renders/make.out");
const std::string Commands = ReadFile(L + "43/renders/commands.out");
const std::string Variants = ReadFile(L + "43/turn/variants.out");
const std::string Picture = ReadFile(L + "43/turn/picture.out");
const std::string Questions = ReadFile(L + "43/turn/questions.out");
const std::string Vnormal = ReadFile(L + "43/turn/vnormal.out");
const std::string Nearplane = ReadFile(L + "43/turn/nearplane.out");
const std::string Spec = ReadFile(C + "shader-specs/lesson43.spec");
const std::string SpecText = Fold(ReadFile(L + "43/renders/spec-1.4.357.txt"));
const std::string Answer = ReadFile(L + "43/shaders/step-11.frag");
const std::string Head = ReadFile(L + "43/renders/head.glsl");
const std::string Measure = ReadFile(L + "43/renders/measure43.py");
const std::string StMain = ReadFile(C + "shadertool/src/main.cpp");
const std::string StLib = ReadFile(C + "shadertool/src/shadertool.cpp");

std::vector<std::string> PageBlocks()
{
    std::vector<std::string> blocks;
    std::istringstream md(Page);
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
// The lines of a file, numbered from 1 as @terminal numbers them.
std::string Lines(const std::string& text, int first, int last)
{
    std::istringstream s(text);
    std::string line, out;
    for (int n = 1; std::getline(s, line); ++n)
        if (n >= first && n <= last) out += line + "\n";
    return out;
}
std::string MakeLines(int first, int last) { return Lines(Make, first, last); }
bool Terminal(int first, int last)
{
    return In(Page, "@terminal renders/make.out " + std::to_string(first) + "-" + std::to_string(last) + "\n");
}
// The numbers on one line, in order (1.515e-01 counts as one number).
std::vector<double> Nums(const std::string& line)
{
    std::vector<double> v;
    const std::regex num("[-+]?[0-9]+(\\.[0-9]+)?(e[-+][0-9]+)?");
    for (std::sregex_iterator i(line.begin(), line.end(), num), e; i != e; ++i) v.push_back(std::stod(i->str()));
    return v;
}
// The text of one step of another lesson's page, from its heading to the next.
std::string StepOf(const std::string& lesson, int step)
{
    const std::string md = ReadFile(L + lesson + "/lesson.md");
    const std::string head = "## Step " + std::to_string(step) + " ";
    size_t a = md.find("\n" + head);
    if (a == std::string::npos) return "";
    size_t b = md.find("\n## Step ", a + 1);
    size_t c = md.find("\n# ", a + 1);
    return Fold(md.substr(a, std::min(b, c) - a));
}
// One step of this page, folded.
std::string MyStep(int step) { return StepOf("43", step); }
// One section of turn/variants.out: its name's line and the line after it (and the one after that).
std::string Section(const std::string& name)
{
    const std::string v = "\n" + Variants;
    size_t at = v.find("\n" + name + " ");
    if (at == std::string::npos) return "";
    size_t end = at + 1;
    for (int k = 0; k < 3; ++k) end = v.find('\n', end + 1);
    return v.substr(at + 1, end - at - 1);
}
bool Passes(const std::string& name, int n) { return In(Section(name), "lesson43.spec: " + std::to_string(n) + " of 6 passing."); }
bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }

// The page's arithmetic, in float as the GPU and numpy's float32 do it
const float kN = 0.1f, kF = 1000.0f;
const float AStd = kF / (kF - kN), BStd = -(kF * kN) / (kF - kN);
const float ARev = -kN / (kF - kN), BRev = (kF * kN) / (kF - kN);
float Depth(float a, float b, float d) { return a + b / d; }
double DistAt(int col) { return 0.1 * std::pow(10000.0, ((col % 256) + 0.5) / 256.0); }   // a column's distance
double EpsAt(int row) { return std::pow(10.0, -8.0 + 7.0 * (1.0 - (row + 0.5) / 256.0)); } // a row's separation
} // namespace

TRACE(byhand_blocks_are_the_files)
{
    const size_t cut = Answer.find("void main()");
    CHECK(cut != std::string::npos);
    CHECK(HasBlock(Answer.substr(0, cut)));                      // Step 11: the declarations and the constants
    CHECK(HasBlock(Answer.substr(cut)));                         // Step 11's answer: main, to the end
    CHECK(Trim(Head) == Trim(Answer.substr(0, cut)));            // measure43.py draws with the same declarations
    CHECK(PageBlocks().size() == 6);   // those two, Steps 1 and 9's formulas, and two commands
    CHECK(HasBlock("shadertool.bat --file yours.frag --check shader-specs/lesson43.spec --verbose\n"));
    CHECK(HasBlock("shadertool.bat --file yours.frag --headless --size 512 256 --out mine.png\n"));
    // each command appears once on the page (Steps 8 and 11 point to Step 12's check), and commands.py typed them all
    CHECK(Count(Page, "\nshadertool.bat ") == 2);
    CHECK(Says("Step 12 has the command that runs them.") && Says("run the checks with Step 12's command."));
    CHECK(In(Commands, "== the page's shadertool.bat lines: 2,"));
    CHECK(In(Commands, "> shadertool.bat --file yours.frag --headless --size 512 256 --out mine.png\n"
                       "  mine.png: 512 by 256, the same pixels as the checks' picture: yes\n  exit code 0\n"));
    CHECK(In(Commands, "  6 of 6 passing\n  exit code 0\n"));
    CHECK(In(ReadFile(L + "43/renders/commands.py"), "if l.startswith('shadertool.bat ')"));
    CHECK(Says("To look at your own picture exactly as the checks see it, write it to a file and open `mine.png`:"));
    // Step 8's task points at Step 4's picture; kNear and kFar are named first in Step 9's table
    CHECK(Says("**Draw Step 4's picture: standard depth on the left, reversed on the right, white where the float depths "
               "of d and d (1 + eps) differ.**"));
    CHECK(Flat.find("kNear") > Flat.find("## Step 9 ") && Flat.find("kFar") > Flat.find("## Step 9 "));
    CHECK(Says("| `n`, `f` | the near and far planes' distances, `kNear` and `kFar` |"));
    // the simulation ran the answer: 6 of 6
    CHECK(In(ReadFile(L + "43/sim/summary.json"), "\"passing\": 6"));
    CHECK(In(ReadFile(L + "43/sim/final.txt"), "6 of 6 passing."));
    // measure43.py's right model is the answer's main, line for line, without the comments
    std::istringstream body(Answer.substr(cut));
    int lines = 0;
    for (std::string line; std::getline(body, line);) {
        const size_t c = line.find("//");
        if (c != std::string::npos) line = line.substr(0, c);
        while (!line.empty() && line.back() == ' ') line.pop_back();
        if (line.empty() || line == "void main()") continue;
        ++lines;
        CHECK(In(Measure, line + "\n") || In(Measure, line + " "));   // measure43.py keeps three of the comments
    }
    CHECK(lines == 12);   // the braces and the ten lines between them
    // Windows only: no Linux command or word left on the page, nor on the fixit it shows next
    CHECK(!In(Page, "Linux") && !std::regex_search(Page, std::regex("\\.sh\\b")) && !In(Page, "./shadertool"));
    CHECK(!In(ReadFile(FRGP_REPO "/reference/fixits/43a/page.md"), "Linux"));
}

TRACE(byhand_machine_and_runs)
{
    CHECK(Says("Each picture on this page is what `shadertool` draws on the course's software GPU, Mesa's lavapipe on "
               "Windows 11, `llvmpipe (LLVM 21.1.7, 256 bits)` (Lesson 02, Step 5): drawn again there, every pixel came "
               "out the same as the picture shown. No other GPU has been tried"));
    // the pictures shown are the course's files; piccmp found each identical to the Windows render of the same shader
    for (const char* p : {"43-flip.png variants/reversed_as_1_standard.png: identical",
                          "43-right.png variants/answer.png: identical", "== 3 identical, 0 differ"})
        CHECK(In(ReadFile(L + "43/turn/piccmp.out"), p));
    CHECK(Count(Page, "@image 43-") == 2 && In(Page, "@image 43-right.png ") && In(Page, "@image 43-flip.png "));
    CHECK(In(StepOf("02", 5), "lavapipe, the GPU made of software"));
    CHECK(In(Make, "== the GPU (shadertool --info)\n  device              : llvmpipe (LLVM 21.1.7, 256 bits)\n"));
    CHECK(In(Commands, "== the GPU (shadertool --info)\n  device              : llvmpipe (LLVM 21.1.7, 256 bits)\n"));
    CHECK(In(Variants, "== the GPU (shadertool --info)\n  device              : llvmpipe (LLVM 21.1.7, 256 bits)\n"));
    CHECK(In(Vnormal, "== device              : llvmpipe (LLVM 21.1.7, 256 bits)"));
    CHECK(ReadFile(C + "lessons/renders/43/make.out") == Make);   // the shipped copies are the same runs
    CHECK(ReadFile(C + "lessons/renders/43/commands.out") == Commands);
    CHECK(Says("The outputs this page shows are in `lessons/renders/43/make.out`."));
    CHECK(Count(Page, "@terminal ") == Count(Page, "@terminal renders/make.out "));
    // the Deeper box: the scripts, and that each run had the layer
    CHECK(Says("Four of the maintainer's scripts (not in your copy) made the numbers on this page: `measure43.py`, whose "
               "output is `make.out`; `turn/variants.py`, which makes each mistake Step 11's answer lists, one at a time, "
               "and runs the checks on it; `turn/picture.py`, which reads the pictures `turn/variants.py` drew; and "
               "`commands.py`, which types the page's `shadertool.bat` commands as printed, whose output is "
               "`commands.out`. `turn/questions.py` works Step 10's answers in numpy, and `turn/nearplane.py` Step 3's "
               "24-bit count with the near plane at 1."));
    const std::string variants = ReadFile(L + "43/turn/variants.py");
    const std::string picture = ReadFile(L + "43/turn/picture.py");
    const std::string commands = ReadFile(L + "43/renders/commands.py");
    for (const std::string* s : {&Measure, &variants, &commands})
        CHECK(In(*s, "shadertool.bat") && In(*s, "'validation layers not installed' in "));
    CHECK(!In(picture, "shadertool") && !In(ReadFile(L + "43/turn/questions.py"), "shadertool"));
    CHECK(!In(ReadFile(L + "43/turn/nearplane.py"), "shadertool"));
    CHECK(In(StepOf("10", 5), "validation layer"));
    CHECK(In(StMain, "\"  --strict               exit non-zero if any validation error occurred\\n\""));
    CHECK(In(StMain, "bad.actual = std::to_string(g_validation_errors) + \" validation error(s) during the render\";"));
    CHECK(In(StMain, "\"[shadertool] validation layers not installed; continuing without\\n\""));
    CHECK(Says("Every render was made with `--strict` and exited without an error, every total reads \"of 6\", and the "
               "commands reported no validation error."));
    CHECK(In(Measure, "'--headless', '--strict'") && In(variants, "'--headless', '--strict'"));
    CHECK(In(Make, "  render --strict: 7 runs, 0 without the layer, 0 validation errors, 0 with a non-zero exit\n"));
    CHECK(In(Make, "  check: 5 runs, 0 without the layer, 0 validation errors,"));
    CHECK(In(Variants, "== shadertool runs: 30, of which it ran without the validation layer: 0\n"
                       "  15 renders with --strict (exit non-zero on any validation error): all exit 0\n"
                       "  15 --check runs (a validation error adds a failing check); validation errors reported: 0\n"));
    CHECK(In(Commands, "  runs without the validation layer: 0; runs that reported validation errors: 0\n"));
    const std::regex passing("[0-9]+ of ([0-9]+) passing");
    int totals = 0;
    for (const std::string* s : {&Make, &Variants, &Commands})
        for (std::sregex_iterator i(s->begin(), s->end(), passing), e; i != e; ++i, ++totals) CHECK((*i)[1] == "6");
    CHECK(totals == 5 + 15 + 1);
    CHECK(Says("`make.out`'s sections \"the validation layer of the runs above\" and \"the GPU (shadertool --info)\" name "
               "the layer, 1.4.357, and the GPU."));
    CHECK(In(Make, "== the validation layer of the runs above\n  VK_LAYER_KHRONOS_validation 1.4.357, "
                   "VkLayer_khronos_validation.json (the Vulkan SDK's)\n"));
    const std::string noship = ReadFile(L + "43/renders/.noship");
    for (const char* f : {"measure43.py", "commands.py"}) CHECK(In(noship, std::string("\n") + f + "\n"));
}

TRACE(byhand_step1_depth)
{
    // the re-explanations, as the lessons that teach them have it
    CHECK(In(StepOf("24", 1), "A perspective projection puts a point's distance in front of the camera into w"));
    CHECK(Says("A perspective projection puts a point's distance in front of the camera into w, so far things come out "
               "small."));
    CHECK(In(StepOf("21", 19), "The depth test (Step 1) compares a fragment's depth with the depth stored at its pixel"));
    // the formula: 0 at the near plane, 1 at the far one (exact arithmetic), and a + b / d with the table's constants
    auto exact = [](double d) { return 1000.0 / 999.9 - 1000.0 * 0.1 / (999.9 * d); };
    CHECK(Near(exact(0.1), 0.0, 1e-12) && Near(exact(1000.0), 1.0, 1e-12));
    CHECK(Terminal(1, 9) && MakeLines(1, 1) == "== depth at each distance (near 0.1, far 1000)\n");
    CHECK(In(MakeLines(4, 4), "1     0.9000900    0.0999100") && In(MakeLines(6, 6), "10     0.9900990    0.0099010"));
    CHECK(Depth(AStd, BStd, 1.0f) >= 0.9000f && Depth(AStd, BStd, 10.0f) >= 0.9900f);   // "0.90 by 1; by 10 it is 0.99"
    CHECK(Says("By 1 unit, a thousandth of the way to the far plane, standard depth is already 0.90; by 10 it is 0.99."));
    CHECK(Says("The tables of Steps 1 and 3 come from numpy's float32 on the CPU, which rounds every result to the "
               "nearest value"));
    CHECK(In(Measure, "import numpy as np") && Measure.find("def render(") > Measure.find("print('== the same, float32"));
    // numpy, introduced at its first use (the outcome), before Step 1 uses it
    CHECK(Says("with numpy on the CPU (numpy is a Python library for arithmetic on many numbers at once; you need not "
               "install it, as its outputs are on the page)"));
    CHECK(Flat.find("numpy is a Python library") < Flat.find("## Step 1 ") && Flat.find("numpy") == Flat.find("numpy on the CPU ("));
    // the log axis, defined before the figure that first uses it: 0.1, 1, 10, 100, 1000 at equal steps, factor 10 each
    CHECK(Says("The figure puts the distance on a log axis: each step across multiplies the distance by the same factor, "
               "so 0.1, 1, 10, 100 and 1000 are equally far apart."));
    CHECK(Page.find("on a log axis: each step across") < Page.find("@figure curve") &&
          Page.find("log axis") == Page.find("log axis: each step across"));
    for (int k = 0; k <= 4; ++k) CHECK(Near(0.1 * std::pow(10000.0, k / 4.0), 0.1 * std::pow(10.0, k), 1e-9));
    CHECK(In(ReadFile(L + "43/diagrams.py"), "for k, lab in enumerate(['0.1', '1', '10', '100', '1000']):\n"
                                             "        s.text(x0 + w * k / 4, y0 + 18, lab, 11, INK, 'middle')"));
    CHECK(Says("- **A log axis** (Step 1): on a straight axis"));
    // make.out 1-9 is numpy: measure43.py runs shadertool (st) only after it
    {
        const std::string pre = Measure.substr(0, Measure.find("== the same, float32"));
        CHECK(!In(pre, "st('"));
    }
}

TRACE(byhand_step2_floats)
{
    CHECK(In(StepOf("25", 7), "@details Need a reminder? A float's exponent"));
    CHECK(In(StepOf("25", 7), "A `float` is stored as 1.f x 2^e: a sign, an exponent e, and 23 bits f after the point."));
    CHECK(In(StepOf("25", 7), "| `VK_FORMAT_D32_SFLOAT` (and `_S8_UINT`) | a `float` | 2^(e - 23)"));
    CHECK(In(StepOf("25", 7), "`VK_FORMAT_D24_UNORM_S8_UINT` | a 24-bit whole number | 2^-24, at every depth |"));
    CHECK(Says("A 24-bit depth [[buffer]] (`VK_FORMAT_D24_UNORM_S8_UINT` in Lesson 25, Step 7's table)"));
    // 2^23 values in each doubling: the bit patterns of 0.5 and 1.0, and of 0.25 and 0.5, are 2^23 apart
    auto bits = [](float f) { unsigned u; std::memcpy(&u, &f, 4); return u; };
    CHECK(bits(1.0f) - bits(0.5f) == (1u << 23) && bits(0.5f) - bits(0.25f) == (1u << 23));
    CHECK(std::nextafter(0.75f, 1.0f) - 0.75f == std::ldexp(0.75f / 0.75f, -24));   // near x in [1/2, 1): 2^-24
}

TRACE(byhand_step3_counts)
{
    CHECK(Terminal(10, 17) && Terminal(18, 24));
    CHECK(In(MakeLines(10, 10), "== what a depth buffer can tell apart near each distance"));
    // at 500: standard 0.15, reversed 0.000037; the float32 gap between distances at 500 is 2^(8 - 23)
    const auto r500 = Nums(MakeLines(16, 16));
    CHECK(r500.size() == 5 && r500[0] == 500 && Near(r500[1], 0.15, 0.005) && Near(r500[2], 3.7e-5, 0.05e-5));
    CHECK(std::nextafter(500.0f, 1000.0f) - 500.0f == std::ldexp(1.0f, 8 - 23));
    CHECK(Near(std::ldexp(1.0, -15), 0.0000305, 0.0000001));
    CHECK(Says("At 500 units, a float32 [[buffer]] with standard depth tells [[surfaces]] apart only 0.15 apart; "
               "reversed, 0.000037, about the 0.0000305 gap between neighbouring float32 distances at 500"));
    // the 24-bit columns equal the float32 standard column at every distance
    for (int line = 13; line <= 17; ++line) {
        const auto v = Nums(MakeLines(line, line));
        CHECK(v.size() == 5 && v[3] == v[1] && v[4] == v[1]);
    }
    // the GPU's order: standard within 2 per cent at every distance, reversed never more than 5 per cent coarser
    for (int k = 0; k < 5; ++k) {
        const auto a = Nums(MakeLines(13 + k, 13 + k)), g = Nums(MakeLines(20 + k, 20 + k));
        CHECK(a[0] == g[0] && std::fabs(g[1] / a[1] - 1) < 0.02 && g[2] <= a[2] * 1.05);
    }
    CHECK(Says("Standard is nearly the same; reversed differs a little at some distances, and is as fine as before."));
    CHECK(In(Measure, "z = ((a * ds).astype(np.float32) + b).astype(np.float32) / ds"));
    // the Deeper box: 100 to 500, the step 25 times
    const auto r100 = Nums(MakeLines(15, 15));
    CHECK(Near(r100[1], 0.0060, 0.00005) && Near(r500[1] / r100[1], 25.0, 0.3));
    CHECK(Says("from 100 to 500 units the distance grows 5 times and the step 25 times, 0.0060 to 0.15: 5²."));
    // a 24-bit buffer with the near plane at 1: 0.015 at 500, ten times finer; nearplane.py counts as measure43.py does
    // (its near-0.1 column is make.out's 24-bit standard column, at the same three distances)
    CHECK(Says("with a 24-bit one, push the near plane out instead: with the near plane at 1, not 0.1, the 24-bit step at "
               "500 units is 0.015, ten times finer (counted the same way in numpy, in the maintainer's "
               "`turn/nearplane.out`)."));
    const int makeLine[] = {14, 15, 16};
    int rowsSeen = 0;
    std::istringstream np(Nearplane);
    for (std::string line; std::getline(np, line);) {
        const auto v = Nums(line);
        if (v.size() != 4 || line.find(" m ") == std::string::npos) continue;
        const auto m = Nums(MakeLines(makeLine[rowsSeen], makeLine[rowsSeen]));
        CHECK(v[0] == m[0] && v[1] == m[3]);                         // same distance, same 24-bit standard step
        CHECK(Near(v[3], 10.0, 0.1));                                 // ten times finer with the near plane at 1
        if (v[0] == 500) CHECK(Near(v[2], 0.015, 0.0005));
        ++rowsSeen;
    }
    CHECK(rowsSeen == 3);
    const std::string nearpy = ReadFile(L + "43/turn/nearplane.py");
    CHECK(In(nearpy, "ds = np.unique(np.linspace(d, d * 1.01, 2_000_001).astype(np.float32))") &&
          In(Measure, "ds = np.linspace(d, d * 1.01, 2_000_001).astype(np.float32)"));
    CHECK(In(nearpy, "return np.round(x.astype(np.float64) * (2 ** 24 - 1)).astype(np.int64)") &&
          In(Measure, "return np.round(x.astype(np.float64) * (2 ** 24 - 1)).astype(np.int64)"));
    CHECK(In(nearpy, "steps.append((d * 0.01) / max(len(np.unique(z)) - 1, 1))") &&
          In(Measure, "out.append((d * 0.01) / max(len(np.unique(z)) - 1, 1))"));
}

TRACE(byhand_step4_picture)
{
    CHECK(Terminal(25, 34));
    const auto l = Nums(MakeLines(26, 26)), r = Nums(MakeLines(27, 27));
    CHECK(l.back() >= 100 && l.back() < 1000 && r.back() >= 100 && r.back() < 1000);   // "a few hundred pixels differ"
    // the bands: 3e-7 near the camera, 2e-4 at 398; reversed 6.02e-08 at four of five, 1.87e-07 at 63.1
    CHECK(In(MakeLines(30, 30), "0.251     3.09e-07     6.02e-08") && In(MakeLines(34, 34), "398     2.03e-04     6.02e-08"));
    CHECK(In(MakeLines(33, 33), "63.1     4.47e-05     1.87e-07"));
    CHECK(Says("Standard needs 3e-7 of the distance near the camera and 2e-4 at 398 units."));
    CHECK(Says("The one band that contains such a column, at 63, reads 1.9e-7."));
    // 2^-24, about 6e-8; 1 + eps rounds to 1 below it (round to nearest) and not above
    CHECK(1.0f + 5.9e-8f == 1.0f && 1.0f + 6.0e-8f != 1.0f && Near(std::ldexp(1.0, -24), 5.96e-8, 0.01e-8));
    // ten columns of the right half black from row 210 (its centre's separation 1.754e-07, about 1.8e-7) down, and
    // which of them the five bands of 16 columns contain
    CHECK(In(Picture, "  10 columns, 180 black pixels\n") &&
          Count(Picture, "black from row 210 down; row 210's separation 1.754e-07, row 209's (white) 1.868e-07") == 10);
    CHECK(Near(EpsAt(210), 1.754e-7, 0.0005e-7) && Near(EpsAt(210), 1.8e-7, 0.05e-7));
    // there d (1 + eps) is the next float after d at all ten (row 209: 2 or 3 floats); the float32 model makes the two
    // depths equal at some row-210 columns (4 of the ten), at none of row 209: which ones depends on the rounding
    CHECK(Count(Picture, ": row 210, 1 float(s) apart, depths equal: ") == 10);
    CHECK(Count(Picture, "row 210, 1 float(s) apart, depths equal: yes") == 4);
    CHECK(Count(Picture, "; row 209, 3 floats apart, depths equal: no") + Count(Picture, "; row 209, 2 floats apart, depths equal: no") == 10);
    CHECK(In(Picture, "  row 209: columns where the model's two depths are equal: 0, []"));
    CHECK(In(Picture, "  row 210: columns where the model's two depths are equal: 11, ") &&
          In(Picture, "of them black in the GPU's picture: 4\n"));
    CHECK(Says("Ten columns of the right half are black up to a separation of about 1.8e-7: there d (1 + eps) is the very "
               "next float after d, and the two can round to the same depth (worked in numpy's float32; which columns do "
               "depends on how `pow` and the division round)."));
    CHECK(!Says("the picture's floor"));
    const int cols[] = {310, 350, 367, 368, 426, 427, 464, 475, 477, 503};
    for (int c : cols) CHECK(In(Picture, "column " + std::to_string(c) + " (d = "));
    int bandsWithOne = 0, which = -1;
    for (int k = 0; k < 5; ++k) {
        const double u = 0.1 + 0.2 * k;
        const int x0 = static_cast<int>(u * 256) - 8 + 256;   // measure43.py's band, in the right half
        bool has = false;
        for (int c : cols) has = has || (c >= x0 && c < x0 + 16);
        if (has) { ++bandsWithOne; which = k; }
    }
    CHECK(bandsWithOne == 1 && which == 3);   // the band at 0.1 x 10000^0.7 = 63.1
    // ULP: Lesson 14, Step 3's Deeper box, and the specification's 2.5
    CHECK(In(StepOf("14", 3), "a ULP, a unit in the last place, is the gap between one float and the next"));
    CHECK(Says("Vulkan allows a division to be off by 2.5 ULP, units in the last place: a ULP is the gap between one float "
               "and the next (Lesson 14, Step 3's Deeper box)."));
    CHECK(In(SpecText, "2.5 ULP for |y| = 0 or |y| in the range [2^-126, 2^126]."));
    // the specification's words
    CHECK(In(SpecText, "\"`correctly rounded with implementation-defined rounding mode`\""));
    CHECK(In(SpecText, "Which value is chosen is implementation-defined."));
    CHECK(In(SpecText, "either the floating-point value closest to and no less than [eq]#x# or the value closest to and "
                       "no greater than [eq]#x# will be returned."));
    CHECK(In(SpecText, "If the entry point is declared with the RoundingModeRTE or the RoundingModeRTZ ExecutionMode"));
    CHECK(In(Fold(ReadFile(L + "43/renders/spec-1.4.357.txt")), "Vulkan-Docs tag v1.4.357"));
    CHECK(Says("a sum is \"correctly rounded with implementation-defined rounding mode\": the value just above the exact "
               "result or the one just below, and \"Which value is chosen is implementation-defined\"."));
    CHECK(!In(Answer, "RoundingMode"));   // the shader declares none
    // towards zero: 1 + eps is 1 below 2^-23; the four check pixels' separations are all above 2^-23
    const int rows[] = {216, 180, 60, 180};
    for (int y : rows) CHECK(EpsAt(y) > std::ldexp(1.0, -23));
    CHECK(In(Questions, "   with 2^-23 39 217"));
    CHECK(Says("the four pixels the checks read are all above 2^-23."));
}

TRACE(byhand_step5_and_6)
{
    // the flip: the right half is the left half again (turn/picture.out), and the page's picture is that picture
    CHECK(In(Picture, "  pixels of the right half that differ from the left half: 0 of 65536\n"));
    CHECK(In(Picture, "  its left half against the answer's left half: 0 pixels differ\n"));
    CHECK(In(ReadFile(L + "43/turn/piccmp.out"), "43-flip.png variants/reversed_as_1_standard.png: identical"));
    CHECK(In(Measure, "(IMAGES / '43-flip.png').write_bytes(Path(flip).read_bytes())"));
    // Step 6: the far plane at infinity gives n / d
    const double n = 0.1, f = 1e12, d = 7.0;
    CHECK(Near(-n / (f - n) + f * n / ((f - n) * d), n / d, 1e-12));
    CHECK(Near(-n / (f - n), 0.0, 1e-12) && Near(f * n / (f - n), n, 1e-12));   // a goes to 0 and b to n
    CHECK(Says("the reversed depth is simply n / d (arithmetic: as f grows, `a` goes to 0 and `b` to n)."));
    CHECK(In(StepOf("21", 19), "b.SetDepthTest(true, VK_COMPARE_OP_GREATER);"));
    CHECK(In(StepOf("24", 5), "`minDepth` and `maxDepth`") && In(StepOf("24", 5), "z_f = minDepth + (maxDepth - minDepth) z_d"));
    CHECK(Near(1.0 + (0.0 - 1.0) * 0.3, 1.0 - 0.3, 1e-15));   // minDepth 1, maxDepth 0: 1 - z
    CHECK(In(StepOf("25", 6), "depth bias|depth-bias|depth bias|A value Vulkan adds to the depth of every fragment of a "
                              "triangle, set in the pipeline"));
    CHECK(In(StepOf("25", 6), "z-fighting|z-fighting|z-fighting|"));
    CHECK(Says("None of these changes or traps was measured here: this lesson's shader draws no scene."));
}

TRACE(byhand_step7_checks)
{
    CHECK(Terminal(35, 42) && Terminal(43, 48));
    CHECK(In(MakeLines(37, 37), "(244, 216)   black                       black                     white                     black                     black"));
    CHECK(In(MakeLines(38, 38), "(456, 180)   white                       black                     white                     black                     white"));
    CHECK(In(MakeLines(40, 40), "( 40, 180)   white                       white                     white                     white                     black"));
    CHECK(In(MakeLines(44, 48), "right                      6 of 6 passing"));
    for (const char* w : {"reversed as 1 - standard   5", "linear depth               4", "standard both              5",
                          "straight distance axis     4"})
        CHECK(In(MakeLines(45, 48), w));
    // the straight axis draws the lesson's colours at the other three pixels
    CHECK(In(MakeLines(37, 39), "black\n") && Nums(MakeLines(39, 39)).size() == 2);
    // u = x: (456, 180) white, and only the region fails
    CHECK(In(Section("u not doubled: u = v_uv.x"), "(456, 180): (255, 255, 255)"));
    CHECK(In(Section("u not doubled: u = v_uv.x"), "failing: ['Far on the left, standard depth needs large separations']"));
    // at least 10 float steps at (456, 180); one or two at a separation of about 1e-7, and 35 of 49 in the model
    CHECK(In(Picture, "(456, 180), eps 1.16e-06: the two depths differ by 10.0 to 21.0 float steps; pixels of 49 that one "
                      "division off by 1 unit in the last place makes equal: 0"));
    CHECK(In(Picture, "(456, 220), eps 9.35e-08: the two depths differ by 1.0 to 2.0 float steps; pixels of 49 that one "
                      "division off by 1 unit in the last place makes equal: 35"));
    CHECK(In(Picture, "pixel (456, 220), eps 9.35e-08: white; its 7 by 7 patch all white: yes"));
    CHECK(Says("There the two depths differ by at least 10 float steps. Lower down, at a separation of 1e-7, they differ "
               "by one or two"));
    CHECK(Says("A float32 model with one of the two divisions off by one ULP did, at 35 of the 49 pixels of the patch; on "
               "the course's GPU the pixel comes out white."));
    CHECK(In(StepOf("17", 2), "SPIR-V"));
    // the quad fills the picture
    CHECK(In(StMain, "//   shadertool lesson01.frag                    # window, fullscreen quad"));
    CHECK(Says("the flat square that fills the picture"));
}

TRACE(byhand_step9_model)
{
    // the table's constants: standard 0 at n and 1 at f; reversed 1 at n and 0 at f (exact arithmetic)
    const double n = 0.1, f = 1000.0;
    auto z = [](double a, double b, double d) { return a + b / d; };
    CHECK(Near(z(f / (f - n), -f * n / (f - n), n), 0, 1e-12) && Near(z(f / (f - n), -f * n / (f - n), f), 1, 1e-12));
    CHECK(Near(z(-n / (f - n), f * n / (f - n), n), 1, 1e-12) && Near(z(-n / (f - n), f * n / (f - n), f), 0, 1e-12));
    // eps from 1e-8 at y = 1 to 0.1 at y = 0; d from n at u = 0 to f at u = 1
    CHECK(Near(std::pow(10.0, -8.0 + 7.0 * 0.0), 1e-8, 1e-20) && Near(std::pow(10.0, -8.0 + 7.0), 0.1, 1e-15));
    CHECK(Near(n * std::pow(f / n, 1.0), f, 1e-9));
    // on a straight axis, 10 to 1000 is the right 99 per cent of a half
    CHECK(Near(1.0 - (10.0 - n) / (f - n), 0.99, 0.0005));
    CHECK(In(StepOf("03", 7), "Declare the input: `layout(location = 0) in vec2 v_uv;`"));
    CHECK(In(ReadFile(L + "04/lesson.md"), "    float u_time;\n    int   u_frame;\n} pc;"));
    // linear depth has a division too, and passes the sixth check
    CHECK(In(Section("linear depth"), "failing: ['Far away, standard depth cannot tell them apart', 'Far on the left, "
                                      "standard depth needs large separations']"));
}

TRACE(byhand_step10_questions)
{
    // Q1, Q2
    CHECK(Near(Depth(AStd, BStd, 2.0f), 0.9501, 0.00005) && Near(Depth(ARev, BRev, 2.0f), 0.0499, 0.00005));
    CHECK(In(Questions, "float32 0.950095") && In(Questions, "linear (d-n)/(f-n) 0.0019001900190019"));
    // Q3: 15101 gaps, 15102 counted, 28,442,625 distances, 24,060,815 reversed, 7,551 with 2^-23
    CHECK(Near((1.0 - 0.9990999) * std::ldexp(1.0, 24), 15101, 0.5));
    CHECK(In(Questions, "float32 distances from 100 to 1000: 28442625\n"));
    CHECK(In(Questions, "standard: different values 15102 from 0.9990999 to 1.0\n"));
    CHECK(In(Questions, "reversed: different values 24060815\n") && In(Questions, "1 - standard: different values 15102\n"));
    CHECK(In(Questions, "24-bit standard 15102\n") && In(Questions, "with 2^-23: 7550.586"));
    // Q4: the slope, 0.0238; counted 0.0241; 0.0477 and 0.00012
    const double slope = 1000.0 * 0.1 / (999.9 * 200.0 * 200.0);
    CHECK(Near(std::ldexp(1.0, -24) / slope, 0.0238, 0.00005));
    CHECK(In(Questions, "measured std 0.024096") && In(Questions, "with 2^-23 0.04767") && In(Questions, "no square 0.000119"));
    // Q5: 28 rows, from row 228; row 227's eps and white pixels; row 180 is 48 rows above
    int rows = 0, first = -1;
    for (int y = 0; y < 256; ++y)
        if (EpsAt(y) < std::ldexp(1.0, -24)) { ++rows; if (first < 0) first = y; }
    CHECK(rows == 28 && first == 228 && 228 - 180 == 48);
    CHECK(In(Picture, "rows 228 to 255, every pixel black in both halves: yes"));
    CHECK(In(Picture, "row 227 (eps 6.016e-08): white pixels, left half 44, right half 246"));
    CHECK(Near(EpsAt(180), 1.2e-6, 0.05e-6));
    // Q6: 661 at the centre, 649 at the corner, 8.1 not doubled, 955 straight
    CHECK(Near(DistAt(244), 661, 1) && Near(0.1 * std::pow(10000.0, 244.0 / 256.0), 649, 1));
    CHECK(Near(0.1 * std::pow(10000.0, 244.5 / 512.0), 8.1, 0.05) && Near(0.1 + 999.9 * (244.5 / 256.0), 955, 1));
    CHECK(Terminal(49, 53) && In(MakeLines(50, 50), "(244, 216)  standard: d =   661.2 m, eps = 1.2e-07"));
    CHECK(Near(661.2 * EpsAt(216), 0.00008, 0.000005));
}

TRACE(byhand_step11_answer)
{
    // the v_normal run: layer 1.4.357, the VUID, the picture drawn, 6 of 7
    CHECK(In(Vnormal, "== VK_LAYER_KHRONOS_validation 1.4.357 (the Vulkan SDK)"));
    CHECK(In(Vnormal, "VUID-RuntimeSpirv-OpEntryPoint-08743") && In(Vnormal, "wrote .frg_check.png (512x256)"));
    CHECK(In(Vnormal, "FAILED   The shader runs without validation errors") && In(Vnormal, "6 of 7 passing."));
    CHECK(Says("the checks gain a seventh line, \"The shader runs without validation errors\", which fails: 6 of 7."));
    // the rule is about any input the vertex stage does not write; v_normal is the one run
    CHECK(In(Fold(Vnormal), "Any user-defined variables shared between the OpEntryPoint of two shader stages, and declared "
                            "with Input as its Storage Class for the subsequent shader stage, must have all Location slots"));
    CHECK(Says("declaring an input it does not write here, `v_normal` for one, even without reading it, is a validation "
               "error.") && !In(Page, "v_world"));
    // the picture is drawn because shadertool's messenger answers VK_FALSE (shadertool/src/main.cpp), and Lesson 10,
    // Step 5 says what VK_FALSE does
    {
        const size_t cb = StMain.find("++g_validation_errors;");
        CHECK(cb != std::string::npos && StMain.find("return VK_FALSE;", cb) < StMain.find("// CLI", cb));
        CHECK(StMain.find("return VK_TRUE;", cb) > StMain.find("// CLI", cb));   // the callback answers nothing else
    }
    CHECK(In(StepOf("10", 5), "FRG's messenger answers `VK_FALSE`, and the layer then lets the call go on to the driver"));
    CHECK(Says("shadertool's messenger, which receives the layer's messages, answers `VK_FALSE`, so the layer lets the "
               "call go on (Lesson 10, Step 5) and the picture is still drawn"));
    // no history of the spec on the page; the straight axis's two failing checks as variants.out has them
    CHECK(!Says("That check was added to the spec"));
    CHECK(In(Section("the distance on a straight axis"), "failing: ['Near, standard depth tells apart a separation of "
                                                         "1e-6', 'Far on the left, standard depth needs large separations']"));
    // no precise: what it is for, and that no other compiler was tried
    CHECK(Says("Keep it anyway: on another GPU's compiler it is what stops the arithmetic being rearranged or fused; none "
               "was tried here."));
    // the checks list: 136 units, 32 to 980, 0.03 and 0.25, 0.43 units (less than half a unit)
    CHECK(In(Make, "(456, 180)  reversed: d =   135.8 m"));
    CHECK(In(Picture, "column 160 is d = 32.2, column 255 is d = 982.2"));
    CHECK(In(Spec, "region 160 120 256 227 mean 0.03 0.25") && DistAt(40) < 0.5);
    // fract and pow, as their lessons give them
    CHECK(In(StepOf("07", 13), "`fract(x)` is `x - floor(x)`, the part after the point"));
    CHECK(In(StepOf("09", 3), "`pow(x, n)` is x to the power n."));
    // the compiled shader: NoContraction on 11 operations, none without precise; 2 OpFDiv
    CHECK(In(Commands, "  the answer: OpFDiv 2; NoContraction on 11 instructions:"));
    CHECK(In(Commands, "  the answer without precise: OpFDiv 2; NoContraction on 0 instructions: none"));
    CHECK(In(StLib, "std::string cmd = \"glslangValidator -V --target-env vulkan1.3 -S \""));
    CHECK(In(SpecText, "This rearrangement can be prevented for particular operations by using the NoContraction decoration."));
    CHECK(Says("(`lessons/renders/43/commands.out`: 11 operations in the answer, none without `precise`)"));
    CHECK(Says("(`commands.out`: 2 `OpFDiv`)"));
    // the measured mistakes, each as the page gives it
    CHECK(Passes("the answer", 6));
    CHECK(Passes("reversed as 1 - standard", 5) && In(Section("reversed as 1 - standard"), "(456, 180): (0, 0, 0)"));
    CHECK(Passes("standard depth in both halves", 5) && In(Section("standard depth in both halves"), "(456, 180): (0, 0, 0)"));
    CHECK(Passes("linear depth", 4) && In(Section("linear depth"), "(244, 216): (255, 255, 255)"));
    CHECK(Passes("the halves swapped", 3) && Passes("no fract: u = v_uv.x * 2", 5) && Passes("u not doubled: u = v_uv.x", 5));
    CHECK(Near(0.1 * std::pow(10000.0, 2.0), 1e7, 1e-3));   // no fract: the right half runs to ten million
    CHECK(Near(0.1 * std::pow(10000.0, 160.5 / 512.0), 2, 0.25) && Near(0.1 * std::pow(10000.0, 255.5 / 512.0), 10, 0.2));
    CHECK(Passes("the distance on a straight axis", 4) && In(Section("the distance on a straight axis"), "(40, 180): (0, 0, 0)"));
    CHECK(Near(0.1 + 999.9 * (40.5 / 256.0), 158, 0.5));
    CHECK(Passes("the distance axis the other way round", 3));
    CHECK(Passes("the separation upside down", 4) && Passes("the separation on a straight axis", 4));
    CHECK(Passes("the separation added, not scaled", 4) && Passes("a tolerance in the comparison", 3));
    CHECK(std::nextafter(136.0f, 1000.0f) - 136.0f == std::ldexp(1.0f, 7 - 23) && 135.8f + 1.2e-6f == 135.8f);
    CHECK(Passes("no precise", 6) && In(Section("no precise"), "0 of 131072 pixels differ from the answer"));
    CHECK(Passes("the GPU's order, (a d + b) / d (not a mistake)", 6));
    CHECK(In(Section("the GPU's order, (a d + b) / d (not a mistake)"), "3725 of 131072 pixels differ from the answer"));
    CHECK(In(Picture, "left half 3437, right half 288") && In(Picture, "within 3 pixels of an edge between black and white "
                                                                        "in the answer: 3461"));
    // the region means the answer list quotes
    const char* means[] = {"answer                                   0.1155", "linear_depth                             1.0000",
                           "the_halves_swapped                       0.9901", "u_not_doubled_u_v_uv_x                   0.5712",
                           "the_distance_on_a_straight_axis          0.0195", "the_separation_upside_down               0.8586",
                           "the_separation_on_a_straight_axis        1.0000", "the_separation_added_not_scaled          0.0001",
                           "a_tolerance_in_the_comparison            0.0000"};
    for (const char* m : means) CHECK(In(Picture, m));
    CHECK(Says("the region is mostly white, mean 0.57") && Says("the region is all but black, mean 0.02"));
}

TRACE(byhand_citations)
{
    // every "Lesson NN, Step M" on the page: the page's words, and the text in that step that backs them
    struct Cite { const char* page; const char* lesson; int step; const char* there; };
    const Cite cites[] = {
        {"(Lesson 02, Step 5): drawn again there", "02", 5, "lavapipe, the GPU made of software"},
        {"as Lesson 03, Step 7 declared it", "03", 7, "Declare the input: `layout(location = 0) in vec2 v_uv;`"},
        {"the part after the point (Lesson 07, Step 13)", "07", 13, "`fract(x)` is `x - floor(x)`, the part after the point"},
        {"x to the power n (Lesson 09, Step 3)", "09", 3, "`pow(x, n)` is x to the power n."},
        {"(Lesson 10, Step 5: the layer that checks every call against Vulkan's rules)", "10", 5, "validation layer"},
        {"so the layer lets the call go on (Lesson 10, Step 5)", "10", 5, "and the layer then lets the call go on"},
        {"(Lesson 14, Step 3's Deeper box)", "14", 3, "@details Deeper: where Vulkan allows it"},
        {"the compiled form of a shader (Lesson 17, Step 2)", "17", 2, "SPIR-V is a list of words"},
        {"the depth test compares each new fragment's depth with it (Lesson 21, Step 19)", "21", 19,
         "compares a fragment's depth with the depth stored at its pixel"},
        {"Lesson 21, Step 19's `SetDepthTest(true, VK_COMPARE_OP_GREATER)`", "21", 19, "b.SetDepthTest(true, VK_COMPARE_OP_GREATER);"},
        {"divides x, y and z by w (Lesson 24, Step 1)", "24", 1, "after a division by w"},
        {"maps the divided z onto the stored depth (Lesson 24, Step 5)", "24", 5, "z_f = minDepth + (maxDepth - minDepth) z_d"},
        {"adds to every depth of a triangle (Lesson 25, Step 6)", "25", 6, "A value Vulkan adds to the depth of every fragment of a triangle"},
        {"flickering through each other (Lesson 25, Step 6)", "25", 6, "z-fighting|z-fighting|z-fighting|"},
        {"(Lesson 25, Step 7 has a reminder box)", "25", 7, "@details Need a reminder? A float's exponent"},
        {"Lesson 25, Step 7 used the same rule for a 32-bit depth [[buffer]]'s smallest step, r = 2^(e - 23)", "25", 7,
         "| `VK_FORMAT_D32_SFLOAT` (and `_S8_UINT`) | a `float` | 2^(e - 23)"},
        {"(`VK_FORMAT_D24_UNORM_S8_UINT` in Lesson 25, Step 7's table)", "25", 7, "`VK_FORMAT_D24_UNORM_S8_UINT` | a 24-bit whole number"},
    };
    for (const Cite& c : cites) {
        CHECK(Says(c.page));
        CHECK(In(StepOf(c.lesson, c.step), c.there));
    }
    // no other citation of a step on the page
    const std::regex any("Lesson [0-9]+, Step [0-9]+");
    CHECK(std::distance(std::sregex_iterator(Flat.begin(), Flat.end(), any), std::sregex_iterator()) == 17);
    // the page's pointers to its own Deeper boxes: each box is in the step named
    CHECK(Says("(Step 3's Deeper box counts the GPU's order, (a d + b) / d, too)") &&
          In(MyStep(3), "@details Deeper: the GPU's order of operations"));
    CHECK(Says("(Step 7's Deeper box says why so far up)") &&
          In(MyStep(7), "@details Deeper: why the reversed check sits so far above the band"));
    CHECK(Says("Step 4's Deeper box says why Vulkan allows it.") &&
          In(MyStep(4), "@details Deeper: Vulkan does not promise rounding to the nearest Rounding to the nearest value"));
    // Lesson 04's push-constant block, as the page gives it
    CHECK(Says("the push-constant block is Lesson 04's"));
    CHECK(In(ReadFile(L + "04/lesson.md"), "    float u_time;\n    int   u_frame;\n} pc;"));
}

TRACE(byhand_step12_tests)
{
    // each @tests title is one of the spec's six, and the values are the spec's
    const char* titles[] = {"Far away, standard depth cannot tell them apart", "Reversed, a separation of 1e-6 is told apart",
                            "Near, and far apart, both tell them apart", "Near, standard depth tells apart a separation of 1e-6",
                            "Far on the left, standard depth needs large separations", "Depth comes from a division"};
    CHECK(Count(Spec, "\ntitle ") == 6);
    for (const char* t : titles) {
        CHECK(In(Spec, std::string("\ntitle ") + t + "\n"));
        CHECK(In(Page, std::string("\n") + t + " | "));
    }
    CHECK(In(Spec, "pixel 244 216 rgb 0 0 0 tol 8") && In(Spec, "pixel 456 180 rgb 255 255 255 tol 8"));
    CHECK(In(Spec, "pixel 40 60 rgb 255 255 255 tol 8") && In(Spec, "pixel 40 180 rgb 255 255 255 tol 8"));
    CHECK(In(Spec, "requires OpFDiv"));
    CHECK(Says("has a mean brightness between 0.03 and 0.25 (0.12); a distance axis that is not doubled gives 0.57"));
    CHECK(Count(Page, "**Done when**") == 1);
    // At work: z-fighting as Lesson 25, Step 6 defines it
    CHECK(Says("Z-fighting, two [[surfaces]] flickering through each other (Lesson 25, Step 6)"));
    CHECK(In(StepOf("25", 6), "each winning the depth test at some pixels and losing at others"));
    // Where this shows up next
    CHECK(In(ReadFile(L + "44/lesson.md"), "title: Transparency and sort order"));
}
