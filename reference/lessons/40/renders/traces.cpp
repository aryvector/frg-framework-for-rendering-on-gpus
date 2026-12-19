// Lesson 40's checks for maintainer/tools/traces.py 40. A shader lesson: its code blocks are GLSL, a formula and shell commands,
// which renders/variants.py lists in NOT_CODE (the simulation, commands.py, measure40.py and turn/variants.py run them).
// What this file checks:
//   byhand_blocks_are_the_files: Step 8's declarations and Step 11's answer are, character for character, the answer
//     shaders/step-11.frag, split at `void main()`; measure40.py draws the same lines; the commands are the ones
//     commands.py typed.
//   the other byhand_ traces: every number the page works out, from the page's own formulas; every measured number it
//     quotes, found in the run that measured it (make.out, commands.out, turn/variants.out, turn/questions.out,
//     turn/spot/pictures.out, the three specs); every claim about shadertool, found in its source; and every claim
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
const double kPi = 3.14159265358979;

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

const std::string Page = ReadFile(L + "40/lesson.md");
const std::string Flat = Fold(Page);
bool Says(const std::string& sentence) { return In(Flat, Fold(sentence)); }
const std::string Make = ReadFile(L + "40/renders/make.out");
const std::string Commands = ReadFile(L + "40/renders/commands.out");
const std::string Variants = ReadFile(L + "40/turn/variants.out");
const std::string Questions = ReadFile(L + "40/turn/questions.out");
const std::string Pictures = ReadFile(L + "40/turn/spot/pictures.out");
const std::string Spec = ReadFile(C + "shader-specs/lesson40.spec");
const std::string SpecLow = ReadFile(C + "shader-specs/lesson40-low.spec");
const std::string SpecSpot = ReadFile(C + "shader-specs/lesson40-spot.spec");
const std::string Answer = ReadFile(L + "40/shaders/step-11.frag");
const std::string Head = ReadFile(L + "40/renders/head.glsl");
const std::string Measure = ReadFile(L + "40/renders/measure40.py");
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
// The numbers on one line, in order.
std::vector<double> Nums(const std::string& line)
{
    std::vector<double> v;
    const std::regex num("[-+]?[0-9]+(\\.[0-9]+)?");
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

// One section of turn/variants.out: its name's line and the line after it.
std::string Section(const std::string& name)
{
    const std::string v = "\n" + Variants;
    size_t at = v.find("\n" + name + " ");
    if (at == std::string::npos) return "";
    size_t nl = v.find('\n', at + 1);
    size_t end = v.find('\n', nl + 1);
    return v.substr(at + 1, end - at - 1);
}
bool Counts(const std::string& name, int main, int low, int spot)
{
    const std::string s = Section(name);
    return In(s, "main " + std::to_string(main) + " of 5 passing.") && In(s, "low " + std::to_string(low) + " of 1 passing.") &&
           In(s, "spot " + std::to_string(spot) + " of 1 passing.");
}

struct V3 { double x, y, z; };
V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V3 operator*(V3 a, double k) { return {a.x * k, a.y * k, a.z * k}; }
double Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 Cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
double Len(V3 a) { return std::sqrt(Dot(a, a)); }
V3 Unit(V3 a) { return a * (1.0 / Len(a)); }
V3 Reflect(V3 i, V3 n) { return i - n * (2.0 * Dot(n, i)); }
bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
double Schlick(double c) { return 0.04 + 0.96 * std::pow(1.0 - std::max(c, 0.0), 5.0); }
double Deg(double rad) { return rad * 180.0 / kPi; }
} // namespace

TRACE(byhand_blocks_are_the_files)
{
    const size_t cut = Answer.find("void main()");
    CHECK(cut != std::string::npos);
    CHECK(HasBlock(Answer.substr(0, cut)));                      // Step 8: the declarations and the constants
    CHECK(HasBlock(Answer.substr(cut)));                         // Step 11's answer: main, to the end
    CHECK(Trim(Head) == Trim(Answer.substr(0, cut)));            // measure40.py draws with the same declarations
    CHECK(PageBlocks().size() == 5);   // those two, Step 9's formula, and Step 12's two command blocks
    CHECK(HasBlock("shadertool.bat --file yours.frag --check shader-specs/lesson40.spec --verbose\n"));
    CHECK(HasBlock("shadertool.bat --file yours.frag --check shader-specs/lesson40-low.spec --verbose\n"
                   "shadertool.bat --file yours.frag --check shader-specs/lesson40-spot.spec --verbose\n"));
    // each command line appears once on the page (Steps 8 and 11 point to Step 12's), and commands.py typed them all
    CHECK(Count(Page, "\nshadertool.bat ") == 3);
    CHECK(Says("Run the three specs with Step 12's commands."));
    CHECK(In(Commands, "== the page's shadertool.bat lines: 3,"));
    CHECK(In(ReadFile(L + "40/renders/commands.py"), "if l.startswith('shadertool.bat ')"));
    CHECK(In(ReadFile(L + "40/renders/commands.py"), "(H.parent / 'shaders' / 'step-11.frag').read_text()"));
    // the simulation ran the answer: 5 of 5
    CHECK(In(ReadFile(L + "40/sim/summary.json"), "\"passing\": 5"));
    CHECK(In(ReadFile(L + "40/sim/final.txt"), "5 of 5 passing."));
    // measure40.py's right model is the answer's main, line for line, without the comments
    std::istringstream body(Answer.substr(cut));
    int lines = 0;
    for (std::string line; std::getline(body, line);) {
        const size_t c = line.find("//");
        if (c != std::string::npos) line = line.substr(0, c);
        while (!line.empty() && line.back() == ' ') line.pop_back();
        if (line.empty() || line == "void main()") continue;
        ++lines;
        CHECK(In(Measure, line + "\n"));
    }
    CHECK(lines == 23);   // the 23 lines of main between its name and its end, braces included
    CHECK(In(Measure, "RIGHT = PRE + GATHER + END"));
    // Windows only: no Linux command or word left on the page
    CHECK(!In(Page, "Linux") && !std::regex_search(Page, std::regex("\\.sh\\b")) && !In(Page, "./shadertool"));
}

