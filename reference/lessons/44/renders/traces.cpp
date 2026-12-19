// Lesson 44's checks for maintainer/tools/traces.py 44. A shader lesson: its code blocks are maths notation, GLSL and shell
// commands, which renders/variants.py lists in NOT_CODE (the simulation, commands.py, measure44.py and
// turn/variants.py run them).
// What this file checks:
//   byhand_blocks_are_the_files: Step 11's declarations and answer are, character for character, the answer
//     shaders/step-11.frag, split at its first comment; measure44.py draws the same lines; the commands are the ones
//     commands.py typed.
//   the other byhand_ traces: every number the page works out, from the page's own formulas; every measured number it
//     quotes, found in the run that measured it (make.out, commands.out, turn/variants.out, turn/pixels.out,
//     turn/questions.out, the spec); and every claim about another lesson, found in it.
// The page's prose is checked folded (line breaks and runs of spaces made one space), so a sentence may wrap anywhere.
// Non-ASCII characters of the page are written as escapes (TIMES, MINUS), so the file reads the same in any code page.
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

#define TIMES "\xC3\x97"
#define MINUS "\xE2\x88\x92"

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

const std::string Page = ReadFile(L + "44/lesson.md");
const std::string Flat = Fold(Page);
bool Says(const std::string& sentence) { return In(Flat, Fold(sentence)); }
const std::string Make = ReadFile(L + "44/renders/make.out");
const std::string Commands = ReadFile(L + "44/renders/commands.out");
const std::string Variants = ReadFile(L + "44/turn/variants.out");
const std::string Pixels = ReadFile(L + "44/turn/pixels.out");
const std::string Questions = ReadFile(L + "44/turn/questions.out");
const std::string Spec = ReadFile(C + "shader-specs/lesson44.spec");
const std::string Answer = ReadFile(L + "44/shaders/step-11.frag");
const std::string Head = ReadFile(L + "44/renders/head.glsl");
const std::string Measure = ReadFile(L + "44/renders/measure44.py");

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
// The text of one step of a lesson's page, from its heading to the next heading of a step or a part.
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
// One mistake of turn/variants.out: its name's line and the line after it.
std::string Section(const std::string& name)
{
    const std::string v = "\n" + Variants;
    size_t at = v.find("\n" + name + " ");
    if (at == std::string::npos) return "";
    size_t nl = v.find('\n', at + 1);
    size_t end = v.find('\n', nl + 1);
    return v.substr(at + 1, end - at - 1);
}
bool Passes(const std::string& name, int n) { return In(Section(name), "lesson44.spec: " + std::to_string(n) + " of 6 passing."); }
bool PixelIs(const std::string& name, const std::string& pixel)   // e.g. "(384, 128): (128, 32, 64)"
{
    return In(Section(name), pixel);
}

// ---- the page's maths, in doubles
struct C4 { double r, g, b, a; };
C4 operator+(C4 x, C4 y) { return {x.r + y.r, x.g + y.g, x.b + y.b, x.a + y.a}; }
C4 operator*(C4 x, double k) { return {x.r * k, x.g * k, x.b * k, x.a * k}; }
C4 Over(C4 src, C4 dst) { return src + dst * (1.0 - src.a); }                     // premultiplied
C4 Pm(C4 c) { return {c.r * c.a, c.g * c.a, c.b * c.a, c.a}; }
C4 Straight(C4 src, C4 dst)                                                         // the figure's formula, AlphaBlend
{
    return {src.r * src.a + dst.r * (1 - src.a), src.g * src.a + dst.g * (1 - src.a), src.b * src.a + dst.b * (1 - src.a),
            src.a + dst.a * (1 - src.a)};
}
C4 TrueStraight(C4 src, C4 dst)                                                     // Step 2's second formula
{
    const double a = src.a + dst.a * (1 - src.a);
    auto ch = [&](double s, double d) { return (s * src.a + d * dst.a * (1 - src.a)) / a; };
    return {ch(src.r, dst.r), ch(src.g, dst.g), ch(src.b, dst.b), a};
}
const C4 kFar{1, 0, 0, 0.5}, kMid{0, 1, 0, 0.5}, kNear{0, 0, 1, 0.5}, kBlack{0, 0, 0, 1}, kNone{0, 0, 0, 0};
bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
bool Same(C4 x, C4 y, double tol = 1e-12)
{
    return Near(x.r, y.r, tol) && Near(x.g, y.g, tol) && Near(x.b, y.b, tol) && Near(x.a, y.a, tol);
}
// "( 31.9,  63.8, 127.5)" as measure44.py prints a colour out of 255
std::string Show(C4 c)
{
    char s[64];
    std::snprintf(s, sizeof s, "(%5.1f, %5.1f, %5.1f)", c.r * 255, c.g * 255, c.b * 255);
    return s;
}
int Store(double v) { return static_cast<int>(std::floor(v * 255 + 0.5)); }   // the course's GPU: the nearer, a half up
std::string Rgb(C4 c)
{
    return "(" + std::to_string(Store(c.r)) + ", " + std::to_string(Store(c.g)) + ", " + std::to_string(Store(c.b)) + ")";
}

