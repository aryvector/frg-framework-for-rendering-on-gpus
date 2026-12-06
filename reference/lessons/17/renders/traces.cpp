// Lesson 17's traces, each with a check for every state its comments claim (frgtools/traces.py 17 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py.
// Every trace runs in every wrong version's build too, so a Value() is guarded by a //~ line: a wrong version may
// refuse a module the answer accepts.
#include <Shaders/SpirvReflection.hpp>
#include "/home/you/gpud-course/frg/tests/Test17Modules.hpp"
#include "trace_support.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Shaders;

static std::vector<uint32_t> Header() { return {0x07230203u, 0x00010300u, 0u, 32u, 0u}; }
static bool Refused(const std::vector<uint32_t>& m)
{
    const auto s = SplitSpirv(m);
    return !s.HasValue() && s.GetError().Code() == ErrorCode::InvalidSpirv;
}
static SpirvFacts FactsOf(const std::vector<uint32_t>& m)
{
    const auto s = SplitSpirv(m);
    return s.HasValue() ? GatherSpirvFacts(s.Value()) : SpirvFacts{};
}
static ReflectionResult ReflectOf(const std::vector<uint32_t>& m)
{
    auto r = ReflectSpirv(m);
    return r.HasValue() ? r.Value() : ReflectionResult{};
}

TRACE(byhand_step2_3_4)
{
    const auto& m = spv17::kCompute;
    // Step 2's table: the header's words, and what they mean
    CHECK(m[0] == 0x07230203u && m[1] == 0x00010600u && m[2] == 0x0008000bu && m[3] == 0x2au && m[4] == 0u);
    CHECK(((m[1] >> 16) & 0xFFu) == 1u && ((m[1] >> 8) & 0xFFu) == 6u);          // version 1.6
    CHECK((m[2] >> 16) == 8u && (m[2] & 0xFFFFu) == 11u && m[3] == 42u);
    // Step 3's table: the walk from word 5
    const auto s = SplitSpirv(m);
    if (!s.HasValue()) return;                                                    //~
    const auto& in = s.Value();
    CHECK(in.size() >= 5u);
    CHECK(in[0].words.data() == m.data() + 5 && m[5] == 0x00020011u && in[0].opcode == 17u && in[0].words.size() == 2u);
    CHECK(in[1].words.data() == m.data() + 7 && m[7] == 0x0006000bu && in[1].opcode == 11u && in[1].words.size() == 6u);
    CHECK(in[2].words.data() == m.data() + 13 && m[13] == 0x0003000eu && in[2].opcode == 14u && in[2].words.size() == 3u);
    CHECK(in[3].words.data() == m.data() + 16 && m[16] == 0x0009000fu && in[3].opcode == 15u && in[3].words.size() == 9u);
    CHECK(in[4].words.data() == m.data() + 25);
    // Step 4's table: OpEntryPoint's words
    const auto& ep = in[3].words;
    CHECK(ep[1] == 5u && ep[2] == 4u && ep[3] == 0x6e69616du && ep[4] == 0u && ep[5] == 0xbu && ep[8] == 0x21u);
    size_t at = 3u;
    CHECK(ReadSpirvString(ep, at) == "main");
    CHECK(at == 5u);
    // Step 3's figure: word 7 is 0x0006000b, count 6, opcode 11; its string is "GLSL.std.450"
    size_t at2 = 2u;
    CHECK(ReadSpirvString(in[1].words, at2) == "GLSL.std.450" && at2 == 6u);
    // Step 4's figure: "main" fills its word, so its 0 is a word of its own
    CHECK((0x6e69616du & 0xFFu) == 'm' && ((0x6e69616du >> 24) & 0xFFu) == 'n');
}

TRACE(byhand_step7)
{
    const SpirvFacts f = FactsOf(spv17::kCompute);
    std::vector<std::pair<std::string, uint32_t>> got;
    for (const auto& v : f.variables) got.push_back({f.names.count(v.id) ? f.names.at(v.id) : "", v.storageClass});
    CHECK((got == std::vector<std::pair<std::string, uint32_t>>{{"gl_GlobalInvocationID", 1u}, {"dst", 12u}, {"src", 12u}, {"p", 9u}, {"i", 7u}}));
    CHECK(f.decorations.at(11u).count(11u));                                      // gl_GlobalInvocationID: BuiltIn
}