TRACE(byhand_step1_surroundings)
{
    CHECK(Terminal(1, 7));
    CHECK(In(MakeLines(1, 1), "== the environment: each face one colour (rgb / 255)"));
    CHECK(In(MakeLines(2, 2), "+X, the right    (0.902, 0.706, 0.471)"));
    CHECK(In(MakeLines(7, 7), "-Z, in front     (0.353, 0.431, 0.549)"));
    CHECK(In(Measure, "assert (a == a[0]).all(), f'env_{f}.png is not one flat colour'"));
    CHECK(Says("This lesson's surroundings are `shader-specs/env_*.png`, six faces of one flat colour each, read as "
               "numbers from 0 to 1:"));
    // Lesson 09's ambient constant, and what its Going deeper says replaces it
    CHECK(In(Fold(ReadFile(L + "09/lesson.md")), "Lesson 40 replaces it with light gathered from an image of the surroundings."));
    CHECK(In(StepOf("09", 1), "here, a constant, 0.1"));
    CHECK(Says("Lesson 09 lit the dark side of a sphere with a constant, the same light from every direction, and its "
               "Going deeper said what replaces it: light gathered from an image of the surroundings."));
    // a BRDF, as Lesson 35, Step 2 has it
    CHECK(In(StepOf("35", 2), "of the light that arrives from L, how much leaves towards V"));
    CHECK(Says("(Lesson 35, Step 2: a BRDF says, of the light arriving from one direction, how much leaves towards another)"));
    // the machine: lavapipe on Windows 11, and the file
    CHECK(Says("Each picture on this page, and each colour or value read back from one, was drawn with `shadertool` on the "
               "course's software GPU, Mesa's lavapipe on Windows 11, `llvmpipe (LLVM 21.1.7, 256 bits)` (Lesson 02, "
               "Step 5). The outputs it shows are in `lessons/renders/40/make.out`."));
    CHECK(In(StepOf("02", 5), "lavapipe"));
    CHECK(Count(Page, "@terminal ") == Count(Page, "@terminal renders/make.out "));
    CHECK(ReadFile(C + "lessons/renders/40/make.out") == Make);   // the shipped copy is the same run
    CHECK(In(Make, "== the GPU (shadertool --info)\n  device              : llvmpipe (LLVM 21.1.7, 256 bits)\n"));
    CHECK(In(Commands, "== the GPU (shadertool --info)\n  device              : llvmpipe (LLVM 21.1.7, 256 bits)\n"));
    CHECK(In(Variants, "== the GPU (shadertool --info)\n  device              : llvmpipe (LLVM 21.1.7, 256 bits)\n"));
}

TRACE(byhand_step1_measurements)
{
    CHECK(Says("Four of the maintainer's scripts (not in your copy) ran `shadertool` for this page: `measure40.py`, whose "
               "output is `make.out`; `turn/variants.py`, behind the mistakes listed with Step 11's answer; "
               "`turn/spot/pictures.py`, which draws Step 11's two pictures of the spot; and `commands.py`, which types "
               "Step 12's commands as printed, whose output is `commands.out`. `turn/questions.py` works Step 10's "
               "answers, and `turn/spot/make_spot.py` made the spot's six faces."));
    CHECK(Says("Each script that runs `shadertool` records that every run had the validation layer (Lesson 10, Step 5: "
               "the layer that checks every call against Vulkan's rules)."));
    CHECK(In(StepOf("10", 5), "validation layer"));
    CHECK(Says("A render with `--strict` exits with an error on any validation error; a run with `--check` counts a "
               "validation error as one more failing check, so its total would not read \"of 5\" or \"of 1\"."));
    CHECK(Says("Every render but Step 6's frame times was made with `--strict` and exited without an error, every total "
               "reads \"of 5\" or \"of 1\", and neither the frame times nor Step 12's commands reported a validation error."));
    // the faces' colours and the sums of Steps 3 and 4 (make.out 1 to 24) are worked out in numpy: measure40.py first
    // calls shadertool (st) in render(), after them; Step 4's last line, make.out 35, is drawn
    CHECK(Says("The faces' colours and the sums of Steps 3 and 4, but for Step 4's last line, are arithmetic, not drawn: "
               "`measure40.py` works them out from the faces' files."));
    {
        const std::string pre = Measure.substr(0, Measure.find("def render("));
        const std::regex call("\\bst\\(");
        CHECK(std::distance(std::sregex_iterator(pre.begin(), pre.end(), call), std::sregex_iterator()) == 1);   // def st( only
        CHECK(In(pre, "print('== a surface facing N: the face N points at, and what arrives over the hemisphere / pi')") &&
              In(pre, "print('== the same sum with k x k directions, as the shader takes it: the largest error')"));
        CHECK(Terminal(1, 7) && Terminal(8, 16) && Terminal(17, 24) && Terminal(35, 35));
        CHECK(MakeLines(1, 1).rfind("== the environment: each face one colour", 0) == 0 &&
              MakeLines(8, 8).rfind("== a surface facing N", 0) == 0 &&
              MakeLines(17, 17).rfind("== the same sum with k x k", 0) == 0 &&
              MakeLines(35, 35).rfind("== 16 x 16 against 32 x 32 directions, on the GPU", 0) == 0);
        CHECK(In(Measure, "print('== 16 x 16 against 32 x 32 directions, on the GPU, whole sphere: largest difference '"));
    }
    CHECK(Says("`make.out`'s sections \"the validation layer of the runs above\" and \"the GPU (shadertool --info)\" name the "
               "layer, 1.4.357, and the GPU."));
    // shadertool's source: --strict counts errors only; --check adds a failing check for them
    CHECK(In(StMain, "\"  --strict               exit non-zero if any validation error occurred\\n\""));
    CHECK(In(StMain, "bad.actual = std::to_string(g_validation_errors) + \" validation error(s) during the render\";") &&
          In(StMain, "outcomes.insert(outcomes.begin(), bad);"));
    CHECK(In(StMain, "\"[shadertool] %u validation error(s) were reported\\n\""));
    CHECK(In(StMain, "\"[shadertool] validation layers not installed; continuing without\\n\""));
    // the scripts: every render --strict (but the moved answer's), each run's layer recorded
    const std::string variants = ReadFile(L + "40/turn/variants.py");
    const std::string pictures = ReadFile(L + "40/turn/spot/pictures.py");
    const std::string commands = ReadFile(L + "40/renders/commands.py");
    CHECK(In(Measure, "'--headless', '--strict'") && In(Measure, "if r.returncode != 0:"));
    CHECK(In(variants, "'--headless', '--strict',") && Count(variants, "kind='render'") == 1 && !In(variants, "strict else"));
    CHECK(In(pictures, "'--headless', '--strict'") && In(pictures, "assert r.returncode == 0, out"));
    for (const std::string* s : {&Measure, &variants, &pictures, &commands})
        CHECK(In(*s, "shadertool.bat") && In(*s, "'validation layers not installed' in "));
    CHECK(!In(ReadFile(L + "40/turn/questions.py"), "shadertool") && !In(ReadFile(L + "40/turn/spot/make_spot.py"), "shadertool"));
    // each output records every run with the layer
    const std::string none = "of which it ran without the validation layer: 0";
    CHECK(std::regex_search(Make, std::regex("shadertool runs: [0-9]+, " + none)));
    CHECK(In(Make, " renders with --strict (exit non-zero on any validation error), all exit 0\n"));
    CHECK(In(Make, " --bench runs, all exit 0; validation errors reported: 0\n"));
    CHECK(std::regex_search(Variants, std::regex("== shadertool runs: [0-9]+, " + none)));
    CHECK(In(Variants, " renders with --strict (exit non-zero on any validation error): all exit 0\n"));
    CHECK(In(Variants, " --check runs (a validation error adds a failing check); validation errors reported: 0\n"));
    CHECK(!In(Variants, "without --strict") && !In(variants, "interpolateAtOffset("));
    CHECK(In(Pictures, "40-spot.png brightest channel 25 ; --strict, exit 0; with the validation layer: yes\n"));
    CHECK(In(Pictures, "40-spot-no-half.png brightest channel 23 ; --strict, exit 0; with the validation layer: yes\n"));
    CHECK(In(Commands, "  runs without the validation layer: 0; runs that reported validation errors: 0\n"));
    // every total is of 5 or of 1
    const std::regex passing("[0-9]+ of ([0-9]+) passing");
    int totals = 0;
    for (const std::string* s : {&Make, &Variants, &Commands})
        for (std::sregex_iterator i(s->begin(), s->end(), passing), e; i != e; ++i, ++totals)
            CHECK((*i)[1] == "5" || (*i)[1] == "1");
    CHECK(totals == 8 + 3 * 33 + 3);   // make.out; the answer, 26 variants and 6 moved, three specs each; commands.out
    // the layer and its manifest
    CHECK(In(Make, "== the validation layer of the runs above\n  VK_LAYER_KHRONOS_validation 1.4.357, "
                   "VkLayer_khronos_validation.json (the Vulkan SDK's)\n"));
    CHECK(In(ReadFile("C:/VulkanSDK/1.4.357.0/Bin/VkLayer_khronos_validation.json"), "\"api_version\": \"1.4.357\""));
    // the scripts are not in the learner's copy
    const std::string noship = ReadFile(L + "40/renders/.noship");
    for (const char* f : {"measure40.py", "commands.py"}) CHECK(In(noship, std::string("\n") + f + "\n"));
}