// Step 9's model at pixel (x, y) of the 512 by 256 picture, at the pixel's centre
struct P2 { double x, y; };
P2 PanelP(int x, int y)
{
    const double u = (x + 0.5) / 512.0, v = (y + 0.5) / 256.0;
    double f = u * 2.0;
    f -= std::floor(f);
    return {f * 2.0 - 1.0, v * 2.0 - 1.0};
}
double In(P2 p, P2 c, double r = 0.45) { return std::hypot(p.x - c.x, p.y - c.y) < r ? 1.0 : 0.0; }
const P2 kFarC{-0.3, 0.2}, kMidC{0.3, 0.2}, kNearC{0.0, -0.3};
C4 Model(int x, int y)
{
    const P2 p = PanelP(x, y);
    const C4 far = Pm(kFar) * In(p, kFarC), mid = Pm(kMid) * In(p, kMidC), near = Pm(kNear) * In(p, kNearC);
    const C4 left = Over(near, Over(mid, Over(far, kBlack)));
    const C4 layer = Over(near, Over(mid, kNone));
    const C4 right = Over(layer, Over(far, kBlack));
    return (x + 0.5) / 512.0 >= 0.5 ? right : left;
}
} // namespace

TRACE(byhand_blocks_are_the_files)
{
    const size_t cut = Answer.find("// Porter and Duff's over");
    CHECK(cut != std::string::npos);
    CHECK(HasBlock(Answer.substr(0, cut)));                      // Step 11: the declarations and the constants
    CHECK(HasBlock(Answer.substr(cut)));                         // Step 11's answer: the two functions and main
    CHECK(Trim(Head) == Trim(Answer.substr(0, cut)));            // measure44.py draws with the same declarations
    CHECK(PageBlocks().size() == 7);   // Step 2's two formulas, Step 8's command, Step 9's maths, Step 11's two, Step 12's
    CHECK(HasBlock("shadertool.bat --file yours.frag --headless --size 512 256 --out mine.png\n"));
    CHECK(HasBlock("shadertool.bat --file yours.frag --check shader-specs/lesson44.spec --verbose\n"));
    // each command line appears once on the page (Steps 8 and 11 point to Step 12's), and commands.py typed both
    CHECK(Count(Page, "\nshadertool.bat ") == 2);
    CHECK(Says("Step 12 has the command that runs them."));
    CHECK(Says("and run the checks with Step 12's command."));
    CHECK(In(Commands, "== the page's shadertool.bat lines: 2,"));
    CHECK(In(ReadFile(L + "44/renders/commands.py"), "if l.startswith('shadertool.bat ')"));
    CHECK(In(ReadFile(L + "44/renders/commands.py"), "(H.parent / 'shaders' / 'step-11.frag').read_text()"));
    // the simulation ran the answer: 6 of 6
    CHECK(In(ReadFile(L + "44/sim/summary.json"), "\"passing\": 6"));
    CHECK(In(ReadFile(L + "44/sim/final.txt"), "6 of 6 passing."));
    // measure44.py's right model is the answer after the declarations, line for line, without the comments
    std::istringstream body(Answer.substr(cut));
    int lines = 0;
    for (std::string line; std::getline(body, line);) {
        const size_t c = line.find("//");
        if (c != std::string::npos) line = line.substr(0, c);
        while (!line.empty() && line.back() == ' ') line.pop_back();
        if (line.empty()) continue;
        ++lines;
        CHECK(In(Measure, line));
    }
    CHECK(lines == 16);   // the two functions, main's name, its braces and its 11 lines
    CHECK(In(Measure, "RIGHT = PRE + '''"));
    // Windows only: no Linux command or word left on the page
    CHECK(!In(Page, "Linux") && !std::regex_search(Page, std::regex("\\.sh\\b")) && !In(Page, "./shadertool"));
}

TRACE(byhand_step1_depth)
{
    CHECK(In(StepOf("02", 1), "The shader that runs once for each pixel a primitive covers and decides that pixel's colour."));
    CHECK(Says("The fragment shader runs once for each pixel a triangle covers (Lesson 02, Step 1); a fragment is the "
               "piece of the triangle at one such pixel."));
    CHECK(In(StepOf("21", 19), "The depth test (Step 1) compares a fragment's depth with the depth stored at its pixel, by "
                               "its comparison (`LESS`: keep it if it is nearer; `GREATER`: if it is farther), and the depth "
                               "write stores the new depth when it passes."));
    CHECK(Says("For an opaque [[surface]], the depth test decides the pixel (Lesson 21, Step 19): it compares each "
               "fragment's depth with the depth stored at its pixel and keeps the fragment only if it is nearer, and the "
               "depth write then stores the new depth."));
}

