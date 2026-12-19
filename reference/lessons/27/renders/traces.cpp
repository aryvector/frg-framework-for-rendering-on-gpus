// Lesson 27's checks for maintainer/tools/traces.py 27. A shader lesson: its code blocks are GLSL, a formula and shell commands,
// which renders/variants.py lists in NOT_CODE (the simulation, measure27.py and turn/variants.py render and run them).
// What this file checks:
//   byhand_blocks_are_the_files: Step 9's declarations and Step 12's answer are, character for character, the answer
//     shaders/step-12.frag, split at its first comment.
//   the other byhand_ traces: every number the page works out, from the page's own formulas; every measured number it
//     quotes, found in the run that measured it (make.out, claims.out, turn/variants.out, turn/questions.out, the two
//     specs); every quoted passage, found in quotes.excerpt.txt; and every claim about another lesson, found in it.
#include "trace_support.hpp"

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <map>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

namespace {
const std::string L = FRGP_REPO "/reference/lessons/";
const std::string C = FRGP_REPO "/course/";
const std::string VkCore = "C:/VulkanSDK/1.4.357.0/Include/vulkan/vulkan_core.h";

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
    std::istringstream md(ReadFile(L + "27/lesson.md"));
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
                                                         {"undefined:", "undefined"}, {"may:", "may"}};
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
const std::string Quotes = Fold(ReadFile(L + "27/renders/quotes.excerpt.txt"));
bool Quoted(const std::string& q) { return In(Quotes, Fold(q)); }

const std::string Page = ReadFile(L + "27/lesson.md");
const std::string Make = ReadFile(L + "27/renders/make.out");
const std::string Claims = ReadFile(L + "27/renders/claims.out");
const std::string Variants = ReadFile(L + "27/turn/variants.out");
const std::string Questions = ReadFile(L + "27/turn/questions.out");
const std::string Spec = ReadFile(C + "shader-specs/lesson27.spec");
const std::string Far = ReadFile(C + "shader-specs/lesson27-far.spec");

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
std::string StepOf(const std::string& lesson, int step, const std::string& file = "lesson.md")
{
    const std::string md = ReadFile(L + lesson + "/" + file);
    const std::string head = "## Step " + std::to_string(step) + " ";
    size_t a = md.find("\n" + head);
    if (a == std::string::npos) return "";
    size_t b = md.find("\n## Step ", a + 1);
    size_t c = md.find("\n# ", a + 1);
    return md.substr(a, std::min(b, c) - a);
}

// The page's wrap, as Steps 4, 7 and 10 give it in words.
int Floor(double x) { return static_cast<int>(std::floor(x)); }
int Rem(int i, int n) { return static_cast<int>(static_cast<uint32_t>(std::abs(i)) % static_cast<uint32_t>(n)); }
int Repeat(int i, int n) { int r = Rem(i, n); return (i < 0 && r != 0) ? n - r : r; }
int Mirror(int a) { return a >= 0 ? a : -(1 + a); }
int MirroredRepeat(int i, int n) { return (n - 1) - Mirror(Repeat(i, 2 * n) - n); }
int Clamp(int i, int lo, int hi) { return std::min(std::max(i, lo), hi); }
// the mathematician's mod, by its definition: the r in 0 to n - 1 with i = n q + r
int MathMod(int i, int n) { for (int r = 0; r < n; ++r) if ((i - r) % n == 0) return r; return -1; }
// the wrong versions the page names
int WrapA(int i, int n) { return i < 0 ? i + n : i % n; }
int WrapB(int i, int n) { return i < 0 ? -(1 + i) : (i >= n ? 2 * n - 1 - i : i); }
int NoGuard(int i, int n) { return i < 0 ? n - Rem(i, n) : Rem(i, n); }
int NotTurned(int i, int n) { return Mirror(Repeat(i, 2 * n) - n); }
int AbsMirror(int i, int n) { return (n - 1) - std::abs(Repeat(i, 2 * n) - n); }

double Coord(int px, double time) { return (px + 0.5) / 240.0 * 3.0 - 1.0 - time; }

// The passing counts of one variant in turn/variants.out: "== name", then its two spec lines.
std::pair<int, int> Counts(const std::string& name)
{
    size_t at = Variants.find("== " + name + "\n");
    if (at == std::string::npos) return {-1, -1};
    std::smatch m;
    std::string rest = Variants.substr(at);
    int a = -1, b = -1;
    if (std::regex_search(rest, m, std::regex("lesson27\\.spec: (\\d+) of 16 passing"))) a = std::stoi(m[1]);
    if (std::regex_search(rest, m, std::regex("lesson27-far\\.spec: (\\d+) of 4 passing"))) b = std::stoi(m[1]);
    return {a, b};
}
std::string Section(const std::string& name)
{
    size_t at = Variants.find("== " + name + "\n");
    if (at == std::string::npos) return "";
    size_t end = Variants.find("\n== ", at + 1);
    return Variants.substr(at, end == std::string::npos ? std::string::npos : end - at);
}
} // namespace

TRACE(byhand_blocks_are_the_files)
{
    const std::string answer = ReadFile(L + "27/shaders/step-12.frag");
    const size_t cut = answer.find("// i mod n");
    CHECK(cut != std::string::npos);
    CHECK(HasBlock(answer.substr(0, cut)));                      // Step 9: the declarations
    CHECK(HasBlock(answer.substr(cut)));                         // Step 12's answer: the rest, to the end
    CHECK(PageBlocks().size() == 4);                             // those two, Step 10's formula, Step 13's commands
    CHECK(In(ReadFile(L + "27/turn/variants.py"), "REF = (H.parent / 'shaders' / 'step-12.frag').read_text()"));
    CHECK(In(ReadFile(L + "27/sim/summary.json"), "\"passing\": 16"));
    // Step 13's two commands, each spec named as it is in shader-specs/
    CHECK(HasBlock("shadertool.bat --file yours.frag --check shader-specs/lesson27.spec --verbose\n"
                   "shadertool.bat --file yours.frag --check shader-specs/lesson27-far.spec --verbose\n"));
    CHECK(!Spec.empty() && !Far.empty());
}

