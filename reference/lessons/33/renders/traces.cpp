// Lesson 33's checks for maintainer/tools/traces.py 33. A shader lesson: its code blocks are GLSL, a formula and shell commands,
// which renders/variants.py lists in NOT_CODE (the simulation, commands.py, measure33.py and turn/variants.py run them).
// What this file checks:
//   byhand_blocks_are_the_files: Step 12's declarations and answer are, character for character, the answer
//     shaders/step-12.frag, split at `void main()`; the Step 13 commands are the ones commands.py typed.
//   the other byhand_ traces: every number the page works out, from the page's own formulas; every measured number it
//     quotes, found in the run that measured it (make.out, across.out, commands.out, turn/variants.out, turn/levels.out,
//     turn/length.out, turn/questions.out, the two specs); every quoted passage, found in quotes.excerpt.txt; every
//     claim about shadertool, found in its source; and every claim about another lesson, found in it.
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
// Source text with braces, which a literal here may not hold: @ stands for an opening one, # for a closing one.
std::string Br(std::string s)
{
    for (char& c : s) c = c == '@' ? '\x7b' : c == '#' ? '\x7d' : c;
    return s;
}
int Count(const std::string& s, const std::string& what)
{
    int n = 0;
    for (size_t at = s.find(what); at != std::string::npos; at = s.find(what, at + 1)) ++n;
    return n;
}

// Line breaks and runs of spaces made one space; asciidoc's bold and link markup dropped.
std::string Fold(std::string t)
{
    const std::pair<std::string, std::string> marks[] = {{"**", ""}, {"<<mikktspace,MikkTSpace>>", "MikkTSpace"}};
    for (const auto& [m, r] : marks)
        for (size_t at; (at = t.find(m)) != std::string::npos;) t.replace(at, m.size(), r);
    std::string o;
    for (char c : t) {
        if (c == '\n' || c == '\t') c = ' ';
        if (c == ' ' && !o.empty() && o.back() == ' ') continue;
        o += c;
    }
    return o;
}

const std::string Page = ReadFile(L + "33/lesson.md");
const std::string Flat = Fold(Page);
bool Says(const std::string& sentence) { return In(Flat, Fold(sentence)); }
const std::string Make = ReadFile(L + "33/renders/make.out");
const std::string Across = ReadFile(L + "33/renders/across.out");
const std::string Commands = ReadFile(L + "33/renders/commands.out");
const std::string Variants = ReadFile(L + "33/turn/variants.out");
const std::string Levels = ReadFile(L + "33/turn/levels.out");
const std::string Length = ReadFile(L + "33/turn/length.out");
const std::string Questions = ReadFile(L + "33/turn/questions.out");
const std::string Spec = ReadFile(C + "shader-specs/lesson33.spec");
const std::string Sphere = ReadFile(C + "shader-specs/lesson33-sphere.spec");
const std::string Quotes = Fold(ReadFile(L + "33/renders/quotes.excerpt.txt"));
bool Quoted(const std::string& q) { return In(Quotes, Fold(q)); }
const std::string Answer = ReadFile(L + "33/shaders/step-12.frag");
const std::string Tbn = ReadFile(L + "33/renders/tbn.glsl");
const std::string StMain = ReadFile(C + "shadertool/src/main.cpp");
const std::string StLib = ReadFile(C + "shadertool/src/shadertool.cpp");
const std::string StHpp = ReadFile(C + "shadertool/src/shadertool.hpp");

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

// One section of turn/variants.out: "name   plane N of 7 passing.  sphere M of 5 passing." and its lines.
std::string Section(const std::string& name)
{
    size_t at = Variants.find("\n" + name + " ");
    if (at == std::string::npos) return "";
    size_t end = at + 1;
    for (int i = 0; i < 6; ++i) {
        size_t nl = Variants.find('\n', end);
        if (nl == std::string::npos) { end = Variants.size(); break; }
        if (nl + 1 < Variants.size() && Variants[nl + 1] != ' ') { end = nl; break; }
        end = nl + 1;
    }
    return Variants.substr(at + 1, end - at - 1);
}
bool Counts(const std::string& name, int plane, int sphere)
{
    const std::string s = Section(name);
    return In(s, "plane " + std::to_string(plane) + " of 7 passing.") &&
           In(s, "sphere " + std::to_string(sphere) + " of 5 passing.");
}

struct V3 { double x, y, z; };
V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V3 operator*(V3 a, double k) { return {a.x * k, a.y * k, a.z * k}; }
double Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 Cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
double Len(V3 a) { return std::sqrt(Dot(a, a)); }
V3 Unit(V3 a) { return a * (1.0 / Len(a)); }
bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
double Dec(int c) { return c / 255.0 * 2.0 - 1.0; }

// Step 10's frame, row by row, as the formula block gives it
struct Frame { double det; V3 dpdu, dpdv, T, B; };
Frame Solve(V3 dpdx, V3 dpdy, double dudx, double dvdx, double dudy, double dvdy, V3 N)
{
    Frame f{};
    f.det = dudx * dvdy - dvdx * dudy;
    f.dpdu = (dpdx * dvdy - dpdy * dvdx) * (1.0 / f.det);
    f.dpdv = (dpdy * dudx - dpdx * dudy) * (1.0 / f.det);
    f.T = Unit(f.dpdu - N * Dot(N, f.dpdu));
    f.B = Cross(N, f.T) * (Dot(Cross(N, f.T), f.dpdv) < 0 ? -1.0 : 1.0);
    return f;
}
} // namespace

TRACE(byhand_blocks_are_the_files)
{
    const size_t cut = Answer.find("void main()");
    CHECK(cut != std::string::npos);
    CHECK(HasBlock(Answer.substr(0, cut)));                      // Step 12: the declarations and the light
    CHECK(HasBlock(Answer.substr(cut)));                         // Step 12's answer: main, to the end
    CHECK(PageBlocks().size() == 6);   // the formula, those two, and Step 13's three command blocks
    CHECK(HasBlock("shadertool.bat --file yours.frag --check shader-specs/lesson33.spec --verbose\n"));
    CHECK(HasBlock("shadertool.bat --file yours.frag --check shader-specs/lesson33-sphere.spec --verbose\n"));
    CHECK(HasBlock("shadertool.bat --file yours.frag --geometry sphere-low --texture shader-specs/normalmap.png --headless "
                   "--out low.png --size 256 256\nshadertool.bat --file yours.frag --geometry sphere --texture "
                   "shader-specs/normalmap.png --headless --out sphere.png --size 256 256\n"));
    // each command line appears once on the page (Steps 9 and 12 point to Step 13's), and commands.py typed them all
    CHECK(Count(Page, "\nshadertool.bat ") == 4);
    CHECK(In(Commands, "== the page's shadertool.bat lines: 4,"));
    CHECK(In(ReadFile(L + "33/renders/commands.py"), "if l.startswith('shadertool.bat ')"));
    CHECK(In(ReadFile(L + "33/renders/commands.py"), "(H.parent / 'shaders' / 'step-12.frag').read_text()"));
    // the simulation ran the answer: 7 of 7
    CHECK(In(ReadFile(L + "33/sim/summary.json"), "\"passing\": 7"));
    CHECK(In(ReadFile(L + "33/sim/final.txt"), "7 of 7 passing."));
    // the frame that measure33.py draws is the answer's main, line for line, without the comments
    for (const char* line : {"vec3 N = normalize(v_normal);", "vec3 dpdx = dFdx(v_world), dpdy = dFdy(v_world);",
                             "vec2 duvdx = dFdx(v_uv), duvdy = dFdy(v_uv);",
                             "float det = duvdx.x * duvdy.y - duvdx.y * duvdy.x;",
                             "vec3 dpdu = (dpdx * duvdy.y - dpdy * duvdx.y) / det;",
                             "vec3 dpdv = (dpdy * duvdx.x - dpdx * duvdy.x) / det;",
                             "vec3 T = normalize(dpdu - N * dot(N, dpdu));",
                             "float handedness = dot(cross(N, T), dpdv) < 0.0 ? -1.0 : 1.0;",
                             "vec3 B = cross(N, T) * handedness;", "vec3 tn = texture(u_tex, v_uv).xyz * 2.0 - 1.0;",
                             "vec3 n = normalize(mat3(T, B, N) * tn);"}) {
        CHECK(In(Tbn, line) && In(Answer, line));
    }
    CHECK(In(Answer, ReadFile(L + "33/renders/light.glsl").substr(ReadFile(L + "33/renders/light.glsl").find("vec4 Light"))));
}

