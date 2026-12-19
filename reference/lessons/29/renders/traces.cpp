// Lesson 29's checks for maintainer/tools/traces.py 29. A shader lesson: its code blocks are GLSL, a formula and shell commands,
// which renders/variants.py lists in NOT_CODE (the simulation, measure29.py, claims.py and turn/variants.py run them).
// What this file checks:
//   byhand_blocks_are_the_files: Step 9's given lines and Step 12's answer are, character for character, the answer
//     shaders/step-12.frag, split before its main; Step 13's commands name the two specs.
//   the other byhand_ traces: every number the page works out, from the page's own formulas; every measured number it
//     quotes, found in the run that measured it (make.out, claims.out, turn/lambda_range.out, turn/variants.out,
//     turn/snap.out, the two specs); every quoted passage, found in quotes.excerpt.txt; and every claim about another
//     lesson, found in the step it names.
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
    std::ifstream f(path);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
bool In(const std::string& out, const std::string& text) { return out.find(text) != std::string::npos; }

std::vector<std::string> PageBlocks()
{
    std::vector<std::string> blocks;
    std::istringstream md(ReadFile(L + "29/lesson.md"));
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

// Whitespace and asciidoc markup folded, so a quotation can be found across the source's line breaks.
std::string Fold(std::string t)
{
    const std::pair<std::string, std::string> marks[] = {{"code:", ""}, {"pname:", ""}, {"must:", "must"},
                                                         {"may:", "may"}, {"sname:", ""}};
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
const std::string QuotesRaw = ReadFile(L + "29/renders/quotes.excerpt.txt");
const std::string Quotes = Fold(QuotesRaw);
bool Quoted(const std::string& q) { return In(Quotes, Fold(q)); }
// one passage of the excerpt, from its "== source:lines" heading to the next
std::string Passage(const std::string& head)
{
    size_t a = QuotesRaw.find("== " + head);
    if (a == std::string::npos) return "";
    size_t b = QuotesRaw.find("\n\n== ", a + 1);
    return QuotesRaw.substr(a, b == std::string::npos ? std::string::npos : b - a);
}

const std::string Page = ReadFile(L + "29/lesson.md");
const std::string Fold_Page = Fold(Page);
bool OnPage(const std::string& text) { return In(Fold_Page, Fold(text)); }
const std::string Make = ReadFile(L + "29/renders/make.out");
const std::string Claims = ReadFile(L + "29/renders/claims.out");
const std::string Variants = ReadFile(L + "29/turn/variants.out");
const std::string Lambda = ReadFile(L + "29/turn/lambda_range.out");
const std::string Snap = ReadFile(L + "29/turn/snap.out");
const std::string Answer = ReadFile(L + "29/shaders/step-12.frag");
const std::string Spec = ReadFile(C + "shader-specs/lesson29.spec");
const std::string Wide = ReadFile(C + "shader-specs/lesson29-wide.spec");

// The lines of make.out, numbered from 1 as @terminal numbers them.
std::string MakeLines(int first, int last)
{
    std::istringstream s(Make);
    std::string line, out;
    for (int n = 1; std::getline(s, line); ++n)
        if (n >= first && n <= last) out += line + "\n";
    return out;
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
    return md.substr(a, std::min(b, c) - a);
}
// The text of one step of this page, from its heading to the next.
std::string Step(int step) { return StepOf("29", step); }

// FloorUv, as Step 9 gives it, at the centre of pixel (col, row) of a 256 by 256 picture: the coordinate uv.
struct V2 { double x, y; };
V2 FloorUv(double col, double row)
{
    const double px = (col + 0.5) / 256.0 * 2.0 - 1.0, py = (row + 0.5) / 256.0 * 2.0 - 1.0;
    const double below = py + 0.1;
    const double depth = 1.0 / std::max(below, 0.02);
    return {px * depth * 0.25, depth * 0.25};
}
double Below(int row) { return (row + 0.5) / 256.0 * 2.0 - 1.0 + 0.1; }
double Depth(int row) { return 1.0 / std::max(Below(row), 0.02); }
V2 Texels(int col, int row, double w = 64, double h = 64) { V2 u = FloorUv(col, row); return {u.x * w, u.y * h}; }
double Len(V2 v) { return std::sqrt(v.x * v.x + v.y * v.y); }
V2 Sub(V2 a, V2 b) { return {a.x - b.x, a.y - b.y}; }
bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }

// A variant's section of turn/variants.out, its first and second counts, and the grey it gives at one pixel.
std::string Section(const std::string& name)
{
    size_t at = Variants.find("== " + name + "\n");
    if (at == std::string::npos) return "";
    size_t end = Variants.find("\n== ", at + 1);
    return Variants.substr(at, end == std::string::npos ? std::string::npos : end - at);
}
std::pair<int, int> Counts(const std::string& name)
{
    std::smatch m;
    const std::string s = Section(name);
    if (!std::regex_search(s, m, std::regex("(\\d+) of 16 passing;  wide: (\\d) of 1 passing"))) return {-1, -1};
    return {std::stoi(m[1]), std::stoi(m[2])};
}
int Grey(const std::string& name, int x, int y)
{
    std::smatch m;
    const std::string s = Section(name);
    const std::string key = "(" + std::to_string(x) + ", " + std::to_string(y) + ") ";
    size_t at = s.find(key);
    if (at == std::string::npos) return -1;
    return std::stoi(s.substr(at + key.size()));
}
int Wide160(const std::string& name)
{
    std::smatch m;
    const std::string s = Section(name);
    if (!std::regex_search(s, m, std::regex("wide: \\d of 1 passing, \\(128, 160\\) (\\d+)"))) return -1;
    return std::stoi(m[1]);
}
int Failed(const std::string& name) // how many FAILED lines
{
    const std::string s = Section(name);
    int n = 0;
    for (size_t at = 0; (at = s.find("FAILED", at)) != std::string::npos; ++at) ++n;
    return n;
}
std::string FailedList(const std::string& name)
{
    std::istringstream s(Section(name));
    std::string line, out;
    while (std::getline(s, line))
        if (In(line, "FAILED")) out += line + "\n";
    return out;
}
std::string Differ(const std::string& name)
{
    std::smatch m;
    const std::string s = Section(name);
    if (!std::regex_search(s, m, std::regex("against the answer's picture: (\\d+) of 65536 pixels differ, by at most (\\d+)")))
        return "";
    return std::string(m[1]) + " " + std::string(m[2]);
}
// GPU lambda at one pixel from lambda_range.out
double GpuLambda(int x, int y)
{
    std::smatch m;
    const std::string key = "pixel \\(" + std::to_string(x) + ", " + std::to_string(y) + "\\): (-?[0-9.]+)";
    if (!std::regex_search(Lambda, m, std::regex(key))) return 1e9;
    return std::stod(m[1]);
}
// The spec's pixel checks: x, y, grey (red channel), tolerance
struct PixelCheck { int x, y, r, g, b, tol; };
std::vector<PixelCheck> PixelChecks(const std::string& spec)
{
    std::vector<PixelCheck> v;
    std::regex re("pixel (\\d+) (\\d+) rgb (\\d+) (\\d+) (\\d+) tol (\\d+)");
    for (std::sregex_iterator i(spec.begin(), spec.end(), re), e; i != e; ++i)
        v.push_back({std::stoi((*i)[1]), std::stoi((*i)[2]), std::stoi((*i)[3]), std::stoi((*i)[4]), std::stoi((*i)[5]),
                     std::stoi((*i)[6])});
    return v;
}
int CountLines(const std::string& spec, const std::string& start)
{
    std::istringstream s(spec);
    std::string line;
    int n = 0;
    while (std::getline(s, line))
        if (line.rfind(start, 0) == 0) ++n;
    return n;
}
} // namespace