TRACE(byhand_step1_coordinate)
{
    // texel (3, 0) of texels.png: rgb(16 + 32 i, 16 + 32 j, 96)
    CHECK(16 + 32 * 3 == 112 && 16 + 32 * 0 == 16);
    CHECK(Floor(0.3 * 8) == 2 && std::fabs(0.3 * 8 - 2.4) < 1e-12);
    CHECK(8 * 8 == 64);
    // centre of texel i at (i + 0.5) / 8; texel i covers i/8 to (i + 1)/8, so the centre lies in texel i
    for (int i = 0; i < 8; ++i) CHECK(Floor((i + 0.5) / 8.0 * 8.0) == i);
    // @terminal 14-16: nearest at s = k/8: each edge goes to the texel on its right; k = 8 differs by mode
    const std::string edges = MakeLines(14, 16);
    for (int k = 0; k < 8; ++k) {
        CHECK(In(edges, "k=" + std::to_string(k) + ": " + std::to_string(k)));
    }
    CHECK(In(MakeLines(15, 15), "k=8: 0") && In(MakeLines(16, 16), "k=8: 7"));
    // the colour rule of both textures
    CHECK(In(Spec, "rgb(16 + 32 i, 16 + 32 j, 96)") && In(Far, "rgb(16 + 32 i, 16 + 32 j, 96)"));
    CHECK(In(ReadFile(L + "27/turn/make_textures.py"), "(16 + 32 * i, 16 + 32 * j, 96, 255)"));
    // the machine: lavapipe on Windows 11, the device vulkaninfo names (claims.out)
    CHECK(In(Page, "Mesa's lavapipe on Windows 11, `llvmpipe (LLVM 21.1.7, 256 bits)`"));
    CHECK(In(Claims, " deviceName = llvmpipe (LLVM 21.1.7, 256 bits)\n"));
    CHECK(In(Claims, "Glslang Version: 11:16.4.0"));
    // Windows only: no Linux command or word left on the page
    CHECK(!In(Page, "Linux") && !std::regex_search(Page, std::regex("\\.sh\\b")) && !In(Page, "./shadertool"));
    // Deeper: --strict, validation layer 1.4.357 (measure27.py passes --strict and names the layer the loader loaded,
    // through shadertool.bat; the SDK's manifest says 1.4.357)
    const std::string measure = ReadFile(L + "27/renders/measure27.py");
    CHECK(In(measure, "'--strict'") && In(measure, "'shadertool.bat'") && In(measure, "'VK_LOADER_DEBUG': 'layer'"));
    CHECK(In(ReadFile("C:/VulkanSDK/1.4.357.0/Bin/VkLayer_khronos_validation.json"), "\"api_version\": \"1.4.357\""));
    CHECK(ReadFile(C + "lessons/renders/27/make.out") == Make);   // the shipped copy is the same run
    // each output's last line names the layer; no --check run reported a validation error
    CHECK(In(MakeLines(54, 54), "== validation layer: 1.4.357"));
    CHECK(In(Variants, "== validation layer: 1.4.357") && !In(Variants, "without validation errors"));
    // Deeper: three scripts, and which made what; claims.py draws nothing (no shadertool), it asks vulkaninfo, reads
    // shadertool's source and compiles the answer
    CHECK(In(Page, "Three of the maintainer's scripts (not in your copy) made every number on this page: `measure27.py`, "
                   "whose output is\n`make.out`; `claims.py`, whose output is `claims.out`; and `turn/variants.py`"));
    CHECK(In(Page, "`claims.py` draws nothing: it asks\n`vulkaninfo`, reads `shadertool`'s source and compiles the answer."));
    // every picture the two drawing scripts read: --strict renders, or --check runs
    CHECK(In(Page, "Every picture\n`measure27.py` and `turn/variants.py` read was drawn with `shadertool --strict`"));
    CHECK(In(ReadFile(L + "27/turn/variants.py"), "'--check'"));
    {
        const std::string claimsPy = ReadFile(L + "27/renders/claims.py");
        CHECK(In(claimsPy, "['vulkaninfo']") && In(claimsPy, "'shadertool' / 'src'") && In(claimsPy, "'step-12.frag'"));
        CHECK(!In(claimsPy, "shadertool.bat") && In(ReadFile(L + "27/renders/.noship"), "\nclaims.py\n"));
    }
    CHECK(In(ReadFile(L + "27/turn/variants.py"), "'--address', 'repeat', 'mirror', '--strict'"));
    CHECK(In(ReadFile(L + "27/turn/variants.py"), "assert r.returncode == 0"));
    CHECK(In(ReadFile(C + "shadertool/src/main.cpp"), "a.title = \"The shader runs without validation errors\";"));
}