TRACE(byhand_step1_texel)
{
    // 255 reads as 1.0, 128 as 0.502; stored (n + 1) / 2, read back as rgb * 2 - 1
    CHECK(Says("which `texture()` reads as 0 to 1 (255 as 1.0, 128 as 0.502)"));
    CHECK(Near(128 / 255.0, 0.502, 0.0005) && 255 / 255.0 == 1.0);
    CHECK(Says("So a normal n is stored as (n + 1) / 2, and read back as `rgb * 2 - 1`"));
    for (double n : {-1.0, -0.553, 0.0, 0.592, 1.0}) CHECK(Near(((n + 1) / 2) * 2 - 1, n, 1e-12));
    // the decode figure: rgb (203, 130, 230), column 48 of the middle row, right of the middle, column 32
    const std::string fig = ReadFile(L + "33/diagrams.py");
    CHECK(In(fig, "'rgb (203, 130, 230)'") && In(fig, "'(0.796, 0.510, 0.902)'") && In(fig, "'(0.592, 0.020, 0.804)'"));
    CHECK(Near(203 / 255.0, 0.796, 0.0005) && Near(130 / 255.0, 0.510, 0.0005) && Near(230 / 255.0, 0.902, 0.0005));
    CHECK(Near(Dec(203), 0.592, 0.0005) && Near(Dec(130), 0.020, 0.0005) && Near(Dec(230), 0.804, 0.0005));
    CHECK(In(MakeLines(9, 9), "column 48: rgb (203, 130, 230) -> (0.592, 0.02, 0.804)"));
    CHECK(In(fig, "at the right of the bump"));
    // @terminal 1-20: the map, 64 x 64; the paragraph after it
    CHECK(Terminal(1, 20));
    CHECK(In(MakeLines(1, 1), "== normalmap.png: 64 x 64"));
    CHECK(Says("This lesson's map, `normalmap.png`, is 64 by 64: a round bump in the middle of a flat square."));
    CHECK(In(MakeLines(3, 3), "column  0: rgb (128, 128, 255) -> (0.004, 0.004, 1.0)"));
    CHECK(Near(Dec(128), 0.004, 0.0005) && Dec(255) == 1.0 && Near((127.5 / 255.0) * 2 - 1, 0.0, 1e-12));
    CHECK(Says("Outside the bump every texel is (128, 128, 255), which decodes to (0.004, 0.004, 1.0): straight out, to "
               "within one step of 8 bits (an exact 0 would need 127.5)."));
    CHECK(In(MakeLines(5, 5), "column 16: rgb (57, 130, 234) -> (-0.553, 0.02, 0.835)"));
    CHECK(In(MakeLines(14, 14), "row 16: rgb (130, 57, 234) -> (0.02, -0.553, 0.835)"));
    CHECK(In(MakeLines(18, 18), "row 48: rgb (130, 203, 230) -> (0.02, 0.592, 0.804)"));
    CHECK(Says("along the row, x runs from -0.553 on the left to +0.592 on the right; down the column, y runs the same "
               "way, from row 16 to row 48. The bump is a dome."));
    // the same file the checks read, and the map the scripts read
    CHECK(ReadFile(L + "33/renders/normalmap.png") == ReadFile(C + "shader-specs/normalmap.png"));
    // the machine: lavapipe on Windows 11, and the file
    CHECK(Says("Each measurement on this page was made with `shadertool` on the course's software GPU, Mesa's lavapipe on "
               "Windows 11, `llvmpipe (LLVM 21.1.7, 256 bits)` (Lesson 02, Step 5). The outputs it shows are in "
               "`lessons/renders/33/make.out`."));
    CHECK(Count(Page, "@terminal ") == Count(Page, "@terminal renders/make.out "));
    CHECK(In(StepOf("02", 5), "lavapipe"));
    CHECK(ReadFile(C + "lessons/renders/33/make.out") == Make);   // the shipped copy is the same run
    // Windows only: no Linux command or word left on the page
    CHECK(!In(Page, "Linux") && !std::regex_search(Page, std::regex("\\.sh\\b")) && !In(Page, "./shadertool"));
}

TRACE(byhand_step1_measurements)
{
    // Deeper: seven scripts; every shadertool run with the layer; --strict renders exit 0; --check totals of 7 and 5
    CHECK(Says("Seven of the maintainer's scripts (not in your copy) made the numbers on this page: `measure33.py`, whose "
               "output is `make.out`; `across.py`, whose output is `across.out` (Step 10); `turn/length.py` (Step 10); "
               "`turn/questions.py`, which works Step 11's answers; `turn/variants.py`, behind the mistakes of Steps 11 "
               "and 12; `turn/levels.py` (Step 13); and `commands.py`, which types Step 13's commands as printed, whose "
               "output is `commands.out`."));
    CHECK(Says("Each script that runs `shadertool` records that every run had the validation layer (Lesson 10, Step 5: "
               "the layer that checks every call against Vulkan's rules)."));
    CHECK(Says("A render with `--strict` exits with an error on any validation error; a run with `--check` counts a "
               "validation error as one more failing check, so its total would not read \"of 7\" or \"of 5\"."));
    CHECK(Says("Every render exited without an error, every total reads \"of 7\" or \"of 5\", and Step 13's commands "
               "reported no validation error."));
    // shadertool's source: --strict counts errors only; --check adds a failing check for them
    const std::string src = ReadFile(C + "shadertool/src/main.cpp");
    CHECK(In(src, "\"  --strict               exit non-zero if any validation error occurred\\n\""));
    CHECK(In(src, "bad.actual = std::to_string(g_validation_errors) + \" validation error(s) during the render\";") &&
          In(src, "outcomes.insert(outcomes.begin(), bad);"));
    const std::string measure = ReadFile(L + "33/renders/measure33.py");
    const std::string across = ReadFile(L + "33/renders/across.py");
    const std::string length = ReadFile(L + "33/turn/length.py");
    const std::string variants = ReadFile(L + "33/turn/variants.py");
    const std::string levels = ReadFile(L + "33/turn/levels.py");
    const std::string commands = ReadFile(L + "33/renders/commands.py");
    CHECK(In(measure, "'--headless', '--strict'") && In(measure, "if r.returncode != 0:") && In(measure, "'shadertool.bat'"));
    CHECK(In(across, "'--headless', '--strict'") && In(across, "assert r.returncode == 0") && In(across, "'shadertool.bat'"));
    CHECK(In(length, "'--headless', '--strict'") && In(length, "assert r.returncode == 0"));
    CHECK(In(variants, "'--headless', '--strict'") && In(variants, "if r.returncode != 0: sys.exit"));
    CHECK(In(levels, "'--headless', '--strict'") && In(levels, "assert rr.returncode == 0"));
    for (const std::string* s : {&measure, &across, &length, &variants, &levels, &commands})
        CHECK(In(*s, "shadertool.bat") && In(*s, "'validation layers not installed' in "));
    CHECK(!In(ReadFile(L + "33/turn/questions.py"), "shadertool"));
    // each output records every run with the layer
    const std::string none = "of which it ran without the validation layer: 0";
    CHECK(std::regex_search(Make, std::regex("shadertool runs: [0-9]+, " + none)));
    CHECK(In(Across, "== shadertool runs: 2, all --strict and exit 0, " + none));
    CHECK(In(Length, "== shadertool runs: 2, all --strict and exit 0, " + none));
    CHECK(std::regex_search(Variants, std::regex("== shadertool runs: [0-9]+, " + none)));
    CHECK(std::regex_search(Levels, std::regex("== shadertool runs: [0-9]+, " + none)));
    CHECK(In(Commands, "  runs without the validation layer: 0; runs that reported validation errors: 0\n"));
    // the totals: every --check total in make.out, variants.out and levels.out is of 7 or of 5
    const std::regex passing("[0-9]+ of ([0-9]+) passing"), level(" [0-9]+ of ([0-9]+) ");
    for (const std::string* s : {&Make, &Variants})
        for (std::sregex_iterator i(s->begin(), s->end(), passing), e; i != e; ++i)
            CHECK((*i)[1] == "7" || (*i)[1] == "5");
    for (std::sregex_iterator i(Levels.begin(), Levels.end(), level), e; i != e; ++i)
        CHECK((*i)[1] == "7" || (*i)[1] == "5");
    // make.out's two sections that name the layer and the GPU (re-check S7: named, not "the last lines")
    CHECK(Says("`make.out`'s sections \"the validation layer of the renders above\" and \"the GPU (shadertool --info)\" "
               "name the layer, 1.4.357, and the GPU."));
    CHECK(In(Make, "== the validation layer of the renders above\n  VK_LAYER_KHRONOS_validation 1.4.357, "
                   "VkLayer_khronos_validation.json (the Vulkan SDK's)\n"));
    CHECK(In(Make, "== the GPU (shadertool --info)\n  device              : llvmpipe (LLVM 21.1.7, 256 bits)\n"));
    CHECK(In(ReadFile("C:/VulkanSDK/1.4.357.0/Bin/VkLayer_khronos_validation.json"), "\"api_version\": \"1.4.357\""));
    CHECK(In(StepOf("10", 5), "validation layer"));
    // the scripts are not in the learner's copy
    const std::string noship = ReadFile(L + "33/renders/.noship");
    for (const char* f : {"measure33.py", "across.py", "commands.py", "tbn.glsl"}) CHECK(In(noship, std::string("\n") + f + "\n"));
}