TRACE(byhand_blocks_are_the_files)
{
    const size_t cut = Answer.find("\nvoid main()");
    CHECK(cut != std::string::npos);
    CHECK(HasBlock(Answer.substr(0, cut)));                       // Step 9: the declarations and FloorUv
    CHECK(HasBlock(Answer.substr(cut)));                          // Step 12's answer: main, to the end
    CHECK(PageBlocks().size() == 4);                              // those two, Step 10's formula, Step 13's commands
    CHECK(In(Answer, ReadFile(L + "29/renders/floor.glsl")));     // FloorUv is the function measure29.py draws with
    CHECK(In(ReadFile(L + "29/renders/measure29.py"), "(HERE / 'floor.glsl').read_text()"));
    CHECK(In(ReadFile(L + "29/sim/summary.json"), "\"passing\": 16"));
    CHECK(HasBlock("shadertool.bat --file yours.frag --check shader-specs/lesson29.spec --verbose\n"
                   "shadertool.bat --file yours.frag --check shader-specs/lesson29-wide.spec --verbose\n"));
    CHECK(!Spec.empty() && !Wide.empty());
    // claims.py types those two commands into a command prompt, as printed, on the answer: 16 of 16 and 1 of 1, exit 0
    CHECK(In(Claims, "> shadertool.bat --file yours.frag --check shader-specs/lesson29.spec --verbose\n  16 of 16 passing.\n"
                     "  exit code 0\n"));
    CHECK(In(Claims, "> shadertool.bat --file yours.frag --check shader-specs/lesson29-wide.spec --verbose\n  1 of 1 passing.\n"
                     "  exit code 0\n"));
    CHECK(In(ReadFile(L + "29/renders/claims.py"), "'shadertool.bat --file yours.frag --check shader-specs/lesson29.spec --verbose'"));
    // the shipped make.out is the same run
    CHECK(ReadFile(C + "lessons/renders/29/make.out") == Make);
    // every image the page shows exists
    for (const char* im : {"29-floor-levels.png", "29-floor-mip-nearest.png", "29-floor-mip-linear.png",
                           "29-floor-bias-minus1.png", "29-floor-bias-plus1.png", "29-lambda.png"})
        CHECK(!ReadFile(C + "lessons/images/" + im).empty());
}

TRACE(byhand_step1_levels)
{
    const std::string s = Step(1);
    // a 16 by 16 image: 16, 8, 4, 2, 1, five levels; 230 - 30 = 200 steps
    int n = 0;
    for (int side = 16; side >= 1; side /= 2) ++n;
    CHECK(n == 5);
    CHECK(230 - 30 == 200);
    // checks.png: 64 a side, two greys, squares of 4 texels (claims.out section 3)
    CHECK(In(Claims, "checks.png: 64 x 64 texels; colours: rgb(30, 30, 30): 2048, rgb(230, 230, 230): 2048"));
    CHECK(In(Claims, "    row 0, run lengths: 4 4 4 4 4 4 4 4 4 4 4 4 4 4 4 4\n    column 0, run lengths: 4 4 4 4 4 4 4 4 4 4 4 4 4 4 4 4\n"));
    // 4 texels of level 0 is one texel of level 2: 2^2 = 4
    CHECK((1 << 2) == 4);
    // shadertool's chain: each level a blit of the one before, with a linear filter, one level's barrier at a time
    const std::string st = ReadFile(C + "shadertool/src/shadertool.cpp");
    CHECK(In(st, "// One-shot command buffer: copy, then build the mip chain by blitting."));
    CHECK(In(st, "blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, level - 1, 0, 1};"));
    CHECK(In(st, "blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, level, 0, 1};"));
    CHECK(In(st, "1, &blit, VK_FILTER_LINEAR);"));
    CHECK(In(st, "            level - 1, 1);"));            // transition_for_upload of one level, before and after its blit
    // make.out 1-9: the levels along the first row
    const std::string lv = MakeLines(1, 9);
    CHECK(In(lv, "level 0 (64 x 64): 230 230 230 230  30  30  30  30"));
    CHECK(In(lv, "level 1 (32 x 32): 230 230  30  30 230 230  30  30"));
    CHECK(In(lv, "level 2 (16 x 16): 230  30 230  30"));
    CHECK(In(lv, "level 3 ( 8 x  8): 130 130 130 130 130 130 130 130"));
    CHECK(In(lv, "level 6 ( 1 x  1): 130"));
    CHECK((230 + 30) / 2 == 130);
    // seven levels for 64: MipLevelCount's rule, the image itself plus one per halving of the longer side
    int levels = 1;
    for (int side = 64; side > 1; side /= 2) ++levels;
    CHECK(levels == 7);
    // a third more: 1 + 1/4 + 1/16 + ... = 4/3; the seven levels of 64 x 64, 5461 texels against 4096
    int texels = 0;
    for (int side = 64; side >= 1; side /= 2) texels += side * side;
    CHECK(texels == 5461 && Near(texels / 4096.0, 4.0 / 3.0, 0.001));
    CHECK(Near(1.0 / (1.0 - 0.25), 4.0 / 3.0, 1e-12));
    // Deeper: --strict, validation layer 1.4.357, the GPU
    CHECK(In(ReadFile(L + "29/renders/measure29.py"), "'--headless', '--strict'"));
    CHECK(In(ReadFile(L + "29/renders/measure29.py"), "'shadertool.bat'") &&
          In(ReadFile(L + "29/renders/measure29.py"), "'VK_LOADER_DEBUG': 'layer'"));
    CHECK(In(ReadFile("C:/VulkanSDK/1.4.357.0/Bin/VkLayer_khronos_validation.json"), "\"api_version\": \"1.4.357\""));
    // the machine: lavapipe on Windows 11 (claims.out's device line); glslang 16.4.0; no Linux on the page
    CHECK(In(s, "Every measurement in this lesson is from the course's software GPU, Mesa's lavapipe on Windows 11,\n"
                "`llvmpipe (LLVM 21.1.7, 256 bits)` (Lesson 02, Step 5)"));
    CHECK(In(Claims, " deviceName = llvmpipe (LLVM 21.1.7, 256 bits)\n") && In(Claims, "Glslang Version: 11:16.4.0"));
    CHECK(!In(Page, "Linux") && !std::regex_search(Page, std::regex("\\.sh\\b")) && !In(Page, "./shadertool"));
    CHECK(In(ReadFile(C + "shadertool/src/main.cpp"), "--strict               exit non-zero if any validation error occurred"));
    CHECK(In(Snap, "lavapipe: llvmpipe, Vulkan 1.4.318"));
    // the Deeper box's Vulkan version, as the device reports it (vulkaninfo's apiVersion, in claims.out)
    CHECK(In(s, "The GPU reports Vulkan 1.4.318 (`lessons/renders/29/claims.out`).") &&
          In(Claims, "\n apiVersion = 1.4.318 (4211006)\n"));
    CHECK(In(Claims, "deviceName = llvmpipe"));
    CHECK(In(s, "@terminal renders/make.out 1-9"));
    // review G13: make.out records the layer, and that shadertool loaded it in all 18 renders
    CHECK(In(Make, "== the validation layer of the runs above\n  VK_LAYER_KHRONOS_validation 1.4.357, "
                   "VkLayer_khronos_validation.json (the Vulkan SDK's)\n"));
    CHECK(In(Make, "  renders: 18, of which shadertool ran without the validation layer: 0; all with --strict"));
    CHECK(In(ReadFile(C + "shadertool/src/main.cpp"), "validation layers not installed; continuing without"));
    // texel centre (Lesson 27, Step 1) and the four centres of a linear filter (Lesson 28, Step 3)
    CHECK(In(StepOf("27", 1), "is at (i + 0.5)/8"));
    CHECK(In(StepOf("28", 3), "four centres around the coordinate"));
}

