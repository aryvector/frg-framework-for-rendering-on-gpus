// Lesson 38's checks for maintainer/tools/traces.py 38. A shader lesson: its code blocks are GLSL, formulas and one shell
// command, which renders/variants.py lists in NOT_CODE (the simulation, commands.py, measure38.py and turn/variants.py
// run them). What this file checks:
//   byhand_blocks_are_the_files: Step 8's declarations and Step 11's answer are, character for character, the answer
//     shaders/step-11.frag, split at `void main()`; Step 1's formula is Lesson 35's; Step 12's command is the one
//     commands.py typed.
//   the other byhand_ traces: every number the page works out, from the page's own formulas; every measured number it
//     quotes, found in the run that measured it (make.out, commands.out, turn/questions.out, turn/variants.out,
//     turn/scenes/s38.out, the spec); the quoted passage, found in spec.excerpt.txt; every claim about another lesson,
//     found in it; and the measured numbers said once (rule 1).
// The page's prose is checked folded (line breaks and runs of spaces made one space), so a sentence may wrap anywhere.
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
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
// Line breaks and runs of spaces made one space.
std::string Fold(const std::string& t)
{
    std::string o;
    for (char c : t) {
        if (c == '\n' || c == '\t') c = ' ';
        if (c == ' ' && !o.empty() && o.back() == ' ') continue;
        o += c;
    }
    return o;
}

const std::string Page = ReadFile(L + "38/lesson.md");
const std::string Flat = Fold(Page);
bool Says(const std::string& sentence) { return In(Flat, Fold(sentence)); }
const std::string Make = ReadFile(L + "38/renders/make.out");
const std::string Commands = ReadFile(L + "38/renders/commands.out");
const std::string Questions = ReadFile(L + "38/turn/questions.out");
const std::string Variants = ReadFile(L + "38/turn/variants.out");
const std::string Scenes = ReadFile(L + "38/turn/scenes/s38.out");
const std::string Excerpt = Fold(ReadFile(L + "38/renders/spec.excerpt.txt"));
const std::string Spec = ReadFile(C + "shader-specs/lesson38.spec");
const std::string Answer = ReadFile(L + "38/shaders/step-11.frag");
const std::string Fixit = Fold(ReadFile(FRGP_REPO "/reference/fixits/38a/page.md"));
const std::string Broken = ReadFile(FRGP_REPO "/reference/fixits/38a/broken.txt");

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
// A @terminal of make.out on the page shows from one heading ("== ...") up to, not into, the next.
bool Terminal(int first, int last)
{
    return In(Page, "@terminal renders/make.out " + std::to_string(first) + "-" + std::to_string(last) + "\n") &&
           Lines(Make, first, first).rfind("== ", 0) == 0 && Lines(Make, last + 1, last + 1).rfind("== ", 0) == 0;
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

// One model of turn/variants.out: its line and the pixels line after it.
std::string Model(const std::string& name)
{
    size_t at = Variants.find(name + " ");
    if (at == std::string::npos || (at > 0 && Variants[at - 1] != '\n')) return "";
    size_t nl = Variants.find('\n', at);
    size_t end = Variants.find('\n', nl + 1);
    return Variants.substr(at, end - at);
}
bool Passes(const std::string& name, int n) { return In(Model(name), " " + std::to_string(n) + " of 4 passing."); }
bool Glare(const std::string& name, const std::string& rgb) { return In(Model(name), "(126, 117): " + rgb + ","); }
double After(const std::string& text, const std::string& key)
{
    size_t at = text.find(key);
    return at == std::string::npos ? -1e9 : std::stod(text.substr(at + key.size()));
}

bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
const double Pi = 3.14159265358979;
double Schlick(double c, double f0 = 0.04, int p = 5) { return f0 + (1 - f0) * std::pow(1 - c, p); }
double Deg(double d) { return d * Pi / 180; }
} // namespace