TRACE(byhand_step1_rows)
{
    CHECK(Terminal(21, 23));
    CHECK(In(MakeLines(22, 22), "rgb (130, 57, 234);  file, column 32, row 16: (130, 57, 234)"));
    CHECK(In(MakeLines(23, 23), "rgb (130, 203, 230);  file, column 32, row 48: (130, 203, 230)"));
    CHECK(In(MakeLines(22, 22), "uv (0.5078, 0.2578)") && Near(32.5 / 64, 0.5078, 0.00005) && Near(16.5 / 64, 0.2578, 0.00005));
    // shadertool's textures are R8G8B8A8_UNORM
    CHECK(Says("`shadertool` makes its textures `VK_FORMAT_R8G8B8A8_UNORM`, a format that reads each stored byte c as "
               "c / 255 (Lesson 49 has formats in full)."));
    CHECK(In(StLib, "Texture load_texture(") && In(StLib, "ii.format = VK_FORMAT_R8G8B8A8_UNORM;"));
    CHECK(In(StepOf("49", 3), "UNORM c of b bits is c / (2^b - 1)") || In(StepOf("49", 3), "UNORM"));
    CHECK((1 << 8) - 1 == 255);
    // sRGB: Lesson 46 teaches the curve
    CHECK(Says("An sRGB format would not: it stores colours on a curve meant for the eye, and converts each byte through "
               "that curve as it is read (Lesson 46), which would bend every direction."));
    CHECK(In(StepOf("46", 1), "sRGB"));
    // glTF's sentence, quoted whole
    CHECK(Says("\"The normal texture MUST be encoded with the linear transfer function.\""));
    CHECK(Quoted("The normal texture MUST be encoded with the linear transfer function."));
    // v = 0 is the first row: row 16's texel is read at v = 16.5 / 64, the upper part of the image
    CHECK(Says("And v = 0 is the first row of the file: v grows down the image, and so does the map's y."));
}

TRACE(byhand_step2_plane)
{
    // shadertool's plane: y = 0, x and z from -1 to 1, normal (0, 1, 0), uv ((x + 1) / 2, (z + 1) / 2)
    CHECK(In(StLib, Br("@@-1,0,-1#,@0,1,0#,@0,0##")) && In(StLib, Br("@@ 1,0,-1#,@0,1,0#,@1,0##")));
    CHECK(In(StLib, Br("@@ 1,0, 1#,@0,1,0#,@1,1##")) && In(StLib, Br("@@-1,0, 1#,@0,1,0#,@0,1##")));
    CHECK(Says("four vertices at y = 0, x and z from -1 to 1, every normal (0, 1, 0), and the coordinate uv = ((x + 1) / 2, "
               "(z + 1) / 2)."));
    // the camera at time 0: (3.5 sin(0), 1.2, 3.5 cos(0)); the light (3, 4, 2) by default
    CHECK(In(StMain, "cam[0] = r * std::sin(time * 0.4f);") && In(StMain, "cam[1] = 1.2f;") &&
          In(StMain, "cam[2] = r * std::cos(time * 0.4f);") && In(StMain, "const float r = 3.5f;"));
    CHECK(In(StHpp, Br("float       light[3] = @3.0f, 4.0f, 2.0f#;")));
    CHECK(Says("The camera is Lesson 09's, at (0, 1.2, 3.5), the light at (3, 4, 2), and the map covers the plane once."));
    CHECK(In(Fold(ReadFile(L + "09/lesson.md")), "(0, 1.2, 3.5) when the checks draw"));
    CHECK(Terminal(24, 29));
    for (const char* p : {"left of the bump       uv (0.30, 0.50): pixel (103, 128)",
                          "right of the bump      uv (0.70, 0.50): pixel (152, 128)",
                          "far side of the bump   uv (0.50, 0.30): pixel (127, 120)",
                          "near side of the bump  uv (0.50, 0.70): pixel (127, 136)",
                          "outside the bump       uv (0.92, 0.50): pixel (178, 128)"}) {
        CHECK(In(MakeLines(25, 29), p));
    }
    // Lambert, 0.08, the orange: the lesson's Light, as light.glsl and the answer have it
    CHECK(In(Answer, "float diffuse = max(dot(n, L), 0.0);") && In(Answer, "vec3(0.9, 0.5, 0.3) * (0.08 + diffuse)"));
    CHECK(In(Answer, "vec3 L = normalize(pc.u_light.xyz - v_world);"));
    CHECK(Says("The light is Lesson 09's Lambert (its Step 2). L is the direction from the point to the light, made of "
               "length 1, and the diffuse term is `max(dot(n, L), 0.0)`: the cosine of the angle between the normal n and "
               "L, and 0 for a point that faces away."));
    CHECK(In(StepOf("09", 2), "Lambert's cosine law") && In(StepOf("09", 2), "the dot product is the cosine"));
    CHECK(Says("This lesson adds a constant 0.08 to it, the ambient light of Lesson 09, Step 1, which keeps the side facing "
               "away from black, and multiplies by an orange, (0.9, 0.5, 0.3)."));
    CHECK(In(StepOf("09", 1), "| ambient | light arriving from everywhere") && In(StepOf("09", 1), "is dim, not black"));
    // the plane's orange is mostly red
    CHECK(0.9 > 0.5 && 0.9 > 0.3);
}

TRACE(byhand_step3_raw)
{
    CHECK(Terminal(30, 38));
    CHECK(In(MakeLines(33, 33), "flat     raw     tbn   cross"));
    CHECK(In(MakeLines(34, 34), "left of the bump           182      31     102      98"));
    CHECK(In(MakeLines(35, 35), "right of the bump          196     155     232     227"));
    CHECK(In(MakeLines(36, 36), "far side of the bump       183      24     112     210"));
    CHECK(In(MakeLines(37, 37), "near side of the bump      193     157     204     142"));
    CHECK(In(MakeLines(38, 38), "outside the bump           204     111     204     204"));
    CHECK(Says("Outside the bump the plane goes from 204 to 111."));
    // raw: the map decoded and made unit length, used as the normal
    CHECK(In(ReadFile(L + "33/renders/measure33.py"), "'raw': 'vec3 n = normalize(texture(u_tex, v_uv).xyz * 2.0 - 1.0);"));
    // (0, 0, 1) as a world direction is +z, towards the camera at z = 3.5
    CHECK(Says("used as a world direction, (0, 0, 1) is +z: towards the camera, not up out of the plane."));
}

