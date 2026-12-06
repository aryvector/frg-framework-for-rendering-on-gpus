#include "Pch.hpp"   // the standard library, for this module (frg/src/Pipelines/Pch.hpp)
#include <Pipelines/GraphicsPipelineBuilder.hpp>

#include <Rasterizer/PrimitiveAssembly.hpp>

using namespace FRG::Shaders;
using namespace FRG::Rasterizer;

namespace FRG::Pipelines
{
//@@ before 13
std::vector<std::string> GraphicsPipelineBuilder::Validate() const
{
    std::vector<std::string> problems;                          // every problem, not the first: fix them all at once
    const auto has = [&](ShaderStage stage)
    {
        return std::any_of(desc_.stages.begin(), desc_.stages.end(),
                           [&](const ShaderStageDesc& s) { return s.stage == stage; });
    };

    // The stages.
    if (!has(ShaderStage::Vertex) && !has(ShaderStage::Mesh))
        problems.push_back("no vertex shader stage was set");
    if (!has(ShaderStage::Fragment) && !desc_.colorAttachments.empty())   // a depth-only pass needs none
        problems.push_back("no fragment shader stage was set");
    for (const ShaderStageDesc& s : desc_.stages)
    {
        const int sources = int(!s.file.empty()) + int(!s.spirv.empty()) + int(s.module != VK_NULL_HANDLE);
        if (sources != 1)
            problems.push_back("the " + std::string(NameOf(s.stage)) + " shader has " + std::to_string(sources) +
                               " sources: give exactly one");
    }
    const bool tessellation = has(ShaderStage::TessControl) || has(ShaderStage::TessEval);
    if (tessellation && desc_.patchControlPoints == 0u)
        problems.push_back("tessellation shaders without patch control points");
    if (!tessellation && desc_.patchControlPoints != 0u)
        problems.push_back("patch control points without tessellation shaders");
    if ((desc_.flags & VK_PIPELINE_CREATE_DERIVATIVE_BIT) != 0u && desc_.basePipeline == VK_NULL_HANDLE)
        problems.push_back("the DERIVATIVE flag was given with no base pipeline: SetBasePipeline adds the flag itself");

    // The attachments.
    if (desc_.colorAttachments.empty() && desc_.depthFormat == VK_FORMAT_UNDEFINED &&
        desc_.stencilFormat == VK_FORMAT_UNDEFINED)
        problems.push_back("no colour attachment was added, and no depth or stencil format was set: "
                           "the pipeline would write nothing");
    if (desc_.depthStencil.depthTestEnable && desc_.depthFormat == VK_FORMAT_UNDEFINED)
        problems.push_back("depth testing is on but no depth format was set");
    if (desc_.depthStencil.stencilTestEnable && desc_.stencilFormat == VK_FORMAT_UNDEFINED)
        problems.push_back("stencil testing is on but no stencil format was set");

    // The vertex input.
    for (const VkVertexInputAttributeDescription& a : desc_.vertexAttributes)
    {
        const bool added = std::any_of(desc_.vertexBindings.begin(), desc_.vertexBindings.end(),
                                       [&](const VkVertexInputBindingDescription& b) { return b.binding == a.binding; });
        if (!added)
            problems.push_back("vertex attribute at location " + std::to_string(a.location) + " refers to binding " +
                               std::to_string(a.binding) + ", which was not added");
    }
    for (size_t i = 0; i < desc_.vertexAttributes.size(); ++i)
        for (size_t j = i + 1; j < desc_.vertexAttributes.size(); ++j)
            if (desc_.vertexAttributes[i].location == desc_.vertexAttributes[j].location)
                problems.push_back("two vertex attributes share location " +
                                   std::to_string(desc_.vertexAttributes[i].location));

    // The layout.
    for (const VkPushConstantRange& range : desc_.pushConstants)
        if (uint64_t(range.offset) + range.size > 128u)         // in 64 bits: the sum of two 32-bit numbers cannot wrap
            problems.push_back("a push-constant range ends at byte " + std::to_string(uint64_t(range.offset) + range.size) +
                               ", beyond the 128 every device guarantees");
    if (desc_.layout != VK_NULL_HANDLE && (!desc_.setLayouts.empty() || !desc_.pushConstants.empty()))
        problems.push_back("SetLayout was given, so the descriptor set layouts and push-constant ranges added would be ignored");
    return problems;
}
//@@ end

//@@ step 13
std::vector<std::string> GraphicsPipelineBuilder::Validate() const
{
    std::vector<std::string> problems;                          // every problem, not the first: fix them all at once
    const auto has = [&](ShaderStage stage)
    {
        return std::any_of(desc_.stages.begin(), desc_.stages.end(),
                           [&](const ShaderStageDesc& s) { return s.stage == stage; });
    };

    // The stages.
    if (!has(ShaderStage::Vertex) && !has(ShaderStage::Mesh))
        problems.push_back("no vertex shader stage was set");
    if (!has(ShaderStage::Fragment) && !desc_.colorAttachments.empty())   // a depth-only pass needs none
        problems.push_back("no fragment shader stage was set");
    for (const ShaderStageDesc& s : desc_.stages)
    {
        const int sources = int(!s.file.empty()) + int(!s.spirv.empty()) + int(s.module != VK_NULL_HANDLE);
        if (sources != 1)
            problems.push_back("the " + std::string(NameOf(s.stage)) + " shader has " + std::to_string(sources) +
                               " sources: give exactly one");
    }
    const bool tessellation = has(ShaderStage::TessControl) || has(ShaderStage::TessEval);
    if (tessellation && desc_.patchControlPoints == 0u)
        problems.push_back("tessellation shaders without patch control points");
    if (!tessellation && desc_.patchControlPoints != 0u)
        problems.push_back("patch control points without tessellation shaders");
    if ((desc_.flags & VK_PIPELINE_CREATE_DERIVATIVE_BIT) != 0u && desc_.basePipeline == VK_NULL_HANDLE)
        problems.push_back("the DERIVATIVE flag was given with no base pipeline: SetBasePipeline adds the flag itself");

    // Primitive restart: free for strips and fans; for lists and patches Vulkan needs a feature the engine does not ask for.
    if (desc_.primitiveRestart && !RestartAllowedWithoutFeature(desc_.topology))
        problems.push_back("primitive restart with a list or patch topology needs a feature the engine does not enable: "
                           "draw a strip or a fan, or turn restart off");

    // The attachments.
    if (desc_.colorAttachments.empty() && desc_.depthFormat == VK_FORMAT_UNDEFINED &&
        desc_.stencilFormat == VK_FORMAT_UNDEFINED)
        problems.push_back("no colour attachment was added, and no depth or stencil format was set: "
                           "the pipeline would write nothing");
    if (desc_.depthStencil.depthTestEnable && desc_.depthFormat == VK_FORMAT_UNDEFINED)
        problems.push_back("depth testing is on but no depth format was set");
    if (desc_.depthStencil.stencilTestEnable && desc_.stencilFormat == VK_FORMAT_UNDEFINED)
        problems.push_back("stencil testing is on but no stencil format was set");

    // The vertex input.
    for (const VkVertexInputAttributeDescription& a : desc_.vertexAttributes)
    {
        const bool added = std::any_of(desc_.vertexBindings.begin(), desc_.vertexBindings.end(),
                                       [&](const VkVertexInputBindingDescription& b) { return b.binding == a.binding; });
        if (!added)
            problems.push_back("vertex attribute at location " + std::to_string(a.location) + " refers to binding " +
                               std::to_string(a.binding) + ", which was not added");
    }
    for (size_t i = 0; i < desc_.vertexAttributes.size(); ++i)
        for (size_t j = i + 1; j < desc_.vertexAttributes.size(); ++j)
            if (desc_.vertexAttributes[i].location == desc_.vertexAttributes[j].location)
                problems.push_back("two vertex attributes share location " +
                                   std::to_string(desc_.vertexAttributes[i].location));

    // The layout.
    for (const VkPushConstantRange& range : desc_.pushConstants)
        if (uint64_t(range.offset) + range.size > 128u)         // in 64 bits: the sum of two 32-bit numbers cannot wrap
            problems.push_back("a push-constant range ends at byte " + std::to_string(uint64_t(range.offset) + range.size) +
                               ", beyond the 128 every device guarantees");
    if (desc_.layout != VK_NULL_HANDLE && (!desc_.setLayouts.empty() || !desc_.pushConstants.empty()))
        problems.push_back("SetLayout was given, so the descriptor set layouts and push-constant ranges added would be ignored");
    return problems;
}
//@@ end
} // namespace FRG::Pipelines