TRACE(byhand_blocks_are_the_files)
{
    const size_t cut = Answer.find("void main()");
    CHECK(cut != std::string::npos);
    CHECK(HasBlock(Answer.substr(0, cut)));                       // Step 8: the declarations and the constants
    CHECK(HasBlock(Answer.substr(cut)));                          // Step 11's answer: main, to the end
    CHECK(Trim(ReadFile(L + "38/renders/head.glsl")) == Trim(Answer.substr(0, cut)));   // measure38.py's head
    CHECK(PageBlocks().size() == 6);   // Lesson 35's formula, Schlick's, Step 8's, Step 9's, the answer, the command
    // Step 1's two lines are Lesson 35's model as its Step 7 writes it
    const std::string l35 = "f      = albedo / π  +  kSpecular × (s + 8) / (8π) × max(0, N · H)^s\n"
                            "colour = f × kLight × max(0, N · L)\n";
    CHECK(HasBlock(l35));
    CHECK(In(ReadFile(L + "35/lesson.md"), "```\n" + l35 + "```"));
    CHECK(HasBlock("F = F0 + (1 − F0) × (1 − cos θ)⁵\n"));
    // the command is on the page once (Steps 8 and 11 point to Step 12), and commands.py typed it as printed
    CHECK(HasBlock("shadertool.bat --file yours.frag --check shader-specs/lesson38.spec --verbose\n"));
    CHECK(Count(Page, "\nshadertool.bat ") == 1);
    CHECK(In(Commands, "== the page's shadertool.bat lines: 1,"));
    CHECK(In(Commands, "> shadertool.bat --file yours.frag --check shader-specs/lesson38.spec --verbose\n"));
    CHECK(In(Commands, "  4 of 4 passing.\n  exit code 0\n"));
    CHECK(In(Commands, "runs without the validation layer: 0; runs that reported validation errors: 0"));
    CHECK(In(ReadFile(L + "38/renders/commands.py"), "(H.parent / 'shaders' / 'step-11.frag').read_text()"));
    CHECK(Says("Step 11 lists the checks, and Step 12 has the command that runs them."));
    CHECK(Says("Run the checks with Step 12's command."));
    // the simulation ran the answer: 4 of 4
    CHECK(In(ReadFile(L + "38/sim/final.txt"), "4 of 4 passing."));
    // measure38.py's right model is the answer's main, line for line, without the comments
    const std::string m = ReadFile(L + "38/renders/measure38.py");
    for (const char* line : {"vec3 N = normalize(v_normal);", "vec3 L = normalize(pc.u_light.xyz - v_world);",
                             "vec3 V = normalize(pc.u_camera.xyz - v_world);", "vec3 H = normalize(L + V);",
                             "float cosL = max(dot(N, L), 0.0);", "float lobe = pow(max(dot(N, H), 0.0), kShininess);",
                             "float norm = (kShininess + 8.0) / (8.0 * kPi);",
                             "float F = kF0 + (1.0 - kF0) * pow(1.0 - max(dot(H, V), 0.0), 5.0);",
                             "vec3 f = (1.0 - F) * kAlbedo / kPi + vec3(F * norm * lobe);",
                             "out_color = vec4(f * kLight * cosL, 1.0);"}) {
        CHECK(In(m, line) && In(Answer, line));
    }
}

TRACE(byhand_step1_machine)
{
    CHECK(Says("Mesa's lavapipe on Windows 11, `llvmpipe (LLVM 21.1.7, 256 bits)` (Lesson 02, Step 5)"));
    CHECK(In(Make, "== the GPU (shadertool --info)\n  device              : llvmpipe (LLVM 21.1.7, 256 bits)\n"));
    CHECK(In(Make, "== the validation layer of the runs above\n  VK_LAYER_KHRONOS_validation 1.4.357,"));
    CHECK(Says("`make.out`'s sections \"the validation layer of the runs above\" and \"the GPU (shadertool --info)\" name "
               "the layer, 1.4.357, and the GPU."));
    // every run of every script had the layer; every render was --strict and exited 0; every total is of 4
    CHECK(In(Make, "shadertool runs: 28, of which it ran without the validation layer: 0"));
    CHECK(In(Make, "22 renders with --strict (exit non-zero on any validation error), all exit 0"));
    CHECK(In(Make, "6 --check runs"));
    for (const std::string* out : {&Questions, &Variants, &Scenes}) {
        CHECK(In(*out, "== the validation layer and the GPU of the runs above\n"));
        CHECK(In(*out, "of which it ran without the validation layer: 0\n  VK_LAYER_KHRONOS_validation 1.4.357\n"
                       "  device              : llvmpipe (LLVM 21.1.7, 256 bits)\n"));
    }
    CHECK(In(Questions, "shadertool runs: 6 (6 renders with --strict)"));
    CHECK(In(Variants, "shadertool runs: 18 (18 --check)"));
    CHECK(In(Scenes, "shadertool runs: 36 (36 renders with --strict)"));
    // the renders of questions.py and s38.py stop the script on a non-zero exit, so their reaching the end is the proof
    CHECK(In(ReadFile(L + "38/turn/questions.py"), "if r.returncode != 0: print(r.stdout, r.stderr); sys.exit(1)"));
    CHECK(In(ReadFile(L + "38/turn/scenes/h.py"), "if r.returncode != 0 or not png.exists(): print(r.stdout, r.stderr); raise SystemExit(1)"));
    CHECK(Count(Variants, " of 4 passing.") == 18 && Count(Lines(Make, 17, 22), " of 4 passing") == 6);
    CHECK(Says("Every render was made with `--strict` and exited without an error, every total reads \"of 4\", and Step "
               "12's command reported no validation error."));
    CHECK(Says("Five of the maintainer's scripts (not in your copy)"));
    CHECK(In(ReadFile(L + "38/renders/.noship"), "\nmeasure38.py\ncommands.py\n"));
    // the sums: 1,000 rings by 2,000 slices, each weighted by its solid angle
    CHECK(In(ReadFile(L + "38/renders/measure38.py"), "n = 1000\n") && In(ReadFile(L + "38/turn/questions.py"), "n = 1000;"));
    CHECK(Says("the hemisphere cut into 1,000 rings by 2,000 slices, each weighted by its solid angle"));
    // no Linux left
    CHECK(!In(Page, "Linux") && !In(Page, ".sh") && !In(Page, "LLVM 20"));
}

