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
// Lesson 21's helper, as you wrote it there.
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

//@@ before 11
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
//@@ step 11
std::vector<std::string> MissingDeviceFeatures(const GraphicsPipelineDesc& desc, const DeviceFeatures& enabled)
{
    std::vector<std::string> missing;
    const VkPolygonMode mode = desc.rasterization.polygonMode;
    if ((mode == VK_POLYGON_MODE_LINE || mode == VK_POLYGON_MODE_POINT) && !enabled.fillModeNonSolid)
        missing.push_back(std::string("polygon mode ") + (mode == VK_POLYGON_MODE_LINE ? "LINE" : "POINT") +
                          " needs the fillModeNonSolid feature: DeviceBuilder::SetFillModeNonSolid(true)");
    // A width given as dynamic state is set at draw time, with vkCmdSetLineWidth: the pipeline's own is not used.
    const bool dynamicWidth = std::find(desc.dynamicStates.begin(), desc.dynamicStates.end(), VK_DYNAMIC_STATE_LINE_WIDTH) !=
                              desc.dynamicStates.end();
    if (desc.rasterization.lineWidth != 1.0f && !dynamicWidth && !enabled.wideLines)
    {
        char width[32];
        std::snprintf(width, sizeof width, "%g", static_cast<double>(desc.rasterization.lineWidth));
        missing.push_back(std::string("a line width of ") + width + " needs the wideLines feature: DeviceBuilder::SetWideLines(true)");
    }
    return missing;
}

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
    // What the device must have enabled to draw this (Lesson 23): refused here, the same way on every GPU.
    if (const std::vector<std::string> missing = MissingDeviceFeatures(desc_, device.EnabledFeatures()); !missing.empty())
    {
        std::string all;
        for (const std::string& m : missing)
            all += "\n  " + m;
        return fail(Error(ErrorCode::FeatureUnsupported, "the device lacks what the pipeline needs:" + all));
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
} // namespace FRG::Pipelines