TRACE(byhand_step2_linear)
{
    const std::string lin = MakeLines(17, 23);
    CHECK(In(lin, "centre of column 0: red 16"));
    CHECK(In(lin, "edge 1/8, between 0 and 1: red 32") && (16 + 48) / 2 == 32);
    CHECK(In(lin, "centre of column 3: red 112"));
    CHECK(In(lin, "edge 4/8, between 3 and 4: red 128") && (112 + 144) / 2 == 128);
    // s = 0: repeat makes column -1 column 7 (red 240), clamp makes it column 0 (red 16)
    CHECK(Repeat(-1, 8) == 7 && Clamp(-1, 0, 7) == 0);
    CHECK(In(lin, "s = 0 exactly, repeat: red 128") && (16 + (16 + 32 * 7)) / 2 == 128);
    CHECK(In(lin, "s = 0 exactly, clamp : red 16"));
    // linear (textures.adoc): i0 = floor(u - 0.5), alpha = frac(u - 0.5), u = s x 8; i0 gets weight 1 - alpha
    auto i0 = [](double u) { return Floor(u - 0.5); };
    auto alpha = [](double u) { return (u - 0.5) - std::floor(u - 0.5); };
    CHECK(i0(0.25) == -1 && std::fabs(alpha(0.25) - 0.75) < 1e-12 && std::fabs((1 - alpha(0.25)) - 0.25) < 1e-12);
    CHECK(i0(0.5) == 0 && alpha(0.5) == 0.0);                    // at the first centre: column 0 alone
    for (double u = 0.0; u < 0.5; u += 1.0 / 64) CHECK(i0(u) == -1 && 1 - alpha(u) > 0);   // every s below 0.5/8
    // same size: the first pixel centre is the first texel's centre, s = 0.5/W, so i0 = 0 with weight 1
    for (int W : {8, 240, 1024}) CHECK(i0(0.5 / W * W) == 0 && alpha(0.5 / W * W) < 1e-9);
    // a copy that doubles the picture: its first pixel centre is s = 0.25/W, left of the first texel's centre
    CHECK(i0(0.25) == -1);
    // an enlarged copy (k times the picture, k > 1) starts at u = 0.5 / k, left of 0.5; a shrunk one (k < 1) right of it
    for (double k : {1.5, 2.0, 4.0}) CHECK(i0(0.5 / k) == -1);
    for (double k : {0.5, 0.25}) CHECK(i0(0.5 / k) >= 0);
    // Deeper: subTexelPrecisionBits 8 on the course's GPU, and 2^8 = 256
    CHECK(In(Claims, "subTexelPrecisionBits = 8"));
    CHECK((1 << 8) == 256);
    CHECK(Quoted("Sub-texel values calculated during image sampling will snap to these locations when generating the "
                 "filtered results."));
}

TRACE(byhand_step3_origin)
{
    const std::string o = MakeLines(1, 7);
    CHECK(In(o, "top-left pixel     (5, 5): texel 0,0"));
    CHECK(In(o, "bottom-left pixel  (5, 75): texel 0,7"));
    CHECK(In(o, "top-left pixel     (5, 5): texel 0,7"));        // with t turned round
    CHECK(In(o, "bottom-left pixel  (5, 75): texel 0,0"));
    // default_quad.vert: v_uv (0,0) (2,0) (0,2), gl_Position = v_uv * 2 - 1: v_uv 0 at clip -1, the top in Vulkan
    const std::string st = ReadFile(C + "shadertool/src/shadertool.cpp");
    CHECK(In(st, "v_uv = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);"));
    CHECK(In(st, "gl_Position = vec4(v_uv * 2.0 - 1.0, 0.0, 1.0);"));
    const std::string main = ReadFile(C + "shadertool/src/main.cpp");
    CHECK(In(main, "--dump-defaults <dir>") && In(main, "put(\"default_quad.vert\", default_quad_vert());"));
    // Deeper: the two quotations
    CHECK(Quoted("The first element corresponds to the lower left corner of the texture image."));
    CHECK(Quoted("The origin of the texture coordinates (0, 0) corresponds to the upper left corner of a texture image."));
}

TRACE(byhand_step4_modes)
{
    // the table is the specification's formula
    CHECK(Quoted("i \\bmod size & \\text{for repeat}"));
    CHECK(Quoted("(size - 1) - \\mathbin{mirror} ((i \\bmod (2 \\times size)) - size) & \\text{for mirrored repeat}"));
    CHECK(Quoted("\\mathbin{clamp}(i,0,size-1) & \\text{for clamp to edge}"));
    CHECK(Quoted("\\mathbin{clamp}(i,-1,size) & \\text{for clamp to border}"));
    CHECK(Quoted("\\mathbin{clamp}(\\mathbin{mirror}(i),0,size-1) & \\text{for mirror clamp to edge}"));
    CHECK(Quoted("n & \\text{for}\\ n \\geq 0 \\\\ -(1+n) & \\text{otherwise}"));
    // -1 mod 8 is 7, because -1 = 8 x (-1) + 7; mirror(-1) = 0, mirror(-2) = 1
    CHECK(MathMod(-1, 8) == 7 && 8 * (-1) + 7 == -1);
    CHECK(Mirror(-1) == 0 && Mirror(-2) == 1);
    // the measured rows: i = -8 to 15, the formula for each mode (make.out 9-13)
    std::map<std::string, std::string> rows;
    std::istringstream s(MakeLines(9, 13));
    for (std::string line; std::getline(s, line);) {
        std::istringstream w(line);
        std::string name, rest, tok;
        w >> name;
        while (w >> tok) if (tok != "|") rest += tok + " ";
        rows[name] = rest;
    }
    std::string rep, mir, cla, bor, mcl;
    for (int i = -8; i <= 15; ++i) {
        rep += std::to_string(MathMod(i, 8)) + " ";
        mir += std::to_string(7 - Mirror(MathMod(i, 16) - 8)) + " ";
        cla += std::to_string(Clamp(i, 0, 7)) + " ";
        const int b = Clamp(i, -1, 8);
        bor += (b == -1 || b == 8) ? std::string("- ") : std::to_string(b) + " ";
        mcl += std::to_string(Clamp(Mirror(i), 0, 7)) + " ";
    }
    CHECK(rows["repeat"] == rep && rows["mirror"] == mir && rows["clamp"] == cla);
    CHECK(rows["border"] == bor && rows["mirrorclamp"] == mcl);
    CHECK(3 * 8 == 24 && 240 / 24 == 10);                         // s from -1 to 2: 24 texel widths, 10 pixels each
    // the framework's AddressMode has the first four
    const std::string sampler = ReadFile(C + "frg/include/Resources/Sampler.hpp");
    CHECK(In(sampler, "enum class AddressMode { Repeat, MirroredRepeat, ClampToEdge, ClampToBorder };"));
    // Deeper: six border colours without the extension, two CUSTOM with it; mirror clamp to edge is a 1.2 feature
    const std::string vk = ReadFile(VkCore);
    int builtIn = 0;
    for (const char* c : {"FLOAT_TRANSPARENT_BLACK = 0", "INT_TRANSPARENT_BLACK = 1", "FLOAT_OPAQUE_BLACK = 2",
                          "INT_OPAQUE_BLACK = 3", "FLOAT_OPAQUE_WHITE = 4", "INT_OPAQUE_WHITE = 5"})
        builtIn += In(vk, std::string("VK_BORDER_COLOR_") + c);
    CHECK(builtIn == 6 && In(vk, "VK_BORDER_COLOR_FLOAT_CUSTOM_EXT") && !In(vk, "VK_BORDER_COLOR_INT_OPAQUE_WHITE = 6"));
    const size_t v12 = vk.find("typedef struct VkPhysicalDeviceVulkan12Features {");
    const size_t v12end = vk.find("} VkPhysicalDeviceVulkan12Features;");
    CHECK(v12 != std::string::npos && vk.find("samplerMirrorClampToEdge;", v12) < v12end);
    CHECK(In(Claims, "samplerMirrorClampToEdge = true"));
    // the clamped picture: the task drawn with clamp on both axes (turn/variants.out "clamped, not wrapped")
    CHECK(Counts("clamped, not wrapped") == std::make_pair(11, 0));
}