TRACE(byhand_step2_cube)
{
    CHECK(In(Answer, "layout(set = 0, binding = 0) uniform samplerCube u_env;"));
    CHECK(In(Fold(ReadFile(L + "27/lesson.md")), "`u_tex` is the texture `shadertool` binds at set 0, binding 0"));
    CHECK(Says("The six faces are one cube map, a `samplerCube` at set 0, binding 0, where Lesson 27's `sampler2D` was."));
    CHECK(In(StMain, "// A 2D texture and a cubemap are mutually exclusive: both bind at set 0,"));
    // Lesson 27's Going deeper box on cube maps
    CHECK(In(Fold(ReadFile(L + "27/lesson.md")), "@details Cube maps ignore the address mode"));
    CHECK(In(Fold(ReadFile(L + "27/lesson.md")), "Lesson 40 samples one."));
    // the camera at time 0: (3.5 sin(0), 1.2, 3.5 cos(0))
    CHECK(In(StMain, "const float r = 3.5f;") && In(StMain, "cam[1] = 1.2f;"));
    CHECK(Says("The camera sits on the +Z side, at (0, 1.2, 3.5), a little above the sphere and looking at its centre"));
    // the cube figure: its two directions are make.out's N at the first pixel and R at the top
    const std::string fig = ReadFile(L + "40/diagrams.py");
    CHECK(In(fig, "d = (0.76, 0.40, 0.51): x is largest in size, and positive: +X."));
    CHECK(In(fig, "d = (0.00, 0.63, -0.78): z is largest in size, and negative: -Z."));
    CHECK(In(MakeLines(46, 46), "N (+0.76, +0.40, +0.51)") && In(MakeLines(47, 47), "R (+0.00, +0.63, -0.78)"));
}

TRACE(byhand_step3_irradiance)
{
    CHECK(Terminal(8, 16));
    CHECK(In(StepOf("35", 2), "Lambert's BRDF is a constant") && In(StepOf("35", 2), "/ π: summed with the cosine, it sends back exactly the albedo"));
    CHECK(In(StepOf("35", 2), "A *solid angle* measures a set of directions by the area they cover on a sphere of radius 1"));
    CHECK(In(StepOf("35", 2), "The sums on this page cut the hemisphere into 2,000 rings by 4,000 slices, each weighted by its solid angle"));
    CHECK(Says("each weighted by its solid angle (the area it covers on a sphere of radius 1)"));
    CHECK(In(Measure, "n = 1000") && In(Measure, "ph = (np.arange(2 * n) + 0.5) / (2 * n) * 2 * np.pi"));
    CHECK(Says("cut into 1,000 rings by 2,000 slices"));
    // M5, Part three: the cosine over the hemisphere adds up to pi
    const std::string m5 = ReadFile(C + "math-weekends/M5-solid-angles.html");
    CHECK(In(m5, "Part three · The cosine that keeps appearing") && In(m5, "= πL"));
    CHECK(Says("([Maths day M5](maths:5), Part three)"));
    CHECK(In(Measure, "- np.pi) < 1e-4   # the cosine sums to pi"));
    // the numbers the paragraph reads
    CHECK(In(MakeLines(10, 10), "+X              (0.902, 0.706, 0.471)      (0.657, 0.583, 0.499)"));
    CHECK(In(MakeLines(13, 13), "-Y              (0.118, 0.110, 0.098)      (0.262, 0.258, 0.260)"));
    CHECK(Says("Facing +X, the warm face: 0.902 of red along N, 0.657 over the hemisphere"));
    CHECK(Says("Facing down, −Y: 0.118 along N, 0.262 over the hemisphere, more than twice as much"));
    CHECK(0.262 > 2 * 0.118);
}

