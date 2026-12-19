// Lesson 39's checks for maintainer/tools/traces.py 39. A shader lesson: its code blocks are GLSL, formulas and shell
// commands, which renders/variants.py lists in NOT_CODE (the simulation, commands.py, measure39.py and turn/variants.py
// run them). What this file checks:
//   byhand_blocks_are_the_files: Step 8's declarations and Step 11's answer are, character for character, the answer
//     shaders/step-11.frag, split at `void main()`; the formulas of Steps 2, 4 and 9 are the answer's lines; Step 12's
//     two commands are the ones commands.py typed.
//   the other byhand_ traces: every number the page works out, from the page's own formulas; every measured number it
//     quotes, found in the run that measured it (make.out, commands.out, turn/variants.out, turn/questions.out,
//     turn/edge.out, turn/scenes/p39b.out, the specs); every claim about shadertool, found in its source; every claim
//     about another lesson, found in it.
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

const std::string Page = ReadFile(L + "39/lesson.md");
const std::string Flat = Fold(Page);
bool Says(const std::string& sentence) { return In(Flat, Fold(sentence)); }
const std::string Make = ReadFile(L + "39/renders/make.out");
const std::string Commands = ReadFile(L + "39/renders/commands.out");
const std::string Variants = ReadFile(L + "39/turn/variants.out");
const std::string Questions = ReadFile(L + "39/turn/questions.out");
const std::string Edge = ReadFile(L + "39/turn/edge.out");
const std::string Scenes = ReadFile(L + "39/turn/scenes/p39b.out");
const std::string Spec = ReadFile(C + "shader-specs/lesson39.spec");
const std::string SpecLow = ReadFile(C + "shader-specs/lesson39-low.spec");
const std::string Answer = ReadFile(L + "39/shaders/step-11.frag");
const std::string Head = ReadFile(L + "39/renders/head.glsl");
const std::string Measure = ReadFile(L + "39/renders/measure39.py");
const std::string VariantsPy = ReadFile(L + "39/turn/variants.py");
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
// This page's text from one heading to the next ## or # heading.
std::string Section(const std::string& head)
{
    size_t a = Page.find("\n" + head);
    if (a == std::string::npos) return "";
    size_t b = Page.find("\n## ", a + 1), c = Page.find("\n# ", a + 1);
    return Fold(Page.substr(a, std::min(b, c) - a));
}

// One entry of turn/variants.out: its name's line and the pixel line under it.
std::string Variant(const std::string& name)
{
    size_t at = Variants.find(name + " ");
    while (at != std::string::npos && at > 0 && Variants[at - 1] != '\n') at = Variants.find(name + " ", at + 1);
    if (at == std::string::npos) return "";
    size_t end = Variants.find('\n', at);
    size_t end2 = Variants.find('\n', end + 1);
    return Variants.substr(at, end2 - at);
}
bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }

// The model, as the page writes it (Step 9)
double DD(double c, double r) { const double a = r * r; const double d = c * c * (a * a - 1) + 1; return a * a / (Pi * d * d); }
double KK(double r) { return (r + 1) * (r + 1) / 8; }
double G1(double c, double k) { return c / (c * (1 - k) + k); }
} // namespace

TRACE(byhand_blocks_are_the_files)
{
    const size_t cut = Answer.find("void main()");
    CHECK(cut != std::string::npos);
    CHECK(HasBlock(Answer.substr(0, cut)));                      // Step 8: the declarations and the constants
    CHECK(HasBlock(Answer.substr(cut)));                         // Step 11's answer: main, to the end
    CHECK(Trim(Head) == Trim(Answer.substr(0, cut)));            // head.glsl, which measure39.py draws with, is the same
    // Step 2's formula, Step 4's, Step 8's declarations, Step 9's model, the answer, Step 12's two commands
    CHECK(PageBlocks().size() == 7);
    CHECK(HasBlock("a = roughness²\nD = a² / (π × (cos²(N to H) × (a² − 1) + 1)²)\n"));
    CHECK(HasBlock("k = (roughness + 1)² / 8\nG1(c) = c / (c × (1 − k) + k)        G = G1(cos(to L)) × G1(cos(to V))\n"));
    CHECK(HasBlock("a       =  roughness²\n"
                   "D       =  a² / (π × ((N · H)² × (a² − 1) + 1)²)\n"
                   "k       =  (roughness + 1)² / 8\n"
                   "G       =  G1(N · L) × G1(N · V),      G1(c) = c / (c × (1 − k) + k)\n"
                   "F       =  F0 + (1 − F0) × (1 − H · V)⁵\n"
                   "f       =  (1 − F) × albedo / π  +  D × G × F / max(0.001, 4 × (N · L) × (N · V))\n"
                   "colour  =  f × light × (N · L)\n"));
    // the answer computes each row of Step 9's model
    CHECK(In(Answer, "float a = kRoughness * kRoughness;"));
    CHECK(In(Answer, "float d = cosH * cosH * (a * a - 1.0) + 1.0;") && In(Answer, "float D = a * a / (kPi * d * d);"));
    CHECK(In(Answer, "float k = (kRoughness + 1.0) * (kRoughness + 1.0) / 8.0;"));
    CHECK(In(Answer, "float G = cosV / (cosV * (1.0 - k) + k) * (cosL / (cosL * (1.0 - k) + k));"));
    CHECK(In(Answer, "float F = kF0 + (1.0 - kF0) * pow(1.0 - max(dot(H, V), 0.0), 5.0);"));
    CHECK(In(Answer, "vec3 f = (1.0 - F) * kAlbedo / kPi + vec3(D * G * F / max(4.0 * cosL * cosV, 0.001));"));
    CHECK(In(Answer, "out_color = vec4(f * kLight * cosL, 1.0);"));
    CHECK(In(Answer, "float cosL = max(dot(N, L), 0.0);") && In(Answer, "float cosV = max(dot(N, V), 0.0);") &&
          In(Answer, "float cosH = max(dot(N, H), 0.0);"));
    // measure39.py's right model is the answer's lines (its comments left out)
    CHECK(In(Measure, "    float G = cosV / (cosV * (1.0 - k) + k) * (cosL / (cosL * (1.0 - k) + k));\n"));
    CHECK(In(Measure, "    vec3 f = (1.0 - F) * kAlbedo / kPi + vec3(D * G * F / max(4.0 * cosL * cosV, 0.001));\n"));
    CHECK(In(VariantsPy, "REF = (H.parent / 'shaders' / 'step-11.frag').read_text()"));
    // Step 12's two commands, each once on the page (Steps 8 and 11 point to them); commands.py typed them
    CHECK(HasBlock("shadertool.bat --file yours.frag --check shader-specs/lesson39.spec --verbose\n"));
    CHECK(HasBlock("shadertool.bat --file yours.frag --check shader-specs/lesson39-low.spec --verbose\n"));
    CHECK(Count(Page, "\nshadertool.bat ") == 2);
    CHECK(Says("Step 11 says what each check reads, and Step 12 has the commands that run them."));
    CHECK(Says("Then run Step 12's two commands."));
    CHECK(In(Section("## Step 12 "), "shadertool.bat --file yours.frag --check shader-specs/lesson39.spec --verbose"));
    CHECK(In(Section("## Step 12 "), "shadertool.bat --file yours.frag --check shader-specs/lesson39-low.spec --verbose"));
    CHECK(In(Commands, "== the page's shadertool.bat lines: 2, each typed into cmd in the course folder, yours.frag the answer"));
    CHECK(In(Commands, "> shadertool.bat --file yours.frag --check shader-specs/lesson39.spec --verbose\n"
                       "  Lesson 39 · A microfacet BRDF\n"));
    CHECK(In(Commands, "  6 of 6 passing.\n  exit code 0\n"));
    CHECK(In(Commands, "> shadertool.bat --file yours.frag --check shader-specs/lesson39-low.spec --verbose\n"));
    CHECK(In(Commands, "  1 of 1 passing.\n  exit code 0\n"));
    CHECK(Count(Commands, "  ok       ") == 7 && !In(Commands, "FAILED"));
    CHECK(In(Commands, "  runs without the validation layer: 0; runs that reported validation errors: 0"));
    CHECK(In(Commands, "  device              : llvmpipe (LLVM 21.1.7, 256 bits)"));
    const std::string cpy = ReadFile(L + "39/renders/commands.py");
    CHECK(In(cpy, "if l.startswith('shadertool.bat ')") && In(cpy, "(H.parent / 'shaders' / 'step-11.frag').read_text()"));
    // the simulation ran the answer: 6 of 6
    CHECK(In(ReadFile(L + "39/sim/summary.json"), "\"passing\": 6"));
    CHECK(In(ReadFile(L + "39/sim/final.txt"), "6 of 6 passing."));
}

