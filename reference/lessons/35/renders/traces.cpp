// Lesson 35's checks for maintainer/tools/traces.py 35. A shader lesson: its code blocks are GLSL, a formula and a shell
// command, which renders/variants.py lists in NOT_CODE (the simulation, commands.py, measure35.py and turn/variants.py
// run them). What this file checks:
//   byhand_blocks_are_the_files: Step 12's declarations and answer are, character for character, the answer
//     shaders/step-12.frag, split at `void main()`; Step 1's two lines are Lesson 09's answer; Step 13's command is the
//     one commands.py typed.
//   the other byhand_ traces: every number the page works out, from the page's own formulas; every measured number it
//     quotes, found in the run that measured it (make.out, commands.out, turn/variants.out, turn/questions.out, the
//     spec); every claim about shadertool, found in its source; every claim about another lesson, found in it.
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
const double Pi = 3.14159265358979;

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
// Line breaks and runs of spaces made one space.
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

const std::string Page = ReadFile(L + "35/lesson.md");
const std::string Flat = Fold(Page);
bool Says(const std::string& sentence) { return In(Flat, Fold(sentence)); }
const std::string Make = ReadFile(L + "35/renders/make.out");
const std::string Commands = ReadFile(L + "35/renders/commands.out");
const std::string Variants = ReadFile(L + "35/turn/variants.out");
const std::string Questions = ReadFile(L + "35/turn/questions.out");
const std::string Spec = ReadFile(C + "shader-specs/lesson35.spec");
const std::string Answer = ReadFile(L + "35/shaders/step-12.frag");
const std::string Head = ReadFile(L + "35/renders/head.glsl");
const std::string Measure = ReadFile(L + "35/renders/measure35.py");
const std::string StMain = ReadFile(C + "shadertool/src/main.cpp");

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

// One line of turn/variants.out, from its name to the end of the line, and the failing line under it if any.
std::string Variant(const std::string& name)
{
    size_t at = Variants.find(name + " ");
    if (at == std::string::npos || (at > 0 && Variants[at - 1] != '\n')) return "";
    size_t end = Variants.find('\n', at);
    std::string s = Variants.substr(at, end - at);
    if (end + 1 < Variants.size() && Variants[end + 1] == ' ') s += Variants.substr(end, Variants.find('\n', end + 1) - end);
    return s;
}
bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
// One number of a line of make.out, as printed: the k-th (from 0) number of line n.
double Num(int n, int k)
{
    const std::string line = MakeLines(n, n);
    std::regex re("-?[0-9]+(\\.[0-9]+)?");
    int i = 0;
    for (auto it = std::sregex_iterator(line.begin(), line.end(), re); it != std::sregex_iterator(); ++it, ++i)
        if (i == k) return std::stod(it->str());
    return -1e9;
}
double Factor(double s) { return (s + 8) / (8 * Pi); }
double Exact(double s) { return 8 * Pi * (s + std::pow(2.0, -s / 2)) / ((s + 2) * (s + 4)); }
} // namespace