TRACE(byhand_step5_axes)
{
    const std::string sampler = ReadFile(C + "frg/include/Resources/Sampler.hpp");
    CHECK(In(sampler, "SamplerBuilder& SetAddressModes(AddressMode u, AddressMode v, AddressMode w);"));
    CHECK(In(sampler, "SamplerBuilder& SetAddressMode(AddressMode all);"));
    CHECK(In(sampler, "bool        compareEnable{false};"));
    CHECK(In(sampler, "VkBorderColor borderColor{VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK};"));
}

TRACE(byhand_step6_fetch)
{
    CHECK(In(MakeLines(30, 30), "textureSize(u_tex, 0): (8, 8)"));
    const std::string oob = MakeLines(31, 36);
    CHECK(In(oob, "shadertool exit 0"));
    CHECK(In(oob, "c = -1: (0, 0, 0, 0)") && In(oob, "c =  8: (0, 0, 0, 0)"));
    CHECK(In(oob, "c =  0: (16, 16, 96, 255)") && In(oob, "c =  7: (240, 16, 96, 255)"));
    // Deeper: the quotations, and the two features: present on the GPU, enabled by shadertool never
    CHECK(Quoted("Shader Out-of-Bounds Memory Access"));
    CHECK(Quoted("Applications must not execute operations that would access out of bounds memory locations unless "
                 "some form of bounds checking is enabled or behavior is otherwise explicitly defined."));
    CHECK(Quoted("The value returned by a read of an invalid texel is undefined, unless that read operation is from a "
                 "buffer resource and the robustBufferAccess feature is enabled."));
    CHECK(Quoted("fetches from images outside of the checked dimensions will return zero values"));
    CHECK(In(Claims, "robustImageAccess = true") && In(Claims, "robustImageAccess2 = true"));
    CHECK(In(Claims, "robustImageAccess: 0 lines") && In(Claims, "robustImageAccess2: 0 lines"));
    CHECK(In(Claims, "robust, any case, in src/*: 0 lines") && In(Claims, "PipelineRobustness, in src/*: 0 lines"));
    CHECK(In(ReadFile(VkCore), "typedef struct VkPipelineRobustnessCreateInfo \x7B"));
}

TRACE(byhand_step7_remainder)
{
    CHECK(Quoted("If both operands are non-negative, then the remainder is non-negative. Results are undefined if one "
                 "or both operands are negative."));
    CHECK(5 % 4 == 1);
    CHECK(In(MakeLines(25, 25), "i = -1:  i % 8 = 7"));
    CHECK(In(MakeLines(38, 38), "OpSMod %int") && In(MakeLines(39, 39), "OpFMod %float"));
    // the -9 to 9 rows: % on this GPU and the page's rule agree, and both are the mathematician's mod
    std::string rule, math;
    for (int i = -9; i <= 9; ++i) {
        char b[8];
        std::snprintf(b, sizeof b, "%4d", Repeat(i, 8)); rule += b;
        std::snprintf(b, sizeof b, "%4d", MathMod(i, 8)); math += b;
    }
    CHECK(rule == math);
    auto numbers = [](const std::string& line, const std::string& label) {
        std::string s = line.substr(line.find(label) + label.size()), o;
        std::istringstream w(s);
        for (std::string tok; w >> tok;) { char b[8]; std::snprintf(b, sizeof b, "%4d", std::stoi(tok)); o += b; }
        return o;
    };
    CHECK(numbers(MakeLines(28, 28), "i % 8") == rule);
    CHECK(numbers(MakeLines(29, 29), "Repeat") == rule);
    // worked for n = 8
    CHECK(Rem(-1, 8) == 1 && Repeat(-1, 8) == 7);
    CHECK(Rem(-8, 8) == 0 && Repeat(-8, 8) == 0);
    CHECK(Rem(-9, 8) == 1 && Repeat(-9, 8) == 7);
    // a % on int is OpSMod even when both are 0 or more: abs(i) % n fails only the OpSMod check, every pixel right
    const std::string absInt = Section("% on int: abs(i) % n");
    CHECK(Counts("% on int: abs(i) % n") == std::make_pair(15, 4));
    CHECK(In(absInt, "FAILED  No % on signed integers") && In(absInt, "pixels that differ from the answer's picture: 0 of 57600"));
    // uint: 0 to 4,294,967,295; the answer's % on uint is OpUMod, and it has no OpSMod or OpSRem
    CHECK(UINT32_MAX == 4294967295u);
    CHECK(In(Claims, "OpUMod: 1") && In(Claims, "OpSMod: 0") && In(Claims, "OpSRem: 0"));
    // the float mod: x - y floor(x / y) is in [0, y) for y > 0, in exact arithmetic (sampled)
    for (double x = -20.0; x <= 20.0; x += 0.25) {
        const double m = x - 8.0 * std::floor(x / 8.0);
        CHECK(m >= 0.0 && m < 8.0);
    }
    // Deeper quotations
    CHECK(Quoted("either operand to OpSRem and OpSMod instructions is negative the result is poison."));
    CHECK(Quoted("If the <<features-maintenance8,maintenance8>> feature is not enabled"));
    CHECK(Quoted("For the OpSRem and OpSMod instructions, if either operand is negative the result is undefined"));
    // GLSL 4.60.8's note is the right-hand column of a two-column table (pdftotext -layout): from column 44 on
    {
        const std::string raw = ReadFile(L + "27/renders/quotes.excerpt.txt");
        const size_t a = raw.find("== GLSL 4.60.8 section 8.3");
        std::istringstream s(raw.substr(a, raw.find("\n\n", a) - a));
        std::string line, right;
        std::getline(s, line);
        while (std::getline(s, line)) right += (line.size() > 44 ? line.substr(44) : std::string()) + " ";
        right = Fold(right);
        CHECK(In(right, "Note that implementations may use a cheap approximation to the remainder"));
        CHECK(In(right, "such as mod(x,x) computing x rather than 0, and can also cause the result to have a different "
                        "sign than the infinitely precise result."));
    }
    CHECK(Quoted("== GLSL 4.50 rev 7 section 8.3"));
    const size_t g450 = Quotes.find("== GLSL 4.50 rev 7 section 8.3");
    CHECK(Quotes.substr(g450, Quotes.find("==", g450 + 3) - g450).find("cheap") == std::string::npos);
    CHECK(In(Claims, "maintenance8: 0 lines"));
    // Vulkan's own text on OpFMod (the precision table and its note)
    CHECK(In(ReadFile(L + "27/renders/quotes.excerpt.txt"), "| code:OpFMod(x,y)\n2+| Inherited from [eq]#x - y \x7Btimes\x7D floor(x/y)#."));
    CHECK(Quoted("The OpFRem and OpFMod instructions use cheap approximations of remainder, and the error can be large "
                 "due to the discontinuity in trunc() and floor(). This can produce mathematically unexpected results in "
                 "some cases, such as FMod(x,x) computing x rather than 0, and can also cause the result to have a "
                 "different sign than the infinitely precise result."));
    CHECK(In(ReadFile(L + "27/shaders/step-12.frag"), "#version 450"));
}