TRACE(byhand_step4_stages)
{
    // Step 4's list: each execution model, in an OpEntryPoint of its own, and a model FRG has no stage for
    const std::pair<uint32_t, ShaderStage> map[] = {{0u, ShaderStage::Vertex}, {1u, ShaderStage::TessControl},
        {2u, ShaderStage::TessEval}, {3u, ShaderStage::Geometry}, {4u, ShaderStage::Fragment}, {5u, ShaderStage::Compute},
        {5313u, ShaderStage::RayGeneration}, {5314u, ShaderStage::Intersection}, {5315u, ShaderStage::AnyHit},
        {5316u, ShaderStage::ClosestHit}, {5317u, ShaderStage::Miss}, {5318u, ShaderStage::Callable},
        {5364u, ShaderStage::Task}, {5365u, ShaderStage::Mesh}};
    for (const auto& [model, stage] : map) {                                       // each after another entry
        std::vector<uint32_t> m = Header();                                        // point, so 0 is not the default
        for (uint32_t w : {0x0004000fu, model == 4u ? 0u : 4u, 1u, 0u, 0x0004000fu, model, 1u, 0u}) m.push_back(w);
        CHECK(FactsOf(m).stage == stage);
    }
    // an answer with no case 0: the vertex module is still Vertex, and the tests pass; after a Fragment entry point,
    // model 0 keeps Fragment
    {
        std::vector<uint32_t> m = Header();
        for (uint32_t w : {0x0004000fu, 4u, 1u, 0u, 0x0004000fu, 0u, 1u, 0u}) m.push_back(w);
        const ShaderStage after = FactsOf(m).stage;
        const ShaderStage vertex = FactsOf(spv17::kVertex).stage;
        CHECK(after == ShaderStage::Vertex && vertex == ShaderStage::Vertex);
        WRONG("facts_no_case0", vertex == ShaderStage::Vertex && after == ShaderStage::Fragment);
    }
    std::vector<uint32_t> m = Header();                                            // Fragment, then an unknown model
    for (uint32_t w : {0x0004000fu, 4u, 1u, 0u, 0x0004000fu, 77u, 1u, 0u}) m.push_back(w);
    CHECK(FactsOf(m).stage == ShaderStage::Fragment);
}

TRACE(step9)
{
    std::vector<uint32_t> module = {
        0x07230203u, 0x00010300u, 0u, 32u, 0u,   // words 0 to 4: a header (Step 2)
        0x00010000u,                             // word 5: count 1, opcode 0 (OpNop)
        0x00030005u, 7u, 0u,                     // words 6 to 8: count 3, opcode 5 (OpName)
        0x00020011u, 1u,                         // words 9 and 10: count 2, opcode 17 (OpCapability)
    };
    Result<std::vector<SpirvInstruction>> split = SplitSpirv(module);
                                                 // split: a value, 3 instructions
    if (!split.HasValue()) return;                                                //~
    CHECK(split.Value().size() == 3u);
    const std::vector<SpirvInstruction>& in = split.Value();
                                                 // in[0]: opcode 0,  words 5 to 5 of module
                                                 // in[1]: opcode 5,  words 6 to 8
                                                 // in[2]: opcode 17, words 9 and 10
    CHECK(in[0].opcode == 0u && in[0].words.data() == module.data() + 5 && in[0].words.size() == 1u);
    CHECK(in[1].opcode == 5u && in[1].words.data() == module.data() + 6 && in[1].words.size() == 3u);
    CHECK(in[2].opcode == 17u && in[2].words.data() == module.data() + 9 && in[2].words.size() == 2u);
    uint32_t second = in[1].words[1];            // second: 7, module's word 7
    CHECK(second == 7u && &in[1].words[1] == &module[7]);
    WRONG("split_without_first", second == 0u);
}

TRACE(byhand_step9)
{
    // the further cases
    CHECK(Refused({}));
    CHECK(Refused({0x07230203u, 1u}));
    std::vector<uint32_t> bad = {0x07230203u, 0x00010300u, 0u, 32u, 0u, 0x00010000u, 0x00030005u, 7u, 0u, 0x00020011u, 1u};
    bad[0] = 0xDEADBEEFu;
    CHECK(Refused(bad));
    {
        const auto s = SplitSpirv(Header());
        CHECK(s.HasValue() && s.Value().empty());
        WRONG("split_from_word4", !s.HasValue() && s.GetError().Code() == ErrorCode::InvalidSpirv);
    }
    std::vector<uint32_t> zero = Header(); zero.push_back(0x00000000u);
    CHECK(Refused(zero));
    {
        const auto s = SplitSpirv(zero);
        WRONG("split_zero_ends", s.HasValue() && s.Value().empty());
    }
    std::vector<uint32_t> fifty = Header(); fifty.push_back(0x00320005u);
    CHECK((fifty[5] >> 16) == 50u && fifty.size() - 5u == 1u);
    CHECK(Refused(fifty));
    const auto c = SplitSpirv(spv17::kCompute);
    CHECK(spv17::kCompute.size() == 306u);
    if (!c.HasValue()) return;                                                    //~
    size_t total = 0u;
    for (const auto& in : c.Value()) total += in.words.size();
    CHECK(c.Value().size() == 77u && total == 301u && c.Value().front().opcode == 17u);
    // my two messages about a count end with the index of the word; the two about the header do not
    CHECK(SplitSpirv(zero).GetError().ToString().find("at word 5") != std::string::npos);
    CHECK(SplitSpirv(fifty).GetError().ToString().find("at word 5") != std::string::npos);
    CHECK(SplitSpirv(std::vector<uint32_t>{}).GetError().ToString().find("at word") == std::string::npos);
    CHECK(SplitSpirv(bad).GetError().ToString().find("at word") == std::string::npos);
    // ReflectSpirv of the damaged module, with the version that stops at a count of 0: a shader that needs nothing
    {
        const auto r = ReflectSpirv(zero);
        WRONG("split_zero_ends", r.HasValue() && r.Value().bindings.empty() && r.Value().inputs.empty());
    }
}