TRACE(byhand_blocks_are_the_files)
{
    const size_t cut = Answer.find("void main()");
    CHECK(cut != std::string::npos);
    CHECK(HasBlock(Answer.substr(0, cut)));                      // Step 12: the declarations and the constants
    CHECK(HasBlock(Answer.substr(cut)));                         // Step 12's answer: main, to the end
    CHECK(Trim(Head) == Trim(Answer.substr(0, cut)));            // head.glsl, which measure35.py draws with, is the same
    CHECK(PageBlocks().size() == 5);   // Step 1's two lines, Step 7's formula, Step 12's two blocks, Step 13's command
    // Step 1: Lesson 09's highlight and its last line, as its answer has them (comments and indent left out)
    const std::string l09 = ReadFile(L + "09/shaders/step-9.frag");
    CHECK(In(l09, "    float specular = pow(max(0.0, dot(N, H)), 32.0);"));
    CHECK(In(l09, "    out_color = vec4((ambient + diffuse) * material + vec3(specular), 1.0);"));
    CHECK(HasBlock("float specular = pow(max(0.0, dot(N, H)), 32.0);\n"
                   "out_color = vec4((ambient + diffuse) * material + vec3(specular), 1.0);\n"));
    // Step 7's formula block, and the answer computes it: f = albedo / pi + kSpecular * factor * lobe; times kLight cosL
    CHECK(HasBlock("f      = albedo / π  +  kSpecular × (s + 8) / (8π) × max(0, N · H)^s\n"
                   "colour = f × kLight × max(0, N · L)\n"));
    CHECK(In(Answer, "float norm = (kShininess + 8.0) / (8.0 * kPi);"));
    CHECK(In(Answer, "vec3 f = kAlbedo / kPi + vec3(kSpecular * norm * lobe);"));
    CHECK(In(Answer, "out_color = vec4(f * kLight * cosL, 1.0);"));
    CHECK(In(Answer, "float lobe = pow(max(dot(N, H), 0.0), kShininess);"));
    CHECK(In(Answer, "float cosL = max(dot(N, L), 0.0);"));
    // measure35.py's right model is the answer's, written in one line
    CHECK(In(Measure, "vec3 f = kAlbedo / kPi + vec3(kSpecular * (kShininess + 8.0) / (8.0 * kPi) * pow(max(dot(N, H), 0.0), kShininess));"));
    // Step 13's command: once on the page (Steps 9 and 12 point to it); commands.py typed it: 4 of 4, exit code 0
    CHECK(HasBlock("shadertool.bat --file yours.frag --check shader-specs/lesson35.spec --verbose\n"));
    CHECK(Count(Page, "\nshadertool.bat ") == 1);
    CHECK(Says("Step 13 has the command that runs them."));
    CHECK(Says("Then write `main` yourself, and run Step 13's command."));
    CHECK(In(Commands, "== the page's shadertool.bat lines: 1, each typed into cmd in the course folder, yours.frag the answer"));
    CHECK(In(Commands, "> shadertool.bat --file yours.frag --check shader-specs/lesson35.spec --verbose\n"));
    CHECK(In(Commands, "  4 of 4 passing.\n  exit code 0\n"));
    CHECK(In(Commands, "  runs without the validation layer: 0; runs that reported validation errors: 0"));
    CHECK(In(Commands, "  device              : llvmpipe (LLVM 21.1.7, 256 bits)"));
    CHECK(In(ReadFile(L + "35/renders/commands.py"), "if l.startswith('shadertool.bat ')"));
    CHECK(In(ReadFile(L + "35/renders/commands.py"), "(H.parent / 'shaders' / 'step-12.frag').read_text()"));
    // the simulation ran the answer: 4 of 4
    CHECK(In(ReadFile(L + "35/sim/summary.json"), "\"passing\": 4"));
    CHECK(In(ReadFile(L + "35/sim/final.txt"), "4 of 4 passing."));
}

TRACE(byhand_step1_highlight)
{
    // Lesson 09, Step 3: the halfway vector, the shininess, the table of half widths; Step 7's model
    CHECK(In(StepOf("09", 3), "that is `H`, the *halfway vector*, `L + V` made unit length again"));
    CHECK(In(StepOf("09", 3), "An exponent used this way is called the *shininess*."));
    CHECK(In(StepOf("09", 3), "| 32 | 12 degrees | this lesson's |"));
    CHECK(Says("`H`, the *halfway vector*, `L + V` made length 1 again (Lesson 09, Step 3)"));
    CHECK(Says("so the smaller and shinier the spot (Lesson 09, Step 3's table)"));
    CHECK(std::pow(1.0, 8) == 1 && std::pow(1.0, 128) == 1);
    // @terminal 33-40: plain 1.00, 0.34, 0.09 of s = 8, peaks 0.40, 0.38, 0.37; normalised 0.80, peaks 0.25 to 2.00
    CHECK(Terminal(33, 40));
    CHECK(In(MakeLines(33, 33), "== the highlight alone, kSpecular * lobe * kLight * cosL, scaled so no pixel clips:"));
    CHECK(In(MakeLines(36, 36), "(0.34 of s = 8)  peak 0.38") && In(MakeLines(37, 37), "(0.09 of s = 8)  peak 0.37"));
    CHECK(In(MakeLines(35, 35), "peak 0.40"));
    CHECK(Says("Plain, the light in the highlight falls to a third at s = 32 and to 0.09 at s = 128, while its peak stays "
               "at about 0.4."));
    // no pixel reaches 255: measure35.py asserts it for every one of these pictures, and divides by the scale
    CHECK(In(Measure, "assert max(reds) < 255, (label, s)") && In(Measure, "totals[(label, s)] = sum(reds) / scale"));
    CHECK(Says("each picture is drawn at a scale where no pixel reaches 255, and its sum divided by that scale."));
    // the pictures: plain-8/128 are the model with the plain lobe, weighted by cosL
    CHECK(In(Measure, "keep(path, f'35-plain-{s}.png')") && In(Measure, "keep(path, f'35-normalised-{s}.png')"));
}