TRACE(byhand_step8_atlas)
{
    CHECK(6 * 4 == 24);                    // 6 faces of 4 corners, for the cube's 8 positions
    CHECK(In(MakeLines(21, 21), "edge 4/8, between 3 and 4: red 128"));
    CHECK((16 + 32 * 3 + 16 + 32 * 4) / 2 == 128);
}

TRACE(byhand_step9_task)
{
    CHECK(In(Spec, "render size 240 240 time 0.0 geometry quad texture texels.png filter nearest nomips address clamp clamp"));
    CHECK(In(Far, "render size 240 240 time 3.0 geometry quad texture texels-6x4.png filter nearest nomips address clamp clamp"));
    CHECK(240 / (3 * 8) == 10);            // 10 pixels per texel in the first set
    // the texel numbers each set reaches, across and down, at every pixel centre
    int lo0 = INT_MAX, hi0 = INT_MIN, lo3x = INT_MAX, lo3y = INT_MAX;
    for (int x = 0; x < 240; ++x) {
        lo0 = std::min(lo0, Floor(Coord(x, 0) * 8)); hi0 = std::max(hi0, Floor(Coord(x, 0) * 8));
        lo3x = std::min(lo3x, Floor(Coord(x, 3) * 6)); lo3y = std::min(lo3y, Floor(Coord(x, 3) * 4));
    }
    CHECK(lo0 == -8 && hi0 == 15);         // Step 10's table: -8 to 15 at time 0
    CHECK(lo3x == -24 && lo3y == -16);     // "as far as -24"
    // the push-constant block: u_time is the last member the answer reads; u_frame is never read
    const std::string answer = ReadFile(L + "27/shaders/step-12.frag");
    CHECK(In(answer, "pc.u_time") && !In(answer, "pc.u_frame"));
    CHECK(answer.find("float u_time;") < answer.find("int   u_frame;"));
    CHECK(In(answer, "layout(set = 0, binding = 0) uniform sampler2D u_tex;"));
}

TRACE(byhand_step10_wrap)
{
    CHECK(MathMod(-1, 8) == 7 && Mirror(-1) == 0 && Mirror(-8) == 7);
    CHECK(static_cast<int>(-0.45) == 0 && Floor(-0.45) == -1);
    CHECK(Repeat(-8, 8) == 0);
    for (int i = 0; i < 8; ++i) CHECK(MirroredRepeat(i, 8) == i);     // the middle copy is the texture as it is
    for (int i = -8; i < 0; ++i) CHECK(MirroredRepeat(i, 8) == -(1 + i));   // the copy above: mirrored
    for (int i = 8; i < 16; ++i) CHECK(MirroredRepeat(i, 8) == 15 - i);     // the copy below: mirrored
    // a shift of one copy (n texels) keeps repeat and turns mirrored repeat round; two copies keep both
    for (int i = -40; i < 40; ++i) {
        CHECK(Repeat(i - 8, 8) == Repeat(i, 8));
        CHECK(MirroredRepeat(i - 8, 8) == 7 - MirroredRepeat(i, 8));
        CHECK(MirroredRepeat(i - 16, 8) == MirroredRepeat(i, 8));
    }
    // a hard-coded 8 or the sizes swapped change nothing on an 8 by 8 texture (turn/variants.out)
    CHECK(In(Section("a hard-coded 8"), "lesson27.spec: 16 of 16 passing"));
    CHECK(In(Section("size.x and size.y swapped"), "lesson27.spec: 16 of 16 passing"));
    // with both wraps right, every number is inside the image, for any i
    for (int i = -100000; i <= 100000; i += 7) {
        CHECK(Repeat(i, 6) >= 0 && Repeat(i, 6) < 6);
        CHECK(MirroredRepeat(i, 4) >= 0 && MirroredRepeat(i, 4) < 4);
    }
    // Deeper: the lowest int has no int abs
    CHECK(static_cast<long long>(INT_MIN) == -2147483648LL && 2147483648LL == static_cast<long long>(INT_MAX) + 1);
}

