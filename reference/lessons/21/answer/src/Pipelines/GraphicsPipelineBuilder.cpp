#include "Pch.hpp"   // the standard library, for this module (frg/src/Pipelines/Pch.hpp)
#include <Pipelines/GraphicsPipelineBuilder.hpp>

#include <Devices/Device.hpp>
#include <Devices/FeatureChain.hpp>
#include <Shaders/PipelineVariants.hpp>
#include <Shaders/SpirvReflection.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Shaders;

namespace FRG::Pipelines
{
//@@ step 12
VkPipelineColorBlendAttachmentState BlendStateFor(BlendMode mode) noexcept
{
    VkPipelineColorBlendAttachmentState blend{};
    blend.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT |
                           VK_COLOR_COMPONENT_A_BIT;            // every mode writes all four channels
    blend.colorBlendOp = VK_BLEND_OP_ADD;
    blend.alphaBlendOp = VK_BLEND_OP_ADD;
    switch (mode)
    {
    case BlendMode::Opaque:                                     // blending off: the shader's colour replaces what was there
        blend.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
        blend.dstColorBlendFactor = VK_BLEND_FACTOR_ZERO;
        blend.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        blend.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
        break;
    case BlendMode::AlphaBlend:                                 // source x alpha + destination x (1 - alpha)
        blend.blendEnable = VK_TRUE;
        blend.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        blend.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        blend.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        blend.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        break;
    case BlendMode::Additive:                                   // source + destination
        blend.blendEnable = VK_TRUE;
        blend.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
        blend.dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
        blend.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        blend.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        break;
    case BlendMode::PremultipliedAlpha:                         // source + destination x (1 - alpha)
        blend.blendEnable = VK_TRUE;
        blend.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
        blend.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        blend.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        blend.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        break;
    }
    return blend;
}

GraphicsPipelineDesc::GraphicsPipelineDesc()
{
    rasterization.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterization.polygonMode = VK_POLYGON_MODE_FILL;
    rasterization.cullMode = VK_CULL_MODE_BACK_BIT;
    rasterization.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterization.lineWidth = 1.0f;                             // 0 is invalid: 1 is the width every device has

    multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    multisample.minSampleShading = 1.0f;

    depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencil.depthWriteEnable = VK_TRUE;                    // ready for the day the test is turned on
    depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;
    depthStencil.maxDepthBounds = 1.0f;
    for (VkStencilOpState* face : {&depthStencil.front, &depthStencil.back})
    {
        face->compareMask = 0xFFu;
        face->writeMask = 0xFFu;
        face->compareOp = VK_COMPARE_OP_ALWAYS;
    }
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::Reset()
{
    desc_ = GraphicsPipelineDesc{};                             // a fresh description: every container and every field
    return *this;
}
//@@ end

//@@ step 13
void AssembleGraphicsPipeline(const GraphicsPipelineDesc& desc, std::span<const VkShaderModule> modules,
                              VkPipelineLayout layout, GraphicsPipelineAssembly& out)
{
    // The stages. The specializations are sized first and never grow after: the stages point into them.
    out.stages.clear();
    out.specializations.assign(desc.stages.size(), VkSpecializationInfo{});
    for (size_t i = 0; i < desc.stages.size(); ++i)
    {
        const ShaderStageDesc& from = desc.stages[i];
        VkPipelineShaderStageCreateInfo stage{};
        stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stage.flags = from.flags;
        stage.stage = ToVulkan(from.stage);
        stage.module = i < modules.size() ? modules[i] : VK_NULL_HANDLE;
        stage.pName = from.entryPoint.c_str();                  // points into desc
        if (from.specialization != nullptr)
        {
            out.specializations[i] = from.specialization->Info();
            stage.pSpecializationInfo = &out.specializations[i];
        }
        out.stages.push_back(stage);
    }

    out.vertexInput = {};
    out.vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    out.vertexInput.vertexBindingDescriptionCount = static_cast<uint32_t>(desc.vertexBindings.size());
    out.vertexInput.pVertexBindingDescriptions = desc.vertexBindings.data();
    out.vertexInput.vertexAttributeDescriptionCount = static_cast<uint32_t>(desc.vertexAttributes.size());
    out.vertexInput.pVertexAttributeDescriptions = desc.vertexAttributes.data();

    out.inputAssembly = {};
    out.inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    out.inputAssembly.topology = desc.topology;
    out.inputAssembly.primitiveRestartEnable = desc.primitiveRestart ? VK_TRUE : VK_FALSE;

    out.tessellation = {};
    out.tessellation.sType = VK_STRUCTURE_TYPE_PIPELINE_TESSELLATION_STATE_CREATE_INFO;
    out.tessellation.patchControlPoints = desc.patchControlPoints;

    out.viewport = {};                                          // only the counts: the rectangles are dynamic state
    out.viewport.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    out.viewport.viewportCount = desc.viewportCount;
    out.viewport.scissorCount = desc.viewportCount;

    out.rasterization = desc.rasterization;                     // Vulkan's own structures, copied whole, pNext and all
    out.multisample = desc.multisample;
    out.multisample.pSampleMask = &desc.sampleMask;             // points into desc
    out.depthStencil = desc.depthStencil;

    out.blendAttachments.clear();
    out.colorFormats.clear();
    for (const ColorAttachmentDesc& attachment : desc.colorAttachments)
    {
        out.blendAttachments.push_back(attachment.blend);
        out.colorFormats.push_back(attachment.format);
    }
    out.colorBlend = {};
    out.colorBlend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    out.colorBlend.logicOpEnable = desc.logicOpEnable ? VK_TRUE : VK_FALSE;
    out.colorBlend.logicOp = desc.logicOp;
    out.colorBlend.attachmentCount = static_cast<uint32_t>(out.blendAttachments.size());
    out.colorBlend.pAttachments = out.blendAttachments.data();
    for (int i = 0; i < 4; ++i)
        out.colorBlend.blendConstants[i] = desc.blendConstants[i];

    out.dynamic = {};
    out.dynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    out.dynamic.dynamicStateCount = static_cast<uint32_t>(desc.dynamicStates.size());
    out.dynamic.pDynamicStates = desc.dynamicStates.data();

    // Dynamic rendering: the attachments' formats, so the pipeline matches the images it draws into.
    out.rendering = {};
    out.rendering.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
    out.rendering.pNext = LinkExtensionStructs(desc.extensionStructs);   // your structures after it
    out.rendering.viewMask = desc.viewMask;
    out.rendering.colorAttachmentCount = static_cast<uint32_t>(out.colorFormats.size());
    out.rendering.pColorAttachmentFormats = out.colorFormats.data();
    out.rendering.depthAttachmentFormat = desc.depthFormat;
    out.rendering.stencilAttachmentFormat = desc.stencilFormat;

    out.info = {};
    out.info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    out.info.pNext = &out.rendering;
    out.info.flags = desc.flags;
    if (desc.basePipeline != VK_NULL_HANDLE)
        out.info.flags |= VK_PIPELINE_CREATE_DERIVATIVE_BIT;    // a base pipeline is only read with this flag
    out.info.stageCount = static_cast<uint32_t>(out.stages.size());
    out.info.pStages = out.stages.data();
    out.info.pVertexInputState = &out.vertexInput;
    out.info.pInputAssemblyState = &out.inputAssembly;
    out.info.pTessellationState = desc.patchControlPoints != 0u ? &out.tessellation : nullptr;
    out.info.pViewportState = &out.viewport;
    out.info.pRasterizationState = &out.rasterization;
    out.info.pMultisampleState = &out.multisample;
    out.info.pDepthStencilState = &out.depthStencil;
    out.info.pColorBlendState = &out.colorBlend;
    out.info.pDynamicState = desc.dynamicStates.empty() ? nullptr : &out.dynamic;
    out.info.layout = layout;
    out.info.basePipelineHandle = desc.basePipeline;
    out.info.basePipelineIndex = -1;                            // the base is a handle, not an index into this call
}
//@@ end

//@@ step 14
ShaderStageDesc* GraphicsPipelineBuilder::LastStage(std::string_view what)
{
    FRG_ASSERT(!desc_.stages.empty(), std::string(what) + " called before any shader was added");
    return desc_.stages.empty() ? nullptr : &desc_.stages.back();
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddStage(ShaderStageDesc stage)
{
    for (const ShaderStageDesc& existing : desc_.stages)
    {
        if (existing.stage == stage.stage)
        {
            FRG_ASSERT(existing.stage != stage.stage,
                       "a " + std::string(NameOf(stage.stage)) + " shader was added twice");
            return *this;
        }
    }
    desc_.stages.push_back(std::move(stage));
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddShader(const std::filesystem::path& file)
{
    const std::optional<ShaderStage> stage = StageFromExtension(file);
    FRG_ASSERT(stage.has_value(), file.generic_string() + ": the extension names no shader stage: give the stage");
    return stage ? AddShader(file, *stage) : *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddShader(const std::filesystem::path& file, ShaderStage stage,
                                                            std::vector<ShaderDefine> defines)
{
    ShaderStageDesc s;
    s.stage = stage;
    s.file = file;                                              // only a path: loaded, or compiled, when Build runs
    s.defines = std::move(defines);
    return AddStage(std::move(s));
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddShader(const ShaderCode& code)
{
    return AddShader(std::span<const uint32_t>(code.spirv), code.stage);
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddShader(std::span<const uint32_t> spirv, ShaderStage stage)
{
    ShaderStageDesc s;
    s.stage = stage;
    s.spirv.assign(spirv.begin(), spirv.end());                 // a copy: the caller's words may not outlive the builder
    return AddStage(std::move(s));
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddShader(const ShaderModule& module)
{
    return AddShader(module.Handle(), module.Stage());
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddShader(VkShaderModule module, ShaderStage stage)
{
    ShaderStageDesc s;
    s.stage = stage;
    s.module = module;                                          // yours: used as it is, never destroyed here
    return AddStage(std::move(s));
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetEntryPoint(std::string name)
{
    if (ShaderStageDesc* last = LastStage("SetEntryPoint"))
        last->entryPoint = std::move(name);
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetSpecialization(ShaderStage stage, const Specialization& specialization)
{
    for (auto it = desc_.stages.rbegin(); it != desc_.stages.rend(); ++it)
    {
        if (it->stage == stage)
        {
            it->specialization = &specialization;               // yours: it must outlive Build
            return *this;
        }
    }
    FRG_ASSERT(false, "SetSpecialization for a " + std::string(NameOf(stage)) + " stage the pipeline does not have");
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetPatchControlPoints(uint32_t points)
{
    desc_.patchControlPoints = points;
    return *this;
}
//@@ end

//@@ step 15
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddColorAttachment(VkFormat format, BlendMode blend)
{
    return AddColorAttachment(format, BlendStateFor(blend));
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddColorAttachment(VkFormat format,
                                                                     const VkPipelineColorBlendAttachmentState& blend)
{
    desc_.colorAttachments.push_back(ColorAttachmentDesc{format, blend});
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetColorFormat(VkFormat format)
{
    desc_.colorAttachments.assign(1u, ColorAttachmentDesc{format, BlendStateFor(BlendMode::Opaque)});
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetColorWriteMask(uint32_t attachment, VkColorComponentFlags mask)
{
    FRG_ASSERT(attachment < desc_.colorAttachments.size(),
               "SetColorWriteMask for attachment " + std::to_string(attachment) + ", which was not added");
    if (attachment < desc_.colorAttachments.size())
        desc_.colorAttachments[attachment].blend.colorWriteMask = mask;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetBlendEquation(uint32_t attachment, VkBlendFactor srcColor,
                                                                   VkBlendFactor dstColor, VkBlendOp colorOp,
                                                                   VkBlendFactor srcAlpha, VkBlendFactor dstAlpha,
                                                                   VkBlendOp alphaOp)
{
    FRG_ASSERT(attachment < desc_.colorAttachments.size(),
               "SetBlendEquation for attachment " + std::to_string(attachment) + ", which was not added");
    if (attachment >= desc_.colorAttachments.size())
        return *this;
    VkPipelineColorBlendAttachmentState& blend = desc_.colorAttachments[attachment].blend;
    blend.blendEnable = VK_TRUE;                                // an equation is only used with blending on
    blend.srcColorBlendFactor = srcColor;
    blend.dstColorBlendFactor = dstColor;
    blend.colorBlendOp = colorOp;
    blend.srcAlphaBlendFactor = srcAlpha;
    blend.dstAlphaBlendFactor = dstAlpha;
    blend.alphaBlendOp = alphaOp;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetLogicOp(bool enabled, VkLogicOp op)
{
    desc_.logicOpEnable = enabled;
    desc_.logicOp = op;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetBlendConstants(float r, float g, float b, float a)
{
    desc_.blendConstants[0] = r;
    desc_.blendConstants[1] = g;
    desc_.blendConstants[2] = b;
    desc_.blendConstants[3] = a;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetViewMask(uint32_t mask)
{
    desc_.viewMask = mask;
    return *this;
}
//@@ end

//@@ step 16
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddVertexBinding(uint32_t binding, uint32_t stride,
                                                                   VkVertexInputRate rate)
{
    VkVertexInputBindingDescription description{};
    description.binding = binding;
    description.stride = stride;
    description.inputRate = rate;
    desc_.vertexBindings.push_back(description);
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddVertexAttribute(uint32_t location, uint32_t binding, VkFormat format,
                                                                     uint32_t offset)
{
    VkVertexInputAttributeDescription attribute{};
    attribute.location = location;
    attribute.binding = binding;
    attribute.format = format;
    attribute.offset = offset;
    desc_.vertexAttributes.push_back(attribute);
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddVertexLayoutFromReflection(const ReflectionResult& reflection,
                                                                                uint32_t binding, uint32_t stride)
{
    // A float input of n components is n floats: the format with n 32-bit channels.
    static const VkFormat kFloats[5] = {VK_FORMAT_UNDEFINED, VK_FORMAT_R32_SFLOAT, VK_FORMAT_R32G32_SFLOAT,
                                        VK_FORMAT_R32G32B32_SFLOAT, VK_FORMAT_R32G32B32A32_SFLOAT};
    AddVertexBinding(binding, stride);
    uint32_t offset = 0u;
    for (const ReflectedIoVariable& input : reflection.inputs)  // ReflectSpirv keeps them in location order
    {
        const uint32_t components = std::min(std::max(input.componentCount, 1u), 4u);
        AddVertexAttribute(input.location, binding, kFloats[components], offset);
        offset += 4u * components;                              // the next input starts right after this one
    }
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetTopology(VkPrimitiveTopology topology)
{
    desc_.topology = topology;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetPrimitiveRestart(bool enabled)
{
    desc_.primitiveRestart = enabled;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetViewportCount(uint32_t count)
{
    desc_.viewportCount = count;
    return *this;
}
//@@ end

//@@ step 17
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetPolygonMode(PolygonMode mode)
{
    desc_.rasterization.polygonMode = mode == PolygonMode::Line  ? VK_POLYGON_MODE_LINE
                                    : mode == PolygonMode::Point ? VK_POLYGON_MODE_POINT
                                                                 : VK_POLYGON_MODE_FILL;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetCullMode(CullMode mode)
{
    switch (mode)
    {
    case CullMode::None:         desc_.rasterization.cullMode = VK_CULL_MODE_NONE; break;
    case CullMode::Front:        desc_.rasterization.cullMode = VK_CULL_MODE_FRONT_BIT; break;
    case CullMode::Back:         desc_.rasterization.cullMode = VK_CULL_MODE_BACK_BIT; break;
    case CullMode::FrontAndBack: desc_.rasterization.cullMode = VK_CULL_MODE_FRONT_AND_BACK; break;
    }
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetFrontFace(FrontFace face)
{
    desc_.rasterization.frontFace =
        face == FrontFace::Clockwise ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetLineWidth(float width)
{
    desc_.rasterization.lineWidth = width;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetDepthBias(bool enabled)
{
    desc_.rasterization.depthBiasEnable = enabled ? VK_TRUE : VK_FALSE;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetDepthBias(float constantFactor, float slopeFactor, float clamp)
{
    desc_.rasterization.depthBiasEnable = VK_TRUE;              // giving the factors turns it on
    desc_.rasterization.depthBiasConstantFactor = constantFactor;
    desc_.rasterization.depthBiasSlopeFactor = slopeFactor;
    desc_.rasterization.depthBiasClamp = clamp;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetDepthClamp(bool enabled)
{
    desc_.rasterization.depthClampEnable = enabled ? VK_TRUE : VK_FALSE;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetRasterizerDiscard(bool enabled)
{
    desc_.rasterization.rasterizerDiscardEnable = enabled ? VK_TRUE : VK_FALSE;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetRasterizationState(const VkPipelineRasterizationStateCreateInfo& state)
{
    desc_.rasterization = state;                                // whole: its pNext too
    return *this;
}
//@@ end

//@@ step 18
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetSampleCount(VkSampleCountFlagBits samples)
{
    desc_.multisample.rasterizationSamples = samples;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetSampleShading(bool enabled, float minSampleShading)
{
    desc_.multisample.sampleShadingEnable = enabled ? VK_TRUE : VK_FALSE;
    desc_.multisample.minSampleShading = minSampleShading;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetSampleMask(uint32_t mask)
{
    desc_.sampleMask = mask;                                    // the assembly points at it
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetAlphaToCoverage(bool enabled)
{
    desc_.multisample.alphaToCoverageEnable = enabled ? VK_TRUE : VK_FALSE;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetAlphaToOne(bool enabled)
{
    desc_.multisample.alphaToOneEnable = enabled ? VK_TRUE : VK_FALSE;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetMultisampleState(const VkPipelineMultisampleStateCreateInfo& state)
{
    desc_.multisample = state;
    return *this;
}
//@@ end

//@@ step 19
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetDepthTest(bool enabled, VkCompareOp compare)
{
    desc_.depthStencil.depthTestEnable = enabled ? VK_TRUE : VK_FALSE;
    desc_.depthStencil.depthCompareOp = compare;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetDepthWrite(bool enabled)
{
    desc_.depthStencil.depthWriteEnable = enabled ? VK_TRUE : VK_FALSE;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetDepthFormat(VkFormat format)
{
    desc_.depthFormat = format;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetDepthBoundsTest(bool enabled, float min, float max)
{
    desc_.depthStencil.depthBoundsTestEnable = enabled ? VK_TRUE : VK_FALSE;
    desc_.depthStencil.minDepthBounds = min;
    desc_.depthStencil.maxDepthBounds = max;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetStencilTest(bool enabled)
{
    desc_.depthStencil.stencilTestEnable = enabled ? VK_TRUE : VK_FALSE;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetStencilOps(const VkStencilOpState& front, const VkStencilOpState& back)
{
    // The masks and the reference are SetStencilMasks's: each face keeps the ones it had.
    const auto keepMasks = [](VkStencilOpState ops, const VkStencilOpState& was)
    {
        ops.compareMask = was.compareMask;
        ops.writeMask = was.writeMask;
        ops.reference = was.reference;
        return ops;
    };
    desc_.depthStencil.front = keepMasks(front, desc_.depthStencil.front);
    desc_.depthStencil.back = keepMasks(back, desc_.depthStencil.back);
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetStencilMasks(uint32_t compareMask, uint32_t writeMask,
                                                                  uint32_t reference)
{
    for (VkStencilOpState* face : {&desc_.depthStencil.front, &desc_.depthStencil.back})
    {
        face->compareMask = compareMask;
        face->writeMask = writeMask;
        face->reference = reference;
    }
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetStencilFormat(VkFormat format)
{
    desc_.stencilFormat = format;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetDepthStencilState(const VkPipelineDepthStencilStateCreateInfo& state)
{
    desc_.depthStencil = state;
    return *this;
}
//@@ end

//@@ step 20
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddPushConstantRange(VkShaderStageFlags stages, uint32_t offset,
                                                                       uint32_t size)
{
    desc_.pushConstants.push_back(VkPushConstantRange{stages, offset, size});
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddLayoutFromReflection(const ReflectionResult& reflection)
{
    if (reflection.pushConstantSize == 0u)
        return *this;                                           // no push block in this stage
    const VkShaderStageFlags stage = ToVulkan(reflection.stage);
    // One push block declared alike in two stages is one range for both: Vulkan refuses two ranges for one stage.
    for (VkPushConstantRange& range : desc_.pushConstants)
    {
        if (range.offset == 0u && range.size == reflection.pushConstantSize)
        {
            range.stageFlags |= stage;
            return *this;
        }
    }
    return AddPushConstantRange(stage, 0u, reflection.pushConstantSize);
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetLayout(VkPipelineLayout layout)
{
    desc_.layout = layout;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddDynamicState(VkDynamicState state)
{
    // Once each: Vulkan refuses a state listed twice, and viewport and scissor are there already.
    if (std::find(desc_.dynamicStates.begin(), desc_.dynamicStates.end(), state) == desc_.dynamicStates.end())
        desc_.dynamicStates.push_back(state);
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddFlags(VkPipelineCreateFlags flags)
{
    desc_.flags |= flags;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddExtensionStruct(void* structure)
{
    AppendExtensionStruct(desc_.extensionStructs, structure);
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetBasePipeline(VkPipeline base)
{
    desc_.basePipeline = base;
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetDebugName(std::string name)
{
    desc_.debugName = std::move(name);
    return *this;
}
//@@ end

//@@ step 21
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

//@@ step 22
namespace
{
const char* CompareName(VkCompareOp op) noexcept
{
    switch (op)
    {
    case VK_COMPARE_OP_NEVER:            return "NEVER";
    case VK_COMPARE_OP_LESS:             return "LESS";
    case VK_COMPARE_OP_EQUAL:            return "EQUAL";
    case VK_COMPARE_OP_LESS_OR_EQUAL:    return "LESS_OR_EQUAL";
    case VK_COMPARE_OP_GREATER:          return "GREATER";
    case VK_COMPARE_OP_NOT_EQUAL:        return "NOT_EQUAL";
    case VK_COMPARE_OP_GREATER_OR_EQUAL: return "GREATER_OR_EQUAL";
    default:                             return "ALWAYS";
    }
}

std::string Count(size_t n, const char* one, const char* many)
{
    return std::to_string(n) + " " + (n == 1u ? one : many);
}

// One value into the running hash: the boost::hash_combine step, widened to 64 bits.
void Mix(uint64_t& hash, uint64_t value) noexcept
{
    hash ^= value + 0x9E3779B97F4A7C15ull + (hash << 6) + (hash >> 2);
}

// A float by its bits: 0.5f and 0.5f are the same bits, and a float's bits are a fine number to mix.
uint64_t Bits(float value) noexcept
{
    return std::bit_cast<uint32_t>(value);
}

// FNV-1a over bytes that are all data, with no padding: a path, an entry point, SPIR-V words.
uint64_t BytesHash(const void* data, size_t size) noexcept
{
    uint64_t hash = 0xCBF29CE484222325ull;
    const auto* bytes = static_cast<const unsigned char*>(data);
    for (size_t i = 0; i < size; ++i)
    {
        hash ^= bytes[i];
        hash *= 0x100000001B3ull;
    }
    return hash;
}

uint64_t HandleBits(const void* handle) noexcept
{
    return static_cast<uint64_t>(reinterpret_cast<uintptr_t>(handle));
}
} // namespace

std::string DescribePipeline(const GraphicsPipelineDesc& desc)
{
    std::string text = Count(desc.stages.size(), "stage", "stages") + ", " +
                       Count(desc.colorAttachments.size(), "colour attachment", "colour attachments");
    if (desc.depthStencil.depthTestEnable)
        text += ", depth test " + std::string(CompareName(desc.depthStencil.depthCompareOp));
    if (desc.depthStencil.stencilTestEnable)
        text += ", stencil test";
    if (desc.multisample.rasterizationSamples > VK_SAMPLE_COUNT_1_BIT)
        text += ", " + std::to_string(int(desc.multisample.rasterizationSamples)) + "x multisampled";
    return text;
}

uint64_t GraphicsPipelineBuilder::Hash() const noexcept
{
    const GraphicsPipelineDesc& d = desc_;
    uint64_t h = 0xCBF29CE484222325ull;

    // The stages in stage order: the order they were added in is not part of the pipeline.
    std::vector<const ShaderStageDesc*> stages;
    for (const ShaderStageDesc& s : d.stages)
        stages.push_back(&s);
    std::sort(stages.begin(), stages.end(),
              [](const ShaderStageDesc* a, const ShaderStageDesc* b) { return a->stage < b->stage; });
    for (const ShaderStageDesc* s : stages)
    {
        const std::string file = s->file.generic_string();
        Mix(h, uint64_t(s->stage));
        Mix(h, BytesHash(file.data(), file.size()));
        Mix(h, BytesHash(s->spirv.data(), s->spirv.size() * 4u));
        Mix(h, HandleBits(s->module));
        Mix(h, BytesHash(s->entryPoint.data(), s->entryPoint.size()));
        Mix(h, uint64_t(s->flags));
        for (const ShaderDefine& define : s->defines)
        {
            Mix(h, BytesHash(define.name.data(), define.name.size()));
            Mix(h, BytesHash(define.value.data(), define.value.size()));
        }
        Mix(h, s->specialization != nullptr);                  // the constants are part of the pipeline: Lesson 99's variants
        if (s->specialization != nullptr)
        {
            for (const VkSpecializationMapEntry& e : s->specialization->entries)
            {
                Mix(h, e.constantID);
                Mix(h, e.offset);
                Mix(h, e.size);
            }
            Mix(h, BytesHash(s->specialization->data.data(), s->specialization->data.size() * sizeof(VkBool32)));
        }
    }

    // Bindings, attributes and push ranges sorted first, then mixed field by field.
    std::vector<std::tuple<uint32_t, uint32_t, uint32_t>> bindings;
    for (const VkVertexInputBindingDescription& b : d.vertexBindings)
        bindings.emplace_back(b.binding, b.stride, uint32_t(b.inputRate));
    std::sort(bindings.begin(), bindings.end());
    for (const auto& [binding, stride, rate] : bindings)
    {
        Mix(h, binding);
        Mix(h, stride);
        Mix(h, rate);
    }
    std::vector<std::tuple<uint32_t, uint32_t, uint32_t, uint32_t>> attributes;
    for (const VkVertexInputAttributeDescription& a : d.vertexAttributes)
        attributes.emplace_back(a.location, a.binding, uint32_t(a.format), a.offset);
    std::sort(attributes.begin(), attributes.end());
    for (const auto& [location, binding, format, offset] : attributes)
    {
        Mix(h, location);
        Mix(h, binding);
        Mix(h, format);
        Mix(h, offset);
    }
    std::vector<std::tuple<uint32_t, uint32_t, uint32_t>> ranges;
    for (const VkPushConstantRange& p : d.pushConstants)
        ranges.emplace_back(p.stageFlags, p.offset, p.size);
    std::sort(ranges.begin(), ranges.end());
    for (const auto& [stageFlags, offset, size] : ranges)
    {
        Mix(h, stageFlags);
        Mix(h, offset);
        Mix(h, size);
    }

    // Every other field by name, never the structures' raw bytes: their padding is uninitialised.
    const VkPipelineRasterizationStateCreateInfo& r = d.rasterization;
    for (uint64_t v : {uint64_t(d.topology), uint64_t(d.primitiveRestart), uint64_t(d.patchControlPoints),
                       uint64_t(d.viewportCount), uint64_t(r.polygonMode), uint64_t(r.cullMode), uint64_t(r.frontFace),
                       uint64_t(r.depthClampEnable), uint64_t(r.rasterizerDiscardEnable), uint64_t(r.depthBiasEnable),
                       Bits(r.depthBiasConstantFactor), Bits(r.depthBiasSlopeFactor), Bits(r.depthBiasClamp),
                       Bits(r.lineWidth), uint64_t(r.flags)})
        Mix(h, v);
    const VkPipelineMultisampleStateCreateInfo& m = d.multisample;
    for (uint64_t v : {uint64_t(m.rasterizationSamples), uint64_t(m.sampleShadingEnable), Bits(m.minSampleShading),
                       uint64_t(m.alphaToCoverageEnable), uint64_t(m.alphaToOneEnable), uint64_t(d.sampleMask),
                       uint64_t(m.flags)})
        Mix(h, v);
    const VkPipelineDepthStencilStateCreateInfo& z = d.depthStencil;
    for (uint64_t v : {uint64_t(z.depthTestEnable), uint64_t(z.depthWriteEnable), uint64_t(z.depthCompareOp),
                       uint64_t(z.depthBoundsTestEnable), Bits(z.minDepthBounds), Bits(z.maxDepthBounds),
                       uint64_t(z.stencilTestEnable), uint64_t(z.flags)})   // the flags too: a depth-stencil bit changes the pipeline
        Mix(h, v);
    for (const VkStencilOpState* face : {&z.front, &z.back})
        for (uint64_t v : {uint64_t(face->failOp), uint64_t(face->passOp), uint64_t(face->depthFailOp),
                           uint64_t(face->compareOp), uint64_t(face->compareMask), uint64_t(face->writeMask),
                           uint64_t(face->reference)})
            Mix(h, v);
    for (const ColorAttachmentDesc& c : d.colorAttachments)    // in order: attachment 0 is not attachment 1
    {
        const VkPipelineColorBlendAttachmentState& b = c.blend;
        for (uint64_t v : {uint64_t(c.format), uint64_t(b.blendEnable), uint64_t(b.srcColorBlendFactor),
                           uint64_t(b.dstColorBlendFactor), uint64_t(b.colorBlendOp), uint64_t(b.srcAlphaBlendFactor),
                           uint64_t(b.dstAlphaBlendFactor), uint64_t(b.alphaBlendOp), uint64_t(b.colorWriteMask)})
            Mix(h, v);
    }
    for (uint64_t v : {uint64_t(d.logicOpEnable), uint64_t(d.logicOp), Bits(d.blendConstants[0]),
                       Bits(d.blendConstants[1]), Bits(d.blendConstants[2]), Bits(d.blendConstants[3]),
                       uint64_t(d.depthFormat), uint64_t(d.stencilFormat), uint64_t(d.viewMask), uint64_t(d.flags),
                       HandleBits(d.layout), HandleBits(d.basePipeline)})
        Mix(h, v);
    for (VkDescriptorSetLayout layout : d.setLayouts)          // in order: set 0 is not set 1
        Mix(h, HandleBits(layout));
    std::vector<uint64_t> dynamic;
    for (VkDynamicState s : d.dynamicStates)
        dynamic.push_back(uint64_t(s));
    std::sort(dynamic.begin(), dynamic.end());
    for (uint64_t v : dynamic)
        Mix(h, v);
    return h;
}
//@@ end

//@@ step 24
namespace
{
// A stage's code as a module: SPIR-V words as they are, a file through LoadShaderCode, which logs the load or the compile.
Result<ShaderModule> ModuleFor(const Device& device, const ShaderStageDesc& stage)
{
    if (!stage.spirv.empty())
        return ShaderModule::Create(device, stage.spirv, stage.stage);
    Result<ShaderCode> code = LoadShaderCode(stage.file, stage.stage, stage.defines);
    if (!code)
        return code.GetError();
    return ShaderModule::Create(device, *code);
}
} // namespace

Result<Pipeline> GraphicsPipelineBuilder::Build(const Device& device) const
{
    const auto start = std::chrono::steady_clock::now();
    const auto fail = [](Error e)
    {
        e.Context("Could not build the pipeline");
        LogError() << LogCategory() << e << End();
        return e;
    };

    if (const std::vector<std::string> problems = Validate(); !problems.empty())
    {
        std::string all;
        for (const std::string& problem : problems)
            all += "\n  " + problem;
        return fail(Error(ErrorCode::InvalidArgument, "the pipeline description is not valid:" + all));
    }

    // A module for each stage. The ones made here are destroyed when Build returns: the pipeline no longer needs them.
    std::vector<ShaderModule> made;
    std::vector<VkShaderModule> modules;
    for (const ShaderStageDesc& s : desc_.stages)
    {
        if (s.module != VK_NULL_HANDLE)                         // yours, used as it is
        {
            modules.push_back(s.module);
            continue;
        }
        Result<ShaderModule> module = ModuleFor(device, s);
        if (!module)
        {
            // Logged already, where it happened (LoadShaderCode, CompileGlsl or Create): the context only, not a second record.
            Error e = module.GetError();
            e.Context("Could not build the pipeline");
            return e;
        }
        modules.push_back(module->Handle());
        made.push_back(std::move(*module));
    }

    Pipeline pipeline;
    pipeline.bindPoint_ = VK_PIPELINE_BIND_POINT_GRAPHICS;
    VkPipelineLayout layout = desc_.layout;
    if (layout != VK_NULL_HANDLE)
    {
        // Yours: held without an owner, so the pipeline never destroys it.
        pipeline.layout_ = UniqueHandle<VkPipelineLayout, Pipeline::LayoutDeleter>(layout, Pipeline::LayoutDeleter{});
    }
    else
    {
        VkPipelineLayoutCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        info.setLayoutCount = static_cast<uint32_t>(desc_.setLayouts.size());
        info.pSetLayouts = desc_.setLayouts.data();
        info.pushConstantRangeCount = static_cast<uint32_t>(desc_.pushConstants.size());
        info.pPushConstantRanges = desc_.pushConstants.data();
        if (const VkResult r = vkCreatePipelineLayout(device.Handle(), &info, nullptr, &layout); r < 0)
            return fail(Error(ErrorCode::VulkanCallFailed, "vkCreatePipelineLayout", r));
        pipeline.layout_ = UniqueHandle<VkPipelineLayout, Pipeline::LayoutDeleter>(layout, Pipeline::LayoutDeleter{device.Handle()});
    }

    GraphicsPipelineAssembly assembly;                          // on the stack: it lives exactly as long as this call
    AssembleGraphicsPipeline(desc_, modules, layout, assembly);
    VkPipeline handle = VK_NULL_HANDLE;
    if (const VkResult r = vkCreateGraphicsPipelines(device.Handle(), desc_.cache, 1u, &assembly.info, nullptr, &handle); r < 0)
        return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateGraphicsPipelines", r));
    pipeline.pipeline_ = UniqueHandle<VkPipeline, Pipeline::PipelineDeleter>(handle, Pipeline::PipelineDeleter{device.Handle()});
    device.SetObjectName(VK_OBJECT_TYPE_PIPELINE, reinterpret_cast<uint64_t>(handle), desc_.debugName);

    char took[32];
    std::snprintf(took, sizeof took, " (%.1f ms)",
                  std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
    LogInfo() << LogCategory() << "Pipeline built: " << DescribePipeline(desc_) << took << End();
    return pipeline;
}
//@@ end

//@@ step 25
VkComputePipelineCreateInfo MakeComputePipelineCreateInfo(const ComputePipelineDesc& desc, VkShaderModule module,
                                                          VkPipelineLayout layout)
{
    VkComputePipelineCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
    info.pNext = LinkExtensionStructs(desc.extensionStructs);
    info.flags = desc.flags;
    info.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    info.stage.flags = desc.shader.flags;
    info.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;             // one stage, always compute
    info.stage.module = module;
    info.stage.pName = desc.shader.entryPoint.c_str();          // points into desc
    info.layout = layout;
    info.basePipelineIndex = -1;
    return info;
}

ComputePipelineBuilder& ComputePipelineBuilder::SetShader(const std::filesystem::path& file, std::vector<ShaderDefine> defines)
{
    desc_.shader = ShaderStageDesc{};                           // replaces the shader, whatever it came from
    desc_.shader.stage = ShaderStage::Compute;
    desc_.shader.file = file;
    desc_.shader.defines = std::move(defines);
    return *this;
}

ComputePipelineBuilder& ComputePipelineBuilder::SetEntryPoint(std::string name)
{
    desc_.shader.entryPoint = std::move(name);
    return *this;
}

ComputePipelineBuilder& ComputePipelineBuilder::AddPushConstantRange(VkShaderStageFlags stages, uint32_t offset, uint32_t size)
{
    desc_.pushConstants.push_back(VkPushConstantRange{stages, offset, size});
    return *this;
}

ComputePipelineBuilder& ComputePipelineBuilder::AddFlags(VkPipelineCreateFlags flags)
{
    desc_.flags |= flags;
    return *this;
}

ComputePipelineBuilder& ComputePipelineBuilder::AddExtensionStruct(void* structure)
{
    AppendExtensionStruct(desc_.extensionStructs, structure);
    return *this;
}
//@@ end
} // namespace FRG::Pipelines
