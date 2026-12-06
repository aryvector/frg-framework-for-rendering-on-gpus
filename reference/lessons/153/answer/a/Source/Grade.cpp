//@@ step 7
#include "Grade.hpp"

//@@ step 8
#include <Core/Log.hpp>
//@@ step 10
#include <Devices/FeatureChain.hpp>
//@@ step 9
#include <Formats/Formats.hpp>
//@@ step 7
#include <Framework/Steps.hpp>
//@@ step 10
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 8
#include <Shaders/ShaderModule.hpp>
//@@ step 11
#include <Sync/Sync.hpp>
//@@ step 7

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 7 until 11
constexpr VkClearColorValue kDusk{{0.05f, 0.06f, 0.10f, 1.f}};   // until the picture is drawn, the target is dusk
//@@ step 9
constexpr uint32_t kSide    = 256u;                  // the scene's pixels a side
constexpr uint32_t kRows    = kSide * kSide;         // A's and C's rows: one a pixel, 65,536
//@@ step 10
constexpr uint32_t kTiles   = kRows / 16u;           // 16 rows a tile: 4,096 tiles
constexpr uint32_t kGroup   = 64u;                   // the multiply's local size: whole subgroups of up to 64 lanes
//@@ step 11
constexpr uint32_t kPicture = 2u * kSide;            // the picture: the four looks, two by two
//@@ step 9

struct Rgb final
{
    float r, g, b;
};
Rgb Mix(Rgb a, Rgb b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }

// The sky above the horizon (row 160): a gradient, the sun and its glow, and the hills in front of them.
Rgb Sky(float x, float y)
{
    Rgb c = Mix({0.06f, 0.10f, 0.32f}, {0.98f, 0.52f, 0.22f}, (y / 160.f) * (y / 160.f));
    const float d2   = (x - 176.f) * (x - 176.f) + (y - 112.f) * (y - 112.f);
    const float glow = std::exp(-d2 / 1800.f);
    c = {c.r + 0.55f * glow, c.g + 0.30f * glow, c.b + 0.10f * glow};
    if (d2 < 256.f)
        c = {1.f, 0.94f, 0.78f};
    const float ridge = 128.f + 9.f * std::sin(x * 0.05f) + 5.f * std::sin(x * 0.17f + 1.f);
    if (y > ridge)
        c = Mix({0.20f, 0.11f, 0.22f}, {0.10f, 0.06f, 0.14f}, (y - ridge) / (160.f - ridge));
    return c;
}

// The scene: the sky, and below row 160 the sea, the sky mirrored, darker, in ripples. Each channel 0 to 1.
Rgb Scene(uint32_t x, uint32_t y)
{
    const float fx = float(x), fy = float(y);
    Rgb c;
    if (y < 160u)
        c = Sky(fx, fy);
    else
    {
        const float ripple = 0.8f + 0.2f * std::sin(fy * 1.1f + 3.f * std::sin(fx * 0.06f));
        const Rgb   mirror = Sky(fx, float(319u - y));
        c = {0.6f * ripple * mirror.r, 0.6f * ripple * mirror.g, 0.6f * ripple * mirror.b};
    }
    auto unit = [](float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); };
    return {unit(c.r), unit(c.g), unit(c.b)};
}

// B: row k is colour term k (r, g, b, 1, then each times L, L squared, L cubed); column 4 x look + channel.
std::array<float, 256> Looks()
{
    std::array<float, 256> b{};
    auto set = [&b](uint32_t term, uint32_t look, uint32_t channel, float weight) { b[term * 16u + look * 4u + channel] = weight; };
    for (uint32_t look = 0u; look < 4u; ++look)
        set(3u, look, 3u, 1.f);                                  // alpha: 1 in every look
    for (uint32_t c = 0u; c < 3u; ++c)
        set(c, 0u, c, 1.f);                                      // look 0, as shot
    const float teal[3] = {-0.12f, 0.03f, 0.14f}, orange[3] = {0.18f, 0.00f, -0.16f};
    for (uint32_t c = 0u; c < 3u; ++c)                           // look 1, teal shadows and orange highlights
    {
        set(c, 1u, c, 1.f);
        set(3u, 1u, c, teal[c]);
        set(7u, 1u, c, orange[c] - teal[c]);
    }
    const float lift[3] = {0.10f, 0.07f, 0.12f}, gain[3] = {0.85f, 0.82f, 0.62f};
    for (uint32_t c = 0u; c < 3u; ++c)                           // look 2, faded film: lifted, warm, soft highlights
    {
        set(3u, 2u, c, lift[c]);
        set(c, 2u, c, gain[c]);
        set(8u + c, 2u, c, -0.15f);
    }
    const float tint[3] = {0.92f, 0.97f, 1.05f};
    for (uint32_t c = 0u; c < 3u; ++c)                           // look 3, noir: 3 L^2 - 2 L^3, cold
    {
        set(11u, 3u, c, 3.f * tint[c]);
        set(15u, 3u, c, -2.f * tint[c]);
    }
    return b;
}