TRACE(byhand_step1_mirrors)
{
    // Lesson 09, Step 3: H; Lesson 35, Step 3: the lobe; Step 6 and its Deeper box; Lesson 38, Step 5
    CHECK(In(StepOf("09", 3), "that is `H`, the *halfway vector*, `L + V` made unit length again"));
    CHECK(Says("H is half-way between L and V (Lesson 09, Step 3)."));
    CHECK(In(StepOf("35", 3), "a BRDF's shape drawn this way is called its *lobe*"));
    CHECK(Says("A lobe is the shape of a BRDF: how much light it sends towards each direction (Lesson 35, Step 3)."));
    CHECK(In(StepOf("35", 6), "the normalised lobe sends back only 0.26 to 0.84"));
    CHECK(Says("it sends back less light the more the light is at a slant (Lesson 35, Step 6)"));
    CHECK(In(StepOf("38", 5), "Lesson 39 builds that lobe"));
    CHECK(Says("does not appear (Lesson 38, Step 5)."));
    CHECK(In(StepOf("35", 6), "@details Deeper: the division, measured"));
    CHECK(In(StepOf("35", 6), "The same `pow` as a distribution of facets, with its factor (s + 2) / (2π)"));
    CHECK(In(StepOf("35", 6), "0.971, 0.999 and 1.000 at s = 32, 128 and 256"));
    CHECK(Says("Lesson 35, Step 6's Deeper box already measured one form of this, (s + 2) / (2π) × (N · H)^s / "
               "(4 cos(to L) cos(to V)), and found it kept the light at 60 degrees (0.971 to 1.000);"));
    // the figure's angles: L at 135, V at 15, H at 75 degrees, half-way
    const std::string dg = ReadFile(L + "39/diagrams.py");
    CHECK(In(dg, "ray(135, 70, 'L, to the light', INK)") && In(dg, "ray(15, 70, 'V, to the eye', INK)") &&
          In(dg, "ray(75, 74, 'H', BLUE)") && (135 + 15) / 2 == 75);
}

TRACE(byhand_step2_distribution)
{
    CHECK(In(StepOf("35", 2), "A *solid angle* measures a set of directions by the area they cover on a sphere of radius 1"));
    CHECK(In(StepOf("35", 2), "The *hemisphere* is every direction above the [[surface]]"));
    CHECK(Says("A solid angle measures a set of directions by the area they cover on a sphere of radius 1, and the "
               "hemisphere is every direction above the [[surface]] (Lesson 35, Step 2)."));
    // the sums: 1,000 rings by 2,000 slices, each weighted by sin(theta) dtheta dphi
    CHECK(In(Measure, "n = 1000\n") && In(Measure, "ph = (np.arange(2 * n) + 0.5) / (2 * n) * 2 * np.pi"));
    CHECK(In(Measure, "dw = (np.pi / 2 / n) * (2 * np.pi / (2 * n)) * np.sin(T)"));
    CHECK(Says("The sums on this page cut the hemisphere into 1,000 rings by 2,000 slices, each weighted by its solid "
               "angle, as Lesson 35's did:"));
    CHECK(In(StepOf("35", 2), "The sums on this page cut the hemisphere into 2,000 rings by 4,000 slices, each weighted by its solid angle"));
    CHECK(Terminal(1, 8));
    CHECK(In(MakeLines(3, 3), "roughness 0.10: 1.0021   peak D(1) =  3183.10"));
    CHECK(In(MakeLines(8, 8), "roughness 1.00: 1.0000   peak D(1) =     0.32"));
    for (int n = 4; n <= 8; ++n) CHECK(Near(Num(n, 1), 1.0, 0.00015));
    CHECK(Says("1 for every roughness (1.0021 at 0.1, where the peak is too narrow for the sum's cells)."));
    CHECK(Says("is 3183 at roughness 0.1 and 0.32 at 1"));
    // the peaks from the formula: 1 / (pi a^2)
    CHECK(Near(DD(1, 0.1), 3183.10, 0.01) && Near(DD(1, 0.4), 12.43, 0.005) && Near(DD(1, 1.0), 0.32, 0.005));
}

TRACE(byhand_step3_4_terms)
{
    CHECK(In(StepOf("35", 2), "of the light that arrives from L, how much leaves towards V"));
    CHECK(Says("The BRDF (Lesson 35, Step 2) is, of the light arriving from L, how much leaves towards V, per unit of "
               "solid angle."));
    // G1 is near 1 at a cosine near 1, 0 at 0, with Karis's k
    CHECK(Near(G1(1, KK(0.4)), 1, 1e-12) && G1(0, KK(0.4)) == 0 && G1(0.95, KK(0.4)) > 0.98);
    CHECK(Says("Each factor is close to 1 when its cosine is near 1, and falls to 0 as the cosine does."));
    const std::string dg = ReadFile(L + "39/diagrams.py");
    CHECK(In(dg, "('end', ['D times G times F, over 4 cos(to L) cos(to V)'"));
}