TRACE(byhand_step4_directions)
{
    CHECK(Terminal(17, 24));
    const std::vector<double> e1 = Nums(MakeLines(19, 19)), e4 = Nums(MakeLines(20, 20)), e16 = Nums(MakeLines(21, 21)),
                              e64 = Nums(MakeLines(22, 22)), e256 = Nums(MakeLines(23, 23)), e1024 = Nums(MakeLines(24, 24));
    CHECK(e1.size() == 4 && e1[2] == 1 && std::lround(e1[3]) == 75);
    CHECK(Says("One direction, the middle of the one ring, 45 degrees from N, is 75 levels off."));
    CHECK(Near(Deg(std::asin(std::sqrt(0.5))), 45.0, 1e-9));   // k = 1: u = 0.5, r = sqrt(0.5)
    CHECK(e4[2] == 4 && e16[2] == 16 && e16[3] > e4[3]);
    CHECK(Says("16 directions are worse than 4 here"));
    // 4 by 4 about an axis normal: T and B are two other axes (measure40.py's frame()), every slice's |cos| equals its
    // |sin|, so each direction's two components across are equal in size; they are the largest only on the outer ring
    CHECK(In(Measure, "up = np.array([0.0, 1.0, 0.0]) if abs(N[1]) < 0.999 else np.array([1.0, 0.0, 0.0])"));
    {
        int ties = 0, tiedRing = -1;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j) {
                const double u = (i + 0.5) / 4, phi = 2 * kPi * (j + 0.5) / 4, r = std::sqrt(u);
                const double across = r * std::fabs(std::cos(phi)), across2 = r * std::fabs(std::sin(phi));
                CHECK(Near(across, across2, 1e-12));
                if (across > std::sqrt(1 - u)) { ++ties; tiedRing = i; }
            }
        CHECK(ties == 4 && tiedRing == 3);
    }
    CHECK(Says("At 4 by 4 and a normal along an axis, the outer ring's four directions fall exactly on an edge between "
               "two faces, so which face each reads, and that line's number, depends on how the last bit of a sum rounds."));
    CHECK(In(MakeLines(21, 21), "4 x 4  =  16 directions:"));
    CHECK(e64[3] > e256[3] && e256[3] > e1024[3] && e64[2] == 64);
    CHECK(Says("From 64 the error falls steadily."));
    CHECK(e256[2] == 256 && e256[3] == 3.2);
    CHECK(Says("This lesson takes 16 by 16, 256 directions, 3.2 levels off at most at those normals."));
    CHECK(Terminal(35, 35));
    CHECK(In(MakeLines(35, 35), "== 16 x 16 against 32 x 32 directions, on the GPU, whole sphere: largest difference "));
}

TRACE(byhand_step5_mirror)
{
    CHECK(In(StepOf("38", 2), "F = F0 + (1 − F0) × (1 − cos θ)⁵"));
    CHECK(Says("Schlick's `F = F0 + (1 − F0) × (1 − cos θ)⁵` (Lesson 38, Step 2)"));
    CHECK(In(Answer, "const float kF0        = 0.04;"));
    CHECK(In(StepOf("38", 3), "H is N itself, and H · V is N · V"));
    CHECK(In(StepOf("38", 4), "The diffuse part is the light that went in: times (1 − F)."));
    CHECK(Says("so the diffuse is times (1 − F), as in Lesson 38, Step 4"));
    // the white furnace, defined here; Lesson 134, Step 3 is the furnace a path tracer is checked with
    CHECK(Says("The test for this is called the white furnace: a [[surface]] lit equally from every direction by white "
               "light, as inside a furnace, must send back exactly what arrives."));
    CHECK(In(StepOf("134", 3), "The furnace: an answer known in advance") &&
          In(StepOf("134", 3), "a closed room whose every wall emits the same E and [[reflects]] the same a."));
    CHECK(Says("(Lesson 134, Step 3 uses a furnace to check a path tracer.)"));
    CHECK(In(MakeLines(53, 53), "albedo 1, faces white, kEnvironment 0.5"));
    CHECK(Says("Here: every face white and the albedo 1, at half brightness so that nothing clips:"));
    CHECK(Terminal(53, 55));
    CHECK(In(MakeLines(53, 53), "== white furnace: albedo 1, faces white, kEnvironment 0.5"));
    CHECK(In(MakeLines(54, 54), "the lesson's model   127 to 128   (127.5 is all that arrives)"));
    CHECK(In(MakeLines(55, 55), "no 1 - F             133 to 255   (127.5 is all that arrives)"));
    CHECK(Says("The model sends back exactly what arrives at every pixel of the sphere, 127 or 128 against 127.5"));
    CHECK(2 * 127.5 == 255.0);
    CHECK(Says("Without the (1 − F) it sends back more, up to twice as much at the rim, where F is near 1."));
    // the At work box adds only what is new, and points here for the furnace
    CHECK(Says("@box At work Real-time renderers light almost every object this way, and keep Step 5's white furnace as a "
               "test: a sphere that shows up against a white background is making or losing light. @end"));
}

TRACE(byhand_step6_cost)
{
    CHECK(Terminal(49, 52));
    CHECK(In(MakeLines(49, 49), "== a frame of 256 by 256, the median of frames 2 to 20 (shadertool --bench), five runs of each, in ms"));
    const std::vector<double> one = Nums(MakeLines(50, 50)), many = Nums(MakeLines(51, 51));
    CHECK(one.size() == 6 && many.size() == 6);   // the "1" or "256", then five times
    for (int i = 1; i < 6 && one.size() == 6 && many.size() == 6; ++i) CHECK(many[i] / one[i] > 15.0);
    CHECK(Says("In each of these runs the 256 lookups took more than fifteen times as long as the one."));
    // how shadertool times a frame, and how measure40.py ran it
    CHECK(In(StMain, "const auto submitted_at = std::chrono::steady_clock::now();"));
    CHECK(In(StMain, "rest[rest.size() / 2]") && In(StMain, "frames 2 to %zu: best %.2f ms, median %.2f ms"));
    CHECK(In(Measure, "'--frames', '20', '--bench'") && In(Measure, "for _ in range(5):"));
    CHECK(Says("each frame timed on the CPU's clock from the submit to the wait's end, and the median of frames 2 to 20 "
               "taken; five runs of each shader, in turn"));
    // mip levels as Lesson 29 has them; shadertool's cube map has one level, UNORM, and is the one texture it binds
    CHECK(In(Fold(ReadFile(L + "29/lesson.md")), "An image's *mip levels* are its full picture, level 0, and its halvings, "
                                                 "each half the width and height of the one before"));
    CHECK(Says("(Lesson 29: level 0 is the image at full size, and each level after it half the width and height of the one before;"));
    CHECK(In(StLib, "ii.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;") && In(StLib, "ii.mipLevels = 1;\n    ii.arrayLayers = 6;"));
    CHECK(In(StLib, "ii.format = VK_FORMAT_R8G8B8A8_UNORM;\n    ii.extent = {tex.width, tex.height, 1};\n    ii.mipLevels = 1;"));
}