TRACE(byhand_step4_rotation)
{
    // mat3(T, B, N) * tn = tn.x T + tn.y B + tn.z N; a flat texel (0, 0, 1) gives N
    const V3 T{1, 0, 0}, B{0, 0, 1}, N{0, 1, 0};
    const V3 tn{0.3, -0.2, 0.9};
    const V3 n = T * tn.x + B * tn.y + N * tn.z;
    CHECK(Near(n.x, 0.3, 1e-12) && Near(n.y, 0.9, 1e-12) && Near(n.z, -0.2, 1e-12));
    const V3 flat = T * 0.0 + B * 0.0 + N * 1.0;
    CHECK(flat.x == 0 && flat.y == 1 && flat.z == 0);
    CHECK(Says("A `mat3` is a matrix of three columns, each a `vec3` (Lesson 17, Step 6)."));
    CHECK(In(StepOf("17", 6), "a `mat3` is three `vec3` columns"));
    CHECK(Says("`mat3(T, B, N) * tn` is `tn.x` times T, plus `tn.y` times B, plus `tn.z` times N. For a flat texel, (0, 0, "
               "1), that is N itself"));
    // square to one another, length 1: a turn keeps lengths
    CHECK(Dot(T, B) == 0 && Dot(B, N) == 0 && Dot(T, N) == 0 && Len(T) == 1 && Len(B) == 1 && Len(N) == 1);
    CHECK(Near(Len(n), Len(tn), 1e-12));
    // the tbn column
    CHECK(Says("Outside the bump, 204, the same as the plane's own normal. The right of the bump, whose normal leans to "
               "+x, towards the light at x = 3: 232, brighter. The left: 102. The far side, leaning to -z, away from the "
               "light at z = 2: 112. The near side: 204, brighter than the plane's 193."));
    // (0.592, 0.020, 0.804) is 0.999 long
    CHECK(Near(Len({0.592, 0.020, 0.804}), 0.999, 0.0005));
    CHECK(Says("the map's numbers are 8 bits each, and (0.592, 0.020, 0.804) from Step 1 is 0.999 long, not 1."));
}

TRACE(byhand_step5_derivatives)
{
    // Lesson 07, Step 4's example: 0.30 and 0.34, across: 0.04
    CHECK(Near(0.34 - 0.30, 0.04, 1e-12));
    CHECK(In(StepOf("07", 4), "if `v` is 0.30 at P0 and 0.34 at P1, its derivative across is 0.04."));
    CHECK(In(StepOf("07", 4), "two by two neighbouring pixels"));
    CHECK(Says("if `a` is 0.30 at one pixel and 0.34 at the next one across, `dFdx(a)` is 0.04."));
    // on this page v is the coordinate: the example's value is a, and so is dot's second vector
    CHECK(!In(Flat, "`dFdx(v)`") && !In(Flat, "`dot(N, v)`") && Says("`dot(N, a)` is how far a vector `a` reaches along N."));
    // Step 5's made-up steps, the ones Step 11 solves: uv steps half the x and z steps, as u = (x + 1) / 2
    CHECK(Says("one pixel across, P [[moves]] by dP/dx = (12, 0, 2) thousandths and uv by du/dx = 6 and dv/dx = 1; one "
               "pixel down, by dP/dy = (1, 0, 16) and du/dy = 0.5, dv/dy = 8."));
    CHECK(12 / 2.0 == 6 && 2 / 2.0 == 1 && 1 / 2.0 == 0.5 && 16 / 2.0 == 8);
    CHECK(Says("Take Step 5's steps, in thousandths: one pixel across, the point [[moves]] by (12, 0, 2) and uv by (6, 1); "
               "one pixel down, by (1, 0, 16) and (0.5, 8)."));
    // det on this plane at time 0: a pixel across changes u and not v (across.out), so det = du/dx * dv/dy, positive
    CHECK(In(Across, "time 0: 5268 pixels;") && In(Across, "v by at most 0.0000;"));
    CHECK(In(MakeLines(72, 72), "plane    5268 pixels: det < 0 at 0,"));
    // the solve figure holds the page's equations and solution
    const std::string fig = ReadFile(L + "33/diagrams.py");
    CHECK(In(fig, "'det = du/dx × dv/dy − dv/dx × du/dy'"));
    CHECK(In(fig, "'dP/du = (dP/dx × dv/dy − dP/dy × dv/dx) / det', 'dP/dv = (dP/dy × du/dx − dP/dx × du/dy) / det'"));
    // dot(N, v), N of length 1: how far v reaches along N; Gram-Schmidt's example
    CHECK(In(StepOf("04", 5), "| `dot(a, b)` | `a.x * b.x + a.y * b.y`, and so on for each part"));
    const V3 N{0, 1, 0}, d{2, 0.2, 0};
    CHECK(Near(Dot(N, d), 0.2, 1e-12));
    const V3 g = d - N * Dot(N, d);
    CHECK(Near(g.x, 2, 1e-12) && Near(g.y, 0, 1e-12) && Near(g.z, 0, 1e-12) && Near(Dot(N, g), 0, 1e-12));
    CHECK(Says("with N = (0, 1, 0) and dP/du = (2, 0.2, 0), N · dP/du is 0.2, and (2, 0.2, 0) − 0.2 N = (2, 0, 0)."));
    // @terminal 39-41: one colour each over the plane
    CHECK(Terminal(39, 41));
    CHECK(In(MakeLines(40, 40), "T: 1 colour over the whole plane: [(255, 128, 128)]"));
    CHECK(In(MakeLines(41, 41), "B: 1 colour over the whole plane: [(128, 128, 255)]"));
    // T * 0.5 + 0.5 as rgb: (1, 0, 0) -> (255, 128, 128) to within rounding; (0, 0, 1) -> (128, 128, 255)
    CHECK(std::lround(1.0 * 255) == 255 && Near(0.5 * 255, 128, 0.5));
}

TRACE(byhand_step6_cross)
{
    // the formula, and its example
    const V3 N{0, 1, 0}, T{1, 0, 0};
    const V3 c = Cross(N, T);
    CHECK(c.x == 0 && c.y == 0 && c.z == -1);
    CHECK(Says("(a.y b.z − a.z b.y, a.z b.x − a.x b.z, a.x b.y − a.y b.x)"));
    CHECK(Says("`cross((0, 1, 0), (1, 0, 0))` = (1 × 0 − 0 × 0, 0 × 1 − 0 × 0, 0 × 0 − 1 × 1) = (0, 0, -1): the far edge."));
    CHECK(1 * 0 - 0 * 0 == 0 && 0 * 1 - 0 * 0 == 0 && 0 * 0 - 1 * 1 == -1);
    // square to both; of length 1 for unit, square inputs; swapped, its opposite
    for (V3 a : {V3{0, 1, 0}, V3{0.6, 0.8, 0}, V3{0, 0.6, 0.8}}) {
        for (V3 b : {V3{1, 0, 0}, V3{0, 0, 1}}) {
            if (std::fabs(Dot(a, b)) > 1e-12) continue;
            const V3 ab = Cross(a, b), ba = Cross(b, a);
            CHECK(Near(Dot(ab, a), 0, 1e-12) && Near(Dot(ab, b), 0, 1e-12) && Near(Len(ab), 1, 1e-12));
            CHECK(Near(ab.x, -ba.x, 1e-12) && Near(ab.y, -ba.y, 1e-12) && Near(ab.z, -ba.z, 1e-12));
        }
    }
    CHECK(Says("When a and b are of length 1 and square to each other, it is of length 1 too; and `cross(b, a)` is its "
               "opposite."));
    // the cross column against tbn
    CHECK(Says("the left and the right, 98 and 227, within a few steps of the frame's 102 and 232, because T is right. "
               "But the far side is 210 and the near side 142, where the frame gives 112 and 204"));
    CHECK(In(ReadFile(L + "33/renders/measure33.py"),
             "'cross': (HERE / 'tbn.glsl').read_text().replace('vec3 B = cross(N, T) * handedness;', 'vec3 B = cross(N, T);')"));
    // @terminal 71-73: the signs
    CHECK(Terminal(71, 73));
    CHECK(In(MakeLines(72, 72), "plane    5268 pixels: det < 0 at 0, handedness +1 at 0"));
    CHECK(In(MakeLines(73, 73), "sphere  12140 pixels: det < 0 at 12140, handedness +1 at 12140"));
    CHECK(Says("-1 at every pixel of the plane, +1 at every pixel of the sphere (whose `det` is negative everywhere"));
    // the sphere's u grows with theta = 2 pi u, x = sin(phi) cos(theta), z = sin(phi) sin(theta): seen from +z (the
    // camera at time 0), growing theta moves a front point towards -x, to the left; v grows with phi, down
    CHECK(In(StLib, "const float theta = u * 2.0f * PI;") && In(StLib, "const float x = std::sin(phi) * std::cos(theta);") &&
          In(StLib, "const float z = std::sin(phi) * std::sin(theta);") && In(StLib, "const float phi = v * PI;"));
    {
        const double th = 1.5, dth = 0.01;   // a point facing the camera, z > 0
        CHECK(std::cos(th + dth) < std::cos(th) && std::sin(th) > 0.9);
    }
    CHECK(Says("its v runs down the screen as the plane's does, but its u grows to the left)."));
    // Deeper: glTF's two sentences, and W = -1 for this plane
    CHECK(Says("\"XYZW vertex tangents where the XYZ portion is normalized, and the W component is a sign value (-1 or +1) "
               "indicating the handedness of the tangent basis\""));
    CHECK(Quoted("XYZW vertex tangents where the XYZ portion is normalized, and the W component is a sign value (-1 or +1) "
                 "indicating the handedness of the tangent basis"));
    CHECK(Says("\"The bitangent vectors are computed by taking the cross product of the XYZ components of the normal and "
               "tangent vectors and multiplying that cross product by the W component of the tangent.\""));
    CHECK(Quoted("The bitangent vectors are computed by taking the cross product of the XYZ components of the normal and "
                 "tangent vectors and multiplying that cross product by the W component of the tangent."));
    CHECK(Says("By that rule, this plane's vertices would carry a W of -1."));
}

