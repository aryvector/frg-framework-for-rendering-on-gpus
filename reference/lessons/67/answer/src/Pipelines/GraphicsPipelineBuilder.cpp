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
    if (desc.renderPass != VK_NULL_HANDLE)                // Lesson 67: a render pass says the formats ...
    {
        out.info.pNext = out.rendering.pNext;             // ... so no rendering structure: your structures follow directly
        out.info.renderPass = desc.renderPass;
        out.info.subpass = desc.subpass;
    }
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

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetRenderPass(VkRenderPass pass, uint32_t subpass)
{
    desc_.renderPass = pass;
    desc_.subpass = subpass;
    return *this;
}
//@@ end
} // namespace FRG::Pipelines