TRACE(byhand_step2_schlick)
{
    CHECK(Terminal(1, 3));
    const double at[] = {0, 30, 45, 60, 70, 80, 85, 89};
    const char* row = "  F        0.040  0.040  0.042  0.070  0.158  0.410  0.648  0.919\n";
    CHECK(In(Make, row));
    std::string mine = "  F      ";
    for (double d : at) {
        char b[16];
        std::snprintf(b, sizeof b, "%7.3f", Schlick(std::cos(Deg(d))));
        mine += b;
    }
    CHECK(mine + "\n" == row);
    // the Deeper box: F0 from the refractive index
    CHECK(Near(std::pow((1.5 - 1) / (1.5 + 1), 2), 0.04, 1e-12));
    CHECK(Near(std::pow((1.33 - 1) / (1.33 + 1), 2), 0.020, 0.0005));
    CHECK(Says("Glass and most plastics have n = 1.5, so F0 = (0.5 / 2.5)² = 0.04; water has n = 1.33, so F0 = 0.020."));
    CHECK(In(Fold(ReadFile(L + "143/lesson.md")), "F0 = ((n - 1) / (n + 1))^2 = 0.04"));
    // the figure says what the table shows; the prose does not say it again
    CHECK(!Says("0.41 at 80") && !Says("0.92 at 89"));
    const std::string fig = ReadFile(L + "38/diagrams.py");
    CHECK(In(fig, "'0.41 at 80'") && In(fig, "'0.92 at 89'") && In(fig, "F0 = 0.04 up to about 45 degrees"));
}

TRACE(byhand_step4_sums)
{
    CHECK(Terminal(4, 10));
    // the three columns: Lesson 35's model and F on the lobe above 1 at every angle; the split above 1 only square on
    const char* rows[] = {"      0             1.323           1.043           1.003",
                          "     30             1.264           1.036           0.995",
                          "     60             1.140           1.024           0.979",
                          "     75             1.083           1.022           0.969",
                          "     85             1.052           1.020           0.959"};
    for (const char* r : rows) {
        CHECK(In(Make, std::string(r) + "\n"));
        std::istringstream s(r);
        double deg, a, b, c;
        s >> deg >> a >> b >> c;
        CHECK(a > 1 && b > 1);
        CHECK(deg == 0 ? (c > 1 && c < 1.01) : c < 1);
    }
    CHECK(Says("sends back more than arrived at every angle. F on the lobe alone still sends back more than 1."));
    CHECK(Says("stays just above 1 square on"));
    CHECK(In(Fold(ReadFile(L + "35/lesson.md")), "A fit below the exact sum makes a factor above the exact one"));
    // Step 5: the last column falls from square on to 85 degrees
    CHECK(1.003 > 0.959);
    CHECK(Says("Step 4's last column falls from square on to 85 degrees."));
    // Lesson 35's albedo red 0.5, kSpecular 0.3
    CHECK(In(ReadFile(L + "35/lesson.md"), "const vec3  kAlbedo    = vec3(0.5, 0.28, 0.22);"));
    CHECK(In(ReadFile(L + "35/lesson.md"), "const float kSpecular  = 0.3;"));
}

