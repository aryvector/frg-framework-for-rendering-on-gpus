// Lesson 34's checks for maintainer/tools/traces.py 34. A shader lesson: its code blocks are GLSL, two formulas and shell
// commands, which renders/variants.py lists in NOT_CODE (the simulation, commands.py, measure34.py and turn/variants.py
// run them). What this file checks:
//   byhand_blocks_are_the_files: Step 12's declarations and answer are, character for character, the answer
//     shaders/step-12.frag, split at its kSteps line; the Step 13 commands are the ones commands.py typed.
//   the other byhand_ traces: every number the page works out, from the page's own formulas; every measured number it
//     quotes, found in the run that measured it (make.out, commands.out, turn/variants.out, turn/levels.out,
//     turn/extra.out, turn/questions.out, the three specs); every claim about shadertool, found in its source; and every
//     claim about another lesson, found in it.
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

const std::string Page = ReadFile(L + "34/lesson.md");
const std::string Flat = Fold(Page);
bool Says(const std::string& sentence) { return In(Flat, Fold(sentence)); }
const std::string Make = ReadFile(L + "34/renders/make.out");
const std::string Commands = ReadFile(L + "34/renders/commands.out");
const std::string Variants = ReadFile(L + "34/turn/variants.out");
const std::string Levels = ReadFile(L + "34/turn/levels.out");
const std::string Extra = ReadFile(L + "34/turn/extra.out");
const std::string Questions = ReadFile(L + "34/turn/questions.out");
const std::string Spec = ReadFile(C + "shader-specs/lesson34.spec");
const std::string Plane = ReadFile(C + "shader-specs/lesson34-plane.spec");
const std::string Nomips = ReadFile(C + "shader-specs/lesson34-nomips.spec");
const std::string Answer = ReadFile(L + "34/shaders/step-12.frag");
const std::string Head = ReadFile(L + "34/renders/head.glsl");
const std::string Frame = ReadFile(L + "34/renders/frame.glsl");
const std::string Measure = ReadFile(L + "34/renders/measure34.py");
const std::string Fig = ReadFile(L + "34/diagrams.py");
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

// The text of one step of another lesson's page, from its heading to the next, folded.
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
// This page's own step, folded.
std::string Own(int step) { return StepOf("34", step); }

std::string Pad(std::string s, size_t n) { while (s.size() < n) s += ' '; return s; }
// One section of turn/variants.out: its first line ("name   lesson34.spec N of 10 passing. ...") and the lines under it.
std::string Section(const std::string& name)
{
    size_t at = Variants.find("\n" + Pad(name, 34) + " ");
    if (at == std::string::npos) return "";
    size_t end = at + 1;
    for (;;) {
        size_t nl = Variants.find('\n', end);
        if (nl == std::string::npos) { end = Variants.size(); break; }
        if (nl + 1 < Variants.size() && Variants[nl + 1] != ' ') { end = nl; break; }
        end = nl + 1;
    }
    return Variants.substr(at + 1, end - at - 1);
}
bool Counts(const std::string& name, int cube, int plane, int one)
{
    const std::string s = Lines(Section(name), 1, 1);
    return In(s, "lesson34.spec " + std::to_string(cube) + " of 10 passing.") &&
           In(s, "lesson34-plane.spec " + std::to_string(plane) + " of 2 passing.") &&
           In(s, "lesson34-nomips.spec " + std::to_string(one) + " of 1 passing.");
}
// One line of turn/levels.out: the case's name and the spec, as levels.py pads them.
std::string LevelLine(const std::string& name, const std::string& spec)
{
    const std::string head = Pad(name, 38) + " " + Pad(spec, 21) + " ";
    std::istringstream s(Levels);
    std::string line;
    while (std::getline(s, line))
        if (line.rfind(head, 0) == 0) return line;
    return "";
}
// The make.out row of the table against the 512-step march: the name, then front, side and top.
std::string Row(const std::string& name)
{
    std::istringstream s(Make);
    std::string line;
    while (std::getline(s, line))
        if (line.rfind("  " + Pad(name, 17), 0) == 0) return Fold(line);
    return "";
}
bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
struct V3 { double x, y, z; };
double Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 Cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
bool Same(V3 a, V3 b) { return Near(a.x, b.x, 1e-12) && Near(a.y, b.y, 1e-12) && Near(a.z, b.z, 1e-12); }
// mat3(T, B, N) * v: T, B and N are its columns
V3 Mat(V3 t, V3 b, V3 n, V3 v) { return {t.x * v.x + b.x * v.y + n.x * v.z, t.y * v.x + b.y * v.y + n.y * v.z, t.z * v.x + b.z * v.y + n.z * v.z}; }
// Step 10's march, on a row of texels each 0 or 1: the brick ends `edge` texels along, the mortar `gap` texels after it
struct Stop { int i; double height, off; };
Stop March(int steps, double along, double edge, double gap, bool ge = true)
{
    for (int i = 0; i <= steps; ++i) {
        double h = 1.0 - double(i) / steps, off = along * h;
        double tex = (off >= edge && off < edge + gap) ? 0.0 : 1.0;
        if (ge ? tex >= h : tex > h) return {i, h, off};
    }
    return {-1, 0, 0};
}
} // namespace

TRACE(byhand_blocks_are_the_files)
{
    const size_t cut = Answer.find("const int kSteps");
    CHECK(cut != std::string::npos);
    CHECK(HasBlock(Answer.substr(0, cut)));                      // Step 12: the declarations, Shade and kScale
    CHECK(HasBlock(Answer.substr(cut)));                         // Step 12's answer: kSteps and main, to the end
    CHECK(Trim(Head) == Trim(Answer.substr(0, cut)));            // the declarations every measurement compiled
    CHECK(In(Measure, "HEAD = (HERE / 'head.glsl').read_text()"));
    CHECK(PageBlocks().size() == 6);   // the two formulas, those two, and Step 13's two command blocks
    CHECK(HasBlock("shadertool.bat --file yours.frag --check shader-specs/lesson34.spec --verbose\n"));
    CHECK(HasBlock("shadertool.bat --file yours.frag --check shader-specs/lesson34-plane.spec --verbose\n"
                   "shadertool.bat --file yours.frag --check shader-specs/lesson34-nomips.spec --verbose\n"));
    // each command line appears once on the page (Steps 9 and 12 point to Step 13's), and commands.py typed them all
    CHECK(Count(Page, "\nshadertool.bat ") == 3);
    CHECK(Says("Run the three specs with Step 13's commands."));
    CHECK(In(Commands, "== the page's shadertool.bat lines: 3,"));
    CHECK(In(ReadFile(L + "34/renders/commands.py"), "if l.startswith('shadertool.bat ')"));
    CHECK(In(ReadFile(L + "34/renders/commands.py"), "(H.parent / 'shaders' / 'step-12.frag').read_text()"));
    // the simulation ran the answer: 10 of 10
    CHECK(In(ReadFile(L + "34/sim/summary.json"), "\"passing\": 10"));
    CHECK(In(ReadFile(L + "34/sim/final.txt"), "10 of 10 passing."));
    // the frame measure34.py draws is the answer's frame, line for line
    std::istringstream fr(Frame);
    int n = 0;
    for (std::string line; std::getline(fr, line);)
        if (!line.empty()) { ++n; CHECK(In(Answer, line + "\n")); }
    CHECK(n == 9);
    // the march measure34.py draws is the answer's, without the comments
    for (const char* line : {"vec3 V = normalize(pc.u_camera.xyz - v_world);",
                             "vec3 Vt = vec3(dot(V, T), dot(V, B), dot(V, N));", "vec2 gx = dFdx(v_uv), gy = dFdy(v_uv);",
                             "float seen = 0.0;", "out_color = Shade(seen);"}) {
        CHECK(In(Measure, line) && In(Answer, line));
    }
    // (measure34.py's march is a Python template: the step count and the sign are filled in, so only the fixed parts
    // are compared; this file's literals hold no braces, which traces.py would read as the trace's own)
    CHECK(In(Measure, "    for (int i = 0; i <= ") && In(Answer, "    for (int i = 0; i <= kSteps; ++i)"));
    CHECK(In(Measure, "float height = 1.0 - float(i) / float(") &&
          In(Answer, "float height = 1.0 - float(i) / float(kSteps);"));
    CHECK(In(Measure, "seen = textureGrad(u_tex, v_uv ") && In(Measure, " along * height, gx, gy).r;") &&
          In(Answer, "seen = textureGrad(u_tex, v_uv + along * height, gx, gy).r;"));
    CHECK(In(Measure, "if (seen >= height) break;") && In(Answer, "if (seen >= height)"));
    CHECK(In(Measure, "def march(steps, along='Vt.xy / max(Vt.z, 0.05) * kScale'") &&
          In(Answer, "vec2 along = Vt.xy / max(Vt.z, 0.05) * kScale;"));
}