TRACE(byhand_step5_lobe)
{
    CHECK(Terminal(9, 16));
    CHECK(In(MakeLines(10, 10), "0      30      60      75      85   (degrees)"));
    CHECK(Num(12, 1) == 0.996 && Num(14, 1) == 0.975 && Num(16, 1) == 0.709);
    CHECK(Num(14, 5) == 1.498 && Num(16, 5) == 3.972);
    CHECK(Says("Without G, the lobe sends back about 1 square on for roughness 0.25 and 0.4 (0.996, 0.975), but 0.709 "
               "for 0.8; and more than arrives at a slant: 1.498 at 85 degrees for roughness 0.4, 3.972 for 0.8."));
    CHECK(In(Measure, "L = np.array([np.sin(tl), 0.0, np.cos(tl)])"));
    CHECK(Says("the light at each angle from the normal:"));
    // 45 degrees: the share of projected area, equal to the sums square on
    CHECK(Terminal(49, 50));
    CHECK(In(MakeLines(50, 50), "roughness 0.25: 0.996   roughness 0.40: 0.975   roughness 0.80: 0.709"));
    CHECK(Says("for roughness 0.8 those are 0.709 of the facets' projected area, the same numbers as the sums square on:"));
    // with G every sum is at most 1
    for (int n : {11, 13, 15})
        for (int k = 1; k <= 5; ++k) CHECK(Num(n, k) <= 1.0);
    CHECK(Says("With G, every sum is at most 1."));
    // the outcome: the sums are arithmetic (Step 7), the sphere is measured; At work points back to Step 5
    CHECK(Says("Worked out: that the distribution adds up as it must, and what the lobe sends back at each angle with "
               "and without G; measured: the sphere drawn each way."));
    CHECK(Says("The sums of Steps 2, 5 and 6 are arithmetic, with no GPU."));
    CHECK(Says("A sum above 1 for the lobe alone, F = 1, is a bug; a sum below 1 is the light Step 5 says this model "
               "loses.") && Says("checked with what is called a white furnace test"));
    CHECK(Count(Flat, "one-bounce") == 0 && Count(Flat, "counts one bounce") == 1);
    // other forms of G
    CHECK(Terminal(38, 48));
    CHECK(Num(46, 1) == 0.515 && Num(47, 2) == 0.537 && Num(48, 1) == 0.555);
    CHECK(Says("0.515 to 0.555 at roughness 0.8."));
    CHECK(Num(40, 5) == 0.179 && Num(42, 5) == 0.886 && Num(41, 6) == 0.668);
    CHECK(Says("with Smith's exact G the same sum is 0.886. Schlick's form with k = a / 2 takes it to 0.668, and the "
               "rest, the larger part, is Karis's remap"));
    CHECK(0.886 - 0.668 < 0.668 - 0.179);   // the remap's part is the larger
    // the remap: ((r + 1) / 2)^2 / 2 = (r + 1)^2 / 8
    CHECK(Near(std::pow((0.4 + 1) / 2, 2) / 2, KK(0.4), 1e-12));
    CHECK(In(Measure, "def G1_half(c, r):\n    k = r * r / 2"));
    CHECK(In(Measure, "return 2 / (1 + np.sqrt(1 + a2 * (1 - c * c) / (c * c)))"));
    // Lesson 40 is about light taken from the surroundings; Lesson 130 cites this step's quote
    CHECK(In(ReadFile(L + "40/lesson.md"), "title: Image-based lighting"));
    CHECK(In(ReadFile(L + "130/lesson.md"), "Lesson 39 (Step 5) notes that Karis keeps this k for"));
}

TRACE(byhand_step6_fresnel)
{
    CHECK(Terminal(17, 19));
    CHECK(In(MakeLines(18, 18), "0.037   0.035   0.041   0.063   0.065"));
    CHECK(In(MakeLines(19, 19), "0.997   0.994   0.996   1.011   1.004"));
    CHECK(Says("from 0.037 square on, through a dip to 0.035 at 30 degrees, to 0.063 at 75 and 0.065 at 85"));
    CHECK(Says("from 0.994 to 1.011") && Says("(1.011, 1.004)"));
    CHECK(In(StepOf("38", 3), "So the cosine Schlick needs is the dot product of H and V, H · V"));
    CHECK(In(StepOf("38", 4), "The diffuse part is the light that went in: times (1 − F)."));
    // the pictures: two white pixels on the lit edge of the 368 by 368 pair
    CHECK(In(Edge, "no G, 368 by 368 (the page's picture): pixels more than 50 off: 2; pure white (255, 255, 255) among them: 2"));
    CHECK(Says("and two white pixels on the lit edge (Step 7 measures such a pixel in the checks' picture, and says why)."));
    CHECK(!In(Flat, "nearly 0"));
    CHECK(In(Measure, "_, path = render(body, f'page-{key}', size='368')") && In(Measure, "keep(path, f'39-{key}.png')"));
}

TRACE(byhand_step7_measurements)
{
    CHECK(Says("Each picture on this page was drawn with `shadertool` on the course's software GPU, Mesa's lavapipe on "
               "Windows 11, `llvmpipe (LLVM 21.1.7, 256 bits)` (Lesson 02, Step 5); no other GPU has been tried."));
    CHECK(In(StepOf("02", 5), "lavapipe"));
    CHECK(In(StepOf("10", 5), "validation layer"));
    CHECK(Count(Page, "@terminal ") == Count(Page, "@terminal renders/make.out "));
    CHECK(ReadFile(C + "lessons/renders/39/make.out") == Make);   // the shipped copy is the same run
    CHECK(ReadFile(C + "lessons/renders/39/commands.out") == Commands);
    // the layer and the GPU, recorded in every script that runs shadertool
    CHECK(In(Make, "== the validation layer of the runs above\n  VK_LAYER_KHRONOS_validation 1.4.357,"));
    CHECK(In(Make, "  shadertool runs: 17, of which it ran without the validation layer: 0\n"));
    CHECK(In(Make, "    10 renders with --strict (exit non-zero on any validation error), all exit 0\n"));
    CHECK(In(Make, "    7 --check runs (a validation error adds a failing check; every total above is of 6)\n"));
    CHECK(In(Make, "== the GPU (shadertool --info)\n  device              : llvmpipe (LLVM 21.1.7, 256 bits)\n"));
    CHECK(In(Variants, "shadertool runs: 128; without the validation layer: 0\n"));
    CHECK(In(Variants, "  70 renders with --strict (exit non-zero on any validation error), all exit 0, 12 of them of "
                       "the answer moved\n"));
    CHECK(In(Variants, "the GPU (shadertool --info): device              : llvmpipe (LLVM 21.1.7, 256 bits)"));
    CHECK(In(Scenes, "shadertool runs: 78; without the validation layer: 0\n"));
    CHECK(In(Scenes, "  78 renders with --strict (exit non-zero on any validation error), all exit 0, 60 of them with "
                     "the sample moved\n"));
    CHECK(In(Scenes, "the GPU (shadertool --info): device              : llvmpipe (LLVM 21.1.7, 256 bits)"));
    // every render with --strict, the moved ones too; every --check total "of 6" or "of 1"
    CHECK(In(Measure, "r = st('--file', f, '--headless', '--strict',"));
    CHECK(In(VariantsPy, "st('strict', '--file', f, '--geometry', geometry, '--light', '4', '2', '0', '--headless',\n"
                         "       '--strict', '--size', '256', '256', '--out', png)"));
    CHECK(Count(VariantsPy, "st('strict'") == 1 && !In(VariantsPy, "interpolateAtOffset"));
    const std::string ScenesPy = ReadFile(L + "39/turn/scenes/h.py");
    CHECK(In(ScenesPy, "str(size[0]), str(size[1]), '--strict'] + list(extra)") && Count(ScenesPy, "'--headless'") == 1);
    CHECK(In(ScenesPy, "if not png.exists() or r.returncode: print(out); raise SystemExit(1)"));
    CHECK(!In(ScenesPy, "interpolateAtOffset"));
    CHECK(Count(Make, " of 6 passing") == 7 && Count(Variants, "of 6 passing.") == 29 &&
          Count(Variants, "of 1 passing.") == 29 && !std::regex_search(Make + Variants + Commands,
                                                                         std::regex("of [02-57-9] passing")));
    CHECK(!std::regex_search(Variants + Commands, std::regex("of 6 passing.*of [02-9] passing")));
    // shadertool: --strict exits non-zero on a validation error; a --check run adds a failing check for one
    CHECK(In(StMain, "--strict               exit non-zero if any validation error occurred"));
    CHECK(In(StMain, "\" validation error(s) during the render\""));
    CHECK(Says("A render with `--strict` exits with an error on any validation error; a run with `--check` counts a "
               "validation error as one more failing check, so its total would not read \"of 6\" or \"of 1\". Every "
               "total reads \"of 6\" or \"of 1\", Step 12's commands reported no validation error, and every render was "
               "made with `--strict` and exited without an error."));
    CHECK(!In(Flat, "except one kind") && !In(Flat, "interpolateAtOffset"));
    CHECK(Says("`make.out`'s sections \"the validation layer of the runs above\" and \"the GPU (shadertool --info)\" "
               "name the layer, 1.4.357, and the GPU."));
    CHECK(Says("Six of the maintainer's scripts (not in your copy) made the numbers on this page: `measure39.py`"));
    CHECK(In(ReadFile(L + "39/renders/.noship"), "measure39.py\ncommands.py\n"));
    // Windows only: no Linux command or word left on the page; one word for the compiled shader
    CHECK(!In(Page, "Linux") && !std::regex_search(Page, std::regex("\\.sh\\b")) && !In(Page, "./shadertool"));
    CHECK(!In(Page, "SPIR-V"));
}