TRACE(byhand_step2_over)
{
    // make.out 1-3: far to near both ways, and near to far
    CHECK(Terminal(1, 3) && Terminal(4, 4));
    const C4 s = Straight(kNear, Straight(kMid, Straight(kFar, kBlack)));
    const C4 p = Over(Pm(kNear), Over(Pm(kMid), Over(Pm(kFar), kBlack)));
    const C4 r = Over(Pm(kFar), Over(Pm(kMid), Over(Pm(kNear), kBlack)));
    CHECK(Same(s, p));                                          // the two forms agree over opaque black
    CHECK(Same(p, C4{0.125, 0.25, 0.5, 1.0}));                  // an eighth, a quarter, a half
    CHECK(In(MakeLines(2, 2), "far to near, straight           " + Show(s)));
    CHECK(In(MakeLines(3, 3), "far to near, premultiplied      " + Show(p)));
    CHECK(In(MakeLines(4, 4), "near to far, premultiplied      " + Show(r)));
    CHECK(Show(r) == "(127.5,  63.8,  31.9)");
    // arithmetic in numpy: measure44.py calls shadertool (st) only after these lines are printed
    {
        const std::string pre = Measure.substr(0, Measure.find("PRE = '''"));
        CHECK(Count(pre, "st(") == 1);   // def st( only
        CHECK(In(pre, "import numpy as np"));
    }
    CHECK(Says("This is arithmetic, worked out in numpy (a Python library for arrays of numbers), with no GPU:"));
    // the GPU stores 32 64 128, a half rounded up (127.5 -> 128): make.out's right column at (128, 128) and (128, 51)
    CHECK(Rgb(p) == "(32, 64, 128)");
    CHECK(In(MakeLines(15, 15), "(128, 128)  (32, 64, 128)") && In(MakeLines(18, 18), "(128,  51)  (0, 0, 128)"));
    CHECK(Says("The numbers are not whole, and the course's GPU stores 32 64 128 for them (Step 7). Only 127.5 is a tie, "
               "which a GPU may store as 127 or 128 (the Deeper box below); the checks allow 8 either side."));
    // only 127.5 is a tie: 31.875 and 63.75 are each nearer one whole number
    CHECK(Near(p.r * 255, 31.875, 1e-9) && Near(p.g * 255, 63.75, 1e-9) && Near(p.b * 255, 127.5, 1e-9));
    for (double v : {p.r * 255, p.g * 255, p.b * 255})
        CHECK((std::fabs(v - std::floor(v) - 0.5) < 1e-9) == (v == p.b * 255));
    CHECK(Count(Spec, " tol 8\n") == 5);
    CHECK(Says("127.5 is exactly between 127 and 128, so either is allowed; the course's GPU stores 128."));
    // the true straight formula is over when dst is opaque, and the figure's is not when dst is see-through
    const C4 d{0.3, 0.6, 0.9, 1.0};
    CHECK(Same(TrueStraight(kMid, d), Straight(kMid, d)));
    const C4 lay = TrueStraight(kNear, TrueStraight(kMid, kNone));
    CHECK(Near(lay.g * 255, 85.0, 1e-9) && Near(lay.b * 255, 170.0, 1e-9) && Near(lay.a, 0.75, 1e-12));
    CHECK(In(Pixels, "Step 4 the layer in true straight colour: (0.0, 85.0, 170.0) alpha 0.75"));
}

TRACE(byhand_step4_layer)
{
    CHECK(Terminal(5, 11));
    const C4 lay_s = Straight(kNear, Straight(kMid, kNone));
    const C4 lay_p = Over(Pm(kNear), Over(Pm(kMid), kNone));
    CHECK(Same(lay_s, lay_p));
    CHECK(In(MakeLines(6, 6), "the layer, drawn straight       " + Show(lay_s) + " alpha 0.75"));
    CHECK(In(MakeLines(7, 7), "the layer, drawn premultiplied  " + Show(lay_p) + " alpha 0.75"));
    CHECK(MakeLines(8, 8) == "  the two equal in all four channels: yes\n");
    const C4 scene = Over(Pm(kFar), kBlack);
    CHECK(In(MakeLines(9, 9), "put over straight               " + Show(Straight(lay_s, scene))));
    CHECK(In(MakeLines(10, 10), "put over premultiplied          " + Show(Over(lay_p, scene))));
    CHECK(In(MakeLines(11, 11), "drawn straight, put over premultiplied: " + Show(Over(lay_s, scene))));
    CHECK(Rgb(Straight(lay_s, scene)) == "(32, 48, 96)" && Rgb(Over(lay_p, scene)) == "(32, 64, 128)");
    CHECK(Says("The [[layer]] itself is the same in both forms, colour 0 64 128 with alpha 0.75"));
    CHECK(Says("Put over the scene with the straight formula, it gives 32 48 96"));
    CHECK(Says("Step 4's line \"the two equal in all four channels: yes\"."));
    // associativity: premultiplied over is, for any colours; the figure's straight formula is not
    const C4 A{0.2, 0.1, 0.4, 0.6}, B{0.3, 0.05, 0.1, 0.35}, Cc{0.7, 0.2, 0.9, 0.8};
    CHECK(Same(Over(A, Over(B, Cc)), Over(Over(A, B), Cc)));
    CHECK(!Same(Straight(kNear, Straight(kMid, scene)), Straight(Straight(kNear, Straight(kMid, kNone)), scene), 1e-3));
    // true straight over, with the division, is associative too (straight colours in, straight colours out)
    const C4 sa{0.5, 0.25, 0.75, 0.6}, sb{0.1, 0.9, 0.4, 0.35}, sc{0.7, 0.2, 0.9, 0.8};
    CHECK(Same(TrueStraight(sa, TrueStraight(sb, sc)), TrueStraight(TrueStraight(sa, sb), sc), 1e-12));
    // Going deeper's algebra: 1 - (a + b (1 - a)) = (1 - a)(1 - b)
    for (double a : {0.0, 0.3, 0.5, 1.0})
        for (double b : {0.0, 0.25, 0.9}) CHECK(Near(1 - (a + b * (1 - a)), (1 - a) * (1 - b), 1e-12));
}

