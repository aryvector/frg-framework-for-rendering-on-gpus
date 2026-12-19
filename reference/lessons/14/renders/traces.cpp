// Lesson 14's checks for maintainer/tools/traces.py 14. A shader lesson: its code blocks are GLSL, a formula and shell
// commands, which renders/variants.py lists in NOT_CODE (make.py, recheck.py, claims.py and turn/variants.py render
// and run them, on Windows 11 with lavapipe). What this file checks:
//   byhand_blocks_are_the_files: each GLSL block on the page is, character for character, a file that ran: the
//     colleague's renders/slow.frag (Step 7), and the answer shaders/step-10.frag's declarations and main (Step 10).
//   the other byhand_ traces: every number the page works out by arithmetic, from the page's own formulas, and every
//     measured number it quotes, found in the run that measured it (make.out, recheck.out, claims.out and
//     turn/variants.out), and the quoted words of the Vulkan specification in spirvenv-1.4.357.excerpt.txt.
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace {
const std::string L = FRGP_REPO "/reference/lessons/14/";

std::string ReadFile(const std::string& path)
{
    std::ifstream f(path);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

// The fenced blocks of lesson.md, each with its lines' trailing spaces dropped.
std::vector<std::string> PageBlocks()
{
    std::vector<std::string> blocks;
    std::istringstream md(ReadFile(L + "lesson.md"));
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

bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
int Stored(double v01) { return static_cast<int>(std::lround(std::min(1.0, std::max(0.0, v01)) * 255.0)); }

const std::string Make = ReadFile(L + "renders/make.out");
const std::string Recheck = ReadFile(L + "renders/recheck.out");
const std::string Claims = ReadFile(L + "renders/claims.out");
const std::string Variants = ReadFile(L + "turn/variants.out");
const std::string Spec = ReadFile(FRGP_REPO "/course/shader-specs/lesson14.spec");
bool In(const std::string& out, const std::string& text) { return out.find(text) != std::string::npos; }
// The text with every run of spaces and line breaks made one space, so a quote holds however the page is wrapped.
std::string Flat(const std::string& t)
{
    std::string out;
    for (char c : t) {
        const bool space = c == ' ' || c == '\n' || c == '\r';
        if (space && (out.empty() || out.back() == ' ')) continue;
        out += space ? ' ' : c;
    }
    return out;
}

// The numbers after a row's name in a table of runs: "  slow       157.21  157.46  154.09", after the header line.
std::vector<double> Row(const std::string& out, const std::string& header, const std::string& name)
{
    size_t at = out.find(header);
    if (at == std::string::npos) return {};
    std::istringstream s(out.substr(at));
    std::string line;
    std::getline(s, line);
    while (std::getline(s, line)) {
        std::istringstream w(line);
        std::string first;
        w >> first;
        if (first != name) continue;
        std::vector<double> v;
        double x;
        while (w >> x) v.push_back(x);
        return v;
    }
    return {};
}
double Lo(const std::vector<double>& v) { return v.empty() ? -1 : *std::min_element(v.begin(), v.end()); }
double Hi(const std::vector<double>& v) { return v.empty() ? -1 : *std::max_element(v.begin(), v.end()); }
double Mid(std::vector<double> v) { std::sort(v.begin(), v.end()); return v.size() == 3 ? v[1] : -1; }

const std::string Runs = "median ms per frame, 1024 x 1024 (three runs):";
const std::string RunsRe = "median ms per frame, 1024 x 1024, 20 frames (three runs";

// The colleague's colour for light i, as the shader computes it, 0 to 1 per channel.
std::vector<double> Colour(int i)
{
    std::vector<double> c;
    for (double o : {0.0, 0.33, 0.67}) c.push_back(0.5 + 0.5 * std::cos(6.2831853 * (i / 64.0 + o)));
    return c;
}
} // namespace

TRACE(byhand_blocks_are_the_files)
{
    CHECK(HasBlock(ReadFile(L + "renders/slow.frag")));         // Step 7: the colleague's file, whole
    const std::string answer = ReadFile(L + "shaders/step-10.frag");
    const size_t main = answer.find("void main()\n");
    CHECK(main != std::string::npos);
    CHECK(HasBlock(answer.substr(0, main)));                     // Step 10: the declarations, up to main
    CHECK(HasBlock(answer.substr(main)));                        // Step 10's answer: main, to the end
    CHECK(ReadFile(L + "renders/near4.frag") == answer);         // make.py's near4.frag is the answer
    CHECK(ReadFile(FRGP_REPO "/course/lessons/renders/14/slow.frag") == ReadFile(L + "renders/slow.frag"));
    CHECK(In(Claims, "the course's lessons/renders/14/slow.frag is renders/slow.frag"));
    CHECK(In(ReadFile(L + "turn/variants.py"), "REF = (H.parent / 'shaders' / 'step-10.frag').read_text()"));
    CHECK(In(ReadFile(L + "turn/variants.py"), "SLOW = (H.parent / 'renders' / 'slow.frag').read_text()"));
}

TRACE(byhand_step1_bench)
{
    // @terminal renders/make.out 2-4: the colleague's run
    CHECK(In(Make, "[shadertool]   frame 1: 50.39 ms (it may include the driver compiling the shader)\n"
                   "[shadertool]   frames 2 to 20: best 21.47 ms, median 23.34 ms, worst 28.01 ms"));
    // the median is shadertool's rest[rest.size() / 2] of the 19 sorted frames: index 9, the 10th
    CHECK(In(ReadFile(FRGP_REPO "/course/shadertool/src/main.cpp"), "rest[rest.size() / 2]"));
    CHECK(19 / 2 == 9);
    // what ran (Step 1's machine; Deeper: how the times were made)
    CHECK(In(Recheck, "  CPU: AMD Ryzen 5 9600X 6-Core Processor, 12 logical processors\n"));
    CHECK(In(Recheck, "deviceName = llvmpipe (LLVM 21.1.7, 256 bits)") && In(Recheck, "driverInfo = Mesa 25.2.8 ")
          && In(Recheck, "apiVersion = 1.4.318"));
    CHECK(In(Recheck, "Khronos Validation Layer 1.4.357"));
    CHECK(In(ReadFile(L + "renders/make.py"), "'--headless', '--size', '1024', '1024', '--frames', '20', '--bench'"));
    CHECK(In(ReadFile(L + "renders/recheck.py"), "'--headless', '--size', '1024', '1024', '--frames', '20', '--bench'"));
}

TRACE(byhand_step2_costs)
{
    const auto slow = Row(Make, Runs, "slow"), half = Row(Make, Runs, "half"), noexp = Row(Make, Runs, "noexp");
    const auto nocos = Row(Make, Runs, "nocos"), dots = Row(Make, Runs, "dots");
    CHECK(slow.size() == 3 && half.size() == 3 && noexp.size() == 3 && nocos.size() == 3 && dots.size() == 3);
    CHECK(Lo(half) / Hi(slow) > 0.46 && Hi(half) / Lo(slow) < 0.51);           // about half
    CHECK(std::lround(Lo(noexp)) == 20 && std::lround(Hi(noexp)) == 22);       // 20 to 22 ms
    CHECK(std::lround(Lo(slow)) == 23 && std::lround(Hi(slow)) == 24);         // against 23 to 24
    // "saves little, if anything: ... a gap about the size of the variation between runs, or smaller", in this session
    // (make.out, recheck.out) and in the earlier one (make.s1.out, recheck.s1.out): the middles under 11 per cent apart,
    // and their gap at most 1.2 times the spread of the session's seven runs of slow (At work)
    for (const auto& [mk, rc] : {std::pair{Make, Recheck}, std::pair{ReadFile(L + "renders/make.s1.out"), ReadFile(L + "renders/recheck.s1.out")}}) {
        const auto sl = Row(mk, Runs, "slow"), ne = Row(mk, Runs, "noexp");
        auto seven = sl;
        for (double x : Row(rc, RunsRe, "slow")) seven.push_back(x);
        const size_t m = mk.find("median ");                                     // the bench run of slow.frag, first
        seven.push_back(m == std::string::npos ? -1 : std::stod(mk.substr(m + 7)));
        CHECK(sl.size() == 3 && ne.size() == 3 && seven.size() == 7 && Lo(seven) > 0);
        CHECK(Mid(sl) > Mid(ne) && 1 - Mid(ne) / Mid(sl) < 0.11);
        CHECK(Mid(sl) - Mid(ne) <= 1.2 * (Hi(seven) - Lo(seven)));
    }
    CHECK(Near(Mid(slow) - Mid(noexp), 1.30, 0.005));                           // this session: 1.30 against a spread of 2.31
    CHECK(1 - Hi(nocos) / Lo(slow) > 0.59 && 1 - Lo(nocos) / Hi(slow) < 0.65); // about 60 per cent gone
    CHECK(std::lround(Lo(dots) * 10) == 39 && std::lround(Hi(dots) * 10) == 41); // 3.9 to 4.1 ms
    // the figure's last bar is the multiply of Step 3
    const std::string d = ReadFile(L + "diagrams.py");
    CHECK(d.find("('mul', '/ 8.0 written as * 0.125', 'amber')]") != std::string::npos);
}

TRACE(byhand_step3_compiler)
{
    CHECK(In(ReadFile(L + "renders/mul.frag"), "+ 0.5) * 0.125;"));
    const auto slow = Row(Make, Runs, "slow"), mul = Row(Make, Runs, "mul");
    CHECK(std::lround(Lo(mul)) == 21 && std::lround(Hi(mul)) == 22);           // 21 to 22 ms, against 23 to 24
    {                                                                          // a gap no bigger than the variation
        auto seven = slow;
        for (double x : Row(Recheck, RunsRe, "slow")) seven.push_back(x);
        seven.push_back(23.34);
        CHECK(seven.size() == 7 && std::fabs(Mid(slow) - Mid(mul)) < Hi(seven) - Lo(seven));
    }
    CHECK(In(Make, "  slow and mul: the same machine code"));
    CHECK(In(ReadFile(L + "renders/div3.frag"), "x / 3.0") && In(ReadFile(L + "renders/div8.frag"), "x / 8.0"));
    CHECK(In(Make, "  div3      vdivps 1") && In(Make, "  div8      vdivps 0"));
    // the one vdivps, with its operands: %ymm registers, 256 bits, eight lanes of 32 bits (Lesson 13, Step 5)
    CHECK(In(Claims, "== the division make.py counts in div3.frag's machine code (fs_variant_whole), with its operands\n"
                     "  vdivps\t%ymm3, %ymm16, %ymm16\n"));
    CHECK(256 / 32 == 8 && In(ReadFile(FRGP_REPO "/reference/lessons/13/lesson.md"), "256-bit vector registers, eight lanes of 32 bits"));
    // "it prints them, on every run": Lesson 13 drew each shader twice with GALLIVM_DEBUG=asm, and both runs printed it
    CHECK(In(Flat(ReadFile(FRGP_REPO "/reference/lessons/13/lesson.md")), "`GALLIVM_DEBUG=asm` set, which makes lavapipe print the machine code it makes, on every run: each shader was drawn twice, and both runs printed it."));
    CHECK(In(ReadFile(L + "renders/make.py"), "env={**ENV, 'GALLIVM_DEBUG': 'asm'}") && !In(ReadFile(L + "renders/make.py"), "CACHE"));
    CHECK(!In(ReadFile(L + "lesson.md"), "SHADER_CACHE"));                       // the page claims nothing about a cache
    // dividing by 8 and multiplying by 0.125 agree for every float tried; by 3 and by (1/3) do not
    bool same8 = true, differ3 = false;
    int64_t worst3 = 0;                                                      // ULPs between x / 3 and x * (1 / 3)
    uint32_t bits = 1;
    for (int tried = 0; tried < 2000000;) {                                 // two million finite floats
        bits = bits * 1664525u + 1013904223u;
        float x;
        std::memcpy(&x, &bits, 4);
        if (!std::isfinite(x)) continue;
        ++tried;
        volatile float a = x / 8.0f, b = x * 0.125f, c = x / 3.0f, e = x * (1.0f / 3.0f);
        if (std::memcmp((const void*)&a, (const void*)&b, 4) != 0) same8 = false;
        if (c != e) differ3 = true;
        float cf = c, ef = e;
        int32_t ci, ei;
        std::memcpy(&ci, &cf, 4);
        std::memcpy(&ei, &ef, 4);
        if ((ci < 0) == (ei < 0)) worst3 = std::max<int64_t>(worst3, std::llabs(int64_t(ci) - int64_t(ei)));
        else if (cf != ef) worst3 = 99;                                       // opposite signs: count it as far off
    }
    CHECK(same8 && differ3);
    CHECK(worst3 == 1);                                                      // never more than 1 ULP apart, and sometimes 1
    CHECK(0.125f * 8.0f == 1.0f && (1.0f / 3.0f) * 3.0 != 1.0);             // 0.125 held exactly, 1/3 not
    // the Deeper box's quotes, from the 1.4.357 specification source
    const std::string sp = ReadFile(L + "renders/spirvenv-1.4.357.excerpt.txt");
    CHECK(In(sp, "Vulkan-Docs/v1.4.357/appendices/spirvenv.adoc") && In(sp, "= Vulkan Environment for SPIR-V"));
    CHECK(In(sp, "=== Evaluation of Expressions") && In(sp, "rearrange floating-point operations using any of the\n"
                                                            "mathematical properties governing the expressions in precise arithmetic"));
    CHECK(In(sp, "a different number of rounding steps"));
    CHECK(In(sp, "This rearrangement can: be prevented for particular operations by using the\ncode:NoContraction decoration."));
    CHECK(In(sp, "=== Precision of Individual Operations") && In(sp, "| Single precision, unless decorated with RelaxedPrecision"));
    CHECK(In(sp, "| code:OpFDiv(x,y)\n | 2.5 ULP for [eq]#{vert}y{vert} = 0# or [eq]#{vert}y{vert}# in the range [2^-126^, 2^126^]."));
}

TRACE(byhand_step4_what_only_you_know)
{
    CHECK(Near(1 / std::exp(-6.4), 600, 5) && 255 * std::exp(-6.4) < 0.5);    // about 1/600, under half a level
    CHECK(0.008 * 800 == 6.4);
    CHECK(In(Recheck, "the most one such light adds, at full brightness: 0.42 of a level of 255"));
    CHECK(In(Recheck, "the most all of them add together, in one channel of one pixel: 0.60 of a level"));
    CHECK(In(ReadFile(L + "renders/skip_all.frag"), "if (r2 < 0.008)"));
    const auto slow = Row(Make, Runs, "slow"), skip = Row(Make, Runs, "skip_all"), near4 = Row(Make, Runs, "near4");
    CHECK(std::lround(Lo(skip) * 10) == 74 && std::lround(Hi(skip) * 10) == 79); // 7.4 to 7.9 ms
    CHECK(Near(Lo(slow) / Hi(skip), 2.9, 0.05) && Near(Hi(slow) / Lo(skip), 3.2, 0.05)); // Step 5: about three times
    CHECK(In(Make, "skip_all  largest difference 1 of 255, in 7614 of 64000 pixels"));
    CHECK(std::lround(100.0 * 7614 / 64000) == 12);
    CHECK(Lo(near4) == 1.35 && Hi(near4) == 1.36);                              // 1.35 to 1.36 ms
    CHECK(std::lround(Lo(slow)) == 23 && std::lround(Hi(slow)) == 24);
    // between 17 and 18 times: 22.96 / 1.36 = 16.9 at the least, 23.84 / 1.35 = 17.7 at the most (Deeper)
    CHECK(Lo(slow) == 22.96 && Hi(slow) == 23.84);
    CHECK(Near(22.96 / 1.36, 16.9, 0.05) && Near(23.84 / 1.35, 17.7, 0.05));
    CHECK(std::lround(22.96 / 1.36) == 17 && std::lround(23.84 / 1.35) == 18);
    CHECK(In(Make, "near4     largest difference 1 of 255, in 10 of 64000 pixels"));
}

TRACE(byhand_step5_amdahl)
{
    auto most = [](double p) { return 1 / (1 - p); };
    CHECK(Near(most(0.5), 2, 1e-12) && Near(most(0.2), 1.25, 1e-12));
    const auto dots = Row(Make, Runs, "dots");
    CHECK(std::lround(Lo(dots) * 10) == 39 && std::lround(Hi(dots) * 10) == 41);
}

TRACE(byhand_step7_colleague)
{
    CHECK(Near((0 + 0.5) / 8.0, 0.0625, 1e-12));
    CHECK(Near(0.05 * 0.05 * 800, 2.0, 1e-12) && Near(std::exp(-2.0), 0.14, 0.005));
    CHECK(7 / 8 == 0 && 63 / 8 == 7 && 63 % 8 == 7);                         // int / keeps the whole part
    CHECK(In(Claims, "--file lessons/renders/14/slow.frag --check shader-specs/lesson14.spec --verbose\n"
                     "  FAILED   The corner is rounded down, with floor\n  9 of 10 passing."));
    CHECK(In(Variants, "the colleague (renders/slow.frag)  9 of 10 passing.  failing: ['The corner is rounded down, with floor']"));
    CHECK(In(Claims, "--file lessons/renders/14/slow.frag --headless --size 1024 1024 --frames 20 --bench\n"
                     "[shadertool] bench: 1024 x 1024, 20 frames"));
}

TRACE(byhand_step8_symbols)
{
    // pixel (42, 12) of 320 by 200
    const double ux = 42.5 / 320, uy = 12.5 / 200;
    CHECK(Near(ux, 0.1328, 0.00005) && Near(uy, 0.0625, 1e-12));
    const double gx = ux * 8 - 0.5, gy = uy * 8 - 0.5;
    CHECK(Near(gx, 0.5625, 1e-12) && Near(gy, 0, 1e-12));
    const int cx = static_cast<int>(std::floor(gx)), cy = static_cast<int>(std::floor(gy));
    CHECK(cx == 0 && cy == 0);
    std::vector<int> idx;
    for (int k = 0; k < 4; ++k) idx.push_back(8 * (cy + k / 2) + (cx + k % 2));
    CHECK((idx == std::vector<int>{0, 1, 8, 9}));
    // rounding down against rounding towards zero
    CHECK(std::floor(-0.3) == -1 && static_cast<int>(-0.3) == 0);
    // a centre a whole cell away: e^(-800 x 0.125^2) = e^-12.5, under 0.000004
    CHECK(Near(800 * 0.125 * 0.125, 12.5, 1e-12) && std::exp(-12.5) < 0.000004);
    // centres on whole numbers: light (x, y)'s centre ((x, y) + 0.5) / 8, times 8, minus 0.5, is (x, y)
    for (int x = 0; x < 8; ++x) CHECK(Near((x + 0.5) / 8 * 8 - 0.5, x, 1e-12));
}

TRACE(byhand_step9_questions)
{
    // 1. which light
    CHECK(8 * 3 + 4 == 28 && 28 % 8 == 4 && 28 / 8 == 3 && 8 * 4 + 3 == 35);
    CHECK(In(Variants, "the index the other way round      6 of 10 passing."));
    CHECK(In(Variants, "(179, 87): (5, 218, 154)") && In(Spec, "pixel 179 87 rgb 10 141 227 tol 3"));
    // light 35's colour is what the swapped index draws at light 28's centre; light 28's is the check's
    for (int ch = 0; ch < 3; ++ch) {
        CHECK(std::abs(Stored(Colour(35)[ch]) - std::vector<int>{5, 218, 154}[ch]) <= 3);
        CHECK(std::abs(Stored(Colour(28)[ch]) - std::vector<int>{10, 141, 227}[ch]) <= 3);
    }
    // 2. between two lights
    CHECK(Near(42.5 / 320 * 8, 1.0625, 1e-12) && Near(42.5 / 320 * 8 - 0.5, 0.5625, 1e-12));
    CHECK(std::floor(1.0625) == 1);
    CHECK(In(Variants, "no - 0.5                           8 of 10 passing.  failing: ['Between two lights, both still add', "
                       "'Between two lights in a column, both add too']"));
    CHECK(In(Variants, "(42, 12): (23, 5, 7)") && In(Spec, "pixel 42 12 rgb 28 6 8 tol 3"));
    // 3. at the left edge
    CHECK(Near(2.5 / 320 * 8 - 0.5, -0.4375, 1e-12) && std::floor(-0.4375) == -1 && static_cast<int>(-0.4375) == 0);
    CHECK(In(Spec, "pixel 2 12 rgb 23 6 6 tol 3"));
    CHECK(In(Variants, "int() in place of floor            9 of 10 passing."));
    CHECK(In(Variants, "against the colleague: 10 of 64000 pixels differ, by up to 1 of 255; against the answer: 0 of 64000 pixels differ"));
    // 4. clamped instead of skipped: pixel (19, 1)
    CHECK(Near(19.5 / 320 * 8 - 0.5, -0.0125, 1e-12) && Near(1.5 / 200 * 8 - 0.5, -0.44, 1e-12));
    int zeros = 0;
    for (int k = 0; k < 4; ++k) {
        const int x = std::clamp(-1 + k % 2, 0, 7), y = std::clamp(-1 + k / 2, 0, 7);
        zeros += (x == 0 && y == 0);
    }
    CHECK(zeros == 4);
    CHECK(In(Variants, "the cell clamped, not skipped      3 of 10 passing.") && In(Variants, "(19, 1): (91, 23, 23)"));
    CHECK(In(Spec, "pixel 19 1 rgb 23 6 6 tol 3"));
    CHECK(Near(91.0 / 23, 4, 0.05));                                             // about four times as much
    // 5. what leaving 60 lights out can cost
    CHECK(Near(800 * 0.015625, 12.5, 1e-12) && Near(std::exp(-12.5), 0.0000037, 0.00000005));
    CHECK(Near(60 * std::exp(-12.5) * 255, 0.057, 0.0005) && 60 * std::exp(-12.5) * 255 < 0.1);
    CHECK(In(Spec, "tol 3"));
    // 6. the most an if could give
    const auto slow = Row(Make, Runs, "slow"), dots = Row(Make, Runs, "dots");
    CHECK(std::lround(Mid(slow) * 10) == 230 && std::lround(Mid(dots) * 100) == 396);
    CHECK(Near(23.0 / 3.96, 5.8, 0.05) && Near(23.0 - 3.96, 19.04, 1e-9) && Near(23.0 / 19.04, 1.2, 0.05));
    CHECK(Near(Mid(slow) / Mid(dots), 5.8, 0.05));                              // the same from make.out's own numbers
    const auto skip = Row(Make, Runs, "skip_all");
    CHECK(Near(Lo(slow) / Hi(skip), 3, 0.1) && Near(Hi(slow) / Lo(skip), 3, 0.25)); // the if: about three times (Step 4)
}

TRACE(byhand_step10_answer)
{
    // @terminal renders/make.out 5-7: the answer's run, in the same session as the colleague's
    CHECK(In(Make, "[shadertool]   frames 2 to 20: best 21.47 ms, median 23.34 ms, worst 28.01 ms\n"
                   "[shadertool] bench: 1024 x 1024, 20 frames\n"
                   "[shadertool]   frame 1: 51.02 ms (it may include the driver compiling the shader)\n"
                   "[shadertool]   frames 2 to 20: best 1.35 ms, median 1.46 ms, worst 1.56 ms"));
    CHECK(std::lround(23.34 / 1.46) == 16);
    // the answer's comment: each other light adds under 0.000004
    CHECK(In(ReadFile(L + "shaders/step-10.frag"), "each other adds under 0.000004") && std::exp(-12.5) < 0.000004);
    CHECK(In(Variants, "the answer                         10 of 10 passing.  failing: []"));
    CHECK(In(Claims, "--file yours.frag --check shader-specs/lesson14.spec --verbose\n  10 of 10 passing."));
    // the mistakes, as the list gives them
    CHECK(In(Variants, "no skip outside the grid           6 of 10 passing.  failing: ['No light beyond the left edge', "
                       "'No light beyond the top edge', 'No light beyond the right edge', 'No light beyond the bottom edge']"));
    CHECK(In(Variants, "the cell clamped, not skipped      3 of 10 passing.") && In(Variants, "\x7b(19, 12): (255, 132, 132)"));
    CHECK(In(Variants, "the last column and row skipped    7 of 10 passing.  failing: ['Light 63, bottom right, is there too', "
                       "'No light beyond the right edge', 'No light beyond the bottom edge']"));
    CHECK(In(Variants, "(299, 187): (0, 0, 0)") && In(Variants, "(317, 187): (0, 0, 0), (19, 198): (0, 0, 0)\x7d"));
    CHECK(In(Variants, "round in place of floor            7 of 10 passing.  failing: ['Between two lights, both still add', "
                       "'Between two lights in a column, both add too', 'The corner is rounded down, with floor']"));
    CHECK(In(Variants, "round against no - 0.5             0 of 64000 pixels differ"));
    CHECK(In(Variants, "three corners, k < 3               8 of 10 passing.  failing: ['Between two lights in a column, both add too', "
                       "'No light beyond the top edge']"));
    CHECK(In(Variants, "the centre of the corner cell      2 of 10 passing."));
    CHECK(In(Variants, "the colour from k, not i           5 of 10 passing."));
    CHECK(In(Variants, "\x7b(19, 12): (254, 55, 77), (299, 187): (254, 55, 77), (179, 87): (254, 55, 77)"));
    CHECK(In(Variants, "int() in place of floor            9 of 10 passing.  failing: ['The corner is rounded down, with floor']"));
    CHECK(In(Variants, "the size written in, 320 by 200    10 of 10 passing.  failing: []"));
    // the corners the loop's counter gives
    std::vector<std::pair<int, int>> c;
    for (int k = 0; k < 4; ++k) c.push_back({k % 2, k / 2});
    CHECK((c == std::vector<std::pair<int, int>>{{0, 0}, {1, 0}, {0, 1}, {1, 1}}));
}

TRACE(byhand_step11_checks_and_clock)
{
    // the test table's pixels are the spec's, and the answer's and the colleague's pixels match them
    for (const char* p : {"pixel 19 12 rgb 255 66 66 tol 3", "pixel 299 187 rgb 254 77 55 tol 3", "pixel 179 87 rgb 10 141 227 tol 3",
                          "pixel 42 12 rgb 28 6 8 tol 3", "pixel 19 26 rgb 24 2 16 tol 3", "pixel 2 12 rgb 23 6 6 tol 3",
                          "pixel 19 1 rgb 23 6 6 tol 3", "pixel 317 187 rgb 23 7 5 tol 3", "pixel 19 198 rgb 19 14 0 tol 3",
                          "requires GLSL.Floor", "render size 320 200"})
        CHECK(In(Spec, p));
    // nine checks read pixels and one looks in the compiled shader; none forbids a branch (Step 8's last bullet)
    int pixels = 0, needs = 0;
    std::istringstream sl(Spec);
    for (std::string line; std::getline(sl, line);) {
        pixels += line.rfind("pixel ", 0) == 0;
        needs += line.rfind("requires ", 0) == 0;
    }
    CHECK(pixels == 9 && needs == 1 && !In(Spec, "forbids"));
    const std::string pix = "pixels: {(19, 12): (255, 66, 66), (299, 187): (254, 77, 55), (179, 87): (10, 141, 227), (42, 12): "
                            "(28, 6, 8), (19, 26): (24, 2, 16), (2, 12): (23, 6, 6), (19, 1): (23, 6, 6), (317, 187): (23, 7, 5), "
                            "(19, 198): (19, 14, 0)}";
    CHECK(In(Variants, "the colleague (renders/slow.frag)  9 of 10 passing.  failing: ['The corner is rounded down, with floor']\n"
                       "                                   " + pix));
    CHECK(In(Variants, "the answer                         10 of 10 passing.  failing: []\n                                   " + pix));
    // the size written in, drawn at 1024 by 1024
    CHECK(In(Recheck, "against the answer: 1048554 of 1048576 pixels differ; 982321 of its pixels are black"));
    CHECK(1048576 - 1048554 == 22 && 1024 * 1024 == 1048576);
    CHECK(In(Recheck, "median ms per frame, one run each: size written in 0.61, the answer 1.36"));
    CHECK(Near(1023.5 / 320.0, 3.2, 0.01));                                       // uv runs past 1
}

TRACE(byhand_at_work_and_deeper)
{
    // seven runs of the colleague's shader in one session: make.out's three, its bench run, recheck.out's three
    auto seven = Row(Make, Runs, "slow");
    for (double x : Row(Recheck, RunsRe, "slow")) seven.push_back(x);
    seven.push_back(23.34);
    CHECK(seven.size() == 7 && std::lround(Lo(seven)) == 22 && std::lround(Hi(seven)) == 24);
    // a change of 2 ms is inside that spread
    CHECK(Hi(seven) - Lo(seven) > 2);
    // Going deeper: the two ifs
    CHECK(In(Recheck, "  slow      OpLoopMerge 1, OpSelectionMerge 0, OpBranchConditional 1"));
    CHECK(In(Recheck, "  skip_exp  OpLoopMerge 1, OpSelectionMerge 1, OpBranchConditional 2"));
    CHECK(In(Recheck, "  skip_all  OpLoopMerge 1, OpSelectionMerge 1, OpBranchConditional 2"));
    CHECK(In(Recheck, "  slow       497 instructions,  5 jumps") && In(Recheck, "  skip_exp   507 instructions,  5 jumps"));
    CHECK(In(Recheck, "  skip_all   477 instructions,  7 jumps"));
    CHECK(In(Recheck, "skip_exp against skip_all: 0 of 64000 pixels differ"));
    const std::string se = ReadFile(L + "renders/skip_exp.frag");
    CHECK(se.find("vec3 colour") < se.find("if (r2 < 0.008)"));                 // the colour outside the if
    const std::string sa = ReadFile(L + "renders/skip_all.frag");
    CHECK(sa.find("if (r2 < 0.008)") < sa.find("vec3 colour"));                 // both inside
    CHECK(In(Recheck, "Glslang Version: 11:16.4.0"));
    // make.out's counts, the same as recheck.out's
    for (const char* m : {"  slow       497 instructions,  5 jumps", "  skip_exp   507 instructions,  5 jumps",
                          "  skip_all   477 instructions,  7 jumps"})
        CHECK(In(Make, m) && In(Recheck, m));
    // how the times were made: recheck.out, the same session
    const auto rs = Row(Recheck, RunsRe, "slow"), rn = Row(Recheck, RunsRe, "near4");
    CHECK(Near(Lo(rs), 21.5, 0.05) && Near(Hi(rs), 22.4, 0.05) && Lo(rn) == 1.36 && Hi(rn) == 1.42);
    CHECK(Near(Lo(rs) / Hi(rn), 15.2, 0.05) && Near(Hi(rs) / Lo(rn), 16.4, 0.05));
    CHECK(In(Recheck, "Khronos Validation Layer 1.4.357"));
}

// The text of step K of lesson NN's lesson.md, from its heading to the next heading of a step or a section.
std::string StepText(const std::string& nn, int k)
{
    std::istringstream md(ReadFile(FRGP_REPO "/reference/lessons/" + nn + "/lesson.md"));
    std::string line, out;
    bool on = false;
    const std::string head = "## Step " + std::to_string(k) + " ";
    while (std::getline(md, line)) {
        if (line.rfind(head, 0) == 0) { on = true; out += line + "\n"; continue; }
        if (on && (line.rfind("## ", 0) == 0 || line.rfind("# ", 0) == 0)) break;
        if (on) out += line + "\n";
    }
    return out;
}

TRACE(byhand_other_lessons)
{
    // every claim the page makes about another lesson, found inside the step it cites (C4.3, review N2)
    const std::string B = FRGP_REPO "/reference/lessons/";
    CHECK(In(StepText("02", 1), "(each redraw is a *frame*)"));                                   // frame
    CHECK(In(StepText("02", 10), "an `int` divided by an `int` is an `int`: the fraction is thrown away, so `7 / 2` is 3"));
    CHECK(In(ReadFile(B + "02/lesson.md"), "glslang, the GLSL compiler"));                        // glslang, Lesson 02
    CHECK(In(StepText("04", 1), "This lesson divides by the picture's real size"));               // uv
    CHECK(In(StepText("04", 1), "members after it could be left out"));                           // the block (C10)
    CHECK(In(StepText("04", 5), "| `dot(a, b)` | `a.x * b.x + a.y * b.y`") && In(StepText("04", 5), "`OpExtInst`"));
    CHECK(In(StepText("07", 2), "`floor(x)` is the whole number"));
    CHECK(In(StepText("08", 2), "`%` is the remainder after dividing"));
    CHECK(In(StepText("11", 1), "A Vulkan object that stands for a run of bytes the GPU will use"));   // buffer
    CHECK(In(ReadFile(FRGP_REPO "/maintainer/briefs/TERMS.md"),
             "**buffer** (buffer, buffers) · Lesson 11, Step 1 · One allocation per resource does not scale · A Vulkan object that stands for a run of bytes the GPU will use"));
    CHECK(In(StepText("12", 1), "lavapipe is a Vulkan") && In(StepText("12", 1), "driver that runs on the CPU"));
    CHECK(In(StepText("12", 2), "with no jump at all") && In(StepText("12", 2), "Whether it does is the compiler's choice")
          && In(StepText("12", 2), "divergence"));
    CHECK(In(StepText("12", 4), "**The group agrees**"));
    CHECK(In(StepText("12", 5), "OpSelectionMerge") && In(StepText("12", 5), "OpBranchConditional"));
    CHECK(In(StepText("13", 1), "AMD calls it a wavefront, or\nwave"));                          // wave
    CHECK(In(StepText("13", 2), "must wait for it before it can use it"));
    CHECK(In(StepText("13", 3), "the number of wavefronts resident on a SIMD"));                    // resident
    CHECK(In(StepText("13", 5), "`GALLIVM_DEBUG=asm`\n(Going deeper says how)") && In(ReadFile(B + "13/lesson.md"), "@details How the counts in Step 5 were made\n")
          && In(Flat(ReadFile(B + "13/lesson.md")), "`GALLIVM_DEBUG=asm` set, which makes lavapipe print the machine code it makes, on every run: each shader was drawn twice, and both runs printed it."));
    CHECK(In(StepText("13", 5), "machine code"));
    CHECK(In(StepText("13", 5), "256-bit vector registers, eight lanes of 32 bits"));             // %ymm
    CHECK(In(StepText("13", 7), "e^(-120 × d_0 · d_0)"));                                         // the falloff
    CHECK(In(ReadFile(B + "77/lesson.md"), "title: Bandwidth as the limit"));
    CHECK(In(ReadFile(B + "27/lesson.md"), "title: Texture coordinates and addressing"));
    CHECK(In(ReadFile(B + "20/lesson.md"), "title: Reading shader assembly") && In(ReadFile(B + "80/lesson.md"), "title: Timestamp queries"));
}