TRACE(byhand_step1_measurements)
{
    CHECK(Says("Each measurement on this page was made with `shadertool` on the course's software GPU, Mesa's lavapipe on "
               "Windows 11, `llvmpipe (LLVM 21.1.7, 256 bits)` (Lesson 02, Step 5). The outputs it shows are in "
               "`lessons/renders/35/make.out`."));
    CHECK(In(StepOf("02", 5), "lavapipe"));
    CHECK(In(StepOf("10", 5), "validation layer"));
    CHECK(Count(Page, "@terminal ") == Count(Page, "@terminal renders/make.out "));
    CHECK(ReadFile(C + "lessons/renders/35/make.out") == Make);   // the shipped copy is the same run
    CHECK(ReadFile(C + "lessons/renders/35/commands.out") == Commands);
    // the GPU and the layer, recorded in make.out's last two sections, in variants.out and commands.out
    CHECK(In(Make, "== the validation layer of the runs above\n  VK_LAYER_KHRONOS_validation 1.4.357,"));
    CHECK(In(Make, "  shadertool runs: 31, of which it ran without the validation layer: 0\n"));
    CHECK(In(Make, "    23 renders with --strict (exit non-zero on any validation error), all exit 0\n"));
    CHECK(In(Make, "    8 --check runs (a validation error adds a failing check; every total above is of 4)\n"));
    CHECK(In(Make, "== the GPU (shadertool --info)\n  device              : llvmpipe (LLVM 21.1.7, 256 bits)\n"));
    CHECK(In(Variants, "shadertool runs: 26: renders with --strict, all exit 0, and --check runs, every total of 4; "
                       "without the validation layer: 0"));
    CHECK(In(Variants, "the GPU (shadertool --info): device              : llvmpipe (LLVM 21.1.7, 256 bits)"));
    // every render with --strict: measure35.py's and variants.py's render calls
    CHECK(In(Measure, "r = st('--file', f, '--headless', '--strict',"));
    CHECK(In(ReadFile(L + "35/turn/variants.py"), "'--headless', '--strict',"));
    // every --check total in the outputs reads "of 4"
    CHECK(Count(Make, " of 4 passing") == 8 && Count(Variants, " of 4 passing.") == 13 &&
          !std::regex_search(Make + Variants + Commands, std::regex("of [0-35-9] passing")));
    // shadertool: --strict exits non-zero on a validation error; a --check run adds a failing check for one
    CHECK(In(StMain, "--strict               exit non-zero if any validation error occurred"));
    CHECK(In(StMain, "\" validation error(s) during the render\""));
    CHECK(Says("A render with `--strict` exits with an error on any validation error; a run with `--check` counts a "
               "validation error as one more failing check, so its total would not read \"of 4\". Every render was made "
               "with `--strict` and exited without an error, every total reads \"of 4\", and Step 13's command reported "
               "no validation error."));
    CHECK(Says("`make.out`'s sections \"the validation layer of the runs above\" and \"the GPU (shadertool --info)\" name "
               "the layer, 1.4.357, and the GPU."));
    CHECK(Says("Three of the maintainer's scripts (not in your copy) made the numbers on this page: `measure35.py`, whose "
               "output is `make.out`; `turn/questions.py`, which works Step 11's answers; and `turn/variants.py`"));
    // Windows only: no Linux command or word left on the page
    CHECK(!In(Page, "Linux") && !std::regex_search(Page, std::regex("\\.sh\\b")) && !In(Page, "./shadertool"));
    CHECK(!In(Page, "SPIR-V"));
}

TRACE(byhand_step2_rule)
{
    // @terminal 1-4: 2 pi, pi, Lambert 1.00000
    CHECK(Terminal(1, 4));
    CHECK(In(MakeLines(2, 2), "sum of d omega:           6.28319   (2 pi = 6.28319)"));
    CHECK(In(MakeLines(3, 3), "sum of cos(theta) d omega: 3.14159   (pi = 3.14159)"));
    CHECK(In(MakeLines(4, 4), "Lambert, f = albedo / pi: reflects 1.00000 of the light, times the albedo"));
    CHECK(Says("half that sphere, a solid angle of 2π ([Maths day M5](maths:5))"));
    CHECK(Says("The sums on this page cut the hemisphere into 2,000 rings by 4,000 slices, each weighted by its solid "
               "angle:"));
    CHECK(In(Measure, "n = 2000") && In(Measure, "ph = (np.arange(2 * n) + 0.5)"));
    // M5: the cosine over the hemisphere is pi; the sine and the cosine; its title
    const std::string m5 = ReadFile(C + "math-weekends/M5-solid-angles.html");
    CHECK(In(m5, "Solid angles and hemisphere integrals") && In(m5, "Maths day"));
    CHECK(In(m5, "sin θ is geometry") && In(m5, "cos θ is physics"));
    // albedo (0.5, ...) sends back half the red; Lesson 09's line leaves the pi out
    CHECK(Says("A [[surface]] of albedo (0.5, 0.28, 0.22) sends back half of the red that arrives."));
    CHECK(In(StepOf("09", 7), "colour = (ambient + max(0, N · L)) × material + pow(max(0, N · H), 32)"));
    CHECK(In(StepOf("09", 2), "That is Lambert's cosine law."));
    CHECK(Says("The rule's cosine, towards V, is not the shader's `cosL`, which is towards L: Lambert's cosine, how spread out the light arriving is (Lesson 09, Step 2)."));
    CHECK(!In(Flat, "That cosine is not") && In(Flat, "The rule: f times the cosine towards V") && In(Answer, "float cosL = max(dot(N, L), 0.0);"));
    // the rule is said once, in the text: the figure holds no copy of it (review G1)
    CHECK(!In(ReadFile(L + "35/diagrams.py"), "The rule:") && Count(Flat, "comes to at most 1") == 1);
    CHECK(Says("Two words come first, because the rule below needs them."));
}

