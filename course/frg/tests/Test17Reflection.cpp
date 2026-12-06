/**
 * @file    Test17Reflection.cpp
 * @brief   Lesson 17. Reading a shader's interface out of its SPIR-V.
 * @details In the order the lesson writes the reader: SplitSpirv, ReadSpirvString, GatherSpirvFacts, SpirvSizeOf,
 *          SpirvDescriptorType, ReflectSpirv, then ValidateStageInterface. SPIR-V is a stream of 32-bit words, so the
 *          first tests build modules by hand: that lets a malformed one be made on purpose, which no compiler would
 *          ever emit. Facts for the size and descriptor tests are written by hand too, a few types at a time. The
 *          later tests read three real compiled modules (Test17Modules.hpp) and check what is extracted.
 */
#include "TestSupport.hpp"
#include <Shaders/SpirvReflection.hpp>
#include "Test17Modules.hpp"

#include <cstdint>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Shaders;

TEST_SUITE("L17")
{

/// A valid five-word header: magic, version, generator, bound, reserved.
static std::vector<uint32_t> Header()
{
    return {0x07230203u, 0x00010300u, 0x00000000u, 32u, 0u};
}

/// Packs an instruction word: length in the high half, opcode in the low half.
static uint32_t Instruction(uint16_t opcode, uint16_t wordCount)
{
    return (static_cast<uint32_t>(wordCount) << 16) | opcode;
}

/// A type in hand-written facts: its opcode and the words after its result id.
static void AddType(SpirvFacts& facts, uint32_t id, uint16_t opcode, std::vector<uint32_t> operands)
{
    facts.types[id] = SpirvType{opcode, std::move(operands)};
}

// ------------------------------------------------------------------------------------------- SplitSpirv

FRG_TEST("A module not starting with the SPIR-V magic number is rejected",
         "The magic number is the only thing that tells SPIR-V from any other file. Without the check, a text file "
         "is cut into instructions and read as confident nonsense.",
         "0x07230203, in the very first word, checked once the module is known to hold five words; the error is "
         "ErrorCode::InvalidSpirv.")
{
    std::vector<uint32_t> notSpirv = Header();
    notSpirv[0] = 0xDEADBEEFu;
    const auto split = SplitSpirv(notSpirv);
    REQUIRE_FALSE(split.HasValue());
    CHECK(split.GetError().Code() == ErrorCode::InvalidSpirv);
}

FRG_TEST("A module too short to hold a header is rejected",
         "A truncated file, or an empty one, must not be indexed into.",
         "Fewer than five words cannot be SPIR-V. Check the size before reading word 0.")
{
    CHECK_FALSE(SplitSpirv(std::vector<uint32_t>{}).HasValue());
    CHECK_FALSE(SplitSpirv(std::vector<uint32_t>{0x07230203u, 1u}).HasValue());
}

FRG_TEST("A header with no instructions is a module of no instructions",
         "A valid module that declares nothing is legal, if useless. It must not be reported as malformed.",
         "The loop over the instructions should simply not run: success, and an empty vector.")
{
    const auto split = SplitSpirv(Header());
    REQUIRE(split.HasValue());
    CHECK(split.Value().empty());
}

FRG_TEST("An instruction claiming zero length is rejected rather than followed",
         "Walking the stream means stepping forward by each instruction's word count. A count of zero steps forward by "
         "nothing, and the loop spins for ever on a file someone handed you. A hang is far harder to find than an error.",
         "A word count of 0 is InvalidSpirv. No compiler emits one, which is exactly why nobody remembers to check.")
{
    std::vector<uint32_t> module = Header();
    module.push_back(Instruction(/*OpNop*/ 0u, /*wordCount*/ 0u));
    CHECK_FALSE(SplitSpirv(module).HasValue());
}

FRG_TEST("An instruction running past the end of the module is rejected",
         "A truncated file can leave a last instruction claiming more words than remain. Reading them walks off the end "
         "of the buffer.",
         "Check the count against what is left (size - position), never position + count against the size.")
{
    std::vector<uint32_t> module = Header();
    module.push_back(Instruction(/*OpName*/ 5u, /*wordCount*/ 50u));
    CHECK_FALSE(SplitSpirv(module).HasValue());
}

FRG_TEST("A well-formed stream is cut into its instructions",
         "The ordinary path: instructions of different lengths, each found whole, in order, with its opcode.",
         "The count is the high sixteen bits of the first word and counts the whole instruction, that word included, "
         "not only the operands after it. Each instruction's words are a view into the module, starting at its first word.")
{
    std::vector<uint32_t> module = Header();
    module.push_back(Instruction(0u, 1u));            // OpNop, no operands
    module.push_back(Instruction(5u, 3u));            // OpName, two operands
    module.push_back(7u);
    module.push_back(0u);
    module.push_back(Instruction(17u, 2u));           // OpCapability, one operand
    module.push_back(1u);                             // Shader
    const auto split = SplitSpirv(module);
    REQUIRE(split.HasValue());
    const auto& in = split.Value();
    REQUIRE(in.size() == 3u);
    CHECK(in[0].opcode == 0u);  CHECK(in[0].words.size() == 1u);
    CHECK(in[1].opcode == 5u);  CHECK(in[1].words.size() == 3u);
    CHECK(in[2].opcode == 17u); CHECK(in[2].words.size() == 2u);
    CHECK(in[1].words.data() == module.data() + 6);
    CHECK(in[1].words[1] == 7u);
}

FRG_TEST("A real module is cut into instructions that cover every word after the header",
         "A compiled shader is hundreds of words. If every instruction is found whole, their counts add up to the "
         "module's size less the five header words, and the first is OpCapability (17), as SPIR-V requires.",
         "A total that falls short means the loop stopped early; one that is too large, that a word was counted twice.")
{
    const auto split = SplitSpirv(spv17::kCompute);
    REQUIRE(split.HasValue());
    size_t total = 0u;
    for (const SpirvInstruction& in : split.Value()) total += in.words.size();
    CHECK(total == spv17::kCompute.size() - 5u);
    REQUIRE_FALSE(split.Value().empty());
    CHECK(split.Value().front().opcode == 17u);
}

// ------------------------------------------------------------------------------------------- ReadSpirvString

FRG_TEST("A string is read four bytes to a word, the lowest byte first",
         "Entry-point names, variable names and extension names are all strings packed this way: \"main\" is the word "
         "0x6e69616d, 'm' in the lowest byte, then a word of zeros.",
         "Byte b of a word is (word >> (8 * b)) & 0xFF, b from 0 to 3. Stop at the first 0 byte.")
{
    const std::vector<uint32_t> words = {0x6e69616du, 0x00000000u, 0x12345678u};
    size_t at = 0u;
    CHECK(ReadSpirvString(words, at) == "main");
    CHECK_MESSAGE(at == 2u, "after \"main\" and its word of zeros, at should be 2, the word after them; it is " << at);
}

FRG_TEST("A string ends at its 0 byte, inside a word or in a word of its own",
         "\"ab\" fits in one word with its 0 byte; \"abcde\" takes two. The index after the string is where the next "
         "operand starts, so it must be exactly right.",
         "The word holding the 0 byte is the string's last: at moves past it, whichever byte the 0 was in.")
{
    size_t at = 1u;
    const std::vector<uint32_t> ab = {99u, 0x00006261u, 42u};
    CHECK(ReadSpirvString(ab, at) == "ab");
    CHECK(at == 2u);
    at = 0u;
    const std::vector<uint32_t> abcde = {0x64636261u, 0x00000065u, 42u};
    CHECK(ReadSpirvString(abcde, at) == "abcde");
    CHECK(at == 2u);
}

FRG_TEST("A string with no 0 byte stops at the end of the words",
         "A malformed instruction can hold a string that never ends. Reading on would leave the instruction.",
         "The loop runs while at < words.size(); when it ends without a 0 byte, at is words.size() and the bytes read "
         "so far are the string.")
{
    const std::vector<uint32_t> words = {0x64636261u};
    size_t at = 0u;
    CHECK(ReadSpirvString(words, at) == "abcd");
    CHECK(at == 1u);
}

// ------------------------------------------------------------------------------------------- GatherSpirvFacts

FRG_TEST("The stage, the entry point and the local size come from their instructions",
         "OpEntryPoint names the stage by its execution model and the entry point by a string; OpExecutionMode "
         "LocalSize gives a compute shader's workgroup size.",
         "Execution models 0 Vertex, 4 Fragment, 5 GLCompute; the name starts at word 3. LocalSize is mode 17, its "
         "three sizes words 3 to 5.")
{
    const auto c = SplitSpirv(spv17::kCompute), f = SplitSpirv(spv17::kFragment), v = SplitSpirv(spv17::kVertex);
    REQUIRE(c.HasValue()); REQUIRE(f.HasValue()); REQUIRE(v.HasValue());
    const SpirvFacts compute = GatherSpirvFacts(c.Value());
    CHECK(compute.stage == ShaderStage::Compute);
    CHECK(compute.entryPointName == "main");
    CHECK(compute.localSize == std::array<uint32_t, 3>{4u, 1u, 1u});
    CHECK(GatherSpirvFacts(f.Value()).stage == ShaderStage::Fragment);
    CHECK(GatherSpirvFacts(v.Value()).stage == ShaderStage::Vertex);
}

FRG_TEST("Names, decorations and variables are kept by result id",
         "Everything after this pass is looked up by id: a variable's name, its Binding and DescriptorSet, its type.",
         "OpName (5) is id then string; OpDecorate (71) is id, decoration, then its literal; OpVariable (59) is pointer "
         "type, id, storage class. Keep a decoration with no literal (Block, BufferBlock) as 1.")
{
    const auto split = SplitSpirv(spv17::kCompute);
    REQUIRE(split.HasValue());
    const SpirvFacts facts = GatherSpirvFacts(split.Value());
    uint32_t dst = 0u, storageBuffers = 0u, pushBlocks = 0u;
    for (const auto& [id, name] : facts.names) if (name == "dst") dst = id;
    REQUIRE_MESSAGE(dst != 0u, "no OpName \"dst\" was kept");
    for (const SpirvVariable& v : facts.variables) {
        storageBuffers += v.storageClass == 12u;
        pushBlocks += v.storageClass == 9u;
    }
    CHECK(storageBuffers == 2u);
    CHECK(pushBlocks == 1u);
    REQUIRE(facts.decorations.count(dst) == 1u);
    CHECK(facts.decorations.at(dst).at(33u) == 1u);        // Binding 1
    CHECK(facts.decorations.at(dst).at(34u) == 0u);        // DescriptorSet 0
}

FRG_TEST("LocalSizeId takes its sizes from constants",
         "A workgroup size can be given by specialisation constants, with OpExecutionModeId LocalSizeId (mode 38): the "
         "operands are the ids of constants, not sizes, and the constants come later in the module.",
         "Keep the three ids, and look them up once every OpConstant and OpSpecConstant (43, 50) has been read: "
         "result id is word 2, the value word 3. A constant that is not there gives 1: a workgroup of 0 would run nothing.")
{
    std::vector<uint32_t> module = Header();
    for (uint32_t w : {Instruction(331u, 6u), 1u, 38u, 10u, 11u, 12u}) module.push_back(w);   // OpExecutionModeId
    for (uint32_t id = 10u; id <= 12u; ++id)
        for (uint32_t w : {Instruction(50u, 4u), 2u, id, 16u >> (id - 10u)}) module.push_back(w); // OpSpecConstant 16, 8, 4
    const auto split = SplitSpirv(module);
    REQUIRE(split.HasValue());
    CHECK(GatherSpirvFacts(split.Value()).localSize == std::array<uint32_t, 3>{16u, 8u, 4u});

    std::vector<uint32_t> noThird = Header();                                                 // constant 12 left out
    for (uint32_t w : {Instruction(331u, 6u), 1u, 38u, 10u, 11u, 12u}) noThird.push_back(w);
    for (uint32_t id = 10u; id <= 11u; ++id)
        for (uint32_t w : {Instruction(50u, 4u), 2u, id, 16u >> (id - 10u)}) noThird.push_back(w);
    const auto split2 = SplitSpirv(noThird);
    REQUIRE(split2.HasValue());
    CHECK_MESSAGE((GatherSpirvFacts(split2.Value()).localSize == std::array<uint32_t, 3>{16u, 8u, 1u}),
                  "a size whose constant is missing should be 1, one invocation along that axis, not 0");
}

FRG_TEST("An instruction too short for its operands is skipped, not read past",
         "SplitSpirv guarantees an instruction fits in the module, not that it has the operands its opcode needs. An "
         "OpName of one word, or an OpDecorate of two, must not be read beyond its end.",
         "Check words.size() before each read: OpName needs 3, OpEntryPoint 4, OpExecutionMode and OpExecutionModeId 6, "
         "OpDecorate 3, OpMemberDecorate 5, OpConstant 4, OpVariable 4, a type 2. Each one here is a word short.")
{
    std::vector<uint32_t> module = Header();
    module.push_back(Instruction(5u, 1u));                                              // OpName with nothing
    for (uint32_t w : {Instruction(15u, 3u), 4u, 1u}) module.push_back(w);              // OpEntryPoint, no name
    for (uint32_t w : {Instruction(16u, 5u), 1u, 17u, 8u, 8u}) module.push_back(w);     // LocalSize with two sizes
    for (uint32_t w : {Instruction(331u, 5u), 1u, 38u, 10u, 11u}) module.push_back(w); // LocalSizeId with two ids
    module.push_back(Instruction(71u, 2u)); module.push_back(9u);                       // OpDecorate with no decoration
    for (uint32_t w : {Instruction(72u, 4u), 9u, 0u, 35u}) module.push_back(w);         // Offset with no value
    for (uint32_t w : {Instruction(43u, 3u), 1u, 12u}) module.push_back(w);             // OpConstant with no value
    module.push_back(Instruction(59u, 2u)); module.push_back(9u);                       // OpVariable with no id
    module.push_back(Instruction(22u, 1u));                                             // OpTypeFloat with no id
    const auto split = SplitSpirv(module);
    REQUIRE(split.HasValue());
    const SpirvFacts facts = GatherSpirvFacts(split.Value());
    CHECK(facts.names.empty());
    CHECK_MESSAGE(facts.stage == ShaderStage::Vertex, "an OpEntryPoint of 3 words has no name: skip it, stage and all");
    CHECK(facts.entryPointName.empty());
    CHECK_MESSAGE((facts.localSize == std::array<uint32_t, 3>{0u, 0u, 0u}),
                  "a LocalSize or LocalSizeId of 5 words has only two sizes: skip it");
    CHECK(facts.decorations.empty());
    CHECK(facts.memberOffsets.empty());
    CHECK(facts.constants.empty());
    CHECK(facts.variables.empty());
    CHECK(facts.types.empty());
}

FRG_TEST("Types are kept by result id, the acceleration structure among them",
         "Every later step finds a type by its id: a vector's component, an array's element, what a pointer points to. "
         "OpTypeAccelerationStructureKHR (5341) is outside the run of opcodes 19 to 32, and a ray query reads one.",
         "Keep OpTypeVoid (19) to OpTypePointer (32), and 5341: the result id is word 1, the operands every word after it.")
{
    std::vector<uint32_t> module = Header();
    for (uint32_t w : {Instruction(22u, 3u), 1u, 32u}) module.push_back(w);            // %1 = OpTypeFloat 32
    for (uint32_t w : {Instruction(23u, 4u), 2u, 1u, 4u}) module.push_back(w);         // %2 = OpTypeVector %1 4
    for (uint32_t w : {Instruction(5341u, 2u), 9u}) module.push_back(w);               // %9 = OpTypeAccelerationStructureKHR
    const auto split = SplitSpirv(module);
    REQUIRE(split.HasValue());
    const SpirvFacts facts = GatherSpirvFacts(split.Value());
    REQUIRE(facts.types.count(1u) == 1u);
    CHECK(facts.types.at(1u).opcode == 22u);
    CHECK(facts.types.at(1u).operands == std::vector<uint32_t>{32u});
    REQUIRE(facts.types.count(2u) == 1u);
    CHECK(facts.types.at(2u).operands == std::vector<uint32_t>{1u, 4u});
    REQUIRE_MESSAGE(facts.types.count(9u) == 1u, "OpTypeAccelerationStructureKHR (5341) was not kept");
    CHECK(facts.types.at(9u).opcode == 5341u);
    CHECK(facts.types.at(9u).operands.empty());
}

// ------------------------------------------------------------------------------------------- SpirvSizeOf

FRG_TEST("Scalars, vectors and matrices have their sizes",
         "A push-constant range must cover the block exactly; every block's size is built from these.",
         "An int or float is width / 8 bytes; a vector, component size times count; a matrix, column count times its "
         "MatrixStride, or times its column's size without one.")
{
    SpirvFacts f;
    AddType(f, 1u, 22u, {32u});           // float
    AddType(f, 2u, 23u, {1u, 4u});        // vec4
    AddType(f, 3u, 24u, {2u, 4u});        // mat4
    AddType(f, 4u, 23u, {1u, 3u});        // vec3
    AddType(f, 5u, 24u, {4u, 3u});        // mat3
    AddType(f, 6u, 21u, {64u, 0u});       // uint64_t
    CHECK(SpirvSizeOf(f, 1u) == 4u);
    CHECK(SpirvSizeOf(f, 2u) == 16u);
    CHECK(SpirvSizeOf(f, 3u) == 64u);
    CHECK(SpirvSizeOf(f, 5u) == 36u);
    CHECK_MESSAGE(SpirvSizeOf(f, 5u, 16u) == 48u, "a mat3 with MatrixStride 16 is three 16-byte columns, 48 bytes");
    CHECK(SpirvSizeOf(f, 6u) == 8u);
    CHECK(SpirvSizeOf(f, 99u) == 0u);
}

FRG_TEST("A type that contains itself is refused, not followed for ever",
         "No compiler emits a vector whose component is itself, but a damaged or hand-made module can, and a size "
         "computed by recursion would then recurse until the stack runs out: a crash on a file someone handed you.",
         "Count the depth: each part's size is asked with depth + 1, in every case that asks (vector, matrix, array, "
         "struct), and past 32 the answer is 0.")
{
    SpirvFacts f;
    AddType(f, 5u, 23u, {5u, 4u});        // a vector of four of itself
    AddType(f, 6u, 30u, {6u});            // a struct whose member is itself
    AddType(f, 7u, 28u, {7u, 9u});        // an array of two of itself
    f.constants[9u] = 2u;
    AddType(f, 8u, 24u, {8u, 4u});        // a matrix whose column is itself
    CHECK(SpirvSizeOf(f, 5u) == 0u);
    CHECK(SpirvSizeOf(f, 6u) == 0u);
    CHECK(SpirvSizeOf(f, 7u) == 0u);
    CHECK(SpirvSizeOf(f, 8u) == 0u);
}

FRG_TEST("A type several levels deep is sized all the way down",
         "Real blocks nest: a struct holding a struct holding a vector. The limit on depth must stop only a type that "
         "contains itself, never a real one.",
         "16 instead of 32: c was sized 0, so the limit stopped a real type; the float in c's vec4 is five levels below "
         "the block, far short of 32. These are glslang's offsets for struct A { vec4 colour; }; struct B { A a; }; "
         "struct C { B b; }; and a push block { float x; C c; }.")
{
    SpirvFacts f;
    AddType(f, 1u, 22u, {32u});           // float
    AddType(f, 2u, 23u, {1u, 4u});        // vec4
    AddType(f, 3u, 30u, {2u});            // A { vec4 colour; }
    AddType(f, 4u, 30u, {3u});            // B { A a; }
    AddType(f, 5u, 30u, {4u});            // C { B b; }
    AddType(f, 6u, 30u, {1u, 5u});        // the push block { float x; C c; }
    f.memberOffsets[3u] = {{0u, 0u}};
    f.memberOffsets[4u] = {{0u, 0u}};
    f.memberOffsets[5u] = {{0u, 0u}};
    f.memberOffsets[6u] = {{0u, 0u}, {1u, 16u}};
    CHECK_MESSAGE(SpirvSizeOf(f, 6u) == 32u, "c starts at 16 and is one vec4, five levels below the block: 32 bytes");
}

FRG_TEST("An array's size uses its ArrayStride",
         "In a block, an array of vec3 is usually laid out 16 bytes apart: three of them are 48 bytes, not 36.",
         "The length is a constant: look its id up in constants. The stride is the array type's ArrayStride decoration "
         "(6); without one, the element's own size.")
{
    SpirvFacts f;
    AddType(f, 1u, 22u, {32u});
    AddType(f, 2u, 23u, {1u, 3u});        // vec3
    f.constants[7u] = 3u;
    AddType(f, 3u, 28u, {2u, 7u});        // vec3[3]
    CHECK(SpirvSizeOf(f, 3u) == 36u);
    f.decorations[3u][6u] = 16u;          // ArrayStride 16
    CHECK(SpirvSizeOf(f, 3u) == 48u);
}

FRG_TEST("A struct's size is the furthest end of any member",
         "{ vec4 a; float b; } is 20 bytes: b starts at 16. Members need not be declared in offset order, so the size is "
         "the largest Offset plus size, not the last member's.",
         "Offset (35) and MatrixStride (7) are member decorations: memberOffsets and memberMatrixStrides, by struct and "
         "member index. A member's matrix stride is passed down to its size.")
{
    SpirvFacts f;
    AddType(f, 1u, 22u, {32u});
    AddType(f, 2u, 23u, {1u, 4u});
    AddType(f, 3u, 30u, {2u, 1u});        // struct { vec4; float; }
    f.memberOffsets[3u] = {{0u, 0u}, {1u, 16u}};
    CHECK(SpirvSizeOf(f, 3u) == 20u);
    AddType(f, 4u, 30u, {1u, 2u});        // struct { float at 32; vec4 at 0; }: declared out of offset order
    f.memberOffsets[4u] = {{0u, 32u}, {1u, 0u}};
    CHECK(SpirvSizeOf(f, 4u) == 36u);
    AddType(f, 5u, 24u, {2u, 3u});        // a matrix of three vec4 columns
    AddType(f, 6u, 30u, {5u});
    f.memberOffsets[6u] = {{0u, 0u}};
    f.memberMatrixStrides[6u] = {{0u, 32u}};
    CHECK_MESSAGE(SpirvSizeOf(f, 6u) == 96u, "the member's MatrixStride of 32 was not passed to the matrix's size");
}

// ------------------------------------------------------------------------------------------- SpirvDescriptorType

FRG_TEST("Buffers get their descriptor type from their storage class",
         "A uniform block and a storage block can look the same in GLSL's output; the storage class, and for old "
         "modules the BufferBlock decoration, tell them apart.",
         "StorageBuffer (12): storage buffer. Uniform (2): storage buffer if the type is decorated BufferBlock (3), else "
         "uniform buffer. Input, Output, PushConstant: not a descriptor, VK_DESCRIPTOR_TYPE_MAX_ENUM.")
{
    SpirvFacts f;
    AddType(f, 1u, 30u, {});
    AddType(f, 2u, 30u, {});
    f.decorations[2u][3u] = 1u;           // BufferBlock
    CHECK(SpirvDescriptorType(f, 12u, 1u) == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
    CHECK(SpirvDescriptorType(f, 2u, 1u) == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER);
    CHECK(SpirvDescriptorType(f, 2u, 2u) == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
    CHECK(SpirvDescriptorType(f, 1u, 1u) == VK_DESCRIPTOR_TYPE_MAX_ENUM);
    CHECK(SpirvDescriptorType(f, 9u, 1u) == VK_DESCRIPTOR_TYPE_MAX_ENUM);
}

FRG_TEST("Images, samplers and the rest get theirs from their type",
         "In UniformConstant (0), the type decides: a texture with its sampler, a sampler alone, an image sampled or "
         "stored, a texel buffer, an input attachment, an acceleration structure.",
         "OpTypeImage's operands after its id: sampled type, Dim, Depth, Arrayed, MS, Sampled, format. Dim 5 is Buffer, "
         "6 SubpassData; Sampled 2 means storage.")
{
    SpirvFacts f;
    AddType(f, 1u, 22u, {32u});
    AddType(f, 2u, 25u, {1u, 1u, 0u, 0u, 0u, 1u, 0u});   // image2D, sampled
    AddType(f, 3u, 25u, {1u, 1u, 0u, 0u, 0u, 2u, 4u});   // image2D, storage (rgba8)
    AddType(f, 4u, 25u, {1u, 5u, 0u, 0u, 0u, 1u, 0u});   // Dim Buffer, sampled
    AddType(f, 5u, 25u, {1u, 5u, 0u, 0u, 0u, 2u, 1u});   // Dim Buffer, storage
    AddType(f, 6u, 25u, {1u, 6u, 0u, 0u, 0u, 2u, 0u});   // SubpassData
    AddType(f, 7u, 27u, {2u});                           // sampled image
    AddType(f, 8u, 26u, {});                             // sampler
    AddType(f, 9u, 5341u, {});                           // acceleration structure
    CHECK(SpirvDescriptorType(f, 0u, 2u) == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE);
    CHECK(SpirvDescriptorType(f, 0u, 3u) == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE);
    CHECK(SpirvDescriptorType(f, 0u, 4u) == VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER);
    CHECK(SpirvDescriptorType(f, 0u, 5u) == VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER);
    CHECK(SpirvDescriptorType(f, 0u, 6u) == VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT);
    CHECK(SpirvDescriptorType(f, 0u, 7u) == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER);
    CHECK(SpirvDescriptorType(f, 0u, 8u) == VK_DESCRIPTOR_TYPE_SAMPLER);
    CHECK(SpirvDescriptorType(f, 0u, 9u) == VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR);
    CHECK(SpirvDescriptorType(f, 0u, 1u) == VK_DESCRIPTOR_TYPE_MAX_ENUM);
    CHECK(SpirvDescriptorType(f, 0u, 42u) == VK_DESCRIPTOR_TYPE_MAX_ENUM);
}

// ------------------------------------------------------------------------------------------- ReflectSpirv

FRG_TEST("A module SplitSpirv refuses is refused by ReflectSpirv, with its reason",
         "ReflectSpirv is the one the rest of the engine calls; a bad file must reach it as an error, not as an empty "
         "interface that looks like a shader with no inputs.",
         "FRG_TRY on SplitSpirv returns its error, InvalidSpirv, from ReflectSpirv.")
{
    std::vector<uint32_t> module = Header();
    module.push_back(Instruction(1u, 0u));
    const auto r = ReflectSpirv(module);
    REQUIRE_FALSE(r.HasValue());
    CHECK(r.GetError().Code() == ErrorCode::InvalidSpirv);
    CHECK(ReflectSpirv(Header()).HasValue());
}

FRG_TEST("A compute shader's storage buffers, push block and local size are read",
         "Two storage buffers, a 4-byte push block, local size 4 x 1 x 1: what a compute pipeline's layout and dispatch are built from.",
         "No bindings at all: a storage buffer is in the StorageBuffer storage class, 12, not Uniform. A local size of 0: read OpExecutionMode, mode 17, LocalSize.")
{
    const auto r = ReflectSpirv(spv17::kCompute);
    REQUIRE(r.HasValue());
    REQUIRE(r.Value().bindings.size() == 2u);
    CHECK(r.Value().bindings[0].binding == 0u);
    CHECK(r.Value().bindings[1].binding == 1u);
    CHECK(r.Value().bindings[0].type == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
    CHECK(r.Value().bindings[1].type == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
    CHECK(r.Value().pushConstantSize == 4u);
    CHECK(r.Value().localSizeX == 4u);
    CHECK(r.Value().localSizeY == 1u);
    CHECK(r.Value().localSizeZ == 1u);
}

FRG_TEST("Each resource gets its descriptor type, set and array count",
         "A texture array, a uniform buffer and a storage image in another set: the three shapes most layouts are made of.",
         "A texture count of 1: unwrap OpTypeArray for its length. Everything in set 0: read the DescriptorSet decoration. A sampled image called storage, or the reverse: OpTypeImage's Sampled operand is 1 for sampled, 2 for storage.")
{
    const auto r = ReflectSpirv(spv17::kFragment);
    REQUIRE(r.HasValue());
    REQUIRE(r.Value().bindings.size() == 4u);
    const auto& b = r.Value().bindings;
    CHECK(b[0].set == 0u); CHECK(b[0].binding == 0u); CHECK(b[0].type == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER); CHECK(b[0].count == 3u);
    CHECK(b[1].set == 0u); CHECK(b[1].binding == 1u); CHECK(b[1].type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER);        CHECK(b[1].count == 1u);
    CHECK(b[2].set == 1u); CHECK(b[2].binding == 0u); CHECK(b[2].type == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE);         CHECK(b[2].count == 1u);
}

FRG_TEST("A runtime array of resources is one binding with a count of 0",
         "sampler2D all[] has no length: it is as long as the descriptor set it is bound to (bindless, Lessons 41 and 42). "
         "A layout built from the reflection declares it with a count it chooses, so the reflection must say unbounded.",
         "A count of 1, or a type of VK_DESCRIPTOR_TYPE_MAX_ENUM: unwrap OpTypeRuntimeArray (29) as well as OpTypeArray; "
         "its one operand is the element type, and it has no length, so the count is 0.")
{
    const auto r = ReflectSpirv(spv17::kFragment);
    REQUIRE(r.HasValue());
    REQUIRE(r.Value().bindings.size() == 4u);
    const ReflectedBinding& all = r.Value().bindings[3];
    CHECK(all.set == 2u); CHECK(all.binding == 0u);
    CHECK(all.type == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER);
    CHECK_MESSAGE(all.count == 0u, "a runtime array is unbounded: count 0, not " << all.count);
}

FRG_TEST("A resource with no set, or an array with no length, still gets a set and a count",
         "Vulkan asks for both DescriptorSet and Binding on every resource (VUID-StandaloneSpirv-UniformConstant-06677), "
         "and glslang writes DescriptorSet 0 itself when the GLSL has no set =; a hand-made or damaged module can leave "
         "it out, or name a length constant that is not there. The reflection still describes every resource.",
         "No DescriptorSet: set 0. An OpTypeArray whose length constant is missing: count 1, one resource.")
{
    std::vector<uint32_t> module = Header();
    for (uint32_t w : {Instruction(71u, 4u), 20u, 33u, 0u}) module.push_back(w);        // OpDecorate %20 Binding 0
    for (uint32_t w : {Instruction(71u, 4u), 21u, 33u, 1u}) module.push_back(w);        // OpDecorate %21 Binding 1
    for (uint32_t w : {Instruction(71u, 4u), 21u, 34u, 0u}) module.push_back(w);        // OpDecorate %21 DescriptorSet 0
    for (uint32_t w : {Instruction(26u, 2u), 1u}) module.push_back(w);                  // %1 = OpTypeSampler
    for (uint32_t w : {Instruction(32u, 4u), 2u, 0u, 1u}) module.push_back(w);          // %2 = pointer to %1
    for (uint32_t w : {Instruction(59u, 4u), 2u, 20u, 0u}) module.push_back(w);         // %20, a sampler with no set
    for (uint32_t w : {Instruction(28u, 4u), 3u, 1u, 99u}) module.push_back(w);         // %3 = %1[%99], no %99
    for (uint32_t w : {Instruction(32u, 4u), 4u, 0u, 3u}) module.push_back(w);          // %4 = pointer to %3
    for (uint32_t w : {Instruction(59u, 4u), 4u, 21u, 0u}) module.push_back(w);         // %21, the array
    const auto r = ReflectSpirv(module);
    REQUIRE(r.HasValue());
    REQUIRE(r.Value().bindings.size() == 2u);
    const auto& b = r.Value().bindings;
    CHECK_MESSAGE(b[0].set == 0u, "a resource with no DescriptorSet should be in set 0");
    CHECK(b[0].binding == 0u); CHECK(b[0].count == 1u); CHECK(b[0].type == VK_DESCRIPTOR_TYPE_SAMPLER);
    CHECK(b[1].set == 0u); CHECK(b[1].binding == 1u); CHECK(b[1].type == VK_DESCRIPTOR_TYPE_SAMPLER);
    CHECK_MESSAGE(b[1].count == 1u, "an array whose length is missing should count 1, not " << b[1].count);
}

FRG_TEST("A push block's size runs to the end of its last member",
         "{ vec4 a; float b; } is 20 bytes: b starts at offset 16. The size is the furthest member end, not the last member's size.",
         "4 instead of 20: the size is the furthest member end, each member's Offset plus its size, not the last member's size alone.")
{
    const auto r = ReflectSpirv(spv17::kFragment);
    REQUIRE(r.HasValue());
    CHECK(r.Value().pushConstantSize == 20u);
}

FRG_TEST("Inputs and outputs keep their locations and component counts",
         "uv is location 0 with 2 components, tint location 1 with 4, fade location 2 with 1; the output colour is "
         "location 0 with 4. The module declares tint before uv, so they come out in location order only if sorted.",
         "Every component count 4: take it from the variable's OpTypeVector, and 1 for a scalar. tint first: sort the "
         "inputs and the outputs by location.")
{
    const auto r = ReflectSpirv(spv17::kFragment);
    REQUIRE(r.HasValue());
    REQUIRE(r.Value().inputs.size() == 3u);
    CHECK(r.Value().inputs[0].location == 0u); CHECK(r.Value().inputs[0].componentCount == 2u);
    CHECK(r.Value().inputs[1].location == 1u); CHECK(r.Value().inputs[1].componentCount == 4u);
    CHECK(r.Value().inputs[2].location == 2u); CHECK(r.Value().inputs[2].componentCount == 1u);
    REQUIRE(r.Value().outputs.size() == 1u);
    CHECK(r.Value().outputs[0].location == 0u); CHECK(r.Value().outputs[0].componentCount == 4u);
}

FRG_TEST("Built-ins such as gl_Position are not reported as outputs",
         "gl_Position is written, but it has no location: the stage interface is uv alone.",
         "Two outputs: gl_Position lives in a block with no Location decoration, so skip built-ins and anything without a Location. uv with 4 components: see the component-count test.")
{
    const auto r = ReflectSpirv(spv17::kVertex);
    REQUIRE(r.HasValue());
    REQUIRE(r.Value().outputs.size() == 1u);
    CHECK(r.Value().outputs[0].location == 0u);
    CHECK(r.Value().outputs[0].componentCount == 2u);
}

FRG_TEST("ReflectSpirv passes on the stage and the entry point",
         "A pipeline needs each module's stage and entry-point name: GLCompute, Fragment, Vertex; main.",
         "Every stage Vertex, or an empty name: copy stage and entryPointName from GatherSpirvFacts's result.")
{
    const auto c = ReflectSpirv(spv17::kCompute), f = ReflectSpirv(spv17::kFragment), v = ReflectSpirv(spv17::kVertex);
    REQUIRE(c.HasValue()); REQUIRE(f.HasValue()); REQUIRE(v.HasValue());
    CHECK(c.Value().stage == ShaderStage::Compute);
    CHECK(f.Value().stage == ShaderStage::Fragment);
    CHECK(v.Value().stage == ShaderStage::Vertex);
    CHECK(c.Value().entryPointName == "main");
}

// ------------------------------------------------- stage interface matching

FRG_TEST("Matching outputs and inputs agree",
         "A vertex shader writing location 0 and a fragment shader reading "
         "location 0 is the ordinary, correct case.",
         "Compare by location, then by component count.")
{
    ReflectionResult vertex;
    vertex.outputs = {ReflectedIoVariable{0u, 4u, "colour"}};
    ReflectionResult fragment;
    fragment.inputs = {ReflectedIoVariable{0u, 4u, "colour"}};
    CHECK(ValidateStageInterface(vertex, fragment).empty());
}

FRG_TEST("An input with no matching output is reported",
         "Both shaders compile. Only the validation layer, when it is on, reports it, and stops the call only if the "
         "messenger asks it to (VUID-RuntimeSpirv-OpEntryPoint-08743); without it, the fragment shader reads a value "
         "nobody wrote.",
         "Every input needs a producer. The reverse is not true: an unused "
         "output is legal, if wasteful.")
{
    ReflectionResult vertex;
    vertex.outputs = {ReflectedIoVariable{0u, 4u, "colour"}};
    ReflectionResult fragment;
    fragment.inputs = {ReflectedIoVariable{1u, 4u, "normal"}};
    const auto problems = ValidateStageInterface(vertex, fragment);
    CHECK_FALSE(problems.empty());
}

FRG_TEST("A component count mismatch is reported",
         "Writing a vec3 and reading a vec4 compiles on both sides. Only the validation layer, when it is on, reports "
         "it (VUID-RuntimeSpirv-OpEntryPoint-08743), and stops the call only if the messenger asks it to; without it, "
         "the fourth component is undefined.",
         "Locations matching is not enough. Compare the widths too.")
{
    ReflectionResult vertex;
    vertex.outputs = {ReflectedIoVariable{0u, 3u, "normal"}};
    ReflectionResult fragment;
    fragment.inputs = {ReflectedIoVariable{0u, 4u, "normal"}};
    CHECK_FALSE(ValidateStageInterface(vertex, fragment).empty());
}

FRG_TEST("A problem report names the location it is about",
         "The message ends up in front of a person. 'Stage interface mismatch' "
         "with no location sends them reading both shaders line by line.",
         "Put the location in the string, as \"location 7\".")
{
    ReflectionResult vertex;
    ReflectionResult fragment;
    fragment.inputs = {ReflectedIoVariable{7u, 4u, "whatever"}};
    const auto problems = ValidateStageInterface(vertex, fragment);
    REQUIRE_FALSE(problems.empty());
    CHECK_MESSAGE(problems[0].find("location 7") != std::string::npos, "the message was: " << problems[0]);
}

FRG_TEST("Every input is checked, and each problem names its location",
         "Shaders have several inputs, and a mistake can be in any of them; one report per problem, each with its "
         "location, lets a person fix them all in one go.",
         "Loop over every input, not only the first. Widths must be equal: an output wider than its input is reported "
         "too. Both messages, the missing output and the width, start with the location.")
{
    ReflectionResult vertex;
    vertex.outputs = {ReflectedIoVariable{0u, 4u, "a"}, ReflectedIoVariable{1u, 3u, "b"}, ReflectedIoVariable{3u, 4u, "d"}};
    ReflectionResult fragment;
    fragment.inputs = {ReflectedIoVariable{0u, 4u, "a"}, ReflectedIoVariable{1u, 4u, "b"}, ReflectedIoVariable{2u, 4u, "c"},
                       ReflectedIoVariable{3u, 2u, "d"}};
    const auto problems = ValidateStageInterface(vertex, fragment);
    REQUIRE_MESSAGE(problems.size() == 3u, "location 1 (vec3 to vec4), 2 (no output) and 3 (vec4 to vec2): "
                                           << problems.size() << " problems");
    CHECK_MESSAGE(problems[0].find("location 1") != std::string::npos, "the message was: " << problems[0]);
    CHECK_MESSAGE(problems[1].find("location 2") != std::string::npos, "the message was: " << problems[1]);
    CHECK_MESSAGE(problems[2].find("location 3") != std::string::npos, "the message was: " << problems[2]);
}

FRG_TEST("An output nothing consumes is not an error",
         "A vertex shader may legally write more than the fragment shader "
         "reads. Reporting it as a failure would break working shaders.",
         "Only inputs need producers.")
{
    ReflectionResult vertex;
    vertex.outputs = {ReflectedIoVariable{0u, 4u, "used"},
                      ReflectedIoVariable{1u, 4u, "spare"}};
    ReflectionResult fragment;
    fragment.inputs = {ReflectedIoVariable{0u, 4u, "used"}};
    CHECK(ValidateStageInterface(vertex, fragment).empty());
}

} // TEST_SUITE
