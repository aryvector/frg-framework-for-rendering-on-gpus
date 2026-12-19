// Lesson 12's checks for maintainer/tools/traces.py 12. A shader lesson: its code blocks are GLSL, shadertool's and spirv-dis's
// output, a formula and shell commands, which renders/variants.py lists in NOT_CODE. What this file checks:
//   byhand_blocks_are_the_files: each GLSL block on the page is, character for character, part of shaders/step-9.frag
//     (the answer that turn/variants.py and the simulation run), and each block of output is in the run that printed it
//     (make.out, checks.out, claims.out).
//   the other byhand_ traces: every number the page works out by arithmetic, from the page's own formulas, and every
//     measured number and pass count the page quotes, against make.out, checks.out, claims.out and turn/variants.out.
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace {
const std::string L = FRGP_REPO "/reference/lessons/12/";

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

// Words separated by single spaces, lines by single newlines: for output whose indent the page does not keep.
std::string Words(const std::string& s)
{
    std::istringstream in(s);
    std::string line, out;
    while (std::getline(in, line)) {
        std::istringstream ws(line);
        std::string w, l;
        while (ws >> w) l += (l.empty() ? "" : " ") + w;
        if (!l.empty()) out += l + "\n";
    }
    return out;
}

bool Has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }
bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
double Round(double v, int places) { const double p = std::pow(10.0, places); return std::round(v * p) / p; }

// GLSL's definitions (the GLSL 4.50 specification, 8.3): smoothstep for e0 < e1, mix, step, clamp.
double Clamp(double v, double lo, double hi) { return std::min(std::max(v, lo), hi); }
double Smooth(double e0, double e1, double x) { double s = Clamp((x - e0) / (e1 - e0), 0, 1); return s * s * (3 - 2 * s); }
double Mix(double a, double b, double t) { return a * (1 - t) + b * t; }
double Step(double edge, double x) { return x < edge ? 0.0 : 1.0; }

// turn/variants.out: for each variant, its "N of 8 passing." count, its failing checks and its five pixels' text.
struct Variant { int passing = -1; std::string failing, pixels, against; };
std::map<std::string, Variant> Variants()
{
    std::map<std::string, Variant> v;
    std::istringstream in(ReadFile(L + "turn/variants.out"));
    std::string line, cur;
    while (std::getline(in, line)) {
        if (!line.empty() && line[0] != ' ') {
            const auto at = line.find(" of 8 passing.");
            std::string head = line.substr(0, at);
            const auto sp = head.find_last_of(' ');
            cur = Trim(head.substr(0, sp));
            while (!cur.empty() && cur.back() == ' ') cur.pop_back();
            v[cur].passing = std::stoi(head.substr(sp + 1));
            v[cur].failing = line.substr(line.find("failing:"));
        } else if (Has(line, "pixels:")) v[cur].pixels = line;
        else if (Has(line, "against the answer")) v[cur].against = line;
    }
    return v;
}
const std::string kMid = "'The middle of the band is half red, half blue'";
const std::string kQuarter = "'A quarter of the way into the band, the blend has begun'";
const std::string kThree = "'Three quarters of the way, it is mostly blue'";
const std::string kBranch = "'No conditional branch survives compilation'";
const std::string kSwitch = "'No switch either'";
const std::string kLeft = "'The left region is red'";
const std::string kRight = "'The right region is blue'";
const std::string kFalls = "'The red channel only ever falls, left to right'";
bool FailsExactly(const Variant& v, std::vector<std::string> names)
{
    std::string want = "failing: [";
    for (size_t i = 0; i < names.size(); ++i) want += (i ? ", " : "") + names[i];
    return v.failing == want + "]";
}
} // namespace