TRACE(byhand_step5_blend_states)
{
    const std::string s12 = StepOf("21", 12);
    CHECK(In(s12, "| `AlphaBlend` | on | `SRC_ALPHA` | `ONE_MINUS_SRC_ALPHA` | `ONE` | `ONE_MINUS_SRC_ALPHA` |"));
    CHECK(In(s12, "| `Additive` | on | `ONE` | `ONE` | `ONE` | `ONE` |"));
    CHECK(In(s12, "| `PremultipliedAlpha` | on | `ONE` | `ONE_MINUS_SRC_ALPHA` | `ONE` | `ONE_MINUS_SRC_ALPHA` |"));
    CHECK(In(s12, "BlendStateFor"));
    CHECK(In(StepOf("21", 1), "One object for every fixed choice of a draw"));
    CHECK(Says("A pipeline is one Vulkan object holding every fixed choice of a draw, blending among them (Lesson 21, Step 1)."));
    CHECK(Says("is `R = Rs0 " TIMES " Sr + Rd " TIMES " Dr` for each colour channel and `A = As0 " TIMES " Sa + Ad " TIMES
               " Da` for alpha"));
    CHECK(Says("Lesson 21's `Additive` with all four factors `ONE`"));
    // AlphaBlend's state on premultiplied targets leaves premultiplied colour: the layer of Step 4, and black
    const C4 onBlack = Straight(kNear, kBlack);
    CHECK(Same(onBlack, Over(Pm(kNear), kBlack)));
    CHECK(Says("the blend unit was not run here, and its arithmetic above comes from the equation in the specification."));
}

TRACE(byhand_step6_other_lessons)
{
    CHECK(In(ReadFile(L + "45/lesson.md"), "## Step 7 " "\xC2\xB7" " Alpha to coverage"));
    CHECK(In(StepOf("45", 7), "alpha"));
    CHECK(In(ReadFile(L + "45/lesson.md"), "title: Multisampling and resolve"));
    CHECK(In(ReadFile(L + "46/lesson.md"), "title: Gamma and colour spaces"));
    CHECK(In(ReadFile(L + "45/lesson.md"), "@fixit 44a"));
}

TRACE(byhand_step7_checks_measured)
{
    CHECK(Terminal(12, 19) && Terminal(20, 25));
    // the five pixels: Step 9's model gives make.out's right column
    const int px[5][2] = {{128, 128}, {384, 128}, {422, 115}, {128, 51}, {128, 153}};
    for (int i = 0; i < 5; ++i) {
        char head[32];
        std::snprintf(head, sizeof head, "(%3d, %3d)  ", px[i][0], px[i][1]);
        CHECK(In(MakeLines(15 + i, 15 + i), std::string(head) + Rgb(Model(px[i][0], px[i][1]))));
        CHECK(!In(MakeLines(15 + i, 15 + i), "*"));   // each patch one colour
    }
    // what the pixels are: three overlap; only green and blue; blue alone; only red and green
    auto cover = [](int x, int y) {
        const P2 p = PanelP(x, y);
        return std::to_string(int(In(p, kFarC))) + std::to_string(int(In(p, kMidC))) + std::to_string(int(In(p, kNearC)));
    };
    CHECK(cover(128, 128) == "111" && cover(384, 128) == "111" && cover(422, 115) == "011" && cover(128, 51) == "001" &&
          cover(128, 153) == "110");
    CHECK(Says("where the three overlap in each panel, where only green and blue overlap in the right panel, where blue "
               "is alone in the left one, and where only red and green overlap in the left one."));
    // each wrong picture fails at least one check; alpha outside differs only at the last pixel
    CHECK(In(MakeLines(21, 21), "right                6 of 6 passing"));
    for (int n = 22; n <= 25; ++n) CHECK(!In(MakeLines(n, n), "6 of 6"));
    CHECK(In(MakeLines(19, 19), "(32, 64, 0)"));
    const std::regex rgb3("\\([0-9]+, [0-9]+, [0-9]+\\)");
    for (int n = 15; n <= 19; ++n) {
        const std::string l = MakeLines(n, n);
        std::vector<std::string> cols;
        for (std::sregex_iterator i(l.begin(), l.end(), rgb3), e; i != e; ++i) cols.push_back(i->str());
        CHECK(cols.size() == 5);   // right, then the four wrong ones; "alpha outside" is the last column
        if (cols.size() == 5) CHECK((cols[4] == cols[0]) == (n != 19));
    }
    CHECK(Says("At the other four pixels that picture is the lesson's."));
    // the machine, and the shipped file
    CHECK(In(StepOf("02", 5), "lavapipe"));
    CHECK(Says("Each picture on this page, and each colour read back from one, was drawn with `shadertool` on the "
               "course's software GPU, Mesa's lavapipe on Windows 11, `llvmpipe (LLVM 21.1.7, 256 bits)` (Lesson 02, "
               "Step 5); no other GPU has been tried. The outputs this page shows are in `lessons/renders/44/make.out`."));
    CHECK(Count(Page, "@terminal ") == Count(Page, "@terminal renders/make.out "));
    CHECK(ReadFile(C + "lessons/renders/44/make.out") == Make);   // the shipped copy is the same run
    for (const std::string* s : {&Make, &Commands, &Variants})
        CHECK(In(*s, "== the GPU (shadertool --info)\n  device              : llvmpipe (LLVM 21.1.7, 256 bits)\n"));
    // length, as Lesson 04, Step 5 has it
    CHECK(In(StepOf("04", 5), "| `length(v)` | how long a vector is:"));
    CHECK(Says("a sixth that looks for `length`, how long a vector is (Lesson 04, Step 5), which every disc needs for "
               "the distance from its centre."));
    // SPIR-V, as Lesson 17, Step 2 has it
    CHECK(In(StepOf("17", 2), "SPIR-V"));
    CHECK(Says("its SPIR-V (Lesson 17, Step 2: the binary form a shader is compiled to for Vulkan)"));
}