TRACE(byhand_step7_mirror)
{
    CHECK(Terminal(42, 48));
    const int tbn[5] = {102, 232, 112, 204, 204}, mir[5] = {101, 232, 112, 204, 204}, nodet[5] = {226, 121, 213, 145, 204};
    const char* names[5] = {"left of the bump", "right of the bump", "far side of the bump", "near side of the bump",
                            "outside the bump"};
    for (int i = 0; i < 5; ++i) {
        char row[128];
        std::snprintf(row, sizeof row, "%-22s%8d%8d%8d", names[i], tbn[i], mir[i], nodet[i]);
        CHECK(In(MakeLines(44, 48), std::string("  ") + row));
        CHECK(std::abs(tbn[i] - mir[i]) <= 1);   // "as before, to within 1"
    }
    CHECK(Says("With the division, the bump is lit as before, to within 1"));
    CHECK(Says("left and right swap (226 and 121), and so do far and near (213 and 145)."));
    // det's sign on the mirror: u' = 1 - u turns du/dx and du/dy round, so det turns round (Step 11's fifth question)
    const Frame a = Solve({12, 0, 2}, {1, 0, 16}, 6, 1, 0.5, 8, {0, 1, 0});
    const Frame m = Solve({12, 0, 2}, {1, 0, 16}, -6, 1, -0.5, 8, {0, 1, 0});
    CHECK(a.det > 0 && m.det < 0 && m.T.x < 0 && Near(m.B.z, a.B.z, 1e-12));   // with det: T -x, B as before
    // without det: dP/du keeps +x, dP/dv turns round, and so does the handedness
    const V3 du = V3{12, 0, 2} * 8 - V3{1, 0, 16} * 1, dv = V3{1, 0, 16} * -6 - V3{12, 0, 2} * -0.5;
    CHECK(du.x > 0 && dv.z < 0 && Dot(Cross({0, 1, 0}, Unit(du)), dv) > 0);   // so B = +cross(N, T) = -z: wrong
    CHECK(Says("dP/du keeps pointing +x, and dP/dv turns round too, to −z;"));
    CHECK(In(Fold(ReadFile(FRGP_REPO "/reference/fixits/33a/page.md")), "and dP/dv turns round too,"));
    const std::string fig = ReadFile(L + "33/diagrams.py");
    CHECK(In(fig, "'T = -x, where u\\' grows'") && In(fig, "'T = +x: wrong', 'B = -z: wrong as well'"));
    // @terminal 59-70: lesson33.spec on the final frame and the wrong ones
    CHECK(Terminal(59, 70));
    for (const char* l : {"tbn        7 of 7 passing", "no det     7 of 7 passing", "assumed    7 of 7 passing",
                          "tn.y flip  7 of 7 passing", "no GS      7 of 7 passing", "cross      5 of 7 passing",
                          "flat       1 of 7 passing", "raw        0 of 7 passing"}) {
        CHECK(In(MakeLines(63, 70), l));
    }
    CHECK(Says("Of the frames, four pass all seven: without the division, with the sign assumed (`cross(T, N)`, right for "
               "this plane only), with `B = cross(N, T)` and the map's y negated to make up for it, and without "
               "Gram–Schmidt"));
    // flat and raw take no derivatives: their shaders have no dFdx or dFdy
    const std::string measure = ReadFile(L + "33/renders/measure33.py");
    CHECK(In(measure, "'flat': 'vec3 n = normalize(v_normal);',"));
    CHECK(In(measure, "'raw': 'vec3 n = normalize(texture(u_tex, v_uv).xyz * 2.0 - 1.0);"));
    CHECK(Says("(\"flat\" and \"raw\" are the first two columns of Step 3: they take no derivatives, so they fail the two "
               "checks on the compiled shader as well.)"));
    CHECK(In(Spec, "requires OpDPdx") && In(Spec, "requires OpDPdy"));
    // flat passes only outside the bump: 204 within 6 of 204; the other four pixels more than 6 off
    CHECK(std::abs(182 - 102) > 6 && std::abs(196 - 232) > 6 && std::abs(183 - 112) > 6 && std::abs(193 - 204) > 6);
    // @terminal 74-79: the sphere
    CHECK(Terminal(74, 79));
    CHECK(In(MakeLines(75, 75), "no det      7273 pixels, by at most 230"));
    CHECK(In(MakeLines(76, 76), "assumed     7899 pixels, by at most 200"));
    CHECK(In(MakeLines(77, 77), "tn.y flip   7899 pixels, by at most 200"));
    CHECK(In(MakeLines(78, 78), "no GS          0 pixels, by at most 2"));
    CHECK(In(MakeLines(79, 79), "cross          0 pixels, by at most 0"));
    CHECK(Says("shows three of them, of which \"tn.y flip\" draws the same sphere as the sign assumed"));
    CHECK(In(Section("the sign made up by the map"), "sphere (7899, 200)") &&
          In(Section("B with its sign assumed"), "sphere (7899, 200)"));
    CHECK(Says("A missing Gram–Schmidt changes no pixel by more than 2 even there"));
    // @terminal 80-81: the low-poly sphere
    CHECK(Terminal(80, 81));
    CHECK(In(MakeLines(81, 81), "354 pixels off by over 6, by at most 10"));
    CHECK(Says("354 pixels off by more than the checks' tolerance of 6, by up to 10, where the fine sphere's largest "
               "difference was 2"));
    CHECK(Count(Spec, " tol 6\n") == 5 && Count(Sphere, " tol 6\n") == 4);
    CHECK(In(StMain, "case Geometry::SphereLow: return make_sphere(ctx, 6, 12);"));
    CHECK(In(MakeLines(82, 82), "the low-poly sphere at time 0: 11420 pixels, det < 0 at 11420, handedness +1 at 11420"));
    CHECK(Says("there all four mistakes show."));
}