TRACE(step10)
{
    std::vector<uint32_t> words = {0x6e69616du, 0x00000000u, 0x12345678u};
                                                // "main", its word of zeros, then one more word
    size_t at = 0u;                             // at: the string starts at word 0
    std::string name = ReadSpirvString(words, at);
                                                // name: "main"   at: 2, the word after the zeros
    CHECK(name == "main" && at == 2u);
    WRONG("string_highest_first", name == "niam");
    WRONG("string_at_not_first", at == 1u);
}

TRACE(byhand_step10)
{
    size_t at = 1u;
    CHECK(ReadSpirvString(std::vector<uint32_t>{99u, 0x00006261u, 42u}, at) == "ab");
    CHECK(at == 2u);
    at = 0u;
    CHECK(ReadSpirvString(std::vector<uint32_t>{0x64636261u, 0x00000065u, 42u}, at) == "abcde");
    CHECK(at == 2u);
    at = 0u;
    CHECK(ReadSpirvString(std::vector<uint32_t>{0x64636261u}, at) == "abcd");
    CHECK(at == 1u);
    // the reminder's numbers
    static_assert((0x6261u >> 8) == 0x62u && (0x6261u & 0xFFu) == 0x61u);
}

TRACE(step11)
{
    Result<std::vector<SpirvInstruction>> split = SplitSpirv(spv17::kCompute);
    if (!split.HasValue()) return;                                                //~
    SpirvFacts facts = GatherSpirvFacts(split.Value());
                            // facts.stage: ShaderStage::Compute   facts.entryPointName: "main"
                            // facts.localSize: 4, 1, 1
                            // facts.names: 9 names     facts.variables: 5, in the module's order
    CHECK(facts.stage == ShaderStage::Compute && facts.entryPointName == "main");
    CHECK((facts.localSize == std::array<uint32_t, 3>{4u, 1u, 1u}));
    CHECK(facts.names.size() == 9u && facts.variables.size() == 5u);
    CHECK(facts.variables[0].id == 11u && facts.variables[1].id == 19u && facts.variables[2].id == 26u && facts.variables[3].id == 33u && facts.variables[4].id == 8u);
    // the table's rows   //~
    CHECK(facts.names.count(19u) && facts.names.at(19u) == "dst");
    WRONG("facts_name_word3", facts.names.count(19u) && facts.names.at(19u).empty());
    CHECK(facts.decorations.at(19u).at(33u) == 1u && facts.decorations.at(19u).at(34u) == 0u);
    CHECK(facts.decorations.at(17u).count(2u) && facts.decorations.at(17u).at(2u) == 1u);
    WRONG("facts_no_literal_zero", facts.decorations.at(17u).count(2u) && facts.decorations.at(17u).at(2u) == 0u);
    CHECK(facts.memberOffsets.at(31u).at(0u) == 0u);
    CHECK(facts.constants.at(39u) == 4u);
    CHECK(facts.variables[1].pointerType == 18u && facts.variables[1].id == 19u && facts.variables[1].storageClass == 12u);
    CHECK(facts.types.at(9u).opcode == 23u && facts.types.at(9u).operands == std::vector<uint32_t>({6u, 3u}));
    // the tests' other two modules   //~
    CHECK(FactsOf(spv17::kFragment).stage == ShaderStage::Fragment);
    CHECK(FactsOf(spv17::kVertex).stage == ShaderStage::Vertex);
}

