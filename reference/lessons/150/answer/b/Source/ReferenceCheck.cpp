//@@ step 15
#include "ReferenceCheck.hpp"

//@@ step 16
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
//@@ step 15
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 16
#include <PathTracing/Reservoir.hpp>
//@@ step 20
#include <PathTracing/ReservoirValidation.hpp>
//@@ step 16
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <RayTracing/AccelerationInputs.hpp>
//@@ step 15
#include <Resources/Image.hpp>
//@@ step 16
#include <Sync/Sync.hpp>
//@@ step 15

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{
//@@ step 16

namespace
{
constexpr uint32_t kGroup       = 8u;    // check.comp's local size, 8 x 8
constexpr uint32_t kSampleBytes = 48u;   // check.comp's SamplePoint: the point, its normal, its light
constexpr uint32_t kSurfaceBytes = 32u;  // check.comp's Surface: the point and its normal
constexpr uint32_t kSumBytes    = 32u;   // check.comp's Sums: the reference's running sum and ReSTIR's
static_assert(sizeof(ReferenceCheck::Push) == 44u, "check.comp's push constants are 44 bytes");
static_assert(sizeof(PathTracing::GpuReservoir) == 16u, "check.comp's Header is Lesson 145's GpuReservoir");

// A column-major transform from its four columns: x, y and z axes, and the place.
glm::mat4 Columns(glm::vec3 x, glm::vec3 y, glm::vec3 z, glm::vec3 at)
{
    return glm::mat4(glm::vec4(x, 0.f), glm::vec4(y, 0.f), glm::vec4(z, 0.f), glm::vec4(at, 1.f));
}
} // namespace
//@@ step 15

ReferenceCheck::ReferenceCheck()
    : App("ReferenceCheck", "ReSTIR for indirect light checked against a reference, and its reservoirs by Lesson 149's rules")
{
    AddOption("seed", "Mixed into every pixel's random numbers", seed_);
    AddOption("neighbours", "Neighbours each pixel takes in", neighbours_);
    AddOption("samples", "The reference's bounces a pixel a frame", samples_);
}

Result<void> ReferenceCheck::Setup()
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
//@@ step 16
        {"scene", [&] { return BuildScene(); }},
        {"buffers", [&] { return MakeBuffers(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 15
    });
}
//@@ step 16

Result<void> ReferenceCheck::BuildScene()
{
    const VkBufferUsageFlags usage =
        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    const Common::Mesh square = Common::MakePlane(1.f, 1u);
    auto vertices = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(square.vertices), usage);
    if (!vertices)
        return vertices.GetError();
    auto indices = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(square.indices), usage);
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
    desc.vertexCount   = static_cast<uint32_t>(square.vertices.size());
    desc.vertexStride  = sizeof(Common::Vertex3D);
    desc.indexAddress  = *indexAddress;
    desc.indexCount    = static_cast<uint32_t>(square.indices.size());
    if (const auto problems = RayTracing::ValidateTriangles(desc); !problems.empty())
        return Failed(ErrorCode::InvalidArgument, "square: " + problems.front());
    const RayTracing::BlasGeometry triangles = RayTracing::DescribeTriangles(desc);
    if (auto built = RayTracing::BuildBottomLevel(Device(), Allocator(), SetupPool(), Functions(), std::span(&triangles, 1u),
                                                  "square")
                         .MoveInto(square_);
        !built)
        return built;

    // The five sides of the room, custom indices 0 to 4, and the lamp, 5. The glass ball is not in the scene: the
    // shader meets it by its own sums, and only camera rays do.
    std::vector<VkAccelerationStructureInstanceKHR> records;
    auto add = [&](const glm::mat4& place, uint32_t customIndex) {
        RayTracing::AsInstanceDesc instance;
        std::copy_n(glm::value_ptr(place), 16, instance.transform.begin());
        instance.customIndex = customIndex;
        instance.blas        = square_->Address();
        const auto record = RayTracing::MakeInstance(instance);
        if (record)
            records.push_back(*record);
        return record.has_value();
    };
    const glm::vec3 x{1.f, 0.f, 0.f}, y{0.f, 1.f, 0.f}, z{0.f, 0.f, 1.f};
    bool placed = add(Columns(2.f * x, y, 2.f * z, {0.f, 0.f, 0.f}), 0u);                   // floor, y = 0
    placed = placed && add(Columns(2.f * x, -y, 2.f * z, {0.f, 2.f, 0.f}), 1u);             // ceiling, y = 2
    placed = placed && add(Columns(2.f * x, z, 2.f * y, {0.f, 1.f, -1.f}), 2u);             // back wall, z = -1
    placed = placed && add(Columns(2.f * z, x, 2.f * y, {-1.f, 1.f, 0.f}), 3u);             // red wall, x = -1
    placed = placed && add(Columns(2.f * z, -x, 2.f * y, {1.f, 1.f, 0.f}), 4u);             // green wall, x = 1
    placed = placed && add(Columns(0.5f * x, -y, 0.5f * z, {0.f, 1.98f, 0.f}), kSurfaces);  // the lamp
    if (!placed)
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused an instance");
    return RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                     std::span<const VkAccelerationStructureInstanceKHR>(records), "room")
        .MoveInto(scene_);
}