TRACE(byhand_step6_plane)
{
    CHECK(Terminal(27, 32) && Terminal(37, 42));
    CHECK(In(Make, "  F 0.09 to 0.18; the angle 127 to 143 degrees; 5268 pixels\n"));
    CHECK(0.09 > 2 * 0.04 && Near(0.18 / 0.04, 4.5, 1e-9));
    CHECK(Says("F is more than twice F0 everywhere, up to four and a half times."));
    CHECK(In(Make, "  113: 0.04  119: 0.04  125: 0.04  131: 0.04  137: 0.04  143: 0.04  149: 0.04  153: 0.04\n"));
    CHECK(Says("F is F0 all the way down the middle"));
    CHECK(In(Make, "right, light at (0, 1, -3)           55,") && In(Make, "no Fresnel, light at (0, 1, -3)      17,"));
    CHECK(In(Make, "right, light at (0, 3, 4)            -2,"));
    CHECK(In(Make, "differ by at most 7 anywhere"));
    CHECK(Says("the model is nowhere brighter than the diffuse alone (it is a little darker, by the 1 − F), and the two "
               "models hardly differ anywhere"));
}

TRACE(byhand_step7_checks)
{
    CHECK(Terminal(11, 15) && Terminal(16, 22));
    // the smallest of each wrong model's largest difference over the three pixels is 16
    const int d[3][5] = {{40, 21, 16, 63, 66}, {26, 18, 15, 65, 55}, {6, 5, 10, 71, 19}};
    CHECK(In(Make, "  (126, 117)  (140, 106, 96)        40      21      16      63      66\n"));
    CHECK(In(Make, "  (142, 117)  (124, 89, 79)         26      18      15      65      55\n"));
    CHECK(In(Make, "  ( 84, 117)  (86, 50, 41)           6       5      10      71      19\n"));
    int least = 999;
    for (int k = 0; k < 5; ++k) least = std::min(least, std::max({d[0][k], d[1][k], d[2][k]}));
    CHECK(least == 16);
    CHECK(Says("Every wrong model is 16 or more off at one pixel at least."));
    // the spec: plane, time 0, 256 by 256, light (0, 1, -3), 8 in each channel
    CHECK(In(Spec, "render size 256 256 time 0.0 geometry plane light 0 1 -3\n"));
    CHECK(Count(Spec, " tol 8\n") == 3);
    CHECK(Says("The checks draw `shadertool`'s plane at time 0, 256 by 256, with the light at (0, 1, −3)"));
    CHECK(Says("Each check allows 8 in each channel"));
    CHECK(Says("these colours are lavapipe's, and no other GPU has been tried."));
    for (const char* p : {"pixel 126 117 rgb 140 106 96", "pixel 142 117 rgb 124 89 79", "pixel 84 117 rgb 86 50 41"})
        CHECK(In(Spec, p));
}

TRACE(byhand_step9_model)
{
    CHECK(Near(16 / (8 * Pi), 0.637, 0.0005));
    CHECK(Says("| `(s + 8) / (8π)` | the factor that makes the lobe send back about 1, whatever its width (Lesson 35) | 0.637 at s = 8 |"));
    CHECK(Near(Schlick(1), 0.04, 1e-12) && Near(Schlick(0), 1.0, 1e-12));
    // the F row points to Step 6 and repeats none of its numbers
    CHECK(Says("| `F` | the share [[reflected]] at this angle: Schlick's term | measured over the plane in Step 6 |"));
    CHECK(Says("Step 7's \"N.V\" measures the other."));
    CHECK(Says("Step 7's \"no 1-F\" (the whole diffuse) and \"F both\" (F in its place) are the two ways of getting it wrong."));
    // pages that cite this step: the max bullet stays
    CHECK(Says("**`max(0, ...)` inside.** A cosine below 0 would make `1 − cos` above 1 and F above 1."));
}