TRACE(byhand_step2_lambda)
{
    // m_ux = |ds/dx| x w_base, and rho_max = max(rho_x, rho_y)
    CHECK(In(QuotesRaw, "[eq]#m~ux~ = {vert}{partial}s/{partial}x{vert} {times} w~base~#"));
    CHECK(In(QuotesRaw, "[eq]#{rho}~max~ = max({rho}~x~, {rho}~y~)#"));
    CHECK(In(QuotesRaw, "\\log_2 \\left ( \\frac{\\rho_{max}}{\\eta} \\right ) & \\text{otherwise}"));
    // the figure says the same stages
    const std::string d = ReadFile(L + "29/diagrams.py");
    CHECK(In(d, "m_ux = |∂s/∂x| × w_base") && In(d, "ρ_max = the larger of ρ_x and ρ_y") && In(d, "λ_base = log2(ρ_max)"));
    // log2 4 = 2; lambda 0, 1, 2 at 1, 2, 4
    CHECK(std::log2(4.0) == 2.0 && 2 * 2 == 4);
    CHECK(std::log2(1.0) == 0.0 && std::log2(2.0) == 1.0);
    // magnified at lambda 0 and below
    CHECK(Quoted("If [eq]#{lambda}# is less than or equal to zero, the texture is said to be _magnified_"));
    CHECK(In(Fold(StepOf("28", 7)), "If λ is less than or equal to zero, the texture is said to be magnified"));
    // anisotropic: several samples along the squeezed direction (Lesson 28, Step 9)
    CHECK(In(Fold(StepOf("28", 9)), "reads several samples along the squeezed direction"));
}

TRACE(byhand_step3_gpu)
{
    // the specification's bounds: max(m_ux, m_vx) <= f_x <= sqrt2 (m_ux + m_vx)
    CHECK(In(QuotesRaw, "\\max(|m_{ux}|, |m_{vx}|, |m_{wx}|) \\leq f_{x}\n\\leq \\sqrt{2} (|m_{ux}| + |m_{vx}| + |m_{wx}|) \\\\"));
    // the approximation rises with each magnitude, without jumps: continuous and monotonically increasing
    CHECK(Quoted("f_x \\text{\\ is\\ continuous\\ and\\ monotonically\\ increasing\\ in\\ each\\ of\\ } m_{ux}, m_{vx}"));
    // the blend fraction is snapped to the mipmap precision bits
    CHECK(Quoted("[eq]#{delta}# is the fractional value, quantized to the number of <<limits-mipmapPrecisionBits, mipmap precision bits>>"));
    // review N1: against the length L, the larger component is at least L / sqrt2 (half a level below) and sqrt2
    // times the sum is at most 2 L (a whole level above); both bounds are reached, by (1, 1) and (1, 1)
    double worstBelow = 0, worstAbove = 0;
    for (int i = 0; i <= 1000; ++i) {
        const double a = i / 1000.0, b = 1.0 - a, len = std::sqrt(a * a + b * b);
        worstBelow = std::max(worstBelow, std::log2(len) - std::log2(std::max(a, b)));
        worstAbove = std::max(worstAbove, std::log2(std::sqrt(2.0) * (a + b)) - std::log2(len));
    }
    CHECK(Near(worstBelow, 0.5, 1e-9) && Near(worstAbove, 1.0, 1e-9));
    CHECK(Near(std::sqrt(2.0) * (1 + 1), 2 * Len({1, 1}), 1e-12) && Near(std::max(1.0, 1.0), Len({1, 1}) / std::sqrt(2.0), 1e-12));
    // review N2: this step's runs give no bias (measure29.py's lambda shader calls textureQueryLod with no bias, and
    // measure29.py's renders pass none to the sampler); Step 6's biases are other runs
    CHECK(In(ReadFile(L + "29/renders/measure29.py"), "float gpu = textureQueryLod(u_tex, uv).y;"));
    CHECK(!In(ReadFile(L + "29/renders/measure29.py"), "--lod-bias"));
    CHECK(!In(ReadFile(C + "shadertool/src/main.cpp"), "mipLodBias") && !In(ReadFile(C + "shadertool/src/shadertool.cpp"), "mipLodBias"));
    // rows 124 to 255 (make.out 11)
    CHECK(In(MakeLines(11, 11), "rows 124 to 255"));
    // .x the level, .y lambda (GLSL); lambda' is lambda_base plus the biases, then clamped to the range
    CHECK(In(Passage("GLSL 4.50 rev 7, pdftotext -layout:7919"), "that would be accessed in the x"));
    CHECK(In(Passage("GLSL 4.50 rev 7, pdftotext -layout:7919"), "in the y component of the return"));
    CHECK(Quoted("\\lambda'(x,y) & = \\lambda_{base} + \\mathbin{clamp}(sampler.bias + shaderOp.bias,-maxSamplerLodBias,maxSamplerLodBias)"));
    CHECK(Quoted("lod_{min}, & \\lambda' < lod_{min}"));
    // make.out 10-14
    const std::string m = MakeLines(10, 14);
    CHECK(In(m, "GPU - by length: at most 0.011"));
    CHECK(In(m, "GPU - by max:    at most 0.50"));
    // 0.011 within 1/64 = 0.0156, "0.016"
    CHECK(0.011 < 1.0 / 64.0 && Near(1.0 / 64.0, 0.016, 0.0005));
    // a change of (1, 1): length sqrt2, larger component 1, log2 sqrt2 = 0.5
    CHECK(Near(Len({1, 1}), std::sqrt(2.0), 1e-12) && Near(std::log2(std::sqrt(2.0)), 0.5, 1e-12));
    // Deeper: the precision quote; 6 on this GPU; 2^6 = 64; 4 core, 6 for Vulkan 1.4
    CHECK(Quoted("The LOD must be computed with mipmapPrecisionBits of accuracy."));
    CHECK(In(Claims, "mipmapPrecisionBits = 6") && (1 << 6) == 64);
    CHECK(In(QuotesRaw, "| pname:mipmapPrecisionBits                  | - | 4 ({core}) +\n"
                        "                                                   6 ({limit2022}, {limit1_4})  | min"));
    CHECK(In(QuotesRaw, ":core: Vulkan Core") && In(QuotesRaw, ":limit1_4: Vulkan 1.4"));
    // the order of OpImageQueryLod's two numbers, in three versions
    CHECK(In(Passage("Vulkan-Docs v1.4.357 chapters/textures.adoc:3885"), "The return value is the vector [eq]#({lambda}', d~l~ - level~base~)#."));
    CHECK(In(Passage("Vulkan-Docs v1.3.275 chapters/textures.adoc:4098"), "The return value is the vector [eq]#({lambda}', d~l~)#."));
    CHECK(In(Passage("Vulkan-Docs v1.4.359 chapters/textures.adoc:3885"), "The return value is the vector [eq]#(d~l~ - level~base~, {lambda}')#."));
    CHECK(In(Passage("Vulkan-Docs v1.4.357 chapters/textures.adoc:3885"), "code:OpImageQueryLod returns the LOD parameters"));
    // the GLSL phrases the box quotes, each as it stands in the two-column table
    const std::string g = Passage("GLSL 4.50 rev 7, pdftotext -layout:7919");
    CHECK(In(g, "Returns the mipmap array(s)") && In(g, "that would be accessed in the x") && In(g, "component of the return value."));
    CHECK(In(g, "Returns the computed level of") && In(g, "detail relative to the base level") && In(g, "in the y component of the return"));
    // measured order: x the level (make.out 23), y lambda (lod.frag and measure29.py compare .y with the formula)
    CHECK(In(Make, "(textureQueryLod(...).x, the level accessed)"));
    CHECK(In(ReadFile(L + "29/renders/measure29.py"), "float gpu = textureQueryLod(u_tex, uv).y;"));
}