TRACE(byhand_step7_how_measured)
{
    CHECK(Says("Five of the maintainer's scripts (not in your copy) made the numbers on this page: `measure44.py`, whose "
               "output is `make.out`; `turn/variants.py`, which makes each mistake Step 11's answer lists, one at a time, "
               "and runs the checks on it; `turn/pixels.py`, which reads the pixels Step 10's worked answers quote from "
               "those pictures; `turn/questions.py`, which works Step 10's answers; and `commands.py`, which types the "
               "page's commands as printed, compares `mine.png` with the checks' own picture and reads the compiled "
               "answer, whose output is `commands.out`."));
    CHECK(In(ReadFile(L + "44/turn/questions.py"), "Q1") && In(Questions, "Q5 "));
    CHECK(In(StepOf("10", 5), "validation layer"));
    const std::string variants = ReadFile(L + "44/turn/variants.py");
    const std::string commands = ReadFile(L + "44/renders/commands.py");
    const std::string pixels = ReadFile(L + "44/turn/pixels.py");
    CHECK(In(pixels, "V = Path(__file__).resolve().parent / 'variants'") && !In(pixels, "shadertool"));
    CHECK(!In(ReadFile(L + "44/turn/questions.py"), "shadertool"));
    for (const std::string* s : {&Measure, &variants, &commands})
        CHECK(In(*s, "shadertool.bat") && In(*s, "'validation layers not installed' in "));
    CHECK(In(Measure, "'--headless', '--strict'") && In(variants, "'--headless', '--strict'"));
    CHECK(Count(Measure, "kind='render'") == 2 && Count(variants, "kind='render'") == 1);
    const std::string none = "of which it ran without the validation layer: 0";
    CHECK(std::regex_search(Make, std::regex("shadertool runs: [0-9]+, " + none)));
    CHECK(In(Make, " renders with --strict (exit non-zero on any validation error), all exit 0\n"));
    CHECK(In(Make, " --check runs (a validation error adds a failing check); validation errors reported: 0\n"));
    CHECK(std::regex_search(Variants, std::regex("== shadertool runs: [0-9]+, " + none)));
    CHECK(In(Variants, " renders with --strict (exit non-zero on any validation error): all exit 0\n"));
    CHECK(In(Variants, " --check runs (a validation error adds a failing check); validation errors reported: 0\n"));
    CHECK(In(Commands, "  runs without the validation layer: 0; runs that reported validation errors: 0\n"));
    // every total is of 6
    const std::regex passing("[0-9]+ of ([0-9]+) passing");
    int totals = 0;
    for (const std::string* s : {&Make, &Variants, &Commands})
        for (std::sregex_iterator i(s->begin(), s->end(), passing), e; i != e; ++i, ++totals) CHECK((*i)[1] == "6");
    CHECK(totals == 5 + 17 + 1);   // make.out; the answer and 16 mistakes; commands.out
    CHECK(Says("Every render of `measure44.py` and `turn/variants.py` was made with `--strict` and exited without an "
               "error, every total reads \"of 6\", and the page's two commands, typed as printed, reported no validation "
               "error."));
    CHECK(In(Make, "== the validation layer of the runs above\n  VK_LAYER_KHRONOS_validation 1.4.357, "
                   "VkLayer_khronos_validation.json (the Vulkan SDK's)\n"));
    CHECK(In(ReadFile("C:/VulkanSDK/1.4.357.0/Bin/VkLayer_khronos_validation.json"), "\"api_version\": \"1.4.357\""));
    const std::string noship = ReadFile(L + "44/renders/.noship");
    for (const char* f : {"measure44.py", "commands.py"}) CHECK(In(noship, std::string("\n") + f + "\n"));
}

TRACE(byhand_step8_mine_png)
{
    CHECK(In(Commands, "> shadertool.bat --file yours.frag --headless --size 512 256 --out mine.png\n  exit code 0\n"));
    CHECK(In(Commands, "  mine.png 512 x 256; the checks' picture 512 x 256\n  pixels that differ, in any channel: 0\n"));
    CHECK(In(Spec, "render size 512 256 time 0.0 geometry quad"));
    CHECK(Says("To look at your own picture exactly as the checks see it, write it to a file and open `mine.png`:"));
    CHECK(Says("`shadertool`'s [[quad]], the flat square that fills the picture, 512 by 256"));
}