TRACE(byhand_step3_lobe)
{
    CHECK(Terminal(5, 14));
    CHECK(In(MakeLines(8, 8), "1   2.860    2.342    1.024    0.839"));
    CHECK(In(MakeLines(10, 10), "16   1.117    0.388    1.067    0.370"));
    CHECK(In(MakeLines(11, 11), "32   0.657    0.196    1.046    0.312"));
    CHECK(In(MakeLines(14, 14), "256   0.096    0.025    1.008    0.258"));
    CHECK(Says("At s = 1 the lobe sends back 2.86 times the light that arrives: it makes light. At s = 16 about 1.1, and "
               "from there down: 0.66 at s = 32, 0.096 at s = 256."));
    // the light at 60 degrees from the normal: L = (sin, 0, cos)
    CHECK(In(Measure, "L = np.array([np.sin(theta_light), 0.0, np.cos(theta_light)])"));
    CHECK(Says("(0 degrees from the normal) and at 60 degrees from the normal:"));
}

TRACE(byhand_step4_factor)
{
    CHECK(Near(Factor(8), 0.64, 0.005) && Near(Factor(32), 1.59, 0.005) && Near(Factor(128), 5.41, 0.005));
    CHECK(Says("0.64 at s = 8, 1.59 at s = 32, 5.41 at s = 128."));
    // the normalised 0-degree column: 1.008 to 1.075, at most 7.5% more, at s = 8
    double lo = 9, hi = 0;
    for (int n = 8; n <= 14; ++n) { lo = std::min(lo, Num(n, 3)); hi = std::max(hi, Num(n, 3)); }
    CHECK(lo == 1.008 && hi == 1.075 && Num(9, 3) == 1.075);
    CHECK(Says("with the light straight down it sends back 1.008 to 1.075 of what arrives for every s in the table."));
    CHECK(Count(Flat, "7.5%") == 1 && Says("and at most 7.5% more."));   // once, in Going deeper (review G1, S2)
    CHECK(Count(Flat, "1.008 to 1.075") == 1);   // said once
    // the sphere: 0.80, and peaks 0.25 to 2.00
    CHECK(In(MakeLines(38, 38), "(1.00 of s = 8)  peak 0.25") && In(MakeLines(40, 40), "(0.80 of s = 8)  peak 2.00"));
    CHECK(Says("the light in the highlight at s = 128 is now 0.80 of s = 8's, while its peak climbs from 0.25 to 2.00"));
    // Deeper: with the light at the camera, 0.78 and 0.70: less, not more; 1.014 against 1.075
    CHECK(Terminal(41, 44));
    CHECK(In(MakeLines(43, 43), "(0.78 of s = 8)") && In(MakeLines(44, 44), "(0.70 of s = 8)") && 0.70 < 0.80);
    CHECK(In(Measure, "CAMERA = ('0', '1.2', '3.5')"));
    CHECK(In(MakeLines(13, 13), "128   0.187    0.049    1.014    0.266"));
    CHECK(Says("(1.014 against 1.075)"));
}

TRACE(byhand_step5_cosine)
{
    CHECK(Terminal(65, 65));
    const double lx = 4, ly = 2, lz = 0, cx = 0, cy = 1.2, cz = 3.5;
    const double ang = std::acos((lx * cx + ly * cy + lz * cz) / std::sqrt(lx * lx + ly * ly + lz * lz) /
                                 std::sqrt(cx * cx + cy * cy + cz * cz)) * 180 / Pi;
    CHECK(Near(ang, 81.7, 0.05));
    CHECK(In(MakeLines(65, 65), "seen from the centre: 81.7 degrees apart"));
    CHECK(Says("The light and the camera, seen from the sphere's centre, are 81.7 degrees apart:"));
    // shadertool's camera at time 0: (0, 1.2, 3.5); radius 3.5, height 1.2
    CHECK(In(StMain, "const float r = 3.5f;") && In(StMain, "cam[1] = 1.2f;"));
    CHECK(In(Measure, "keep(path, '35-right.png')") && In(Measure, "keep(path, f'35-{key.replace(\" \", \"-\")}.png')"));
}