TRACE(byhand_step11_questions)
{
    // Q1: (233, 229) across, time 3, n = 6
    double u = Coord(233, 3);
    CHECK(std::fabs(233.5 / 240 * 3 - 2.91875) < 1e-12 && std::fabs(u + 1.08125) < 1e-12);
    CHECK(std::fabs(u * 6 + 6.4875) < 1e-12 && Floor(u * 6) == -7);
    CHECK(Rem(-7, 6) == 1 && Repeat(-7, 6) == 5 && 16 + 32 * 5 == 176);
    CHECK(Repeat(static_cast<int>(u * 6), 6) == 0);                 // int(): -6, column 0
    CHECK(Rem(-7, 6) == 1);                                          // not counted back: 1
    CHECK(std::fabs(u * 8 + 8.65) < 1e-12 && Floor(u * 8) == -9 && Repeat(-9, 8) == 7 && 7 >= 6);
    CHECK(Repeat(-7, 4) == 1);                                       // sizes swapped: wraps by 4
    CHECK(Floor(Coord(229, 3) * 4) == -5 && MirroredRepeat(-5, 6) == 4 && 4 >= 4);   // and the row by 6: row 4, outside
    CHECK(In(Section("size.x and size.y swapped"), "(233, 229) (0, 0, 0)"));
    CHECK(WrapA(-7, 6) == -1);                                       // adds n once
    CHECK(In(Questions, "Q1 (233, 229) across, time 3, n 6: u = -6.4875 floor -7 answer 5"));
    CHECK(In(Page, "@question 5 0.1"));
    // Q2: (6, 229) across, time 3, n = 6
    u = Coord(6, 3);
    CHECK(std::fabs(u + 3.91875) < 1e-12 && std::fabs(u * 6 + 23.5125) < 1e-12 && Floor(u * 6) == -24);
    CHECK(Rem(-24, 6) == 0 && Repeat(-24, 6) == 0);
    CHECK(WrapA(-24, 6) == -18 && NoGuard(-24, 6) == 6);
    CHECK(static_cast<int>(u * 6) == -23 && Rem(-23, 6) == 5 && Repeat(-23, 6) == 1);
    CHECK(Repeat(Floor(u * 8), 8) == 0 && Repeat(Floor(Coord(6, 0) * 6), 6) == 0);   // hard-coded 8, no scroll: column 0
    // but not their rows: a hard-coded 8 reads row 6 (outside, black); without the scroll, row 0; the check fails for both
    CHECK(Floor(Coord(229, 3) * 8) == -10 && MirroredRepeat(-10, 8) == 6);
    CHECK(Floor(Coord(229, 0) * 4) == 7 && MirroredRepeat(7, 4) == 0 && MirroredRepeat(-5, 4) == 3);
    CHECK(In(Section("a hard-coded 8"), "FAILED  Four copies to the left, column -24 is column 0"));
    CHECK(In(Section("a hard-coded 8"), "(6, 229) (0, 0, 0)"));
    CHECK(In(Section("the scroll left out"), "FAILED  Four copies to the left, column -24 is column 0"));
    CHECK(In(Section("the scroll left out"), "(6, 229) (16, 16, 96)"));
    CHECK(In(Questions, "Q2 (6, 229) across, time 3, n 6: u = -23.5125 floor -24 answer 0"));
    CHECK(In(Page, "@question 0 0.1"));
    // Q3: (125, 125) down, time 3, n = 4
    u = Coord(125, 3);
    CHECK(std::fabs(u + 2.43125) < 1e-12 && std::fabs(u * 4 + 9.725) < 1e-12 && Floor(u * 4) == -10);
    CHECK(Repeat(-10, 8) == 6 && Repeat(-10, 8) - 4 == 2 && Mirror(2) == 2 && MirroredRepeat(-10, 4) == 1);
    CHECK(16 + 32 * 1 == 48 && In(Far, "pixel 125 125 rgb 112 48 96"));
    CHECK(MirroredRepeat(Floor(Coord(125, 0) * 4), 4) == 2);         // time 0: row 2
    CHECK(Repeat(-10, 4) == 2 && NotTurned(-10, 4) == 2);
    CHECK(static_cast<int>(u * 4) == -9 && MirroredRepeat(-9, 4) == 0);
    CHECK(WrapB(-10, 4) == 9);
    CHECK(In(Page, "@question 1 0.1"));
    // Q4: (233, 9) green at time 3, n = 4
    u = Coord(9, 3);
    CHECK(std::fabs(u + 3.88125) < 1e-12 && std::fabs(u * 4 + 15.525) < 1e-12 && Floor(u * 4) == -16);
    CHECK(Repeat(-16, 8) == 0 && Repeat(-16, 8) - 4 == -4 && Mirror(-4) == 3 && MirroredRepeat(-16, 4) == 0);
    CHECK(In(Far, "pixel 233 9 rgb 176 16 96"));
    CHECK(WrapB(-16, 4) == 15);                                      // outside: black
    CHECK(static_cast<int>(u * 4) == -15 && 16 + 32 * MirroredRepeat(-15, 4) == 48);
    CHECK(16 + 32 * NotTurned(-16, 4) == 112 && 16 + 32 * MirroredRepeat(-16, 6) == 112);
    CHECK(In(Page, "@question 16 1"));
    // Q5: i mod 8 for i = -17
    CHECK(8 * (-3) + 7 == -17 && Rem(-17, 8) == 1 && Repeat(-17, 8) == 7);
    CHECK(WrapA(-17, 8) == -9 && (-17 % 8) == -1 && Rem(-17, 8) == 1);
    CHECK(Counts("wrap A: i < 0 ? i + n : i % n, on uint") == std::make_pair(16, 0));
    // Q6: mirrored repeat of 24, n = 8
    CHECK(Repeat(24, 16) == 8 && Repeat(24, 16) - 8 == 0 && Mirror(0) == 0 && MirroredRepeat(24, 8) == 7);
    CHECK(MirroredRepeat(8, 8) == 7);
    CHECK(WrapB(24, 8) == -9 && 2 * 8 - 1 - 24 == -9);
    CHECK(Repeat(24, 8) == 0 && Clamp(24, 0, 7) == 7 && Clamp(25, 0, 7) == 7 && MirroredRepeat(25, 8) == 6);
    CHECK(In(Page, "@question 7 0.1"));
}