TRACE(byhand_step4_levels)
{
    const std::string m = MakeLines(23, 25);
    CHECK(In(m, "at column 128, row:     250   200   170   160   150   140   132   126   120   116"));
    CHECK(In(m, "level:                 0.00  0.00  0.00  0.00  0.69  1.63  2.70  3.89  5.93  2.64"));
    // rows 115 to 117: below is above 0 and under 0.02, so the depth is held at 50; row 114 is sky, row 118 is not held
    for (int row = 115; row <= 117; ++row) CHECK(Below(row) > 0.0 && Below(row) < 0.02 && Depth(row) == 50.0);
    CHECK(Below(114) <= 0.0 && Depth(114) == 50.0);
    CHECK(Below(118) >= 0.02 && Depth(118) < 50.0);
    // so the change down is 0 in the quads of rows 114-115 and 116-117 (each quad is rows 2k and 2k + 1)
    CHECK(Texels(128, 116).y == Texels(128, 117).y && Texels(128, 114).y == Texels(128, 115).y);
    // measured: 768 floor pixels, rows 115 to 117, where the change down is 0, 3 rows of 256
    CHECK(In(Make, "768 where the change down is 0 (rows 115 to 117, where FloorUv holds the distance)") && 3 * 256 == 768);
    // the change across alone: 16 x 50 x 2/256 = 6.25 texels, log2 6.25 = 2.64, the measured level
    const double across = Texels(129, 116).x - Texels(128, 116).x;
    CHECK(Near(across, 6.25, 1e-9) && Near(std::log2(across), 2.64, 0.005));
    CHECK(In(Lambda, "row 116: column 128   2.64"));
    // with mipmap mode nearest the level is rounded: d_l = nearest(d')
    CHECK(In(QuotesRaw, "    nearest(d'),  & \\text{mipmapMode is VK\\_SAMPLER\\_MIPMAP\\_MODE\\_NEAREST} \\\\"));
}

TRACE(byhand_step5_mipmode)
{
    // SetMipmapMode, linear by default, in Lesson 26, Step 22's code
    CHECK(In(ReadFile(C + "frg/include/Resources/Sampler.hpp"), "SamplerBuilder& SetMipmapMode(MipmapMode mode);   ///< linear (the default)"));
    const std::string s26 = ReadFile(L + "26/answer/src/Resources/Sampler.cpp");
    const size_t a = s26.find("//@@ step 22"), b = s26.find("//@@ end", a), f = s26.find("SamplerBuilder::SetMipmapMode");
    CHECK(a != std::string::npos && f > a && f < b);
    CHECK(In(StepOf("26", 22), "Linear filters and mipmapping"));
    // standard deviation: 100 for half 230 and half 30, 0 for all equal
    const double mean = (230.0 + 30.0) / 2.0;
    CHECK(mean == 130.0 && std::sqrt(((230 - mean) * (230 - mean) + (30 - mean) * (30 - mean)) / 2.0) == 100.0);
    // make.out 17-20, the bands and their lambda
    const std::string m = MakeLines(17, 20);
    CHECK(In(m, "rows 130 to 137 (lambda 2.1 to 3.5) and of rows 142 to 154 (lambda 0.3 to 1.9)"));
    CHECK(In(m, "mip-nearest  rows 130-137   13.9   rows 142-154   60.3"));
    CHECK(In(m, "mip-linear   rows 130-137   10.9   rows 142-154   59.6"));
    // the far band holds where levels 2 and 3 meet: lambda 2.1 to 3.5 crosses 2.5 (nearest) and 3
    CHECK(2.1 < 2.5 && 3.5 > 3.0);
    // levels 0, 1 and 2 hold squares (make.out 3-5); nearest of 1.3 is level 1; the line at 2.5
    CHECK(In(MakeLines(5, 5), "230  30 230  30"));
    CHECK(std::lround(1.3) == 1 && std::fabs(1.3 - 1) < std::fabs(1.3 - 2));
    // the blend figure: 0.7 and 0.3 at lambda 1.3
    CHECK(Near(1.3 - 1.0, 0.3, 1e-12) && In(ReadFile(L + "29/diagrams.py"), "70% and 30%"));
}

TRACE(byhand_step6_bias)
{
    const std::string m = MakeLines(21, 22);
    CHECK(In(m, "bias-minus1  rows 130-137   40.2   rows 142-154   77.3"));
    CHECK(In(m, "bias-plus1   rows 130-137    0.0   rows 142-154   33.0"));
    // 2.1 + 1 = 3.1; from level 3 on, every texel 130
    CHECK(Near(2.1 + 1.0, 3.1, 1e-12) && In(MakeLines(6, 9), "level 3 ( 8 x  8): 130"));
    // the caption: below -1, plus 1 is still below 0, level 0
    CHECK(-1.0 + 1.0 <= 0.0);
    // the shader's bias is texture()'s third argument (measure29.py), the sampler's setters exist
    CHECK(In(ReadFile(L + "29/renders/measure29.py"), "b = f', {bias}.0' if bias else ''"));
    const std::string hpp = ReadFile(C + "frg/include/Resources/Sampler.hpp");
    CHECK(In(hpp, "SamplerBuilder& SetLodBias(float bias);") && In(hpp, "SamplerBuilder& SetLodRange(float minLod, float maxLod);"));
    // Deeper: the formula, 16 on this GPU, the VUID, the FSR quotes, the min-LOD feature and extension
    CHECK(In(Claims, "maxSamplerLodBias = 16"));
    CHECK(Quoted("[[VUID-VkSamplerCreateInfo-mipLodBias-01069]] The absolute value of mipLodBias must be less than or equal to VkPhysicalDeviceLimits::maxSamplerLodBias"));
    CHECK(In(QuotesRaw, "Applying a negative mipmap biasing will typically generate an upscaled image with better texture detail."));
    CHECK(In(QuotesRaw, "mipBias = log2(renderResolution/displayResolution) - 1.0;"));
    CHECK(In(QuotesRaw, "Sub-pixel jittering should be applied to your application's projection matrix."));
    CHECK(Quoted("shaderResourceMinLod specifies whether image operations specifying the minimum resource LOD are supported in shader code."));
    CHECK(In(QuotesRaw, "ifdef::VK_EXT_image_view_min_lod[]"));
    // Lesson 76's shader reads at the larger of the wanted level and the finest that has arrived
    CHECK(In(ReadFile(L + "76/lesson.md"), "reads the texture at the larger of that and the finest level that has arrived"));
    CHECK(In(StepOf("03", 6), "VUID"));
    // SetLodBias and SetLodRange are Lesson 26, Step 22's code
    const std::string s26 = ReadFile(L + "26/answer/src/Resources/Sampler.cpp");
    const size_t a = s26.find("//@@ step 22"), b = s26.find("//@@ end", a);
    for (const char* f : {"SamplerBuilder::SetLodBias", "SamplerBuilder::SetLodRange"}) {
        const size_t at = s26.find(f);
        CHECK(at > a && at < b);
    }
}