TRACE(byhand_step8_seams)
{
    // 97 vertices a ring for 96 sectors: s from 0 to sectors; u = 0 and u = 1 at theta 0 and 2 pi, the +x side
    CHECK(In(StHpp, "Mesh make_sphere(const Context& ctx, uint32_t rings = 48, uint32_t sectors = 96);"));
    CHECK(In(StLib, Br("for (uint32_t s = 0; s <= sectors; ++s) @")) && In(StLib, "const float u = static_cast<float>(s) / static_cast<float>(sectors);"));
    CHECK(96 + 1 == 97 && std::cos(0.0) == 1.0 && Near(std::cos(2 * 3.14159265358979), 1.0, 1e-12));
    CHECK(Says("`shadertool`'s sphere has 97 vertices in each ring for 96 sectors: the first and the last of a ring are at "
               "the same position, on the +x side, one with u = 0 and one with u = 1."));
    // time 3.927: the camera at (3.5 sin(0.4 t), 1.2, 3.5 cos(0.4 t)) = (3.5, 1.2, 0)
    const double t = 0.5 * 3.14159265358979 / 0.4;
    CHECK(Near(t, 3.927, 0.0005) && Near(3.5 * std::sin(0.4 * t), 3.5, 1e-9) && Near(3.5 * std::cos(0.4 * t), 0.0, 1e-9));
    CHECK(Says("At time 3.927 the camera, at (3.5, 1.2, 0), faces that cut."));
    CHECK(Terminal(49, 58));
    CHECK(In(MakeLines(49, 49), "the sphere at time 3.927, facing its seam: on row 128, u jumps at columns 127, 128"));
    const int red[8] = {122, 123, 125, 126, 129, 130, 132, 133}, u[8] = {2, 1, 1, 0, 255, 254, 254, 253};
    for (int i = 0; i < 8; ++i) {
        char row[64];
        std::snprintf(row, sizeof row, "%3d  u %3d  T (%d, ", 124 + i, u[i], red[i]);
        CHECK(In(MakeLines(51, 58), row));
    }
    CHECK(red[4] - red[3] == 3);
    for (int i = 0; i + 1 < 8; ++i) if (i != 3) CHECK(red[i + 1] - red[i] == 1 || red[i + 1] - red[i] == 2);
    CHECK(Says("u jumps from 0 to 1 between columns 127 and 128. T does not: its red goes from 126 to 129, a step of 3, "
               "where the steps beside it are 1 and 2."));
    // Lesson 27, Step 8 (its Deeper box) and Lesson 07, Step 5
    CHECK(In(StepOf("27", 8), "an artist cuts the model's [[surface]] along chosen edges and lays it flat in the image") ||
          In(StepOf("27", 8), "an artist cuts the model's surface along chosen edges"));
    CHECK(In(StepOf("27", 8), "one vertex with one position becomes two vertices"));
    CHECK(In(StepOf("07", 5), "such a quad is still run as four"));
    CHECK(In(StepOf("07", 5), "blended from the triangle's corners at a point outside the triangle"));
    CHECK(Says("Lesson 07, Step 5: a quad on a triangle's edge is still run as four pixels, and those outside the "
               "triangle are helpers, whose values are blended from that triangle's own corners."));
}

TRACE(byhand_step9_task)
{
    // five pixels within 6, the tbn column; OpDPdx and OpDPdy; the plane 256 by 256 at time 0 with normalmap.png
    CHECK(In(Spec, "render size 256 256 time 0.0 geometry plane texture normalmap.png"));
    CHECK(In(Spec, "pixel 152 128 rgb 232 ") && In(Spec, "pixel 103 128 rgb 102 ") && In(Spec, "pixel 127 120 rgb 112 ") &&
          In(Spec, "pixel 127 136 rgb 204 ") && In(Spec, "pixel 178 128 rgb 204 "));
    CHECK(Says("read the colour at the five pixels of Step 2, within 6 in each channel; the colours they expect are the "
               "frame's, Step 3's \"tbn\" column."));
    // four mistakes of Step 7 and three more pass the plane; on the sphere each fails at least one
    for (const char* v : {"no division by det", "B with its sign assumed", "the sign made up by the map", "no Gram-Schmidt",
                          "T from dFdx alone", "the matrix transposed", "no normalize at the end"}) {
        CHECK(In(Section(v), "plane 7 of 7 passing.") && !In(Section(v), "sphere 5 of 5 passing."));
    }
    CHECK(Says("A second spec, `lesson33-sphere.spec`, draws Lesson 09's low-poly sphere, where the mistakes the plane "
               "cannot see show (Step 7). Step 12 lists every case the two test, and Step 13 runs them."));
    CHECK(In(Sphere, "render size 256 256 time 0.0 geometry sphere-low texture normalmap.png"));
}

TRACE(byhand_step10_formula)
{
    // the formula block is the answer's main, row for row: the answer's expressions, with Step 11's steps
    const Frame f = Solve({12, 0, 2}, {1, 0, 16}, 6, 1, 0.5, 8, {0, 1, 0});
    CHECK(Near(f.det, 47.5, 1e-12) && Near(f.dpdu.x, 2, 1e-12) && Near(f.dpdv.z, 2, 1e-12));
    CHECK(Near(f.T.x, 1, 1e-12) && Near(f.B.z, 1, 1e-12));
    CHECK(HasBlock("det    = du/dx × dv/dy  −  dv/dx × du/dy\n"
                   "dP/du  = (dP/dx × dv/dy  −  dP/dy × dv/dx) / det\n"
                   "dP/dv  = (dP/dy × du/dx  −  dP/dx × du/dy) / det\n"
                   "T      = dP/du − N (N · dP/du), made unit length\n"
                   "B      = (N × T) × the sign of (N × T) · dP/dv\n"
                   "tn     = the map's colour × 2 − 1\n"
                   "n      = tn.x T + tn.y B + tn.z N, made unit length\n"
                   "colour = Light(n)\n"));
    // the table: uv steps are half the x and z steps on the plane, u = (x + 1) / 2
    CHECK(Near((0.3 + 1) / 2 - (0.2 + 1) / 2, 0.05, 1e-12));
    // the bullets' measured numbers
    CHECK(In(Across, "time 1: 5344 pixels; u by 0.0052 to 0.0102; v by at most 0.0043;"));
    CHECK(Says("with the camera turned, at time 1, it changes v too, by up to 0.0043 (measured, "
               "`lessons/renders/33/across.out`)."));
    CHECK(ReadFile(C + "lessons/renders/33/across.out") == Across);
    CHECK(In(ReadFile(L + "33/renders/across.py"), "'--time', str(t)") && In(ReadFile(L + "33/renders/across.py"), "for t in (0, 1):"));
    CHECK(In(Length, "plane      shortest 0.896 at (100, 141);"));
    CHECK(Says("Measured on the plane, the map's normal as `texture()` returns it is as short as 0.896, on the bump's "
               "rim, where a steep texel meets a flat one."));
    CHECK(In(ReadFile(L + "33/turn/length.frag"), "texture(u_tex, v_uv).xyz * 2.0 - 1.0"));
    // only the sign: B stays of length 1; dP/dv is 2 long on Step 11's steps
    CHECK(Near(Len(f.B), 1, 1e-12) && Near(Len(f.dpdv), 2, 1e-12));
    // without x 2 - 1, every direction leans towards (1, 1, 1): rgb / 255 is 0 to 1 in each part
    CHECK(Says("Undecoded, 0.294 would lean right, as every direction would: towards (1, 1, 1)."));
    CHECK(In(StepOf("09", 4), "A blend of unit vectors that point different ways is shorter than 1"));
    // rule 1: Step 10 does not repeat Step 4's 8 bits, nor Step 5's case for both derivatives
    CHECK(Says("**Made unit length at the end**: besides the 8 bits of Step 4, the filter shortens the map's normal"));
    CHECK(!In(Flat, "Step 4 said") && !In(Flat, "neither derivative alone") && !In(Flat, "That is why both derivatives"));
    CHECK(In(Fold(ReadFile(L + "28/lesson.md")), "linear blends the nearest centres by distance") ||
          In(StepOf("28", 1), "linear"));
}