TRACE(byhand_step12_practice)
{
    // the hint: i = -8, -1, 3, 8, 15 with n = 8 give 7, 0, 3, 7, 0
    CHECK(MirroredRepeat(-8, 8) == 7 && MirroredRepeat(-1, 8) == 0 && MirroredRepeat(3, 8) == 3);
    CHECK(MirroredRepeat(8, 8) == 7 && MirroredRepeat(15, 8) == 0);
    // the answer against the GPU's own sampler, and the branch counts
    CHECK(In(MakeLines(40, 42), "OpBranchConditional 2, OpSelect 0") && In(MakeLines(40, 42), "pixels that differ: 0 of 57600"));
    CHECK(In(Claims, "OpBranchConditional: 2") && In(Claims, "OpSelect: 0"));
    CHECK(In(Variants, "texels.png at time 0: 0 of 57600 pixels differ"));
    CHECK(In(Variants, "texels-6x4.png at time 3: 0 of 57600 pixels differ"));
    // the measured mistakes: counts as the held list gives them
    CHECK(Counts("int() in place of floor") == std::make_pair(12, 0));
    CHECK(In(Section("int() in place of floor"), "(75, 85) (16, 16, 96)") && In(Section("int() in place of floor"), "(85, 5) (16, 208, 96)"));
    CHECK(16 + 32 * 6 == 208);
    CHECK(Counts("clamped, not wrapped") == std::make_pair(11, 0));
    CHECK(Counts("repeat on both axes") == std::make_pair(11, 3));
    CHECK(Counts("mirrored repeat on both axes") == std::make_pair(12, 3));
    CHECK(In(Section("mirrored repeat on both axes"), "(5, 85) (240, 16, 96)"));
    CHECK(Counts("the rules swapped: mirror across, repeat down") == std::make_pair(8, 3));
    CHECK(Counts("Repeat without r != 0") == std::make_pair(15, 2));
    CHECK(NoGuard(-8, 8) == 8 && In(Section("Repeat without r != 0"), "(5, 85) (0, 0, 0)"));
    CHECK(Counts("Repeat not counted back") == std::make_pair(14, 0));
    CHECK(Rem(-1, 8) == 1 && In(Section("Repeat not counted back"), "(75, 85) (48, 16, 96)") && 16 + 32 * 7 == 240);
    CHECK(Counts("mirror(a) as abs(a)") == std::make_pair(11, 1));
    CHECK(AbsMirror(0, 8) == -1 && In(Section("mirror(a) as abs(a)"), "(85, 85) (0, 0, 0)"));
    CHECK(Counts("MirroredRepeat not turned round") == std::make_pair(6, 0));
    CHECK(Counts("the scroll left out") == std::make_pair(16, 0));
    CHECK(In(Section("the scroll left out"), "(125, 125) (112, 80, 96)") && 16 + 32 * 2 == 80);
    for (const char* v : {"% on int: abs(i) % n", "plain % on a negative number", "((i % n) + n) % n"}) {
        CHECK(Counts(v) == std::make_pair(15, 4));
        CHECK(In(Section(v), "FAILED  No % on signed integers"));
        CHECK(In(Section(v), "lesson27.spec: 15 of 16 passing\n    FAILED  No % on signed integers\n    pixels:"));
    }
    CHECK(Counts("uint(i) % uint(n), no abs") == std::make_pair(16, 0));
    CHECK((1ULL << 32) % 8 == 0 && (1ULL << 32) % 16 == 0 && (1ULL << 32) % 6 != 0);
    CHECK(In(Section("uint(i) % uint(n), no abs"), "lesson27-far.spec: 0 of 4 passing"));
    CHECK(Counts("wrap A: i < 0 ? i + n : i % n, on uint") == std::make_pair(16, 0));
    CHECK(Counts("wrap B: one mirror only") == std::make_pair(16, 0));
    for (int i = -8; i <= 15; ++i) {
        CHECK(WrapA(i, 8) == Repeat(i, 8));                          // right from -8 to 15
        CHECK(WrapB(i, 8) == MirroredRepeat(i, 8));
    }
    CHECK(Counts("a hard-coded 8") == std::make_pair(16, 0));
    CHECK(Counts("size.x and size.y swapped") == std::make_pair(16, 0));
    CHECK(Counts("texture() with the bound sampler") == std::make_pair(9, 0));
    CHECK(In(Section("texture() with the bound sampler"), "FAILED  Every texel is read by number"));
    CHECK(In(Section("texture() with the bound sampler"), "FAILED  Not sampled with texture()"));
    CHECK(Counts("textureGather") == std::make_pair(4, 0));
    CHECK(Counts("the coordinate wrapped in floats") == std::make_pair(16, 4));
    CHECK(In(Section("the coordinate wrapped in floats"), "pixels that differ from the answer's picture: 0 of 57600"));
    // no pixel centre lies on a line between copies: (x + 0.5) x 3 / 240 = (2x + 1) / 160, never whole
    for (int x = 0; x < 240; ++x) CHECK((2 * x + 1) % 160 != 0);
}