TRACE(byhand_blocks_are_the_files)
{
    const auto blocks = PageBlocks();
    auto onPage = [&](const std::string& text) {
        for (const auto& b : blocks) if (Trim(b) == Trim(text)) return true;
        return false;
    };
    const std::string answer = ReadFile(L + "shaders/step-9.frag");
    const auto split = answer.find("void main()");
    CHECK(split != std::string::npos);
    CHECK(onPage(answer.substr(0, split)));             // Step 9's declarations: the file's first part
    CHECK(onPage(answer.substr(split)));                // the held answer: the rest of it, main
    // Step 1's two lines are in make.out and checks.out, as --info printed them
    const std::string info = "device              : llvmpipe (LLVM 21.1.7, 256 bits)\nsubgroup size       : 8\n";
    CHECK(onPage(info));
    CHECK(Has(ReadFile(L + "renders/make.out"), info));
    CHECK(Has(ReadFile(L + "renders/checks.out"), "  default  device              : llvmpipe (LLVM 21.1.7, 256 bits)\n"
                                                  "  default  subgroup size       : 8\n"));
    // Step 5's disassembly: claims.out's three lines, indent aside, and %27 is x loaded the line before
    const std::string dis = "%30 = OpFOrdLessThan %bool %27 %float_0_5\n"
                            "      OpSelectionMerge %32 None\n"
                            "      OpBranchConditional %30 %31 %35\n";
    CHECK(onPage(dis));
    const std::string claims = ReadFile(L + "renders/claims.out");
    CHECK(Has(Words(claims), "%27 = OpLoad %float %x\n" + Words(dis)));
    CHECK(Has(claims, "Glslang Version: 11:16.4.0"));
    // the two commands
    CHECK(onPage("shadertool.bat --file yours.frag --check shader-specs/lesson12.spec --verbose"));
}

TRACE(byhand_step1_widths)
{
    CHECK(256 / 32 == 8 && 512 / 32 == 16 && 128 / 32 == 4);    // 32-bit numbers in a vector register: the lanes
    const std::string checks = ReadFile(L + "renders/checks.out");
    CHECK(Has(checks, "512      device              : llvmpipe (LLVM 21.1.7, 512 bits)\n  512      subgroup size       : 16"));
    CHECK(Has(checks, "128      device              : llvmpipe (LLVM 21.1.7, 128 bits)\n  128      subgroup size       : 4"));
    CHECK(Has(checks, "the CPU: AMD Ryzen 5 9600X") && Has(checks, "AVX-512F yes"));
}

TRACE(byhand_step2_jumps)
{
    // asm.out: "name.frag  N instructions; jumps: J (...)"; Step 2: the short if adds no jump, the long one three
    std::map<std::string, int> jumps;
    std::istringstream in(ReadFile(L + "renders/asm.out"));
    std::string line;
    while (std::getline(in, line)) {
        const auto at = line.find("jumps: ");
        if (at != std::string::npos) jumps[line.substr(0, line.find(".frag"))] = std::stoi(line.substr(at + 7));
    }
    CHECK(jumps.size() == 6);
    CHECK(jumps["if"] == jumps["none"] && jumps["ternary"] == jumps["none"] && jumps["mixstep"] == jumps["none"]);
    CHECK(jumps["coherent"] == jumps["both"] + 3);
}

TRACE(byhand_step3_times)
{
    // make.out: "  name  run k: wall W s, cpu C s"
    std::map<std::string, std::vector<double>> wall, cpu;
    std::istringstream in(ReadFile(L + "renders/make.out"));
    std::string line;
    while (std::getline(in, line)) {
        if (!Has(line, " run ") || !Has(line, "wall")) continue;
        std::istringstream ls(line);
        std::string name, run, k, w, wv, s1, c, cv;
        ls >> name >> run >> k >> w >> wv >> s1 >> c >> cv;
        wv.erase(std::remove(wv.begin(), wv.end(), ','), wv.end());
        wall[name].push_back(std::stod(wv));
        cpu[name].push_back(std::stod(cv));
    }
    CHECK(Has(ReadFile(L + "renders/make.out"), "on 12 logical processors"));
    auto lo = [](const std::vector<double>& v) { return *std::min_element(v.begin(), v.end()); };
    auto hi = [](const std::vector<double>& v) { return *std::max_element(v.begin(), v.end()); };
    for (auto* m : {&wall, &cpu}) for (const auto& [n, v] : *m) CHECK(v.size() == 3);
    // the table, CPU time
    CHECK(lo(cpu["none"]) == 0.12 && hi(cpu["none"]) == 0.16);
    CHECK(lo(cpu["coherent"]) == 4.42 && hi(cpu["coherent"]) == 4.47);
    CHECK(lo(cpu["checker"]) == 8.30 && hi(cpu["checker"]) == 8.75);
    CHECK(lo(cpu["both"]) == 8.27 && hi(cpu["both"]) == 8.56);
    // the Deeper box, wall time
    CHECK(lo(wall["none"]) == 0.33 && hi(wall["none"]) == 0.38);
    CHECK(lo(wall["coherent"]) == 0.74 && hi(wall["coherent"]) == 0.83);
    CHECK(lo(wall["checker"]) == 1.18 && hi(wall["checker"]) == 1.23);
    CHECK(lo(wall["both"]) == 1.19 && hi(wall["both"]) == 1.21);
    // "up to 12 times the time on the clock", with 12 logical processors
    for (const auto& [n, v] : cpu) for (size_t i = 0; i < v.size(); ++i) CHECK(v[i] <= 12 * wall[n][i] + 0.01);
    // "nearly twice": every checker run against every coherent run
    for (double a : cpu["checker"]) for (double b : cpu["coherent"]) CHECK(a / b > 1.85 && a / b < 2.0);
    // both against the checkerboard: "the two ranges overlapping"
    CHECK(lo(cpu["both"]) <= hi(cpu["checker"]) && lo(cpu["checker"]) <= hi(cpu["both"]));
    // the startup (none.frag) is a large share of the clock and a small share of the CPU's work: against every run
    for (const auto& [n, v] : wall) if (n != "none") CHECK(lo(wall["none"]) / hi(v) > 0.25);
    for (const auto& [n, v] : cpu) if (n != "none") CHECK(hi(cpu["none"]) / lo(v) < 0.04);
    // on the clock the checkerboard is less than twice as slow: every checker run against every coherent run
    for (double a : wall["checker"]) for (double b : wall["coherent"]) CHECK(a / b < 2.0);
}