TRACE(byhand_step6_not_mended)
{
    // the 60-degree normalised column: 0.26 to 0.84; 0.312, 0.266, 0.258
    double lo = 9, hi = 0;
    for (int n = 8; n <= 14; ++n) { lo = std::min(lo, Num(n, 4)); hi = std::max(hi, Num(n, 4)); }
    CHECK(lo == 0.258 && hi == 0.839);
    CHECK(Says("the normalised lobe sends back only 0.26 to 0.84 (Step 3's last column), and less the shinier it is: "
               "0.312, 0.266 and 0.258 at s = 32, 128 and 256."));
    // 0.5 + 0.3 x 1.046 = 0.81
    CHECK(Near(0.5 + 0.3 * 1.046, 0.81, 0.005) && 0.5 + 0.3 * 1.046 < 1);
    CHECK(Says("here kAlbedo's red, 0.5, plus kSpecular, 0.3, times the lobe's 1.046 at s = 32, is 0.81"));
    // Deeper: the facets' form, 1.000 and 0.971, 0.999, 1.000
    CHECK(Terminal(28, 32));
    CHECK(In(MakeLines(30, 30), "32   1.000    0.971") && In(MakeLines(31, 31), "128   1.000    0.999") &&
          In(MakeLines(32, 32), "256   1.000    1.000"));
    CHECK(In(Measure, "reflected((s + 2) / (2 * np.pi) * lobe(s, tl) / (4 * np.cos(tl) * cosV))"));
    CHECK(Says("sends back 1.000 straight down and, at 60 degrees, 0.971, 0.999 and 1.000 at s = 32, 128 and 256"));
}

TRACE(byhand_step8_checks)
{
    CHECK(Terminal(45, 54));
    CHECK(In(MakeLines(47, 47), "(172, 105)  (204, 181, 175)        57       80       63       31       80"));
    CHECK(In(MakeLines(48, 48), "(159, 108)  (69, 54, 50)           13       49       72       20       72"));
    CHECK(In(MakeLines(49, 49), "(185, 125)  (61, 35, 28)            1        0      126       35       34"));
    CHECK(In(MakeLines(50, 50), "the diffuse light alone against the right model: off by at most 2"));
    CHECK(In(MakeLines(52, 54), "(172, 105)  0.64\n  (159, 108)  0.42\n  (185, 125)  0.73"));
    CHECK(Says("the pixel where the light arrives most slanted of the three (the smallest cosine, 0.42)"));
    // every wrong model 35 or more off at one pixel at least: the smallest of the columns' largest
    int least = 999;
    for (int k = 0; k < 5; ++k) {
        int most = 0;
        for (int n = 47; n <= 49; ++n) most = std::max(most, int(Num(n, 5 + k)));
        least = std::min(least, most);
    }
    CHECK(least == 35);
    CHECK(Says("Every wrong model is 35 or more off at one pixel at least."));
    // the spec: these three pixels, tolerance 8
    CHECK(In(Spec, "pixel 172 105 rgb 204 181 175 tol 8") && In(Spec, "pixel 159 108 rgb 69 54 50 tol 8") &&
          In(Spec, "pixel 185 125 rgb 61 35 28 tol 8"));
    CHECK(In(Spec, "render size 256 256 time 0.0 geometry sphere light 4 2 0"));
    // the counts
    CHECK(Terminal(55, 61));
    CHECK(In(MakeLines(56, 61), "right          4 of 4 passing\n  plain lobe     2 of 4 passing\n  no cosL        2 of 4 "
                                "passing\n  no / pi        1 of 4 passing\n  factor on all  1 of 4 passing\n  Lesson 09  "
                                "    1 of 4 passing"));
    CHECK(Terminal(62, 64));
    CHECK(In(MakeLines(63, 63), "no max in pow  0 of 65536 pixels; the checks: 4 of 4 passing"));
    CHECK(In(MakeLines(64, 64), "no max on cosL 0 of 65536 pixels; the checks: 4 of 4 passing"));
    // Deeper: pow of a negative is undefined (Lesson 09, Step 7); the store clamps (the render target is UNORM)
    CHECK(In(StepOf("09", 7), "`pow` of a negative number is undefined in GLSL"));
    CHECK(In(StMain, "rt.color_format = VK_FORMAT_R8G8B8A8_UNORM;"));
    CHECK(In(ReadFile(C + "shader-specs/lesson09.spec"), "title The edge facing away keeps its ambient light"));
    CHECK(Says("So no check can see either, and both are checked by reading your code."));
}

TRACE(byhand_step9_task)
{
    CHECK(In(Spec, "requires GLSL.Pow"));
    CHECK(Says("read the three pixels of Step 8 within 8 in each channel, and look for a `pow` in the compiled shader."));
    CHECK(In(StMain, "--verbose") && In(StMain, "--check"));
}