TRACE(byhand_step9_model)
{
    // the near disc is the top one: y 0 at the top
    CHECK(PanelP(128, 0).y < -0.99 && PanelP(128, 255).y > 0.99);
    CHECK(In(Answer, "layout(location = 0) in vec2 v_uv;       // where on the quad: 0 to 1 across, 0 to 1 down"));
    // a panel is 256 by 256: one unit of p is 128 pixels both ways
    CHECK(Near(PanelP(129, 0).x - PanelP(128, 0).x, 1.0 / 128, 1e-12) && Near(PanelP(0, 1).y - PanelP(0, 0).y, 1.0 / 128, 1e-12));
    // the panels are the same picture: the model's left and right agree at every pixel
    bool same = true;
    for (int y = 0; y < 256; ++y)
        for (int x = 0; x < 256; ++x) same = same && Same(Model(x, y), Model(x + 256, y), 1e-12);
    CHECK(same);
    CHECK(In(Pixels, "the answer, left panel against right panel, pixels that differ: 0"));
    // not premultiplied: full blue over black
    CHECK(Rgb(Over(kNear, kBlack)) == "(0, 0, 255)");
    // in scaling rgb only keeps alpha 0.5: red and green over black through a near disc that is not there
    const C4 ghost{0, 0, 0, 0.5};
    const C4 rg = Over(Pm(kMid), Over(Pm(kFar), kBlack));
    CHECK(Rgb(rg) == "(64, 128, 0)" && Rgb(Over(ghost, rg)) == "(32, 64, 0)");
    // the layer starting at (0, 0, 0, 0) changes nothing over anything
    CHECK(Same(Over(kNone, rg), rg));
    CHECK(Says("Multiplying it by its alpha again is Step 4's 32 48 96."));
    // the table's radius and centres are the answer's, and the ones this model draws with
    CHECK(In(Page, "| `r` | each disc's radius, `kRadius`, in `p`'s units | 0.45 |\n") &&
          In(Answer, "const float kRadius = 0.45;"));
    CHECK(In(Page, "| the centres | where each disc sits in `p` | far (" MINUS "0.3, 0.2), mid (0.3, 0.2), near (0, "
                   MINUS "0.3) |\n"));
    CHECK(In(Answer, "length(p - vec2(-0.3,  0.2))") && In(Answer, "length(p - vec2( 0.3,  0.2))") &&
          In(Answer, "length(p - vec2( 0.0, -0.3))"));
    CHECK(kFarC.x == -0.3 && kFarC.y == 0.2 && kMidC.x == 0.3 && kMidC.y == 0.2 && kNearC.x == 0.0 && kNearC.y == -0.3);
    // Step 11: "The lines from `far` on are Step 9's maths, line for line."
    CHECK(Says("The lines from `far` on are Step 9's maths, line for line."));
    for (const char* pair : {"left panel      = over(near, over(mid, over(far, background)))",
                             "layer           = over(near, over(mid, (0, 0, 0, 0)))",
                             "right panel     = over(layer, over(far, background))",
                             "far             = pm(kFar) " TIMES " in(far's centre)"})
        CHECK(In(Page, pair));
    for (const char* line : {"vec4 inOrder = Over(near, Over(mid, Over(far, background)));",
                             "vec4 layer   = Over(near, Over(mid, vec4(0.0)));",
                             "vec4 viaLayer = Over(layer, Over(far, background));",
                             "vec4 far = Premultiply(kFar) * inFar,"})
        CHECK(In(Answer, line));
    // Step 9: "Scaled in its rgb only, it is Step 7's \"alpha outside\"."
    CHECK(Says("Scaled in its rgb only, it is Step 7's \"alpha outside\"."));
}

