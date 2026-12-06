//@@ step 8
#include "Carousel.hpp"

//@@ step 9
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
//@@ step 8
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 12
#include <PathTracing/Reservoir.hpp>
//@@ step 10
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 9
#include <RayTracing/AccelerationInputs.hpp>
//@@ step 8
#include <Resources/Image.hpp>
//@@ step 12
#include <Sync/Sync.hpp>
//@@ step 8

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{
//@@ step 9

namespace
{
//@@ step 10
constexpr uint32_t kGroup = 8u;   // carousel.comp's local size, 8 x 8
//@@ step 9
static_assert(sizeof(Carousel::Light) == 32u, "the shader's light is 32 bytes");
//@@ step 10
static_assert(sizeof(Carousel::Camera) == 224u, "the shader's Camera block is 224 bytes");
//@@ step 9

// The four balls, centre and radius: carousel.comp has the same numbers.
constexpr glm::vec4 kBalls[4] = {
    {-1.3f, 0.45f, 0.3f, 0.45f}, {1.2f, 0.35f, -0.5f, 0.35f}, {0.2f, 0.3f, 1.4f, 0.3f}, {-0.1f, 0.4f, -1.5f, 0.4f}};
//@@ step 10

// The camera: frame f's eye on a circle of kRadius round the middle, kHeight up, min(f, turns) x step degrees round
// from +z: it turns for the first frames, then stands still.
constexpr float kRadius = 4.6f, kHeight = 3.2f;
constexpr float kFovY = 60.0f;   // degrees
constexpr float kNear = 0.1f, kFar = 100.0f;
//@@ step 9

// Light i: on a sunflower spiral over a disc of radius 3, at a height from 1 to 1.6, its colour the hue of its angle.
Carousel::Light MakeLight(uint32_t i)
{
    const float n      = static_cast<float>(i);
    const float radius = 3.0f * std::sqrt((n + 0.5f) / static_cast<float>(Carousel::kLights));
    const float angle  = 2.39996323f * n;
    const float height = 1.0f + 0.6f * (n * 0.7548777f - std::floor(n * 0.7548777f));
    const float hue    = angle / glm::two_pi<float>() - std::floor(angle / glm::two_pi<float>());
    const glm::vec3 colour = glm::clamp(glm::vec3(std::abs(6.f * hue - 3.f) - 1.f, 2.f - std::abs(6.f * hue - 2.f),
                                                  2.f - std::abs(6.f * hue - 4.f)),
                                        0.f, 1.f);
    const glm::vec3 intensity = 0.035f * colour;
    Carousel::Light light{};
    light.position[0] = radius * std::cos(angle);
    light.position[1] = height;
    light.position[2] = radius * std::sin(angle);
    light.brightness  = (intensity.r + intensity.g + intensity.b) / 3.0f;
    std::copy_n(&intensity.x, 3, light.intensity);
    return light;
}
} // namespace
//@@ step 8

Carousel::Carousel()
    : App("Carousel", "A camera circling a floor under 1,024 lights: reservoirs reused from frame to frame")
{
    AddOption("step", "How far round the camera moves each frame, in degrees", step_);
    AddOption("turns", "Frames the camera turns for; then it stands still", turns_);
    AddOption("candidates", "Fresh candidate lights a pixel a frame", candidates_);
    AddOption("seed", "Mixed into every pixel's random numbers", seed_);
}

Result<void> Carousel::Setup()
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
//@@ step 9
        {"scene", [&] { return BuildScene(); }},
        {"buffers", [&] { return MakeBuffers(); }},
//@@ step 10
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 8
    });
}
//@@ step 9

Result<void> Carousel::BuildScene()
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

Result<void> Carousel::MakeBuffers()
{
//@@ step 10
    if (TargetWidth() != 3u * TargetHeight())
        return Failed(ErrorCode::InvalidArgument, "the width must be three times the height: three square panels");
    if (candidates_ == 0u)
        return Failed(ErrorCode::InvalidArgument, "--candidates must be at least 1");
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(TargetWidth(), TargetHeight())
                        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                        .SetDebugName("picture")
                        .Build(Device(), Allocator())
                        .MoveInto(picture_);
        !made)
        return made;

//@@ step 9
    std::vector<Light> lights;
    for (uint32_t i = 0; i < kLights; ++i)
        lights.push_back(MakeLight(i));
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Light>(lights),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "lights")
                        .MoveInto(lights_);
        !made)
        return made;
//@@ step 10

    const Camera first{};
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span(&first, 1), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                                          "camera")
                        .MoveInto(camera_);
        !made)
        return made;