TRACE(byhand_step1_outline)
{
    CHECK(Terminal(82, 83));
    CHECK(In(MakeLines(82, 82), "without relief 24844 ; with the 512-step march 24844"));
    CHECK(In(MakeLines(83, 83), "the same pixels: yes"));
    CHECK(Says("The same pixels: the outline, where the cube meets the black, has not [[moved]]."));
    // the two pictures are the renders measure34.py kept: no relief, and the 512-step march
    CHECK(In(Page, "@image 34-none.png,34-march512.png "));
    CHECK(In(Measure, "keep(path, '34-march512.png')") && In(Measure, "'none': 'none', 'one step': 'one-step'"));
    CHECK(Says("with relief worked out the way this lesson ends up doing it (Step 7's march, in 512 steps)"));
    // the machine, and the file
    CHECK(Says("Each measurement on this page was made with `shadertool` on the course's software GPU, Mesa's lavapipe on "
               "Windows 11, `llvmpipe (LLVM 21.1.7, 256 bits)` (Lesson 02, Step 5). The outputs it shows are in "
               "`lessons/renders/34/make.out`."));
    CHECK(In(StepOf("02", 5), "lavapipe"));
    CHECK(Count(Page, "@terminal ") == Count(Page, "@terminal renders/make.out "));
    CHECK(ReadFile(C + "lessons/renders/34/make.out") == Make);   // the shipped copy is the same run
    // Windows only: no Linux command or word left on the page
    CHECK(!In(Page, "Linux") && !std::regex_search(Page, std::regex("\\.sh\\b")) && !In(Page, "./shadertool"));
}

TRACE(byhand_step1_measurements)
{
    CHECK(Says("Six of the maintainer's scripts (not in your copy) made the numbers on this page: `measure34.py`, whose "
               "output is `make.out`; `turn/extra.py`, the numbers `make.out` does not hold; `turn/questions.py`, which "
               "works Step 11's answers; `turn/variants.py`, behind the mistakes in Step 12's answer; `turn/levels.py`, "
               "which [[moves]] the texture level (Step 9); and `commands.py`, which types Step 13's commands as printed, "
               "whose output is `commands.out`."));
    CHECK(Says("Each script that runs `shadertool` records that every run had the validation layer (Lesson 10, Step 5: "
               "the layer that checks every call against Vulkan's rules)."));
    CHECK(Says("A render with `--strict` exits with an error on any validation error; a run with `--check` counts a "
               "validation error as one more failing check, so its total would not read \"of 10\", \"of 2\" or "
               "\"of 1\"."));
    CHECK(Says("Every render exited without an error, every total reads \"of 10\", \"of 2\" or \"of 1\", and Step 13's "
               "commands reported no validation error."));
    // shadertool's source: --strict counts errors only; --check adds a failing check for them
    CHECK(In(StMain, "\"  --strict               exit non-zero if any validation error occurred\\n\""));
    CHECK(In(StMain, "bad.actual = std::to_string(g_validation_errors) + \" validation error(s) during the render\";") &&
          In(StMain, "outcomes.insert(outcomes.begin(), bad);"));
    CHECK(In(StMain, "validation layers not installed; continuing without"));
    const std::string extra = ReadFile(L + "34/turn/extra.py");
    const std::string variants = ReadFile(L + "34/turn/variants.py");
    const std::string levels = ReadFile(L + "34/turn/levels.py");
    const std::string commands = ReadFile(L + "34/renders/commands.py");
    CHECK(In(Measure, "'--headless', '--strict'") && In(Measure, "if r.returncode != 0:"));
    CHECK(In(extra, "'--headless', '--strict'") && In(extra, "if r.returncode != 0: sys.exit"));
    CHECK(In(variants, "'--headless', '--strict'") && In(variants, "if r.returncode != 0: sys.exit"));
    CHECK(In(levels, "'--strict'") && In(levels, "assert rr.returncode == 0"));
    for (const std::string* s : {&Measure, &extra, &variants, &levels, &commands})
        CHECK(In(*s, "shadertool.bat") && In(*s, "'validation layers not installed' in "));
    CHECK(!In(ReadFile(L + "34/turn/questions.py"), "shadertool"));
    // each output records every run with the layer
    const std::string none = "of which it ran without the validation layer: 0";
    CHECK(std::regex_search(Make, std::regex("shadertool runs: [0-9]+, " + none)));
    CHECK(In(Make, "renders with --strict (exit non-zero on any validation error), all exit 0"));
    for (const std::string* s : {&Extra, &Variants, &Levels})
        CHECK(std::regex_search(*s, std::regex("== shadertool runs: [0-9]+, " + none)));
    CHECK(In(Commands, "  runs without the validation layer: 0; runs that reported validation errors: 0\n"));
    CHECK(In(StMain, "validation error(s) were reported"));
    // the totals: every --check total in make.out, variants.out, levels.out and commands.out is of 10, of 2 or of 1
    const std::regex passing("[0-9]+ of ([0-9]+) passing"), level(" [0-9]+ of ([0-9]+) ");
    int totals = 0;
    for (const std::string* s : {&Make, &Variants, &Commands})
        for (std::sregex_iterator i(s->begin(), s->end(), passing), e; i != e; ++i, ++totals)
            CHECK((*i)[1] == "10" || (*i)[1] == "2" || (*i)[1] == "1");
    for (std::sregex_iterator i(Levels.begin(), Levels.end(), level), e; i != e; ++i, ++totals)
        CHECK((*i)[1] == "10" || (*i)[1] == "2" || (*i)[1] == "1");
    CHECK(totals > 200);
    // the sweep's one-check spec counts a pass only as "1 of 1 passing"
    CHECK(In(Measure, "return '1 of 1 passing' in r.stdout"));
    // the layer and the GPU
    CHECK(Says("`make.out`'s sections \"the validation layer of the runs above\" and \"the GPU (shadertool --info)\" name "
               "the layer, 1.4.357, and the GPU."));
    CHECK(In(Make, "== the validation layer of the runs above\n  VK_LAYER_KHRONOS_validation 1.4.357, "
                   "VkLayer_khronos_validation.json (the Vulkan SDK's)\n"));
    CHECK(In(Make, "== the GPU (shadertool --info)\n  device              : llvmpipe (LLVM 21.1.7, 256 bits)\n"));
    CHECK(In(ReadFile("C:/VulkanSDK/1.4.357.0/Bin/VkLayer_khronos_validation.json"), "\"api_version\": \"1.4.357\""));
    CHECK(In(StepOf("10", 5), "validation layer"));
    // the 512-step march holds the clamp at 0.001
    CHECK(In(Measure, "ref, path = render(march(512, along='Vt.xy / max(Vt.z, 0.001) * kScale'), 'march512')"));
    CHECK(Says("The 512-step march that the page compares with holds Step 6's clamp at 0.001, not 0.05."));
    // the scripts are not in the learner's copy
    const std::string noship = ReadFile(L + "34/renders/.noship");
    for (const char* f : {"measure34.py", "commands.py", "frame.glsl"}) CHECK(In(noship, std::string("\n") + f + "\n"));
    CHECK(!In(noship, "head.glsl"));   // the given declarations ship, as the page prints them
}