TRACE(byhand_step5_counts)
{
    const std::string make = ReadFile(L + "renders/make.out");
    CHECK(Has(make, "if       OpBranchConditional 1, OpSelectionMerge 1, OpSelect 0, OpSwitch 0"));
    CHECK(Has(make, "ternary  OpBranchConditional 0, OpSelectionMerge 0, OpSelect 1, OpSwitch 0"));
    CHECK(Has(make, "switch   OpBranchConditional 0, OpSelectionMerge 1, OpSelect 0, OpSwitch 1"));
    CHECK(Has(make, "mixstep  OpBranchConditional 0, OpSelectionMerge 0, OpSelect 0, OpSwitch 0"));
    CHECK(Has(make, "Glslang Version: 11:16.4.0"));
    CHECK(Has(make, "a loop and no if (both.frag):\n  OpLoopMerge 1, OpBranchConditional 1, OpSelectionMerge 0"));
    const std::string claims = ReadFile(L + "renders/claims.out");
    CHECK(Has(claims, "switch.frag, the line after OpSelectionMerge: OpSwitch"));
    CHECK(Has(claims, "mixstep.frag, its OpExtInst lines: ['Step', 'FMix']"));
    // the Deeper box: a computation on one side of the ternary
    CHECK(Has(ReadFile(L + "renders/checks.out"), "a ternary with a computation on one side (x < 0.5 ? red : blue * 0.5):\n"
                                                  "  OpBranchConditional 1, OpSelectionMerge 1, OpSelect 0"));
    // the reminder box's ternary
    for (double x : {0.3, 0.7}) {
        float m = float(x < 0.5 ? 1.0 : 2.0);
        CHECK(m == (x == 0.3 ? 1.0f : 2.0f));
    }
}

TRACE(byhand_step7_symbols)
{
    CHECK(Round(0.5 / 320, 4) == 0.0016 && Round(319.5 / 320, 4) == 0.9984);   // x of the first and last pixels
    CHECK(Smooth(0.35, 0.65, 0.5) == 0.5);                                        // 0.5 at the band's middle
    CHECK(Smooth(0.35, 0.65, 0.2) == 0 && Smooth(0.35, 0.65, 0.8) == 1);          // held at its ends outside it
    CHECK(Near(0.65 - 0.35, 0.3, 1e-12));
    CHECK(Mix(255, 60, 0) == 255 && Mix(255, 60, 1) == 60 && Mix(60, 60, 0.37) == 60);   // red, blue; green stays 60
    CHECK(Step(0.5, 0.4999) == 0 && Step(0.5, 0.5) == 1);                          // 1 from 0.5 on
    CHECK(Round(60.0 / 255.0 * 255.0, 6) == 60);
}

