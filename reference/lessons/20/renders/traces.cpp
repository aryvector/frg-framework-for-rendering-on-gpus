// Lesson 20's checks for maintainer/tools/traces.py 20. A shader lesson: its code blocks are GLSL, commands and a formula,
// which renders/variants.py lists in NOT_CODE. What this file checks:
//   byhand_blocks_are_the_files: each GLSL block on the page is, character for character, the file it says it is (the
//     answer's two shaders) or the part turn/variants.py ran (the given declarations); each command is what claims.py typed.
//   byhand_step2_spirv: every id and instruction Step 2 and Step 9 name, against claims.out's whole module.
//   byhand_step4_listing, byhand_step5_listing, byhand_deeper_avx: the listings make.out printed, run on this CPU as
//     they are: their text (AT&T syntax, the listing's own) is assembled at run time by clang from the LLVM on PATH and
//     the bytes are called, with the registers loaded as the page says: the results are the picture's colours in every
//     lane, so the page's reading of each instruction holds. (cl has no inline assembly on x64.)
//   the other byhand_ traces: every number the page works out, and every measured number and pass count it quotes,
//     against make.out, claims.out and turn/variants.out.
#include "trace_support.hpp"

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {
const std::string L = FRGP_REPO "/reference/lessons/20/";
const std::string C = FRGP_REPO "/course/";

std::string ReadFile(const std::string& path)
{
    std::ifstream f(path, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
bool Has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }
int Count(const std::string& text, const std::string& part)
{
    int n = 0;
    for (auto at = text.find(part); at != std::string::npos; at = text.find(part, at + 1)) ++n;
    return n;
}
double Round(double v, int places) { const double p = std::pow(10.0, places); return std::round(v * p) / p; }
long Stored(double channel) { return std::lround(channel * 255.0); }     // a channel 0 to 1, stored as 0 to 255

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
std::string Lines(const std::string& text, int from, int to)       // lines from..to, counted from 1, as @terminal does
{
    std::istringstream in(text);
    std::string line, out;
    for (int n = 1; std::getline(in, line); ++n) if (n >= from && n <= to) out += line + "\n";
    return out;
}
std::vector<std::string> LineList(const std::string& text)
{
    std::istringstream in(text);
    std::vector<std::string> v;
    for (std::string l; std::getline(in, l);) v.push_back(l);
    return v;
}

// The picture, from the task: left (1.0, 0.3, 0.1) * uv.y where uv.x < 0.5, right (0.1, 0.4, 1.0) * (1 - uv.y).
struct Rgb { double r, g, b; };
Rgb Picture(double x, double y)
{
    if (x < 0.5) return {1.0 * y, 0.3 * y, 0.1 * y};
    return {0.1 * (1 - y), 0.4 * (1 - y), 1.0 * (1 - y)};
}
Rgb PixelColour(int px, int py, int w, int h) { return Picture((px + 0.5) / w, (py + 0.5) / h); }
} // namespace

// ---- The listings, as make.out printed them (lines 60-66, 68-84, 91-99), each run as a function of its own. ----
#define BRANCH_PART \
    "    vsubps %ymm18, %ymm0, %ymm21\n" \
    "    vcmpltps %ymm1, %ymm17, %k1\n" \
    "    vmulps %ymm4, %ymm21, %ymm20\n" \
    "    vmulps %ymm2, %ymm21, %ymm19\n" \
    "    vmulps %ymm2, %ymm18, %ymm21 {%k1}\n" \
    "    vmulps %ymm16, %ymm18, %ymm20 {%k1}\n" \
    "    vmovaps %ymm18, %ymm19 {%k1}\n"
#define NOBRANCH_PART \
    "    vsubps %ymm18, %ymm0, %ymm21\n" \
    "    vcmpltps %ymm1, %ymm17, %k1\n" \
    "    vmulps %ymm2, %ymm18, %ymm19\n" \
    "    vmulps %ymm3, %ymm18, %ymm20\n" \
    "    vmovaps %ymm0, %ymm17 {%k1} {z}\n" \
    "    vsubps %ymm17, %ymm0, %ymm24\n" \
    "    vmulps %ymm17, %ymm18, %ymm18\n" \
    "    vmulps %ymm3, %ymm21, %ymm22\n" \
    "    vmulps %ymm16, %ymm21, %ymm23\n" \
    "    vmulps %ymm17, %ymm19, %ymm19\n" \
    "    vmulps %ymm17, %ymm20, %ymm17\n" \
    "    vmulps %ymm24, %ymm21, %ymm21\n" \
    "    vmulps %ymm24, %ymm22, %ymm20\n" \
    "    vmulps %ymm24, %ymm23, %ymm22\n" \
    "    vaddps %ymm21, %ymm17, %ymm17\n" \
    "    vaddps %ymm20, %ymm18, %ymm18\n" \
    "    vaddps %ymm22, %ymm19, %ymm19\n"
#define AVX_PART \
    "    vcmpltps %ymm3, %ymm8, %ymm8\n" \
    "    vsubps %ymm9, %ymm0, %ymm12\n" \
    "    vmulps %ymm4, %ymm9, %ymm10\n" \
    "    vmulps %ymm5, %ymm9, %ymm11\n" \
    "    vmulps %ymm5, %ymm12, %ymm13\n" \
    "    vmulps %ymm6, %ymm12, %ymm14\n" \
    "    vblendvps %ymm8, %ymm9, %ymm13, %ymm9\n" \
    "    vblendvps %ymm8, %ymm10, %ymm14, %ymm10\n" \
    "    vblendvps %ymm8, %ymm11, %ymm12, %ymm8\n"

namespace {
// One listing run on this CPU: each loaded register gets 8 floats, and the 3 stored registers' 8 floats come back.
// The text is assembled by clang into a flat block of bytes (no addresses in it: inputs come in rcx, results go to rdx,
// as Windows passes the first two arguments), which is copied into executable memory and called. xmm6 to xmm15 are
// the caller's on Windows, so they are saved first and put back after.
using Loads = std::vector<std::pair<std::string, std::vector<float>>>;
bool RunListing(const std::string& listing, const Loads& loads, const std::string stores[3], float out[3][8])
{
    std::string s = ".text\n.globl f\nf:\n    subq $168, %rsp\n";
    for (int i = 6; i <= 15; ++i) s += "    vmovups %xmm" + std::to_string(i) + ", " + std::to_string((i - 6) * 16) + "(%rsp)\n";
    for (size_t k = 0; k < loads.size(); ++k) s += "    vmovups " + std::to_string(k * 32) + "(%rcx), %" + loads[k].first + "\n";
    s += listing;
    for (int c = 0; c < 3; ++c) s += "    vmovups %" + stores[c] + ", " + std::to_string(c * 32) + "(%rdx)\n";
    for (int i = 6; i <= 15; ++i) s += "    vmovups " + std::to_string((i - 6) * 16) + "(%rsp), %xmm" + std::to_string(i) + "\n";
    s += "    addq $168, %rsp\n    vzeroupper\n    ret\n";
    const auto dir = std::filesystem::temp_directory_path() / ("frg-l20-" + std::to_string(GetCurrentProcessId()));
    std::filesystem::create_directories(dir);
    { std::ofstream(dir / "l.s") << s; }
    const std::string d = dir.string();
    const std::string cmd = "clang --target=x86_64-linux-gnu -c \"" + d + "\\l.s\" -o \"" + d + "\\l.o\" && llvm-objcopy -O binary "
                            "--only-section=.text \"" + d + "\\l.o\" \"" + d + "\\l.bin\"";
    if (std::system(("\"" + cmd + "\"").c_str()) != 0) return false;
    const std::string code = ReadFile(d + "\\l.bin");
    std::filesystem::remove_all(dir);
    if (code.empty()) return false;
    void* mem = VirtualAlloc(nullptr, code.size(), MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!mem) return false;
    std::memcpy(mem, code.data(), code.size());
    std::vector<float> in;
    for (const auto& l : loads) in.insert(in.end(), l.second.begin(), l.second.end());
    alignas(32) float res[3][8] = {};
    reinterpret_cast<void (*)(const float*, float*)>(mem)(in.data(), &res[0][0]);
    VirtualFree(mem, 0, MEM_RELEASE);
    std::memcpy(out, res, sizeof res);
    return true;
}
std::vector<float> All(float v) { return std::vector<float>(8, v); }

const float kX[8] = {0.2f, 0.49f, 0.5f, 0.7f, 0.1f, 0.6f, 0.4999f, 0.9f};   // both sides of 0.5, and 0.5 itself
const float kY[8] = {0.1f, 0.5025f, 0.25f, 0.75f, 0.9f, 0.0f, 1.0f, 0.4f};
// Runs one listing with uv.x, uv.y and 1.0 in the registers named, and the constants the page reads it with: true
// when every lane of the three stored registers holds the picture's colour, false when not, nothing when it did not run.
std::optional<bool> RunsAsThePicture(const std::string& listing, const std::string& x, const std::string& y,
                      const std::vector<std::pair<std::string, float>>& constants, const std::string stores[3])
{
    Loads loads = {{x, std::vector<float>(kX, kX + 8)}, {y, std::vector<float>(kY, kY + 8)}};
    for (const auto& c : constants) loads.push_back({c.first, All(c.second)});
    float out[3][8];
    if (!RunListing(listing, loads, stores, out)) return std::nullopt;                 // not assembled or not run: neither answer
    for (int i = 0; i < 8; ++i) {
        const Rgb want = Picture(kX[i], kY[i]);
        if (std::fabs(out[0][i] - want.r) > 1e-6 || std::fabs(out[1][i] - want.g) > 1e-6 || std::fabs(out[2][i] - want.b) > 1e-6)
            return false;
    }
    return true;
}
// make.out's listings and the stores that follow them in fs_variant_whole: red, green, blue
const std::string kBranchOut[3] = {"ymm19", "ymm20", "ymm21"};
const std::string kNobranchOut[3] = {"ymm18", "ymm19", "ymm17"};
const std::string kAvxOut[3] = {"ymm9", "ymm10", "ymm8"};
} // namespace

TRACE(byhand_blocks_are_the_files)
{
    const auto blocks = PageBlocks();
    auto onPage = [&](const std::string& text) {
        for (const auto& b : blocks) if (b == text) return true;
        return false;
    };
    // Step 10's answer: the two shaders, each the whole file
    CHECK(onPage(ReadFile(L + "renders/branch.frag")));
    CHECK(onPage(ReadFile(L + "shaders/step-10.frag")));
    CHECK(ReadFile(L + "shaders/step-10.frag") == ReadFile(L + "renders/nobranch.frag"));
    // Step 10's given declarations: the block turn/variants.py ran with the answer's main (8 of 8, 2 of 2)
    const std::string given = blocks.at(3);
    CHECK(given.rfind("#version 450\n\nlayout(location = 0) out vec4 out_color;", 0) == 0 && !Has(given, "main"));
    const std::string vars = ReadFile(L + "turn/variants.out");
    CHECK(Has(vars, "the given declarations, answer main  8 of 8 passing.  lesson20-size.spec: 2 of 2 passing.  failing: []"));
    CHECK(Has(vars, "branch.frag's main under the page's given declarations: its function in SPIR-V, ids and all, is identical"));
    // the commands, each as claims.py typed it into a command prompt
    const std::string sh = ReadFile(L + "renders/claims.py");
    const std::string asmCmd = "set VK_LOADER_DRIVERS_SELECT=*lvp*\nset MESA_SHADER_CACHE_DISABLE=true\nset GALLIVM_DEBUG=asm\n"
                               "shadertool.bat --file yours.frag --headless --size 64 64 > asm.txt 2>&1\n";
    CHECK(onPage(asmCmd) && Has(sh, "block = ('set VK_LOADER_DRIVERS_SELECT=*lvp*\\nset MESA_SHADER_CACHE_DISABLE=true\\nset GALLIVM_DEBUG=asm\\n'\n"
                                    "         'shadertool.bat --file yours.frag --headless --size 64 64 > asm.txt 2>&1\\n')"));
    const std::string chk = "shadertool.bat --file yours.frag --check shader-specs/lesson20.spec --verbose\n";
    const std::string size = "shadertool.bat --file yours.frag --check shader-specs/lesson20-size.spec --verbose\n";
    CHECK(onPage(chk + size) && onPage(chk) && onPage(size));
    CHECK(Has(sh, "shadertool.bat --file yours.frag --check shader-specs/lesson20.spec --verbose\\n"));
    CHECK(Has(sh, "shadertool.bat --file yours.frag --check shader-specs/lesson20-size.spec --verbose\\n"));
    CHECK(Has(sh, "glslangValidator -V --target-env vulkan1.3 yours.frag -o yours.spv") && Has(sh, "spirv-dis --raw-id yours.spv"));
    const std::string cl = ReadFile(L + "renders/claims.out");
    CHECK(Has(cl, "== 5. the two check commands, typed as printed, yours.frag = the second answer\n  8 of 8 passing.\n  2 of 2 passing."));
    CHECK(Has(cl, "second answer\nexit code 0\n    %1 = OpExtInstImport \"GLSL.std.450\"\n    %53 = OpExtInst %6 %1 Step %49 %52\n"
                  "    %55 = OpExtInst %25 %1 FMix %47 %48 %54\nexit code 0\n\n== 5"));
    CHECK(!Has(cl.substr(cl.find("== 4.")), "OpSelectionMerge"));
    // Step 3: the command writes asm.txt with fs_variant_whole: in it, and out.png
    // and the three set lines stay set in that prompt afterwards
    CHECK(Has(cl, "== 2. Step 3's command block typed into a command prompt") &&
          Has(cl, "exit code 0\nafterwards in that prompt, GALLIVM_DEBUG is asm\nasm.txt: ") &&
          Has(cl, "lines that are exactly 'fs_variant_whole:': 1\nout.png: 64 by 64"));
    // the commands named as shadertool's (Step 2) and make.py's are the same
    CHECK(Has(ReadFile(L + "renders/make.py"), "['glslangValidator', '-V', '--target-env', 'vulkan1.3', str(R / f'{f}.frag')"));
    CHECK(Has(ReadFile(C + "shadertool/src/shadertool.cpp"), "\"glslangValidator -V --target-env vulkan1.3 -S \""));
}

TRACE(byhand_step2_spirv)
{
    const std::string cl = ReadFile(L + "renders/claims.out");
    const std::string make = ReadFile(L + "renders/make.out");
    CHECK(Has(make, "Glslang Version: 11:16.4.0"));
    // the types
    CHECK(Has(cl, "%6 = OpTypeFloat 32\n") && Has(cl, "%7 = OpTypeVector %6 2\n") && Has(cl, "%10 = OpTypeVector %6 4\n") &&
          Has(cl, "%35 = OpTypeVector %6 3\n") && Has(cl, "%31 = OpTypeBool\n"));
    // habit 1: %24 = gl_FragCoord.xy / pc.u_resolution
    CHECK(Has(make, "%24 = OpFDiv %7 %14 %23\n") && Has(make, "%14 = OpVectorShuffle %7 %13 %13 0 1\n") &&
          Has(make, "%13 = OpLoad %10 %12\n") && Has(cl, "OpDecorate %12 BuiltIn FragCoord\n"));
    CHECK(Has(make, "%22 = OpAccessChain %21 %19 %20\n") && Has(make, "%23 = OpLoad %7 %22\n") &&
          Has(cl, "OpName %19 \"pc\"\n") && Has(cl, "%20 = OpConstant %16 3\n") &&
          Has(cl, "OpMemberName %17 3 \"u_resolution\"\n"));
    // habit 2: %9 and %37 are the locals uv and colour, of the Function storage class
    CHECK(Has(make, "%9 = OpVariable %8 Function\n") && Has(make, "%37 = OpVariable %36 Function\n") &&
          Has(cl, "OpName %9 \"uv\"\n") && Has(cl, "OpName %37 \"colour\"\n"));
    CHECK(Has(make, "OpStore %9 %24\n"));
    // habit 3: the import and two calls in nobranch.frag
    CHECK(Has(make, "%1 = OpExtInstImport \"GLSL.std.450\"\n") && Has(make, "Step %49 %52") && Has(make, "FMix %47 %48 %54"));
    // habit 4: the compare of uv.x with 0.5, the merge %34, the branch to %33 (true) and %46 (false)
    CHECK(Has(make, "%28 = OpAccessChain %27 %9 %26\n") && Has(cl, "%26 = OpConstant %25 0\n") &&
          Has(make, "%29 = OpLoad %6 %28\n") && Has(make, "%32 = OpFOrdLessThan %31 %29 %30\n") &&
          Has(cl, "%30 = OpConstant %6 0.5\n"));
    CHECK(Has(make, "OpSelectionMerge %34 None\n               OpBranchConditional %32 %33 %46\n"));
    // %33 is the left side (the warm colour %41 times uv.y), %46 the right (the cool %48 times 1 - uv.y), %34 the merge
    CHECK(Has(cl, "%41 = OpConstantComposite %35 %38 %39 %40\n") && Has(cl, "%39 = OpConstant %6 0.300000012\n") &&
          Has(cl, "%40 = OpConstant %6 0.100000001\n") && Has(cl, "%48 = OpConstantComposite %35 %40 %47 %38\n") &&
          Has(cl, "%47 = OpConstant %6 0.400000006\n") && Has(cl, "%42 = OpConstant %25 1\n"));
    CHECK(Has(make, "%33 = OpLabel\n         %43 = OpAccessChain %27 %9 %42\n         %44 = OpLoad %6 %43\n"
                    "         %45 = OpVectorTimesScalar %35 %41 %44\n"));
    CHECK(Has(make, "%46 = OpLabel\n         %49 = OpAccessChain %27 %9 %42\n         %50 = OpLoad %6 %49\n"
                    "         %51 = OpFSub %6 %38 %50\n         %52 = OpVectorTimesScalar %35 %48 %51\n"));
    CHECK(Has(make, "%34 = OpLabel\n"));
    // Q5: %38 is 1.0, used in the else side, both colours and the output's alpha
    CHECK(Has(cl, "%38 = OpConstant %6 1\n") && Has(make, "%59 = OpCompositeConstruct %10 %56 %57 %58 %38\n"));
    CHECK(Count(Lines(make, 7, 43), "%38") == 2);    // "used once more in the function", beside the OpFSub
    // the rest of the listing's instructions are those Step 2 names
    for (const char* op : {"OpFunction ", "OpFunctionEnd", "OpReturn", "OpBranch %34", "OpCompositeExtract", "OpVectorTimesScalar"})
        CHECK(Has(Lines(make, 7, 43), op));
}

TRACE(byhand_step3_machine)
{
    const std::string make = ReadFile(L + "renders/make.out");
    CHECK(Has(make, "device              : llvmpipe (LLVM 21.1.7, 256 bits)\n"));
    CHECK(Has(make, "subgroup size       : 8\n"));
    CHECK(256 / 32 == 8);                                         // a ymm register holds 8 floats
    float out[3][8];                                               //~
    const std::string sub[3] = {"ymm21", "ymm21", "ymm21"};        //~
    CHECK(RunListing("    vsubps %ymm18, %ymm0, %ymm21\n", {{"ymm18", All(0.25f)}, {"ymm0", All(1.0f)}}, sub, out));
    CHECK(out[0][0] == 0.75f && out[0][7] == 0.75f);               // ymm21 = ymm0 - ymm18 = 1.0 - 0.25: the destination is last
    CHECK(Lines(make, 60, 60) == "    vsubps %ymm18, %ymm0, %ymm21\n");
    CHECK(Has(make, "Mesa 25.2.8") && Has(make, "the system: Microsoft Windows 11"));
}

TRACE(byhand_step4_listing)
{
    const std::string make = ReadFile(L + "renders/make.out");
    CHECK(Lines(make, 60, 66) == BRANCH_PART);                    // the listing run here is make.out's, line for line
    CHECK(Has(make, "branch    its own part, after uv and before the stores: 7 instructions"));
    // uv.x in ymm17, uv.y in ymm18, 1.0 in ymm0; ymm1 0.5, ymm2 0.1, ymm4 0.4, ymm16 0.3: the table's reading
    CHECK(RunsAsThePicture(BRANCH_PART, "ymm17", "ymm18", {{"ymm0", 1.0f}, {"ymm1", 0.5f}, {"ymm2", 0.1f}, {"ymm4", 0.4f}, {"ymm16", 0.3f}}, kBranchOut) == true);
    // another reading of the constants does not
    CHECK(RunsAsThePicture(BRANCH_PART, "ymm17", "ymm18", {{"ymm0", 1.0f}, {"ymm1", 0.5f}, {"ymm2", 0.4f}, {"ymm4", 0.1f}, {"ymm16", 0.3f}}, kBranchOut) == false);
    CHECK(Count(BRANCH_PART, "{%k1}") == 3 && Count(BRANCH_PART, "\n") == 7);
    CHECK(Has(make, "branch    142 instructions; vmulps 12, vaddps 4, vsubps 1, vfmadd 0, vcmpltps 1, vblendvps 0; written under a mask: 3"));
    CHECK(Has(make, "pixels in a subgroup whose lanes disagree: 0 of 64000"));
    CHECK(Has(ReadFile(L + "renders/agree.frag"), "subgroupAll(left)"));
    // the long if: kortestb then je, a forward jump and a backward one
    CHECK(Lines(make, 101, 101).rfind("vcmpltps %ymm2, %ymm11, %k0   then   kortestb %k0, %k0   then   je 439: forward", 0) == 0);
    CHECK(Lines(make, 102, 102).rfind("vcmpnltps %ymm2, %ymm11, %k0   then   kortestb %k0, %k0   then   je -630: backward", 0) == 0);
    const std::string cl = ReadFile(L + "renders/claims.out");
    CHECK(Has(cl, "long_if.frag against Lesson 12's coherent.frag, comment lines dropped\nthe same, line for line"));
    CHECK(Has(ReadFile(L + "renders/long_if.frag"), "if (gl_FragCoord.x < 512.0)") &&
          Has(ReadFile(L + "renders/long_if.frag"), "for (int i = 0; i < 200; ++i)"));
    // the Deeper box: the first lands on vxorps, just before the second compare, past one loop
    CHECK(Has(cl, "    -> 4f0 vxorps %xmm12, %xmm12, %xmm12\n       4f5 vcmpnltps %ymm2, %ymm11, %k0\n"));
    CHECK(Has(cl, "between the jump and where it lands: 78 instructions, of them backward jumps (a loop): 1"));
    // the second lands on vmovmskps, two instructions before four stores
    CHECK(Has(cl, "    -> 290 vmovmskps %ymm10, %r15d\n       295 shlq $5, %r14\n       299 popcntl %r15d, %r15d\n"
                  "       29e vmovaps %ymm12, 480(%rsp,%r14)\n       2a8 vmovaps %ymm12, 544(%rsp,%r14)\n"
                  "       2b2 vmovaps %ymm12, 608(%rsp,%r14)\n       2bc vmovaps %ymm0, 672(%rsp,%r14)\n       2c6 addq"));
    CHECK(Has(cl, "between the jump and where it lands: 109 instructions, of them backward jumps (a loop): 2"));
    CHECK(0x290 < 0x500);                                          // backward: the stores sit earlier in the code
}

TRACE(byhand_deeper_avx)
{
    const std::string make = ReadFile(L + "renders/make.out");
    CHECK(Has(make, "this CPU has avx512f (lavapipe's own report, GALLIUM_DUMP_CPU=true)\nthis CPU has avx512vl (lavapipe's"));
    CHECK(Lines(make, 91, 99) == AVX_PART);
    CHECK(Has(make, "branch    its own part, after uv and before the stores: 9 instructions"));
    CHECK(Has(make, "vblendvps 3; written under a mask: 0"));
    // ymm4 0.3, ymm5 0.1, ymm6 0.4: three blends choose, lane by lane, and both sides are worked out in full
    CHECK(RunsAsThePicture(AVX_PART, "ymm8", "ymm9", {{"ymm0", 1.0f}, {"ymm3", 0.5f}, {"ymm4", 0.3f}, {"ymm5", 0.1f}, {"ymm6", 0.4f}}, kAvxOut) == true);
    CHECK(RunsAsThePicture(AVX_PART, "ymm8", "ymm9", {{"ymm0", 1.0f}, {"ymm3", 0.5f}, {"ymm4", 0.1f}, {"ymm5", 0.3f}, {"ymm6", 0.4f}}, kAvxOut) == false);
    CHECK(Count(AVX_PART, "vblendvps") == 3 && !Has(AVX_PART, "\x7B%k"));
}

TRACE(byhand_step5_listing)
{
    const std::string make = ReadFile(L + "renders/make.out");
    CHECK(Has(make, "branch.frag: 105 lines of SPIR-V; OpSelectionMerge 1, OpBranchConditional 1, OpSwitch 0, OpSelect 0, OpExtInst calls 0"));
    CHECK(Has(make, "nobranch.frag: 102 lines of SPIR-V; OpSelectionMerge 0, OpBranchConditional 0, OpSwitch 0, OpSelect 0, OpExtInst calls 2"));
    CHECK(Has(make, "ternary.frag: 102 lines of SPIR-V; OpSelectionMerge 0, OpBranchConditional 0, OpSwitch 0, OpSelect 1, OpExtInst calls 0"));
    CHECK(Has(make, "inline_ternary.frag: 104 lines of SPIR-V; OpSelectionMerge 1, OpBranchConditional 1, OpSwitch 0, OpSelect 0"));
    CHECK(Has(make, "switch.frag: 113 lines of SPIR-V; OpSelectionMerge 1, OpBranchConditional 0, OpSwitch 1, OpSelect 0"));
    CHECK(Has(make, "nobranch  its own part, after uv and before the stores: 17 instructions"));
    CHECK(Has(make, "ternary   its own part, after uv and before the stores: 7 instructions"));
    CHECK(Has(make, "ternary.frag against branch.frag, their own parts: the same instructions: True - in the same order: True"));
    CHECK(Lines(make, 68, 84) == NOBRANCH_PART);
    // ymm2 0.3, ymm3 0.1, ymm16 0.4: the table's reading of the five, the step, and the nine
    CHECK(RunsAsThePicture(NOBRANCH_PART, "ymm17", "ymm18", {{"ymm0", 1.0f}, {"ymm1", 0.5f}, {"ymm2", 0.3f}, {"ymm3", 0.1f}, {"ymm16", 0.4f}}, kNobranchOut) == true);
    CHECK(RunsAsThePicture(NOBRANCH_PART, "ymm17", "ymm18", {{"ymm0", 1.0f}, {"ymm1", 0.5f}, {"ymm2", 0.1f}, {"ymm3", 0.3f}, {"ymm16", 0.4f}}, kNobranchOut) == false);
    CHECK(Count(NOBRANCH_PART, "\n") == 17 && 5 + 1 + 2 + 9 == 17 && 1 + 3 + 3 == 7);
    {
        // the table's groups: the five (the vsubps of 1.0 - uv.y and four multiplies of uv.y or 1.0 - uv.y by a
        // constant), step's three (vcmpltps, the zeroing vmovaps, the vsubps that makes t), and mix's nine (six
        // multiplies by 1 - t in ymm17 or t in ymm24, and three adds)
        int five = 0, step = 0, nine = 0;
        for (const auto& l : LineList(Lines(make, 68, 84))) {
            if (Has(l, "vmulps %ymm17,") || Has(l, "vmulps %ymm24,") || Has(l, "vaddps")) ++nine;
            else if (Has(l, "vcmpltps") || Has(l, "%ymm17 \x7B%k1\x7D \x7Bz\x7D") || Has(l, "vsubps %ymm17, %ymm0, %ymm24")) ++step;
            else if (Has(l, "vsubps %ymm18, %ymm0, %ymm21") || Has(l, ", %ymm18, %ymm") || Has(l, ", %ymm21, %ymm")) ++five;
        }
        CHECK(five == 5 && step == 3 && nine == 9);
        CHECK(Count(Lines(make, 68, 84), "vaddps") == 3 && Count(Lines(make, 68, 84), "vmulps %ymm17,") + Count(Lines(make, 68, 84), "vmulps %ymm24,") == 6);
    }
    // the Deeper box: the whole function, and its eight multiplies by 255
    CHECK(Has(make, "nobranch  152 instructions; vmulps 18, vaddps 7, vsubps 2"));
    CHECK(Has(make, "ternary   142 instructions; vmulps 12, vaddps 4, vsubps 1"));
    // eight vmulps of each count lie outside the shader's own part
    CHECK(Count(BRANCH_PART, "vmulps") == 4 && 12 - Count(BRANCH_PART, "vmulps") == 8);
    CHECK(Count(NOBRANCH_PART, "vmulps") == 10 && 18 - Count(NOBRANCH_PART, "vmulps") == 8);
    CHECK(Has(make, "branch    142 instructions") && 142 > 7 && 152 > 17);
    // the ternary's reminder (Lesson 12, Step 5) and the shaders the page names
    CHECK(Has(ReadFile(L + "renders/ternary.frag"), "?"));
    CHECK(Has(ReadFile(L + "renders/switch.frag"), "switch ("));
    CHECK(Has(ReadFile(FRGP_REPO "/reference/lessons/12/lesson.md"), "@details Need a reminder? The ternary"));
}

TRACE(byhand_step8_and_questions)
{
    // Step 8's table: uv at pixel (159, 100); t from pixel 160 on
    CHECK(Round(159.5 / 320, 4) == 0.4984 && Round(100.5 / 200, 4) == 0.5025);
    CHECK(159.5 / 320 < 0.5 && 160.5 / 320 >= 0.5);
    // Q1
    CHECK(Round(0.5025 * 255, 1) == 128.1 && Stored(100.5 / 200) == 128);
    CHECK(Round(0.1 * (1 - 0.5025) * 255, 1) == 12.7 && Stored(0.1 * (1 - 100.5 / 200)) == 13);
    {
        const double s = std::fmin(std::fmax((159.5 / 320 - 0.49) / 0.02, 0.0), 1.0), t = s * s * (3 - 2 * s);
        CHECK(Round(t, 2) == 0.38);
        const double red = 100.5 / 200 * (1 - t) + 0.1 * (1 - 100.5 / 200) * t;
        CHECK(Stored(red) == 84);
    }
    // Q2
    CHECK(Round(150.5 / 200, 4) == 0.7525 && Round(1 - 0.7525, 4) == 0.2475 && Round(0.2475 * 255, 1) == 63.1);
    CHECK(Stored(1 - 150.5 / 200) == 63 && Round(0.7525 * 255, 1) == 191.9 && Stored(150.5 / 200) == 192);
    // Q3
    CHECK(Round(80.5 / 320, 4) == 0.2516 && !(0.5 < 80.5 / 320));            // step(uv.x, 0.5) is 1
    // the checks' expected pixels are the picture's
    const int pix[6][2] = {{80, 50}, {80, 150}, {240, 50}, {240, 150}, {159, 100}, {160, 100}};
    const long want[6][3] = {{64, 19, 6}, {192, 58, 19}, {19, 76, 191}, {6, 25, 63}, {128, 38, 13}, {13, 51, 127}};
    const std::string spec = ReadFile(C + "shader-specs/lesson20.spec");
    for (int i = 0; i < 6; ++i) {
        const Rgb c = PixelColour(pix[i][0], pix[i][1], 320, 200);
        CHECK(std::labs(Stored(c.r) - want[i][0]) <= 1 && std::labs(Stored(c.g) - want[i][1]) <= 1 &&
              std::labs(Stored(c.b) - want[i][2]) <= 1);
        CHECK(Has(spec, "pixel " + std::to_string(pix[i][0]) + " " + std::to_string(pix[i][1]) + " rgb " +
                        std::to_string(want[i][0]) + " " + std::to_string(want[i][1]) + " " + std::to_string(want[i][2]) + " tol 3"));
    }
    CHECK(Has(spec, "forbids OpBranchConditional") && Has(spec, "forbids OpSelectionMerge"));
    // the size spec: 199 and 200 at 400 by 200, and the size written in
    const std::string size = ReadFile(C + "shader-specs/lesson20-size.spec");
    CHECK(Has(size, "render size 400 200") && Has(size, "pixel 199 100 rgb 128 38 13 tol 3") && Has(size, "pixel 200 100 rgb 13 51 127 tol 3"));
    CHECK(Round(199.5 / 400, 3) == 0.499 && Round(200.5 / 400, 3) == 0.501 && Round(199.5 / 320, 3) == 0.623);
    // the two factors swapped: one level apart beside the split
    CHECK(Round(1 - 0.5025, 4) == 0.4975 && Stored(0.5025) - Stored(0.4975) == 1);
    // Q6: at 322 wide the last pixel on the left is 160; subgroups 4 across from a multiple of 4, 2 down
    CHECK(160.5 / 322 < 0.5 && 161.5 / 322 >= 0.5 && 159.5 / 321 < 0.5 && 160.5 / 321 >= 0.5);
    int split = 0;
    for (int gx = 0; gx < 322; gx += 4)
        for (int gy = 0; gy < 200; gy += 2) {
            bool l = false, r = false;
            for (int x = gx; x < gx + 4 && x < 322; ++x) ((x + 0.5) / 322 < 0.5 ? l : r) = true;
            split += l && r;
        }
    CHECK(split == 100 && split * 8 == 800);
    const std::string vars = ReadFile(L + "turn/variants.out");
    CHECK(Has(vars, "agree.frag at 322 by 200: the last pixel left of the split is 160; pixels in a subgroup whose lanes "
                    "disagree: 800, so 100 subgroups, in columns [160, 161, 162, 163]"));
    CHECK(Has(vars, "agree.frag at 321 by 200: the last pixel left of the split is 159; pixels in a subgroup whose lanes disagree: 0"));
    CHECK(Has(ReadFile(FRGP_REPO "/reference/lessons/19/renders/make.out"), "row 100 x 160 to 167: [0, 1, 4, 5, 0, 1, 4, 5]"));
}

TRACE(byhand_step10_mistakes)
{
    const std::string v = ReadFile(L + "turn/variants.out");
    auto line = [&](const std::string& name) {
        const auto at = v.find(name);
        return at == std::string::npos ? std::string() : v.substr(at, v.find('\n', at) - at);
    };
    auto counts = [&](const std::string& name, const std::string& a, const std::string& b) {
        const std::string l = line(name);
        return Has(l, " " + a + " passing.  lesson20-size.spec: " + b + " passing.");
    };
    auto pixels = [&](const std::string& name) {
        const auto at = v.find(name);
        return v.substr(v.find('\n', at) + 1, v.find('\n', v.find('\n', at) + 1) - v.find('\n', at) - 1);
    };
    CHECK(counts("the answer ", "8 of 8", "2 of 2"));
    CHECK(counts("the if version", "6 of 8", "2 of 2") &&
          Has(line("the if version"), "failing: ['No branch in the SPIR-V', 'No merge either']"));
    CHECK(pixels("the if version") == pixels("the answer "));
    CHECK(counts("the first shader, branch.frag", "6 of 8", "2 of 2") &&
          Has(line("the first shader, branch.frag"), "failing: ['No branch in the SPIR-V', 'No merge either']"));
    CHECK(Has(v, "the_answer_first_shader_branch_frag.png against answer.png, pixels that differ anywhere in the picture: none"));
    CHECK(counts("a ternary over the two expressions", "6 of 8", "2 of 2") &&
          Has(line("a ternary over the two expressions"), "failing: ['No branch in the SPIR-V', 'No merge either']"));
    CHECK(counts("a switch", "7 of 8", "2 of 2") && Has(line("a switch"), "failing: ['No merge either']"));
    CHECK(counts("step's arguments swapped", "2 of 8", "0 of 2") && Has(pixels("step's arguments swapped"), "(80, 50): (19, 76, 191)"));
    CHECK(counts("mix's colours swapped", "2 of 8", "0 of 2"));
    CHECK(Has(v, "mix_s_colours_swapped.png against step_s_arguments_swapped.png, pixels that differ anywhere in the picture: none"));
    CHECK(counts("the two factors swapped", "4 of 8", "2 of 2") && Has(pixels("the two factors swapped"), "(80, 50): (191, 57, 19)"));
    CHECK(!Has(line("the two factors swapped"), "The last pixel") && !Has(line("the two factors swapped"), "The first pixel"));
    CHECK(Has(pixels("the two factors swapped"), "(240, 150): (19, 77, 192)"));
    CHECK(counts("a soft split", "6 of 8", "0 of 2") && Has(pixels("a soft split"), "(159, 100): (84, 43, 57)"));
    CHECK(Has(line("a soft split"), "failing: ['The last pixel on the left is still warm', 'The first pixel on the right is already cool', 'size:"));
    CHECK(counts("mixed by uv.x itself", "2 of 8", "0 of 2"));
    CHECK(counts("split along uv.y", "5 of 8", "1 of 2"));
    CHECK(counts("the size written in", "8 of 8", "1 of 2"));
    CHECK(Has(v, "the size written in, drawn at 400 by 200: pixel (199, 100) is (13, 51, 127)"));
    CHECK(counts("a ternary between left and right", "8 of 8", "2 of 2"));
    // Q3's worked answer: the swapped step fails all six pixel checks
    CHECK(Count(line("step's arguments swapped"), "'size:") == 2 && Count(line("step's arguments swapped"), "', '") == 7);
    // the step-10 shader the variants ran is the answer
    CHECK(Has(ReadFile(L + "turn/variants.py"), "REF = (H.parent / 'shaders' / 'step-10.frag').read_text()"));
}

TRACE(byhand_review_claims)
{
    const std::string cl = ReadFile(L + "renders/claims.out");
    // Step 3: this Mesa keeps no shader cache: a second run prints the code again, and no cache file is written
    CHECK(Has(cl, "as installed, the second run: lines that are exactly 'fs_variant_whole:': 1\n"));
    CHECK(Has(cl, "a fresh folder, the second run: lines that are exactly 'fs_variant_whole:': 1\n"));
    CHECK(Has(cl, "files in the fresh cache folder after both: 0\n"));
    CHECK(Has(cl, "the name MESA_SHADER_CACHE appears in it 0 times, GALLIVM_DEBUG 1"));
    // the page says only that: no claim of what a cached shader prints, which no run here showed
    const std::string md = ReadFile(L + "lesson.md");
    CHECK(Has(md, "The lavapipe on the course's machine keeps no\nshader cache: measured, a second run printed `fs_variant_whole` again"));
    CHECK(Has(md, "such a Mesa was not run here, so what it\nprints for a cached shader was not seen."));
    CHECK(!Has(md, "prints nothing"));
    // Step 4: twelve written-out steps and a loop of 2 both jump; branch.frag does not
    CHECK(Has(cl, "-- twelve_steps.frag: 2 jumps after a mask test;") && Has(cl, "-- loop_of_two.frag: 2 jumps after a mask test;"));
    CHECK(Has(cl, "-- branch.frag: 0 jumps after a mask test; written under a mask: 3"));
    CHECK(Has(ReadFile(L + "renders/twelve_steps.frag"), "v = fract(sin(v * 1.3 + 11.0) * 43758.5453);") &&
          !Has(ReadFile(L + "renders/twelve_steps.frag"), "for ("));
    CHECK(Has(ReadFile(L + "renders/loop_of_two.frag"), "for (int i = 0; i < 2; ++i)"));
    CHECK(Count(ReadFile(L + "renders/twelve_steps.frag"), "= fract(sin(") == 24);
    // the Deeper box: avx512dq, which kortestb belongs to
    CHECK(Has(cl, "this CPU has avx512dq (lavapipe's own report"));
    // Step 4: the two votes
    CHECK(Has(ReadFile(L + "renders/agree.frag"), "subgroupAll(left) || !subgroupAny(left)"));
    // Step 2: u_resolution is member 3
    CHECK(Has(cl, "OpMemberName %17 3 \"u_resolution\"") && Has(cl, "OpMemberDecorate %17 3 Offset 96"));
}
