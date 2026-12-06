//@@ step 15
#include "SkyWeights.hpp"

//@@ step 16
#include <Common/Maths.hpp>
//@@ step 15
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 16
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 15
#include <Resources/Image.hpp>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{
//@@ step 16

namespace
{
constexpr float kPi = 3.14159265358979f;

// The sky at sunset (Lesson 137's): a ground below the horizon, a gradient above it, and a small bright sun low in
// the sky.
const glm::vec3 kGround{0.20f, 0.17f, 0.14f}, kHorizon{1.00f, 0.62f, 0.35f}, kZenith{0.10f, 0.20f, 0.50f};
const glm::vec3 kSun = glm::normalize(glm::vec3{-0.90f, 0.20f, 0.30f});
constexpr float kSunCos = 0.9962f;   // the sun's edge: about 5 degrees from its centre
const glm::vec3 kSunLight{100.f, 75.f, 45.f};

glm::vec3 Sky(const glm::vec3& d)
{
    glm::vec3 light = d.y < 0.f ? kGround : glm::mix(kHorizon, kZenith, std::sqrt(d.y));
    if (glm::dot(d, kSun) > kSunCos)
        light += kSunLight;
    return light;
}

constexpr uint32_t kGroup = 8u;   // weights.comp's local size, 8 x 8
static_assert(sizeof(SkyWeights::Push) == 8u, "the shader's push block is 8 bytes");
static_assert(sizeof(SkyWeights::Marginal) == 129u * sizeof(float), "the shader reads 128 floats, then the total");
} // namespace
//@@ step 15

SkyWeights::SkyWeights() : App("SkyWeights", "A ball under a sunset sky: multiple importance sampling, taken apart")
{
    AddOption("samples", "Pairs of directions a pixel: one cosine-weighted, one from the map", samples_);
    AddOption("seed", "Mixed into every pixel's random numbers", seed_);
}

Result<void> SkyWeights::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             return CreateDevice(std::move(features));
         }},
//@@ step 16
        {"map", [&] { return MakeMap(); }},
        {"picture", [&] { return MakePicture(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 15
    });
}
//@@ step 16

Result<void> SkyWeights::MakeMap()
{
    // Every texel: its light, the sky at its centre, and its weight, the light's brightness times sin(theta), the
    // share of the sphere a texel of its row covers (Lesson 137).
    std::vector<glm::vec4> texels(size_t{kMapWidth} * kMapHeight);
    std::vector<float>     rows(texels.size());
    std::vector<double>    rowTotal(kMapHeight);
    for (uint32_t row = 0; row < kMapHeight; ++row)
    {
        const float theta = kPi * (static_cast<float>(row) + 0.5f) / static_cast<float>(kMapHeight);
        double      running = 0.0;
        for (uint32_t column = 0; column < kMapWidth; ++column)
        {
            const float     phi = 2.f * kPi * (static_cast<float>(column) + 0.5f) / static_cast<float>(kMapWidth);
            const glm::vec3 d{std::sin(theta) * std::cos(phi), std::cos(theta), std::sin(theta) * std::sin(phi)};
            const glm::vec3 light  = Sky(d);
            const float     weight = glm::dot(light, glm::vec3{0.2126f, 0.7152f, 0.0722f}) * std::sin(theta);
            texels[row * kMapWidth + column] = glm::vec4(light, weight);
            running += weight;
            rows[row * kMapWidth + column] = static_cast<float>(running);   // over the row's total, below
        }
        rowTotal[row] = running;
        for (uint32_t column = 0; column < kMapWidth; ++column)
            rows[row * kMapWidth + column] = static_cast<float>(rows[row * kMapWidth + column] / running);
    }
    // The rows' running sum, over the map's total: a row is drawn by it, a column by its own row's.
    Marginal marginal{};
    double   total = 0.0;
    for (uint32_t row = 0; row < kMapHeight; ++row)
        total += rowTotal[row];
    double running = 0.0;
    for (uint32_t row = 0; row < kMapHeight; ++row)
    {
        running += rowTotal[row];
        marginal.cdf[row] = static_cast<float>(running / total);
    }
    marginal.total = static_cast<float>(total);

    const VkBufferUsageFlags usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const glm::vec4>(texels), usage, "map")
                        .MoveInto(map_);
        !made)
        return made;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const float>(rows), usage, "rows")
                        .MoveInto(rows_);
        !made)
        return made;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Marginal>(&marginal, 1u), usage,
                                          "marginal")
                        .MoveInto(marginal_);
        !made)
        return made;
    LogInfo() << LogCategory() << "a map of " << kMapWidth << " x " << kMapHeight << " texels, total weight "
              << marginal.total << End();
    return Ok();
}

Result<void> SkyWeights::MakePicture()
{
    if (TargetWidth() != 3u * TargetHeight())
        return Failed(ErrorCode::InvalidArgument, "the width must be three times the height: three square panels");
    if (samples_ == 0u)
        return Failed(ErrorCode::InvalidArgument, "--samples must be at least 1");
    // The picture: weights.comp writes it, the frame blits it onto the target.
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}

Result<void> SkyWeights::MakePipeline()
{
    // The set: the picture at binding 0, the map at 1, the rows at 2, the marginal at 3.
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 3)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteBuffer(1, map_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(2, rows_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(3, marginal_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);

    // One invocation a pixel, the groups rounded up (Lesson 55).
    const Pipelines::DispatchSize local{kGroup, kGroup, 1u};
    groups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, local);
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    if (const auto problems = Pipelines::ValidateDispatch(groups_, local, limits); !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << groups_.x << " x " << groups_.y << " groups of 8 x 8; " << samples_
              << " pairs of directions a pixel" << End();

    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/weights.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push))
        .Build(Device())
        .MoveInto(draw_);
}
//@@ step 15

Result<void> SkyWeights::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 15 until 16

    // For now the target is cleared to one dark grey, and left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &grey, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 16

    // The picture: one invocation a pixel.
    const Push push{samples_, seed_};
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    draw_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, draw_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, draw_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push), &push);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);

    // The picture onto the target, which is then left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkOffset3D corner{static_cast<int32_t>(TargetWidth()), static_cast<int32_t>(TargetHeight()), 1};
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = corner;
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[1]  = corner;
    vkCmdBlitImage(cb, picture, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &blit,
                   VK_FILTER_NEAREST);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 15

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