TRACE(byhand_step7_checks)
{
    CHECK(Terminal(25, 29) && Terminal(30, 34) && Terminal(45, 48) && Terminal(36, 44));
    CHECK(In(MakeLines(27, 27), "(182, 112)  (198, 119, 87)") && In(MakeLines(28, 28), "(128,  70)  (139, 105, 108)") &&
          In(MakeLines(29, 29), "(176, 146)  (161, 93, 69)"));
    // the signed table: face N +57 at the first pixel, N both +49 at the top, R diff +83 at the third
    const std::vector<double> s1 = Nums(MakeLines(32, 32)), s2 = Nums(MakeLines(33, 33)), s3 = Nums(MakeLines(34, 34));
    CHECK(s1.size() == 9 && s2.size() == 9 && s3.size() == 9);
    if (s1.size() == 9 && s2.size() == 9 && s3.size() == 9) {
        CHECK(s1[2] == 57 && s2[3] == 49 && s3[4] == 83);
        // every wrong model is 15 or more off at one pixel at least, and "no cos" is the one at 15
        double least = 1e9;
        for (int m = 2; m < 9; ++m) least = std::min(least, std::max({std::fabs(s1[m]), std::fabs(s2[m]), std::fabs(s3[m])}));
        CHECK(least == 15 && std::fabs(s1[5]) == 15);
        // "no cos" within the 8 only at the third pixel
        CHECK(std::fabs(s1[5]) > 8 && std::fabs(s2[5]) > 8 && std::fabs(s3[5]) <= 8);
    }
    CHECK(Says("At (182, 112) N leans right, at the warm face, and the face along N alone is 57 too bright."));
    CHECK(Says("so \"N both\", the face along N and N for the mirror, is 49 too bright."));
    CHECK(Says("so the diffuse from the face R points at is 83 too bright."));
    CHECK(Says("Every wrong model is 15 or more off at one pixel at least."));
    CHECK(Says("\"no cos\" passes three of five: of the three pixels it is within the 8 only at the third"));
    CHECK(In(MakeLines(41, 41), "not cosine-weighted  3 of 5 passing"));
    CHECK(In(MakeLines(38, 40), "the face along N     1 of 5 passing\n  N for both           1 of 5 passing\n  R for the diffuse    1 of 5 passing"));
    CHECK(In(Measure, "SHORT_N = PRE + '    vec3 arriving = texture(u_env, N).rgb;\\n' + END"));
    // what the three pixels face
    CHECK(In(MakeLines(46, 46), "(182, 112)  F 0.11   N (+0.76, +0.40, +0.51)   R (+0.84, +0.07, -0.53)"));
    CHECK(In(MakeLines(47, 47), "(128,  70)  F 0.14   N (+0.00, +0.95, +0.29)   R (+0.00, +0.63, -0.78)"));
    CHECK(In(MakeLines(48, 48), "(176, 146)  F 0.06   N (+0.65, -0.00, +0.76)   R (+0.91, -0.40, -0.08)"));
    CHECK(Says("each drawn as a colour and read back in 8 bits:"));
    // the spec: three pixels within 8, reflect and an explicit-level sample; SPIR-V as Lesson 17 has it
    CHECK(Count(Spec, " tol 8\n") == 3 && In(Spec, "requires GLSL.Reflect") && In(Spec, "requires OpImageSampleExplicitLod"));
    CHECK(In(StepOf("17", 2), "SPIR-V") && In(StepOf("17", 2), "the binary form a shader is compiled to for Vulkan"));
    CHECK(Says("the compiled shader (the SPIR-V of Lesson 17: the instructions a shader is compiled to)"));
    CHECK(!In(Page, "the SPIR-V for") && Count(Page, "SPIR-V") == 1);
}

TRACE(byhand_step8_task)
{
    CHECK(In(Fold(ReadFile(L + "38/lesson.md")), "const float kLight"));
    CHECK(Says("`kEnvironment` plays the part of Lesson 38's `kLight`"));
    CHECK(In(Spec, "cubemap env_px.png,env_nx.png,env_py.png,env_ny.png,env_pz.png,env_nz.png"));
    CHECK(In(StMain, "\"  --cubemap <six files>  comma-separated +X,-X,+Y,-Y,+Z,-Z faces,\\n\""));
    CHECK(In(Spec, "render size 256 256 time 0.0 geometry sphere"));
    // the checks are listed once, in Step 7
    CHECK(Says("The checks are Step 7's; two test scenes, each a spec of its own, follow in Step 11."));
    CHECK(!In(StepOf("40", 8), "within 8"));
    CHECK(!In(StepOf("40", 8), "`reflect` and a `textureLod`"));
}

