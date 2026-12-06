//@@ step 9
#include "SmallLamp.hpp"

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
#include <Resources/Buffer.hpp>
//@@ step 9
#include <Resources/Image.hpp>
//@@ step 14
#include <Sync/Sync.hpp>
//@@ step 9

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{
//@@ step 10

namespace
{
// The custom indices: what a ray hit. box.comp has the same numbers.
constexpr uint32_t kFloor = 0u, kCeiling = 1u, kBack = 2u, kLeft = 3u, kRight = 4u, kLamp = 5u, kBigBall = 6u,
                   kSmallBall = 7u;
constexpr float kLampHeight = 1.98f;   // just under the ceiling, at 2
constexpr float kLampSide   = 0.4f;
//@@ step 11

constexpr uint32_t kGroup = 8u;   // box.comp's local size, 8 x 8
static_assert(sizeof(SmallLamp::Push) == 24u, "the shader's push block is 24 bytes");
//@@ step 10
} // namespace
//@@ step 9

SmallLamp::SmallLamp() : App("SmallLamp", "A Cornell box with a small lamp: brute force against next event estimation")
{
    AddOption("samples", "Paths a pixel a frame", samples_);
    AddOption("bounces", "Bounces a path at most, after the preview", bounces_);
    AddOption("preview_frames", "The first frames, drawn with direct light only", previewFrames_);
    AddOption("seed", "Mixed into every pixel's random numbers", seed_);
}

Result<void> SmallLamp::Setup()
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
//@@ step 11
        {"images", [&] { return MakeImages(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 9
    });
}
//@@ step 10

Result<void> SmallLamp::BuildScene()
{
    // One bottom level a mesh. Its buffers are read only by the build: locals of the lambda.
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
    // Two meshes: a square 2 wide facing +y, for the five walls and the lamp, and a ball of radius 1.
    if (auto built = bottom(Common::MakePlane(2.f, 1u), "square", square_); !built)
        return built;
    if (auto built = bottom(Common::MakeSphere(1.f, 64u, 32u), "ball", ball_); !built)
        return built;

    // Eight instances, each placed by its own transform and told apart by its custom index.
    const glm::mat4 one(1.f);
    const glm::vec3 xAxis{1.f, 0.f, 0.f}, zAxis{0.f, 0.f, 1.f};
    const float     quarter = glm::half_pi<float>();
    std::vector<VkAccelerationStructureInstanceKHR> records;
    auto add = [&](const glm::mat4& place, uint32_t customIndex, const RayTracing::AccelerationStructure& blas) {
        RayTracing::AsInstanceDesc instance;
        std::copy_n(glm::value_ptr(place), 16, instance.transform.begin());   // column by column, as glm keeps it
        instance.customIndex = customIndex;
        instance.blas        = blas.Address();
        const auto record = RayTracing::MakeInstance(instance);
        if (record)
            records.push_back(*record);
        return record.has_value();
    };
    const bool placed =
        add(one, kFloor, *square_) &&
        add(glm::rotate(glm::translate(one, {0.f, 2.f, 0.f}), 2.f * quarter, xAxis), kCeiling, *square_) &&
        add(glm::rotate(glm::translate(one, {0.f, 1.f, -1.f}), quarter, xAxis), kBack, *square_) &&
        add(glm::rotate(glm::translate(one, {-1.f, 1.f, 0.f}), -quarter, zAxis), kLeft, *square_) &&
        add(glm::rotate(glm::translate(one, {1.f, 1.f, 0.f}), quarter, zAxis), kRight, *square_) &&
        add(glm::scale(glm::translate(one, {0.f, kLampHeight, 0.f}), glm::vec3(kLampSide / 2.f)), kLamp, *square_) &&
        add(glm::scale(glm::translate(one, {-0.4f, 0.45f, -0.35f}), glm::vec3(0.45f)), kBigBall, *ball_) &&
        add(glm::scale(glm::translate(one, {0.45f, 0.3f, 0.35f}), glm::vec3(0.3f)), kSmallBall, *ball_);
    if (!placed)
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused an instance");
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                               std::span<const VkAccelerationStructureInstanceKHR>(records), "scene")
                         .MoveInto(scene_);
        !built)
        return built;
    LogInfo() << LogCategory() << "the box: " << records.size() << " instances, a lamp " << kLampSide
              << " square at height " << kLampHeight << ", a top level of " << scene_->Size() << " bytes" << End();
    return Ok();
}
//@@ step 11

