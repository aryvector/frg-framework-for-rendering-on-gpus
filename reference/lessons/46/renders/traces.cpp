// Lesson 46's checks for maintainer/tools/traces.py 46. A shader lesson: its code blocks are maths notation, GLSL and shell
// commands, which renders/variants.py lists in NOT_CODE (the simulation, commands.py, measure46.py and
// turn/variants.py run them).
// What this file checks:
//   byhand_blocks_are_the_files: Step 11's declarations and answer are, character for character, the answer
//     shaders/step-11.frag, split at its first comment; measure46.py draws with the same lines; the commands are the
//     ones commands.py typed.
//   the other byhand_ traces: every number the page works out, from the page's own formulas; every measured number it
//     quotes, found in the run that measured it (make.out, gpu.out, commands.out, turn/variants.out,
//     turn/questions.out, turn/f32.out, the spec, fixits/46a/shortcut.out); every quotation, found in
//     spec-1.4.357.txt; and every claim about another lesson, found in it.
// The page's prose is checked folded (line breaks and runs of spaces made one space), so a sentence may wrap anywhere.
// Non-ASCII characters of the page are written as escapes (TIMES, LE), so the file reads the same in any code page.
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

#define TIMES "\xC3\x97"
#define LE "\xE2\x89\xA4"