TRACE(byhand_step7_checks)
{
    CHECK(Terminal(20, 24) && Terminal(33, 37) && Terminal(25, 32) && Terminal(51, 52));
    CHECK(In(Spec, "render size 256 256 time 0.0 geometry sphere light 4 2 0"));
    CHECK(In(SpecLow, "render size 256 256 time 0.0 geometry sphere-low light 4 2 0"));
    CHECK(In(StepOf("35", 8), "The checks draw the sphere 256 by 256 with the light at (4, 2, 0)"));
    CHECK(Says("The checks draw the sphere 256 by 256 with the light at (4, 2, 0), as Lesson 35 did,"));
    // every wrong model 14 or more off at the top of the highlight
    double least = 1e9;
    for (int k = 5; k <= 10; ++k) least = std::min(least, Num(22, k));
    CHECK(least == 14 && Num(22, 8) == 14);
    CHECK(Says("Every wrong model is 14 or more off at the top of the highlight."));
    // the signs: + for no G, no 4cc, G(V), no /pi; - for a and L38
    CHECK(In(MakeLines(35, 35), "+31     +47     -78     +14    +104     -42"));
    // the model "L38": Blinn-Phong at s = 2 / a^2 - 2 with its factor
    CHECK(In(Measure, "float s = 2.0 / (kRoughness * kRoughness * kRoughness * kRoughness) - 2.0;"));
    CHECK(In(Measure, "vec3(F * (s + 8.0) / (8.0 * kPi) * pow(cosH, s))"));
    CHECK(Says("\"L38\" Lesson 38's lobe at the matching shininess, s = 2 / a² − 2, a common match between the two."));
    // the rim pixel without G: in the checks' 256 picture, one pixel far off
    CHECK(In(MakeLines(51, 52), "(188, 142)\n  (255, 233, 227), the model (52, 29, 23); cosV 0.00, cosL 0.67"));
    CHECK(In(Edge, "no G, 256 by 256 (the checks' picture): pixels more than 50 off: 1;"));
    CHECK(Says("Without G, one pixel on the lit edge of the checks' picture is far worse than too bright (the larger "
               "picture above has two such), its brightest:"));
    // N.V below 0 there: keeping it from going below 0 changes that pixel; without the floor it is black (0 by 0)
    CHECK(In(Edge, "cosV not kept from going below 0: pixels that differ from the answer at all: 1: (188, 142) (49, 26, 20) for (52, 29, 23)"));
    CHECK(In(Edge, "no floor on the division: pixels that differ from the answer at all: 1: (188, 142) (0, 0, 0) for (52, 29, 23)"));
    CHECK(Says("cosV is 0 there: `N · V` is below 0 at this pixel, and kept at 0 (Step 11's answer measures it)."));
    CHECK(4 * 0.0 * 0.67 < 0.001 && G1(0, KK(0.4)) == 0);
    CHECK(Says("So the division by 4 cos cos is by its floor, 0.001, the smallest the divisor is allowed to be; G is 0 "
               "there (Step 4), and with it the pixel is the model's."));
    // "only G holds it back" said once, in Step 5
    CHECK(Count(Flat, "only G") == 1 && Says("and only G, falling with them, holds it back."));
    // G(V): 4 of 6, failing the first check and the core; within 8 at every other pixel
    CHECK(In(MakeLines(30, 30), "G of V only    4 of 6 passing"));
    CHECK(In(Variant("G of V only"), "main 4 of 6 passing.  failing: ['The highlight comes from the facets', \"The "
                                     "highlight's core, (169, 104) to (175, 110), has the mean 0.4260 within 3 levels\"]; "
                                     "low 0 of 1 passing."));
    CHECK(In(Variant("G of V only"), "(173, 113): (87, 67, 62), (184, 118): (62, 36, 29), (165, 78): (63, 36, 28)"));
    CHECK(Says("\"G(V)\" passes four of six: G of the eye alone is within the tolerance at every pixel but the top of the "
               "highlight, so only the first check and the mean of the highlight's core catch it"));
    // the tolerance: 8 in every check of the spec
    CHECK(Count(Spec, " tol 8\n") == 4 && Count(SpecLow, " tol 8\n") == 1);
}

TRACE(byhand_step8_task)
{
    CHECK(In(ReadFile(L + "35/shaders/step-12.frag"), "const float kLight     = 2.0;"));
    CHECK(In(ReadFile(L + "38/shaders/step-11.frag"), "const float kLight     = 6.0;"));
    CHECK(In(ReadFile(L + "38/shaders/step-11.frag"), "const float kShininess"));
    CHECK(Says("`kRoughness` takes `kShininess`'s place, and `kLight` is back to Lesson 35's 2.0"));
    CHECK(Says("The checks, `lesson39.spec`, draw `shadertool`'s sphere at time 0 with `--light 4 2 0`; a second spec, "
               "`lesson39-low.spec`, draws the low-poly sphere."));
}