TRACE(byhand_step2_map)
{
    CHECK(Terminal(1, 3));
    CHECK(In(MakeLines(1, 1), "== height.png: 64 x 64, values [0, 255]"));
    CHECK(In(MakeLines(2, 2), "row 8, by column: mortar 0-2, brick 3-15, mortar 16-18, brick 19-31, ..."));
    CHECK(In(MakeLines(3, 3), "column 8, by row: mortar 0-2, brick 3-15, mortar 16-18, brick 19-31, ..."));
    CHECK(15 - 3 + 1 == 13 && 18 - 16 + 1 == 3 && 31 - 19 + 1 == 13);
    CHECK(Says("Bricks of 13 by 13 texels at height 1 (255), with mortar 3 texels wide at height 0, read by `texture()` as "
               "0 to 1."));
    CHECK(ReadFile(L + "34/renders/height.png") == ReadFile(C + "shader-specs/height.png"));
    CHECK(In(Head, "const float kScale = 0.04;"));
    CHECK(Near(0.04 * 64, 2.6, 0.05));
    CHECK(Says("With `kScale` 0.04, a brick stands 0.04 of the texture high, about 2.6 texels (0.04 times 64)."));
    CHECK(In(Fig, "'brick, height 1'") && In(Fig, "'mortar'"));
}

TRACE(byhand_step3_frame)
{
    // the re-explanation of Lesson 33's frame
    CHECK(Says("Lesson 33 built, at every pixel, the three directions of tangent space: T, along the [[surface]] where "
               "the coordinate's u grows; B, along it where v grows; and N, out of it."));
    CHECK(Says("B is `cross(N, T)` times the handedness, +1 or −1, so that B points the way v grows (Lesson 33, Steps 5 "
               "and 6)."));
    CHECK(In(StepOf("33", 5), "derivative"));
    CHECK(In(StepOf("33", 6), "+1 when `cross(N, T)` points the way v grows, -1 when it points the other way"));
    CHECK(In(StepOf("33", 3), "tangent space"));
    // the camera at time 1.9635: shadertool's (3.5 sin(0.4 t), 1.2, 3.5 cos(0.4 t))
    CHECK(In(StMain, "cam[0] = r * std::sin(time * 0.4f);") && In(StMain, "cam[1] = 1.2f;") &&
          In(StMain, "cam[2] = r * std::cos(time * 0.4f);") && In(StMain, "const float r = 3.5f;"));
    CHECK(Near(3.5 * std::sin(1.9635 * 0.4), 2.47, 0.005) && Near(3.5 * std::cos(1.9635 * 0.4), 2.47, 0.005));
    CHECK(In(Spec, "render size 256 256 time 1.9635 geometry cube texture height.png"));
    CHECK(Says("The checks draw `shadertool`'s cube at time 1.9635, where the camera is at (2.47, 1.2, 2.47)"));
    CHECK(Terminal(4, 7) && Terminal(13, 22));
    CHECK(In(MakeLines(5, 7), "front (+z)   11816\n  side (+x)    11816\n  top (+y)      1212\n"));
    // the frame: one direction per face
    CHECK(In(MakeLines(14, 14), "T on the front: 1 direction to 0.1, [(1.0, 0.0, 0.0)]"));
    CHECK(In(MakeLines(15, 15), "T on the side : 1 direction to 0.1, [(0.0, 0.0, -1.0)]"));
    CHECK(In(MakeLines(16, 16), "T on the top  : 1 direction to 0.1, [(0.0, 0.0, 1.0)]"));
    CHECK(In(MakeLines(17, 19), "B on the front: 1 direction to 0.1, [(0.0, 1.0, 0.0)]\n  B on the side : 1 direction "
                                "to 0.1, [(0.0, 1.0, 0.0)]\n  B on the top  : 1 direction to 0.1, [(1.0, 0.0, 0.0)]"));
    CHECK(In(MakeLines(20, 22), "N on the front: 1 direction to 0.1, [(0.0, 0.0, 1.0)]\n  N on the side : 1 direction "
                                "to 0.1, [(1.0, 0.0, 0.0)]\n  N on the top  : 1 direction to 0.1, [(0.0, 1.0, 0.0)]"));
    // B is cross(N, T) as it stands on all three: the handedness +1
    CHECK(Same(Cross({0, 0, 1}, {1, 0, 0}), {0, 1, 0}));
    CHECK(Same(Cross({1, 0, 0}, {0, 0, -1}), {0, 1, 0}));
    CHECK(Same(Cross({0, 1, 0}, {0, 0, 1}), {1, 0, 0}));
    CHECK(Says("On all three, B is cross(N, T) as it stands: cross(+z, +x) = +y on the front, cross(+x, -z) = +y on the "
               "side, cross(+y, +z) = +x on the top. So the handedness is +1 on every face this [[view]] shows"));
}

TRACE(byhand_step4_two_ways)
{
    CHECK(Says("Lesson 33 turned the map's normal out of tangent space with `mat3(T, B, N) * tn`."));   // 33's traces read it
    CHECK(In(StepOf("17", 6), "a `mat3` is three `vec3` columns"));
    CHECK(In(StepOf("04", 5), "`dot(a, b)`"));
    CHECK(Says("Each is a dot product, the sum of the products of the two vectors' parts (Lesson 04, Step 5)"));
    CHECK(Terminal(23, 30));
    CHECK(In(MakeLines(24, 26), "Vt on the front at pixel (101, 137): (0.74, 0.36, 0.57)\n  Vt on the side  at pixel "
                                "(184, 137): (-0.81, 0.36, 0.47)\n  Vt on the top   at pixel (96, 67): (0.6, 0.8, 0.07)"));
    CHECK(In(MakeLines(28, 30), "front largest 0.00\n  side  largest 2.00\n  top   largest 1.05"));
    // on the side face: the dot products give (-V.z, V.y, V.x), the matrix (V.z, V.y, -V.x); on the front both are V
    const V3 v{0.3, 0.5, 0.81};
    const V3 t{0, 0, -1}, b{0, 1, 0}, nn{1, 0, 0};
    CHECK(Same({Dot(v, t), Dot(v, b), Dot(v, nn)}, {-v.z, v.y, v.x}));
    CHECK(Same(Mat(t, b, nn, v), {v.z, v.y, -v.x}));
    CHECK(Same(Mat({1, 0, 0}, {0, 1, 0}, {0, 0, 1}, v), v) &&
          Same({Dot(v, {1, 0, 0}), Dot(v, {0, 1, 0}), Dot(v, {0, 0, 1})}, v));
    CHECK(Says("There T, B and N are -z, +y and +x, so the dot products give (-V.z, V.y, V.x), and `mat3(T, B, N) * V` "
               "gives (V.z, V.y, -V.x)."));
    // Vt.z negative, held at 0.05: twenty times
    CHECK(1.0 / 0.05 == 20.0);
    CHECK(Says("held at 0.05 or more by Step 6, and is then twenty times Vt.xy, in the wrong direction across."));
    CHECK(In(Page, "@image 34-march32-mat3.png ") && In(Measure, "'32, mat3 * V': 'march32-mat3'"));
    CHECK(Says("the matrix is the identity, the matrix that leaves every vector as it is. The three dot products are the "
               "matrix's *transpose* times V: the same matrix with its rows and columns swapped, so that T, B and N are "
               "its rows."));
}