Result<void> ReferenceCheck::MakeBuffers()
{
    if (TargetWidth() != 3u * TargetHeight())
        return Failed(ErrorCode::InvalidArgument, "the width must be three times the height: three square panels");
    if (TargetHeight() % kGroup != 0u)
        return Failed(ErrorCode::InvalidArgument, "the height must be a multiple of 8: each 8 x 8 group is a block of the "
                                                  "difference panel");
    if (samples_ == 0u)
        return Failed(ErrorCode::InvalidArgument, "--samples must be at least 1");
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(TargetWidth(), TargetHeight())
                        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                        .SetDebugName("picture")
                        .Build(Device(), Allocator())
                        .MoveInto(picture_);
        !made)
        return made;

    // Three parts of one reservoir a pixel, as in App A: part 0 this frame's after pass 0, parts 1 and 2 the frames'
    // results. Each reservoir in two halves: its 16-byte header, Lesson 145's GpuReservoir, which the CPU reads back
    // and checks, and its sample point beside it.
    const uint64_t pixels = uint64_t{TargetHeight()} * TargetHeight();
    auto buffer = [&](uint64_t bytes, GpuMemory::MemoryUsage memory, const char* name,
                      std::optional<Resources::Buffer>& out) {
        return Resources::BufferBuilder()
            .SetSize(bytes)
            .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
            .SetMemory(memory)
            .SetDebugName(name)
            .Build(Device(), Allocator())
            .MoveInto(out);
    };
    if (auto made = buffer(3u * pixels * sizeof(PathTracing::GpuReservoir), GpuMemory::MemoryUsage::HostCached, "headers",
                           headers_);
        !made)
        return made;
    if (auto made = buffer(3u * pixels * kSampleBytes, GpuMemory::MemoryUsage::DeviceLocal, "sample points", samplePoints_);
        !made)
        return made;
    if (auto made = buffer(pixels * kSurfaceBytes, GpuMemory::MemoryUsage::DeviceLocal, "surfaces", surfaces_); !made)
        return made;
    if (auto made = buffer(pixels * kSumBytes, GpuMemory::MemoryUsage::DeviceLocal, "sums", sums_); !made)
        return made;
    LogInfo() << LogCategory() << "3 parts of " << pixels << " reservoirs: headers of 16 bytes, sample points of "
              << kSampleBytes << "; the running sums" << End();
    return Ok();
}

Result<void> ReferenceCheck::MakePipeline()
{
    // The set: the picture, the scene, the headers, the sample points, the surfaces and the running sums.
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, compute)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .AddBinding(4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .AddBinding(5, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 4)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteAccelerationStructure(1, scene_->Handle())
        .WriteBuffer(2, headers_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(3, samplePoints_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(4, surfaces_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(5, sums_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);

    const Pipelines::DispatchSize local{kGroup, kGroup, 1u};
    groups_ = Pipelines::DispatchFor({TargetHeight(), TargetHeight(), 1u}, local);
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    if (const auto problems = Pipelines::ValidateDispatch(groups_, local, limits); !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << groups_.x << " x " << groups_.y << " groups of 8 x 8, two passes a frame; "
              << neighbours_ << " neighbours; the reference " << samples_ << " bounces a pixel a frame" << End();

    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/check.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push))
        .Build(Device())
        .MoveInto(shade_);
}
//@@ step 20

// Last frame's results, read back and checked by Lesson 149's ValidateReservoirs: the part frame - 1 wrote, every
// pixel's header. The framework waited on last frame's fence before this frame began, so the GPU is done with it.
Result<void> ReferenceCheck::CheckReservoirs(uint64_t frame, Push& push)
{
    if (frame == 0u)
        return Ok();   // nothing written yet: the tiles stay grey
    if (auto read = headers_->Invalidate(); !read)
        return read;
    const size_t pixels = size_t{TargetHeight()} * TargetHeight();
    const size_t part   = 1u + (frame - 1u) % 2u;
    const std::span<const PathTracing::GpuReservoir> written(
        static_cast<const PathTracing::GpuReservoir*>(headers_->MappedData()) + part * pixels, pixels);
    const PathTracing::ReservoirHealth health = PathTracing::ValidateReservoirs(written, kSurfaces, kCap);
    const uint64_t counts[5] = {health.notFinite, health.negative, health.lightOutOfRange, health.countOverCap,
                                health.weightWithoutCount};
    for (uint32_t i = 0; i < 5u; ++i)
        push.problems[i] = static_cast<uint32_t>(std::min<uint64_t>(counts[i], UINT32_MAX));
    push.checked = 1u;
    LogInfo() << LogCategory() << "frame " << frame - 1u << ": " << health.checked << " reservoirs checked, " << health.bad
              << " bad" << End();
    if (!health.Healthy())
        LogInfo() << LogCategory() << "the first bad one: pixel " << health.firstBad << "; not finite "
                  << health.notFinite << ", negative " << health.negative << ", on no surface " << health.lightOutOfRange
                  << ", over the cap " << health.countOverCap << ", W without a count " << health.weightWithoutCount
                  << End();
    return Ok();
}
//@@ step 15

Result<void> ReferenceCheck::ExecuteIteration(Frame& frame)
{
//@@ step 16
    Push push{0u, static_cast<uint32_t>(frame.Index()), seed_, neighbours_, samples_, 0u, {0u, 0u, 0u, 0u, 0u}};
//@@ step 20
    if (auto checked = CheckReservoirs(frame.Index(), push); !checked)
        return checked;

//@@ step 15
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

    // Last frame's passes wrote what this frame reads, and read what it writes.
    const auto storageBarrier = [&] {
        Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    };
    storageBarrier();
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    shade_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, shade_->Layout(), 0, 1, &set_, 0, nullptr);
    for (uint32_t pass = 0; pass < 2u; ++pass)
    {
        push.pass = pass;
        vkCmdPushConstants(cb, shade_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push), &push);
        vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
        storageBarrier();   // pass 1 reads what pass 0 wrote, at other pixels
    }
//@@ step 20
    // The headers are read on the CPU at the start of next frame: the shader's writes made visible to the host.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
//@@ step 16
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
//@@ step 15
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