TRACE(byhand_step10_symbols)
{
    // the table's values are the constants of the declarations
    CHECK(In(Head, "const vec3  kAlbedo    = vec3(0.5, 0.28, 0.22);") && In(Head, "const float kSpecular  = 0.3;") &&
          In(Head, "const float kShininess = 32.0;") && In(Head, "const float kLight     = 2.0;"));
    CHECK(Says("| `albedo` | the diffuse reflectance: how much of the light the colour sends back | `kAlbedo`, (0.5, 0.28, "
               "0.22) |"));
    CHECK(Says("| `V` | towards the camera | the camera's position, (0, 1.2, 3.5), minus the point |"));
    CHECK(Says("| `kLight` | the light's irradiance, square on: how much arrives per unit of area | 2 |"));
    CHECK(Says("0.3 keeps the two parts' sum below 1 (Step 6)."));
    // said once (review G1): pow of a negative is undefined (Step 10; Step 8's Deeper box points here); the cosine on
    // both parts (Step 5; Step 7 and Step 10 point there); Step 7 names three things easy to get wrong (review S1)
    CHECK(Count(Flat, "undefined in GLSL") == 1 && Says("the `pow` without its `max` has no defined value (Step 10)"));
    CHECK(Says("- **`f × kLight × cos`, with the lobe inside `f`**: Step 2's figure, the BRDF times the light arriving, "
               "once, for the diffuse and the highlight alike (Step 5)."));
    CHECK(Says("once, diffuse and specular together (Step 2's figure)") && !In(Flat, "weigh it as they weigh"));
    CHECK(Says("three things that are easy to get wrong are easy to see: the cosine on both parts (Step 5)"));
    CHECK(!In(Flat, "three mistakes are easy to see"));
    const std::string fig = ReadFile(L + "35/diagrams.py");
    CHECK(In(fig, "'kSpecular, times the factor (s + 8) / (8π), times the cosine'"));
}

TRACE(byhand_step11_questions)
{
    // each @question's answer and tolerance is questions.out's
    CHECK(In(Page, "@question 2.23 0.01\n") && In(Questions, "Q1 the factor at s = 48: answer 2.2282, tolerance 0.01"));
    CHECK(In(Page, "@question 59 1\n") && In(Questions, "Q2 the diffuse red at cosL 0.73: answer 59.2534, tolerance 1"));
    CHECK(In(Page, "@question 1.034 0.005\n") && In(Questions, "Q3 the normalised lobe at s = 48, from 0.464: answer 1.0339, tolerance 0.005"));
    CHECK(In(Page, "@question 0.918 0.005\n") && In(Questions, "Q4 red, diffuse plus specular, kSpecular 0.4: answer 0.9184, tolerance 0.005"));
    CHECK(In(Page, "@question 2.38 0.03\n") && In(Questions, "Q5 outside the cosine, how many times brighter, cosL 0.42: answer 2.3810, tolerance 0.03"));
    CHECK(!In(Questions, "INSIDE"));
    // Q1
    CHECK(Near(8 * Pi, 25.13, 0.005) && Near(56 / 25.13, 2.23, 0.005) && Near((48 + 8) / 8.0, 7, 0) &&
          Near(50 / (2 * Pi), 7.96, 0.005));
    // Q2: 0.159, 0.232, 59.3; measured 59 with the specular part out; the check reads 61; 186 and 94
    CHECK(Near(0.5 / Pi, 0.159, 0.0005) && Near(0.5 / Pi * 2 * 0.73, 0.232, 0.0005) &&
          Near(0.5 / Pi * 2 * 0.73 * 255, 59.3, 0.05));
    CHECK(In(Variant("the specular part taken out (Step 11, question 2: not a mistake the page lists)"), "(59, 33, 26)]"));
    CHECK(In(Variant("the answer"), "(61, 35, 28)]"));
    CHECK(Near(0.5 * 2 * 0.73 * 255, 186, 0.5) && Near(0.5 / Pi * 2 * 0.73 * 255 * Factor(32), 94, 0.5));
    CHECK(Says("stores exactly 59 there; the check reads 61, the other 2 the highlight's faint edge (Step 8). Without the "
               "division by π it is 186; with the factor on the diffuse too, 1.59 times as much, 94."));
    // Q3: 0.464 from the exact form; 1.034; 1.046 and 1.045
    CHECK(Near(Exact(48), 0.464, 0.0005) && In(Questions, "the plain lobe at s = 48, exact: 0.4640"));
    CHECK(Near(0.464 * 2.228, 1.034, 0.0005) && Near(0.657 * 1.592, 1.046, 0.0005) && Near(0.657 * 1.59, 1.045, 0.0005));
    CHECK(Num(11, 3) == 1.046 && Num(12, 3) == 1.027);
    CHECK(Near(0.464 / 0.657, 0.7, 0.01) && std::fabs(1.034 / 1.046 - 1) < 0.015);
    // Q4: 0.918, 0.478, 0.763
    CHECK(Near(0.5 + 0.4 * 1.046, 0.918, 0.0005) && Near(0.5 / 1.046, 0.478, 0.0005) &&
          Near(0.5 + 0.4 * 0.657, 0.763, 0.0005));
    // Q5: 2.38; the "no cosL" column of Step 8's table
    CHECK(Near(1 / 0.42, 2.38, 0.005));
    CHECK(Says("`1 / 0.42 = 2.38`. Step 8's table, column \"no cosL\", has what that does to the pixels the checks read."));
    CHECK(In(MakeLines(46, 46), "no cosL"));
}