TRACE(byhand_step5_one)
{
    // along at the front face's middle pixel, from Vt (0.74, 0.36, 0.57)
    const double ax = 0.74 / std::max(0.57, 0.05) * 0.04, ay = 0.36 / std::max(0.57, 0.05) * 0.04;
    CHECK(Near(ax, 0.052, 0.0005) && Near(ay, 0.025, 0.0005));
    CHECK(Near(ax * 64, 3.3, 0.05) && Near(ay * 64, 1.6, 0.05) && Near(ax * 64, 3.32, 0.005));
    CHECK(Says("with Vt about (0.74, 0.36, 0.57), `along` is about (0.052, 0.025): 3.3 texels along u and 1.6 along v"));
    CHECK(Terminal(31, 35));
    CHECK(In(Row("none"), "none 41.7 4861 44.1 5014 19.6 152"));
    CHECK(In(Row("one step"), "one step 39.2 4648 40.7 4601 23.5 211"));
    CHECK(Says("One step is barely closer than no relief at all: 39.2 against 41.7 on the front face."));
    CHECK(In(Page, "@image 34-one-step.png ") && In(Measure, "'one step': 'one-step'"));
    // the step's code, as measure34.py drew it
    CHECK(In(Measure, "float h = texture(u_tex, v_uv).r;") && In(Measure, "out_color = Shade(texture(u_tex, v_uv ") &&
          In(Measure, " along * h).r);"));
}

TRACE(byhand_step6_clamp)
{
    CHECK(Terminal(8, 12));
    CHECK(In(MakeLines(9, 12), "front 0.341 to 0.702\n  side  0.341 to 0.702\n  top   0.043 to 0.094\n"
                               "  top, V not of length 1: 0.200 to 0.200"));
    CHECK(Says("On the front and side faces Vt.z is about 0.34 or more. On the top it is only about 0.04 to 0.09"));
    CHECK(In(MakeLines(8, 8), "(red / 255)") && In(Measure, "vals = [vz.getpixel(p)[0] / 255 for p in on(face)]"));
    CHECK(Near(0.5 / 255, 0.002, 0.0005));
    CHECK(!In(Flat, "0.043") && !In(Flat, "0.094") && !In(Flat, "0.341"));
    CHECK(Near(1.2 - 1.0, 0.2, 1e-12) && Near(1 / 0.043, 23, 0.5));
    // 0.043 read to 0.5 / 255 either way: 1 / Vt.z from 22 to 24, about 23
    CHECK(Near(1 / (0.043 + 0.5 / 255), 22.2, 0.1) && Near(1 / (0.043 - 0.5 / 255), 24.4, 0.1));
    CHECK(Says("from 0.2 above it, and the shift is up to about 23 times Vt.xy. Each value is read back as a colour, "
               "red / 255, so to about 0.002 either way."));
    // the clamp acts on part of the top only: below 0.05 there, never on the front and side
    CHECK(0.043 < 0.05 && 0.094 > 0.05 && 0.341 > 0.05);
    CHECK(In(Row("one, no clamp"), "one, no clamp 39.2 4648 40.7 4601 23.6 212"));
    CHECK(In(Row("32, no clamp"), "32, no clamp 2.1 9 2.0 9 4.4 8") && In(Row("32 steps"), "32 steps 2.1 9 2.0 9 4.8 8"));
    CHECK(Says("The `max(Vt.z, 0.05)` holds the division at 1 / 0.05, 20, at most."));
}

TRACE(byhand_step7_march)
{
    CHECK(Terminal(31, 32) && Terminal(36, 50));
    CHECK(In(Row("4 steps"), "4 steps 12.2 1458") && In(Row("16 steps"), "16 steps 4.0 29") &&
          In(Row("32 steps"), "32 steps 2.1 9"));
    CHECK(Says("Four steps leave 1,458 pixels of the front face more than 40 off; 16 leave 29; 32 leave 9."));
    // kSteps + 1 tests, one sample each; no relief samples once
    CHECK(Count(Answer, "textureGrad(") == 1 && In(Answer, "i <= kSteps") && 32 + 1 == 33);
    CHECK(Says("32 steps is up to 33 samples a pixel where no relief takes 1."));
    // the wrong way: worse than no relief on the front and the side
    CHECK(In(Row("32, sign -"), "32, sign - 41.9 5133 45.3 5374 14.9 69"));
    CHECK(41.9 > 41.7 && 45.3 > 44.1);
    CHECK(In(Page, "@image 34-march4.png,34-march32.png ") && In(Page, "@image 34-march32-sign.png "));
    CHECK(In(Measure, "'4 steps': 'march4', '32 steps': 'march32',") && In(Measure, "'32, sign -': 'march32-sign'"));
    // the march figure: heights 1, 0.75, 0.5, 0.25 and 0 for 4 steps
    for (int i = 0; i <= 4; ++i) CHECK(Near(1.0 - i / 4.0, 1.0 - 0.25 * i, 1e-12));
    CHECK(In(Fig, "tested at heights 1, 0.75, 0.5, 0.25 and 0, from the top down"));
    // the other rows are in the answer's list, not narrated here
    CHECK(!In(Own(7), "3,988") && !In(Own(7), "167") && Says("the answer of Step 12 lists what each does."));
}

TRACE(byhand_step8_loop)
{
    CHECK(In(StepOf("07", 4), "quad"));
    CHECK(In(StepOf("07", 6), "must run where every pixel of the triangle takes the same path"));
    CHECK(In(StepOf("07", 6), "`textureGrad` (you give the derivatives)"));
    CHECK(!In(StepOf("07", 6), "uniform control flow") && !In(StepOf("29", 8), "uniform control flow"));
    CHECK(Says("(Lesson 07, Step 6 gave the rule, without the name)"));
    CHECK(In(Fold(ReadFile(L + "29/lesson.md")), "level of detail"));
    // texture() in the loop: the five pixels and the wall exactly as the answer's
    CHECK(In(Extra, "== texture() in the loop against the answer at the five pixels the checks read: largest difference 0 ;"
                    " the wall (134, 78) to (138, 82): 0.2370 against 0.2370"));
    CHECK(Says("On the course's GPU, `texture()` inside the loop gives exactly the colour `textureGrad` gives at the five "
               "pixels and on the wall that Step 9's checks read."));
}