//@@ step 12

    // Two reservoirs a pixel, Lesson 145's plan: this frame's, written, and last frame's, read. And the depth each
    // pixel's surface had, two parts the same way, for the reprojection's test.
    const VkExtent2D view{TargetHeight(), TargetHeight()};
    const PathTracing::ReservoirPlan plan = PathTracing::PlanReservoirBuffers(view);
    if (auto made = Resources::BufferBuilder()
                        .SetSize(plan.totalBytes)
                        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                        .SetMemory(GpuMemory::MemoryUsage::DeviceLocal)
                        .SetDebugName("reservoirs")
                        .Build(Device(), Allocator())
                        .MoveInto(reservoirs_);
        !made)
        return made;
    const uint64_t pixels = uint64_t{view.width} * view.height;
    if (auto made = Resources::BufferBuilder()
                        .SetSize(plan.buffers * pixels * sizeof(float))
                        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                        .SetMemory(GpuMemory::MemoryUsage::DeviceLocal)
                        .SetDebugName("depths")
                        .Build(Device(), Allocator())
                        .MoveInto(depths_);
        !made)
        return made;
    LogInfo() << LogCategory() << plan.buffers << " parts of " << pixels << " reservoirs, " << plan.totalBytes
              << " bytes" << End();
//@@ step 9
    return Ok();
}
//@@ step 10

Result<void> Carousel::MakePipeline()
{
//@@ step 10 until 12
    // The set: the camera, the picture, the scene and the lights.
//@@ step 12
    // The set: the camera, the picture, the scene, the lights, the reservoirs and the depths.
//@@ step 10
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, compute)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, compute)
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
//@@ step 12
                        .AddBinding(4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .AddBinding(5, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
//@@ step 10
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
//@@ step 10 until 12
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
//@@ step 12
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 3)
//@@ step 10
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, camera_->Handle(), 0u, sizeof(Camera), VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)
        .WriteImage(1, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteAccelerationStructure(2, scene_->Handle())
        .WriteBuffer(3, lights_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
//@@ step 12
        .WriteBuffer(4, reservoirs_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(5, depths_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
//@@ step 10
        .Update(Device(), set_);

    // One invocation a pixel of the view, the left panel; the shader writes all three panels.
    const Pipelines::DispatchSize local{kGroup, kGroup, 1u};
    groups_ = Pipelines::DispatchFor({TargetHeight(), TargetHeight(), 1u}, local);
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    if (const auto problems = Pipelines::ValidateDispatch(groups_, local, limits); !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << groups_.x << " x " << groups_.y << " groups of 8 x 8; " << candidates_
              << " fresh candidates a pixel a frame; " << step_ << " degrees a frame for " << turns_ << " frames"
              << End();

    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/carousel.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .Build(Device())
        .MoveInto(shade_);
}
//@@ step 8

Result<void> Carousel::ExecuteIteration(Frame& frame)
{
//@@ step 10
    // This frame's camera, and last frame's, which the reprojection follows back.
    const float     angle = glm::radians(static_cast<float>(std::min<uint64_t>(frame.Index(), turns_)) * step_);
    const glm::vec3 eye{kRadius * std::sin(angle), kHeight, kRadius * std::cos(angle)};
    const glm::mat4 viewProjection =
        Common::Perspective(glm::radians(kFovY), 1.0f, kNear, kFar) * Common::LookAt(eye, glm::vec3(0.0f));
    Camera camera{};
    camera.viewProjection         = viewProjection;
    camera.inverseViewProjection  = glm::inverse(viewProjection);
//@@ step 13
    camera.previousViewProjection = frame.Index() == 0u ? viewProjection : previousViewProjection_;
//@@ step 10
    camera.eye                    = glm::vec4(eye, 1.0f);
//@@ step 11
    camera.frame                  = static_cast<uint32_t>(frame.Index());
    camera.seed                   = seed_;
    camera.candidates             = candidates_;
//@@ step 13
    camera.hasHistory             = frame.Index() == 0u ? 0u : 1u;
//@@ step 10
    if (auto written = camera_->Write(std::as_bytes(std::span(&camera, 1))); !written)
        return written;
    if (auto flushed = camera_->Flush(); !flushed)
        return flushed;

//@@ step 8
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

//@@ step 8 until 10
    // For now the target is cleared to one dark grey, and left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &grey, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 12
    // Last frame's dispatch wrote the part this frame reads, and read the part it writes.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
//@@ step 10
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    shade_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, shade_->Layout(), 0, 1, &set_, 0, nullptr);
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
//@@ step 8
    vkEndCommandBuffer(cb);
//@@ step 13
    previousViewProjection_ = viewProjection;   // next frame's "last frame"
//@@ step 8
    return frame.Submit(cb);
}

} // namespace Apps