TRACE(byhand_step9_model)
{
    // with i and j both 0: u = 0.5 / 16, above 0, and d of length 1, on the hemisphere round N
    const V3 N = Unit({0.3, 0.8, 0.5});
    const V3 T = Unit(Cross({0, 1, 0}, N)), B = Cross(N, T);
    for (int i = 0; i < 16; ++i)
        for (int j = 0; j < 16; ++j) {
            const double u = (i + 0.5) / 16, phi = 2 * kPi * (j + 0.5) / 16, r = std::sqrt(u);
            const V3 d = T * (r * std::cos(phi)) + B * (r * std::sin(phi)) + N * std::sqrt(1 - u);
            CHECK(Near(Len(d), 1.0, 1e-12) && Dot(d, N) > 0);
        }
    CHECK(Near(Len(B), 1.0, 1e-12));   // B, N crossed with the unit T, is unit length already
    CHECK(In(StepOf("38", 9), "a cosine that can go below 0, such as `N · V` with a blended normal, needs it"));
    CHECK(Says("Lesson 38, Step 9 said which cosine needs the guard: one that can go below 0, as `N · V` can with a blended normal."));
    // each said once, later places point back (rule 1): -V in Step 5, "right" and level 0 in Step 9's bullets
    CHECK(Says("the eye's ray arrives as −V, and where it goes after the bounce is R, the mirror's direction."));
    CHECK(Count(Flat, "arrives as −V") == 1);
    CHECK(Says("- **R from −V**, the eye's ray (Step 5). With V in its place the mirror looks the opposite way."));
    CHECK(Says("but when N is straight up or straight down the cross product is zero; then \"right\" is taken instead."));
    CHECK(Count(Flat, "\"right\"") == 1 && In(Answer, ": vec3(1.0, 0.0, 0.0), N));"));
    CHECK(Says("- **Read at level 0.**") && Says("`shadertool`'s cube map has only level 0, so here `texture` draws the same picture;"));
    CHECK(Count(Flat, "only level 0") == 1);
    CHECK(Count(Flat, "(Step 9, \"Read at level 0\")") == 2);
    CHECK(Says("which draws the same here (Step 9, \"Read at level 0\").") &&
          Says("**`texture` in place of `textureLod`** for the gathering: the same picture (Step 9, \"Read at level 0\"); only the "
               "`textureLod` check fails, 4 of 5."));
    // the hint and the note give the answer's order, which is not the block's
    CHECK(Says("Write it in this order: N and V, R, F, then T and B, then the two loops") &&
          Says("One line for each row of Step 9's formula, in this order: the directions, the mirror and its F, the disc's frame,"));
    CHECK(!In(Page, "Step 9's order") && !In(Page, "in its order"));
    {
        const std::string m = Answer.substr(Answer.find("void main()"));
        const size_t n = m.find("vec3 N ="), r = m.find("vec3 R ="), f = m.find("float F ="), t = m.find("vec3 T ="), loop = m.find("for (int i");
        CHECK(n < r && r < f && f < t && t < loop);
    }
    CHECK(Says("Step 3 measured it as wrong, and Step 7's \"face N\" is how wrong on the sphere."));
}

TRACE(byhand_step10_questions)
{
    // Q1
    const V3 V{0, 0, 1}, N{0, 0.6, 0.8};
    const V3 R = Reflect(V * -1.0, N);
    CHECK(Near(R.y, 0.96, 1e-12) && Near(R.z, 0.28, 1e-12) && Near(Dot(N, V * -1.0), -0.8, 1e-12));
    const V3 W = Reflect(V, N);
    CHECK(Near(W.y, -0.96, 1e-12) && Near(W.z, -0.28, 1e-12));
    CHECK(In(Questions, "R = [0.   0.96 0.28]"));
    CHECK(In(Section("reflect(V, N)"), "(176, 146): (138, 77, 62)") && 161 - 138 == 23);
    CHECK(Says("that mistake leaves the third pixel 23 too dark, (138, 77, 62)."));
    // Q2
    CHECK(Near(std::pow(0.9, 5), 0.5905, 0.00005) && Near(0.96 * std::pow(0.9, 5), 0.5669, 0.00005) && Near(Schlick(0.1), 0.607, 0.0005));
    CHECK(Near(std::pow(0.9, 5), 0.590, 0.0005) && Near(0.04 + std::pow(0.9, 5), 0.630, 0.0005));
    CHECK(In(Questions, "F = 0.6069") && In(Questions, "F0 plus the whole power 0.63049"));
    // Q3
    CHECK(Near(Deg(std::asin(std::sqrt(0.25))), 30.0, 1e-9));
    CHECK(Near(Deg(std::atan(0.25 / std::sqrt(0.75))), 16.1, 0.05) && Near(Deg(std::acos(0.75)), 41.4, 0.05));
    CHECK(In(Section("r = u"), "(182, 112): (207, 121, 84)") && 207 - 198 == 9);
    CHECK(Says("every ring crowds towards N, and the first pixel is 9 too bright in red, (207, 121, 84)."));
    CHECK(Says("`acos 0.75 = 41.4` degrees: too few near N, Step 7's \"no cos\"."));
    // Q4
    const V3 c = Cross({0, 1, 0}, N);
    CHECK(Near(Len(c), 0.8, 1e-12) && Near(c.x, 0.8, 1e-12) && Len(Cross({0, 1, 0}, {0, 1, 0})) == 0);
    CHECK(Says("no direction at all, the case Step 9's \"T and B\" provides for."));
    CHECK(Says("- **T and B.**"));
    // Q1's hint points to Step 5 for I
    CHECK(Says("Which direction does Step 5 give `reflect` as I? Then `N · I` first."));
    // Q5
    CHECK(Near((1 + 0.607) * 0.5 * 255, 204.9, 0.05) && Near(((1 - 0.607) + 0.607) * 0.5 * 255, 127.5, 1e-9));
    CHECK(In(Questions, "x 255 = 204.88"));
    // each answer within its tolerance
    CHECK(Says("@question 0.96 0.01") && Says("@question 0.607 0.005") && Says("@question 30 0.5") &&
          Says("@question 0.8 0.005") && Says("@question 204.9 1"));
}

TRACE(byhand_step11_scenes)
{
    // the low-poly sphere: 6 rings by 12 sectors, the blend up to 6.5 per cent short (Lesson 09, Step 4)
    CHECK(In(StepOf("09", 4), "made of 6 rings stacked from pole to pole and 12 sectors") &&
          In(StepOf("09", 4), "halfway along one the blend is cos 20.7 = 0.935 long"));
    CHECK(Near(1 - std::cos(20.7 * kPi / 180), 0.065, 0.0005));
    CHECK(In(SpecLow, "pixel 81 159 rgb 61 45 43 tol 8") && In(SpecLow, "geometry sphere-low"));
    CHECK(In(Section("N not normalised"), "low pixel (95, 92, 109)") && std::max({95 - 61, 92 - 45, 109 - 43}) == 66);
    CHECK(Says("Without the `normalize`, the pixel is 66 off."));
    // the spot: the disc, 7 degrees; the first ring's middle 10.2 degrees out; 0.0361, 9.2 levels; the check 0.0200, 5.1
    CHECK(In(ReadFile(L + "40/turn/spot/make_spot.py"), "disc = cosang > math.cos(math.radians(7))"));
    CHECK(Says("a white disc, the texels less than 7 degrees from +Z (`shader-specs/spot7deg_*.png`)"));
    CHECK(Near(Deg(std::asin(std::sqrt(0.5 / 16))), 10.2, 0.05));
    CHECK(Says("with each ring taken at its middle the nearest directions are 10.2 degrees from N."));
    CHECK(In(Section("no + 0.5 on the rings"), "spot mean 0.0361") && In(Section("the answer"), "spot mean 0.0057"));
    CHECK(Near(0.0361 * 255, 9.2, 0.05) && Near((0.0361 - 0.0057) * 255, 7.8, 0.05));   // the spec's why says 7.8 above
    CHECK(In(SpecSpot, "region 121 144 133 156 mean 0.0 0.0200") && Near(0.0200 * 255, 5.1, 1e-9));
    CHECK(In(SpecSpot, "title Facing the spot, (121, 144) to (133, 156), the gathering misses it: mean at most 0.0200, about 5 levels\n"));
    CHECK(In(SpecSpot, "and the patch's mean is 0.0361, 7.8 levels above the answer's"));
    CHECK(Says("and the patch's mean is 0.0361, about 9.2 levels; the check allows 0.0200, about 5."));
    CHECK(In(Pictures, "40-spot.png brightest channel 25 "));
    CHECK(Says("(its brightest channel is 25 of 255)"));
    CHECK(In(ReadFile(L + "40/turn/spot/pictures.py"), "im.point(lambda v: min(255, v * 8))"));
}

