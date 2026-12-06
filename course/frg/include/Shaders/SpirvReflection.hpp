/**
 * @file    SpirvReflection.hpp
 * @brief   Reading a shader's interface out of its SPIR-V.
 * @details Reflection makes the shader the single source of truth.
 *          Pure logic over a byte array, so it tests without a GPU.
 *          Design discussion: lessons/17-spirv-reflection.html
 */
#pragma once

#include <Core/Result.hpp>
#include <Shaders/ShaderModule.hpp>

#include <array>
#include <cstdint>
#include <map>
#include <span>
#include <string>
#include <vector>

namespace FRG::Shaders
{

/// @brief One @c layout(location = N) input or output.
struct ReflectedIoVariable final
{
    uint32_t    location{0u};
    uint32_t    componentCount{0u};  ///< 1 for float, 4 for vec4.
    std::string name;                ///< Empty when the module was stripped.
};

/// @brief One @c layout(set = S, binding = B) resource.
struct ReflectedBinding final
{
    uint32_t    set{0u};
    uint32_t    binding{0u};
    uint32_t    count{1u};           ///< 1 for one resource, an array's length, 0 for a runtime (unbounded) array.
    VkDescriptorType type{VK_DESCRIPTOR_TYPE_MAX_ENUM};
    std::string name;
};

/// @brief What a module needs from the outside world.
struct ReflectionResult final
{
    ShaderStage stage{ShaderStage::Vertex};
    std::string entryPointName;
    std::vector<ReflectedIoVariable> inputs;
    std::vector<ReflectedIoVariable> outputs;
    std::vector<ReflectedBinding>    bindings;
    uint32_t pushConstantSize{0u};   ///< Zero when the module declares none.
    uint32_t localSizeX{0u};         ///< Compute only.
    uint32_t localSizeY{0u};
    uint32_t localSizeZ{0u};
};

// ------------------------------------------------------------------------------------------- the parts of a reader

/// @brief One instruction of a module: its opcode, and all its words, the first one included.
struct SpirvInstruction final
{
    uint16_t                  opcode{0u};
    std::span<const uint32_t> words;     ///< words[0] holds the word count and the opcode; words.size() is the count.
};

/**
 * @brief   Checks a module's header and cuts the words after it into instructions. Lesson 17.
 * @return  The instructions in order, each a view into @p module; InvalidSpirv for a module that is not SPIR-V, or is
 *          cut short.
 *
 * @par What must hold
 * Fewer than five words, or a first word that is not the magic number 0x07230203: InvalidSpirv. From word 5 on, an
 * instruction's first word has its word count in the high 16 bits and its opcode in the low 16. A count of 0, or one
 * that runs past the end of the module: InvalidSpirv. Otherwise every instruction, in order, each as many words as its
 * count.
 *
 * @warning A malformed module can declare a word count of zero. Step forward by that and the loop never ends, on a
 *          file someone else supplied. Treat it as invalid rather than trusting the input.
 */
[[nodiscard]] Core::Result<std::vector<SpirvInstruction>> SplitSpirv(std::span<const uint32_t> module);

/**
 * @brief   Reads a literal string: UTF-8 bytes packed four to a word, the first in the lowest 8 bits, ended by a 0
 *          byte. Lesson 17.
 * @param   at  the index in @p words of the string's first word; on return, the index of the first word after it.
 * @details A string whose length is a multiple of four is followed by a whole word of zeros, its terminator. A string
 *          with no 0 byte before the end of @p words ends there, and @p at is then words.size().
 */
[[nodiscard]] std::string ReadSpirvString(std::span<const uint32_t> words, size_t& at);

/// @brief A type a module declares: its OpType opcode, and every word after its result id.
struct SpirvType final
{
    uint16_t              opcode{0u};
    std::vector<uint32_t> operands;
};

/// @brief One OpVariable: its pointer type, its result id, and its storage class.
struct SpirvVariable final
{
    uint32_t pointerType{0u};
    uint32_t id{0u};
    uint32_t storageClass{0u};
};

/// @brief What one pass over a module's instructions collects, by result id. Lesson 17.
struct SpirvFacts final
{
    ShaderStage             stage{ShaderStage::Vertex};
    std::string             entryPointName;
    std::array<uint32_t, 3> localSize{0u, 0u, 0u};   ///< compute only: LocalSize, or LocalSizeId's constants
    std::map<uint32_t, std::string>                  names;                ///< OpName
    std::map<uint32_t, std::map<uint32_t, uint32_t>> decorations;          ///< id -> decoration -> first literal, or 1
    std::map<uint32_t, std::map<uint32_t, uint32_t>> memberOffsets;        ///< struct -> member -> Offset
    std::map<uint32_t, std::map<uint32_t, uint32_t>> memberMatrixStrides;  ///< struct -> member -> MatrixStride
    std::map<uint32_t, SpirvType>                    types;                ///< every OpType, OpTypeFunction excepted
    std::map<uint32_t, uint32_t>                     constants;            ///< OpConstant, OpSpecConstant: first word
    std::vector<SpirvVariable>                       variables;            ///< in the order the module declares them
};

/**
 * @brief   Collects the facts a reflection needs from a module's instructions, in one pass. Lesson 17.
 *
 * @par What must hold
 * What is gathered, by opcode. OpName (5): the name of the id in word 1, the string from word 2. OpEntryPoint (15): the
 * stage from the execution model in word 1 (0 Vertex, 1 TessControl, 2 TessEval, 3 Geometry, 4 Fragment, 5 Compute,
 * 5313 to 5318 the ray tracing stages, 5364 Task, 5365 Mesh), the name from word 3. OpExecutionMode (16) LocalSize
 * (mode 17): words 3 to 5. OpExecutionModeId (331) LocalSizeId (mode 38): three constant ids, read once every constant
 * is known. OpDecorate (71): id, decoration, its first literal or 1. OpMemberDecorate (72): Offset (35) and
 * MatrixStride (7). OpConstant (43), OpSpecConstant (50): the value's first word, by result id. OpVariable (59). And
 * every type, OpTypeVoid (19) to OpTypePointer (32) and OpTypeAccelerationStructureKHR (5341), by result id. An
 * instruction too short for the words it should have is skipped.
 */
[[nodiscard]] SpirvFacts GatherSpirvFacts(std::span<const SpirvInstruction> instructions);

/**
 * @brief   The size in bytes of a type, as laid out in a block: what a push-constant range must cover. Lesson 17.
 * @param   matrixStride  the MatrixStride its member was decorated with, for a matrix; 0 when none.
 * @param   depth         how deep in a type this call is: 0 from outside; each part's size is asked with depth + 1.
 * @details An int or a float: its width / 8. A vector: its component's size times its count. A matrix: its column
 *          count times @p matrixStride, or times its column vector's size without one. An array: its length (a
 *          constant) times its ArrayStride decoration, or its element's size without one. A struct: the furthest end of
 *          any member, the member's Offset plus its size. Anything else: 0.
 *
 *          Not handled, and so sized wrong: a member decorated RowMajor (matrices are taken as column-major, GLSL's
 *          default); a pointer into a buffer (Lesson 75's buffer references), which is 0 here and 8 bytes in a block.
 *          The arithmetic is 32-bit, as SPIR-V's offsets are, so absurd Offsets or lengths in a damaged module wrap.
 *          A type nested more than 32 deep, which no compiler emits but a damaged module can (a vector of itself), is
 *          0: the recursion stops there rather than running out of stack.
 */
[[nodiscard]] uint32_t SpirvSizeOf(const SpirvFacts& facts, uint32_t typeId, uint32_t matrixStride = 0u,
                                   uint32_t depth = 0u);

/**
 * @brief   The descriptor type a resource variable needs, from its storage class and its type, arrays unwrapped.
 *          Lesson 17.
 * @return  VK_DESCRIPTOR_TYPE_MAX_ENUM for anything that is not a descriptor.
 * @details StorageBuffer (12): a storage buffer. Uniform (2): a storage buffer if the type is decorated BufferBlock
 *          (3, the old way of writing one), else a uniform buffer. UniformConstant (0), by the type: a sampled image
 *          (OpTypeSampledImage) a combined image sampler; a sampler a sampler; an acceleration structure one; an
 *          OpTypeImage by its Dim and Sampled operands: SubpassData (6) an input attachment, Buffer (5) a texel buffer,
 *          storage when Sampled is 2, uniform otherwise; any other Dim a storage image when Sampled is 2, a sampled
 *          image otherwise.
 */
[[nodiscard]] VkDescriptorType SpirvDescriptorType(const SpirvFacts& facts, uint32_t storageClass, uint32_t typeId);

/**
 * @brief   Parses a SPIR-V module's interface.
 *
 * @details Reflection makes the shader the single source of truth for what a pipeline must provide: its stage, its
 *          inputs and outputs, its descriptors, its push constants and, for compute, its workgroup size. Lesson 17.
 *
 * @par What must hold
 * A module SplitSpirv refuses is SplitSpirv's error, returned. Otherwise, from what GatherSpirvFacts gathers, each
 * variable by its storage class:
 * - PushConstant (9): pushConstantSize is the largest SpirvSizeOf of a push block.
 * - Input (1), Output (3): with a Location and no BuiltIn decoration, a stage interface variable; its component count
 *   from its OpTypeVector, 1 for a scalar. Built-ins such as gl_Position have no Location: they are skipped.
 * - UniformConstant (0), Uniform (2), StorageBuffer (12), with a Binding: a descriptor. An OpTypeArray gives its count
 *   (its length constant), an OpTypeRuntimeArray count 0 (unbounded); the descriptor type is SpirvDescriptorType of
 *   what is inside.
 * The set is the DescriptorSet decoration, 0 without one. Bindings are sorted by set then binding, inputs and outputs
 * by location.
 *
 * Not handled: per-vertex arrays (a geometry or tessellation shader's inputs, a mesh shader's outputs: their component
 * count reads as 1), interface blocks and matrices as inputs or outputs (one entry, 1 component), two variables packed
 * into one location with Component decorations, arrays of arrays of resources (the outer length only, and no descriptor
 * type), and more than one entry point in a module (the last one's stage and name are kept, and every resource and
 * interface variable of the module is reflected, whichever entry point uses it).
 */
[[nodiscard]] Core::Result<ReflectionResult> ReflectSpirv(std::span<const uint32_t> spirv);

/**
 * @brief   Checks that one stage's outputs match the next stage's inputs, by location and width. Lesson 17.
 * @return  An empty vector when they agree, otherwise one message per mismatch, naming the location.
 * @details The validation layer reports the same mismatches when it is on (VUID-RuntimeSpirv-OpEntryPoint-08743; an
 *          output wider than its input, VUID-RuntimeSpirv-maintenance4-06817), as the pipeline is created; this check
 *          gives the engine the answer with the layer off, and before any pipeline
 *          exists. It is written for stages whose interface is not arrayed, such as vertex to fragment (see
 *          ReflectSpirv's limits), and asks for equal widths, the rule without maintenance4; when the device enables the
 *          maintenance4 feature (core in Vulkan 1.3), Vulkan also allows an output wider than its input.
 */
[[nodiscard]] std::vector<std::string>
    ValidateStageInterface(const ReflectionResult& producer,
                           const ReflectionResult& consumer);

/// @brief A specialisation constant a module exposes.
struct SpecConstant final
{
    uint32_t    id{0u};       ///< The SpecId decoration, not the result id.
    std::string name;         ///< From OpName, when the module kept names.
};

/**
 * @brief   Extracts the specialisation constants a module declares.
 * @details Optional, a workshop item (TestEngine's bonus tests). Two pipelines differing only in a specialisation
 *          constant share nearly all their compilation work, so a cache keyed without them either collides or misses
 *          every time.
 *
 * @par What must hold
 * One entry for each result id an @c OpDecorate gives the @c SpecId decoration (decoration 1): the first operand is the
 * target result id and the third is the SpecId. Its name is the target's @c OpName where the module has one. A module
 * SplitSpirv refuses has none.
 */
[[nodiscard]] std::vector<SpecConstant> ReflectSpecConstants(
    std::span<const uint32_t> words);

} // namespace FRG::Shaders