TRACE(byhand_step10_questions)
{
    // Q1
    CHECK(In(Page, "@question 0.423 0.005\n") && Near(std::cos(Deg(65)), 0.423, 0.0005));
    CHECK(In(Questions, "cos 65 = 0.4226") && In(Questions, "cos 130 = -0.6428"));
    CHECK(Near(std::cos(Deg(127 / 2.0)), 0.446, 0.0005) && Near(std::cos(Deg(143 / 2.0)), 0.317, 0.0005));
    CHECK(Says("so the cosine stays between about 0.32 and 0.45"));
    CHECK(Near(1 - std::cos(Deg(130)), 1.64, 0.005));
    // Q2
    const double c = std::cos(Deg(65));
    CHECK(In(Page, "@question 0.1016 0.002\n") && Near(Schlick(c), 0.1016, 0.00005));
    CHECK(In(Questions, "1 - cos = 0.5774, its fifth power 0.0642, times 0.96 = 0.0616, plus F0: 0.1016"));
    CHECK(Near(Schlick(c) / 0.04, 2.5, 0.05));
    CHECK(Schlick(0.5) < Schlick(c) && Schlick(c) < Schlick(std::cos(Deg(70))));
    CHECK(In(Questions, "cos for 1 - cos 0.0529; the power alone 0.0642; F0 plus the whole power 0.1042; power 4 0.1467"));
    CHECK(Says("gives F = 0.053") && Says("gives 0.064") && Says("gives 0.104, only 0.003 more") && Says("gives 0.147"));
    // Q3: F at the glare pixel, read to 1/65025, rounded to what the page uses
    CHECK(In(Questions, "F = 0.165 (grey); 0.1654 (to 1/65025)"));
    CHECK(In(Questions, "pixel (126, 117): diffuse alone (95, 53, 42)  diffuse times 1 - F (79, 44, 35)  specular alone (62, 62, 62)"));
    CHECK(In(Page, "@question 15 1\n") && Near(62 * 0.04 / 0.165, 15.0, 0.05));
    CHECK(Says("is red 62 (measured: the answer with the diffuse left out), and F there is 0.165."));
    CHECK(95 + 15 == 110 && In(Make, "no F (109, 68, 56)"));
    CHECK(In(Make, "== each model's rgb at the three pixels\n"));
    CHECK(Says("(`make.out`'s section \"each model's rgb at the three pixels\", \"no F\";"));
    CHECK(96 - 56 == 40 && In(Make, "  (126, 117)  (140, 106, 96)        40 "));
    CHECK(Near(62 * 0.165 / 0.04, 256, 0.5));
    // Q4: F at the diffuse pixel, 0.1089 to 1/65025: 0.109
    CHECK(In(Questions, "F = 0.110 (grey); 0.1089 (to 1/65025)"));
    CHECK(In(Questions, "pixel (84, 117): diffuse alone (90, 50, 40)  diffuse times 1 - F (80, 45, 35)  specular alone (6, 6, 6)"));
    CHECK(In(Page, "@question 80 1\n") && Near(90 * (1 - 0.109), 80.2, 0.05) && Near(90 * 0.109, 9.8, 0.05));
    CHECK(Says("is red 90 (measured), and F there is 0.109."));
    CHECK(80 + 6 == 86 && In(Spec, "pixel 84 117 rgb 86 50 41"));
    CHECK(In(Make, "F both (15, 11, 10)") && In(Make, "no 1-F (96, 56, 45)") && 90 + 6 == 96);
    // Q5
    CHECK(In(Page, "@question 1.006 0.002\n") && Near(0.92 + 0.086, 1.006, 1e-9));
    CHECK(In(Questions, "F over the hemisphere: 0.0800 to 0.0820; the lobe times F sends back 0.0860; the diffuse times 1 - F 0.9199"));
    CHECK(In(Questions, "summed: 1.0059   slips: 1.086 (no 1 - F), 0.920 (the lobe left out)"));
    CHECK(In(Questions, "F0 = 0.04 for comparison: the lobe 0.0430, the diffuse 0.9599, together 1.0029"));
    CHECK(Near(0.0860 / 0.0430, 2, 0.01) && Near(0.9599 - 0.9199, 0.0430, 0.004));
    CHECK(Says("0.9199 + 0.0860 = 1.0059"));
}