TRACE(byhand_step11_mistakes)
{
    CHECK(Counts("the answer", 5, 1, 1));
    CHECK(Counts("the face along N", 2, 0, 0) && Counts("the face along R", 2, 0, 1));
    CHECK(Says("**the face along N** for the diffuse: 2 of 5, 0 of 1, 0 of 1; Step 7's \"face N\". **The face along R**: "
               "2 of 5, 0 of 1, 1 of 1; Step 7's \"R diff\"."));
    // the same pixels as Step 7's models: face N +57 at the first, R diff +83 at the third
    CHECK(In(Section("the face along N"), "(182, 112): (255, 131, 74)") && 255 - 198 == 57);
    CHECK(In(Section("the face along R"), "(176, 146): (244, 116, 64)") && 244 - 161 == 83);
    CHECK(Counts("N for the mirror too", 3, 0, 0) && In(Section("N for the mirror too"), "(128, 70): (156, 126, 135)"));
    CHECK(std::max({156 - 139, 126 - 105, 135 - 108}) == 27);
    CHECK(Says("**N for the mirror too**: 3 of 5, 0 of 1, 0 of 1, the top (156, 126, 135), 27 too bright."));
    CHECK(Counts("gathered round R", 3, 1, 1) && In(Section("gathered round R"), "(176, 146): (167, 89, 58)") && 69 - 58 == 11);
    CHECK(Says("**Gathered round R** instead of N: 3 of 5, 1 of 1, 1 of 1, the third pixel (167, 89, 58), its blue 11 too dark."));
    CHECK(Counts("spread evenly over the hemisphere", 3, 1, 1) && In(Section("spread evenly over the hemisphere"), "(182, 112): (183, 114, 86)"));
    CHECK(198 - 183 == 15);
    CHECK(Counts("r = u", 4, 1, 0) && Counts("height 1 - u, not lifted", 4, 1, 1));
    CHECK(In(Section("height 1 - u, not lifted"), "(182, 112): (188, 116, 86)"));
    CHECK(Says("**Height `1 − u`**, not lifted onto the hemisphere: 4 of 5, (188, 116, 86) at the first pixel."));
    CHECK(Counts("the slices half way round", 3, 1, 1));
    CHECK(Counts("divided by kRings only", 2, 0, 0) && In(Section("divided by kRings only"), "(182, 112): (255, 255, 255), (128, 70): (255, 255, 255), (176, 146): (255, 255, 255)"));
    CHECK(Counts("divided by pi too", 2, 0, 1) && In(Section("divided by pi too"), "(182, 112): (99, 66, 46)"));
    CHECK(Counts("the whole diffuse, no 1 - F", 2, 0, 1) && In(Section("the whole diffuse, no 1 - F"), "(128, 70): (158, 116, 119)"));
    CHECK(158 - 139 == 19);
    CHECK(Counts("the mirror times F0", 2, 0, 1) && In(Section("the mirror times F0"), "(182, 112): (163, 92, 69)") && 198 - 163 == 35);
    CHECK(Counts("the cosine for 1 - cosine", 3, 1, 1));
    CHECK(Counts("reflect(V, N)", 3, 0, 1) && In(Section("reflect(V, N)"), "failing: ['The diffuse gathers the whole hemisphere', 'The diffuse looks round N, the mirror along R']"));
    CHECK(Counts("reflect(N, -V)", 4, 0, 1) && In(Section("reflect(N, -V)"), "failing: ['The top mirrors what R points at']"));
    CHECK(In(Section("reflect(N, -V)"), "(128, 70): (156, 126, 135)"));
    CHECK(Says("**`reflect(N, -V)`**, the two swapped: 4 of 5, only the top fails, with the same colour there as N for the mirror."));
    CHECK(Counts("V the wrong way round", 2, 0, 1));
    CHECK(Counts("the mirror times the albedo", 2, 0, 1) && In(Section("the mirror times the albedo"), "(182, 112): (171, 90, 65)"));
    CHECK(Counts("no + 0.5 on the rings", 5, 1, 0) && In(Section("no + 0.5 on the rings"), "most off anywhere 6,"));
    CHECK(In(Section("correct: the frame from +Z"), "most off anywhere 6,") && In(Section("correct: the frame from +X"), "most off anywhere 7,") &&
          In(Section("correct: the slices from 0"), "most off anywhere 7,"));
    CHECK(Counts("N not normalised", 5, 0, 1) && In(Section("N not normalised"), "most off anywhere 5,"));
    CHECK(In(StepOf("09", 4), "the blend is never shorter than 0.9988") && Near(1 - 0.9988, 0.0012, 1e-12));
    CHECK(Counts("texture in place of textureLod", 4, 1, 1) && In(Section("texture in place of textureLod"), "most off anywhere 0,"));
    // the correct ones pass all seven; the rounded ones' spot mean at most 0.0071
    for (const char* g : {"correct: textureLod for the mirror too", "correct: the frame from +Z", "correct: the frame from +X",
                          "correct: the slices from 0", "another GPU: the store rounds down", "another GPU: the store rounds up"})
        CHECK(Counts(g, 5, 1, 1));
    CHECK(In(Section("another GPU: the store rounds down"), "spot mean 0.0041") && In(Section("another GPU: the store rounds up"), "spot mean 0.0071"));
    CHECK(Says("and the answer with its colour stored rounded down or up (the spot's mean then at most 0.0071)."));
    // the moved answer: the three pixels within 3, the low-poly pixel within 1, the spot's mean at most 0.0060
    const std::regex shift("shifted \\(([^)]*)\\): main 5 of 5 passing\\.; low 1 of 1 passing\\.; spot 1 of 1 passing\\.; "
                           "pixels off \\[([0-9]+), ([0-9]+), ([0-9]+)\\], low pixel off ([0-9]+), spot mean ([0-9.]+): passes");
    int moved = 0, pix = 0, low = 0;
    double mean = 0;
    for (std::sregex_iterator i(Variants.begin(), Variants.end(), shift), e; i != e; ++i, ++moved) {
        pix = std::max({pix, std::stoi((*i)[2]), std::stoi((*i)[3]), std::stoi((*i)[4])});
        low = std::max(low, std::stoi((*i)[5]));
        mean = std::max(mean, std::stod((*i)[6]));
    }
    CHECK(moved == 6 && pix == 3 && low == 1 && mean == 0.0060);
    CHECK(In(ReadFile(L + "40/turn/variants.py"), "SHIFTS = [(0.25, 0.25), (-0.25, 0.25), (0.25, -0.25), (-0.25, -0.25), (0.0625, 0.0625), (-0.0625, -0.0625)]"));
    // the move: each of v_normal and v_world plus dFdxFine times dx plus dFdyFine times dy, the only use of each in main
    const std::string vpy = ReadFile(L + "40/turn/variants.py");
    CHECK(In(vpy, "for n in ('v_normal', 'v_world'):") &&
          In(vpy, "body = re.sub(r'\\b' + n + r'\\b', f'({n} + dFdxFine({n}) * {dx} + dFdyFine({n}) * {dy})', body)") &&
          In(vpy, "res, a, p, lp, m = run(shifted(REF, dx, dy), f'answer shifted {dx} {dy}')"));
    CHECK(Count(Answer.substr(Answer.find("void main()")), "v_normal") == 1 && Count(Answer.substr(Answer.find("void main()")), "v_world") == 1);
    CHECK(Says("So does the answer with its sample [[moved]] by a quarter or a sixteenth of a pixel, as another GPU might "
               "place it, each input read, to first order, as itself plus its change per pixel, `dFdxFine` and `dFdyFine`, times "
               "the offset: the "
               "three pixels within 3 of the specs' colours, the low-poly pixel within 1, and the spot's mean at most 0.0060."));
    // the specs' headers say the same, with the variants' bounds: within 2 levels and at most 0.0071 for the others
    CHECK(In(Fold(SpecLow), "a correct shader built round another frame, with its slices started at # 0 or with its colour stored rounded "
                            "either way stays within 2 levels of the colour below, and with its sample moved # a quarter or a sixteenth of a pixel "
                            "(dFdxFine and dFdyFine times the offset, to first order), within 1."));
    CHECK(In(Section("correct: the slices from 0"), "low pixel (59, 44, 43)") && In(Section("correct: the frame from +Z"), "low pixel (60, 45, 43)") &&
          In(Section("correct: the frame from +X"), "low pixel (60, 45, 43)") && In(Section("another GPU: the store rounds down"), "low pixel (60, 44, 43)") &&
          In(Section("another GPU: the store rounds up"), "low pixel (61, 45, 44)"));
    CHECK(In(SpecSpot, "and a correct shader built round another frame, with its slices started at 0 or with its colour stored rounded "
                       "either way stays at most 0.0071, and with its sample moved a quarter or a sixteenth of a pixel, at most 0.0060."));
    CHECK(In(Section("correct: the frame from +Z"), "spot mean 0.0061") && In(Section("correct: the frame from +X"), "spot mean 0.0057") &&
          In(Section("correct: the slices from 0"), "spot mean 0.0058"));
    // the variants keep the loop: a mistake that no longer reads it still has its textureLod
    CHECK(In(Section("the face along N"), "failing: ['The diffuse gathers the whole hemisphere', 'The top mirrors what R points at', 'The diffuse looks round N, the mirror along R']"));
    CHECK(Says("so a mistake that no longer uses the loop still has its `textureLod`"));
}