TRACE(byhand_step13_checks)
{
    // the @tests rows are the spec's titles (the builder also checks them against the simulation)
    for (const char* t : {"The middle copy starts with the texture's first texel", "The far corner has both rules at once",
                          "No % on signed integers", "No signed remainder either"})
        CHECK(In(Spec, std::string("title ") + t));
    CHECK(In(Spec, "forbids OpSMod") && In(Spec, "forbids OpSRem") && In(Spec, "requires OpImageFetch"));
    // the second set's four pixels and colours
    CHECK(In(Far, "pixel 6 229 rgb 16 112 96") && In(Far, "pixel 233 229 rgb 176 112 96"));
    CHECK(Repeat(-24, 6) == 0 && MirroredRepeat(Floor(Coord(229, 3) * 4), 4) == 3 && 16 + 32 * 3 == 112);
    CHECK(Floor(Coord(233, 3) * 6) == -7 && Floor(Coord(229, 3) * 4) == -5);
    CHECK(Repeat(-7, 6) == 5 && MirroredRepeat(-5, 4) == 3);
    // "the four pixels of Step 11's first four questions": the far spec reads exactly those four
    {
        std::istringstream s(Far);
        std::vector<std::string> px;
        for (std::string line; std::getline(s, line);)
            if (line.rfind("pixel ", 0) == 0) px.push_back(line.substr(6, line.find(" rgb") - 6));
        CHECK((px == std::vector<std::string>{"6 229", "233 9", "233 229", "125 125"}));
        for (const char* q : {"does pixel (233, 229) read", "does pixel (6, 229) read", "does pixel\n(125, 125) read",
                              "does pixel (233, 9) store"})
            CHECK(In(Page, q));
        CHECK(Page.find("pixel (233, 229)") < Page.find("pixel (6, 229)") && Page.find("pixel (6, 229)") < Page.find("pixel\n(125, 125)"));
    }
    // A wrong exactly below -n, B wrong below -n and from 2n up (n = 8, a wide range)
    for (int i = -200; i <= 200; ++i) {
        CHECK((WrapA(i, 8) != Repeat(i, 8)) == (i < -8));
        CHECK((WrapB(i, 8) != MirroredRepeat(i, 8)) == (i < -8 || i >= 16));
    }
    const std::string ab = MakeLines(43, 53);
    CHECK(In(ab, "A  16 of 16 passing     0 of 4 passing") && In(ab, "B  16 of 16 passing     0 of 4 passing"));
    CHECK(WrapA(-17, 8) == -9 && WrapA(24, 8) == 0 && WrapB(-17, 8) == 16 && WrapB(24, 8) == -9);
    CHECK(In(ab, "A                               -9    0") && In(ab, "B                               16   -9"));
    // Going deeper: six rules, VUIDs 01072 to 01077, in the header; the cube-map quotation
    const std::string sampler = ReadFile(C + "frg/include/Resources/Sampler.hpp");
    for (int v = 1072; v <= 1077; ++v) CHECK(In(sampler, std::to_string(v)) || In(sampler, "0" + std::to_string(v)));
    CHECK(Quoted("Cube images ignore the wrap modes specified in the sampler."));
}

TRACE(byhand_other_lessons)
{
    CHECK(In(StepOf("02", 5), "lavapipe"));
    CHECK(In(StepOf("02", 6), "SPIR-V is the binary form a shader is compiled to"));
    CHECK(In(StepOf("02", 2), "glslang, the GLSL compiler"));
    CHECK(In(StepOf("03", 4), "## Step 4 · What the rasteriser does"));
    CHECK(In(StepOf("03", 8), "`clamp(x, low, high)` gives `x` kept between `low` and `high`"));
    CHECK(In(StepOf("04", 1), "could be left out") && In(StepOf("04", 1), "push constant"));
    CHECK(In(StepOf("05", 3), "extensions"));
    CHECK(In(StepOf("07", 2), "`floor(x)` is the whole number") && In(StepOf("07", 2), "`mod(a, 2.0)` is the remainder"));
    CHECK(In(StepOf("07", 4), "A texture (an image a shader reads from; Lesson 27 starts them)"));
    CHECK(In(StepOf("08", 2), "`%` is the remainder after dividing") && In(StepOf("08", 2), "`5 % 4` is 1"));
    CHECK(In(StepOf("10", 5), "validation layer|validation-layer"));
    CHECK(In(StepOf("12", 5), "@details Need a reminder? The ternary"));
    CHECK(In(StepOf("14", 8), "`ivec2(3, -1)` holds the `int`s 3 and -1") && In(StepOf("14", 8), "rounds towards zero"));
    CHECK(In(StepOf("17", 7), "descriptor|descriptor|descriptor,descriptors|A small record that tells a shader where one resource is"));
    CHECK(In(StepOf("18", 5), "array layers|array-layer"));
    // Lesson 26, as rewritten
    CHECK(In(StepOf("26", 1), "a texel is one element of an image") && In(StepOf("26", 1), "has no memory of its own"));
    CHECK(In(StepOf("26", 1), "mip levels|mip-chain"));
    CHECK(In(StepOf("26", 8), "An image of two array [[layers]]"));
    CHECK(In(StepOf("26", 10), "sampler|sampler|sampler,samplers") && In(StepOf("26", 10), "address mode"));
    CHECK(In(StepOf("26", 10), "*Comparison*: the texel is compared with a value") && In(StepOf("26", 10), "as a shadow map is read") && In(StepOf("26", 10), "*LOD range*"));
    CHECK(In(StepOf("26", 10), "how mip levels blend") && In(StepOf("26", 10), "*mipmap mode*") && In(StepOf("26", 10), "*Anisotropic filtering*"));
    CHECK(In(StepOf("26", 22), "`AddressMode`") && In(StepOf("26", 22), "SamplerBuilder") && In(StepOf("26", 22), "SamplerDesc"));
    CHECK(In(StepOf("26", 22), "`ValidateSampler` checks Step 10's six rules"));
    CHECK(In(StepOf("26", 3), "table") || In(ReadFile(L + "26/lesson.md"), "in one table"));
    // the later lessons the page names
    CHECK(In(ReadFile(L + "28/lesson.md"), "title: Samplers and filtering"));
    CHECK(In(ReadFile(L + "29/lesson.md"), "title: Mipmaps and LOD selection"));
    CHECK(In(ReadFile(L + "30/lesson.md"), "title: Descriptors in practice"));
    CHECK(In(ReadFile(L + "31/lesson.md"), "title: Descriptor writing and update"));
    CHECK(In(StepOf("33", 8), "Seams"));
    CHECK(In(ReadFile(L + "40/lesson.md"), "cube map"));
}