TRACE(byhand_step9_task)
{
    CHECK(Terminal(53, 61));
    CHECK(In(MakeLines(55, 59), "front  (119, 160)  (178, 115, 89)     178"));
    CHECK(In(MakeLines(60, 60), "32 steps against 512 at these five, in red, green and blue: largest difference 0"));
    CHECK(Count(Spec, " tol 6\n") == 5 && Count(Spec, "\npixel ") == 5);
    CHECK(In(Spec, "region 134 78 138 82 mean 0.215 0.258") && 138 - 134 == 4 && 82 - 78 == 4);
    CHECK(In(Spec, "requires OpDPdx\n") && In(Spec, "requires OpImageSampleExplicitLod\n") &&
          In(Spec, "forbids OpImageSampleImplicitLod\n"));
    CHECK(In(Spec, "region 122 62 134 74 spread 0.015 0.150") && 134 - 122 == 12 && 74 - 62 == 12);
    CHECK(Count(Spec, "\ntitle ") == 10);
    // the compiled answer: one explicit-level sample, no implicit one; texture() in the loop becomes the implicit one
    CHECK(In(Make, "  the answer             OpDPdx 3, OpDPdxFine 0, OpDPdxCoarse 0, OpImageSampleExplicitLod 1, "
                   "OpImageSampleImplicitLod 0\n"));
    CHECK(In(Make, "  texture() in the loop  OpDPdx 3, OpDPdxFine 0, OpDPdxCoarse 0, OpImageSampleExplicitLod 0, "
                   "OpImageSampleImplicitLod 1\n"));
    CHECK(Says("`make.out`'s last section counts each in the answer."));
    CHECK(In(StepOf("17", 2), "SPIR-V"));
    CHECK(In(StepOf("28", 7), "Far away, one pixel covers many texels: it is *minified*") ||
          In(StepOf("28", 7), "one pixel covers many texels: it is *minified*"));
    CHECK(In(StepOf("28", 7), "one texel covers many pixels: the texture is *magnified*"));
    // the plane: handedness -1
    CHECK(In(Plane, "render size 256 256 time 0.0 geometry plane texture height.png"));
    CHECK(In(StepOf("33", 6), "-1 at every pixel of the plane"));
    CHECK(Count(Plane, "\npixel ") == 2);
    // the top face with mips: a quarter of a level moves it up to 52, the clamp at most 21
    CHECK(In(Extra, "level moved by -0.25 against the answer, top face: 345 pixels differ by more than 6, by at most 52"));
    CHECK(In(Extra, "level moved by +0.25 against the answer, top face: 252 pixels differ by more than 6, by at most 48"));
    CHECK(In(Extra, "== no clamp against the answer, with mips: 30 pixels differ by more than 6, by at most 21"));
    CHECK(Says("by up to 52 of 255; the answer's list in Step 12 gives the clamp's own"));
    CHECK(In(Nomips, "geometry cube texture height.png nomips") && In(ReadFile(C + "shadertool/src/ShaderCheck.cpp"),
                                                                     "else if (token == \"nomips\")    { out.textureMips = false; }"));
    CHECK(Terminal(62, 81));
    CHECK(In(MakeLines(63, 63), "32 steps      cube 10 of 10 passing plane 2 of 2 passing  one level 1 of 1 passing"));
    CHECK(Terminal(86, 88));
    CHECK(In(MakeLines(87, 87), "fails at 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 18 steps; passes at every other count"));
    CHECK(In(MakeLines(88, 88), "18 0.262") && In(MakeLines(88, 88), "32 0.237"));
    CHECK(0.262 > 0.258 && 0.237 >= 0.215 && 0.237 <= 0.258);
    CHECK(Says("At 18 steps, as at 12 and fewer, the wall's mean falls outside the range: 0.262, against 0.237 with 32 "
               "steps."));
}

TRACE(byhand_step9_deeper)
{
    // the level lavapipe works out at the five pixels: magnified or nearly so
    CHECK(In(Extra, "(119, 160) -0.86, (125, 205) -0.74, (163, 76) -0.77, (205, 99) +0.05, (206, 76) -0.02"));
    // the scale factor's bounds (Lesson 29, Step 3), and what they allow against the exact length, for any two changes
    CHECK(In(StepOf("29", 3), "between the larger of the two and √2 times their sum"));
    double lo = 0, hi = -9;
    for (double a = 0.01; a <= 1.0; a += 0.01)
        for (double b2 = 0.0; b2 <= 1.0; b2 += 0.01) {
            const double len = std::sqrt(a * a + b2 * b2);
            lo = std::min(lo, std::log2(std::max(a, b2) / len));
            hi = std::max(hi, std::log2(std::sqrt(2.0) * (a + b2) / len));
        }
    CHECK(Near(lo, -0.5, 0.001) && Near(hi, 1.0, 0.001));
    CHECK(Says("from about half a level below the exact length to a whole level above it"));
    // the spec says the same, and that its -1 run goes beyond it (review E2)
    CHECK(In(Fold(Spec), "Vulkan lets a GPU's level lie from half a level # below the length formula to a whole level above it (Lesson 29, Step 3), so -1 goes further below than it allows."));
    CHECK(!In(Spec, "as far as Vulkan lets"));
    // levels.out: the answer passes every level and the shift; the five pixels move by at most 5
    const std::regex px("\\(([0-9]+), ([0-9]+)\\) ([0-9]+)");
    int most = 0, runs = 0;
    for (const char* lv : {"-1", "-0.5", "-0.25", "+0.25", "+0.5", "+1"}) {
        const std::string line = LevelLine(std::string("the answer, level ") + lv, "lesson34.spec");
        CHECK(In(line, " 10 of 10 ") && !In(line, "failing"));
        CHECK(In(LevelLine(std::string("the answer, level ") + lv, "lesson34-plane.spec"), " 2 of 2 "));
        CHECK(In(LevelLine(std::string("the answer, level ") + lv, "lesson34-nomips.spec"), " 1 of 1 "));
        for (std::sregex_iterator i(line.begin(), line.end(), px), e; i != e; ++i, ++runs) {
            const int want = (*i)[1] == "125" || (*i)[1] == "205" ? 45 : 178;
            most = std::max(most, std::abs(std::stoi((*i)[3]) - want));
        }
    }
    CHECK(runs == 30 && most == 5);
    CHECK(In(ReadFile(L + "34/turn/levels.py"), "v_uv + vec2(2e-4) + along * height"));
    CHECK(Near(2e-4 * 64, 0.01, 0.003));
    CHECK(In(LevelLine("the answer, uv shifted 2e-4", "lesson34.spec"), " 10 of 10 "));
    CHECK(In(LevelLine("the answer, uv shifted 2e-4", "lesson34-plane.spec"), " 2 of 2 "));
    CHECK(In(LevelLine("the answer, uv shifted 2e-4", "lesson34-nomips.spec"), " 1 of 1 "));
    CHECK(Says("and the five pixels move by at most 5 of 255 in red, inside the 6."));
    CHECK(In(ReadFile(L + "34/turn/levels.py"), "im.getpixel((163, 76))[0]"));   // levels.out prints red only
    // the four mistakes fail at every level, each on its own check
    const std::pair<const char*, std::pair<const char*, const char*>> four[] = {
        {"9 steps", {"lesson34.spec", "Enough steps to find a brick's side"}},
        {"V turned by mat3(T, B, N)", {"lesson34.spec", "The side face's bricks, raised the right way"}},
        {"textureLod at level 0", {"lesson34.spec", "On the top face, far off, the bricks are filtered"}},
        {"the clamp at 0.3", {"lesson34-nomips.spec", "On the top face, the clamp does not hold the relief back"}}};
    for (const auto& [name, what] : four)
        for (const char* lv : {"-1", "-0.5", "-0.25", "+0", "+0.25", "+0.5", "+1"})
            CHECK(In(LevelLine(std::string(name) + ", level " + lv, what.first), what.second));
    CHECK(Says("Four of the mistakes were run at the same levels: 9 steps, V turned by `mat3(T, B, N)`, `textureLod` at "
               "level 0, and the clamp at 0.3. Each fails at every level, on the check that is there for it."));
    // coarse and fine: the same pixels, wall and patch
    for (const char* d : {"the answer, coarse derivatives", "the answer, fine derivatives"}) {
        CHECK(In(LevelLine(d, "lesson34.spec"), "(163, 76) 178, wall 0.2370, (119, 160) 178, (125, 205) 45, (205, 99) 45, (206, 76) 178"));
        CHECK(In(LevelLine(d, "lesson34-nomips.spec"), "patch 0.4983"));
    }
    CHECK(In(LevelLine("the answer", "lesson34-nomips.spec"), "patch 0.4983"));
}

