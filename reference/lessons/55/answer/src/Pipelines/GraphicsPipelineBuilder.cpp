#include "Pch.hpp"   // the standard library, for this module (frg/src/Pipelines/Pch.hpp)
#include <Pipelines/GraphicsPipelineBuilder.hpp>

#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Shaders/PipelineVariants.hpp>
#include <Shaders/ShaderModule.hpp>
#include <Shaders/SpirvReflection.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Shaders;
using namespace FRG::Descriptors;

namespace FRG::Pipelines
{
// Lesson 21's builders, and what Lessons 22 to 47 added to them, stay as you wrote them there: among them, in this same
// file, ModuleFor (Lesson 21, Step 24), shown here so that this file builds on its own.
namespace
{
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

//@@ step 12
// Each form starts the shader afresh, as Lesson 21's SetShader(file) does: one shader, whatever it came from.
ComputePipelineBuilder& ComputePipelineBuilder::SetShader(std::span<const uint32_t> spirv)
{
    desc_.shader = ShaderStageDesc{};
    desc_.shader.stage = ShaderStage::Compute;
    desc_.shader.spirv.assign(spirv.begin(), spirv.end());
    return *this;
}

ComputePipelineBuilder& ComputePipelineBuilder::SetShader(const ShaderCode& code)
{
    desc_.shader = ShaderStageDesc{};
    desc_.shader.stage = ShaderStage::Compute;
    desc_.shader.spirv = code.spirv;
    return *this;
}

ComputePipelineBuilder& ComputePipelineBuilder::SetShader(VkShaderModule module)
{
    desc_.shader = ShaderStageDesc{};
    desc_.shader.stage = ShaderStage::Compute;
    desc_.shader.module = module;                               // yours: used as it is, never destroyed here
    return *this;
}

ComputePipelineBuilder& ComputePipelineBuilder::SetShader(const ShaderModule& module)
{
    return SetShader(module.Handle());
}

ComputePipelineBuilder& ComputePipelineBuilder::SetSpecialization(const Specialization& specialization)
{
    desc_.shader.specialization = &specialization;              // a pointer: yours, alive until Build returns
    return *this;
}

ComputePipelineBuilder& ComputePipelineBuilder::AddStageFlags(VkPipelineShaderStageCreateFlags flags)
{
    desc_.shader.flags |= flags;
    return *this;
}

ComputePipelineBuilder& ComputePipelineBuilder::AddDescriptorSetLayout(VkDescriptorSetLayout layout)
{
    desc_.setLayouts.push_back(layout);                         // in set order: the first added is set 0
    return *this;
}

ComputePipelineBuilder& ComputePipelineBuilder::AddDescriptorSetLayout(const DescriptorSetLayout& layout)
{
    return AddDescriptorSetLayout(layout.Handle());
}

ComputePipelineBuilder& ComputePipelineBuilder::AddLayoutFromReflection(const ReflectionResult& reflection)
{
    if (reflection.pushConstantSize == 0u)
        return *this;                                           // the shader has no push block
    return AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, reflection.pushConstantSize);
}

ComputePipelineBuilder& ComputePipelineBuilder::SetLayout(VkPipelineLayout layout)
{
    desc_.layout = layout;                                      // yours: Build uses it and never destroys it
    return *this;
}

ComputePipelineBuilder& ComputePipelineBuilder::SetCache(VkPipelineCache cache)
{
    desc_.cache = cache;
    return *this;
}

ComputePipelineBuilder& ComputePipelineBuilder::SetCache(const PipelineCache& cache)
{
    return SetCache(cache.Handle());
}

ComputePipelineBuilder& ComputePipelineBuilder::SetDebugName(std::string name)
{
    desc_.debugName = std::move(name);
    return *this;
}

ComputePipelineBuilder& ComputePipelineBuilder::Reset()
{
    desc_ = ComputePipelineDesc{};                              // its shader's stage is compute again
    return *this;
}
//@@ end

//@@ step 13
Result<Pipeline> ComputePipelineBuilder::Build(const Device& device) const
{
    const auto start = std::chrono::steady_clock::now();
    const auto fail = [](Error e)
    {
        e.Context("Could not build the compute pipeline");
        LogError() << LogCategory() << e << End();
        return e;
    };
    const ShaderStageDesc& s = desc_.shader;

    // The module: yours as it is, or one made here from the words or the file and destroyed when Build returns.
    std::optional<ShaderModule> made;
    VkShaderModule module = s.module;
    std::string what = "a shader module";                       // what the log line says the shader came from
    if (module == VK_NULL_HANDLE)
    {
        if (s.spirv.empty() && s.file.empty())
            return fail(Error(ErrorCode::InvalidArgument, "the compute pipeline has no shader: SetShader with a file, SPIR-V or a module"));
        Result<ShaderModule> m = ModuleFor(device, s);
        if (!m)
        {
            // Logged already, where it happened (LoadShaderCode, CompileGlsl or Create): the context only.
            Error e = m.GetError();
            e.Context("Could not build the compute pipeline");
            return e;
        }
        what = s.spirv.empty() ? s.file.string() : "SPIR-V, " + std::to_string(s.spirv.size()) + " words";
        module = m->Handle();
        made.emplace(std::move(*m));
    }

    Pipeline pipeline;
    pipeline.bindPoint_ = VK_PIPELINE_BIND_POINT_COMPUTE;       // Pipeline's default is graphics
    VkPipelineLayout layout = desc_.layout;
    if (layout != VK_NULL_HANDLE)
        pipeline.layout_ = UniqueHandle<VkPipelineLayout, Pipeline::LayoutDeleter>(layout, Pipeline::LayoutDeleter{});   // yours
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

    VkComputePipelineCreateInfo info = MakeComputePipelineCreateInfo(desc_, module, layout);   // Lesson 21, Step 25
    VkSpecializationInfo specialization{};                      // here, so that it outlives the call below
    if (s.specialization != nullptr)
    {
        specialization = s.specialization->Info();
        info.stage.pSpecializationInfo = &specialization;
    }
    VkPipeline handle = VK_NULL_HANDLE;
    if (const VkResult r = vkCreateComputePipelines(device.Handle(), desc_.cache, 1u, &info, nullptr, &handle); r < 0)
        return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateComputePipelines", r));
    pipeline.pipeline_ = UniqueHandle<VkPipeline, Pipeline::PipelineDeleter>(handle, Pipeline::PipelineDeleter{device.Handle()});
    device.SetObjectName(VK_OBJECT_TYPE_PIPELINE, reinterpret_cast<uint64_t>(handle), desc_.debugName);

    char took[32];
    std::snprintf(took, sizeof took, " (%.1f ms)",
                  std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
    LogInfo() << LogCategory() << "Compute pipeline built: " << what << took << End();
    return pipeline;
}
//@@ end
} // namespace FRG::Pipelines