TRACE(byhand_step7_by_hand)
{
    // textureLod: lambda_base becomes the shader's Lod; the bias and the range still apply after it
    CHECK(In(QuotesRaw, "shaderOp.Lod                                    & \\text{(from optional SPIR-V operand)}"));
    const std::string m = MakeLines(15, 16);
    CHECK(In(m, "3909 of 65536 pixels differ, by at most 4 in a channel, all in rows 132 to 167"));
    // at the nine pixels the checks read, texture() and the answer differ by at most 1
    int most = 0;
    for (const auto& p : PixelChecks(Spec)) {
        const int a = Grey("the answer", p.x, p.y), t = Grey("texture(), the GPU choosing", p.x, p.y);
        CHECK(a >= 0 && t >= 0);
        most = std::max(most, std::abs(a - t));
    }
    CHECK(most == 1);
    // make.out 26-28: the change across is the larger only in rows 115 to 117 and 242 to 255
    const std::string a = MakeLines(26, 28);
    CHECK(In(a, "the change across larger: 1760; of those, 768 where the change down is 0 (rows 115 to 117"));
    CHECK(In(a, "and 992 in rows 242 to 255"));
    // no pixel the first set reads is in those rows
    for (const auto& p : PixelChecks(Spec)) CHECK(!(p.y >= 115 && p.y <= 117) && p.y < 242);
    // the bottom rows read level 0: lambda below 0 there (row 255: -3.12, largest -2.76)
    CHECK(In(Lambda, "row 255: column 128  -3.12   largest in the row  -2.76"));
    // dFdy alone passes the first set, fails the second
    CHECK(Counts("the change down alone") == std::make_pair(16, 0));
    // Deeper: 4 brightness steps at (232, 144) and (52, 134) from texture()'s; within 5; at most 3 from the centres now
    CHECK(In(Snap, "old centres (texture() here), within 3               196          58         158          53          56         203    215"));
    CHECK(In(Snap, "fraction to 4 bits, up; store up                     195          62         155") && 62 - 58 == 4);
    CHECK(In(Snap, "fraction to 4 bits, nearest; store down              194          58         154") && 158 - 154 == 4);
    CHECK(In(Snap, "furthest from an old centre: 4; furthest from a centre now: 3"));
    CHECK(In(Snap, "(248, 158)  (232, 144)   (52, 134)"));
    // the second set's pixel blends two levels too: its emulated values run 215 to 217 around 216, within 5
    CHECK(In(Snap, "and at (128, 160) of lesson29-wide.spec") && In(Snap, "centres now, within 5                                197          60         157          55          57         202    216"));
    CHECK(In(Snap, "fraction to 4 bits, down; store nearest              199          58         159          53          54         204    217"));
    CHECK(In(Wide, "The pixel blends two mip levels"));
    int five = 0;
    for (const auto& p : PixelChecks(Spec)) five += p.tol == 5;
    CHECK(five == 6);
}

TRACE(byhand_step8_neighbours)
{
    // above the horizon below <= 0; just under it the real distance 1 / below is more than 50, rising
    CHECK(Below(114) <= 0.0);
    for (int row = 115; row <= 117; ++row) CHECK(1.0 / Below(row) > 50.0);
    CHECK(1.0 / Below(115) > 1.0 / Below(116) && 1.0 / Below(116) > 1.0 / Below(117));
    CHECK(1.0 / Below(115) > 400.0);                                   // "to over 400 in row 115"
    // the spec's why for the no-if check says what Step 8 and Lesson 07, Step 6 say: every pixel of the triangle
    CHECK(In(Spec, "must run where every pixel of the triangle takes the same path (Lesson 29, Step 8)"));
    CHECK(!In(Spec, "every pixel of the quad"));
    CHECK(In(Answer, "float depth = 1.0 / max(below, 0.02);") && Near(1.0 / 0.02, 50.0, 1e-12));
    // the answer has no if, and picks the colour at the end
    CHECK(!In(Answer, "if (") && In(Answer, "out_color = isFloor ? floorColour : vec4(0.35, 0.55, 0.85, 1.0);"));
}

TRACE(byhand_step9_task)
{
    // the first set: 256 by 256, checks.png, nine pixels (eight of the floor and the sky's row 114), seven code checks
    CHECK(In(Spec, "render size 256 256 time 0.0 geometry quad texture checks.png filter linear"));
    CHECK(PixelChecks(Spec).size() == 9);
    CHECK(CountLines(Spec, "requires ") + CountLines(Spec, "forbids ") == 7);
    CHECK(In(Spec, "pixel 128 114 rgb 89 140 217 tol 2"));
    // the second set: checks-256x4.png, one pixel
    CHECK(In(Wide, "texture checks-256x4.png filter linear") && PixelChecks(Wide).size() == 1);
    CHECK(In(Claims, "checks-256x4.png: 256 x 4 texels; colours: rgb(30, 30, 30): 512, rgb(230, 230, 230): 512"));
    CHECK(In(Claims, "checks-256x4.png: 256 x 4 texels") && In(Claims, "    column 0, run lengths: 4\n"));
    // on 256 by 4 the position moves further across than down at (128, 160): across 256 x du, down 4 x dv
    const V2 here = Texels(128, 160, 256, 4), right = Texels(129, 160, 256, 4), below = Texels(128, 161, 256, 4);
    CHECK(Len(Sub(right, here)) > Len(Sub(below, here)));
    // Lesson 27, Step 9's declarations: the four lines, and its push-constant block after them
    const std::string s27 = StepOf("27", 9);
    CHECK(In(s27, "#version 450\nlayout(location = 0) in vec2 v_uv;\nlayout(location = 0) out vec4 out_color;\n"
                  "layout(set = 0, binding = 0) uniform sampler2D u_tex;\n\nlayout(push_constant) uniform PC"));
    CHECK(In(s27, "`v_uv` is `shadertool`'s coordinate at location 0") && In(s27, "binding 0"));
    CHECK(In(s27, "Lesson 04, Step 1's push-constant block"));
    // claims.py's block is Lesson 27's, word for word; with it the checks pass too
    const std::string sh = ReadFile(L + "29/renders/claims.py");
    const size_t a = sh.find("layout(push_constant) uniform PC"), b = sh.find("} pc;", a);
    CHECK(a != std::string::npos && b != std::string::npos && In(s27, sh.substr(a, b + 5 - a)));
    const size_t five = Claims.find("== 5.");
    CHECK(five != std::string::npos);
    const std::string with = Claims.substr(five);
    CHECK(In(with, "push-constant blocks in yours.frag: 1"));
    CHECK(In(with, "lesson29.spec --verbose\n  16 of 16 passing.") && In(with, "lesson29-wide.spec --verbose\n  1 of 1 passing."));
    // the answer has none
    CHECK(!In(Answer, "push_constant"));
    // C10's fact, in Lesson 04, Step 1, with its reason: the byte each member starts at
    CHECK(In(StepOf("04", 1), "push"));
    CHECK(In(Fold(StepOf("04", 1)), "The shader finds each one by the byte it starts at, not by its name"));
    CHECK(In(Fold(StepOf("04", 1)), "The members after it could be left out"));
    // location (Lesson 03, Step 3), descriptor with its set and binding (Lesson 17, Step 7), SPIR-V (Lesson 17, Step 2)
    CHECK(In(StepOf("03", 3), "layout(location = 0) out vec4 out_color;"));
    CHECK(In(ReadFile(C + "../maintainer/briefs/TERMS.md"), "- **location** (locations) · Lesson 03, Step 3"));
    CHECK(In(StepOf("17", 7), "found by the shader at a set number and a binding number"));
    CHECK(In(StepOf("17", 2), "The binary form a shader is compiled to for Vulkan"));
}