TRACE(byhand_step11_answer)
{
    CHECK(Near(0.1654 / 0.04, 4, 0.2));
    CHECK(Says("pixel (126, 117), where F is about four times F0 (Step 10's third question)"));
    // the four of Step 7's models pass as many checks in variants.out as Step 7 counted
    CHECK(In(Make, "  no Fresnel   2 of 4 passing\n") && Passes("no Fresnel: Lesson 35 with F0", 2));
    CHECK(In(Make, "  N.V          2 of 4 passing\n") && Passes("F of N.V", 2));
    CHECK(In(Make, "  no 1 - F     1 of 4 passing\n") && Passes("the whole diffuse, no 1 - F", 1));
    CHECK(In(Make, "  F on both    1 of 4 passing\n") && Passes("F on both", 1));
    CHECK(Says("Four are Step 7's wrong models, and each passes as many of the four checks as Step 7 counted"));
    // ten more, each with its count and its glare
    CHECK(Passes("F0 on the lobe, 1 - F on the diffuse", 2) && Glare("F0 on the lobe, 1 - F on the diffuse", "(94, 59, 50)"));
    CHECK(Says("**F0 on the lobe, the diffuse times `1 − F`**: 2 of 4, the glare (94, 59, 50), darker than with no Fresnel at all"));
    CHECK(94 < 109 && 59 < 68 && 50 < 56);
    CHECK(Passes("F of N.L", 3) && Glare("F of N.L", "(128, 92, 82)") && Says("**F of `N · L`**: 3 of 4, the glare too dark, (128, 92, 82)."));
    CHECK(Passes("1 - F0 on the diffuse", 2) && Glare("1 - F0 on the diffuse", "(152, 112, 101)"));
    CHECK(Says("**`1 − F0` on the diffuse**: 2 of 4, the glare (152, 112, 101), too bright."));
    CHECK(Passes("the cosine for 1 - cosine", 2) && Glare("the cosine for 1 - cosine", "(107, 67, 56)"));
    CHECK(Passes("the power alone, no F0", 3) && Glare("the power alone, no F0", "(131, 95, 85)"));
    CHECK(Passes("power 4", 2) && Glare("power 4", "(158, 126, 117)") && Passes("power 6", 2) && Glare("power 6", "(129, 92, 82)"));
    CHECK(Says("**the cosine for `1 − cos`**: 2 of 4, F stays near F0 everywhere and the glare is (107, 67, 56). **The fifth "
               "power alone, no F0**: 3 of 4, the glare (131, 95, 85). **The fourth power**: 2 of 4, (158, 126, 117); **the "
               "sixth**: 2 of 4, (129, 92, 82)."));
    CHECK(Passes("no factor on the lobe", 2) && Glare("no factor on the lobe", "(176, 141, 131)"));
    CHECK(Passes("the lobe times the albedo", 2) && Glare("the lobe times the albedo", "(110, 61, 48)"));
    CHECK(Passes("H not normalised", 1) && Glare("H not normalised", "(70, 41, 33)"));
    CHECK(Says("**the lobe without its factor**: 2 of 4, the glare (176, 141, 131). **The lobe times the albedo**: 2 of 4, "
               "the glare tinted, (110, 61, 48). **H not normalised**: 1 of 4, the glare (70, 41, 33)."));
    // 17 variants: 4 of Step 7, 10 more, F0 plus the whole power, and the 2 that are not mistakes
    CHECK(Count(Variants, " of 4 passing.") - 1 == 4 + 10 + 1 + 2 && Says("Ten more:"));
    // F0 plus the whole power: 4 of 4, at most 2 off, the glare 1.5 levels brighter on average
    CHECK(Passes("F0 plus the whole power", 4) && In(Model("F0 plus the whole power"), "most off anywhere 2"));
    CHECK(Near((After(Model("F0 plus the whole power"), "glare mean ") - After(Model("the answer"), "glare mean ")) * 255, 1.5, 0.05));
    CHECK(Says("no pixel is more than 2 off and the glare is 1.5 levels brighter on average"));
    // 18 scenes, at most 3 in a pixel and 1.85 in a patch's mean
    CHECK(Count(Scenes, "light (") == 18 && Count(Scenes, "plane   light") == 12 && Count(Scenes, "sphere  light") == 6);
    int most = 0;
    double patch = 0;
    for (size_t at = Scenes.find("most off one channel "); at != std::string::npos; at = Scenes.find("most off one channel ", at + 1)) {
        most = std::max(most, std::stoi(Scenes.substr(at + 21)));
        patch = std::max(patch, After(Scenes.substr(at), "best box mean shift "));
    }
    CHECK(most == 3 && Near(patch, 1.85, 1e-9));
    CHECK(Says("it [[moves]] no pixel by more than 3 levels and no patch's mean by more than 1.85"));
    CHECK(Near(0.04 + std::pow(1 - 0.0, 5), 1.04, 1e-12) && Says("at a glancing angle its F is 1.04"));
    // the passage on rounding
    CHECK(In(Excerpt, "returns one of the two unsigned binary integer values with exactly [eq]#b# bits which are closest"));
    CHECK(In(Excerpt, "Implementations should: round to nearest."));
    CHECK(In(Excerpt, "=== Conversion From Floating-Point to Normalized Fixed-Point"));
    CHECK(Says("(Vulkan specification 1.4.357, \"Conversion From Floating-Point to Normalized Fixed-Point\": it should round "
               "to the nearest, and need not; the passage is in `lessons/renders/38/spec.excerpt.txt`)"));
    // the two that are not mistakes
    CHECK(Passes("not a mistake: F of L.H", 4) && In(Model("not a mistake: F of L.H"), "most off anywhere 1"));
    CHECK(Passes("not a mistake: no max in Schlick", 4) && In(Model("not a mistake: no max in Schlick"), "most off anywhere 0"));
}