TRACE(byhand_step10_questions)
{
    // Q1
    const P2 p = PanelP(128, 51);
    const double d = std::hypot(p.x - 0.0, p.y + 0.3);
    CHECK(In(Page, "@question 0.298 0.005\n") && Near(d, 0.298, 0.0005));
    CHECK(Near(p.x, 0.0039, 0.00005) && Near(p.y, -0.5977, 0.00005));
    CHECK(Near(std::hypot(p.x + 0.3, p.y - 0.2), 0.85, 0.005) && Near(std::hypot(p.x - 0.3, p.y - 0.2), 0.85, 0.005));
    CHECK(Near(std::hypot(p.x, -p.y + 0.3), 0.898, 0.0005));                       // y up
    CHECK(Near(std::hypot(128.5 / 256, 51.5 / 256 + 0.3), 0.709, 0.0005));         // no * 2 - 1
    CHECK(std::fabs(0.898 - 0.298) > 0.005 && std::fabs(0.709 - 0.298) > 0.005);
    CHECK(In(Questions, "Q1 p at (128, 51): 0.00390625 -0.59765625 from near 0.2976818804581915"));
    CHECK(Passes("y up: the picture upside down", 3));
    CHECK(Says("measured, that picture fails three checks."));
    // Q2: red under blue at (-0.15, -0.05), and the pixel (108, 121)
    const C4 q2 = Over(Pm(kNear), Over(kNone, Over(Pm(kFar), kBlack)));
    CHECK(In(Page, "@question 63.75 1\n**Red under blue.**") && Near(q2.r * 255, 63.75, 1e-9));
    CHECK(Near(Over(Pm(kFar), Over(Pm(kNear), kBlack)).r * 255, 127.5, 1e-9) &&
          Near(Over(Pm(kFar), Over(Pm(kNear), kBlack)).b * 255, 63.75, 1e-9));
    const P2 q = PanelP(108, 121);
    CHECK(Near(q.x, -0.15, 0.005) && Near(q.y, -0.05, 0.005));
    CHECK(In(q, kFarC) == 1 && In(q, kMidC) == 0 && In(q, kNearC) == 1);
    CHECK(In(Pixels, "Q2 the answer, pixel (108, 121): rgb(64, 0, 128)  7 x 7 patch one colour: yes"));
    CHECK(Rgb(Model(108, 121)) == "(64, 0, 128)");
    // Q3: a layer of three
    const C4 l3 = Over(Pm(kNear), Over(Pm(kMid), Over(Pm(kFar), kNone)));
    CHECK(In(Page, "@question 0.875 0.005\n") && Near(l3.a, 0.875, 1e-12) && Near(1 - 0.5 * 0.5 * 0.5, 0.875, 1e-12));
    CHECK(std::fabs(1.5 - 0.875) > 0.005 && std::fabs(0.125 - 0.875) > 0.005);
    CHECK(Near(1 - l3.a, 0.125, 1e-12) && Near(0.5 * 0.5 * 0.5, 0.125, 1e-12) && Near(0.5 * 3, 1.5, 1e-12));
    CHECK(Says("so an eighth of the background still shows. Adding the alphas gives 1.5, more than the whole pixel. "
               "Multiplying them gives 0.125, the eighth that shows through, not the part covered."));
    // Q4: the layer put over with the straight formula
    const C4 q4 = Straight(C4{0, 0, 0.5, 0.5}, kBlack);
    CHECK(In(Page, "@question 63.75 1\n**The [[layer]] put over") && Near(q4.b * 255, 63.75, 1e-9));
    CHECK(In(Pixels, "Q4 pixel (384, 51): the answer rgb(0, 0, 128)  the layer premultiplied again rgb(0, 0, 64)  "
                     "AlphaBlend's arithmetic throughout rgb(0, 0, 64)"));
    CHECK(std::fabs(127.5 - 63.75) > 1);
    // the checks that catch it: (422, 115) and (384, 128), by their titles in the spec
    CHECK(Says("The checks catch it where green and blue overlap, (422, 115), and where all three do, (384, 128)."));
    CHECK(In(Section("the layer premultiplied again when put over"),
             "failing: ['A layer drawn first gives the same picture', 'Through the layer, two discs over black']\n"));
    CHECK(In(Spec, "pixel 384 128 rgb 32 64 128 tol 8\ntitle A layer drawn first gives the same picture") &&
          In(Spec, "pixel 422 115 rgb 0 64 128 tol 8\ntitle Through the layer, two discs over black"));
    // Q5: how wide a disc is
    CHECK(In(Page, "@question 115.2 1\n") && Near(0.9 * 128, 115.2, 1e-9));
    CHECK(In(Pixels, "Q5 the answer, left panel: pixels with blue 128 in row 89: 116  in column 128: 115"));
    CHECK(std::fabs(57.6 - 115.2) > 1 && std::fabs(230.4 - 115.2) > 1);
    CHECK(In(Questions, "Q5 diameter px: 115.2  radius 57.6  p 0 to 1 230.4"));
}