TRACE(byhand_step10_level)
{
    // the table: rho 144 to 204 in rows 118 and 119 (2^7.17 to 2^7.67); lambda about -3 at the bottom, 7.7, 2.6
    CHECK(In(Lambda, "row 118: column 128   7.17   largest in the row   7.67   smallest   7.17"));
    CHECK(In(Lambda, "row 119: column 128   7.17   largest in the row   7.67   smallest   7.17"));
    CHECK(std::lround(std::pow(2.0, 7.17)) == 144 && std::lround(std::pow(2.0, 7.67)) == 204);
    CHECK(In(Lambda, "smallest -3.12 at (72, 254)"));
    for (int row = 115; row <= 117; ++row) CHECK(In(Lambda, "row " + std::to_string(row) + ": column 128   2.64"));
    // under 1 close up, dozens near the horizon (row 124: 4.42 to 4.92, 21 to 30)
    CHECK(In(Lambda, "row 255: column 128  -3.12") && std::pow(2.0, -2.76) < 1.0);
    CHECK(In(Lambda, "row 124: column 128   4.42   largest in the row   4.92") && std::pow(2.0, 4.42) > 20.0);
    // uv moves 64 times less
    CHECK(In(Claims, "checks.png: 64 x 64"));
    // GLSL on log2
    CHECK(In(Passage("GLSL 4.50 rev 7, pdftotext -layout:7069"), "genType log2 (genType x)"));
    CHECK(In(Passage("GLSL 4.50 rev 7, pdftotext -layout:7069"), "Results are undefined if x <= 0."));
    // on this floor rho is never 0: in rows 115 to 117 the change across is 6.25 texels
    CHECK(Len(Sub(Texels(1, 116), Texels(0, 116))) > 0.0);
    // the chain is levels 0 to 6
    CHECK(In(MakeLines(9, 9), "level 6"));
    // the horizon in two places, the same 0.1
    CHECK(In(Answer, "float below = p.y + 0.1;") && In(Answer, "bool isFloor = v_uv.y * 2.0 - 1.0 + 0.1 > 0.0;"));
    // textureSize: Lesson 27, Step 6; length: Lesson 04, Step 5
    CHECK(In(StepOf("27", 6), "`textureSize(u_tex, 0)` gives the size of level 0 in texels"));
    CHECK(In(StepOf("04", 5), "`length(v)`"));
    // fixit 29a cites Step 10 for "the larger of the two"
    CHECK(In(Step(10), "**The larger of the two.**"));
}

TRACE(byhand_step11_questions)
{
    // Q1: rho = 4, lambda 2; no log2 reads level 4; the smaller, log2 1 = 0
    CHECK(std::log2(std::max(1.0, 4.0)) == 2.0 && std::log2(1.0) == 0.0);
    // Q2: lengths 1 and sqrt 8; lambda 1.5; larger component 2 gives 1.0; the sum 3.828 gives 1.94
    CHECK(Near(std::sqrt(8.0), 2.828, 0.0005) && Near(std::log2(std::sqrt(8.0)), 1.5, 1e-12));
    CHECK(std::log2(2.0) == 1.0);
    CHECK(Near(1.0 + std::sqrt(8.0), 3.828, 0.0005) && Near(std::log2(1.0 + std::sqrt(8.0)), 1.94, 0.005));
    CHECK(Counts("the larger component, not the length").first == 10 && Counts("the two lengths added").first == 10);
    CHECK(Failed("the larger component, not the length") == 6 && Failed("the two lengths added") == 6);
    // Q3: log2 64 = 6; 3.88 - 6 = -2.12, 7.67 - 6 = 1.67; rows 118 to 121 hold lambda above 6, row 122 does not
    CHECK(std::log2(64.0) == 6.0);
    CHECK(In(Lambda, "row 126: column 128   3.88") && Near(3.88 - 6, -2.1, 0.05) && Near(7.67 - 6, 1.7, 0.05));
    CHECK(In(Lambda, "row 120: column 128   5.94   largest in the row   6.44"));
    CHECK(In(Lambda, "row 121: column 128   5.94   largest in the row   6.44"));
    CHECK(In(Lambda, "row 122: column 128   5.08   largest in the row   5.58"));
    CHECK(Counts("derivatives of uv, not of the texel position") == Counts("level 0 everywhere"));
    CHECK(FailedList("derivatives of uv, not of the texel position") == FailedList("level 0 everywhere"));
    CHECK(Failed("level 0 everywhere") == 7);
    CHECK(In(Variants, "== level_0_everywhere against derivatives_of_uv_not_of_the_texel_position, the whole picture\n"
                       "  657 of 65536 pixels differ, by at most 82, in rows 118 to 121"));
    // Q4: pixel (64, 140), next down (64, 141), next across (65, 140)
    const double px = (64 + 0.5) / 256 * 2 - 1, py = (140 + 0.5) / 256 * 2 - 1;
    CHECK(Near(px, -0.49609, 0.000005) && Near(py, 0.09766, 0.000005));
    CHECK(Near(py + 0.1, 0.19766, 0.000005) && Near(1.0 / (py + 0.1), 5.0593, 0.00005));
    const V2 p0 = Texels(64, 140), pd = Texels(64, 141), pa = Texels(65, 140);
    CHECK(Near(p0.x, -40.158, 0.0005) && Near(p0.y, 80.949, 0.0005));
    CHECK(Near(Below(141), 0.20547, 0.000005) && Near(Depth(141), 4.8669, 0.00005));
    CHECK(Near(pd.x, -38.631, 0.0005) && Near(pd.y, 77.871, 0.0005));
    CHECK(Near((65 + 0.5) / 256 * 2 - 1, -0.48828, 0.000005) && Near(pa.x, -39.526, 0.0005) && Near(pa.y, 80.949, 0.0005));
    const V2 down = Sub(pd, p0), across = Sub(pa, p0);
    CHECK(Near(down.x, 1.527, 0.0005) && Near(down.y, -3.078, 0.0005) && Near(Len(down), 3.436, 0.0005));
    CHECK(Near(across.x, 0.632, 0.0005) && across.y == 0.0 && Near(Len(across), 0.632, 0.0005));
    CHECK(Near(std::log2(Len(down)), 1.78, 0.005) && Near(GpuLambda(64, 140), 1.78, 1e-9));
    CHECK(Near(std::log2(std::fabs(down.y)), 1.62, 0.005));                     // the larger component
    CHECK(Near(1.78 - 1.62, 1.0 / 6.0, 0.01));                                  // a sixth of a level
    CHECK(Near(std::log2(Len(across)), -0.66, 0.005) && std::fabs(down.y) > 3.0);
    CHECK(Near(std::log2(Len(down) / 64.0), -4.22, 0.005));                     // from uv's derivatives
    CHECK(Near(Len(down), 3.44, 0.005));                                         // without log2
    CHECK(Near(std::log2(Len(down) + Len(across)), 2.02, 0.005));               // the two lengths added
    // the fixit in Lesson 30 is 29a, about which derivative a level must suit
    CHECK(In(ReadFile(L + "30/lesson.md"), "@fixit 29a"));
    CHECK(In(ReadFile(L + "../fixits/29a/page.md"), "Step 11's first and fourth questions"));
    // Q5: 1.63: 0.37 of level 1, 0.63 of level 2; nearest reads level 2; 1.13 blends 0.87 of level 1
    CHECK(Near(1.63 - 1, 0.63, 1e-12) && Near(1 - 0.63, 0.37, 1e-12) && std::lround(1.63) == 2);
    CHECK(Near(1 - (1.13 - 1), 0.87, 1e-12) && Near(1.63 - 0.5, 1.13, 1e-12));
    // Q6: row 115's below 0.00234; row 114's -0.00547; the top edge -0.0016; no 0.1: sky down to row 127
    CHECK(Near(115.5 / 128 - 1, -0.09766, 0.000005) && Near(Below(115), 0.00234, 0.000005));
    CHECK(Near(Below(114), -0.00547, 0.000005));
    CHECK(Near(115.0 / 128 - 1 + 0.1, -0.0016, 0.00005));
    CHECK((127 + 0.5) / 128 - 1 <= 0.0 && (128 + 0.5) / 128 - 1 > 0.0);
    CHECK(Grey("the horizon in the middle, no + 0.1", 128, 126) == 89);
    CHECK(Grey("no sky", 128, 114) == 130);
    CHECK(In(Spec, "title Just above the horizon, the sky") && In(Spec, "title At the horizon, the average"));
    // each answer and tolerance is the page's
    CHECK(OnPage("@question 2 0.05") && OnPage("@question 1.5 0.02") && OnPage("@question 6 0.05"));
    CHECK(OnPage("@question 1.78 0.03") && OnPage("@question 0.63 0.01") && OnPage("@question 0.0023 0.0004"));
}