TRACE(byhand_said_once)
{
    // rule 1: each measured number is said once; the other places point to it
    CHECK(Count(Flat, "Done when") == 1);
    CHECK(!Says("40 too dark") && !Says("21 too bright") && !Says("15 too bright") && !Says("71 too dark"));
    CHECK(!Says("10 too bright") && !Says("0.09 to 0.18") && !Says("127 to 143") && !Says("1.003"));
    CHECK(!Says("F is 0.16") && !Says("0.16, 0.16 and 0.11") && !Says("up to 55") && !Says("at most 7"));
    CHECK(!Says("0.070 at 60") && !Says("1.32") && !Says("0.959") && !In(Flat, "SPIR-V"));
    CHECK(Count(Flat, "lavapipe") == 2);   // Step 1's machine, and Step 7's colours
    CHECK(Count(Flat, "four times F0") == 1 && Count(Flat, "the faint highlight of Step 1's right-hand picture") == 1);
}

TRACE(byhand_fixit_38a)
{
    // the warm-up of Lesson 39: the colleague's dot(N, V), measured by verify_fixits on this machine
    CHECK(In(Broken, "pixel (126, 117) is rgb(157, 125, 117), expected rgb(140, 106, 96)"));
    CHECK(In(Broken, "pixel (142, 117) is rgb(137, 105, 97), expected rgb(124, 89, 79)"));
    CHECK(In(Broken, "2 of 4 passing."));
    CHECK(157 - 140 <= 21 && 117 - 96 == 21 && 97 - 79 == 18 && std::max({137 - 124, 105 - 89}) < 18);
    CHECK(In(Make, "N.V (81, 51, 42)") && std::max({86 - 81, 51 - 50, 42 - 41}) == 5);
    CHECK(In(Fixit, "Two checks fail, at the glare and beside it: 21 and 18 too bright in the channel furthest off. The "
                    "pixel away from the glare passes, 5 off."));
    CHECK(In(Fixit, "Lesson 38, Step 7 measured the colleague's version as \"N.V\"."));
    // the hints do not repeat what the check prints (its hint, its why, F there)
    CHECK(In(Broken, "Lesson 38, Step 3: which parts of the floor send the") && In(Broken, "F is 0.23 here instead of"));
    CHECK(!In(Fixit, "Lesson 38, Step 3: which parts") && !In(Fixit, "0.23") && !In(Fixit, "angle between H and L"));
    CHECK(In(Fixit, "@hint1 Which way do the parts of the floor that send the glare to the eye face: along N, or along H?"));
    CHECK(In(Fixit, "@hint2 dot(N, V) is the right cosine when light comes from every direction at once (Lesson 40), not "
                    "for one light's highlight."));
}