TRACE(byhand_step10_whole)
{
    // each line of the formula block is a line of the answer
    CHECK(In(Answer, "vec3 V = normalize(pc.u_camera.xyz - v_world);"));
    CHECK(In(Answer, "vec3 Vt = vec3(dot(V, T), dot(V, B), dot(V, N));"));
    CHECK(In(Answer, "vec2 along = Vt.xy / max(Vt.z, 0.05) * kScale;"));
    CHECK(In(Answer, "float height = 1.0 - float(i) / float(kSteps);"));
    CHECK(In(Answer, "if (seen >= height)") && In(Answer, "out_color = Shade(seen);"));
    CHECK(In(Answer, "const int kSteps = 32;") && In(Head, "const float kScale = 0.04;"));
    CHECK(In(Fold(ReadFile(L + "09/lesson.md")), "there minus here"));
    // V not of length 1: Vt.z on the top 0.2, never below 0.05, the same march as without the clamp
    CHECK(Terminal(84, 84));
    CHECK(In(MakeLines(84, 84), "== V not of length 1 against no clamp, 32 steps: 0 pixels differ in red, by at most 0"));
    CHECK(In(MakeLines(12, 12), "top, V not of length 1: 0.200 to 0.200") && 0.2 > 0.05);
    CHECK(Says("its Vt.z on the top face is the camera's height above that face, 0.2 everywhere (Step 6's last line): "
               "never below 0.05, so the clamp never acts, and the march is the march without the clamp (below)."));
    // on the front and side, Vt.z is above 0.05 with V of length 1; the unnormalised V is longer still
    CHECK(0.341 > 0.05 && In(Row("32, V not unit"), "32, V not unit 2.1 9 2.0 9 4.4 8"));
    // 33 tests
    CHECK(Says("heights 1 down to 0, 33 tests, the last at 0 (Step 7), so the march stops with a texel it tested."));
    CHECK(Count(Flat, "always stops") == 2);   // Step 7, and the march from the bottom up in the answer's list
    // said once (review G1): derivatives in the loop in Step 8; why one step fails in Step 5
    CHECK(In(Page, "- **Derivatives taken before the loop**: Step 8.\n") && Count(Flat, "uniform control flow") == 1);
    CHECK(Says("changes no pixel on the course's GPU. It is still wrong (Step 8)."));
    CHECK(Says("Step 5 says why that is barely better than no relief.") && Count(Flat, "barely closer") == 1);
    // the vt figure: Vt at the front face's middle
    CHECK(In(Fig, "'Vt = (0.74, 0.36, 0.57)'"));
    // the table points to the steps, and gives no measured number twice
    CHECK(!In(Own(10), "(0.052, 0.025)") && !In(Own(10), "0.043 to 0.094") && !In(Own(10), "1,458"));
}

TRACE(byhand_step11_questions)
{
    // Q1: Vt.x on the side face
    const V3 v{0.6, 0.48, 0.64};
    CHECK(Near(std::sqrt(Dot(v, v)), 1.0, 1e-12));
    CHECK(Near(Dot(v, {0, 0, -1}), -0.64, 1e-12));
    const V3 m = Mat({0, 0, -1}, {0, 1, 0}, {1, 0, 0}, v);
    CHECK(Near(m.x, 0.64, 1e-12) && Near(m.y, 0.48, 1e-12) && Near(m.z, -0.6, 1e-12));
    CHECK(In(Page, "@question -0.64 0.01\n") && In(Questions, "Q1 Vt.x on the side face, V (0.6, 0.48, 0.64): answer -0.6400, tolerance 0.01"));
    CHECK(Says("`mat3(T, B, N) * V` gives (0.64, 0.48, −0.6) instead"));
    // Q2: along.x in texels at the side face's middle
    const double r = -0.81 / std::max(0.47, 0.05);
    CHECK(Near(r, -1.72, 0.005) && Near(r * 0.04, -0.0689, 0.00005) && Near(r * 0.04 * 64, -4.41, 0.005));
    CHECK(Near(-0.81 * 0.04 * 64, -2.07, 0.005));
    CHECK(In(Page, "@question -4.41 0.05\n") && In(Questions, "answer -4.4119, tolerance 0.05"));
    // Q3: 1 / 0.07; the patch's Vt.z
    CHECK(Near(1 / std::max(0.07, 0.05), 14.3, 0.05) && Near(1 / 0.3, 3.3, 0.05));
    CHECK(In(Extra, "== Vt.z on that region (drawn times 10, so to 0.0004): 0.0510 to 0.0765"));
    CHECK(Says("Vt.z is between 0.051 and 0.077."));
    CHECK(In(Page, "@question 14.3 0.1\n") && In(Questions, "answer 14.2857, tolerance 0.1"));
    // Q4: 17 tests
    CHECK(In(Page, "@question 17 0.5\n") && In(Questions, "Q4 tests in the loop, kSteps 16: answer 17.0000, tolerance 0.5"));
    // Q5: the test that stops
    const Stop s = March(32, 3.32, 2, 3);
    CHECK(s.i == 13 && Near(s.height, 0.594, 0.0005) && Near(s.off, 1.97, 0.005));
    CHECK(Near(32 * (1 - 2 / 3.32), 12.72, 0.005));
    CHECK(March(4, 3.32, 2, 3).i == 2);   // the third test, at height 0.5
    CHECK(In(Page, "@question 13 0.2\n") && In(Questions, "the march, 32 steps: (13, 0.59375, 1.97125)  4 steps: (2, 0.5, 1.66)"));
    // Q6: one step
    CHECK(Near(3.32 * 0.25, 0.83, 1e-9) && In(Page, "@question 0.83 0.02\n"));
    // every usual wrong answer lies outside its tolerance
    CHECK(Count(Questions, "OUTSIDE") == 19 && !In(Questions, "INSIDE"));
    // worked answers give no measurement the answer's list gives
    CHECK(!In(Own(11), "Measured") && !In(Own(11), "measured, 0.454") && !In(Own(11), "60 pixels"));
}

