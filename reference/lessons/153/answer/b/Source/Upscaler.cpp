//@@ step 12
#include "Upscaler.hpp"
//@@ step 13
#include "Weights.hpp"
//@@ step 12

//@@ step 17
#include <Core/Log.hpp>
//@@ step 12
#include <Framework/Steps.hpp>
//@@ step 14
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 17
#include <Shaders/ShaderModule.hpp>
//@@ step 15
#include <Sync/Sync.hpp>
//@@ step 12

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 12 until 15
constexpr VkClearColorValue kGrey{{0.12f, 0.12f, 0.12f, 1.f}};   // until the picture is drawn: the truth's background
//@@ step 13
constexpr uint32_t kLow     = 64u;           // the low-resolution picture's pixels a side
constexpr uint32_t kHigh    = 4u * kLow;     // the truth's, and the upscaled picture's: 256
//@@ step 15
constexpr uint32_t kPicture = 2u * kHigh;    // the picture: four panels, two by two
//@@ step 13

// Coverage of a pixel by a shape, from its signed distance (negative inside): anti-aliased over one pixel.
float Cover(float distance) { return std::clamp(0.5f - distance, 0.f, 1.f); }

// The truth, 256 x 256, grey: a ring, a disc, a diamond and a patch of stripes, 0.12 outside them and 0.92 inside.
float Truth(uint32_t x, uint32_t y)
{
    const float px = float(x) + 0.5f, py = float(y) + 0.5f;
    float c = Cover(std::abs(std::hypot(px - 78.f, py - 80.f) - 48.f) - 5.f);
    c = std::max(c, Cover(std::hypot(px - 190.f, py - 66.f) - 34.f));
    c = std::max(c, Cover((std::abs(px - 186.f) + std::abs(py - 186.f) - 48.f) * 0.70710678f));
    const float t       = (px * 0.8660254f + py * 0.5f) / 14.f;
    const float stripes = std::abs(t - std::floor(t) - 0.5f) * 14.f - 3.f;
    const float patch   = std::max(std::abs(px - 64.f) - 48.f, std::abs(py - 190.f) - 48.f);
    c = std::max(c, Cover(std::max(stripes, patch)));
    return 0.12f + 0.8f * c;
}
//@@ step 12
} // namespace

Upscaler::Upscaler() : App("Upscaler", "A tiny neural network makes a picture four times larger")
{
//@@ step 17
    AddOption("emulated", "Take the emulated path even on a GPU that offers cooperative matrices", emulated_);
//@@ step 12
}

Result<void> Upscaler::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations()
                 .Require(&VkPhysicalDeviceVulkan11Features::storageBuffer16BitAccess)
                 .Require(&VkPhysicalDeviceVulkan12Features::shaderFloat16)
                 .OptionalExtension(VK_KHR_COOPERATIVE_MATRIX_EXTENSION_NAME)
                 .Optional(&VkPhysicalDeviceCooperativeMatrixFeaturesKHR::cooperativeMatrix)
                 .Optional(&VkPhysicalDeviceVulkan12Features::vulkanMemoryModel);
             return CreateDevice(std::move(features));
         }},
//@@ step 13
        {"data", [&] { return MakeData(); }},
//@@ step 17
        {"path", [&] { return ChoosePath(); }},
//@@ step 14
        {"upscale", [&] { return MakeUpscale(); }},
//@@ step 15
        {"picture", [&] { return MakePicture(); }},
//@@ step 12
    });
}

//@@ step 13
Result<void> Upscaler::MakeData()
{
    std::vector<float> truth(size_t(kHigh) * kHigh), low(size_t(kLow) * kLow, 0.f);
    for (uint32_t y = 0u; y < kHigh; ++y)
        for (uint32_t x = 0u; x < kHigh; ++x)
        {
            truth[size_t(y) * kHigh + x] = Truth(x, y);
            low[size_t(y / 4u) * kLow + x / 4u] += Truth(x, y) / 16.f;
        }
    const std::vector<float> errors(2u * kLow, 0.f);
    const std::vector<float> upscaled(size_t(kLow) * kLow * 16u, 0.f);
    const VkBufferUsageFlags storage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    return Resources::HostBuffer(Device(), Allocator(), std::span<const float>(low), storage, "low").MoveInto(low_) &&
           Resources::HostBuffer(Device(), Allocator(), std::span<const float>(truth), storage, "truth").MoveInto(truth_) &&
           Resources::HostBuffer(Device(), Allocator(), std::span<const uint16_t>(kLayer1), storage, "layer 1").MoveInto(layer1_) &&
           Resources::HostBuffer(Device(), Allocator(), std::span<const uint16_t>(kLayer2), storage, "layer 2").MoveInto(layer2_) &&
           Resources::HostBuffer(Device(), Allocator(), std::span<const float>(upscaled), storage, "upscaled").MoveInto(upscaled_) &&
           Resources::HostBuffer(Device(), Allocator(), std::span<const float>(errors), storage, "errors").MoveInto(errors_);
}