TRACE(byhand_step9_symbols)
{
    CHECK(Near(0.4 * 0.4, 0.16, 1e-12));
    CHECK(Near(DD(1, 0.4), 12.43, 0.005) && In(MakeLines(5, 5), "peak D(1) =    12.43"));
    CHECK(Near(KK(0.4), 0.245, 1e-12));
    CHECK(Says("| `a` | GGX's number, the roughness squared | 0.16 |"));
    CHECK(Says("| 12.43 facing N exactly |") && Says("| 0.245 |"));
    CHECK(Count(Flat, "12.43") == 4);   // the table, then three worked answers that use it
    // 1 - (1 - a^2) c^2 is the same denominator
    for (double c : {0.0, 0.3, 0.95, 1.0}) {
        const double a = 0.16;
        CHECK(Near(c * c * (a * a - 1) + 1, 1 - (1 - a * a) * c * c, 1e-12));
    }
    // the bullets point to Step 7's measured models, and say no measured number again
    CHECK(Says("the facets spread far wider and the top of the highlight is far too dark (Step 7's \"a\")."));
    CHECK(Says("With the eye's alone, the top of the highlight is too bright (Step 7's \"G(V)\")."));
    // each said once, where it is first said (Steps 3, 4 and 7); Step 9 points back
    CHECK(Says("| `G` | Smith's shadowing, in Schlick's form (Step 4) |"));
    CHECK(Count(Flat, "the share of the facets facing H that the light and the eye both reach") == 1);
    CHECK(Says("**One factor of G for the light, one for the eye** (Step 4)."));
    CHECK(Says("**D, G and F multiplied.** Step 3's form."));
    CHECK(Says("**The floor, 0.001.** It keeps the division finite where a cosine reaches 0 (Step 7's rim pixel)."));
    CHECK(Says("This lesson changes only the specular part."));
    CHECK(Count(Flat, "white;") == 0 && Count(Flat, "stays white") == 0 && Count(Flat, "two factors") == 1);
    CHECK(Says("Without it the highlight is too bright (Step 7's \"no 4cc\")."));
    CHECK(Count(Flat, " 78 ") == 0 && Count(Flat, " 47 ") == 0 && Count(Flat, " 31 ") == 0);
    // G is 0 with a cosine 0, D, G, F negative only with a negative cosine
    CHECK(G1(0, KK(0.4)) == 0 && G1(-0.1, KK(0.4)) < 0);
}

TRACE(byhand_step10_questions)
{
    // Q1: roughness 0.5 facing N: 1 / (pi a^2) = 5.093; a = roughness 1.27; without pi 16.0; 0.4's 12.43
    CHECK(In(Page, "@question 5.093 0.03\n") && Near(DD(1, 0.5), 5.093, 0.0005));
    CHECK(In(Questions, "roughness 0.5: a = 0.25, 1 / (pi a^2) = 5.093   slips: a = roughness 1.273; no pi 16.000"));
    CHECK(Near(1 / (Pi * 0.25), 1.27, 0.005) && Near(DD(1, 0.5) / (1 / (Pi * 0.25)), 4, 1e-9));
    CHECK(DD(1, 0.4) / 2 > DD(1, 0.5));   // less than half as high
    // Q2: 0.95, roughness 0.4: 0.560; not squared 0.068; a = roughness 0.870; 4.5 per cent of the peak; 18 degrees
    CHECK(In(Page, "@question 0.560 0.01\n") && Near(DD(0.95, 0.4), 0.560, 0.0005));
    CHECK(In(Questions, "d = 0.9025 x (0.0256 - 1) + 1 = 0.12060; d^2 = 0.014545; D = 0.0256 / (pi x 0.014545) = 0.5602"));
    CHECK(In(Questions, "d not squared 0.0676; a = roughness 0.8704") && In(Questions, "the angle 18.2 degrees; D(0.95) / D(1) = 0.0451"));
    CHECK(Near(1 / Pi, 0.32, 0.005));
    CHECK(Says("D is far too small everywhere, `1 / π = 0.32` at its peak where the model has 12.43, and the highlight all "
               "but goes (the answer's list has its colour)."));
    CHECK(In(Variant("D with d not squared"), "(172, 107): (51, 30, 24)"));
    // Q3: k for 0.5 = 0.281; slips
    CHECK(In(Page, "@question 0.281 0.002\n") && Near(KK(0.5), 0.28125, 1e-12));
    CHECK(In(Questions, "slips: a / 2 = 0.1250; (r + 1) / 8 = 0.1875; r^2 / 8 = 0.03125"));
    CHECK(Says("`a / 2`, here 0.125, the form Karis keeps for an environment; `(roughness + 1) / 8`, here 0.1875, the "
               "square forgotten; `roughness² / 8`, here 0.031, which blocks almost nothing."));
    CHECK(G1(0.1, 0.4 * 0.4 / 8) > 0.8);   // at 0.4 the slip's k, 0.02, leaves G1 above 0.8 even at a cosine of 0.1
    // Q4: G1(0.1) = 0.312; swapped 0.128; G1(1) = 1; 84 degrees
    CHECK(In(Page, "@question 0.312 0.003\n") && Near(G1(0.1, 0.245), 0.312, 0.0005));
    CHECK(In(Questions, "0.1 x (1 - k) = 0.0755; + k = 0.3205; G1 = 0.3120") && In(Questions, "k and 1 - k swapped 0.1283"));
    CHECK(In(Questions, "acos 0.1 = 84.3"));
    CHECK(Near(1 - G1(0.1, 0.245), 2.0 / 3, 0.03));   // two thirds blocked
    // Q5: 1 / G1(0.1)^2 = 10.27; one factor 3.2
    CHECK(In(Page, "@question 10.27 0.1\n") && Near(1 / std::pow(G1(0.1, 0.245), 2), 10.27, 0.005));
    CHECK(In(Questions, "G = G1(0.1)^2 = 0.0974; 1 / G = 10.27   slips: one factor only 3.21"));
    CHECK(Says("`G = 0.31201 × 0.31201 = 0.09735`, and `1 / 0.09735 = 10.27`."));
    CHECK(Near(G1(0.1, 0.245), 0.31201, 0.000005) && Near(0.31201 * 0.31201, 0.09735, 0.000005));
    CHECK(Near(4 * 0.1 * 0.1, 0.04, 1e-12) && Near(100 * 0.09735, 9.7, 0.05) && Near(1 / 0.312, 3.2, 0.05));
    CHECK(Says("makes the lobe a hundred times larger, and G, 0.097, leaves it 9.7 times larger: without G, Step 5's sums "
               "pass 1 at a slant. With one factor only, `1 / 0.312 = 3.2`: Step 7's \"G(V)\"."));
    CHECK(Num(14, 5) > 1 && Num(16, 4) > 1);
}