TRACE(byhand_step12_practice)
{
    CHECK(In(Variant("the answer"), "4 of 4 passing.  pixels [(204, 181, 175), (69, 54, 50), (61, 35, 28)]"));
    // the five of Step 8 pass as many of the four as make.out counted
    CHECK(In(Variant("no factor, the plain lobe"), "2 of 4 passing.") && In(MakeLines(57, 57), "2 of 4"));
    CHECK(In(Variant("the highlight outside the cosine"), "2 of 4 passing.") && In(MakeLines(58, 58), "2 of 4"));
    CHECK(In(Variant("no division by pi on the diffuse"), "1 of 4 passing.") && In(MakeLines(59, 59), "1 of 4"));
    CHECK(In(Variant("the factor on the diffuse too"), "1 of 4 passing.") && In(MakeLines(60, 60), "1 of 4"));
    CHECK(In(Variant("Lesson 09's model, this colour, no ambient"), "1 of 4 passing.") && In(MakeLines(61, 61), "1 of 4"));
    CHECK(Says("Five are Step 8's wrong models, and each passes as many of the four as Step 8 counted: the plain lobe, the "
               "highlight outside the cosine, no division by π, the factor on the diffuse too, and Lesson 09's model. Six "
               "more:"));
    // six more
    CHECK(In(Variant("the factor (s + 2) / (2 pi)"), "2 of 4 passing.  pixels [(255, 255, 255),"));
    CHECK(In(Variant("the factor without its pi"), "2 of 4 passing.  pixels [(255, 255, 255),"));
    CHECK(In(Variant("the highlight tinted by the albedo"), "2 of 4 passing.  pixels [(128, 72, 56),"));
    CHECK(In(Variant("H not normalised"), "1 of 4 passing.  pixels [(255, 255, 255), (255, 255, 255), (255, 255, 255)]"));
    CHECK(In(Variant("no max inside the pow"), "4 of 4 passing.") && In(Variant("no max inside the pow"), " 0 pixels differ"));
    CHECK(In(Variant("no max on the cosine"), "4 of 4 passing.") && In(Variant("no max on the cosine"), " 0 pixels differ"));
    CHECK(Says("both pass all four, and change no pixel (Step 8)."));
    // Done when, once
    CHECK(Count(Flat, "Done when") + Count(Flat, "done when") == 1);
    CHECK(Says("**Done when** all four pass, with the `max` inside the power and the `max` on the cosine: no check can "
               "see either (Step 8), so keep both."));
}

TRACE(byhand_step13_checks)
{
    CHECK(In(Page, "The highlight carries the normalised energy | pixel (172, 105): 204 in red\n"));
    CHECK(In(Page, "The highlight fades with the light's cosine | pixel (159, 108): 69\n"));
    CHECK(In(Page, "The diffuse part is albedo over pi | pixel (185, 125): 61\n"));
    CHECK(In(Page, "The lobe is a pow | `GLSL.Pow`\n"));
    for (const char* t : {"title The highlight carries the normalised energy", "title The highlight fades with the light's cosine",
                          "title The diffuse part is albedo over pi", "title The lobe is a pow"})
        CHECK(In(Spec, t));
    CHECK(In(Commands, "  ok       The highlight carries the normalised energy\n  ok       The highlight fades with the "
                       "light's cosine\n  ok       The diffuse part is albedo over pi\n  ok       The lobe is a pow\n"));
}