//@@ step 17
Result<void> Upscaler::ChoosePath()
{
    // The real shader is compiled on every GPU, so that a mistake in it stops the run here too.
    const auto code = Shaders::LoadShaderCode(ShaderPath("Shaders/upscale_coop.comp"));
    if (!code)
        return code.GetError();
    LogInfo() << LogCategory() << "upscale_coop.comp compiled: " << code->spirv.size() << " words" << End();

    const VkPhysicalDevice gpu = Device().PhysicalHandle();
    real_ = false;
    std::string why;
    if (emulated_)
        why = "--emulated asked for it";
    else if (!Features().IsExtensionEnabled(VK_KHR_COOPERATIVE_MATRIX_EXTENSION_NAME))
        why = "this GPU does not offer VK_KHR_cooperative_matrix";
    else if (!Features().IsEnabled(&VkPhysicalDeviceCooperativeMatrixFeaturesKHR::cooperativeMatrix) ||
             !Features().IsEnabled(&VkPhysicalDeviceVulkan12Features::vulkanMemoryModel))
        why = "this GPU lacks cooperativeMatrix or vulkanMemoryModel";
    else
    {
        VkPhysicalDeviceCooperativeMatrixPropertiesKHR stages{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_PROPERTIES_KHR};
        VkPhysicalDeviceSubgroupSizeControlProperties  sizes{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_SIZE_CONTROL_PROPERTIES};
        stages.pNext = &sizes;
        VkPhysicalDeviceProperties2 properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
        properties.pNext = &stages;
        vkGetPhysicalDeviceProperties2(gpu, &properties);
        const auto list = reinterpret_cast<PFN_vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR>(
            vkGetInstanceProcAddr(Instance().Handle(), "vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR"));
        uint32_t count = 0u;
        if (list)
            list(gpu, &count, nullptr);
        std::vector<VkCooperativeMatrixPropertiesKHR> shapes(count, {VK_STRUCTURE_TYPE_COOPERATIVE_MATRIX_PROPERTIES_KHR});
        if (list && count > 0u)
            list(gpu, &count, shapes.data());
        bool found = false;
        for (const auto& s : shapes)
            found = found || (s.MSize == 16u && s.NSize == 16u && s.KSize == 16u && s.AType == VK_COMPONENT_TYPE_FLOAT16_KHR &&
                              s.BType == VK_COMPONENT_TYPE_FLOAT16_KHR && s.CType == VK_COMPONENT_TYPE_FLOAT32_KHR &&
                              s.ResultType == VK_COMPONENT_TYPE_FLOAT32_KHR && s.scope == VK_SCOPE_SUBGROUP_KHR);
        if ((stages.cooperativeMatrixSupportedStages & VK_SHADER_STAGE_COMPUTE_BIT) == 0u)
            why = "this GPU has no cooperative matrices in compute shaders";
        else if (!found)
            why = "this GPU does not offer 16 x 16 x 16, fp16 x fp16 -> fp32, subgroup scope";
        else if (sizes.maxSubgroupSize > 64u)
            why = "this GPU's subgroups may be wider than a group of 64";
        else
            real_ = true;
    }
    if (real_)
        LogInfo() << LogCategory() << "path: real, cooperative matrices 16 x 16 x 16, fp16 x fp16 -> fp32, subgroup scope" << End();
    else
        LogInfo() << LogCategory() << "path: emulated, " << why << End();
    return Ok();
}

//@@ step 14
Result<void> Upscaler::MakeUpscale()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(5, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(upscaleLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(2)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 6)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*upscaleLayout_).MoveInto(upscaleSet_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, low_->Handle(), 0, low_->Size(), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(1, truth_->Handle(), 0, truth_->Size(), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(2, layer1_->Handle(), 0, layer1_->Size(), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(3, layer2_->Handle(), 0, layer2_->Size(), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(4, upscaled_->Handle(), 0, upscaled_->Size(), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(5, errors_->Handle(), 0, errors_->Size(), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), upscaleSet_);
    return Pipelines::ComputePipelineBuilder()
//@@ step 14 until 17
        .SetShader(ShaderPath("Shaders/upscale.comp"))
//@@ step 17
        .SetShader(ShaderPath(real_ ? "Shaders/upscale_coop.comp" : "Shaders/upscale.comp"))
//@@ step 14
        .AddDescriptorSetLayout(*upscaleLayout_)
        .Build(Device())
        .MoveInto(upscale_);
}

//@@ step 15
Result<void> Upscaler::MakePicture()
{
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(kPicture, kPicture)
                        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                        .SetDebugName("picture")
                        .Build(Device(), Allocator())
                        .MoveInto(picture_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(4, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(showLayout_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*showLayout_).MoveInto(showSet_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, low_->Handle(), 0, low_->Size(), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(1, truth_->Handle(), 0, truth_->Size(), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(2, upscaled_->Handle(), 0, upscaled_->Size(), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(3, errors_->Handle(), 0, errors_->Size(), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteImage(4, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .Update(Device(), showSet_);
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/show.comp"))
        .AddDescriptorSetLayout(*showLayout_)
        .Build(Device())
        .MoveInto(show_);
}

//@@ step 12
Result<void> Upscaler::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

//@@ step 14
    // The network: one group a row of 64 low-resolution pixels.
    upscale_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, upscale_->Layout(), 0, 1, &upscaleSet_, 0, nullptr);
    vkCmdDispatch(cb, kLow, 1u, 1u);

//@@ step 12 until 15
    // Until the picture is drawn: the target cleared to the background's grey, then left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kGrey, 1u, &all);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());

//@@ step 15
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);

    // The picture: the input, the network's, the truth, and the errors.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    show_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, show_->Layout(), 0, 1, &showSet_, 0, nullptr);
    vkCmdDispatch(cb, kPicture / 16u, kPicture / 16u, 1u);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);

    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = {int32_t(kPicture), int32_t(kPicture), 1};
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[1]  = {int32_t(TargetWidth()), int32_t(TargetHeight()), 1};
    vkCmdBlitImage(cb, picture, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u,
                   &blit, VK_FILTER_NEAREST);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());

//@@ step 12
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