TRACE(byhand_step12_answer_list)
{
    CHECK(Says("The inputs and the push block are Lesson 09's (its Step 5)"));
    CHECK(In(StepOf("09", 5), "v_world") && In(StepOf("09", 5), "u_camera"));
    CHECK(In(Fold(ReadFile(L + "27/lesson.md")), "u_tex"));
    // the compiled shader: fine and coarse derivatives fail the OpDPdx check, 9 of 10
    CHECK(In(LevelLine("the answer, fine derivatives", "lesson34.spec"), " 9 of 10 ") &&
          In(LevelLine("the answer, fine derivatives", "lesson34.spec"), "A derivative is taken, as the frame needs"));
    CHECK(In(LevelLine("the answer, coarse derivatives", "lesson34.spec"), " 9 of 10 "));
    CHECK(In(Make, "  fine derivatives       OpDPdx 0, OpDPdxFine 3,"));
    // the hint: Shade of the height under the pixel passes four of the cube's checks
    CHECK(Counts("no relief", 4, 1, 0));
    // the list
    CHECK(Counts("9 steps", 9, 2, 1) && Counts("4 steps", 9, 2, 1) && Counts("16 steps", 10, 2, 1) && Counts("64 steps", 10, 2, 1));
    CHECK(In(MakeLines(88, 88), "9 0.319") && In(MakeLines(61, 61), "4 0.362") && In(MakeLines(61, 61), "32 0.237"));
    CHECK(Counts("no clamp", 10, 2, 1) && Counts("V not of length 1", 10, 2, 1));
    CHECK(In(Extra, "  on the top face: 30 of them; their rows: [62, 63]") && In(Extra, "== the top face: 1212 pixels, rows 62 to 74"));
    CHECK(In(Extra, "  at the 30 pixels above, on one level: largest difference 2"));
    CHECK(Says("change 30 pixels of the cube by more than 6, by at most 21, all in the top face's first two rows. With "
               "mips, a quarter of a level moves that face's colours further (Step 9); with one texture level, the clamp "
               "changes none of them by more than 2. No check here can see it."));
    CHECK(52 > 21 && 48 > 21);   // a quarter of a level against the clamp, extra.out (checked in byhand_step9_task)
    CHECK(Counts("the clamp at 0.3", 10, 2, 0));
    CHECK(In(Extra, "the answer 0.4983, the clamp at 0.3 0.4542"));
    CHECK(Counts("no division by Vt.z", 8, 1, 0));
    CHECK(Counts("greater than in place of >=", 10, 2, 1));
    CHECK(In(Extra, "== > in place of >= against the answer: 91 pixels differ by more than 6, by at most 133; the answer's own "
                    "3 by 3 red range at them: 70 to 133"));
    CHECK(In(Row("32, > not >="), "32, > not >= 2.4 48") && In(Row("32 steps"), "32 steps 2.1 9"));
    CHECK(Counts("i < kSteps", 10, 2, 1));
    CHECK(In(Extra, "== i < kSteps against the answer: 60 pixels differ by more than 6, by at most 16; the answer's own 3 by 3 "
                    "red range at them: 30 to 178"));
    CHECK(Counts("the march from the bottom up", 6, 1, 0));
    CHECK(Counts("the shift turned the wrong way", 7, 0, 1));
    CHECK(Counts("Vt = V, left in the world", 7, 1, 0));
    CHECK(In(Section("Vt = V, left in the world"), "lesson34.spec failing: [\"The side face's bricks, raised the right way\", "
                                                   "\"Enough steps to find a brick's side\", \"The side face's bricks, where V must be in tangent space\"]"));
    CHECK(In(MakeLines(59, 59), "side   (206,  76)  (178, 115, 89)     178    45    81   178   160   178   178    45"));
    CHECK(Counts("V turned by mat3(T, B, N)", 6, 2, 0));
    CHECK(In(Extra, "  V turned by mat3(T, B, N) against the answer: pixels that differ at all: 0"));
    CHECK(Counts("texture() in the loop", 8, 2, 1));
    CHECK(In(Section("texture() in the loop"), "lesson34.spec failing: ['The samples in the loop are given their derivatives', "
                                               "'No texture() left to choose its own level']"));
    CHECK(Counts("textureLod at level 0 in the loop", 9, 2, 1));
    CHECK(In(Extra, "  textureLod at level 0: 0.0000; red there: [178]") && In(Extra, "  the answer 0.0528"));
    CHECK(Counts("the derivatives taken in the loop", 10, 2, 1));
    CHECK(In(Extra, "== the derivatives taken in the loop against the answer: pixels that differ at all: cube 0, plane 0"));
    CHECK(Counts("B without the handedness", 10, 1, 1));
    CHECK(In(Extra, "pixel (66, 143) red: the answer 178, B without the handedness 104"));
    CHECK(Counts("the front face's frame, fixed", 9, 1, 0));
    CHECK(In(Extra, "pixel (78, 128) red: the answer 178, the front face's frame written in 49"));
    CHECK(Counts("one step", 4, 1, 0));
    // the list as the page gives it: every count and number above, in its sentence
    for (const char* s : {
             "**9 steps, or 4**: nine of ten; the brick's side wall comes out 0.319 or 0.362 where the march gives 0.237. 16 "
             "and 64 steps pass all three specs.",
             "**No clamp**, or **V not of length 1**: passes all three.",
             "**The clamp at 0.3**: the one-level patch has the mean 0.454, where the march gives 0.498.",
             "**No division by Vt.z**: eight of ten, one of the plane's two, and not the one-level patch.",
             "**`>` in place of `>=`**: passes all three. 91 pixels of the cube change by more than 6, by up to 133, all on "
             "bricks' edges, where the answer's own neighbours differ by 70 or more.",
             "Against the 512-step march, 48 pixels of the front face are more than 40 off, against the answer's 9 (Step "
             "7's table, \"32, > not >=\").",
             "**`i < kSteps`**: passes all three. 60 pixels of the cube change by more than 6, by at most 16, all where the "
             "answer's neighbours differ by 30 or more.",
             "**The march from the bottom up**, `height = i / kSteps`: six of ten, one of the plane's two, and not the "
             "one-level patch",
             "**The shift turned the wrong way**, `v_uv - along * height`: seven of ten, none of the plane's",
             "**Vt = V, left in the world**: seven of ten; it fails three of the side face's checks, among them pixel "
             "(206, 76), mortar where a brick is, and the plane's frame and the one-level patch.",
             "**V turned by `mat3(T, B, N)`**: six of ten: it fails the four side-face checks, and the one-level patch; the "
             "plane passes",
             "**`texture()` in the loop**: eight of ten, the two of the compiled shader.",
             "**`textureLod` at level 0 in the loop**: nine of ten.",
             "every pixel of its patch is a brick's top, and the spread there is 0, where the march gives 0.053.",
             "**The derivatives taken in the loop**: passes all three, and changes no pixel on the course's GPU.",
             "**B without the handedness**: all ten on the cube, where the handedness is +1; on the plane, pixel (66, 143) "
             "is 104 in red where the march gives 178.",
             "**The front face's frame, written in**, T = +x and B = +y: nine of ten, not the one-level patch, and on the "
             "plane pixel (78, 128) is mortar, 49 in red, where it is a brick.",
             "**One step**, Step 5's: four of ten, one of the plane's two, and not the one-level patch: as many as no relief."})
        CHECK(Says(s));
    // V turned by mat3: the side face's four checks are the three side pixels and the wall, which lies on the side face
    CHECK(In(Section("V turned by mat3(T, B, N)"), "lesson34.spec failing: [\"The side face's bricks, raised the right way\", "
                                                   "\"The side face's mortar, where V is turned the right way\", \"Enough "
                                                   "steps to find a brick's side\", \"The side face's bricks, where V must "
                                                   "be in tangent space\"]"));
    CHECK(In(MakeLines(61, 61), "side   wall (134, 78) to (138, 82)"));
    // the five pieces no check can see all pass all three
    CHECK(Says("Five pieces of Step 10 no check can see, measured in the answer: the clamp itself, V made unit length, `≥` "
               "rather than `>`, i up to kSteps itself, and the derivatives taken before the loop."));
    // "done when" is said once, in Step 12
    CHECK(Count(Flat, "Done when") + Count(Flat, "done when") == 1 && In(Own(12), "**Done when** all ten"));
}