TRACE(byhand_step11_checks)
{
    // the pixels of each check, in the spec
    CHECK(In(Spec, "pixel 172 107 rgb 141 120 114 tol 8") && In(Spec, "pixel 173 113 rgb 82 61 56 tol 8"));
    CHECK(In(Spec, "pixel 184 118 rgb 62 36 29 tol 8") && In(Spec, "pixel 165 78 rgb 63 35 28 tol 8"));
    CHECK(In(Spec, "region 169 104 175 110 mean 0.4142 0.4378") && In(Spec, "requires GLSL.Pow"));
    CHECK(In(SpecLow, "pixel 170 107 rgb 141 119 114 tol 8"));
    CHECK(Near((0.4378 - 0.4142) / 2 * 255, 3, 0.01) && Near((0.4378 + 0.4142) / 2, 0.4260, 1e-9));
    // the region's far corner is not counted: 6 by 6
    CHECK(In(ReadFile(C + "shadertool/src/ShaderCheck.cpp"), "(x1, y1 exclusive)"));
    CHECK(175 - 169 == 6 && 110 - 104 == 6);
    CHECK(Says("the mean brightness of the 6 by 6 pixels from (169, 104) to (175, 110), the far corner not counted"));
    // Lesson 09, Step 4: 6 rings, 12 sectors, 0.935
    CHECK(In(StepOf("09", 4), "6 rings stacked from pole to pole and 12 sectors") && In(StepOf("09", 4), "0.935"));
    CHECK(Says("between the vertices of 6 rings and 12 sectors the blended normal is up to 6.5 per cent short (Lesson 09, Step 4)"));
    // the two mistakes only the core catches: k's square forgotten, N not normalised
    CHECK(In(Variant("k = (roughness + 1) / 8, not squared"), "main 5 of 6 passing.  failing: [\"The highlight's core"));
    CHECK(In(Variant("N not normalised"), "main 5 of 6 passing.  failing: [\"The highlight's core"));
    CHECK(In(Variant("k = (roughness + 1) / 8, not squared"), "most off anywhere 8,"));
    CHECK(In(Variant("N not normalised"), "most off anywhere 11,"));
    CHECK(Says("it catches two mistakes that [[move]] no one pixel by more than the tolerance (the answer's list names them)"));
    // the three rules no check sees pass every check
    for (const char* v : {"no floor on the division", "cosV not kept from going below 0", "the whole diffuse, no 1 - F"})
        CHECK(In(Variant(v), "main 6 of 6 passing.  failing: []; low 1 of 1 passing."));
    CHECK(Says("Three rules no check sees on this sphere: the floor under the division, `N · V` kept from going below 0, "
               "and the diffuse times `1 − F`."));
    // "Done when" once, in Step 12
    CHECK(Count(Flat, "**Done when**") == 1 && In(Section("## Step 12 "), "**Done when** all six pass"));
    // each check's pixel given once, in Step 12; the plan of Part 3 said once, in its own introduction
    CHECK(Says("scene and in the compiled shader (Step 12 lists each pixel and its colour):"));
    for (const char* p : {"(172, 107)", "(173, 113)", "(184, 118)", "(165, 78)", "(170, 107)"}) CHECK(Count(Flat, p) == 1);
    CHECK(In(Section("## Step 12 "), "pixel (170, 107), 141 119 114 within 8"));
    CHECK(!In(Flat, "puts the model together") && Says("From here this lesson gives no lines. It gives the model whole"));
    CHECK(Says("where cosV is 0 and the division is 0 by 0: drawn black on lavapipe, where the model gives (52, 29, 23)."));
}