TRACE(byhand_deeper_the_8)
{
    CHECK(Terminal(15, 20));
    for (int s : {1, 8, 32, 128}) {
        char want[64];
        std::snprintf(want, sizeof want, "exact %.4f", Exact(s));
        CHECK(In(Make, want));
    }
    CHECK(In(MakeLines(17, 17), "s =   1  summed 2.8603  exact 2.8603  fit 2.7925"));
    CHECK(In(MakeLines(19, 19), "s =  32  summed 0.6571  exact 0.6571  fit 0.6283"));
    CHECK(Says("2.79 at s = 1 against the exact 2.86, 0.63 at s = 32 against 0.66."));
    CHECK(Near(8 * Pi / 9, 2.79, 0.005) && Near(8 * Pi / 40, 0.63, 0.005));
    CHECK(Terminal(21, 27));
    CHECK(In(MakeLines(25, 25), "c = 8: below it everywhere") && In(MakeLines(24, 24), "c = 7: above it for s from"));
    CHECK(In(MakeLines(27, 27), "1.0003 (s = 0.01) to 1.0752 (s = 8.76)"));
    CHECK(Says("straight down, the factor never sends back less than the light that arrives, and at most 7.5% more."));
    // large s: the exact factor nears (s + 6) / (8 pi)
    CHECK(Near(1 / Exact(1000) / ((1000 + 6) / (8 * Pi)), 1, 0.001));
}

TRACE(byhand_other_lessons)
{
    // Lesson 38: F, and the split; its make.out: 1.323 for Lesson 35's model, 1.003 square on, below 1 at a slant
    const std::string m38 = ReadFile(L + "38/renders/make.out");
    CHECK(In(m38, "      0             1.323           1.043           1.003"));
    CHECK(In(m38, "     30             1.264           1.036           0.995"));
    CHECK(In(m38, "     85             1.052           1.020           0.959"));
    // Lesson 38 is being rewritten at the same time: its page shows these make.out lines and names this model at s = 8
    CHECK(In(Fold(ReadFile(L + "38/lesson.md")), "Lesson 35's model, at this lesson's s = 8 with its fixed specular of 0.3") ||
          In(Fold(ReadFile(L + "38/lesson.md")), "Lesson 35's model at this lesson's s = 8, a fixed specular of 0.3"));
    CHECK(In(ReadFile(L + "38/lesson.md"), "@terminal renders/make.out 4-10\n") &&
          In(m38, "== white albedo, s = 8: what each model sends back"));
    CHECK(In(Fold(ReadFile(L + "38/lesson.md")), "Schlick's Fresnel term"));
    CHECK(Says("Its sums over the hemisphere, worked as Step 2 here works them for a white albedo and s = 8, give 1.003 "
               "with the light square on and below 1 at every slant, where this lesson's model sends back 1.32."));
    CHECK(!In(Flat, "measured there") && Says("[Lesson 38](lesson:38) shows how shiny") && Near(1.323, 1.32, 0.005));   // 38's make.out row 0: 1.323, said to two places
    CHECK(In(Fold(ReadFile(L + "38/lesson.md")), "are arithmetic, not drawn: the sums are worked the way Lesson 35, Step 2 works them"));
    // Lesson 39: facets, and the division by 4 cos cos, with F and G its other two terms
    const std::string l39 = Fold(ReadFile(L + "39/lesson.md"));
    CHECK(In(l39, "title: A microfacet BRDF") || In(ReadFile(L + "39/lesson.md"), "title: A microfacet BRDF"));
    CHECK(In(l39, "## Step 3 · The division by 4 cos cos"));
    CHECK(In(l39, "(G, Smith's shadowing)") && In(l39, "(F, Lesson 38's Fresnel)"));
    // Lesson 134: bounces
    CHECK(In(ReadFile(L + "134/lesson.md"), "title: Path tracer scaffolding") && In(ReadFile(L + "134/lesson.md"), "bounce"));
    // the warm-up's fixit is 34a, shown here
    CHECK(In(Page, "@fixit 34a\n"));
}

TRACE(byhand_fixit_35a)
{
    // fixit 35a (on Lesson 36's page): the factor on the whole material; its run, and the numbers its text gives
    const std::string F = FRGP_REPO "/reference/fixits/35a/";
    const std::string page = Fold(ReadFile(F + "page.md"));
    const std::string broken = ReadFile(F + "broken.txt");
    CHECK(In(broken, "  0 of 3 passing.") && In(ReadFile(F + "fixed.txt"), "  3 of 3 passing."));
    CHECK(In(broken, "pixel (185, 125) is rgb(96, 54, 43), expected rgb(61, 35, 28)"));
    CHECK(In(page, "All three checks fail."));
    CHECK(Near(Factor(32), 1.59, 0.005) && Near(0.5 * Factor(32), 0.8, 0.005));
    CHECK(In(page, "at a shininess of 32 the factor is 1.59") && In(page, "0.8 of the red that arrives where it should be 0.5"));
    CHECK(In(page, "Lesson 35, Step 8 measured the colleague's version as \"on all\": 35 too bright at the pixel of diffuse "
                   "light alone.") && Num(49, 8) == 35);
    CHECK(In(ReadFile(L + "36/lesson.md"), "@fixit 35a"));
}