namespace {
const std::string L = FRGP_REPO "/reference/lessons/";
const std::string C = FRGP_REPO "/course/";
const std::string F = FRGP_REPO "/reference/fixits/46a/";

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

const std::string Page = ReadFile(L + "46/lesson.md");
const std::string Flat = Fold(Page);
bool Says(const std::string& sentence) { return In(Flat, Fold(sentence)); }
const std::string Make = ReadFile(L + "46/renders/make.out");
const std::string Gpu = ReadFile(L + "46/renders/gpu.out");
const std::string Commands = ReadFile(L + "46/renders/commands.out");
const std::string SpecText = ReadFile(L + "46/renders/spec-1.4.357.txt");
const std::string Variants = ReadFile(L + "46/turn/variants.out");
const std::string Questions = ReadFile(L + "46/turn/questions.out");
const std::string F32 = ReadFile(L + "46/turn/f32.out");
const std::string Spec = ReadFile(C + "shader-specs/lesson46.spec");
const std::string Answer = ReadFile(L + "46/shaders/step-11.frag");
const std::string Head = ReadFile(L + "46/renders/head.glsl");
const std::string Measure = ReadFile(L + "46/renders/measure46.py");
const std::string Fixit = ReadFile(F + "page.md");
const std::string Shortcut = ReadFile(F + "shortcut.out");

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
bool Terminal(const std::string& file, int first, int last)
{
    return In(Page, "@terminal renders/" + file + " " + std::to_string(first) + "-" + std::to_string(last) + "\n");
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
// One mistake of turn/variants.out: its name's line and the lines after it, to the next mistake.
std::string Section(const std::string& name)
{
    const std::string v = "\n" + Variants;
    size_t at = v.find("\n" + name + " ");
    if (at == std::string::npos) return "";
    size_t nl = v.find('\n', at + 1);
    size_t end = v.find('\n', nl + 1);
    if (v.compare(end + 1, 49, std::string(49, ' ')) == 0) end = v.find('\n', end + 1);   // its "pixels differ" line
    return v.substr(at + 1, end - at - 1);
}
bool Passes(const std::string& name, int n) { return In(Section(name), "lesson46.spec: " + std::to_string(n) + " of 8 passing."); }

// ---- the page's maths, in doubles
double Enc(double l) { return l <= 0.0031308 ? 12.92 * l : 1.055 * std::pow(l, 1 / 2.4) - 0.055; }
double Dec(double e) { return e <= 0.04045 ? e / 12.92 : std::pow((e + 0.055) / 1.055, 2.4); }
int Q(double v) { return static_cast<int>(std::nearbyint(std::clamp(v, 0.0, 1.0) * 255)); }   // as numpy rounds
bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
std::string Fmt(const char* f, double v)
{
    char s[64];
    std::snprintf(s, sizeof s, f, v);
    return s;
}
// A @question's answer and tolerance, as the page gives them
bool Question(const std::string& answer, const std::string& tol) { return In(Page, "@question " + answer + " " + tol + "\n"); }
} // namespace

TRACE(byhand_blocks_are_the_files)
{
    const size_t cut = Answer.find("// Light to the sRGB encoding");
    CHECK(cut != std::string::npos);
    CHECK(HasBlock(Answer.substr(0, cut)));                      // Step 11: the declarations and the two colours
    CHECK(HasBlock(Answer.substr(cut)));                         // Step 11's answer: the two functions and main
    CHECK(Trim(Head) == Trim(Answer.substr(0, cut)));            // measure46.py draws with the same declarations
    CHECK(PageBlocks().size() == 6);   // Step 8's command, Step 9's two, Step 11's two, Step 12's
    CHECK(HasBlock("shadertool.bat --file yours.frag --headless --size 512 256 --out mine.png\n"));
    CHECK(HasBlock("shadertool.bat --file yours.frag --check shader-specs/lesson46.spec --verbose\n"));
    // each command line appears once on the page (Steps 8 and 11 point to Step 12's), and commands.py typed both
    CHECK(Count(Page, "\nshadertool.bat ") == 2);
    CHECK(Says("Step 12 has the command that runs them."));
    CHECK(Says("Then write the rest yourself, and run the checks with Step 12's command."));
    CHECK(In(Commands, "== the page's shadertool.bat lines: 2,"));
    CHECK(In(Commands, "8 of 8 passing\n  exit code 0\n  runs without the validation layer: 0; runs that reported validation errors: 0"));
    CHECK(In(Commands, "pixels that differ, in any channel: 0"));
    CHECK(Says("To look at your own picture exactly as the checks see it, write it to a file and open `mine.png`:"));
    CHECK(In(ReadFile(L + "46/renders/commands.py"), "if l.startswith('shadertool.bat ')"));
    // the simulation ran the answer: 8 of 8
    CHECK(In(ReadFile(L + "46/sim/summary.json"), "\"passing\": 8"));
    CHECK(In(ReadFile(L + "46/sim/final.txt"), "8 of 8 passing."));
    // measure46.py's right model is the answer file itself, and its wrong ones replace these lines of it
    CHECK(In(Measure, "BODY = (HERE.parent / 'shaders' / 'step-11.frag').read_text()"));
    // braces in literals as \x7b and \x7d: traces.py counts every brace of this file
    for (const char* line : {"vec3 Encode(vec3 l) \x7b return mix(12.92 * l, 1.055 * pow(l, vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), l)); \x7d",
                             "vec3 Decode(vec3 e) \x7b return mix(e * (1.0 / 12.92), pow((e + 0.055) * (1.0 / 1.055), vec3(2.4)), step(vec3(0.04045), e)); \x7d",
                             "vec3 stripes = vec3(mod(floor(gl_FragCoord.x), 2.0));"}) {
        CHECK(In(Answer, line));
        CHECK(In(Measure, line));
    }
    // Windows only: no Linux command or word left on the page, nor in the fixit it shows
    CHECK(!In(Page, "Linux") && !std::regex_search(Page, std::regex("\\.sh\\b")) && !In(Page, "./shadertool"));
    CHECK(!In(Page, "Chromium (playwright)") && !In(Page, "1.3.275") && !In(Fixit, "Linux"));
    // lesson.md prose lines within 120 characters (front matter, {{term}}, @image, table rows and code aside)
    std::istringstream md(Page);
    bool code = false;
    int n = 0, long_lines = 0;
    for (std::string line; std::getline(md, line);) {
        ++n;
        if (line.rfind("```", 0) == 0) { code = !code; continue; }
        if (code || n <= 5 || line.rfind("\x7b\x7b", 0) == 0 || line.rfind("@image", 0) == 0 || line.rfind("|", 0) == 0) continue;
        if (In(line, " | ")) continue;   // @tests rows
        const auto chars = std::count_if(line.begin(), line.end(), [](char c) { return (c & 0xC0) != 0x80; });   // UTF-8
        long_lines += chars > 120;
    }
    CHECK(long_lines == 0);
}

TRACE(byhand_step1_stored)
{
    CHECK(Terminal("make.out", 1, 3));
    CHECK(In(MakeLines(1, 1), "the sRGB curve, in numpy (double precision)"));
    CHECK(In(MakeLines(2, 2), "a stored 0.5 is light " + Fmt("%.3f", Dec(0.5)) + "; stored 128 (128 / 255) is light " +
                                  Fmt("%.3f", Dec(128 / 255.0))));
    CHECK(Fmt("%.3f", Dec(0.5)) == "0.214" && Fmt("%.3f", Dec(128 / 255.0)) == "0.216");
    CHECK(In(MakeLines(3, 3), "light 0.5 is stored as " + Fmt("%.4f", Enc(0.5)) + ", " + Fmt("%.2f", Enc(0.5) * 255) +
                                  " of 255, 8 bits: " + std::to_string(Q(Enc(0.5)))));
    CHECK(Q(Enc(0.5)) == 188 && Fmt("%.3f", Enc(0.5)) == "0.735");
    CHECK(Says("A stored 0.5 is only 0.214 of the light. To show half the light, the number must be 188."));
    CHECK(Says("A stored 0.5 is 0.214 of the light; half the light is stored as 0.735 (188 of 255)."));
    // arithmetic in numpy: measure46.py calls shadertool only after the curve's lines are printed
    {
        const std::string pre = Measure.substr(0, Measure.find("BODY = "));
        CHECK(Count(pre, "st(") == 1);   // def st( only
        CHECK(In(pre, "import numpy as np"));
    }
    CHECK(Says("Worked out from the standard's curve in numpy (a Python library for arrays of numbers: arithmetic, with no GPU),"));
    // shadertool's headless render target is R8G8B8A8_UNORM (its source, shadertool/src/main.cpp)
    CHECK(In(ReadFile(C + "shadertool/src/main.cpp"),
             "static int run_headless(Context& ctx, const Options& o, const ShaderPair& sp) \x7b\n    RenderTarget rt;\n"
             "    rt.extent = \x7bo.width, o.height\x7d;\n    rt.color_format = VK_FORMAT_R8G8B8A8_UNORM;\n"));
    CHECK(Says("`shadertool` renders into an `R8G8B8A8_UNORM` image"));
    // light, defined: two pixels at 0.5 give what one at 1 and one at 0 give; Step 6's stripes (0 and 1) match 188, light 0.5
    CHECK(Says("In this lesson an amount of light is how much of the screen's white a pixel gives: 0 is black, 1 is white, "
               "and amounts add up, so two pixels side by side at light 0.5 give as much light as one at 1 beside one at 0 "
               "(Step 6 shows it)."));
    CHECK(Near((Dec(1.0) + Dec(0.0)) / 2, 0.5, 1e-12) && Q(Enc(0.5)) == 188);
    CHECK(In(MakeLines(49, 49), "0 255     0.500   188"));
    // the format: SetFormat is Lesson 26, Step 16's; the UNORM rule is Lesson 49, Step 3's
    CHECK(In(StepOf("26", 16), "ImageBuilder& SetFormat(VkFormat format);"));
    CHECK(Says("chosen when the image is made (`SetFormat`, Lesson 26, Step 16)"));
    CHECK(In(StepOf("49", 3), "UNORM (unsigned) c of b bits reads as c / (2^b - 1)"));
    CHECK(Says("each a whole number from 0 to 255 read as a fraction of 255, so a shader's 0.5 is stored as 128 (formats "
               "are Lesson 49's subject; its Step 3 has the rule)."));
    CHECK(In(Gpu, "_UNORM  cleared to 0.5                 stored 128 128 128 255"));
    // shadertool's PNG has no colour chunk (gAMA, cHRM, sRGB, iCCP, cICP): the chunk names of the lesson's picture
    {
        std::ifstream pf(C + "lessons/images/46-right.png", std::ios::binary);   // raw bytes: ReadFile drops '\r'
        const std::string png((std::istreambuf_iterator<char>(pf)), std::istreambuf_iterator<char>());
        CHECK(png.size() > 8 && png.compare(1, 3, "PNG") == 0);
        std::vector<std::string> chunks;
        for (size_t at = 8; at + 8 <= png.size();) {
            const uint32_t len = (uint8_t(png[at]) << 24) | (uint8_t(png[at + 1]) << 16) | (uint8_t(png[at + 2]) << 8) | uint8_t(png[at + 3]);
            chunks.push_back(png.substr(at + 4, 4));
            at += 12 + len;
        }
        CHECK(!chunks.empty() && chunks.front() == "IHDR" && chunks.back() == "IEND");
        for (const auto& c : chunks) CHECK(c != "gAMA" && c != "cHRM" && c != "sRGB" && c != "iCCP" && c != "cICP");
    }
    CHECK(Says("some chunks say what light its numbers stand for, its colour space, and `shadertool`'s PNG has none of them: "
               "it is untagged."));
    // the CSS quotation, word for word (the fetched text, markup removed)
    CHECK(In(Fold(SpecText), "For compatibility, colors specified in HTML, and untagged images must be treated as being in "
                             "the sRGB color space ([SRGB]) unless otherwise specified."));
    CHECK(In(SpecText, "section 3.5, Color Spaces of Untagged Colors"));
    CHECK(Says("The CSS Color specification, Level 4 (section 3.5), says \"For compatibility, colors specified in HTML, and "
               "untagged images must be treated as being in the sRGB color space ([SRGB]) unless otherwise specified\"."));
    // Lesson 40 read its faces as stored
    CHECK(In(ReadFile(L + "40/lesson.md"), "the faces' numbers are read here as they are stored"));
}

TRACE(byhand_step2_curve)
{
    CHECK(Terminal("make.out", 4, 7));
    int lo = 1000, hi = -1000, at = -1;
    for (int i = 0; i < 256; ++i) {
        const int d = Q(std::pow(i / 255.0, 1 / 2.2)) - Q(Enc(i / 255.0));
        lo = std::min(lo, d);
        if (d > hi) { hi = d; at = i; }
    }
    CHECK(lo == -2 && hi == 8 && at == 1);
    CHECK(In(MakeLines(4, 4), ": -2 to +8, most at 1/255"));
    CHECK(Q(Enc(1 / 255.0)) == 13 && Q(std::pow(1 / 255.0, 1 / 2.2)) == 21);
    CHECK(In(MakeLines(5, 5), "there: the curve 13, the shortcut 21"));
    CHECK(Says("the shortcut is from 2 below to 8 above the curve, most near black: at light 1/255 the curve stores 13 and "
               "the shortcut 21"));
    const double line = 12.92 * 0.0031308, power = 1.055 * std::pow(0.0031308, 1 / 2.4) - 0.055;
    CHECK(std::fabs(line - power) < 0.00000003);
    CHECK(In(MakeLines(6, 6), Fmt("%.9f", line) + " on the line, " + Fmt("%.9f", power) + " on the power"));
    const double dl = 0.04045 / 12.92, dp = std::pow((0.04045 + 0.055) / 1.055, 2.4);
    CHECK(std::fabs(dl - dp) < 0.00000003);
    CHECK(In(MakeLines(7, 7), Fmt("%.9f", dl) + " on the line, " + Fmt("%.9f", dp) + " on the power"));
    CHECK(Says("the line and the power give the same number to within 0.00000003, and decoding at 0.04045 they agree as closely."));
}

TRACE(byhand_step3_steps)
{
    CHECK(Terminal("make.out", 8, 11));
    const double first = Dec(2 / 255.0) - Dec(1 / 255.0), last = Dec(1.0) - Dec(254 / 255.0);
    CHECK(In(MakeLines(8, 8), Fmt("%.6f", first) + "; between 254 and 255: " + Fmt("%.6f", last)));
    CHECK(Fmt("%.4f", first) == "0.0003" && Fmt("%.4f", last) == "0.0089" && std::lround(last / first) == 29);
    int below = 0;
    for (int i = 0; i < 256; ++i) below += Dec(i / 255.0) < Dec(128 / 255.0);
    CHECK(below == 128);
    CHECK(In(MakeLines(9, 9), "light below 0.216: 128 of 256"));
    CHECK(Fmt("%.1f", 1 / 255.0 / first) == "12.9" && Fmt("%.2f", 1 / 255.0 / last) == "0.44");
    CHECK(In(MakeLines(11, 11), "12.9 times the step from 1 to 2, and 0.44 of the step from 254 to 255"));
    CHECK(Says("One step near black is 0.0003 of the light; one step at the top is 0.0089, 29 times as much. Half the numbers "
               "go to the darkest 0.216 of the light. Stored as light, every step would be 1/255: 13 times the curve's step "
               "near black, and 0.44 of its step at the top."));
}

TRACE(byhand_step4_mixing)
{
    CHECK(Terminal("make.out", 12, 13));
    CHECK(In(MakeLines(12, 12), "1,000,000 random mixes of two stored numbers, as numbers minus as light: from -73 to 0"));
    CHECK(Says("In a million random mixes of two stored numbers, the mix of numbers was never brighter than the mix of light, "
               "and up to 73 of 255 darker: the curve bends the same way everywhere."));
    // the curve bends one way: Enc's slope never grows, across the join too (so a mix of numbers is never the brighter)
    {
        bool concave = true;
        for (int i = 1; i < 100000; ++i) {
            const double a = (i - 1) / 100000.0, b = i / 100000.0, c = (i + 1) / 100000.0;
            concave = concave && (Enc(c) - Enc(b)) <= (Enc(b) - Enc(a)) + 1e-15;
        }
        CHECK(concave);
    }
    CHECK(Says("So a mix is done in three steps: decode, mix, encode."));
    CHECK(Q(0.5) == 128 && Q(Enc(0.5 * Dec(1.0) + 0.5 * Dec(0.0))) == 188 && Fmt("%.3f", Dec(0.5)) == "0.214");
    CHECK(In(MakeLines(13, 13), "as numbers 128 128 0, as light 188 188 0"));
    // the figure says the numbers (the page no longer repeats them)
    {
        const std::string d = ReadFile(L + "46/diagrams.py");
        CHECK(In(d, "'mix(red, green, 0.5) = 0.5 0.5 0', 'shown as light 0.214 0.214 0: a dark olive'"));
        CHECK(In(d, "'light 0.5 0.5 0, stored 188 188 0'"));
        CHECK(In(d, "['from 1 to 2', 'light 0.000304 more']") && In(d, "'light 0.008898 more: 29 times as much'"));
        CHECK(In(MakeLines(8, 8), "0.000304; between 254 and 255: 0.008898"));
        CHECK(In(d, "['read (blitted)', 'decoded on the way out', '188 is read as 0.5']"));
        CHECK(!In(d, "swapchain"));
    }
    // the three mixes, in the lessons named
    CHECK(In(StepOf("44", 2), "Porter and Duff's over"));
    CHECK(In(StepOf("28", 1), "Two filters, one picture"));
    CHECK(In(StepOf("45", 5), "*resolve mode*"));
    CHECK(Says("Blending (Lesson 44, Step 2), filtering a texture (Lesson 28, Step 1), averaging samples (Lesson 45, Step 5)"));
}

TRACE(byhand_step5_srgb_format)
{
    CHECK(Terminal("gpu.out", 1, 9) && Count(Gpu, "\n") == 9);
    CHECK(In(Gpu, "== the course's GPU: llvmpipe (LLVM 21.1.7, 256 bits); validation layer 1.4.357, on\n"));
    CHECK(In(Gpu, "  validation errors: 0\n"));
    CHECK(Says("It ran on the course's software GPU, Mesa's lavapipe on Windows 11, `llvmpipe (LLVM 21.1.7, 256 bits)`, "
               "with the maintainer's reference engine (not in your copy) and the validation layer 1.4.357 on, which "
               "reported no error (the last line); no other GPU was measured:"));
    CHECK(In(Gpu, "_UNORM  white at alpha 0.5 over black  stored 128 128 128 255   blitted 128 128 128 255"));
    CHECK(In(Gpu, "_SRGB   cleared to 0.5                 stored 188 188 188 255   blitted 128 128 128 255"));
    CHECK(In(Gpu, "_SRGB   cleared to 0.214041            stored 127 127 127 255   blitted  54  54  54 255"));
    CHECK(In(Gpu, "_UNORM  cleared to 0.214041            stored  55  55  55 255   blitted  55  55  55 255"));
    CHECK(In(Gpu, "_SRGB   white at alpha 0.5 over black  stored 187 187 187 255   blitted 127 127 127 255"));
    CHECK(Says("In the rows: cleared to 0.5, the `_SRGB` image stores 188, and blitted out it comes back as 128, the number "
               "0.5. The blend of white at 0.5 over black stores 187 in the `_SRGB` image, one step under light 0.5's 188 "
               "(the Deeper box below), and 128 in the `_UNORM` one, which mixes the numbers."));
    CHECK(Q(Enc(0.5)) == 188);
    // the figure's boxes carry the why (a clear is light, encoded; a blend decodes what is there; a read decodes)
    {
        const std::string d = ReadFile(L + "46/diagrams.py");
        CHECK(In(d, "['written (a draw, a clear)', 'light in, encoded on the way', '0.5 is stored as 188']"));
        CHECK(In(d, "['blended', 'what is there is decoded,', 'mixed as light, encoded again']"));
    }
    // sampling, the swapchain and alpha: in a closed Deeper box, each said "not measured"
    CHECK(In(Page, "@details Deeper: sampling, the swapchain and alpha, not measured here\nReading goes the same way."));
    CHECK(Says("sampling was not measured here.") && Says("A swapchain image was not measured here."));
    // the measuring program: 16 by 16, cleared, or cleared to black and drawn with AlphaBlend, blitted with vkCmdBlitImage
    {
        const std::string m = ReadFile(L + "46/renders/measure46.cpp");
        CHECK(In(ReadFile(C + "frg/tests/GpuCanvas.hpp"), "inline constexpr uint32_t kSide = 16u;"));
        CHECK(In(m, "SetExtent(FRG::Test::kSide, FRG::Test::kSide)") && In(m, "a.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;"));
        CHECK(In(m, "Run(*c, f, 0.0f, &*p)") && In(m, ".AddColorAttachment(f, BlendMode::AlphaBlend)"));
        CHECK(In(m, "vkCmdBlitImage(") && In(ReadFile(L + "46/renders/glsl/half.frag"), "colour = vec4(1.0, 1.0, 1.0, 0.5);"));
    }
    CHECK(Says("an `_SRGB` image and an `R8G8B8A8_UNORM` one, 16 by 16, were each filled in one of two ways:"));
    CHECK(In(StepOf("45", 5), "a `loadOp` (what happens to it first: `CLEAR` to a value, or `LOAD` what is there)"));
    CHECK(Says("- cleared: an attachment's `loadOp` `CLEAR` fills it with one value as the rendering starts (Lesson 45, Step 5);"));
    CHECK(Says("\"stored\" is its bytes, copied out as they are. \"blitted\" is the bytes of a copy made by a blit:"));
    CHECK(In(StepOf("21", 12), "| `AlphaBlend` |"));
    CHECK(Says("blended with `AlphaBlend` (Lesson 21, Step 12)"));
    CHECK(In(StepOf("36", 2), "| formats | two, `_SRGB` first |"));
    CHECK(Says("(Lesson 36, Step 2: the course's GPU offered its window two formats, the `_SRGB` one first)"));
    // the specification: clears are light, a blit decodes and encodes, reads decode, alpha is never encoded
    const std::string spec = Fold(SpecText);
    CHECK(In(spec, "with the clear value being treated as linear if the image is sRGB."));
    CHECK(In(spec, "For sRGB source formats, nonlinear RGB values are converted to linear representation prior to filtering."));
    CHECK(In(spec, "In case of sRGB destination format, linear RGB values are converted to nonlinear representation before "
                   "writing the pixel to the image."));
    CHECK(In(spec, "== Image Reads") && In(spec, "sRGB to linear conversion is performed on the converted [eq]#(R,G,B)# components"));
    CHECK(Says("(1.4.357, \"Image Reads\": \"sRGB to linear conversion is performed on the converted (R,G,B) components\")"));
    CHECK(In(spec, "== Blending") && In(spec, "The value of A is never sRGB encoded."));
    CHECK(Says("the specification (1.4.357, \"Blending\") says \"The value of A is never sRGB encoded\"."));
    CHECK(In(spec, "Vulkan-Docs tag v1.4.357"));
    // the Deeper box: 187.52 is 0.02 above the edge; the 0.214041 round trip
    CHECK(Fmt("%.2f", Enc(0.5) * 255) == "187.52" && Fmt("%.2f", Enc(0.5) * 255 - 187.5) == "0.02");
    CHECK(Says("Worked out exactly, the blend is light 0.5, 187.52 of 255, which rounds to 188; but that is only 0.02 above "
               "the edge between the two, and this GPU's blend came out below it."));
    CHECK(Terminal("make.out", 17, 18));
    const double l5 = static_cast<double>(0.214041f);
    CHECK(Fmt("%.2f", l5 * 255) == "54.58" && Q(l5) == 55);
    CHECK(Fmt("%.5f", Enc(l5) * 255) == "127.49996" && Fmt("%.2f", Dec(127 / 255.0) * 255) == "54.12");
    CHECK(In(MakeLines(17, 18), "encodes to 127.49996 of 255;\n    127 decodes to 54.12 of 255"));
    CHECK(Fmt("%.7f", Dec(0.5)) == "0.2140411");
    CHECK(Says("The `_UNORM` image stores 55 (0.214 is 54.58 of 255). The `_SRGB` image encodes it to 127.49996, just under "
               "127.5, and stores 127; 127 decodes to 54.12 of 255, so the blit gives 54, one less than the `_UNORM` image's 55:"));
}

TRACE(byhand_step6_browser)
{
    CHECK(Terminal("make.out", 47, 56));
    CHECK(In(MakeLines(47, 47), "== the lesson's picture in Microsoft Edge (Edg/158."));
    CHECK(In(MakeLines(49, 49), "a plain page, own size     1  512 px  0 255     0.500   188"));
    CHECK(In(MakeLines(50, 50), "a plain page, own size     2  512 px  63 191    0.285   188"));
    CHECK(In(MakeLines(51, 51), "a plain page, half size    1  256 px  127       0.212   188"));
    CHECK(In(MakeLines(52, 53), "this lesson page           1  514 px  0 255     0.500   188\n  this lesson page           2  514 px  0 255     0.500   188"));
    CHECK(In(MakeLines(54, 54), "this lesson page, narrow   1  339 px  0 255     0.505   188"));
    CHECK(Fmt("%.3f", Dec(127 / 255.0)) == "0.212" && Fmt("%.3f", (Dec(63 / 255.0) + Dec(191 / 255.0)) / 2) == "0.285");
    CHECK(Says("Measured in Microsoft Edge 158 (a Chromium browser) on Windows 11, run by a script with no window and no "
               "screen:"));
    CHECK(Says("the stripes become 127, the number half way, 0.212 of the light"));
    CHECK(Says("the stripes become 63 and 191, 0.285 of the light instead of 0.5."));
    CHECK(Says("still black and white (0.505 of the light)."));
    CHECK(Says("only Edge was measured."));
    CHECK(In(ReadFile(L + "46/renders/edge46.mjs"), "'--headless'"));
    CHECK(In(ReadFile(C + "assets/course.css"), "figure.render img \x7b width:auto; max-width:100%; height:auto; image-rendering:pixelated;"));
    // 188 matches the stripes: the solid is light 0.5 encoded
    CHECK(Q(Enc(0.5)) == 188);
}

TRACE(byhand_step7_checks)
{
    CHECK(Terminal("make.out", 19, 28) && Terminal("make.out", 29, 37) && Terminal("make.out", 38, 46));
    CHECK(Terminal("make.out", 14, 16));
    // the pixel table: the right column, and the "no line" column at (0, 32)
    CHECK(In(MakeLines(22, 22), "(  0,  32)    3   3   3        0   0   0     11  11  11      1   1   1      3   3   3"));
    CHECK(In(MakeLines(24, 24), "(256,  32)  188 188 188      128 128 128    186 186 186    188 188 188    188 188 188"));
    CHECK(In(MakeLines(28, 28), "(256, 160)  187 188  35      127 128  26    186 186  37    187 188  35    127 128  26"));
    CHECK(!In(MakeLines(22, 28), "*"));
    CHECK(In(MakeLines(33, 33), "no line               22336           3  0 (1), 2 (348)"));
    CHECK(In(MakeLines(35, 35), "no Decode             32768          72  2 (512)"));
    CHECK(In(MakeLines(36, 37), "stripes, no floor      5504         128  1 (86)\n  stripes 2 wide         5504         255  1 (86)"));
    CHECK(Says("changes 22,336 pixels by at most 3 of 255, in the first column of band 0 and in 348 columns of band 2."));
    CHECK(64 * 512 == 32768 && 512 * 256 == 131072);
    // the line's check allows 1 either side, every other pixel check 3; the 2.2 shortcut passes all but the two near black
    CHECK(In(Spec, "pixel 0 32 rgb 3 3 3 tol 1\n") && Count(Spec, "\npixel ") == 7 && Count(Spec, " tol 3\n") == 6);
    CHECK(Says("where the line stores 3 and the power alone 1, and that check allows 1 either side. Every other check allows 3 "
               "either side, so the 2.2 shortcut's 186 at the middle of the ramp passes \"half the light\", and only its two "
               "checks near black fail."));
    CHECK(In(MakeLines(24, 24), "186 186 186") && Passes("the 2.2 shortcut", 6));
    CHECK(In(Section("the 2.2 shortcut"), "failing: [\"At light 0.001, the curve's straight line stores 3\", 'Near black, the "
                                          "curve and not the 2.2 shortcut']"));
    CHECK(Says("the middle third of band 1, and the middle of band 2.") && Says("its four bands, numbered from 0 at the top,"));
    // the checks' totals
    CHECK(In(MakeLines(39, 39), "right                8 of 8 passing") && In(MakeLines(42, 42), "no line              7 of 8 passing"));
    CHECK(In(MakeLines(44, 44), "no Decode            7 of 8 passing"));
    // the stripe mistakes: at every other pixel the checks read, the answer's colours (turn/variants.out)
    for (const char* name : {"the stripes without floor", "the stripes two pixels wide"})
        for (const char* p : {"(0, 32): (3, 3, 3)", "(2, 32): (15, 15, 15)", "(256, 32): (188, 188, 188)",
                              "(256, 96): (188, 188, 188)", "(256, 160): (187, 188, 35)"})
            CHECK(In(Section(name), p));
    // the curve without its line: 0 at 0.000834, a stored 0 decodes to it
    const double z = std::pow(0.055 / 1.055, 2.4);
    CHECK(Fmt("%.6f", z) == "0.000834" && Near(1.055 * std::pow(z, 1 / 2.4) - 0.055, 0.0, 1e-15));
    CHECK(In(MakeLines(14, 14), "is 0 at light 0.000834,") && In(MakeLines(16, 16), "turns a stored 0 into light 0.000834"));
    CHECK(Says("It is below 0 for light under 0.00083 (written out as 0), and a stored 0 decodes to light 0.00083, not black"));
    // SPIR-V, Lesson 17, Step 2; the eighth check
    CHECK(In(StepOf("17", 2), "SPIR-V is a list of words"));
    CHECK(In(Spec, "requires GLSL.Pow\ntitle The curve uses pow\n"));
    CHECK(Says("Run through the checks, with an eighth that looks for `pow` in the compiled shader, its SPIR-V (Lesson 17, "
               "Step 2: the binary form a shader is compiled to for Vulkan):"));
    // the Deeper box: the runs and the layer (make.out 57-64), the scripts named
    CHECK(In(MakeLines(57, 64), "VK_LAYER_KHRONOS_validation 1.4.357, VkLayer_khronos_validation.json (the Vulkan SDK's)"));
    CHECK(In(MakeLines(57, 64), "shadertool runs: 17, of which it ran without the validation layer: 0"));
    CHECK(In(MakeLines(57, 64), "9 renders with --strict (exit non-zero on any validation error), all exit 0"));
    CHECK(In(MakeLines(57, 64), "validation errors reported: 0") && In(MakeLines(63, 63), "llvmpipe (LLVM 21.1.7, 256 bits)"));
    CHECK(In(Variants, "17 renders with --strict (exit non-zero on any validation error): all exit 0"));
    CHECK(In(Variants, "of which it ran without the validation layer: 0") && In(Variants, "validation errors reported: 0"));
    CHECK(Count(Variants, " of 8 passing.") == 15 && Count(MakeLines(38, 46), " of 8 passing") == 8);
    CHECK(In(StepOf("10", 5), "validation layer"));
    CHECK(Says("Every render of `measure46.py` and `turn/variants.py` was made with `--strict` and exited without an error, "
               "every total reads \"of 8\", and the page's two commands, typed as printed, reported no validation error."));
    CHECK(In(ReadFile(L + "46/renders/make.py"), "measure46.cpp") && In(ReadFile(L + "46/renders/make.py"), "MSVC 19.51"));
    CHECK(Says("Six of the maintainer's scripts (not in your copy) made the numbers on this page."));
}

TRACE(byhand_step9_model)
{
    // the thirds: columns 0 to 170, 171 to 340, 341 to 511; edges at 170.7 and 341.3
    int first = -1, second = -1;
    for (int c = 0; c < 512; ++c) {
        const int t = static_cast<int>(std::floor((c + 0.5) / 512.0 * 3.0));
        if (t == 1 && first < 0) first = c;
        if (t == 2 && second < 0) second = c;
    }
    CHECK(first == 171 && second == 341);
    CHECK(Fmt("%.1f", 512 / 3.0) == "170.7" && Fmt("%.1f", 1024 / 3.0) == "341.3");
    CHECK(Says("| the third | which third of the width, in band 1: columns 0 to 170, 171 to 340, 341 to 511 | |"));
    CHECK(Says("The thirds' edges are at pixel x 170.7 and 341.3."));
    CHECK(Count(Page, "@figure bands\n") == 1);   // shown once, in Step 7
    CHECK(Says("the two agree there (Step 2), and decoding at 0.04045 the same."));
    CHECK(Fmt("%.5f", 12.92 * 0.0031308) == "0.04045");
    CHECK(Says("(`12.92 " TIMES " 0.0031308 = 0.04045`)"));
    // kGreen's blue: light 0.033, six times its share
    CHECK(Fmt("%.3f", Dec(0.2)) == "0.033" && std::lround(0.2 / Dec(0.2)) == 6);
    CHECK(In(Section("no Decode"), "(256, 160): (187, 188, 89)") && In(Section("the answer"), "(256, 160): (187, 188, 35)"));
    CHECK(Says("Mixed without decoding, that blue counts six times its share: band 2's middle stores a blue of 89 where 35 is "
               "right (Step 7's \"no Decode\")."));
    CHECK(In(StepOf("02", 3), "The top-left pixel is at (0.5, 0.5)"));
    CHECK(Says("`gl_FragCoord` (Lesson 02, Step 3) gives the pixel's position measured to its centre, so `gl_FragCoord.x` is "
               "the column plus .5, and it is rounded down first."));
    // the model at the check pixels, as the answer draws it: rows 32, 96, 160 are bands 0, 1, 2
    auto x = [](int col) { return (col + 0.5) / 512.0; };
    CHECK(Q(Enc(x(0))) == 3 && Q(Enc(x(2))) == 15 && Q(Enc(x(256))) == 188);
    CHECK(Q(Enc((1 - x(256)) * Dec(1.0))) == 187 && Q(Enc(x(256) * Dec(1.0))) == 188 && Q(Enc(x(256) * Dec(0.2))) == 35);
    CHECK(static_cast<int>(std::floor(84.5)) % 2 == 0 && static_cast<int>(std::floor(85.5)) % 2 == 1);
    CHECK(int(32 / 64) == 0 && int(96 / 64) == 1 && int(160 / 64) == 2);
}

TRACE(byhand_step10_questions)
{
    // Q1: light 0.2, encoded
    CHECK(Question("123.6", "0.5") && Fmt("%.1f", Enc(0.2) * 255) == "123.6");
    CHECK(Fmt("%.4f", -std::log(0.2) / 2.4) == "0.6706" && Fmt("%.5f", std::pow(0.2, 1 / 2.4)) == "0.51140");
    CHECK(Fmt("%.5f", 1.055 * std::pow(0.2, 1 / 2.4)) == "0.53953" && Fmt("%.5f", Enc(0.2)) == "0.48453");
    CHECK(Fmt("%.1f", std::pow(0.2, 1 / 2.2) * 255) == "122.7" && Fmt("%.1f", std::pow(0.2, 1 / 2.4) * 255) == "130.4");
    for (double wrong : {122.7, 130.4, 51.0}) CHECK(std::fabs(wrong - 123.6) > 0.5);
    CHECK(In(Questions, "Q1 enc(0.2) x 255 123.55"));
    CHECK(Says("`0.2^(1/2.4) = e^(ln 0.2 / 2.4) = e^-0.6706 = 0.51140`, `" TIMES " 1.055 = 0.53953`, `- 0.055 = 0.48453`, and `"
               TIMES " 255 = 123.6`: stored 124."));
    // Q2: a stored 0.55, as light
    CHECK(Question("0.2633", "0.003") && Fmt("%.4f", Dec(0.55)) == "0.2633");
    CHECK(Says("**A stored 0.55, as light.** A designer picks a green of 0.55, as stored. How much light is that?"));
    // each worked line from the one before it, as written (0.5735, then -1.3344)
    CHECK(Fmt("%.4f", 0.605 / 1.055) == "0.5735" && Fmt("%.4f", 2.4 * std::log(0.5735)) == "-1.3344");
    CHECK(Fmt("%.4f", std::exp(-1.3344)) == "0.2633");
    CHECK(Fmt("%.4f", std::pow(0.55, 2.2)) == "0.2684" && std::fabs(0.2684 - 0.2633) > 0.003 && 0.55 / Dec(0.55) > 2);
    // Q3: two columns on the line
    int cols = 0, cols_dec = 0;
    for (int c = 0; c < 512; ++c) { cols += (c + 0.5) / 512 <= 0.0031308; cols_dec += (c + 0.5) / 512 <= 0.04045; }
    CHECK(Question("2", "0.5") && cols == 2 && cols_dec == 21);
    CHECK(Fmt("%.3f", 0.0031308 * 512) == "1.603" && Fmt("%.5f", 0.5 / 512) == "0.00098");
    CHECK(Fmt("%.1f", 12.92 * (0.5 / 512) * 255) == "3.2" && std::lround((1.055 * std::pow(0.5 / 512, 1 / 2.4) - 0.055) * 255) == 1);
    CHECK(std::lround(12.92 * (1.5 / 512) * 255) == 10 && std::lround((1.055 * std::pow(1.5 / 512, 1 / 2.4) - 0.055) * 255) == 10);
    CHECK(Says("`(column + 0.5) / 512 " LE " 0.0031308` gives `column + 0.5 " LE " 1.603`: columns 0 and 1, two of the 512."));
    // Q4: band 2's blue at x = 0.25
    CHECK(Question("22.5", "0.6") && Fmt("%.1f", Enc(0.25 * Dec(0.2)) * 255) == "22.5");
    CHECK(Fmt("%.4f", 0.255 / 1.055) == "0.2417" && Fmt("%.4f", Dec(0.2)) == "0.0331" && Fmt("%.5f", 0.25 * Dec(0.2)) == "0.00828");
    CHECK(Fmt("%.5f", std::pow(0.00828, 1 / 2.4)) == "0.13568" && Fmt("%.4f", 1.055 * 0.13568 - 0.055) == "0.0881");
    CHECK(Fmt("%.1f", 0.0881 * 255) == "22.5" && Fmt("%.4f", Enc(0.25 * Dec(0.2))) == "0.0881");
    CHECK(In(Section("the answer"), "(128, 160): (224, 137, 23)") && Fmt("%.4f", 128.5 / 512) == "0.2510");
    CHECK(Fmt("%.1f", Enc(0.05) * 255) == "63.2" && Fmt("%.2f", 0.05 * 255) == "12.75");
    CHECK(Fmt("%.1f", 0.25 * Dec(0.2) * 255) == "2.1" && Fmt("%.1f", Enc(0.5 * Dec(0.2)) * 255) == "34.7");
    for (double wrong : {63.2, 12.75, 2.1, 34.7}) CHECK(std::fabs(wrong - 22.5) > 0.6);
    CHECK(Says("Measured, pixel (128, 160), where `x` is 0.2510, stores 23."));
    // Q5: encoded twice
    CHECK(Question("222.7", "1") && Fmt("%.1f", Enc(Enc(0.5)) * 255) == "222.7" && Fmt("%.4f", Enc(0.5)) == "0.7354");
    CHECK(Fmt("%.4f", std::log(0.7354) / 2.4) == "-0.1281" && Fmt("%.4f", std::pow(0.7354, 1 / 2.4)) == "0.8798");
    CHECK(Fmt("%.4f", 1.055 * std::pow(0.7354, 1 / 2.4)) == "0.9282" && Fmt("%.4f", Enc(0.7354)) == "0.8732");
    CHECK(std::fabs(187.5 - 222.7) > 1);
    CHECK(Passes("encoded twice", 3) && In(Section("encoded twice"), "(256, 32): (223, 223, 223)"));
    // measured in shadertool's _UNORM image (byhand_step1_stored reads its format), not in an _SRGB one
    CHECK(Says("The same arithmetic, measured in `shadertool`'s `_UNORM` image: a shader that encodes the light a second "
               "time before writing it stores 223 at the middle of the ramp (Step 11's \"encoded twice\")."));
    CHECK(Q(Enc(Enc(0.5))) == 223);
}

TRACE(byhand_step11_answer_notes)
{
    CHECK(In(StepOf("03", 7), "Declare the input: `layout(location = 0) in vec2 v_uv;`"));
    CHECK(In(StepOf("04", 5), "| `step(edge, x)` | 0 if `x` is below `edge`, 1 otherwise: a hard edge |"));
    CHECK(In(StepOf("04", 5), "| `mix(a, b, t)` |"));
    CHECK(In(StepOf("07", 2), "`floor(x)` is the whole number at or below `x`") && In(StepOf("07", 2), "`mod(a, 2.0)` is the remainder"));
    CHECK(Says("(`floor` and `mod`, Lesson 07, Step 2)") && Says("(Lesson 04, Step 5's table has it)"));
    // the compiled answer: no division left, two pow (commands.out)
    CHECK(In(Commands, "Pow (pow of a vec3): 2; OpFDiv (a division left for the GPU): 0"));
    CHECK(Says("the compiled answer has no division left in it (`commands.out`)."));
    // float32 notes (turn/f32.out) and the 2.5 ULP of a division (the specification's table)
    CHECK(In(F32, "e * (1.0 / 12.92) against e / 12.92: 20 of 256 differ, by at most 1 unit in the last place"));
    CHECK(In(F32, "(e + 0.055) * (1.0 / 1.055) against (e + 0.055) / 1.055: 224 of 256 differ, by at most 2 units"));
    CHECK(Says("by one unit in the last place for 20 of the 256 stored numbers, and `(e + 0.055) * (1.0 / 1.055)` from "
               "`(e + 0.055) / 1.055` by one or two for 224 of them"));
    CHECK(In(SpecText, "| code:OpFDiv(x,y)\n | 2.5 ULP for") && In(SpecText, ".Precision of Core SPIR-V Instructions"));
    // the mistakes, as turn/variants.out measured them
    CHECK(Passes("the answer", 8));
    CHECK(Passes("not encoded", 2) && In(Section("not encoded"), "(256, 32): (128, 128, 128)"));
    CHECK(Passes("the 2.2 shortcut", 6) && In(Section("the 2.2 shortcut"), "(0, 32): (11, 11, 11), (2, 32): (23, 23, 23)"));
    CHECK(Passes("no straight line near black", 7) && In(Section("no straight line near black"), "(0, 32): (1, 1, 1)"));
    CHECK(Passes("the line and the power swapped", 4) && In(Section("the line and the power swapped"), "(256, 32): (255, 255, 255)"));
    CHECK(Passes("the exponent 2.4, not 1 / 2.4, in Encode", 4) &&
          In(Section("the exponent 2.4, not 1 / 2.4, in Encode"), "(256, 32): (37, 37, 37)"));
    CHECK(Passes("encoded twice", 3) && In(Section("encoded twice"), "(256, 160): (223, 223, 103)"));
    CHECK(Passes("mixed as numbers in the third band", 7) && In(Section("mixed as numbers in the third band"), "(256, 160): (127, 128, 26)"));
    CHECK(Passes("mixed as light, not encoded", 7) && In(Section("mixed as light, not encoded"), "(256, 160): (127, 128, 4)"));
    CHECK(Passes("the middle third the number 0.5", 7) && In(Section("the middle third the number 0.5"), "(256, 96): (128, 128, 128)"));
    CHECK(Passes("the stripes without floor", 7) && In(Section("the stripes without floor"), "(84, 96): (128, 128, 128)"));
    CHECK(Passes("the stripes two pixels wide", 7) && In(Section("the stripes two pixels wide"), "(85, 96): (0, 0, 0)"));
    CHECK(Passes("the stripes a solid grey 0.5", 6));
    CHECK(Passes("the bands upside down", 1));
    CHECK(Passes("no Decode", 7) && In(Section("no Decode"), "(256, 160): (187, 188, 89)"));
    CHECK(Says("- **not encoded**, the curve left out both ways: 2 of 8, only the stripes pass. The middle of the ramp is 128."));
    CHECK(Says("- **the 2.2 shortcut**, both ways: 6 of 8. Column 0 is 11 and column 2 is 23, where the curve gives 3 and 15."));
    CHECK(Says("- **encoded twice**: 3 of 8. Band 2's middle is rgb(223, 223, 103)."));
    CHECK(Says("- **the bands upside down**: 1 of 8."));
    CHECK(In(Section("no straight line near black"), "failing: [\"At light 0.001, the curve's straight line stores 3\"]"));
    CHECK(Says("- **no straight line near black**, both ways: 7 of 8, the check on column 0 (Step 7)."));
    // with a kGreen of (0, 1, 0), no Decode draws the answer's picture (turn/variants.py, picture against picture)
    CHECK(In(Variants, "\nwith a kGreen of (0, 1, 0), no Decode            0 of 131072 pixels differ from the answer with "
                       "that kGreen\n"));
    CHECK(In(ReadFile(L + "46/turn/variants.py"), "G010 = ('const vec3 kGreen = vec3(0.0, 1.0, 0.2);', 'const vec3 kGreen = "
                                                  "vec3(0.0, 1.0, 0.0);')"));
    CHECK(Says("with a `kGreen` of (0, 1, 0), the answer and its \"no `Decode`\" drew the same picture, not one pixel "
               "different, so no check could see it."));
    // the given block: this shader reads none of the push constants
    CHECK(!In(Answer, "pc.") && Says("the push-constant block is Lesson 04's (this shader reads none of its members)"));
    CHECK(Says("- **`main`**: Step 9's bands, line for line; `int(v_uv.y * 4.0)` is the band, 0 to 3, and `floor(x * 3.0)` "
               "the third, 0 to 2."));
    CHECK(In(Answer, "int band = int(v_uv.y * 4.0);") && In(Answer, "float third = floor(x * 3.0);"));
}

TRACE(byhand_step12_tests)
{
    // each @tests row: the spec's title and its pixel
    CHECK(In(Spec, "title At light 0.001, the curve's straight line stores 3"));
    CHECK(In(Spec, "pixel 2 32 rgb 15 15 15") && In(Spec, "pixel 256 32 rgb 188 188 188"));
    CHECK(In(Spec, "pixel 84 96 rgb 0 0 0") && In(Spec, "pixel 85 96 rgb 255 255 255"));
    CHECK(In(Spec, "pixel 256 96 rgb 188 188 188") && In(Spec, "pixel 256 160 rgb 187 188 35"));
    for (const char* t : {"Near black, the curve and not the 2.2 shortcut", "Half the light is stored as 188",
                          "The stripes: an even column is black", "The stripes: the odd column next to it is white",
                          "A solid half of the light matches the stripes beside it", "Red and green mixed as light",
                          "The curve uses pow"}) {
        CHECK(In(Spec, std::string("title ") + t + "\n"));
        CHECK(In(Page, std::string("\n") + t + " | "));
        CHECK(In(Commands, std::string("ok       ") + t + "\n"));
    }
    CHECK(Count(Page, "**Done when** all eight pass") == 2);
    // each pixel row names its tolerance, as the spec gives it
    CHECK(In(Page, "| pixel (0, 32): 3 3 3, within 1\n") && In(Spec, "pixel 0 32 rgb 3 3 3 tol 1\n"));
    for (const char* row : {"| pixel (2, 32): 15 15 15, within 3\n", "| pixel (256, 32): 188 188 188, within 3\n",
                            "| pixel (84, 96): 0 0 0, within 3\n", "| pixel (85, 96): 255 255 255, within 3\n",
                            "| pixel (256, 96): 188 188 188, within 3\n", "| pixel (256, 160): 187 188 35, within 3\n"})
        CHECK(In(Page, row));
    for (const char* line : {"pixel 2 32 rgb 15 15 15 tol 3\n", "pixel 256 32 rgb 188 188 188 tol 3\n", "pixel 84 96 rgb 0 0 0 tol 3\n",
                             "pixel 85 96 rgb 255 255 255 tol 3\n", "pixel 256 96 rgb 188 188 188 tol 3\n",
                             "pixel 256 160 rgb 187 188 35 tol 3\n"})
        CHECK(In(Spec, line));
    // At work: 187.52, Step 5 measured 187; Lesson 33's normals
    CHECK(Says("reads back as 187 or 188 (light 0.5 is 187.52 of 255; Step 5 measured 187)"));
    CHECK(In(StepOf("33", 1), "A normal for every texel"));
    CHECK(Says("a texture of data (normals, Lesson 33; roughness) is `_UNORM`, because its numbers are not light."));
}

TRACE(byhand_where_next)
{
    // each later lesson named, as it is now
    CHECK(In(ReadFile(L + "47/lesson.md"), "\n@fixit 46a\n"));
    CHECK(In(Fold(Fixit), "follows Lesson 46: \"a fade mixes light, not numbers\", so it decodes the two colours and mixes "
                          "them. The designer says the middle is too dark"));
    CHECK(Says("its warm-up, fixit 46a, is a colleague's fade that mixes its two colours as light and still comes out too dark."));
    CHECK(In(StepOf("49", 7), "*SRGB* is UNORM bytes holding the sRGB encoding of light ([Lesson 46](lesson:46), Step 1"));
    CHECK(In(StepOf("49", 12), "Lesson 46's curve") && In(StepOf("49", 13), "SRGB's R, G and B through Lesson 46's curve first"));
    CHECK(Says("its Step 7 calls an `_SRGB` format UNORM bytes holding this lesson's encoding, and its Steps 12 and 13 decode "
               "and encode such texels through this lesson's curve."));
    CHECK(In(StepOf("56", 3), "neither `_SRGB` format above may be a storage image on this GPU"));
    CHECK(In(StepOf("56", 3), "An image a shader reads and writes by its integer texel coordinates, with imageLoad and "
                              "imageStore, rather than sampling it or drawing into it"));
    CHECK(Says("[Lesson 56](lesson:56), Step 3: its shader encodes with this curve itself, because neither `_SRGB` format "
               "there may be a storage image (an image a shader writes by its texel coordinates, rather than drawing into "
               "it) on the course's GPU."));
    CHECK(In(StepOf("62", 17), "image does it on every write") &&
          In(StepOf("62", 17), "on the course's GPU, the 4 samples are averaged as light and the average encoded"));
    CHECK(Says("[Lesson 62](lesson:62), Step 17: an `_SRGB` image does the encoding on every write, and on the course's GPU "
               "its resolve averages the samples as light."));
}

TRACE(byhand_deeper_straight_start)
{
    CHECK(std::lround(std::pow(0.0001, 1 / 2.4) * 255) == 5 && std::lround(std::pow(0.0003, 1 / 2.4) * 255) == 9);
    CHECK(std::lround(12.92 * 0.0001 * 255) == 0 && std::lround(12.92 * 0.0003 * 255) == 1);
    CHECK(Says("light 0.0001 would already be stored as 5 of 255 and light 0.0003 as 9, where the line stores 0 and 1 "
               "(worked out, not measured)."));
    CHECK(Fmt("%.5f", 12.92 * 0.0031308) == "0.04045" && Fmt("%.5f", 1.055 * std::pow(0.0031308, 1 / 2.4) - 0.055) == "0.04045");
    CHECK(Fmt("%.1f", 1.055 / 2.4 * std::pow(std::pow(0.055 / 1.055, 2.4), 1 / 2.4 - 1)) == "27.5");
    CHECK(In(MakeLines(15, 15), "with slope 27.5 there"));
}

TRACE(byhand_fixit_46a)
{
    // fixit 46a's page (shown on Lesson 47's page): every number from fixits/46a/shortcut.out or broken.txt
    CHECK(In(Shortcut, "fixed              fixit.spec: 3 of 3 passing.  validation errors: 0"));
    CHECK(In(Shortcut, "the 2.2 shortcut   fixit.spec: 3 of 3 passing.  validation errors: 0"));
    CHECK(In(Shortcut, "all 16384 pixels: at most 3 of 255 apart"));
    CHECK(In(Fold(Fixit), "it is never more than 3 of 255 from the curve, inside the checks' tolerance of 4."));
    CHECK(Count(ReadFile(C + "originals/fixit/46a-the-fade-is-dark-and-so-are-its-ends/fixit.spec"), " tol 4\n") == 3);
    CHECK(In(Shortcut, "the middle's green is light 0.217; written as a number it is stored 55, which is light 0.038"));
    CHECK(In(Shortcut, "the green 0.55 is light 0.263; the broken picture stores at pixel (2, 32) a green of 67"));
    CHECK(In(Shortcut, "the fade's darkest channel: the number 0.2, light 0.033"));
    CHECK(In(Fold(Fixit), "the middle's green is light 0.217, and written out as the number 0.217, stored 55, it is shown "
                          "as 0.038 of the light."));
    CHECK(In(Fold(Fixit), "the designer's 0.55 green is written as its light, 0.263, stored 67."));
    CHECK(In(Fold(Fixit), "whose darkest channel is the number 0.2, light 0.033."));
    const std::string broken = ReadFile(F + "broken.txt");
    CHECK(In(broken, "pixel (2, 32) is rgb(253, 67, 10), expected rgb(254, 140, 56)"));
    CHECK(In(broken, "pixel (128, 32) is rgb(131, 55, 93), expected rgb(190, 128, 163)"));
    CHECK(In(broken, "pixel (253, 32) is rgb(11, 44, 175), expected rgb(58, 115, 216)"));
    CHECK(In(Fold(Fixit), "near the left end 253 67 10 where 254 140 56 is expected, in the middle 131 55 93 where 190 128 "
                          "163 is, near the right end 11 44 175 where 58 115 216 is."));
    CHECK(In(ReadFile(F + "fixed.txt"), "3 of 3 passing."));
    CHECK(In(StepOf("46", 2), "the shortcut is from 2 below to 8 above the curve"));
}