TRACE(byhand_step11_questions)
{
    // each answer and tolerance as questions.out works it; the page's question lines
    CHECK(In(Page, "@question -0.412 0.005\n") && In(Questions, "Q1 x decoded: answer -0.4118, tolerance 0.005"));
    CHECK(In(Questions, "Q1 texel column 20, row 32: (75, 130, 244)"));
    CHECK(Near(75 / 255.0, 0.294, 0.0005) && Near(Dec(75), -0.412, 0.0005));
    CHECK(In(Page, "@question 47.5 0.05\n") && In(Questions, "Q2 det, in millionths: answer 47.5000, tolerance 0.05"));
    CHECK(In(Page, "@question 2 0.02\n") && In(Questions, "Q3 dP/du x: answer 2.0000, tolerance 0.02"));
    CHECK(In(Page, "@question -2 0.05\n") && In(Questions, "Q4 dot(N x T, dP/dv): answer -2.0000, tolerance 0.05"));
    CHECK(In(Page, "@question -2 0.02\n") && In(Questions, "Q5 dP/du' x, mirrored: answer -2.0000, tolerance 0.02"));
    CHECK(In(Page, "@question -0.552 0.005\n") && In(Questions, "Q6 n's z: answer -0.5519, tolerance 0.005"));
    CHECK(In(Questions, "Q6 texel column 32, row 16: (130, 57, 234) -> (0.0196, -0.5529, 0.8353)"));
    // the worked answers' arithmetic
    CHECK(6 * 8 - 1 * 0.5 == 47.5 && 6 * 8 + 1 * 0.5 == 48.5);
    CHECK((12 * 8 - 1 * 1) / 47.5 == 2 && (2 * 8 - 16 * 1) / 47.5 == 0 && 12 * 8 - 1 * 1 == 95);
    CHECK(Near(2.0 / 6, 0.333, 0.0005) && 12.0 / 6 == 2);
    const V3 dpdv = (V3{1, 0, 16} * 6 - V3{12, 0, 2} * 0.5) * (1 / 47.5);
    CHECK(Near(dpdv.x, 0, 1e-12) && Near(dpdv.z, 2, 1e-12) && Near(Dot(Cross({0, 1, 0}, {1, 0, 0}), dpdv), -2, 1e-12));
    CHECK(-6 * 8 - 1 * (-0.5) == -47.5 && Near(95 / -47.5, -2, 1e-12));
    const V3 tn{0.020, -0.553, 0.835};
    const V3 n = V3{1, 0, 0} * tn.x + V3{0, 0, 1} * tn.y + V3{0, 1, 0} * tn.z;
    CHECK(Near(Len(n), 1.002, 0.0005) && Near(Unit(n).z, -0.552, 0.0005) && Near(Unit(n).z, -0.553, 0.005));
    // the measured numbers the worked answers quote (turn/variants.out)
    CHECK(In(Section("the map not decoded"), "plane red [247, 229, 240, 236, 248]") && Counts("the map not decoded", 2, 1));
    CHECK(In(Section("B without the handedness"), "plane red [227, 98, 210, 142, 204]") && Counts("B without the handedness", 5, 5));
    CHECK(In(Section("the handedness as a length"), "plane red [234, 104, 52, 191, 205]"));
    CHECK(In(Section("no division by det"), "low-poly sphere red [18, 18, 18, 70]"));
    CHECK(In(Section("the answer"), "plane red [232, 102, 112, 204, 204]  low-poly sphere red [237, 247, 18, 242]"));
    CHECK(Says("pixels (115, 94) and (132, 109) are 18 in red, only the ambient light."));
    // rule 1: the worked answers point to the answer's list instead of repeating its measurements
    CHECK(Says("Step 12's answer lists what the checks measure for each mistake."));
    CHECK(Says("Without the handedness, B = `N × T` swaps the far and near sides, as Step 6 measured."));
    CHECK(Count(Flat, "210") == 1 && Count(Flat, "248 in") == 1 && Count(Flat, " 52 ") == 1);
    // the ambient alone: 0.9 x 0.08 x 255 = 18.4
    CHECK(std::lround(0.9 * 0.08 * 255) == 18);
    // the hint points to Step 6's formula, which the page gives once
    CHECK(Says("And `N × T` part by part, as Step 6 worked it."));
    CHECK(Count(Flat, "a.y b.z − a.z b.y") == 1);
}

TRACE(byhand_step12_practice)
{
    // the measured mistakes, each against turn/variants.out
    CHECK(Counts("the answer", 7, 5));
    CHECK(Counts("B with its sign assumed", 7, 0) && In(Section("B with its sign assumed"), "low-poly sphere red [129, "));
    CHECK(Counts("the sign made up by the map", 7, 0));
    CHECK(Counts("no division by det", 7, 1));
    CHECK(Counts("T from dFdx alone", 7, 1) && In(Section("T from dFdx alone"), "low-poly sphere red [80, "));
    CHECK(Counts("the handedness as a length", 5, 2));
    CHECK(Counts("the matrix transposed", 7, 3) && In(Section("the matrix transposed"), "low-poly sphere red [220, "));
    // the plane's mat3(T, B, N), columns +x, +z, +y, is symmetric: swapping rows and columns changes nothing
    {
        const V3 col[3] = {{1, 0, 0}, {0, 0, 1}, {0, 1, 0}};
        auto at = [&](int r, int c) { const V3& v = col[c]; return r == 0 ? v.x : r == 1 ? v.y : v.z; };
        bool same = true;
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c) same = same && at(r, c) == at(c, r);
        CHECK(same);
    }
    CHECK(Says("**The matrix transposed**, its rows and columns swapped, `transpose(mat3(T, B, N)) * tn`: all seven on "
               "the plane, where swapping them changes nothing (its columns +x, +z and +y)"));
    CHECK(Counts("no Gram-Schmidt", 7, 4) && In(Section("no Gram-Schmidt"), "strip 0.4218"));
    CHECK(In(Section("the answer"), "strip 0.4408"));
    CHECK(Counts("no normalize at the end", 7, 4) && In(Section("no normalize at the end"), "plane (241, 23)") &&
          In(Section("no normalize at the end"), "low-poly sphere red [236, 247, 18, 224]"));
    CHECK(Counts("the map used as a world direction", 2, 0) && In(Section("the map used as a world direction"), "plane red [155, 31, 24, 157, 111]"));
    CHECK(Counts("lit with N, the map unused", 3, 1) && In(Section("lit with N, the map unused"), "plane red [196, 182, 183, 193, 204]"));
    CHECK(In(Section("no Gram-Schmidt"), "sphere (0, 2)"));
    // the variants are the ones named: each edit in turn/variants.py
    const std::string vp = ReadFile(L + "33/turn/variants.py");
    for (const char* e : {"'    vec3 B = cross(N, T);'", "'    vec3 B = cross(T, N);'", "TN + '\\n    tn.y = -tn.y;'",
                          "DPDU.replace(' / det', '')", "'    vec3 T = normalize(dpdu);'",
                          "'    vec3 T = normalize(dpdx - N * dot(N, dpdx));'",
                          "'    vec3 B = cross(N, T) * dot(cross(N, T), dpdv);'",
                          "'    vec3 n = normalize(transpose(mat3(T, B, N)) * tn);'", "'    vec3 n = mat3(T, B, N) * tn;'",
                          "'    vec3 tn = texture(u_tex, v_uv).xyz;'", "'    vec3 n = normalize(tn);'",
                          "'    out_color = Light(N);'"}) {
        CHECK(In(vp, e));
    }
    // dFdxFine and dFdxCoarse: 5 of 7 (turn/levels.out)
    CHECK(In(Levels, "the answer, coarse derivatives     lesson33.spec         5 of 7"));
    CHECK(In(Levels, "the answer, fine derivatives       lesson33.spec         5 of 7"));
    CHECK(Says("and the checks would not find the one they look for: measured, 5 of 7)."));
    // the strip's numbers and the rim, measured (variants.out's last lines)
    CHECK(In(Variants, "\n== no Gram-Schmidt, the low-poly sphere's strip: 72 pixels, each darker in red by 7 to 9\n"));
    CHECK(Says("every pixel of it 7 to 9 levels darker in red."));
    CHECK(In(Variants, "\n== no normalize at the end, the plane: 241 pixels off by over 6, 21.1 to 24.1 texels from the "
                       "bump's centre; the bump, the texels other than (128, 128, 255), reaches 22.3\n"));
    // re-check S6: uv is read back in 8 bits, so the page rounds the run's 21.1, 24.1 and 22.3 to whole texels
    CHECK(Says("by up to 23, all on the bump's rim: about 21 to 24 texels from its middle, where the bump ends at about "
               "22;"));
    // the practice now points to Step 13's commands, which are given once
    CHECK(Says("Run both specs with Step 13's two commands."));
    // Lesson 09, Step 5's declarations and Lesson 12, Step 5's OpSelect
    CHECK(In(StepOf("09", 5), Fold("layout(location = 2) in vec3 v_world;    // the surface point, world space")));
    CHECK(Says("Call the point on the [[surface]] P: `v_world`, a `vec3` (Lesson 09, Step 5)."));
    CHECK(In(StepOf("12", 5), "`OpSelect`"));
    // the answer compiled: one select, no branch (make.out's last section)
    CHECK(In(Make, "  OpSelect: 1\n  OpBranchConditional: 0\n  OpSelectionMerge: 0\n"));
    CHECK(Says("glslang compiles it to a select, `OpSelect`, not a branch (Lesson 12, Step 5; counted in `make.out`'s "
               "last section, the answer disassembled)."));
    // ...and that section is make.out's last
    const std::string lastHead = "\n== the answer, shaders/step-12.frag, compiled (glslangValidator -V) and disassembled";
    CHECK(In(Make, lastHead));
    CHECK(Make.rfind("\n== ") == Make.find(lastHead));
    // the rim pixel's length on the low-poly sphere (the spec's "0.92 long")
    CHECK(In(Length, "at (152, 113): 0.921"));
}