uint16_t Half(float value) { return uint16_t(Formats::FloatToSmallFloat(value, 5u, 10u, true)); }
//@@ step 7
} // namespace

Grade::Grade() : App("Grade", "A sunset graded four ways at once, as one matrix product")
{
//@@ step 8
    AddOption("emulated", "Take the emulated path even on a GPU that offers cooperative matrices", emulated_);
//@@ step 7
}

Result<void> Grade::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations()
                 .Require(&VkPhysicalDeviceVulkan11Features::storageBuffer16BitAccess)
                 .Require(&VkPhysicalDeviceVulkan13Features::computeFullSubgroups)
                 .OptionalExtension(VK_KHR_COOPERATIVE_MATRIX_EXTENSION_NAME)
                 .Optional(&VkPhysicalDeviceCooperativeMatrixFeaturesKHR::cooperativeMatrix)
                 .Optional(&VkPhysicalDeviceVulkan12Features::shaderFloat16)
                 .Optional(&VkPhysicalDeviceVulkan12Features::vulkanMemoryModel);
             return CreateDevice(std::move(features));
         }},
//@@ step 8
        {"path", [&] { return ChoosePath(); }},
//@@ step 9
        {"matrices", [&] { return MakeMatrices(); }},
//@@ step 10
        {"subgroups", [&] { return AskSubgroups(); }},
        {"multiply", [&] { return MakeMultiply(); }},
//@@ step 11
        {"picture", [&] { return MakePicture(); }},
//@@ step 7
    });
}
//@@ step 8

Result<void> Grade::ChoosePath()
{
    // The real shader is compiled on every GPU, so that a mistake in it stops the run here too; it runs only on the
    // real path.
    const auto code = Shaders::LoadShaderCode(ShaderPath("Shaders/grade_coop.comp"));
    if (!code)
        return code.GetError();
    LogInfo() << LogCategory() << "grade_coop.comp compiled: " << code->spirv.size() << " words" << End();

    const VkPhysicalDevice gpu = Device().PhysicalHandle();
    real_ = false;
    std::string why;
    if (emulated_)
        why = "--emulated asked for it";
    else if (!Features().IsExtensionEnabled(VK_KHR_COOPERATIVE_MATRIX_EXTENSION_NAME))
        why = "this GPU does not offer VK_KHR_cooperative_matrix";
    else if (!Features().IsEnabled(&VkPhysicalDeviceCooperativeMatrixFeaturesKHR::cooperativeMatrix) ||
             !Features().IsEnabled(&VkPhysicalDeviceVulkan12Features::shaderFloat16) ||
             !Features().IsEnabled(&VkPhysicalDeviceVulkan12Features::vulkanMemoryModel))
        why = "this GPU lacks cooperativeMatrix, shaderFloat16 or vulkanMemoryModel";
    else
    {
        VkPhysicalDeviceCooperativeMatrixPropertiesKHR stages{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_PROPERTIES_KHR};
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
        auto type = [](VkComponentTypeKHR t) {
            return t == VK_COMPONENT_TYPE_FLOAT16_KHR ? std::string("fp16")
                 : t == VK_COMPONENT_TYPE_FLOAT32_KHR ? std::string("fp32")
                                                      : "type " + std::to_string(int(t));
        };
        bool found = false;
        for (const auto& s : shapes)
        {
            LogInfo() << LogCategory() << "offered: " << s.MSize << " x " << s.NSize << " x " << s.KSize << ", A "
                      << type(s.AType) << ", B " << type(s.BType) << ", C " << type(s.CType) << ", result "
                      << type(s.ResultType) << (s.scope == VK_SCOPE_SUBGROUP_KHR ? ", subgroup scope" : ", other scope")
                      << End();
            found = found || (s.MSize == 16u && s.NSize == 16u && s.KSize == 16u && s.AType == VK_COMPONENT_TYPE_FLOAT16_KHR &&
                              s.BType == VK_COMPONENT_TYPE_FLOAT16_KHR && s.CType == VK_COMPONENT_TYPE_FLOAT32_KHR &&
                              s.ResultType == VK_COMPONENT_TYPE_FLOAT32_KHR && s.scope == VK_SCOPE_SUBGROUP_KHR);
        }
        if ((stages.cooperativeMatrixSupportedStages & VK_SHADER_STAGE_COMPUTE_BIT) == 0u)
            why = "this GPU has no cooperative matrices in compute shaders";
        else if (!found)
            why = "this GPU does not offer 16 x 16 x 16, fp16 x fp16 -> fp32, subgroup scope";
        else
            real_ = true;
    }
    if (real_)
        LogInfo() << LogCategory() << "path: real, cooperative matrices 16 x 16 x 16, fp16 x fp16 -> fp32, subgroup scope" << End();
    else
        LogInfo() << LogCategory() << "path: emulated, " << why << End();
    return Ok();
}
//@@ step 9