TRACE(byhand_step11_answer)
{
    // the order the hint and the note give is the answer's: F before a, D, k and G; Step 9's block has F after G
    {
        const std::string order[] = {"vec3 N =", "float cosL =", "float F =", "float a =", "float d =", "float D =",
                                     "float k =", "float G =", "vec3 f =", "out_color ="};
        for (int i = 0; i + 1 < 10; ++i) CHECK(Answer.find(order[i]) < Answer.find(order[i + 1]));
        const size_t s9 = Page.find("\n## Step 9 ");
        CHECK(s9 != std::string::npos && Page.find("\nG       =", s9) < Page.find("\nF       =", s9));
    }
    CHECK(Says("Write it in this order: the directions, the three cosines, F, then D (a first), then G (k first), then "
               "the BRDF, then the colour."));
    CHECK(Says("Why it is written so. One line for each row of Step 9's formula, with F worked out first and D's "
               "denominator worked out once as `d`."));
    CHECK(!In(Flat, "Step 9's order") && !In(Flat, "in its order"));
    // five of Step 7's models: the same counts there, 0 of 1 on the low-poly sphere
    CHECK(In(Variant("no G"), "main 3 of 6 passing.") && In(Variant("no G"), "low 0 of 1 passing.") &&
          In(MakeLines(27, 27), "3 of 6"));
    CHECK(In(Variant("no division by 4 cos cos"), "main 3 of 6") && In(Variant("no division by 4 cos cos"), "low 0 of 1") &&
          In(MakeLines(28, 28), "3 of 6"));
    CHECK(In(Variant("a = roughness"), "main 3 of 6") && In(Variant("a = roughness"), "low 0 of 1") &&
          In(MakeLines(29, 29), "3 of 6"));
    CHECK(In(Variant("G of V only"), "main 4 of 6") && In(MakeLines(30, 30), "4 of 6"));
    CHECK(In(Variant("the diffuse without / pi"), "main 1 of 6") && In(Variant("the diffuse without / pi"), "low 0 of 1") &&
          In(MakeLines(31, 31), "1 of 6"));
    CHECK(Says("Each passes as many of the six as Step 7 counted, and none passes the low-poly sphere's check. Fourteen more:"));
    // the fourteen more
    CHECK(In(Variant("G of L only"), "main 4 of 6") && In(Variant("G of L only"), "low 0 of 1") &&
          In(Variant("G of L only"), "(172, 107): (156, 135, 129)") && 156 - 141 == 15);
    CHECK(Says("**G of the light's cosine alone**: 4 of 6 and 0 of 1, the top of the highlight (156, 135, 129), 15 too bright."));
    CHECK(In(Variant("k = a / 2"), "main 4 of 6") && In(Variant("k = a / 2"), "low 0 of 1") &&
          In(Variant("k = a / 2"), "(172, 107): (160, 139, 133)"));
    CHECK(In(Variant("k = roughness squared / 8"), "main 3 of 6") && In(Variant("k = roughness squared / 8"), "low 0 of 1") &&
          In(Variant("k = roughness squared / 8"), "(172, 107): (169, 148, 142)"));
    CHECK(In(Variant("k = (roughness + 1) / 8, not squared"), "low 1 of 1") &&
          In(Variant("k = (roughness + 1) / 8, not squared"), "core mean 0.4505"));
    CHECK(Near((0.4505 - 0.4260) * 255, 6.2, 0.05));
    CHECK(Says("No pixel is more than 8 off; the core's mean fails, 0.4505 against 0.4260, 6.2 levels too bright."));
    CHECK(In(Variant("cos cos without the 4"), "main 3 of 6") && In(Variant("cos cos without the 4"), "(172, 107): (255, 255, 255)"));
    CHECK(In(Variant("pi in place of the 4"), "main 3 of 6") && In(Variant("pi in place of the 4"), "(172, 107): (167, 145, 139)"));
    CHECK(In(Variant("D without pi"), "main 3 of 6") && In(Variant("D without pi"), "(172, 107): (255, 255, 255)"));
    CHECK(In(Variant("D with d not squared"), "main 3 of 6") && In(Variant("d with a, not a squared"), "main 3 of 6") &&
          In(Variant("d with a, not a squared"), "(172, 107): (51, 30, 24)"));
    for (const char* v : {"cos cos without the 4", "pi in place of the 4", "D without pi", "D with d not squared",
                          "d with a, not a squared", "no F on the specular", "the specular times the albedo"})
        CHECK(In(Variant(v), "low 0 of 1"));
    CHECK(In(Variant("F of N.V"), "main 5 of 6 passing.  failing: ['The upper rim keeps its colour']; low 1 of 1") &&
          In(Variant("F of N.V"), "(165, 78): (22, 16, 14)") && In(Variant("F of N.V"), "pixels more than 8 off: 389"));
    CHECK(In(Spec, "this pixel is (22, 16, 14), 41 too dark"));
    CHECK(In(ReadFile(FRGP_REPO "/reference/fixits/38a/page.md"), "its angle is the one between the floor and the eye: dot(N, V)."));
    CHECK(In(StepOf("40", 5), "F of N · V"));
    CHECK(In(Variant("no F on the specular"), "main 1 of 6") && In(Variant("no F on the specular"), "(172, 107): (255, 255, 255)"));
    CHECK(In(Variant("the specular times the albedo"), "main 3 of 6") &&
          In(Variant("the specular times the albedo"), "(172, 107): (95, 53, 42)"));
    CHECK(In(Variant("N not normalised"), "(172, 107): (134, 113, 107)") && In(Variant("N not normalised"), "core mean 0.4020") &&
          In(Variant("N not normalised"), "low pixel (58, 38, 32)") && In(Variant("N not normalised"), "low 0 of 1"));
    CHECK(141 - 134 == 7 && 141 - 58 == 83 && Near((0.4260 - 0.4020) * 255, 6.1, 0.05));
    CHECK(In(StepOf("09", 4), "0.9988") && Near(1 - 0.9988, 0.0012, 1e-12));
    CHECK(Says("the core's mean fails, 0.4020, 6.1 levels too dark. On the low-poly sphere the top of the highlight is "
               "(58, 38, 32), 83 too dark."));
    CHECK(In(Variant("the rule broken: the fifth power by multiplying, no pow"),
             "main 5 of 6 passing.  failing: [\"Schlick's term is a pow\"]; low 1 of 1") &&
          In(Variant("the rule broken: the fifth power by multiplying, no pow"), "most off anywhere 0,"));
    // the fourteen listed: count the bold names in the list
    const std::string a = Section("## Step 11 ");
    int names = 0;
    for (const char* n : {"**G of the light's cosine alone**", "**k = a / 2**", "**k = roughness² / 8**",
                          "**k = (roughness + 1) / 8, the square forgotten**", "**The cosines without the 4**",
                          "**π in place of the 4**", "**D without π**", "**D's denominator not squared**",
                          "**a in place of a² inside it**", "**F of `N · V`**", "**no F on the specular**",
                          "**The specular times the albedo**", "**N not normalised**",
                          "**the fifth power multiplied out, `x * x * x * x * x`, with no `pow`**"})
        names += In(a, n);
    CHECK(names == 14);
    // three pass and are still wrong
    CHECK(In(Variant("the whole diffuse, no 1 - F"), "core mean 0.4327") &&
          In(Variant("the whole diffuse, no 1 - F"), "most off anywhere 4,"));
    CHECK((0.4327 - 0.4260) * 255 < 3);
    // F about 0.04 here: H.V = cos of half the 81.7 degrees between light and camera, seen from the centre
    {
        const double hv = std::cos(81.7 / 2 * Pi / 180);
        const double f = 0.04 + 0.96 * std::pow(1 - hv, 5);
        CHECK(Near(f, 0.04, 0.002) && Near(1 / (1 - f), 1.04, 0.005));
    }
    // the scenes: four more lit (three lights and the low-poly sphere), the fifth lit from behind shows no lit pixel
    CHECK(In(Scenes, "sphere     (1, 0.5, -4)  no 1-F  : best box (gap, size, corner, answer, mistake) (-99.0,"));
    CHECK(In(Scenes, "best pixel (x, y, off, answer, mistake, answer spread) (185, 105, 8,"));
    CHECK(In(Scenes, "sphere     (4, 0.5, -1)  no 1-F  : best box (gap, size, corner, answer, mistake) (1.77,"));
    {
        std::istringstream s(Scenes);
        std::string line;
        double box = -1e9;
        int pix = -1000, scenes = 0;
        std::regex re("best box \\(gap, size, corner, answer, mistake\\) \\((-?[0-9.]+),.*answer spread\\) \\([0-9]+, [0-9]+, (-?[0-9]+),");
        while (std::getline(s, line)) {
            std::smatch m;
            if (!In(line, "no 1-F") || line.rfind("sphere     (4, 2, 0)", 0) == 0) continue;   // not the main scene
            if (!std::regex_search(line, m, re)) continue;
            if (std::stoi(m[2]) < 0) continue;   // lit from behind: nothing lit
            ++scenes;
            box = std::max(box, std::stod(m[1]));
            pix = std::max(pix, std::stoi(m[2]));
        }
        CHECK(scenes == 4 && pix == 8 && Near(box, 1.8, 0.05));
    }
    CHECK(In(ReadFile(L + "39/turn/scenes/h.py"), "for dx, dy in ((0.25,0.25),(-0.25,0.25),(0.25,-0.25),(-0.25,-0.25),(0.0625,0.0625),(-0.0625,-0.0625))"));
    CHECK(Says("the most it [[moved]] a pixel where the answer is steady was 8 levels, and a patch's mean 1.8 levels "
               "beyond the answer's own spread, the answer drawn with its sample [[moved]] by up to a quarter of a pixel"));
    // no floor; N.V below 0: one pixel each, the last of its row
    CHECK(In(Variant("no floor on the division"), "(188, 142): (0, 0, 0)"));
    CHECK(In(Edge, "row 142 of the answer: the sphere covers x = 143 to 188"));
    CHECK(Says("That pixel is the last one the sphere covers in its row"));
    CHECK(In(Variant("cosV not kept from going below 0"), "(188, 142): (49, 26, 20)") && 52 - 49 == 3);
    // four correct ones pass
    for (const char* v : {"correct: G1 as a function, d as 1 - (1 - a2) c2, F by mix", "correct: cosV kept at 1e-4 or more",
                          "correct: F of L.H", "correct: k with pow"})
        CHECK(In(Variant(v), "main 6 of 6 passing.  failing: []; low 1 of 1 passing.") && In(Variant(v), "most off anywhere 0,"));
}

