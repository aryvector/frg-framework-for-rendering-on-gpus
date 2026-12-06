//@@ step 8
#include "BounceRoom.hpp"

//@@ step 9
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
//@@ step 8
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 10
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 9
#include <RayTracing/AccelerationInputs.hpp>
//@@ step 8
#include <Resources/Image.hpp>
//@@ step 10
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
constexpr uint32_t kGroup = 8u;                    // room.comp's local size, 8 x 8
//@@ step 9
constexpr uint32_t kReservoirBytes = 48u;          // room.comp's StoredReservoir
constexpr uint32_t kSurfaceBytes = 48u;            // room.comp's Surface: point, normal and what it is, direct light
//@@ step 10
static_assert(sizeof(BounceRoom::Push) == 20u, "room.comp's push constants are 20 bytes");

//@@ step 9
// A column-major transform from its four columns: x, y and z axes, and the place.
glm::mat4 Columns(glm::vec3 x, glm::vec3 y, glm::vec3 z, glm::vec3 at)
{
    return glm::mat4(glm::vec4(x, 0.f), glm::vec4(y, 0.f), glm::vec4(z, 0.f), glm::vec4(at, 1.f));
}
} // namespace

//@@ step 8
BounceRoom::BounceRoom()
    : App("BounceRoom", "A room lit by one lamp: the light that bounced once, found by ReSTIR for indirect light")
{
    AddOption("seed", "Mixed into every pixel's random numbers", seed_);
    AddOption("candidates", "Points on the lamp each pixel's direct-light reservoir is offered", candidates_);
    AddOption("neighbours", "Neighbours each pixel takes in, in the right panel", neighbours_);
}

Result<void> BounceRoom::Setup()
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
Result<void> BounceRoom::BuildScene()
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
    if (auto built = bottom(Common::MakePlane(1.f, 1u), "square", square_); !built)
        return built;
    if (auto built = bottom(Common::MakeCube(1.f), "cube", cube_); !built)
        return built;

    // Each instance's custom index says what it is: room.comp's table gives its normal and its colour.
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
    const glm::vec3 x{1.f, 0.f, 0.f}, y{0.f, 1.f, 0.f}, z{0.f, 0.f, 1.f};
    bool placed = add(Columns(2.f * x, y, 2.f * z, {0.f, 0.f, 0.f}), 0u, *square_);          // floor, y = 0
    placed = placed && add(Columns(2.f * x, -y, 2.f * z, {0.f, 2.f, 0.f}), 1u, *square_);    // ceiling, y = 2
    placed = placed && add(Columns(2.f * x, z, 2.f * y, {0.f, 1.f, -1.f}), 2u, *square_);    // back wall, z = -1
    placed = placed && add(Columns(2.f * z, x, 2.f * y, {-1.f, 1.f, 0.f}), 3u, *square_);   // red wall, x = -1
    placed = placed && add(Columns(2.f * z, -x, 2.f * y, {1.f, 1.f, 0.f}), 4u, *square_);   // green wall, x = 1
    placed = placed && add(Columns(0.6f * x, 1.2f * y, 0.6f * z, {-0.4f, 0.6f, -0.35f}), 5u, *cube_);   // the box
    placed = placed && add(Columns(0.5f * x, -y, 0.5f * z, {0.f, 1.98f, 0.f}), 6u, *square_);  // the lamp
    if (!placed)
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused an instance");
    return RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                     std::span<const VkAccelerationStructureInstanceKHR>(records), "room")
        .MoveInto(scene_);
}

Result<void> BounceRoom::MakeBuffers()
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
    // Three parts of one reservoir a pixel: part 0, this frame's after pass 0; parts 1 and 2, the frames' results,
    // frame f writing part 1 + f % 2 and reading the other, which frame f - 1 wrote.
    const uint64_t pixels = uint64_t{TargetHeight()} * TargetHeight();
    if (auto made = Resources::BufferBuilder()
                        .SetSize(3u * pixels * kReservoirBytes)
                        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                        .SetMemory(GpuMemory::MemoryUsage::DeviceLocal)
                        .SetDebugName("reservoirs")
                        .Build(Device(), Allocator())
                        .MoveInto(reservoirs_);
        !made)
        return made;
    if (auto made = Resources::BufferBuilder()
                        .SetSize(pixels * kSurfaceBytes)
                        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                        .SetMemory(GpuMemory::MemoryUsage::DeviceLocal)
                        .SetDebugName("surfaces")
                        .Build(Device(), Allocator())
                        .MoveInto(surfaces_);
        !made)
        return made;
    LogInfo() << LogCategory() << "3 parts of " << pixels << " reservoirs of " << kReservoirBytes << " bytes; "
              << pixels << " surfaces" << End();
    return Ok();
}

//@@ step 10
Result<void> BounceRoom::MakePipeline()
{
    // The set: the picture, the scene, the reservoirs and the surfaces.
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, compute)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteAccelerationStructure(1, scene_->Handle())
        .WriteBuffer(2, reservoirs_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(3, surfaces_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);

    // One invocation a pixel of the view, the left panel; the shader writes all three panels.
    const Pipelines::DispatchSize local{kGroup, kGroup, 1u};
    groups_ = Pipelines::DispatchFor({TargetHeight(), TargetHeight(), 1u}, local);
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    if (const auto problems = Pipelines::ValidateDispatch(groups_, local, limits); !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << groups_.x << " x " << groups_.y << " groups of 8 x 8, two passes a frame; "
              << candidates_ << " points on the lamp, " << neighbours_ << " neighbours" << End();

    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/room.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push))
        .Build(Device())
        .MoveInto(shade_);
}

//@@ step 8
Result<void> BounceRoom::ExecuteIteration(Frame& frame)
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
        const Push push{pass, static_cast<uint32_t>(frame.Index()), seed_, candidates_, neighbours_};
        vkCmdPushConstants(cb, shade_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push), &push);
        vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
        storageBarrier();   // pass 1 reads what pass 0 wrote, at other pixels
    }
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
    return frame.Submit(cb);
}

} // namespace Apps