TRACE(byhand_step8_questions)
{
    // Q1
    const double x160 = 160.5 / 320;
    CHECK(Near(x160, 0.5016, 0.0005) && Round(x160, 4) == 0.5016 && Near(x160 - 0.5, 1.0 / 640, 1e-15));
    // Q2
    const double x135 = 135.5 / 320, s135 = (x135 - 0.35) / 0.3;
    CHECK(Round(x135, 4) == 0.4234 && Round(x135 - 0.35, 5) == 0.07344 && Round(s135, 4) == 0.2448);
    CHECK(Round(s135 * s135, 4) == 0.0599 && Round(3 - 2 * s135, 4) == 2.5104);
    CHECK(Near(Smooth(0.35, 0.65, x135), 0.150, 0.003) && Round(Smooth(0.35, 0.65, x135), 3) == 0.150);
    CHECK(Round(s135, 3) == 0.245);                                               // a straight ramp leaves t at s
    // Q3
    const double t160 = Smooth(0.35, 0.65, x160);
    CHECK(Round(t160, 3) == 0.508);
    CHECK(Round(255 - 195 * 0.508, 1) == 155.9 && std::lround(255 - 195 * t160) == 156);
    CHECK(Round(60 + 195 * 0.508, 1) == 159.1 && std::lround(60 + 195 * t160) == 159);
    CHECK(Smooth(0.35, 0.65, 0.5) == 0.5 && 255 - 195 * 0.5 == 157.5);          // had x been exactly 0.5
    // Q4
    CHECK(Step(0.5, x160) == 1 && Mix(255, 60, Step(0.5, x160)) == 60);
    // Q5
    const double x256 = 160.5 / 256, s256 = (x256 - 0.35) / 0.3, t256 = Smooth(0.35, 0.65, x256);
    CHECK(Round(x256, 4) == 0.6270 && Round(s256, 4) == 0.9232);
    CHECK(Round(s256 * s256, 4) == 0.8523 && Round(3 - 2 * s256, 4) == 1.1536 && Round(t256, 3) == 0.983);
    CHECK(Round(255 - 195 * 0.983, 1) == 63.3 && std::lround(255 - 195 * t256) == 63);
    CHECK(Near(0.35 * 256, 89.6, 1e-9) && Near(0.65 * 256, 166.4, 1e-9));
    CHECK(Round(160.5 / 200, 4) == 0.8025 && Smooth(0.35, 0.65, 160.5 / 200) == 1);
    // Q6: 16 by 8 pixels, subgroups 4 by 2; how many hold pixels from both sides
    auto split = [](auto side) {
        int n = 0;
        for (int gy = 0; gy < 4; ++gy)
            for (int gx = 0; gx < 4; ++gx) {
                bool a = false, b = false;
                for (int y = gy * 2; y < gy * 2 + 2; ++y)
                    for (int x = gx * 4; x < gx * 4 + 4; ++x) (side(x, y) ? a : b) = true;
                n += a && b;
            }
        return n;
    };
    CHECK(split([](int x, int) { return x < 8; }) == 0);
    CHECK(split([](int x, int) { return x < 6; }) == 4);
    CHECK(split([](int x, int y) { return (x + y) % 2 == 0; }) == 16);
    // the checks' expected colours, from the answer's t at pixels 135 and 185 (and the curves figure's 0.15, 0.51, 0.86)
    const double t185 = Smooth(0.35, 0.65, 185.5 / 320);
    CHECK(std::fabs(255 - 195 * Smooth(0.35, 0.65, x135) - 225) <= 12 && std::fabs(60 + 195 * Smooth(0.35, 0.65, x135) - 90) <= 12);
    CHECK(std::lround(255 - 195 * t185) == 87 && std::lround(60 + 195 * t185) == 228);
    CHECK(Round(Smooth(0.35, 0.65, x135), 2) == 0.15 && Round(t160, 2) == 0.51 && Round(t185, 2) == 0.86);
}