TRACE(byhand_step13_checks)
{
    // the tests table, from the spec and the runs
    CHECK(In(Spec, "pixel 119 160 rgb 178 115 89 tol 6") && In(Spec, "pixel 125 205 rgb 45 29 22 tol 6"));
    CHECK(In(Spec, "pixel 163 76 rgb 178 115 89 tol 6") && In(Spec, "pixel 205 99 rgb 45 29 22 tol 6"));
    CHECK(In(Spec, "pixel 206 76 rgb 178 115 89 tol 6"));
    CHECK(In(MakeLines(57, 57), "side   (163,  76)  (178, 115, 89)     178    45    45   178    91"));
    CHECK(In(Page, "The side face's bricks, raised the right way | pixel (163, 76): 178; with V turned by `mat3(T, B, N)`, 91"));
    for (const char* row : {"A brick seen where the flat [[surface]] is mortar | pixel (119, 160): 178 in red\n",
                            "Mortar the bricks leave visible | pixel (125, 205): 45\n",
                            "The side face's mortar, where V is turned the right way | pixel (205, 99): 45\n",
                            "Enough steps to find a brick's side | the mean of 4 by 4 pixels on a brick's side wall between "
                            "0.215 and 0.258; 0.237 here, 0.319 with 9 steps\n",
                            "The side face's bricks, where V must be in tangent space | pixel (206, 76): 178\n",
                            "On the top face, far off, the bricks are filtered from the level the derivatives choose | the "
                            "spread of a patch of 12 by 12 pixels between 0.015 and 0.150; 0.053 here, 0 with `textureLod` "
                            "at level 0\n",
                            "A derivative is taken, as the frame needs | `OpDPdx`; the march's own `dFdx` meets it too\n",
                            "The samples in the loop are given their derivatives | `OpImageSampleExplicitLod`\n",
                            "No texture() left to choose its own level | no `OpImageSampleImplicitLod`\n"})
        CHECK(In(Page, row));
    // each row's title is the spec's, and the 512-step colours are the five pixels' (make.out 55-59)
    for (const char* t : {"A brick seen where the flat surface is mortar", "Mortar the bricks leave visible",
                          "The side face's mortar, where V is turned the right way", "Enough steps to find a brick's side",
                          "The side face's bricks, where V must be in tangent space",
                          "On the top face, far off, the bricks are filtered from the level the derivatives choose",
                          "A derivative is taken, as the frame needs", "The samples in the loop are given their derivatives",
                          "No texture() left to choose its own level"})
        CHECK(In(Spec, std::string("title ") + t + "\n"));
    CHECK(In(MakeLines(55, 56), "front  (119, 160)  (178, 115, 89)     178\n") ||
          In(MakeLines(55, 55), "front  (119, 160)  (178, 115, 89)     178"));
    CHECK(In(MakeLines(56, 56), "front  (125, 205)  (45, 29, 22)        45") && In(MakeLines(58, 58), "side   (205,  99)  (45, 29, 22)        45"));
    // the march's own dFdx: the answer's frame and gx take OpDPdx (make.out's count, 3)
    CHECK(Count(Answer, "dFdx(") == 3);
    // the plane's and the one level's checks
    CHECK(In(Plane, "pixel 66 143 rgb 178 115 89 tol 6") && In(Plane, "pixel 78 128 rgb 178 115 89 tol 6"));
    CHECK(In(Nomips, "region 110 64 146 71 mean 0.480 0.520") && 146 - 110 == 36 && 71 - 64 == 7);
    CHECK(Says("the mean of a patch of 36 by 7 pixels between 0.480 and 0.520: 0.498 here."));
    for (const char* t : {"On the plane, the bricks are raised along v the right way",
                          "On the plane, the frame is the plane's own, not the cube's front face's"})
        CHECK(In(Plane, std::string("title ") + t + "\n") && Says(t));
    CHECK(In(Nomips, "title On the top face, the clamp does not hold the relief back"));
    // the page's commands, typed (commands.out)
    CHECK(In(Commands, "> shadertool.bat --file yours.frag --check shader-specs/lesson34.spec --verbose\n"
                       "  Lesson 34 · Parallax and height mapping\n  10 of 10 passing\n  exit code 0\n"));
    CHECK(In(Commands, "> shadertool.bat --file yours.frag --check shader-specs/lesson34-plane.spec --verbose\n"
                       "  Lesson 34 · Parallax and height mapping, on the plane\n  2 of 2 passing\n  exit code 0\n"));
    CHECK(In(Commands, "> shadertool.bat --file yours.frag --check shader-specs/lesson34-nomips.spec --verbose\n"
                       "  Lesson 34 · Parallax and height mapping, on one texture level\n  1 of 1 passing\n  exit code 0\n"));
    // only lesson34.spec records: "T34" gives lesson 0, which the progress file skips
    CHECK(In(Spec, "\nlesson L34 Parallax and height mapping\n") && In(Plane, "\nlesson T34 ") && In(Nomips, "\nlesson T34 "));
    CHECK(In(StMain, "r.lesson = std::atoi(id.c_str() + (!id.empty() && (id[0] == 'L' || id[0] == 'l') ? 1 : 0));"));
    CHECK(std::atoi("T34") == 0 && std::atoi("34") == 34);
    CHECK(In(ReadFile(C + "tools/course/Progress.hpp"), "if (dir.empty() || r.lesson <= 0) return false;"));
    CHECK(Says("Only `lesson34.spec` records its result on the course's progress page. The other two print a heading that "
               "also starts \"Lesson 34\", and record nothing."));
    // the route figure's counts
    CHECK(In(Fig, "'10 of 10, 2 of 2, 1 of 1'"));
    // the five pixels are read within 6 and the level moves them by at most 5 (Step 9's Deeper box): At work points there
    CHECK(Says("which Vulkan lets differ (Step 9's Deeper box)"));
}

TRACE(byhand_other_lessons)
{
    CHECK(In(ReadFile(L + "35/lesson.md"), "\ntitle: Why Blinn"));
    CHECK(Says("[Lesson 35](lesson:35) returns to the light: what Blinn–Phong, the light of Lesson 09, gets wrong"));
    CHECK(In(StepOf("09", 3), "halfway"));
    CHECK(In(Page, "@fixit 33a\n"));
    CHECK(In(StepOf("33", 12), "@practice"));
}
