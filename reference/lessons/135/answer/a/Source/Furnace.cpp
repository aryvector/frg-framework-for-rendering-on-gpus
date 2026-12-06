//@@ step 8
#include "Furnace.hpp"

//@@ step 9
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
//@@ step 8
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 10
#include <PathTracing/PathTracer.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 9
#include <RayTracing/AccelerationInputs.hpp>
#include <Resources/Buffer.hpp>
//@@ step 8
#include <Resources/Image.hpp>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{
//@@ step 9

namespace
{
// The custom indices: what a ray hit. The masks: the furnace's rays see both, the sky's rays only the ball.
constexpr uint32_t kRoom = 0u, kBall = 1u;
constexpr uint8_t  kRoomMask = 0x01u, kBallMask = 0x02u;
constexpr float    kRoomRadius = 100.f;
//@@ step 10

// The light every surface of the furnace gives off: furnace.comp has the same three numbers.
constexpr RayTracing::Vec3 kEmission{0.11f, 0.13f, 0.15f};

constexpr uint32_t kGroup = 8u;   // furnace.comp's local size, 8 x 8
static_assert(sizeof(Furnace::Push) == 24u, "the shader's push block is 24 bytes");
//@@ step 9
} // namespace
//@@ step 8

Furnace::Furnace() : App("Furnace", "A banded ball in a furnace and in a sky: the rendering equation, path traced")
{
    AddOption("samples", "Paths a pixel", samples_);
    AddOption("max_bounces", "Bounces after the camera's ray", maxBounces_);
}

Result<void> Furnace::Setup()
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
//@@ step 10
        {"picture", [&] { return MakePicture(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 8
    });
}
//@@ step 9

Result<void> Furnace::BuildScene()
{
    // One mesh, a sphere of radius 1, in one bottom level. Its buffers are read only by the build: locals.
    const VkBufferUsageFlags usage =
        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    const Common::Mesh mesh = Common::MakeSphere(1.f, 64u, 32u);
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
        return Failed(ErrorCode::InvalidArgument, "sphere: " + problems.front());
    const RayTracing::BlasGeometry triangles = RayTracing::DescribeTriangles(desc);
    if (auto built = RayTracing::BuildBottomLevel(Device(), Allocator(), SetupPool(), Functions(), std::span(&triangles, 1u),
                                                  "sphere")
                         .MoveInto(sphere_);
        !built)
        return built;

    // Two instances of it: the room, the sphere scaled by 100, seen from inside; the ball, as it is, at the centre.
    std::vector<VkAccelerationStructureInstanceKHR> records;
    auto add = [&](const glm::mat4& place, uint32_t customIndex, uint8_t mask) {
        RayTracing::AsInstanceDesc instance;
        std::copy_n(glm::value_ptr(place), 16, instance.transform.begin());   // column by column, as glm keeps it
        instance.customIndex = customIndex;
        instance.mask        = mask;
        instance.blas        = sphere_->Address();
        const auto record = RayTracing::MakeInstance(instance);
        if (record)
            records.push_back(*record);
        return record.has_value();
    };
    if (!add(glm::scale(glm::mat4(1.f), glm::vec3{kRoomRadius}), kRoom, kRoomMask))
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused the room");
    if (!add(glm::mat4(1.f), kBall, kBallMask))
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused the ball");
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                               std::span<const VkAccelerationStructureInstanceKHR>(records), "scene")
                         .MoveInto(scene_);
        !built)
        return built;
    LogInfo() << LogCategory() << "the scene: a room of radius " << kRoomRadius << " round a ball of radius 1, a top level of "
              << scene_->Size() << " bytes" << End();
    return Ok();
}
//@@ step 10

Result<void> Furnace::MakePicture()
{
    // The picture: furnace.comp writes it, the frame blits it onto the target. With --window the target is a swapchain
    // image, which the framework makes for drawing and copying, not for storage.
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}

Result<void> Furnace::MakePipeline()
{
    // The set: the picture at binding 0, the scene at binding 1.
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, compute)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteAccelerationStructure(1, scene_->Handle())
        .Update(Device(), set_);

    // Lesson 134's plan: one invocation a pixel, the groups rounded up, and the most rays a frame can trace.
    const PathTracing::PathTracerPlan plan =
        PathTracing::PlanPathTracer({TargetWidth(), TargetHeight()}, samples_, maxBounces_, {kGroup, kGroup, 1u});
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    if (const auto problems = Pipelines::ValidateDispatch(plan.groups, {kGroup, kGroup, 1u}, limits); !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    groups_ = plan.groups;
    LogInfo() << LogCategory() << "the plan: " << plan.groups.x << " x " << plan.groups.y << " groups of 8 x 8, at most "
              << plan.maxRaysPerFrame << " rays a frame" << End();

    // Lesson 134's furnace: every surface gives off kEmission and reflects all of it, so a path of maxBounces
    // bounces brings back kEmission x (maxBounces + 1). The shader paints it under the furnace, beside its own.
    const RayTracing::Vec3 answer = PathTracing::FurnaceRadiance(kEmission, {1.f, 1.f, 1.f}, maxBounces_);
    push_ = {{answer[0], answer[1], answer[2], 1.f}, maxBounces_, samples_};
    LogInfo() << LogCategory() << "the furnace's answer: " << answer[0] << " " << answer[1] << " " << answer[2] << End();

    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/furnace.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push))
        .Build(Device())
        .MoveInto(trace_);
}
//@@ step 8

Result<void> Furnace::ExecuteIteration(Frame& frame)
{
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
//@@ step 10

    // The picture, traced: one invocation a pixel.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    trace_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, trace_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, trace_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push), &push_);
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
//@@ step 8

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