Result<void> SmallLamp::MakeImages()
{
    if (TargetWidth() != 2u * TargetHeight())
        return Failed(ErrorCode::InvalidArgument, "the width must be twice the height: two square views");
    if (samples_ == 0u || bounces_ == 0u)
        return Failed(ErrorCode::InvalidArgument, "--samples and --bounces must be at least 1");
    // The picture: box.comp writes it, the frame blits it onto the target.
//@@ step 11 until 14
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
//@@ step 14
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(TargetWidth(), TargetHeight())
                        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                        .SetDebugName("picture")
                        .Build(Device(), Allocator())
                        .MoveInto(picture_);
        !made)
        return made;
    // The average: each pixel's running mean, kept from frame to frame in 32-bit floats (Lesson 138).
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R32G32B32A32_SFLOAT)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT)
        .SetDebugName("average")
        .Build(Device(), Allocator())
        .MoveInto(average_);
//@@ step 11
}

Result<void> SmallLamp::MakePipeline()
{
//@@ step 11 until 14
    // The set: the picture at binding 0, the scene at 2 (binding 1 is for Step 14's average).
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, compute)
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
        .WriteAccelerationStructure(2, scene_->Handle())
        .Update(Device(), set_);
//@@ step 14
    // The set: the picture at binding 0, the average at 1, the scene at 2.
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, compute)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 2)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteImage(1, average_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteAccelerationStructure(2, scene_->Handle())
        .Update(Device(), set_);
//@@ step 11

    // One invocation a pixel, the groups rounded up (Lesson 55).
    const Pipelines::DispatchSize local{kGroup, kGroup, 1u};
    groups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, local);
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    if (const auto problems = Pipelines::ValidateDispatch(groups_, local, limits); !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << groups_.x << " x " << groups_.y << " groups of 8 x 8; " << samples_
              << " paths a pixel a frame, " << bounces_ << " bounces after " << previewFrames_ << " preview frames"
              << End();

    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/box.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push))
        .Build(Device())
        .MoveInto(trace_);
}
//@@ step 9

Result<void> SmallLamp::ExecuteIteration(Frame& frame)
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
//@@ step 11 until 14

    // For now every frame stands alone, with every bounce: Step 14 averages the frames.
    const Push push{static_cast<uint32_t>(frame.Index()), seed_, samples_, bounces_, 1.f, 1u};
//@@ step 14

    // What this frame's picture is: the preview frames trace direct light only, the rest full paths. A key that
    // differs from the average's throws the average away (Lesson 138).
    const uint32_t bounces = frame.Index() < previewFrames_ ? 1u : bounces_;
    PathTracing::AccumulationKey key;
    key.extent     = {TargetWidth(), TargetHeight()};
    key.maxBounces = bounces;
    const PathTracing::AccumulationStep step = PathTracing::NextAccumulationFrame(accumulated_, key, samples_);
    const Push push{static_cast<uint32_t>(frame.Index()), seed_, samples_, bounces, step.weight, step.reset ? 1u : 0u};
    if (step.reset)
        LogInfo() << LogCategory() << "frame " << frame.Index() << ": the average starts over, " << bounces
                  << (bounces == 1u ? " bounce" : " bounces") << End();

    // The average: the first frame takes it from UNDEFINED, whatever it held; every later frame reads what the frame
    // before wrote.
    const VkPipelineStageFlags2 shader = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    if (frame.Index() == 0u)
        Resources::TransitionImage(cb, average_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                   VK_IMAGE_LAYOUT_GENERAL);
    else
        Sync::RecordMemoryBarrier(cb, shader, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, shader,
                                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
//@@ step 11

    // The paths: one invocation a pixel.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    trace_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, trace_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, trace_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push), &push);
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
//@@ step 9

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