TRACE(byhand_review_fixes)
{
    // E1: what is drawn and what is worked out; make.out lines 1-10 come from numpy in measure38.py, not shadertool
    CHECK(Says("Worked out: the term at each angle, and what each way of combining the two sends back over the "
               "hemisphere. Measured: a plane drawn each way"));
    CHECK(Says("Each picture on this page, and each colour or value read back from one, was drawn with `shadertool`"));
    CHECK(!Says("Each measurement on this page was made with"));
    CHECK(Says("Step 2's table and the sums over the hemisphere (Step 4, and Step 10's fifth question) are arithmetic, "
               "not drawn"));
    const std::string m = ReadFile(L + "38/renders/measure38.py");
    CHECK(m.find("def schlick(c):") < m.find("def render(") && m.find("def reflected(f):") < m.find("def render("));
    // E2: the hint's order is the answer's, which Step 9's block (F, f, colour) is not
    CHECK(Says("Write it in this order: the four directions, the cosine to the light, the lobe and its factor, then F"));
    CHECK(!Says("Step 9's order"));
    // G1: Lesson 35's model by pointers in Step 1; its symbols once, in Step 9's table
    CHECK(Says("Lesson 35's model cannot do this. Its BRDF is Lambert's diffuse part plus Blinn–Phong's lobe with its "
               "factor, and the light arriving multiplies it once (Lesson 35, Steps 2 to 4); N, L, V and H are Lesson "
               "09's (Step 3 there), and Step 9's table gives every symbol:"));
    CHECK(!Says("times the light arriving (Lesson 35, Steps 2 to 4), in Lesson 09's directions"));   // E3: a verb
    CHECK(Says("| `f` | the BRDF: of the light arriving from `L`, how much leaves towards `V` (Lesson 35, Step 2) |"));
    CHECK(Count(Flat, "send back about 1") == 1 && Count(Flat, "sends back about 1") == 0);
    CHECK(!Says("Lesson 35's model is where it starts") && Count(Flat, "Lesson 35's code, unchanged") == 1);
    CHECK(!Says("white; only `kAlbedo` gives a colour") && Count(Flat, "**The lobe is white.**") == 1);
    CHECK(Count(Flat, "cannot go below 0") == 1 && !Says("never goes below 0") && Says("Step 9 says why it stays."));
    CHECK(Says("A renderer's tests check each shading model as Step 4 checked this one, with a white albedo, the worst "
               "case, and at many light angles"));
    // G2: θ is the angle at which the light meets the surface; Step 3 rules out N · L as well, which Step 11 measures
    CHECK(Says("θ is the angle at which the light meets the [[surface]] (Step 3 says which angle that is, for a highlight)"));
    CHECK(!Says("θ is the angle between the light and the normal"));
    CHECK(Says("the angle is not between the normal and the light, nor between the normal and the eye."));
    CHECK(Says("So is N · L, the angle at which the light meets the plane as a whole: Step 11's answer measures it."));
    CHECK(Passes("F of N.L", 3) && Says("**F of `N · L`**: 3 of 4"));
    // S1 and S4: no prose line over 120 characters, and none cut short (under 80) before the end of its paragraph
    auto chars = [](const std::string& l) {   // UTF-8 characters: every byte but a continuation byte
        return static_cast<int>(std::count_if(l.begin(), l.end(), [](char c) { return (c & 0xC0) != 0x80; }));
    };
    auto prose = [](const std::string& l) {
        return !l.empty() && l.rfind("|", 0) != 0 && l.rfind("@", 0) != 0 && l.rfind("#", 0) != 0 &&
               l.rfind("time:", 0) != 0 && l.rfind("```", 0) != 0 && l.rfind("lesson:", 0) != 0 &&
               l.rfind("title:", 0) != 0 && l.rfind("emoji:", 0) != 0 && l.rfind("kind:", 0) != 0;   // the header
    };
    std::vector<std::string> lines;
    std::istringstream s(Page);
    for (std::string line; std::getline(s, line);) lines.push_back(line);
    bool code = false;
    int longest = 0, cut = 0;
    for (size_t i = 0; i < lines.size(); ++i) {
        if (lines[i].rfind("```", 0) == 0) { code = !code; continue; }
        if (code || !prose(lines[i])) continue;
        longest = std::max(longest, chars(lines[i]));
        const bool row = lines[i].find(" | ") != std::string::npos;   // an @tests row is one line of its own
        if (!row && i + 1 < lines.size() && prose(lines[i + 1]) && lines[i + 1].rfind("- ", 0) != 0 && chars(lines[i]) < 80)
            ++cut;
    }
    CHECK(longest <= 120);
    CHECK(cut == 0);
    // the @tests rows, one a line, as the simulation names them
    CHECK(In(Page, "@tests\nThe glare grows towards a glancing angle | pixel (126, 117): 140 106 96\n"
                   "What the glare sends back, the diffuse does not | pixel (142, 117): 124 89 79\n"
                   "The diffuse keeps its colour | pixel (84, 117): 86 50 41\nThe shader uses pow | `GLSL.Pow`\n"));
}

TRACE(byhand_other_lessons)
{
    CHECK(In(StepOf("09", 3), "the *halfway vector*, `L + V` made unit length again"));
    CHECK(In(StepOf("35", 2), "BRDF") && In(StepOf("35", 2), "of the light that arrives from L, how much leaves towards V"));
    CHECK(In(StepOf("35", 4), "Multiplied by (s + 8) / (8π), the lobe is taller the narrower it is"));
    CHECK(In(StepOf("35", 6), "the normalised lobe sends back only") && In(StepOf("35", 6), "a division by the cosines to L and to V"));
    CHECK(In(StepOf("02", 5), "lavapipe"));
    CHECK(In(StepOf("10", 5), "validation layer"));
    CHECK(In(StepOf("39", 1), "tiny mirrors") || In(Fold(ReadFile(L + "39/lesson.md")), "A surface of tiny mirrors"));
    CHECK(In(Fold(ReadFile(L + "39/lesson.md")), "shadowing"));
    CHECK(In(StepOf("40", 5), "The mirror, and F of N · V"));
    // pages that cite this one's steps: 143 and 130 rely on Step 2's F0 from n and water's 0.020; 40 on Step 3
    CHECK(In(Fold(ReadFile(L + "130/lesson.md")), "(Lesson 38, Steps 1 and 2; water is lower, 0.020)"));
    CHECK(Says("water has n = 1.33, so F0 = 0.020"));
    const size_t s2 = Page.find("## Step 2 "), s3 = Page.find("## Step 3 "), box = Page.find("@details Deeper: where 0.04 comes from");
    CHECK(s2 < box && box < s3);
    CHECK(Says("H is N itself, and H · V is N · V."));
    // the warm-up's fixit is 37a, shown here
    CHECK(In(Page, "@fixit 37a\n"));
}
