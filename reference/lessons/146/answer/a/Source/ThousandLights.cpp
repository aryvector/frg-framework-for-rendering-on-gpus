//@@ step 9
#include "ThousandLights.hpp"

//@@ step 10
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
//@@ step 9
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 11
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 10
#include <RayTracing/AccelerationInputs.hpp>
//@@ step 9
#include <Resources/Image.hpp>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{
//@@ step 10

namespace
{
//@@ step 11
constexpr uint32_t kGroup = 8u;   // lights.comp's local size, 8 x 8
//@@ step 10
static_assert(sizeof(ThousandLights::Light) == 32u, "the shader's light is 32 bytes");
//@@ step 11
static_assert(sizeof(ThousandLights::Push) == 16u, "the shader's push block is 16 bytes");
//@@ step 10

// The four balls, centre and radius: lights.comp has the same numbers.
constexpr glm::vec4 kBalls[4] = {
    {-1.3f, 0.45f, 0.3f, 0.45f}, {1.2f, 0.35f, -0.5f, 0.35f}, {0.2f, 0.3f, 1.4f, 0.3f}, {-0.1f, 0.4f, -1.5f, 0.4f}};

// Light i: on a sunflower spiral over a disc of radius 3 (each light turned from the last by the golden angle), at a
// height from 1 to 1.6, its colour the hue of its angle round the middle, so the floor is a wheel of colour.
ThousandLights::Light MakeLight(uint32_t i)
{
    const float n      = static_cast<float>(i);
    const float radius = 3.0f * std::sqrt((n + 0.5f) / static_cast<float>(ThousandLights::kLights));
    const float angle  = 2.39996323f * n;
    const float height = 1.0f + 0.6f * (n * 0.7548777f - std::floor(n * 0.7548777f));
    const float hue    = angle / glm::two_pi<float>() - std::floor(angle / glm::two_pi<float>());
    const glm::vec3 colour = glm::clamp(glm::vec3(std::abs(6.f * hue - 3.f) - 1.f, 2.f - std::abs(6.f * hue - 2.f),
                                                  2.f - std::abs(6.f * hue - 4.f)),
                                        0.f, 1.f);
    const glm::vec3 intensity = 0.06f * colour;
    ThousandLights::Light light{};
    light.position[0] = radius * std::cos(angle);
    light.position[1] = height;
    light.position[2] = radius * std::sin(angle);
    light.brightness  = 0.2126f * intensity.r + 0.7152f * intensity.g + 0.0722f * intensity.b;
    std::copy_n(&intensity.x, 3, light.intensity);
    return light;
}
} // namespace
//@@ step 9

ThousandLights::ThousandLights()
    : App("ThousandLights", "A floor under 1,024 lights: a light chosen uniformly, and one kept by a reservoir")
{
    AddOption("samples", "Shadow rays a pixel, in each half", samples_);
    AddOption("candidates", "Lights a reservoir weighs for each shadow ray, in the right half", candidates_);
    AddOption("seed", "Mixed into every pixel's random numbers", seed_);
}

Result<void> ThousandLights::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations()
                 .RequireExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)
                 .RequireExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)
                 .RequireExtension(VK_KHR_RAY_QUERY_EXTENSION_NAME)
                 .Require(&VkPhysicalDeviceAccelerationStructureFeaturesKHR::accelerationStructure)
                 .Require(&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery)
                 .Require(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress);
             return CreateDevice(std::move(features));
         }},
//@@ step 10
        {"scene", [&] { return BuildScene(); }},
        {"buffers", [&] { return MakeBuffers(); }},
//@@ step 11
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 9
    });
}
//@@ step 10

