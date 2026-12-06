#include "Pch.hpp"   // the standard library, for this module (frg/src/Shaders/Pch.hpp)
#include <Shaders/SpirvReflection.hpp>

using namespace FRG::Core;

namespace FRG::Shaders
{
//@@ step 9
Result<std::vector<SpirvInstruction>> SplitSpirv(std::span<const uint32_t> module)
{
    // The header: five words, the first of them the magic number. Checked before any word is read.
    if (module.size() < 5u)
        return Error(ErrorCode::InvalidSpirv, "fewer than five words: too short for a SPIR-V header");
    if (module[0] != 0x07230203u)
        return Error(ErrorCode::InvalidSpirv, "the first word is not the SPIR-V magic number 0x07230203");

    std::vector<SpirvInstruction> instructions;
    size_t at = 5u;                                             // the first instruction's first word
    while (at < module.size())
    {
        const uint16_t wordCount = static_cast<uint16_t>(module[at] >> 16);
        const uint16_t opcode = static_cast<uint16_t>(module[at] & 0xFFFFu);
        if (wordCount == 0u)                                    // stepping by 0 would never end
            return Error(ErrorCode::InvalidSpirv, "an instruction with a word count of 0, at word " + std::to_string(at));
        if (wordCount > module.size() - at)                     // what is left, so nothing is added that could overflow
            return Error(ErrorCode::InvalidSpirv,
                         "an instruction runs past the end of the module, at word " + std::to_string(at));
        instructions.push_back(SpirvInstruction{opcode, module.subspan(at, wordCount)});
        at += wordCount;
    }
    return instructions;
}
//@@ end

//@@ step 10
std::string ReadSpirvString(std::span<const uint32_t> words, size_t& at)
{
    std::string text;
    for (; at < words.size(); ++at)
    {
        for (int byte = 0; byte < 4; ++byte)                    // the lowest byte is the first character
        {
            const char c = static_cast<char>((words[at] >> (8 * byte)) & 0xFFu);
            if (c == '\0')
            {
                ++at;                                           // the word holding the 0 is the string's last
                return text;
            }
            text += c;
        }
    }
    return text;                                                // no 0 byte: the string stops at the end of the words
}
//@@ end

//@@ step 11
namespace
{
// OpEntryPoint's execution model, as a stage. A model the engine has no stage for leaves the stage as it was.
void SetStage(SpirvFacts& facts, uint32_t executionModel)
{
    switch (executionModel)
    {
    case 0: facts.stage = ShaderStage::Vertex; break;
    case 1: facts.stage = ShaderStage::TessControl; break;
    case 2: facts.stage = ShaderStage::TessEval; break;
    case 3: facts.stage = ShaderStage::Geometry; break;
    case 4: facts.stage = ShaderStage::Fragment; break;
    case 5: facts.stage = ShaderStage::Compute; break;          // GLCompute
    case 5313: facts.stage = ShaderStage::RayGeneration; break;
    case 5314: facts.stage = ShaderStage::Intersection; break;
    case 5315: facts.stage = ShaderStage::AnyHit; break;
    case 5316: facts.stage = ShaderStage::ClosestHit; break;
    case 5317: facts.stage = ShaderStage::Miss; break;
    case 5318: facts.stage = ShaderStage::Callable; break;
    case 5364: facts.stage = ShaderStage::Task; break;          // TaskEXT
    case 5365: facts.stage = ShaderStage::Mesh; break;          // MeshEXT
    default: break;
    }
}
} // namespace

SpirvFacts GatherSpirvFacts(std::span<const SpirvInstruction> instructions)
{
    SpirvFacts facts;
    std::array<uint32_t, 3> localSizeIds{0u, 0u, 0u};
    bool localSizeFromIds = false;

    for (const SpirvInstruction& instruction : instructions)
    {
        const std::span<const uint32_t> w = instruction.words;  // w[0] is the count and opcode; operands from w[1]
        switch (instruction.opcode)
        {
        case 5:                                                 // OpName: target id, then the name
            if (w.size() >= 3u)
            {
                size_t at = 2u;
                facts.names[w[1]] = ReadSpirvString(w, at);
            }
            break;
        case 15:                                                // OpEntryPoint: model, function id, name, interface ids
            if (w.size() >= 4u)
            {
                SetStage(facts, w[1]);
                size_t at = 3u;
                facts.entryPointName = ReadSpirvString(w, at);
            }
            break;
        case 16:                                                // OpExecutionMode: entry point, mode, literals
            if (w.size() >= 6u && w[2] == 17u)                  // LocalSize
                facts.localSize = {w[3], w[4], w[5]};
            break;
        case 331:                                               // OpExecutionModeId: entry point, mode, ids
            if (w.size() >= 6u && w[2] == 38u)                  // LocalSizeId: read once the constants are known
            {
                localSizeIds = {w[3], w[4], w[5]};
                localSizeFromIds = true;
            }
            break;
        case 71:                                                // OpDecorate: target, decoration, its literal if any
            if (w.size() >= 3u)
                facts.decorations[w[1]][w[2]] = w.size() >= 4u ? w[3] : 1u;
            break;
        case 72:                                                // OpMemberDecorate: struct, member, decoration, literal
            if (w.size() >= 5u && w[3] == 35u)                  // Offset
                facts.memberOffsets[w[1]][w[2]] = w[4];
            else if (w.size() >= 5u && w[3] == 7u)              // MatrixStride
                facts.memberMatrixStrides[w[1]][w[2]] = w[4];
            break;
        case 43:                                                // OpConstant: type, id, value
        case 50:                                                // OpSpecConstant: the same, its default value
            if (w.size() >= 4u)
                facts.constants[w[2]] = w[3];
            break;
        case 59:                                                // OpVariable: pointer type, id, storage class
            if (w.size() >= 4u)
                facts.variables.push_back(SpirvVariable{w[1], w[2], w[3]});
            break;
        default:                                                // OpTypeVoid (19) to OpTypePointer (32), and 5341
            if (((instruction.opcode >= 19u && instruction.opcode <= 32u) || instruction.opcode == 5341u) && w.size() >= 2u)
                facts.types[w[1]] = SpirvType{instruction.opcode, std::vector<uint32_t>(w.begin() + 2, w.end())};
            break;
        }
    }

    if (localSizeFromIds)
        for (size_t k = 0; k < 3u; ++k)
        {
            const auto constant = facts.constants.find(localSizeIds[k]);
            facts.localSize[k] = constant != facts.constants.end() ? constant->second : 1u;
        }
    return facts;
}
//@@ end

//@@ step 12
namespace
{
// Whether an id has a decoration at all: Block and BufferBlock have no literal, and a Location of 0 is still a Location.
bool HasDecoration(const SpirvFacts& facts, uint32_t id, uint32_t decoration)
{
    const auto forId = facts.decorations.find(id);
    return forId != facts.decorations.end() && forId->second.count(decoration) != 0u;
}

// A decoration's literal, or `otherwise` when the id does not have it.
uint32_t Decoration(const SpirvFacts& facts, uint32_t id, uint32_t decoration, uint32_t otherwise = 0u)
{
    const auto forId = facts.decorations.find(id);
    if (forId == facts.decorations.end())
        return otherwise;
    const auto value = forId->second.find(decoration);
    return value != forId->second.end() ? value->second : otherwise;
}

// A member's decoration, from memberOffsets or memberMatrixStrides, or 0.
uint32_t MemberValue(const std::map<uint32_t, std::map<uint32_t, uint32_t>>& table, uint32_t structId, uint32_t member)
{
    const auto forStruct = table.find(structId);
    if (forStruct == table.end())
        return 0u;
    const auto value = forStruct->second.find(member);
    return value != forStruct->second.end() ? value->second : 0u;
}
} // namespace

uint32_t SpirvSizeOf(const SpirvFacts& facts, uint32_t typeId, uint32_t matrixStride, uint32_t depth)
{
    if (depth > 32u)                                            // deeper than any real type: a damaged module
        return 0u;
    const auto found = facts.types.find(typeId);
    if (found == facts.types.end())
        return 0u;
    const std::vector<uint32_t>& o = found->second.operands;    // the words after the type's result id
    switch (found->second.opcode)
    {
    case 21:                                                    // OpTypeInt: width, signedness
    case 22:                                                    // OpTypeFloat: width
        return o.empty() ? 0u : o[0] / 8u;
    case 23:                                                    // OpTypeVector: component type, count
        return o.size() < 2u ? 0u : SpirvSizeOf(facts, o[0], 0u, depth + 1u) * o[1];
    case 24:                                                    // OpTypeMatrix: column type, column count
        if (o.size() < 2u)
            return 0u;
        return (matrixStride != 0u ? matrixStride : SpirvSizeOf(facts, o[0], 0u, depth + 1u)) * o[1];
    case 28:                                                    // OpTypeArray: element type, length (a constant's id)
    {
        if (o.size() < 2u)
            return 0u;
        const auto length = facts.constants.find(o[1]);
        const uint32_t count = length != facts.constants.end() ? length->second : 0u;
        const uint32_t stride = Decoration(facts, typeId, 6u, SpirvSizeOf(facts, o[0], 0u, depth + 1u));   // ArrayStride
        return stride * count;
    }
    case 30:                                                    // OpTypeStruct: member types
    {
        uint32_t end = 0u;
        for (uint32_t member = 0; member < o.size(); ++member)
        {
            const uint32_t offset = MemberValue(facts.memberOffsets, typeId, member);
            const uint32_t stride = MemberValue(facts.memberMatrixStrides, typeId, member);
            end = std::max(end, offset + SpirvSizeOf(facts, o[member], stride, depth + 1u));
        }
        return end;                                             // the furthest member end, not the last member's
    }
    default:
        return 0u;
    }
}
//@@ end

//@@ step 13
VkDescriptorType SpirvDescriptorType(const SpirvFacts& facts, uint32_t storageClass, uint32_t typeId)
{
    if (storageClass == 12u)                                    // StorageBuffer
        return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    if (storageClass == 2u)                                     // Uniform: BufferBlock is the old storage buffer
        return HasDecoration(facts, typeId, 3u) ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    if (storageClass != 0u)                                     // only UniformConstant is left
        return VK_DESCRIPTOR_TYPE_MAX_ENUM;

    const auto found = facts.types.find(typeId);
    if (found == facts.types.end())
        return VK_DESCRIPTOR_TYPE_MAX_ENUM;
    const std::vector<uint32_t>& o = found->second.operands;
    switch (found->second.opcode)
    {
    case 27: return VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;  // OpTypeSampledImage
    case 26: return VK_DESCRIPTOR_TYPE_SAMPLER;                 // OpTypeSampler
    case 5341: return VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
    case 25:                                                    // OpTypeImage: sampled type, Dim, Depth, Arrayed, MS, Sampled
    {
        if (o.size() < 6u)
            return VK_DESCRIPTOR_TYPE_MAX_ENUM;
        const uint32_t dim = o[1];
        const bool storage = o[5] == 2u;                        // Sampled 2: read and written without a sampler
        if (dim == 6u)                                          // SubpassData
            return VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
        if (dim == 5u)                                          // Buffer
            return storage ? VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER : VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER;
        return storage ? VK_DESCRIPTOR_TYPE_STORAGE_IMAGE : VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
    }
    default:
        return VK_DESCRIPTOR_TYPE_MAX_ENUM;
    }
}
//@@ end

//@@ step 14
Result<ReflectionResult> ReflectSpirv(std::span<const uint32_t> spirv)
{
    FRG_TRY(const std::vector<SpirvInstruction> instructions, SplitSpirv(spirv));
    const SpirvFacts facts = GatherSpirvFacts(instructions);

    ReflectionResult result;
    result.stage = facts.stage;
    result.entryPointName = facts.entryPointName;
    result.localSizeX = facts.localSize[0];
    result.localSizeY = facts.localSize[1];
    result.localSizeZ = facts.localSize[2];

    const auto typeOf = [&](uint32_t id) -> const SpirvType* {
        const auto found = facts.types.find(id);
        return found != facts.types.end() ? &found->second : nullptr;
    };
    const auto nameOf = [&](uint32_t id) {
        const auto found = facts.names.find(id);
        return found != facts.names.end() ? found->second : std::string();
    };

    for (const SpirvVariable& variable : facts.variables)
    {
        // A variable's type is a pointer: OpTypePointer's operands are its storage class, then the type it points to.
        const SpirvType* pointer = typeOf(variable.pointerType);
        const uint32_t type = pointer && pointer->opcode == 32u && pointer->operands.size() >= 2u ? pointer->operands[1] : 0u;

        if (variable.storageClass == 9u)                        // PushConstant
        {
            result.pushConstantSize = std::max(result.pushConstantSize, SpirvSizeOf(facts, type));
            continue;
        }
        if (variable.storageClass == 1u || variable.storageClass == 3u)   // Input, Output
        {
            if (HasDecoration(facts, variable.id, 11u) || !HasDecoration(facts, variable.id, 30u))
                continue;                                       // a BuiltIn, or no Location: gl_Position and its block
            const SpirvType* t = typeOf(type);
            const uint32_t components = t && t->opcode == 23u && t->operands.size() >= 2u ? t->operands[1] : 1u;
            ReflectedIoVariable io{Decoration(facts, variable.id, 30u), components, nameOf(variable.id)};
            (variable.storageClass == 1u ? result.inputs : result.outputs).push_back(io);
            continue;
        }
        if (variable.storageClass != 0u && variable.storageClass != 2u && variable.storageClass != 12u)
            continue;                                           // not a resource
        if (!HasDecoration(facts, variable.id, 33u))
            continue;                                           // no Binding: not a descriptor

        ReflectedBinding binding;
        binding.set = Decoration(facts, variable.id, 34u);      // DescriptorSet, 0 without one
        binding.binding = Decoration(facts, variable.id, 33u);
        binding.name = nameOf(variable.id);
        uint32_t inner = type;
        if (const SpirvType* t = typeOf(type); t && t->opcode == 28u && t->operands.size() >= 2u)
        {
            const auto length = facts.constants.find(t->operands[1]);       // an array: its length
            binding.count = length != facts.constants.end() ? length->second : 1u;
            inner = t->operands[0];
        }
        else if (t && t->opcode == 29u && !t->operands.empty())
        {
            binding.count = 0u;                                 // a runtime array: unbounded
            inner = t->operands[0];
        }
        binding.type = SpirvDescriptorType(facts, variable.storageClass, inner);
        result.bindings.push_back(binding);
    }

    // The module's order is the compiler's; sorted, two runs over one module always agree, and so do two compilers.
    std::sort(result.bindings.begin(), result.bindings.end(), [](const ReflectedBinding& a, const ReflectedBinding& b) {
        return std::tie(a.set, a.binding) < std::tie(b.set, b.binding);
    });
    const auto byLocation = [](const ReflectedIoVariable& a, const ReflectedIoVariable& b) { return a.location < b.location; };
    std::sort(result.inputs.begin(), result.inputs.end(), byLocation);
    std::sort(result.outputs.begin(), result.outputs.end(), byLocation);
    return result;
}
//@@ end

//@@ step 15
std::vector<std::string> ValidateStageInterface(const ReflectionResult& producer, const ReflectionResult& consumer)
{
    std::vector<std::string> problems;
    for (const ReflectedIoVariable& input : consumer.inputs)
    {
        const auto output = std::find_if(producer.outputs.begin(), producer.outputs.end(),
                                         [&](const ReflectedIoVariable& o) { return o.location == input.location; });
        if (output == producer.outputs.end())
            problems.push_back("location " + std::to_string(input.location) + ": an input with no output writing it");
        else if (output->componentCount != input.componentCount)
            problems.push_back("location " + std::to_string(input.location) + ": the output is "
                               + std::to_string(output->componentCount) + " wide, the input "
                               + std::to_string(input.componentCount));
    }
    return problems;                                            // an output nobody reads is legal: not reported
}
//@@ end
} // namespace FRG::Shaders