TRACE(byhand_step11)
{
    // OpTypeAccelerationStructureKHR, kept with no operands
    std::vector<uint32_t> m = Header();
    for (uint32_t w : {0x00030016u, 1u, 32u, 0x00040017u, 2u, 1u, 4u, (2u << 16) | 5341u, 9u}) m.push_back(w);
    const SpirvFacts f = FactsOf(m);
    CHECK(f.types.count(9u) && f.types.at(9u).opcode == 5341u && f.types.at(9u).operands.empty());
    CHECK(f.types.count(1u) && f.types.at(1u).operands == std::vector<uint32_t>{32u});
    // the short instructions, every one skipped
    std::vector<uint32_t> s = Header();
    s.push_back(0x00010005u);                                                      // OpName, 1 word
    for (uint32_t w : {0x0003000fu, 4u, 1u}) s.push_back(w);                        // OpEntryPoint, 3
    for (uint32_t w : {0x00050010u, 1u, 17u, 8u, 8u}) s.push_back(w);              // LocalSize, 5
    for (uint32_t w : {0x0005014bu, 1u, 38u, 10u, 11u}) s.push_back(w);            // LocalSizeId, 5
    for (uint32_t w : {0x00020047u, 9u}) s.push_back(w);                           // OpDecorate, 2
    for (uint32_t w : {0x00040048u, 9u, 0u, 35u}) s.push_back(w);                  // OpMemberDecorate Offset, 4
    for (uint32_t w : {0x0003002bu, 1u, 12u}) s.push_back(w);                      // OpConstant, 3
    for (uint32_t w : {0x0002003bu, 9u}) s.push_back(w);                           // OpVariable, 2
    s.push_back(0x00010016u);                                                      // OpTypeFloat, 1
    const auto split = SplitSpirv(s);
    CHECK(split.HasValue() && split.Value().size() == 9u);
    const SpirvFacts e = FactsOf(s);
    CHECK(e.stage == ShaderStage::Vertex && e.entryPointName.empty());
    CHECK((e.localSize == std::array<uint32_t, 3>{0u, 0u, 0u}));
    CHECK(e.names.empty() && e.decorations.empty() && e.memberOffsets.empty() && e.memberMatrixStrides.empty() && e.constants.empty() && e.variables.empty() && e.types.empty());
    // the minimum word counts the page lists: each one at its minimum is read
    std::vector<uint32_t> k = Header();
    for (uint32_t w : {0x00030005u, 3u, 0x00006261u}) k.push_back(w);              // OpName, 3: %3 "ab"
    for (uint32_t w : {0x0004000fu, 4u, 1u, 0u}) k.push_back(w);                    // OpEntryPoint, 4: Fragment, ""
    for (uint32_t w : {0x00060010u, 1u, 17u, 2u, 3u, 4u}) k.push_back(w);          // LocalSize, 6
    for (uint32_t w : {0x00030047u, 9u, 2u}) k.push_back(w);                       // OpDecorate, 3
    for (uint32_t w : {0x00050048u, 9u, 0u, 35u, 8u}) k.push_back(w);              // Offset, 5
    for (uint32_t w : {0x00050048u, 9u, 1u, 7u, 16u}) k.push_back(w);              // MatrixStride, 5
    for (uint32_t w : {0x0004002bu, 1u, 12u, 5u}) k.push_back(w);                  // OpConstant, 4
    for (uint32_t w : {0x00040032u, 1u, 13u, 6u}) k.push_back(w);                  // OpSpecConstant, 4
    for (uint32_t w : {0x0004003bu, 2u, 9u, 12u}) k.push_back(w);                  // OpVariable, 4
    for (uint32_t w : {0x00020013u, 20u}) k.push_back(w);                          // OpTypeVoid, 2
    const SpirvFacts g = FactsOf(k);
    CHECK(g.names.count(3u) && g.names.at(3u) == "ab" && g.stage == ShaderStage::Fragment);
    CHECK((g.localSize == std::array<uint32_t, 3>{2u, 3u, 4u}));
    CHECK(g.decorations.at(9u).at(2u) == 1u && g.memberOffsets.at(9u).at(0u) == 8u && g.memberMatrixStrides.at(9u).at(1u) == 16u);
    CHECK(g.constants.at(12u) == 5u && g.constants.at(13u) == 6u && g.variables.size() == 1u && g.types.count(20u));
    for (uint32_t w : {0x0006014bu, 1u, 38u, 12u, 13u, 99u}) k.push_back(w);      // LocalSizeId, 6
    CHECK((FactsOf(k).localSize == std::array<uint32_t, 3>{5u, 6u, 1u}));
    // OpDecorate %x BufferBlock, kept as 0 by the wrong version: still found as BufferBlock
    SpirvFacts b;
    b.types[4] = SpirvType{30u, {}};
    std::vector<uint32_t> bb = Header();
    for (uint32_t w : {0x00030047u, 4u, 3u}) bb.push_back(w);
    const SpirvFacts bf = FactsOf(bb);
    b.decorations = bf.decorations;
    CHECK(SpirvDescriptorType(b, 2u, 4u) == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
    WRONG("facts_no_literal_zero", SpirvDescriptorType(b, 2u, 4u) == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER && bf.decorations.at(4u).at(3u) == 0u);
}

TRACE(step11_localsizeid)
{
    std::vector<uint32_t> module = {
        0x07230203u, 0x00010300u, 0u, 32u, 0u,   // a header
        0x0006014bu, 1u, 38u, 10u, 11u, 12u,     // count 6, OpExecutionModeId (331): LocalSizeId (38),
                                                 //   from the constants %10, %11 and %12
        0x00040032u, 2u, 10u, 16u,               // count 4, OpSpecConstant (50): %10 is 16
        0x00040032u, 2u, 11u, 8u,                //                               %11 is 8
        0x00040032u, 2u, 12u, 4u,                //                               %12 is 4
    };
    Result<std::vector<SpirvInstruction>> parts = SplitSpirv(module);
    if (!parts.HasValue()) return;                                                //~
    SpirvFacts sized = GatherSpirvFacts(parts.Value());
                                                 // sized.localSize: 16, 8, 4
    CHECK((sized.localSize == std::array<uint32_t, 3>{16u, 8u, 4u}));
    WRONG("facts_localsize_when_met", (sized.localSize == std::array<uint32_t, 3>{1u, 1u, 1u}));
    CHECK((0x0006014bu & 0xFFFFu) == 331u && (0x00040032u & 0xFFFFu) == 50u);
    module.resize(module.size() - 4u);                                             // %12 left out   //~
    CHECK((FactsOf(module).localSize == std::array<uint32_t, 3>{16u, 8u, 1u}));
}

TRACE(step12)
{
    SpirvFacts f;                              // f: no types yet
    f.types[1] = SpirvType{22u, {32u}};        // %1: OpTypeFloat (22), 32 bits
    f.types[2] = SpirvType{23u, {1u, 4u}};     // %2: OpTypeVector (23), four of %1: a vec4
    f.types[3] = SpirvType{30u, {2u, 1u}};     // %3: OpTypeStruct (30) of %2, then %1
    f.memberOffsets[3] = {{0u, 0u}, {1u, 16u}};
                                               // %3's member 0 at Offset 0, member 1 at Offset 16
    uint32_t a = SpirvSizeOf(f, 1u);           // a: 4, 32 bits over 8
    uint32_t b = SpirvSizeOf(f, 2u);           // b: 16, four floats
    uint32_t c = SpirvSizeOf(f, 3u);           // c: 20, where member 1 ends: 16 + 4
    CHECK(a == 4u && b == 16u && c == 20u);
    // the further cases, each added to f   //~
    f.types[6] = SpirvType{21u, {64u, 0u}};   //~
    CHECK(SpirvSizeOf(f, 6u) == 8u);
    f.types[10] = SpirvType{24u, {2u, 4u}};                                        // mat4   //~
    CHECK(SpirvSizeOf(f, 10u) == 64u);
    f.types[11] = SpirvType{23u, {1u, 3u}};                                        // vec3   //~
    f.types[12] = SpirvType{24u, {11u, 3u}};                                       // mat3   //~
    CHECK(SpirvSizeOf(f, 12u) == 36u && SpirvSizeOf(f, 12u, 16u) == 48u);
    f.constants[7] = 3u;   //~
    f.types[13] = SpirvType{28u, {11u, 7u}};                                       // vec3[3]   //~
    CHECK(SpirvSizeOf(f, 13u) == 36u);
    f.decorations[13][6] = 16u;   //~
    CHECK(SpirvSizeOf(f, 13u) == 48u);
    f.types[14] = SpirvType{30u, {1u, 2u}};                                        // { float at 32; vec4 at 0; }   //~
    f.memberOffsets[14] = {{0u, 32u}, {1u, 0u}};   //~
    CHECK(SpirvSizeOf(f, 14u) == 36u);
    WRONG("size_last_member", SpirvSizeOf(f, 14u) == 16u);
    f.types[15] = SpirvType{24u, {2u, 3u}};                                        // three vec4 columns   //~
    f.types[16] = SpirvType{30u, {15u}};   //~
    f.memberOffsets[16] = {{0u, 0u}};   //~
    f.memberMatrixStrides[16] = {{0u, 32u}};   //~
    CHECK(SpirvSizeOf(f, 16u) == 96u);
    WRONG("size_stride_not_passed", SpirvSizeOf(f, 16u) == 48u);
    CHECK(SpirvSizeOf(f, 99u) == 0u);
    // an array whose length constant is missing   //~
    f.types[17] = SpirvType{28u, {11u, 98u}};   //~
    CHECK(SpirvSizeOf(f, 17u) == 0u);
}

TRACE(byhand_step12)
{
    // types that contain themselves: 0, not a crash
    SpirvFacts f;
    f.types[5] = SpirvType{23u, {5u, 4u}};
    f.types[6] = SpirvType{30u, {6u}};
    f.types[7] = SpirvType{28u, {7u, 9u}};
    f.constants[9] = 2u;
    f.types[8] = SpirvType{24u, {8u, 4u}};
    CHECK(SpirvSizeOf(f, 5u) == 0u && SpirvSizeOf(f, 6u) == 0u && SpirvSizeOf(f, 7u) == 0u && SpirvSizeOf(f, 8u) == 0u);
    // the nested push block { float x; C c; }, c at Offset 16: 32; a depth limit of 2 gives 16
    SpirvFacts n;
    n.types[1] = SpirvType{22u, {32u}};
    n.types[2] = SpirvType{23u, {1u, 4u}};
    n.types[3] = SpirvType{30u, {2u}};
    n.types[4] = SpirvType{30u, {3u}};
    n.types[5] = SpirvType{30u, {4u}};
    n.types[6] = SpirvType{30u, {1u, 5u}};
    n.memberOffsets[3] = {{0u, 0u}};
    n.memberOffsets[4] = {{0u, 0u}};
    n.memberOffsets[5] = {{0u, 0u}};
    n.memberOffsets[6] = {{0u, 0u}, {1u, 16u}};
    CHECK(SpirvSizeOf(n, 6u) == 32u);
    WRONG("size_depth_2", SpirvSizeOf(n, 6u) == 16u);
}

TRACE(byhand_step13_glsl)
{
    // Step 13's table: each row's GLSL, exactly as the page writes it, compiled alone in a fragment shader with
    // layout(set = 0, binding = 0) in front of it, and reflected: each gives the type in its row.
    struct Row { const char* glsl; const char* extension; VkDescriptorType type; };
    const Row rows[] = {
        {"uniform Params { vec4 k; } params;", "", VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER},
        {"buffer Out { vec4 v[]; } outb;", "", VK_DESCRIPTOR_TYPE_STORAGE_BUFFER},
        {"uniform sampler s;", "", VK_DESCRIPTOR_TYPE_SAMPLER},
        {"uniform texture2D t;", "", VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE},
        {"uniform sampler2D ts;", "", VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER},
        {"layout(rgba8) uniform image2D img;", "", VK_DESCRIPTOR_TYPE_STORAGE_IMAGE},
        {"uniform textureBuffer tb;", "", VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER},
        {"layout(rgba8) uniform imageBuffer ib;", "", VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER},
        {"layout(input_attachment_index = 0) uniform subpassInput sp;", "", VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT},
        {"uniform accelerationStructureEXT as;", "#extension GL_EXT_ray_query : require", VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR},
    };
    std::ifstream page("C:/tmp/bundle/lessons/17/lesson.md");
    const std::string md((std::istreambuf_iterator<char>(page)), std::istreambuf_iterator<char>());
    const auto compiles = [](const std::string& extension, const std::string& declaration) {
        { std::ofstream("row.frag") << "#version 460\n" << extension << "\nlayout(set = 0, binding = 0) " << declaration << "\nvoid main() {}\n"; }
        std::remove("row.spv");
        return std::system("glslangValidator -V --target-env vulkan1.3 row.frag -o row.spv > row.log 2>&1") == 0;
    };
    for (const Row& row : rows) {
        CHECK(md.find(std::string("`") + row.glsl + "`") != std::string::npos);   // the page's row says this
        if (*row.extension) CHECK(md.find(std::string("`") + row.extension + "`") != std::string::npos);
        const bool ok = compiles(row.extension, row.glsl);
        CHECK(ok);
        std::ifstream in("row.spv", std::ios::binary);
        std::vector<char> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        std::vector<uint32_t> words(bytes.size() / 4u);
        if (!words.empty()) std::memcpy(words.data(), bytes.data(), words.size() * 4u);
        const ReflectionResult r = ReflectOf(words);
        CHECK(r.bindings.size() == 1u && r.bindings[0].set == 0u && r.bindings[0].binding == 0u && r.bindings[0].type == row.type);
    }
    // without its rgba8, the image row does not compile; nor the subpass input without its input_attachment_index
    CHECK(!compiles("", "uniform image2D img;"));
    CHECK(!compiles("", "uniform subpassInput sp;"));
    CHECK(!compiles("", "uniform imageBuffer ib;"));
}

TRACE(step13)
{
    SpirvFacts f;                                               // f: no types yet
    f.types[1] = SpirvType{22u, {32u}};                         // %1: a float
    f.types[2] = SpirvType{25u, {1u, 1u, 0u, 0u, 0u, 1u, 0u}};  // %2: OpTypeImage of %1, Dim 2D, Sampled 1
    f.types[3] = SpirvType{27u, {2u}};                          // %3: OpTypeSampledImage of %2
    f.types[4] = SpirvType{30u, {}};                            // %4: a struct
    VkDescriptorType t = SpirvDescriptorType(f, 0u, 3u);        // t: COMBINED_IMAGE_SAMPLER
    VkDescriptorType u = SpirvDescriptorType(f, 0u, 2u);        // u: SAMPLED_IMAGE
    VkDescriptorType v = SpirvDescriptorType(f, 12u, 4u);       // v: STORAGE_BUFFER: StorageBuffer decides
    VkDescriptorType w = SpirvDescriptorType(f, 2u, 4u);        // w: UNIFORM_BUFFER
    CHECK(t == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER && u == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE);
    CHECK(v == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER && w == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER);
    // the further cases   //~
    f.decorations[4][3] = 1u;   //~
    CHECK(SpirvDescriptorType(f, 2u, 4u) == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
    CHECK(SpirvDescriptorType(f, 1u, 4u) == VK_DESCRIPTOR_TYPE_MAX_ENUM && SpirvDescriptorType(f, 9u, 4u) == VK_DESCRIPTOR_TYPE_MAX_ENUM);
    WRONG("descriptor_any_class_by_type", SpirvDescriptorType(f, 1u, 4u) == VK_DESCRIPTOR_TYPE_MAX_ENUM);
    f.types[5] = SpirvType{25u, {1u, 1u, 0u, 0u, 0u, 2u, 4u}};   //~
    CHECK(SpirvDescriptorType(f, 0u, 5u) == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE);
    WRONG("descriptor_sampled_from_format", SpirvDescriptorType(f, 0u, 5u) == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE);
    f.types[6] = SpirvType{25u, {1u, 5u, 0u, 0u, 0u, 1u, 0u}};   //~
    f.types[7] = SpirvType{25u, {1u, 5u, 0u, 0u, 0u, 2u, 1u}};   //~
    CHECK(SpirvDescriptorType(f, 0u, 6u) == VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER && SpirvDescriptorType(f, 0u, 7u) == VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER);
    f.types[8] = SpirvType{25u, {1u, 6u, 0u, 0u, 0u, 2u, 0u}};   //~
    CHECK(SpirvDescriptorType(f, 0u, 8u) == VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT);
    f.types[9] = SpirvType{26u, {}};   //~
    f.types[10] = SpirvType{5341u, {}};   //~
    CHECK(SpirvDescriptorType(f, 0u, 9u) == VK_DESCRIPTOR_TYPE_SAMPLER && SpirvDescriptorType(f, 0u, 10u) == VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR);
    CHECK(SpirvDescriptorType(f, 0u, 1u) == VK_DESCRIPTOR_TYPE_MAX_ENUM && SpirvDescriptorType(f, 0u, 42u) == VK_DESCRIPTOR_TYPE_MAX_ENUM);
    // an image with fewer than six operands   //~
    f.types[11] = SpirvType{25u, {1u, 1u, 0u, 0u, 0u}};   //~
    CHECK(SpirvDescriptorType(f, 0u, 11u) == VK_DESCRIPTOR_TYPE_MAX_ENUM);
}

TRACE(step14)
{
    Result<ReflectionResult> r = ReflectSpirv(spv17::kCompute);
    if (!r.HasValue()) return;                                                    //~
    const ReflectionResult& compute = r.Value();
                      // compute.stage: ShaderStage::Compute   entryPointName: "main"   local size: 4, 1, 1
                      // compute.pushConstantSize: 4, the block P { uint add; }
                      // compute.bindings: [0] set 0, binding 0, count 1, STORAGE_BUFFER, "src"
                      //                   [1] set 0, binding 1, count 1, STORAGE_BUFFER, "dst"
                      // compute.inputs and compute.outputs: empty
    CHECK(compute.stage == ShaderStage::Compute && compute.entryPointName == "main");
    CHECK(compute.localSizeX == 4u && compute.localSizeY == 1u && compute.localSizeZ == 1u);
    CHECK(compute.pushConstantSize == 4u);
    WRONG("reflect_pointer_operand0", compute.pushConstantSize == 12u);
    CHECK(compute.bindings.size() == 2u);
    if (compute.bindings.size() != 2u) return;                                    //~
    const ReflectedBinding& b0 = compute.bindings[0];   //~
    const ReflectedBinding& b1 = compute.bindings[1];   //~
    CHECK(b0.set == 0u && b0.binding == 0u && b0.count == 1u && b0.type == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER && b0.name == "src");
    CHECK(b1.set == 0u && b1.binding == 1u && b1.count == 1u && b1.type == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER && b1.name == "dst");
    WRONG("reflect_not_sorted", compute.bindings[0].name == "dst" && compute.bindings[0].binding == 1u);
    CHECK(compute.inputs.empty() && compute.outputs.empty());
}

TRACE(byhand_step14)
{
    // the fragment shader's nine variables, in the module's order, and what each becomes
    const SpirvFacts f = FactsOf(spv17::kFragment);
    std::vector<std::string> order;
    for (const auto& v : f.variables) order.push_back(f.names.count(v.id) ? f.names.at(v.id) : "");
    CHECK((order == std::vector<std::string>{"colour", "tint", "textures", "uv", "params", "picture", "pc", "all", "fade"}));
    if (f.variables.size() != 9u) return;                                         //~
    CHECK(f.variables[0].storageClass == 3u && f.variables[1].storageClass == 1u && f.variables[2].storageClass == 0u && f.variables[4].storageClass == 2u && f.variables[6].storageClass == 9u && f.variables[8].storageClass == 1u);
    // params: Uniform, its pointed-to struct decorated Block (2)
    if (f.variables.size() == 9u && f.types.count(f.variables[4].pointerType)) {   //~
        const uint32_t block = f.types.at(f.variables[4].pointerType).operands[1];
        CHECK(f.types.count(block) && f.types.at(block).opcode == 30u && f.decorations.count(block) && f.decorations.at(block).count(2u));
    }                                                                              //~
    const ReflectionResult r = ReflectOf(spv17::kFragment);
    CHECK(r.pushConstantSize == 20u);
    CHECK(r.bindings.size() == 4u);
    if (r.bindings.size() == 4u) {                                                //~
        CHECK(r.bindings[0].name == "textures" && r.bindings[0].set == 0u && r.bindings[0].binding == 0u && r.bindings[0].count == 3u && r.bindings[0].type == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER);
        CHECK(r.bindings[1].name == "params" && r.bindings[1].set == 0u && r.bindings[1].binding == 1u && r.bindings[1].count == 1u && r.bindings[1].type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER);
        CHECK(r.bindings[2].name == "picture" && r.bindings[2].set == 1u && r.bindings[2].binding == 0u && r.bindings[2].count == 1u && r.bindings[2].type == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE);
        CHECK(r.bindings[3].name == "all" && r.bindings[3].set == 2u && r.bindings[3].binding == 0u && r.bindings[3].count == 0u && r.bindings[3].type == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER);
    }                                                                              //~
    CHECK(r.inputs.size() == 3u && r.outputs.size() == 1u);
    if (r.inputs.size() == 3u) {                                                  //~
        CHECK(r.inputs[0].name == "uv" && r.inputs[0].location == 0u && r.inputs[0].componentCount == 2u);
        CHECK(r.inputs[1].name == "tint" && r.inputs[1].location == 1u && r.inputs[1].componentCount == 4u);
        CHECK(r.inputs[2].name == "fade" && r.inputs[2].location == 2u && r.inputs[2].componentCount == 1u);
    }                                                                              //~
    CHECK(r.outputs.size() == 1u && r.outputs[0].name == "colour" && r.outputs[0].location == 0u && r.outputs[0].componentCount == 4u);
    WRONG("reflect_location0_none", r.inputs.size() == 2u && r.inputs[0].name == "tint" && r.inputs[1].name == "fade");
    // the vertex shader: one output, uv; gl_PerVertex's variable has no BuiltIn of its own and no Location
    const ReflectionResult v = ReflectOf(spv17::kVertex);
    CHECK(v.outputs.size() == 1u && v.outputs[0].location == 0u && v.outputs[0].componentCount == 2u && v.inputs.empty());
    WRONG("reflect_builtin_only", v.outputs.size() == 2u);
    const SpirvFacts vf = FactsOf(spv17::kVertex);
    CHECK(vf.variables.size() == 3u && vf.variables[2].storageClass == 3u && !vf.decorations.count(vf.variables[2].id));
    CHECK(vf.variables[1].storageClass == 1u && vf.decorations.at(vf.variables[1].id).count(11u));   // gl_VertexIndex: BuiltIn
    // the operand 0 answer: %9 is the compute module's uvec3
    const SpirvFacts cf = FactsOf(spv17::kCompute);
    CHECK(cf.types.at(9u).opcode == 23u && cf.types.at(9u).operands == std::vector<uint32_t>({6u, 3u}) && cf.types.at(6u).operands[0] == 32u);
    // the hand-made module: a sampler with no DescriptorSet, an array whose length constant is missing
    std::vector<uint32_t> m = Header();
    for (uint32_t w : {0x00040047u, 20u, 33u, 0u}) m.push_back(w);
    for (uint32_t w : {0x00040047u, 21u, 33u, 1u}) m.push_back(w);
    for (uint32_t w : {0x00040047u, 21u, 34u, 0u}) m.push_back(w);
    for (uint32_t w : {0x0002001au, 1u}) m.push_back(w);
    for (uint32_t w : {0x00040020u, 2u, 0u, 1u}) m.push_back(w);
    for (uint32_t w : {0x0004003bu, 2u, 20u, 0u}) m.push_back(w);
    for (uint32_t w : {0x0004001cu, 3u, 1u, 99u}) m.push_back(w);
    for (uint32_t w : {0x00040020u, 4u, 0u, 3u}) m.push_back(w);
    for (uint32_t w : {0x0004003bu, 4u, 21u, 0u}) m.push_back(w);
    const ReflectionResult h = ReflectOf(m);
    CHECK(h.bindings.size() == 2u && h.bindings[0].set == 0u && h.bindings[0].type == VK_DESCRIPTOR_TYPE_SAMPLER && h.bindings[1].count == 1u && h.bindings[1].type == VK_DESCRIPTOR_TYPE_SAMPLER);
    // a refused module, and the header alone
    std::vector<uint32_t> z = Header(); z.push_back(0x00000001u);
    const auto rz = ReflectSpirv(z);
    CHECK(!rz.HasValue() && rz.GetError().Code() == ErrorCode::InvalidSpirv);
    const auto rh = ReflectSpirv(Header());
    CHECK(rh.HasValue() && rh.Value().stage == ShaderStage::Vertex && rh.Value().bindings.empty() && rh.Value().inputs.empty() && rh.Value().outputs.empty() && rh.Value().pushConstantSize == 0u && rh.Value().entryPointName.empty());
}

TRACE(step15)
{
    ReflectionResult vertex;
    vertex.outputs = {{0u, 4u, "colour"}, {1u, 3u, "normal"}, {3u, 4u, "spare"}};
                           // vertex writes: location 0 a vec4, 1 a vec3, 3 a vec4
    ReflectionResult fragment;
    fragment.inputs = {{0u, 4u, "colour"}, {1u, 4u, "normal"}, {2u, 2u, "uv"}};
                           // fragment reads: location 0 a vec4, 1 a vec4, 2 a vec2
    std::vector<std::string> problems = ValidateStageInterface(vertex, fragment);
                           // problems: 2 messages, in the order of the inputs
                           //   [0] holds "location 1": written 3 wide, read 4 wide
                           //   [1] holds "location 2": no output writes it
                           // location 3, written and never read: not reported
    CHECK(problems.size() == 2u);
    if (problems.size() == 2u) {                                                  //~
        CHECK(problems[0].find("location 1") != std::string::npos && problems[0].find("3") != std::string::npos);
        CHECK(problems[1].find("location 2") != std::string::npos);
        CHECK(problems[0].find("location 3") == std::string::npos && problems[1].find("location 3") == std::string::npos);
    }                                                                              //~
    bool says1 = false, says3 = false, says2 = false;   //~
    for (const auto& p : problems) { says1 |= p.find("location 1") != std::string::npos; says3 |= p.find("location 3") != std::string::npos; says2 |= p.find("location 2") != std::string::npos; }   //~
    WRONG("stages_over_outputs", says1 && says3 && !says2 && problems.size() == 2u);
}

TRACE(byhand_step15)
{
    ReflectionResult a, b;
    a.outputs = {{0u, 4u, "x"}};
    b.inputs = {{0u, 4u, "x"}};
    CHECK(ValidateStageInterface(a, b).empty());
    a.outputs = {{3u, 4u, "d"}};
    b.inputs = {{3u, 2u, "d"}};
    const auto w = ValidateStageInterface(a, b);
    CHECK(w.size() == 1u && w[0].find("location 3") != std::string::npos);
    ReflectionResult none, seven;
    seven.inputs = {{7u, 4u, "whatever"}};
    const auto s = ValidateStageInterface(none, seven);
    CHECK(s.size() == 1u && s[0].find("location 7") != std::string::npos);
    CHECK(std::to_string(7u) == "7");
}