TRACE(byhand_step12_practice)
{
    // the sky's colour: (0.35, 0.55, 0.85) is rgb(89, 140, 217)
    CHECK(std::lround(0.35 * 255) == 89 && std::lround(0.55 * 255) == 140 && std::lround(0.85 * 255) == 217);
    // the tolerances: 3 close up and at the horizon, 5 at the six blends, 2 the sky; the wide one 5
    for (const auto& p : PixelChecks(Spec)) {
        const bool three = (p.x == 128 && (p.y == 240 || p.y == 126));
        const bool sky = (p.x == 128 && p.y == 114);
        CHECK(p.tol == (three ? 3 : sky ? 2 : 5));
    }
    CHECK(PixelChecks(Wide).size() == 1 && PixelChecks(Wide)[0].x == 128 && PixelChecks(Wide)[0].y == 160 &&
          PixelChecks(Wide)[0].r == 216 && PixelChecks(Wide)[0].tol == 5);
    // the checks list: lambda at each pixel (lambda_range.out)
    CHECK(GpuLambda(128, 240) < 0);
    CHECK(GpuLambda(248, 158) > 0 && GpuLambda(248, 158) < 2 && GpuLambda(232, 144) > 0 && GpuLambda(232, 144) < 2);
    CHECK(Near(GpuLambda(52, 134), 2.6, 0.05) && GpuLambda(128, 126) > 3);
    CHECK(Grey("the answer", 36, 156) < 100 && Grey("the answer", 16, 146) < 100 && Grey("the answer", 8, 146) > 150);
    CHECK(Grey("the answer", 128, 126) == 130);
    // the change down is diagonal at (248, 158) too: the larger component gives 0.094 there, the length 0.552
    CHECK(In(ReadFile(L + "29/turn/questions.out"), "check pixel (248, 158) " "\x7b'length': 0.552, 'maxcomp': 0.094"));
    CHECK(Grey("the larger component, not the length", 248, 158) == 224 && Grey("the answer", 248, 158) == 195);
    // 16 checks in the first set, 1 in the second; the answer passes both
    CHECK(PixelChecks(Spec).size() + CountLines(Spec, "requires ") + CountLines(Spec, "forbids ") == 16);
    CHECK(Counts("the answer") == std::make_pair(16, 1));
    // the answer's SPIR-V: OpSelect, no branch (claims.out section 2)
    CHECK(In(Claims, "  OpSelect: 1\n  OpBranchConditional: 0\n"));
    CHECK(In(Claims, "  OpImageSampleExplicitLod: 1\n  OpImageSampleImplicitLod: 0\n  OpImageQueryLod: 0\n  OpDPdx: 1\n  OpDPdy: 1\n"));
    CHECK(In(Claims, "  Log2: 1\n"));
    // Step 7's comparison is this arithmetic: measure29.py's shader works lambda as the answer does
    const std::string m = ReadFile(L + "29/renders/measure29.py");
    CHECK(In(m, "float lambda = log2(max(length(dx), length(dy)));") && In(m, "vec4 floorColour = textureLod(u_tex, uv, lambda);"));
    CHECK(In(m, "vec2 dx = dFdx(uv * size), dy = dFdy(uv * size);"));
    CHECK(Differ("texture(), the GPU choosing") == "3909 4");
    // the measured mistakes
    CHECK(Counts("level 0 everywhere") == std::make_pair(9, 0) && Grey("level 0 everywhere", 128, 126) == 30);
    CHECK(In(FailedList("level 0 everywhere"), "At the right, a little way off") &&
          In(FailedList("level 0 everywhere"), "At the horizon, the average") &&
          !In(FailedList("level 0 everywhere"), "Close up"));
    CHECK(Counts("derivatives of uv, not of the texel position") == std::make_pair(9, 0));
    CHECK(Counts("the smaller of the two lengths") == std::make_pair(9, 0));
    CHECK(Counts("the change across alone") == std::make_pair(9, 1));
    CHECK(In(Variants, "== the_smaller_of_the_two_lengths against the_change_across_alone, the whole picture\n  0 of 65536 pixels differ"));
    CHECK(Grey("the smaller of the two lengths", 128, 126) == 45 && Grey("the change across alone", 128, 126) == 45);
    CHECK(Counts("the change down alone") == std::make_pair(16, 0) && Differ("the change down alone") == "0 0");
    CHECK(Wide160("the change down alone") == 230 && Wide160("the answer") == 215);
    CHECK(Counts("the larger component, not the length") == std::make_pair(10, 1));
    CHECK(Grey("the larger component, not the length", 232, 144) == 40 && Grey("the answer", 232, 144) == 59);
    CHECK(!In(FailedList("the larger component, not the length"), "Close up") &&
          !In(FailedList("the larger component, not the length"), "At the horizon"));
    CHECK(Counts("the two lengths added") == std::make_pair(10, 1) && Grey("the two lengths added", 232, 144) == 71);
    CHECK(FailedList("the two lengths added") == FailedList("the larger component, not the length"));
    CHECK(Counts("rho itself, no log2") == std::make_pair(9, 0) && Failed("rho itself, no log2") == 7);
    CHECK(In(FailedList("rho itself, no log2"), "Lambda is a log2"));
    CHECK(Counts("log(rho) / log(2.0) in place of log2") == std::make_pair(15, 1));
    CHECK(Differ("log(rho) / log(2.0) in place of log2") == "0 0" && In(FailedList("log(rho) / log(2.0) in place of log2"), "Lambda is a log2"));
    CHECK(Counts("dFdxFine and dFdyFine") == std::make_pair(14, 1) && Differ("dFdxFine and dFdyFine") == "0 0");
    CHECK(In(FailedList("dFdxFine and dFdyFine"), "The change across is measured") && In(FailedList("dFdxFine and dFdyFine"), "And the change down"));
    CHECK(Counts("texture(), the GPU choosing") == std::make_pair(14, 1));
    CHECK(Counts("textureGrad with the derivatives of uv, and no lambda") == std::make_pair(15, 1));
    CHECK(Differ("textureGrad with the derivatives of uv, and no lambda") == "0 0");
    CHECK(FailedList("textureGrad with the derivatives of uv, and no lambda") == "  FAILED  Lambda is a log2\n");
    CHECK(Counts("textureQueryLod for lambda") == std::make_pair(14, 1));
    CHECK(Counts("an if around the sample") == std::make_pair(15, 1) && Differ("an if around the sample") == "0 0");
    CHECK(In(FailedList("an if around the sample"), "No if"));
    CHECK(Counts("no sky") == std::make_pair(15, 1) && Counts("the horizon in the middle, no + 0.1") == std::make_pair(15, 1));
    CHECK(Counts("a guard: log2(max(rho, 1e-6))") == std::make_pair(16, 1) && Differ("a guard: log2(max(rho, 1e-6))") == "0 0");
    // the if variant puts the derivatives and the sample inside the if, the sky in its else
    const std::string iff = ReadFile(L + "29/turn/variants/an_if_around_the_sample.frag");
    CHECK(In(iff, "if (") && In(iff, "else") && In(iff, "dFdx"));
}

