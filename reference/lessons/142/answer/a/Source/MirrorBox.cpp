//@@ step 9
#include "MirrorBox.hpp"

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
// The box, -1 to 1 on every axis: six faces of four corners each, every face's corners in order round it, the faces
// in the order mirrors.comp keeps their normals and colours: floor, ceiling, left, right, back, front.
constexpr std::array<glm::vec3, 24> kCorners{
    glm::vec3{-1, -1, -1}, glm::vec3{1, -1, -1}, glm::vec3{1, -1, 1},  glm::vec3{-1, -1, 1},    // floor, y = -1
    glm::vec3{-1, 1, -1},  glm::vec3{1, 1, -1},  glm::vec3{1, 1, 1},   glm::vec3{-1, 1, 1},     // ceiling, y = 1
    glm::vec3{-1, -1, -1}, glm::vec3{-1, 1, -1}, glm::vec3{-1, 1, 1},  glm::vec3{-1, -1, 1},    // left, x = -1
    glm::vec3{1, -1, -1},  glm::vec3{1, 1, -1},  glm::vec3{1, 1, 1},   glm::vec3{1, -1, 1},     // right, x = 1
    glm::vec3{-1, -1, -1}, glm::vec3{1, -1, -1}, glm::vec3{1, 1, -1},  glm::vec3{-1, 1, -1},    // back, z = -1
    glm::vec3{-1, -1, 1},  glm::vec3{1, -1, 1},  glm::vec3{1, 1, 1},   glm::vec3{-1, 1, 1}};    // front, z = 1

// The light: a ball, custom index 1 (the box is 0); mirrors.comp has the same centre and radius.
constexpr glm::vec3 kLightAt{0.3f, 0.45f, -0.35f};
constexpr float     kLightRadius = 0.18f;
//@@ step 14

// The camera, as mirrors.comp has it, for the accumulation's key: where it looks from and to, and its angle of view.
constexpr glm::vec3 kEye{0.f, -0.1f, 0.92f}, kLookAt{0.f, -0.1f, -1.f};
constexpr float     kFieldOfView = 90.f;   // degrees, top to bottom of a panel
constexpr uint32_t  kSureWalls   = 3u;     // the left panel's limit, and the right panel's walls before the roulette
//@@ step 11

constexpr uint32_t kGroup = 8u;   // mirrors.comp's local size, 8 x 8
static_assert(sizeof(MirrorBox::Push) == 16u, "the shader's push block is 16 bytes");
//@@ step 10
} // namespace
//@@ step 9

MirrorBox::MirrorBox() : App("MirrorBox", "Deep bounces in a mirror box: stopped after three walls, and Russian roulette")
{
    AddOption("samples", "Paths a pixel in each frame", samples_);
    AddOption("seed", "Mixed into every pixel's random numbers", seed_);
}

Result<void> MirrorBox::Setup()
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
        {"pictures", [&] { return MakePictures(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 9
    });
}
//@@ step 10

Result<void> MirrorBox::BuildScene()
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

    // The box: face f is triangles 2f and 2f + 1, corners 4f + 0, 1, 2 and 4f + 0, 2, 3.
    Common::Mesh box;
    for (const glm::vec3& corner : kCorners)
        box.vertices.push_back(Common::Vertex3D{corner});
    for (uint32_t f = 0; f < 6u; ++f)
        for (const uint32_t k : {0u, 1u, 2u, 0u, 2u, 3u})
            box.indices.push_back(4u * f + k);
    if (auto built = bottom(box, "box", box_); !built)
        return built;
    if (auto built = bottom(Common::MakeSphere(1.f, 32u, 16u), "ball", ball_); !built)
        return built;

    // Two instances: the box as it is, custom index 0; the ball scaled to the light and moved to it, custom index 1.
    const glm::mat4 one(1.f);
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
    const bool placed = add(one, 0u, *box_) &&
                        add(glm::scale(glm::translate(one, kLightAt), glm::vec3(kLightRadius)), 1u, *ball_);
    if (!placed)
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused an instance");
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                               std::span<const VkAccelerationStructureInstanceKHR>(records), "scene")
                         .MoveInto(scene_);
        !built)
        return built;
    LogInfo() << LogCategory() << "the scene: a box of " << box.indices.size() / 3u << " triangles and a light, a top level of "
              << scene_->Size() << " bytes" << End();
    return Ok();
}
//@@ step 11

Result<void> MirrorBox::MakePictures()
{
    if (TargetWidth() != 2u * TargetHeight())
        return Failed(ErrorCode::InvalidArgument, "the width must be twice the height: two square panels");
    if (samples_ == 0u)
        return Failed(ErrorCode::InvalidArgument, "--samples must be at least 1");
    // The picture: mirrors.comp writes it, the frame blits it onto the target.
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
    // The average: every pixel's running mean, kept from frame to frame in 32-bit floats.
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R32G32B32A32_SFLOAT)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT)
        .SetDebugName("average")
        .Build(Device(), Allocator())
        .MoveInto(average_);
//@@ step 11
}

Result<void> MirrorBox::MakePipeline()
{
//@@ step 11 until 14
    // The set: the picture at binding 0, the scene at 2 (binding 1 is for Step 14's average).
//@@ step 14
    // The set: the picture at binding 0, the average at 1, the scene at 2.
//@@ step 11
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
//@@ step 14
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
//@@ step 11
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, compute)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
//@@ step 11 until 14
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
//@@ step 14
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 2)
//@@ step 11
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
//@@ step 14
        .WriteImage(1, average_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
//@@ step 11
        .WriteAccelerationStructure(2, scene_->Handle())
        .Update(Device(), set_);

    // One invocation a pixel, the groups rounded up (Lesson 55).
    const Pipelines::DispatchSize local{kGroup, kGroup, 1u};
    groups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, local);
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    if (const auto problems = Pipelines::ValidateDispatch(groups_, local, limits); !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << groups_.x << " x " << groups_.y << " groups of 8 x 8; " << samples_
              << " paths a pixel a frame" << End();

    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/mirrors.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push))
        .Build(Device())
        .MoveInto(trace_);
}
//@@ step 9

Result<void> MirrorBox::ExecuteIteration(Frame& frame)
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

    // For now every frame draws the same picture on its own: frame 0's numbers, weight 1 (Step 14 averages).
    const Push push{samples_, seed_, 0u, 1.f};
//@@ step 14

    // This frame's share of the average: the key says what the picture is; while it holds, the frames add up.
    PathTracing::AccumulationKey key;
    const glm::mat4 viewProjection = glm::perspective(glm::radians(kFieldOfView), 1.f, 0.01f, 10.f) *
                                     glm::lookAt(kEye, kLookAt, glm::vec3{0.f, 1.f, 0.f});
    std::copy_n(glm::value_ptr(viewProjection), 16, key.viewProjection.begin());
    key.extent     = {TargetWidth(), TargetHeight()};
    key.maxBounces = kSureWalls;
    const PathTracing::AccumulationStep step = PathTracing::NextAccumulationFrame(accumulated_, key, samples_);
    const Push push{samples_, seed_, static_cast<uint32_t>(frame.Index()), step.weight};

    // The average: a reset starts it, so what the image held does not matter; every later frame reads what the frame
    // before wrote.
    const VkPipelineStageFlags2 shader = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    if (step.reset)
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