TRACE(byhand_step9_mistakes)
{
    auto v = Variants();
    CHECK(v.size() == 17);
    CHECK(v["the answer"].passing == 8 && FailsExactly(v["the answer"], {}));
    CHECK(Has(v["the answer"].pixels, "(135, 100): (226, 60, 89), (160, 100): (156, 60, 159), (185, 100): (87, 60, 228)"));
    CHECK(v["step, a hard edge"].passing == 5 && FailsExactly(v["step, a hard edge"], {kMid, kQuarter, kThree}));
    CHECK(Has(v["step, a hard edge"].pixels, "(135, 100): (255, 60, 60), (160, 100): (60, 60, 255), (185, 100): (60, 60, 255)"));
    CHECK(v["a ternary, a hard edge"].passing == 5 && FailsExactly(v["a ternary, a hard edge"], {kMid, kQuarter, kThree}));
    CHECK(v["step, arguments swapped"].passing == 2 &&
          FailsExactly(v["step, arguments swapped"], {kLeft, kRight, kMid, kQuarter, kThree, kFalls}));
    CHECK(Has(v["step, arguments swapped"].pixels, "(50, 100): (60, 60, 255)") && Has(v["step, arguments swapped"].pixels, "(270, 100): (255, 60, 60)"));
    CHECK(v["an if, a hard edge"].passing == 3 && FailsExactly(v["an if, a hard edge"], {kMid, kQuarter, kThree, kBranch, kSwitch}));
    CHECK(v["a switch, a hard edge"].passing == 4 && FailsExactly(v["a switch, a hard edge"], {kMid, kQuarter, kThree, kSwitch}));
    CHECK(v["an if that skips the curve"].passing == 6 && FailsExactly(v["an if that skips the curve"], {kBranch, kSwitch}));
    CHECK(Has(v["an if that skips the curve"].against, "no pixel differs"));
    CHECK(v["divided by 256"].passing == 5 && FailsExactly(v["divided by 256"], {kMid, kQuarter, kThree}));
    CHECK(Has(v["divided by 256"].pixels, "(160, 100): (63, 60, 252)"));
    CHECK(v["divided by the height"].passing == 5 && FailsExactly(v["divided by the height"], {kMid, kQuarter, kThree}));
    CHECK(Has(v["divided by the height"].pixels, "(135, 100): (60, 60, 255)"));
    CHECK(v["the width written in, 320"].passing == 8 && Has(v["the width written in, 320"].against, "no pixel differs"));
    CHECK(v["the block cut to u_resolution"].passing == 4);
    const std::string claims = ReadFile(L + "renders/claims.out");
    CHECK(Has(claims, "the_block_cut_to_u_resolution: 320 x 200; column 0: [(157, 60, 158)]; columns 1 to 319: [(60, 60, 255)]"));
    // with u_resolution.x read as u_mvp's first value, 1: x is the pixel number plus 0.5
    CHECK(Smooth(0.35, 0.65, 0.5) == 0.5 && Smooth(0.35, 0.65, 1.5) == 1);
    CHECK(v["60 not divided by 255"].passing == 3);
    CHECK(Has(claims, "60_not_divided_by_255: 320 x 200; column 0: [(255, 255, 255)]; columns 1 to 319: [(255, 255, 255)]"));
    CHECK(v["mix the wrong way round"].passing == 3 && Has(v["mix the wrong way round"].pixels, "(50, 100): (60, 60, 255)"));
    CHECK(v["edges swapped"].pixels == v["mix the wrong way round"].pixels && v["edges swapped"].passing == 3);
    CHECK(Has(claims, "edges swapped against mix the wrong way round: no pixel differs"));
    CHECK(v["edges swapped, 1.0 minus"].passing == 8 && Has(v["edges swapped, 1.0 minus"].against, "no pixel differs"));
    CHECK(v["a straight ramp"].passing == 6 && FailsExactly(v["a straight ramp"], {kQuarter, kThree}));
    CHECK(Has(v["a straight ramp"].pixels, "(135, 100): (207, 60, 108), (160, 100): (156, 60, 159), (185, 100): (106, 60, 209)"));
    // 18 levels off the check's value at pixel 135, rgb(225, 60, 90), and 19 at 185, rgb(87, 60, 228): both past 12
    CHECK(225 - 207 == 18 && 108 - 90 == 18 && 106 - 87 == 19 && 228 - 209 == 19 && 18 > 12);
    CHECK(Has(ReadFile(FRGP_REPO "/course/shader-specs/lesson12.spec"), "pixel 135 100 rgb 225 60 90 tol 12") &&
          Has(ReadFile(FRGP_REPO "/course/shader-specs/lesson12.spec"), "pixel 185 100 rgb 87 60 228 tol 12"));
    CHECK(v["a narrower band, 0.4 to 0.6"].passing == 6 && Has(v["a narrower band, 0.4 to 0.6"].pixels, "(135, 100): (248, 60, 67)"));
    // a failing check prints what it found, why the check matters and a hint
    CHECK(Has(claims, "pixel (160, 100) is rgb(60, 60, 255), expected rgb(156, 60, 159)") && Has(claims, "Why this matters") &&
          Has(claims, "Hint"));
}

TRACE(byhand_deeper_loop)
{
    CHECK(std::max(4, 100) == 100 && 100 - 4 == 96);   // the subgroup runs its slowest lane's count; seven lanes wait 96
}