TRACE(byhand_step12_run)
{
    // @tests rows: the spec's titles and colours
    CHECK(In(Spec, "pixel 182 112 rgb 198 119 87 tol 8\ntitle The diffuse gathers the whole hemisphere"));
    CHECK(In(Spec, "pixel 128 70 rgb 139 105 108 tol 8\ntitle The top mirrors what R points at"));
    CHECK(In(Spec, "pixel 176 146 rgb 161 93 69 tol 8\ntitle The diffuse looks round N, the mirror along R"));
    CHECK(In(Spec, "requires GLSL.Reflect\ntitle The mirror uses reflect"));
    CHECK(In(Spec, "requires OpImageSampleExplicitLod\ntitle The gathering reads a chosen level"));
    CHECK(In(Page, "The diffuse gathers the whole hemisphere | pixel (182, 112): 198 119 87\n"));
    CHECK(In(Page, "The top mirrors what R points at | pixel (128, 70): 139 105 108\n"));
    CHECK(In(Page, "The diffuse looks round N, the mirror along R | pixel (176, 146): 161 93 69\n"));
    // the three commands, as typed: 5 of 5, 1 of 1, 1 of 1, exit 0
    CHECK(In(Commands, "  5 of 5 passing\n  exit code 0\n> shadertool.bat --file yours.frag --check shader-specs/lesson40-low.spec"));
    CHECK(In(Commands, "  Lesson 40 · Image-based lighting, on the low-poly sphere\n"));
    CHECK(In(Commands, "  Lesson 40 · Image-based lighting, in a spot of light\n"));
    CHECK(Count(Commands, "  1 of 1 passing\n  exit code 0\n") == 2);
    // other lessons
    const std::string l39 = Fold(ReadFile(L + "39/lesson.md"));
    CHECK(In(StepOf("39", 5), "\"if applied to image-based lighting, the results at glancing angles will be much too dark\""));
    CHECK(In(StepOf("39", 5), "k = a / 2, Karis's form before he remaps the roughness"));
    CHECK(In(ReadFile(L + "46/lesson.md"), "title: Gamma and colour spaces"));
    CHECK(In(Fold(ReadFile(L + "120/lesson.md")), "`sky.rmiss`, **miss 0**: the colour of the sky in the ray's direction"));
    // the warm-up: fixit 39a's colleague gives GGX the roughness itself
    CHECK(In(ReadFile(FRGP_REPO "/reference/fixits/39a/page.md"), "a = kRoughness"));
    CHECK(Says("say which number GGX's distribution is written in, the roughness or its square."));
    CHECK(In(Page, "\n@fixit 39a\n"));
}