TRACE(byhand_step13_checks)
{
    // the @tests rows are the spec's titles, in its order
    std::vector<std::string> titles;
    std::istringstream s(Spec);
    for (std::string line; std::getline(s, line);)
        if (line.rfind("title ", 0) == 0) titles.push_back(line.substr(6));
    CHECK(titles.size() == 16);
    size_t at = Page.find("@tests\n");
    CHECK(at != std::string::npos);
    for (const auto& t : titles) {
        const size_t next = Page.find("\n" + t + " | ", at);
        CHECK(next != std::string::npos);
        at = next;
    }
    // the wide set: 216 within 5
    CHECK(In(Wide, "pixel 128 160 rgb 216 216 216 tol 5"));
    // Going deeper: eta, log2(rho_max / eta), N = ceil(eta); squeezed four times, two levels sharper
    CHECK(In(QuotesRaw, "[eq]#{eta} = min({rho}~max~/{rho}~min~, max~Aniso~)#"));
    CHECK(In(QuotesRaw, "[eq]#N = {lceil}{eta}{rceil}#"));
    CHECK(std::log2(4.0) == 2.0 && std::ceil(4.0) == 4.0);
    CHECK(In(Fold(StepOf("28", 9)), "the squares last a little closer to the horizon"));
    CHECK(In(QuotesRaw, "An implementation may: round [eq]#N# up to the nearest supported sampling\nrate."));
    CHECK(In(QuotesRaw, "The particular scheme for anisotropic texture filtering is\nimplementation-dependent."));
    // At work: the bounds of Step 3
    CHECK(In(QuotesRaw, "\\leq \\sqrt{2} (|m_{ux}| + |m_{vx}| + |m_{wx}|)"));
}

TRACE(byhand_other_lessons)
{
    // Step 1's five words, each in the step it is cited from
    CHECK(In(StepOf("26", 1), "a texel is one element of an image, as") && In(StepOf("26", 1), "A 16 x 16 image has five: 16, 8, 4, 2, 1"));
    CHECK(In(StepOf("27", 1), "`texture(u_tex, uv)` reads it at `uv`") && In(StepOf("27", 1), "whatever the image's size"));
    CHECK(In(StepOf("26", 10), "It holds no image data") && In(StepOf("26", 10), "how mip levels blend"));
    CHECK(In(StepOf("26", 10), "Linear blends the nearest four"));
    CHECK(In(StepOf("28", 1), "*nearest* takes the one texel the coordinate lies in") && In(StepOf("28", 1), "*linear* blends"));
    CHECK(In(StepOf("28", 1), "A *level* is one of the 256 values"));
    CHECK(In(StepOf("07", 4), "if `v` is 0.30 at P0 and 0.34 at P1, its derivative across is 0.04"));
    CHECK(In(StepOf("07", 4), "two by two neighbouring pixels"));
    // Lesson 28's floor and its noise; standard deviation; mipmap mode, lambda, magnified; anisotropy
    CHECK(In(StepOf("28", 7), "checks.png") && In(StepOf("28", 7), "*magnified*") && In(StepOf("28", 7), "*level of detail*"));
    CHECK(In(StepOf("28", 7), "*mipmap mode*"));
    CHECK(In(StepOf("28", 8), "noise near the horizon") && In(StepOf("28", 8), "A filter of one texel, or of four"));
    CHECK(In(StepOf("28", 8), "*standard deviation*"));
    CHECK(In(StepOf("28", 9), "Anisotropic filtering"));
    // Lesson 26: MipLevelCount (Step 12), barrier (Step 2), TransitionImage's range form (Step 14), SamplerBuilder (22)
    CHECK(In(StepOf("26", 12), "MipLevelCount"));
    CHECK(In(StepOf("26", 2), "A barrier says what must wait for what"));
    CHECK(In(StepOf("26", 14), "level 2 alone") && In(StepOf("26", 14), "TransitionImage"));
    CHECK(In(StepOf("26", 22), "SamplerBuilder"));
    // Lesson 48's RecordMipChain; Lesson 02, Step 5's lavapipe; Lesson 10, Step 5's validation layer
    CHECK(In(StepOf("48", 14), "RecordMipChain"));
    CHECK(In(StepOf("02", 5), "lavapipe"));
    CHECK(In(StepOf("10", 5), "validation layer"));
    // Lesson 27, Step 1: (s, t)
    CHECK(In(StepOf("27", 1), "calls them (s, t)"));
    // Lesson 07, Step 6: the rule, texture() undefined, the Deeper box on textureLod and textureGrad
    CHECK(In(Fold(StepOf("07", 6)), "must run where every pixel of the triangle takes the same path"));
    CHECK(In(StepOf("07", 6), "its result is undefined") && In(StepOf("07", 6), "`textureLod` (you give the level) and `textureGrad`"));
    // Lesson 12, Step 5: OpBranchConditional and the ternary's OpSelect
    CHECK(In(StepOf("12", 5), "OpBranchConditional") && In(StepOf("12", 5), "`OpSelect` picks one of two values"));
    CHECK(In(StepOf("12", 5), "The ternary, with two plain values, became `OpSelect`"));
    // Lesson 03, Step 8: max; Lesson 04, Step 1: the push-constant block
    CHECK(In(StepOf("03", 8), "`min` and `max`"));
    CHECK(In(StepOf("04", 1), "push_constant"));
    // the fixit of the warm-up is Lesson 28's, about a half-size copy
    CHECK(In(ReadFile(L + "../fixits/28a/page.md"), "half-size copy"));
    // Lessons 30 and 31, as Where this shows up next names them
    CHECK(In(ReadFile(L + "30/lesson.md"), "the pools they come from"));
    // Lesson 31 writes buffers, images and samplers: its table of what each write carries (4 Dec: 31's rewrite)
    CHECK(In(ReadFile(L + "31/lesson.md"), "| uniform or storage buffer | `pBufferInfo` | a buffer, an offset, a range") &&
          In(ReadFile(L + "31/lesson.md"), "| sampler, sampled image, storage image, combined image sampler | `pImageInfo` |"));
    CHECK(In(ReadFile(L + "76/lesson.md"), "title: Residency and streaming"));
}
