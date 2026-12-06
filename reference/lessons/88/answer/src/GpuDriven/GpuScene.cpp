#include "Pch.hpp"   // the standard library, for this module (frg/src/GpuDriven/Pch.hpp)
#include <GpuDriven/GpuScene.hpp>



namespace FRG::GpuDriven
{

//@@ step 7
namespace
{
// A member's size and alignment: the same under std430 and std140 for these types.
void SizeAndAlignment(GlslType type, uint32_t& size, uint32_t& alignment)
{
    switch (type)
    {
    case GlslType::Float: case GlslType::Int: case GlslType::Uint: size = 4u; alignment = 4u; return;
    case GlslType::Vec2: size = 8u; alignment = 8u; return;
    case GlslType::Vec3: size = 12u; alignment = 16u; return;   // 12 bytes, aligned as a vec4
    case GlslType::Vec4: size = 16u; alignment = 16u; return;
    case GlslType::Mat4: size = 64u; alignment = 16u; return;   // four vec4 columns
    }
    size = 4u;
    alignment = 4u;
}

uint32_t RoundUp(uint32_t value, uint32_t alignment)
{
    return (value + alignment - 1u) / alignment * alignment;
}
} // namespace

StructLayout LayoutStruct(const std::vector<GlslType>& members, BlockRules rules)
{
    StructLayout layout;
    layout.alignment = rules == BlockRules::Std140 ? 16u : 4u;   // std140 rounds a struct up to a vec4's alignment
    uint32_t offset = 0u;
    for (const GlslType type : members)
    {
        uint32_t size = 0u, alignment = 0u;
        SizeAndAlignment(type, size, alignment);
        offset = RoundUp(offset, alignment);
        layout.members.push_back({offset, size, alignment});
        offset += size;
        if (alignment > layout.alignment) layout.alignment = alignment;
    }
    layout.size = RoundUp(offset, layout.alignment);   // the stride of an array of the struct
    return layout;
}
//@@ end

//@@ step 8
uint64_t RecordsInBuffer(uint64_t bufferBytes, const StructLayout& layout) noexcept
{
    return layout.size == 0u ? 0u : bufferBytes / ArrayStride(layout);   // whole records only
}
//@@ end

//@@ step 9
std::vector<std::string> CompareLayout(const StructLayout& glsl, const std::vector<uint32_t>& cppOffsets, uint32_t cppSize)
{
    std::vector<std::string> problems;
    if (cppOffsets.size() != glsl.members.size())
        problems.push_back("C++ has " + std::to_string(cppOffsets.size()) + " members, the shader " +
                           std::to_string(glsl.members.size()));
    for (size_t k = 0; k < cppOffsets.size() && k < glsl.members.size(); ++k)
        if (cppOffsets[k] != glsl.members[k].offset)
            problems.push_back("member " + std::to_string(k) + ": C++ puts it at " + std::to_string(cppOffsets[k]) +
                               ", the shader at " + std::to_string(glsl.members[k].offset));
    if (cppSize != glsl.size)
    {
        const uint32_t off = cppSize > glsl.size ? cppSize - glsl.size : glsl.size - cppSize;
        // Element 0 is read right only when nothing above was reported: a member C++ puts elsewhere is wrong there too.
        const std::string first = problems.empty() ? "element 0 is read right, " : "";
        problems.push_back("C++ steps by " + std::to_string(cppSize) + " bytes, the shader by " + std::to_string(glsl.size) +
                           ": " + first + "element 1 from " + std::to_string(off) +
                           " bytes off, and each later one " + std::to_string(off) + " bytes further");
    }
    return problems;
}
//@@ end

} // namespace FRG::GpuDriven