Result<void> ThousandLights::BuildScene()
{
    const VkBufferUsageFlags usage =
        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    auto bottom = [&](const Common::Mesh& mesh, const char* name, std::optional<RayTracing::AccelerationStructure>& out)
        -> Result<void> {
        auto vertices = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(mesh.vertices), usage);
        if (!vertices)
            return vertices.GetError();
        auto indices = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(mesh.indices), usage);
        if (!indices)
            return indices.GetError();
        auto vertexAddress = vertices->DeviceAddress();
        if (!vertexAddress)
            return vertexAddress.GetError();
        auto indexAddress = indices->DeviceAddress();
        if (!indexAddress)
            return indexAddress.GetError();
        RayTracing::TriangleMeshDesc desc;
        desc.vertexAddress = *vertexAddress;
        desc.vertexCount   = static_cast<uint32_t>(mesh.vertices.size());
        desc.vertexStride  = sizeof(Common::Vertex3D);
        desc.indexAddress  = *indexAddress;
        desc.indexCount    = static_cast<uint32_t>(mesh.indices.size());
        if (const auto problems = RayTracing::ValidateTriangles(desc); !problems.empty())
            return Failed(ErrorCode::InvalidArgument, std::string(name) + ": " + problems.front());
        const RayTracing::BlasGeometry triangles = RayTracing::DescribeTriangles(desc);
        return RayTracing::BuildBottomLevel(Device(), Allocator(), SetupPool(), Functions(), std::span(&triangles, 1u), name)
            .MoveInto(out);
    };
    if (auto built = bottom(Common::MakePlane(12.f, 1u), "floor", floor_); !built)
        return built;
    if (auto built = bottom(Common::MakeSphere(1.f, 48u, 24u), "ball", ball_); !built)
        return built;

    // The floor, custom index 0, and the four balls, custom indices 1 to 4. The lights are points: not in the scene.
    std::vector<VkAccelerationStructureInstanceKHR> records;
    auto add = [&](const glm::mat4& place, uint32_t customIndex, const RayTracing::AccelerationStructure& blas) {
        RayTracing::AsInstanceDesc instance;
        std::copy_n(glm::value_ptr(place), 16, instance.transform.begin());
        instance.customIndex = customIndex;
        instance.blas        = blas.Address();
        const auto record = RayTracing::MakeInstance(instance);
        if (record)
            records.push_back(*record);
        return record.has_value();
    };
    bool placed = add(glm::mat4(1.f), 0u, *floor_);
    for (uint32_t i = 0; i < 4u; ++i)
        placed = placed && add(glm::scale(glm::translate(glm::mat4(1.f), glm::vec3(kBalls[i])), glm::vec3(kBalls[i].w)),
                               1u + i, *ball_);
    if (!placed)
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused an instance");
    return RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                     std::span<const VkAccelerationStructureInstanceKHR>(records), "scene")
        .MoveInto(scene_);
}

Result<void> ThousandLights::MakeBuffers()
{
//@@ step 11
    if (TargetWidth() != 2u * TargetHeight())
        return Failed(ErrorCode::InvalidArgument, "the width must be twice the height: two square views");
    if (samples_ == 0u || candidates_ == 0u)
        return Failed(ErrorCode::InvalidArgument, "--samples and --candidates must be at least 1");
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(TargetWidth(), TargetHeight())
                        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                        .SetDebugName("picture")
                        .Build(Device(), Allocator())
                        .MoveInto(picture_);
        !made)
        return made;

//@@ step 10
    std::vector<Light> lights;
    float              total = 0.f;
    for (uint32_t i = 0; i < kLights; ++i)
    {
        lights.push_back(MakeLight(i));
        total += lights.back().brightness;
    }
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Light>(lights),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "lights")
                        .MoveInto(lights_);
        !made)
        return made;
    LogInfo() << LogCategory() << kLights << " lights, " << total << " brightness in all" << End();
    return Ok();
}
//@@ step 11

Result<void> ThousandLights::MakePipeline()
{
    // The set: the picture at binding 0, the scene at 1, the lights at 2.
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, compute)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteAccelerationStructure(1, scene_->Handle())
        .WriteBuffer(2, lights_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);

    const Pipelines::DispatchSize local{kGroup, kGroup, 1u};
    groups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, local);
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    if (const auto problems = Pipelines::ValidateDispatch(groups_, local, limits); !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << groups_.x << " x " << groups_.y << " groups of 8 x 8; " << samples_
              << " shadow rays a pixel; " << candidates_ << " candidates for each on the right" << End();

    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/lights.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push))
        .Build(Device())
        .MoveInto(shade_);
}
//@@ step 9

Result<void> ThousandLights::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

//@@ step 9 until 11
    // For now the target is cleared to one dark grey, and left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &grey, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 11
    const Push push{static_cast<uint32_t>(frame.Index()), seed_, samples_, candidates_};
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    shade_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, shade_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, shade_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push), &push);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);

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
//@@ step 9
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