TRACE(byhand_step11_deeper)
{
    // rounding: the core's mean 0.4241 and 0.4280, about half a level either way; shifts: at most 0.35, pixels 3
    CHECK(In(Variant("another GPU: the store rounds down"), "core mean 0.4241") &&
          In(Variant("another GPU: the store rounds up"), "core mean 0.4280"));
    CHECK(Near((0.4260 - 0.4241) * 255, 0.5, 0.05) && Near((0.4280 - 0.4260) * 255, 0.5, 0.05));
    CHECK(In(Variant("another GPU: the store rounds down"), "most off anywhere 1,") &&
          In(Variant("another GPU: the store rounds up"), "most off anywhere 1,"));
    CHECK(In(Variants, "shifted (-0.25, -0.25): pixels off [1, 3, 0, 0], low pixel off 2, core mean 0.4246 (-0.35 levels): passes"));
    {
        std::istringstream s(Variants);
        std::string line;
        double worst = 0;
        int worstpix = 0, n = 0;
        std::regex re("pixels off \\[([0-9]+), ([0-9]+), ([0-9]+), ([0-9]+)\\], low pixel off ([0-9]+), core mean [0-9.]+ \\(([-+][0-9.]+) levels\\): passes");
        while (std::getline(s, line)) {
            std::smatch m;
            if (!std::regex_search(line, m, re)) continue;
            ++n;
            for (int i = 1; i <= 5; ++i) worstpix = std::max(worstpix, std::stoi(m[i]));
            worst = std::max(worst, std::fabs(std::stod(m[6])));
        }
        CHECK(n == 6 && worst == 0.35 && worstpix == 3);
    }
    CHECK(In(Spec, "# (its stored colour rounded either way) and 0.35 more (its sample a quarter of a pixel away)."));
    CHECK(Says("its colour stored rounded down or up [[moves]] the core's mean by about half a level; its sample [[moved]] "
               "by up to a quarter of a pixel [[moves]] the mean by 0.35 of a level at most, and no checked pixel by more "
               "than 3 levels."));
    // the sample moved to first order, the same in both scripts, each drawn with --strict (byhand_step7_measurements)
    const std::string shift = "({n} + dFdxFine({n}) * {dx} + dFdyFine({n}) * {dy})";
    CHECK(In(VariantsPy, "for n in ('v_normal', 'v_world'):") && In(VariantsPy, shift));
    CHECK(In(ReadFile(L + "39/turn/scenes/h.py"), "names=('v_normal','v_world')") &&
          In(ReadFile(L + "39/turn/scenes/h.py"), shift));
    CHECK(Says("The sample was [[moved]] to first order: `v_normal` and `v_world` each plus how fast it changes from one "
               "pixel to the next, `dFdxFine` across and `dFdyFine` down, times the part of a pixel. That is close to the "
               "value a GPU would blend at the [[moved]] place, not equal to it: across a triangle seen in perspective the "
               "blended values do not change at an even rate on the screen."));
    // the Vulkan specification's words
    const std::string vk = ReadFile(L + "138/renders/spec.txt");
    CHECK(In(vk, "== Vulkan-Docs 1.4.357, chapters/fundamentals.adoc 1746-1763 =="));
    CHECK(In(vk, "=== Conversion From Floating-Point to Normalized Fixed-Point"));
    CHECK(In(vk, "returns one of the two unsigned binary\ninteger values with exactly [eq]#b# bits which are closest to the\n"
                 "floating-point value [eq]#r#.\nImplementations should: round to nearest."));
    CHECK(Says("(Vulkan specification 1.4.357, \"Conversion From Floating-Point to Normalized Fixed-Point\": it should round "
               "to the nearest, and need not)"));
}

TRACE(byhand_step12_tests)
{
    // the @tests rows: the spec's titles, in order, and its numbers
    CHECK(In(Page, "@tests\nThe highlight comes from the facets | pixel (172, 107): 141 120 114\n"
                   "The highlight's edge falls as the facets say | pixel (173, 113): 82 61 56\n"
                   "The diffuse is the light let in | pixel (184, 118): 62 36 29\n"
                   "The upper rim keeps its colour | pixel (165, 78): 63 35 28\n"
                   "The highlight's core, (169, 104) to (175, 110), has the mean 0.4260 within 3 levels | the mean of the 6 by 6 patch\n"
                   "Schlick's term is a pow | `GLSL.Pow`\n"));
    for (const char* t : {"title The highlight comes from the facets\n", "title The highlight's edge falls as the facets say\n",
                          "title The diffuse is the light let in\n", "title The upper rim keeps its colour\n",
                          "title The highlight's core, (169, 104) to (175, 110), has the mean 0.4260 within 3 levels\n",
                          "title Schlick's term is a pow\n"})
        CHECK(In(Spec, t));
    CHECK(Says("On the low-poly sphere, the highlight is where the facets put it: pixel (170, 107), 141 119 114 within 8."));
    CHECK(In(SpecLow, "title On the low-poly sphere, the highlight is where the facets put it"));
    // the route figure: Step 12, 6 + 1 checks
    CHECK(In(ReadFile(L + "39/diagrams.py"), "['Step 12', '6 + 1 checks']"));
}

TRACE(byhand_other_lessons)
{
    // Going deeper: Lesson 38's Going deeper has the metalness switch; Lesson 40 lights with an environment
    const std::string l38 = ReadFile(L + "38/lesson.md");
    CHECK(In(l38.substr(l38.find("\n# Going deeper")), "\"metalness\" value choose between them"));
    CHECK(In(StepOf("40", 5), "F of N · V"));
    CHECK(In(Page, "@fixit 38a\n"));
    CHECK(In(ReadFile(L + "40/lesson.md"), "@fixit 39a\n"));
}

TRACE(byhand_fixit_39a)
{
    // fixit 39a (on Lesson 40's page): a = roughness; its run, and the numbers its text gives
    const std::string F = FRGP_REPO "/reference/fixits/39a/";
    const std::string page = Fold(ReadFile(F + "page.md"));
    const std::string broken = ReadFile(F + "broken.txt");
    CHECK(In(broken, "  2 of 4 passing.") && In(ReadFile(F + "fixed.txt"), "  4 of 4 passing."));
    CHECK(In(broken, "pixel (172, 107) is rgb(64, 42, 37), expected rgb(141, 120, 114)"));
    CHECK(In(broken, "pixel (173, 113) is rgb(58, 38, 33), expected rgb(82, 61, 56)") && 82 - 58 == 24);
    CHECK(In(page, "64 42 37 at its top where 141 120 114 is expected, and 24 darker at its edge."));
    CHECK(Near(DD(1, 0.4), 12.43, 0.005) && Near(1 / (Pi * 0.4 * 0.4), 1.99, 0.005));
    CHECK(In(page, "12.43 for a = 0.16, the lesson's (Lesson 39, Step 2's run), and 1.99 for a = 0.4."));
    // its hints and answer do not repeat what its checks print (broken.txt): the hint, the why, the 78
    CHECK(In(page, "The colleague changed one line. Put the number it gives next to the a in Lesson 39, Step 9's table."));
    CHECK(Says("| `a` | GGX's number, the roughness squared | 0.16 |"));
    CHECK(In(broken, "Lesson 39, Step 2: what does GGX's formula take, the roughness or") &&
          !In(page, "Lesson 39, Step 2: what does GGX's formula take"));
    CHECK(In(broken, "GGX is written in terms of a, the") && !In(page, "GGX is written in terms of a"));
    CHECK(In(broken, "78 darker") && !In(page, "78"));
    CHECK(In(page, "a as the roughness squared, as in Lesson 39, Step 9's formula; the colleague's version is Step 7's "
                   "wrong model \"a\".") &&
          Num(22, 7) == 78);
    CHECK(In(ReadFile(F + "fixed/sphere.frag"), "float a = kRoughness * kRoughness;"));
}