TRACE(byhand_step11_answer_list)
{
    CHECK(Passes("the answer", 6));
    CHECK(Passes("near to far, everywhere", 2) && PixelIs("near to far, everywhere", "(128, 128): (128, 64, 32)") &&
          PixelIs("near to far, everywhere", "(384, 128): (128, 64, 32)"));
    CHECK(Passes("the order reversed in the left panel only", 4) &&
          PixelIs("the order reversed in the left panel only", "(128, 128): (128, 64, 32)") &&
          PixelIs("the order reversed in the left panel only", "(128, 153): (128, 64, 0)"));
    CHECK(Passes("the order reversed inside the layer only", 4) &&
          PixelIs("the order reversed inside the layer only", "(422, 115): (0, 128, 64)"));
    CHECK(Passes("the layer under the far disc", 5) && PixelIs("the layer under the far disc", "(384, 128): (128, 32, 64)"));
    const std::string ab = "AlphaBlend's arithmetic throughout, colours not premultiplied";
    CHECK(Passes(ab, 4) && PixelIs(ab, "(384, 128): (32, 48, 96)") && PixelIs(ab, "(422, 115): (0, 48, 96)"));
    CHECK(Passes("the layer premultiplied again when put over", 4) &&
          In(Pixels, "the layer premultiplied again and AlphaBlend's arithmetic throughout, pixels that differ: 0"));
    CHECK(Passes("not premultiplied", 1) && PixelIs("not premultiplied", "(128, 51): (0, 0, 255)") &&
          In(Section("not premultiplied"), "'Over black, a half-covering disc halves its colour', 'Where only red"));
    CHECK(Passes("the layer starting opaque black", 5) && PixelIs("the layer starting opaque black", "(384, 128): (0, 64, 128)"));
    CHECK(Passes("Over keeping what is behind's alpha", 5) &&
          PixelIs("Over keeping what is behind's alpha", "(384, 128): (128, 64, 128)"));
    // the variant is an over that keeps dst.a: the layer's alpha stays 0, so it hides nothing
    CHECK(In(ReadFile(L + "44/turn/variants.py"),
             "vec4 Over(vec4 src, vec4 dst) { return vec4(src.rgb + dst.rgb * (1.0 - src.a), dst.a); }"));
    {
        auto keep = [](C4 s, C4 d) { return C4{s.r + d.r * (1 - s.a), s.g + d.g * (1 - s.a), s.b + d.b * (1 - s.a), d.a}; };
        const C4 lay = keep(Pm(kNear), keep(Pm(kMid), kNone));
        const C4 scene = keep(Pm(kFar), kBlack);
        CHECK(lay.a == 0.0 && Same(keep(lay, scene), lay + scene));   // alpha 0: the scene comes through whole
        CHECK(Rgb(keep(lay, scene)) == "(128, 64, 128)");
    }
    CHECK(Says("The [[layer]]'s alpha stays 0, so it hides nothing: (384, 128) is rgb(128, 64, 128)."));
    CHECK(Passes("only the colour scaled by the coverage", 5) &&
          PixelIs("only the colour scaled by the coverage", "(128, 153): (32, 64, 0)"));
    CHECK(In(Spec, "# check at (128, 153) was added on 11 November: a colour whose coverage stays 0.5 outside its disc passed the other"));
    CHECK(Passes("no fract: one panel across the picture", 1) && Passes("the panel from 0 to 1, no * 2 - 1", 1) &&
          Passes("inside and outside swapped", 1));
    CHECK(Passes("y up: the picture upside down", 3) && PixelIs("y up: the picture upside down", "(128, 51): (0, 0, 0)"));
    const std::string sq = "the squared distance against the radius";
    CHECK(Passes(sq, 3) && In(Section(sq), "'A disc is a distance from its centre'") && PixelIs(sq, "(422, 115): (32, 64, 128)"));
    CHECK(Near(std::sqrt(0.45), 0.67, 0.005));
    CHECK(In(Pixels, "the disc reaches 0.6708; (422, 115) is 0.6705 from the far centre"));
    CHECK(Passes("the panels swapped", 6));
    CHECK(In(Variants, "the panels swapped                               lesson44.spec: 6 of 6 passing.  failing: []\n"
                       "                                                 pixels: {(128, 128): (32, 64, 128), (384, 128): (32, 64, 128), "
                       "(422, 115): (0, 64, 128), (128, 51): (0, 0, 128), (128, 153): (64, 128, 0)}\n"
                       "                                                 0 of 131072 pixels differ from the answer"));
    // OpSelect: the choice is compiled to one select, with no branch
    CHECK(In(Commands, "  OpSelect: 1; OpBranchConditional: 0; Length: 3\n"));
    CHECK(Says("glslang, the GLSL compiler `shadertool` runs, compiles it to `OpSelect`, a choice between two values, "
               "not a branch."));
    CHECK(In(ReadFile(C + "shadertool/src/main.cpp"), "compile_glsl(o.frag, \"frag\")") &&
          In(ReadFile(C + "shadertool/src/main.cpp"), "so glslangValidator can compile it"));
}

TRACE(byhand_step12_tests_table)
{
    CHECK(In(Page, "Where all three overlap, the nearest counts most | pixel (128, 128): 32 64 128") &&
          In(Spec, "pixel 128 128 rgb 32 64 128 tol 8\ntitle Where all three overlap, the nearest counts most"));
    CHECK(In(Page, "A layer drawn first gives the same picture | pixel (384, 128): 32 64 128") &&
          In(Spec, "pixel 384 128 rgb 32 64 128 tol 8\ntitle A layer drawn first gives the same picture"));
    CHECK(In(Page, "Through the layer, two discs over black | pixel (422, 115): 0 64 128") &&
          In(Spec, "pixel 422 115 rgb 0 64 128 tol 8\ntitle Through the layer, two discs over black"));
    CHECK(In(Page, "Over black, a half-covering disc halves its colour | pixel (128, 51): 0 0 128") &&
          In(Spec, "pixel 128 51 rgb 0 0 128 tol 8\ntitle Over black, a half-covering disc halves its colour"));
    CHECK(In(Spec, "pixel 128 153 rgb 64 128 0 tol 8\ntitle Where only red and green overlap, green counts twice as much as red"));
    CHECK(In(Spec, "requires GLSL.Length\ntitle A disc is a distance from its centre"));
    CHECK(In(Commands, "  6 of 6 passing\n  exit code 0\n"));
}

TRACE(byhand_other_lessons)
{
    CHECK(In(StepOf("03", 7), "`layout(location = 0) in vec2 v_uv;`"));
    CHECK(Says("The input is the [[quad]]'s `v_uv`, as Lesson 03, Step 7 declared it, the push-constant block is "
               "Lesson 04's"));
    CHECK(In(StepOf("04", 1), "layout(push_constant)") || In(Fold(ReadFile(L + "04/lesson.md")), "layout(push_constant) uniform PC"));
    CHECK(!Says("every member"));
    // the warm-up: fixit 43a's right half looks like the left
    const std::string f43 = Fold(ReadFile(FRGP_REPO "/reference/fixits/43a/page.md"));
    CHECK(In(f43, "yet the right half looks exactly like the left."));
    CHECK(In(f43, "is 1 - z computed from a depth that has already been rounded?"));
    CHECK(In(Page, "@fixit 43a\n"));
    // the straight-alpha and premultiplied terms are this lesson's (TERMS.md)
    // (\x7B is an opening brace, written so that traces.py's brace count is not thrown off by a string)
    CHECK(In(Page, "\x7B\x7Bstraight alpha|straight-alpha|") && In(Page, "\x7B\x7Bpremultiplied alpha|premultiplied-alpha|"));
}