TRACE(byhand_step13_checks)
{
    // the @tests rows are the spec's pixels and the tbn column
    CHECK(In(Page, "The side of the bump that faces the light is brighter | pixel (152, 128): 232 in red\n"));
    CHECK(In(Page, "The side that faces away is darker | pixel (103, 128): 102\n"));
    CHECK(In(Page, "The far side of the bump is darker | pixel (127, 120): 112\n"));
    CHECK(In(Page, "The near side is brighter | pixel (127, 136): 204\n"));
    CHECK(In(Page, "Outside the bump the [[surface]] is unchanged | pixel (178, 128): 204\n"));
    // the sphere spec's five titles, quoted on the page
    for (const char* t : {"Where the bump leans toward the light, the sphere is bright",
                          "And brighter still a little lower down the bump",
                          "Where the bump leans away from the light, the sphere is dark",
                          "On the bump's rim, the turned normal is made unit length again",
                          "Where the blended N and the flat triangle part, T is made square to N"}) {
        CHECK(In(Sphere, std::string("title ") + t + "\n"));
    }
    CHECK(In(Sphere, "region 124 130 128 148 mean 0.432 0.470") && 128 - 124 == 4 && 148 - 130 == 18);
    CHECK(Count(Sphere, "\npixel ") == 4 && Count(Sphere, "\nregion ") == 1);
    CHECK(Says("Its five checks are the sphere's cases of Step 12: four read a pixel of the bump, and the fifth the mean "
               "brightness of a strip of 4 by 18 pixels."));
    // the practice names each of the sphere's cases: the bump's sides, the rim, the strip
    CHECK(Says("**the bump's rim on that sphere**") && Says("**a strip of that sphere**") && Says("**the low-poly sphere**"));
    CHECK(Terminal(82, 97));
    for (const char* l : {"tbn        5 of 5 passing", "no det     1 of 5 passing", "assumed    0 of 5 passing",
                          "tn.y flip  0 of 5 passing", "no GS      4 of 5 passing", "cross      5 of 5 passing",
                          "no norm    4 of 5 passing"}) {
        CHECK(In(MakeLines(91, 97), l));
    }
    CHECK(In(MakeLines(89, 89), "0.441     0.044     0.327     0.327     0.422     0.441"));
    // Deeper: the range, 2.2 levels of mean brightness, 1.6 of red, 5 levels to 0.422
    CHECK(Near(0.4408 - 0.432, 0.009, 0.0005) && Near((0.4408 - 0.432) * 255, 2.2, 0.1));
    CHECK(Near((0.9 + 0.5 + 0.3) / 3 / 0.9, 1 / 1.6, 0.01));   // the mean of r, g, b is 0.63 of r in this orange
    CHECK(Near((0.4408 - 0.4218) * 255, 5, 0.2));
    CHECK(Says("The strip's range, 0.432 to 0.470, reaches 0.009 below the 0.441 measured here: about 2.2 levels of mean "
               "brightness, each about 1.6 levels of red in this strip. A missing Gram–Schmidt darkens it by about 5 such "
               "levels, to 0.422."));
    for (const char* c : {"the answer, bias -1 ", "the answer, bias -0.5 ", "the answer, bias +0.5 ", "the answer, bias +1 ",
                          "the answer, level 0 ", "the answer, coarse derivatives ", "the answer, fine derivatives "}) {
        const size_t at = Levels.find(std::string(c));
        const size_t sph = Levels.find("lesson33-sphere.spec", at);
        CHECK(at != std::string::npos && In(Levels.substr(sph, 80), "5 of 5") && In(Levels.substr(sph, 80), "strip 0.4408"));
    }
    CHECK(In(ReadFile(L + "33/turn/levels.py"), Br("texture(u_tex, v_uv, @b:.2f#)")) &&
          In(ReadFile(L + "33/turn/levels.py"), "textureLod(u_tex, v_uv, 0.0)"));
    CHECK(In(StepOf("29", 6), "A *bias* is a number added to it"));
    // the page's commands, typed (commands.out): the plane 7 of 7, the sphere 5 of 5, both pictures drawn
    CHECK(In(Commands, "> shadertool.bat --file yours.frag --check shader-specs/lesson33.spec --verbose\n"
                       "  Lesson 33 · Tangent space and normal mapping\n  7 of 7 passing\n  exit code 0\n"));
    CHECK(In(Commands, "> shadertool.bat --file yours.frag --check shader-specs/lesson33-sphere.spec --verbose\n"
                       "  Lesson 33 · Tangent space and normal mapping, on the low-poly sphere\n  5 of 5 passing\n  exit code 0\n"));
    CHECK(Count(Commands, "exit code 0\n") == 4);
    CHECK(In(Commands, "sphere.png: 256 x 256; the same picture as Step 7's first sphere: yes"));
    CHECK(In(Commands, "low.png: 256 x 256"));
    // only lesson33.spec records: "lesson T33" gives lesson 0, which WriteRecord skips; the heading drops the first letter
    CHECK(In(Spec, "\nlesson L33 Tangent space and normal mapping\n") &&
          In(Sphere, "\nlesson T33 Tangent space and normal mapping, on the low-poly sphere\n"));
    CHECK(In(StMain, "r.lesson = std::atoi(id.c_str() + (!id.empty() && (id[0] == 'L' || id[0] == 'l') ? 1 : 0));"));
    CHECK(std::atoi("T33") == 0 && std::atoi("33") == 33);
    CHECK(In(ReadFile(C + "tools/course/Progress.hpp"), "if (dir.empty() || r.lesson <= 0) return false;"));
    CHECK(In(ReadFile(C + "shadertool/src/ShaderCheck.cpp"),
             "spec.lessonId.size() > 1 ? spec.lessonId.c_str() + 1 : spec.lessonId.c_str(),"));
    CHECK(Says("Only `lesson33.spec` records its result on the course's progress page. `lesson33-sphere.spec` prints a "
               "heading that also starts \"Lesson 33\", and records nothing"));
    // the two headings differ (commands.out above); "done when" is said once, in Step 12
    CHECK(!In(Flat, "same heading") && Count(Flat, "done when") + Count(Flat, "Done when") == 1);
    // At work: glTF's sentence on MikkTSpace
    CHECK(Quoted("When tangents are not specified and the material has a normal texture, the tangent vectors are "
                 "calculated using the default MikkTSpace algorithms with the vertex positions, normals (specified or "
                 "generated as mentioned above), and texture coordinates associated with the normal texture."));
    CHECK(Says("\"When tangents are not specified and the material has a normal texture, the tangent vectors are "
               "calculated using the default MikkTSpace algorithms with the vertex positions, normals (specified or "
               "generated as mentioned above), and texture coordinates associated with the normal texture\""));
}

TRACE(byhand_other_lessons)
{
    CHECK(In(StepOf("03", 4), "blends every output of the vertex shader"));
    CHECK(In(StepOf("09", 4), "The blended normal is short") || In(StepOf("09", 4), "is shorter than 1"));
    CHECK(In(StepOf("27", 1), "texture(u_tex, uv)") || In(StepOf("27", 1), "`texture(u_tex, uv)`"));
    CHECK(In(StepOf("27", 1), "A *texel* is one element of an image"));
    CHECK(In(Fold(ReadFile(L + "49/lesson.md")), "## Step 1 · A format names its bytes"));
    CHECK(In(Fold(ReadFile(L + "46/lesson.md")), "sRGB"));
    CHECK(In(Fold(ReadFile(L + "29/lesson.md")), "An image's *mip levels* are its full picture, level 0, and its "
                                                  "halvings, each half the width and height of the one"));
    CHECK(Says("(Lesson 29: level 0 is the map at full size, and each level after it half the width and height of the "
               "one before)"));
    CHECK(In(StepOf("07", 4), "`dFdx(v)`") && In(StepOf("07", 4), "Plain `dFdx`, `dFdy` and `fwidth` may be fine or coarse"));
    // Lesson 34 uses the frame the other way round
    CHECK(In(Fold(ReadFile(L + "34/lesson.md")), "Lesson 33 turned the map's normal out of tangent space with `mat3(T, B, N) * tn`."));
    // the warm-up's fixit is 32a, shown here
    CHECK(In(Page, "@fixit 32a\n"));
}