Result<void> Grade::MakeMatrices()
{
    // A: each pixel's 16 colour terms, as halves.
    std::vector<uint16_t> a(size_t(kRows) * 16u);
    for (uint32_t y = 0u; y < kSide; ++y)
        for (uint32_t x = 0u; x < kSide; ++x)
        {
            const Rgb   c = Scene(x, y);
            const float l = 0.2126f * c.r + 0.7152f * c.g + 0.0722f * c.b;
            const float colour[4] = {c.r, c.g, c.b, 1.f};
            float power = 1.f;
            uint16_t* row = &a[(size_t(y) * kSide + x) * 16u];
            for (uint32_t p = 0u; p < 4u; ++p, power *= l)
                for (uint32_t k = 0u; k < 4u; ++k)
                    row[p * 4u + k] = Half(colour[k] * power);
        }
    // B: the four looks, as halves.
    const std::array<float, 256> looks = Looks();
    std::vector<uint16_t> b(256u);
    for (uint32_t i = 0u; i < 256u; ++i)
        b[i] = Half(looks[i]);

    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint16_t>(a),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "features").MoveInto(features_);
        !made)
        return made;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint16_t>(b),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "looks").MoveInto(looks_);
        !made)
        return made;
    return Resources::BufferBuilder()
        .SetSize(VkDeviceSize(kRows) * 16u * sizeof(float))
        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
        .SetDebugName("graded")
        .Build(Device(), Allocator())
        .MoveInto(graded_);
}
//@@ step 10

Result<void> Grade::AskSubgroups()
{
    VkPhysicalDeviceSubgroupProperties            subgroups{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES};
    VkPhysicalDeviceSubgroupSizeControlProperties sizes{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_SIZE_CONTROL_PROPERTIES};
    VkPhysicalDeviceProperties2                   properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    properties.pNext = Devices::LinkExtensionStructs({&subgroups, &sizes});
    vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);
    if ((subgroups.supportedStages & VK_SHADER_STAGE_COMPUTE_BIT) == 0u)
        return Failed(ErrorCode::NotSupported, "this GPU has no subgroups in compute shaders");
    if (sizes.maxSubgroupSize > kGroup)
        return Failed(ErrorCode::NotSupported, "this GPU's subgroups may be " + std::to_string(sizes.maxSubgroupSize) +
                                                   " lanes wide: a group of 64 would not hold whole subgroups");
    maxSubgroupSize_ = sizes.maxSubgroupSize;
    // Every group holds at least 64 / maxSubgroupSize subgroups, one tile each: enough groups for that fewest.
    multiplyGroups_ = kTiles / (kGroup / maxSubgroupSize_);
    LogInfo() << LogCategory() << "subgroups: " << subgroups.subgroupSize << " lanes, between " << sizes.minSubgroupSize
              << " and " << sizes.maxSubgroupSize << "; " << multiplyGroups_ << " groups of 64 for " << kTiles << " tiles"
              << End();
    return Ok();
}

Result<void> Grade::MakeMultiply()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(multiplyLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(2)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 3)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*multiplyLayout_).MoveInto(multiplySet_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, features_->Handle(), 0, features_->Size(), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(1, looks_->Handle(), 0, looks_->Size(), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(2, graded_->Handle(), 0, graded_->Size(), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), multiplySet_);
    // Full subgroups: every lane of every subgroup there, so the lanes share each tile out by gl_SubgroupSize.
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath(real_ ? "Shaders/grade_coop.comp" : "Shaders/grade.comp"))
        .AddStageFlags(VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT)
        .AddDescriptorSetLayout(*multiplyLayout_)
        .Build(Device())
        .MoveInto(multiply_);
}
//@@ step 11

Result<void> Grade::MakePicture()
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
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(showLayout_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*showLayout_).MoveInto(showSet_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, graded_->Handle(), 0, graded_->Size(), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteImage(1, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .Update(Device(), showSet_);
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/show.comp"))
        .AddDescriptorSetLayout(*showLayout_)
        .Build(Device())
        .MoveInto(show_);
}
//@@ step 7

Result<void> Grade::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 10

    // The product: C = A x B, one tile of 16 rows a subgroup.
    multiply_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, multiply_->Layout(), 0, 1, &multiplySet_, 0, nullptr);
    vkCmdDispatch(cb, multiplyGroups_, 1u, 1u);
//@@ step 7 until 11

    // Until the picture is drawn: the target cleared to dusk, then left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kDusk, 1u, &all);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 11
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);

    // The picture: the four looks, two by two.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    show_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, show_->Layout(), 0, 1, &showSet_, 0, nullptr);
    vkCmdDispatch(cb, kPicture / 16u, kPicture / 16u, 1u);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);

    // The picture onto the target, scaled to its size; then the target as the framework expects it.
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
//@@ step 7

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
