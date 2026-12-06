//@@ step 8
#include "Mirrors.hpp"

//@@ step 9
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
//@@ step 8
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 9
#include <RayTracing/AccelerationInputs.hpp>
//@@ step 10
#include <RayTracing/RtPipelineBuilder.hpp>
//@@ step 11
#include <RayTracing/ShaderBindingTable.hpp>
//@@ step 8

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 8 until 11
// Until the trace draws the picture, the target is cleared to the sky's colour at the horizon.
constexpr VkClearColorValue kHorizon{{0.92f, 0.86f, 0.78f, 1.f}};
//@@ step 9
// The custom indices: the floor 0, the balls 1 to 4 (chrome, gold, copper, black glass: the mirror shader's F0 of each).
constexpr uint32_t kFloor = 0u;

// The binding table offsets: which hit record each instance's rays run. The pipeline chooses by them.
constexpr uint32_t kFloorRecord = 0u, kMirrorRecord = 1u;
//@@ step 10

// The groups, in the order they are added.
constexpr uint32_t kRaygenGroup = 0u, kSkyGroup = 1u, kFloorGroup = 2u, kMirrorGroup = 3u;
//@@ step 11
constexpr uint32_t kGroups = 4u;
//@@ step 9

// One ball: its centre and its radius.
struct BallDesc final
{
    float x, y, z, radius;
};
constexpr BallDesc kBalls[] = {
    {0.f, 0.7f, 0.f, 0.7f}, {-1.55f, 0.5f, 0.75f, 0.5f}, {1.5f, 0.45f, 0.85f, 0.45f}, {0.7f, 0.42f, 1.75f, 0.42f}};
//@@ step 8
} // namespace

Mirrors::Mirrors() : App("Mirrors", "Four mirror balls over a polished checkerboard, by a ray tracing pipeline")
{
    AddOption("bounces", "How many mirror rays one camera ray may lead to, one after another (0 to the GPU's limit less 1)",
              bounces_);
}

Result<void> Mirrors::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations()
                 .RequireExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)
                 .RequireExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)
                 .RequireExtension(VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME)
                 .Require(&VkPhysicalDeviceAccelerationStructureFeaturesKHR::accelerationStructure)
                 .Require(&VkPhysicalDeviceRayTracingPipelineFeaturesKHR::rayTracingPipeline)
                 .Require(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress);
             return CreateDevice(std::move(features));
         }},
        {"bounces", [&] { return CheckBounces(); }},
//@@ step 9
        {"scene", [&] { return BuildScene(); }},
//@@ step 10
        {"resources", [&] { return MakeResources(); }},
        {"ray tracing pipeline", [&] { return MakePipeline(); }},
//@@ step 11
        {"binding table", [&] { return MakeTable(); }},
//@@ step 8
    });
}

// A camera ray is level 1 of the recursion; each mirror ray traced from a hit shader one more. --bounces mirror rays
// need a pipeline of bounces + 1 levels, which the GPU must allow.
Result<void> Mirrors::CheckBounces()
{
    VkPhysicalDeviceRayTracingPipelinePropertiesKHR rt{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR};
    VkPhysicalDeviceProperties2                     properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &rt};
    vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);
    if (bounces_ + 1u > rt.maxRayRecursionDepth)
        return Failed(ErrorCode::InvalidArgument, "--bounces " + std::to_string(bounces_) + " needs a recursion depth of " +
                                                      std::to_string(bounces_ + 1u) + "; this GPU allows " +
                                                      std::to_string(rt.maxRayRecursionDepth));
    LogInfo() << LogCategory() << "bounces: " << bounces_ << ", a recursion depth of " << bounces_ + 1u << " of the "
              << rt.maxRayRecursionDepth << " this GPU allows" << End();
    return Ok();
}
//@@ step 9

Result<void> Mirrors::BuildScene()
{
    auto bottom = [&](const Common::Mesh& mesh, const char* name,
                      std::optional<RayTracing::AccelerationStructure>& out) -> Result<void> {
        const VkBufferUsageFlags usage =
            VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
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
    if (auto built = bottom(Common::MakePlane(1.f, 1u), "floor", floor_); !built)
        return built;
    if (auto built = bottom(Common::MakeSphere(1.f, 64u, 32u), "ball", ball_); !built)
        return built;

    // Each instance: its place, the custom index its hit shader reads, the binding table offset the pipeline reads.
    std::vector<VkAccelerationStructureInstanceKHR> records;
    auto add = [&](const glm::mat4& place, uint32_t customIndex, uint32_t record,
                   const RayTracing::AccelerationStructure& mesh) -> Result<void> {
        RayTracing::AsInstanceDesc desc;
        std::copy_n(glm::value_ptr(place), 16, desc.transform.begin());
        desc.customIndex = customIndex;
        desc.sbtOffset   = record;
        desc.blas        = mesh.Address();
        const auto made = RayTracing::MakeInstance(desc);
        if (!made)
            return Failed(ErrorCode::InvalidArgument, "MakeInstance refused an instance");
        records.push_back(*made);
        return Ok();
    };
    const glm::mat4 one(1.f);
    if (auto added = add(glm::scale(one, glm::vec3{40.f}), kFloor, kFloorRecord, *floor_); !added)
        return added;
    for (uint32_t k = 0u; k < std::size(kBalls); ++k)
    {
        const BallDesc& b = kBalls[k];
        const glm::mat4 place = glm::translate(one, {b.x, b.y, b.z}) * glm::scale(one, glm::vec3{b.radius});
        if (auto added = add(place, k + 1u, kMirrorRecord, *ball_); !added)
            return added;
    }
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                               std::span<const VkAccelerationStructureInstanceKHR>(records), "scene")
                         .MoveInto(scene_);
        !built)
        return built;
    LogInfo() << LogCategory() << "the scene: a floor and " << std::size(kBalls) << " mirror balls, a top level of "
              << scene_->Size() << " bytes" << End();
    return Ok();
}
//@@ step 10

Result<void> Mirrors::MakeResources()
{
    // The picture the trace writes: storage for the ray generation shader, a transfer source for the blit.
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(TargetWidth(), TargetHeight())
                        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                        .SetDebugName("picture")
                        .Build(Device(), Allocator())
                        .MoveInto(picture_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR,
                                    VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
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
        .WriteAccelerationStructure(0, scene_->Handle())
        .WriteImage(1, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Mirrors::MakePipeline()
{
    RayTracing::RtPipelineBuilder rt;
    const uint32_t camera = rt.AddShader(ShaderPath("Shaders/camera.rgen"));
    const uint32_t sky    = rt.AddShader(ShaderPath("Shaders/sky.rmiss"));
    const uint32_t floor  = rt.AddShader(ShaderPath("Shaders/floor.rchit"));
    const uint32_t mirror = rt.AddShader(ShaderPath("Shaders/mirror.rchit"));
    rt.AddGeneralGroup(camera);       // group 0, kRaygenGroup
    rt.AddGeneralGroup(sky);          // group 1, kSkyGroup: miss index 0
    rt.AddTriangleHitGroup(floor);    // group 2, kFloorGroup: hit record 0
    rt.AddTriangleHitGroup(mirror);   // group 3, kMirrorGroup: hit record 1
    // The camera's ray is level 1; each mirror ray one more.
    return rt.SetMaxRecursionDepth(bounces_ + 1u)
        .AddDescriptorSetLayout(setLayout_->Handle())
        .AddPushConstantRange(VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, 0u, sizeof(uint32_t))
        .Build(Device())
        .MoveInto(pipeline_);
}
//@@ step 11

Result<void> Mirrors::MakeTable()
{
    // Lesson 123's table: one ray generation record, one miss record, two hit records, laid out by the device's limits.
    const RayTracing::SbtLimits limits = RayTracing::QuerySbtLimits(Device().PhysicalHandle());
    const RayTracing::SbtLayout layout = RayTracing::PlanSbt(limits, 1u, 2u, 0u);
    std::vector<std::byte> handles(kGroups * limits.handleSize);
    Result<void> called = Core::Call("vkGetRayTracingShaderGroupHandlesKHR", [&] {
        return Functions().vkGetRayTracingShaderGroupHandlesKHR(Device().Handle(), pipeline_->Handle(), 0u, kGroups,
                                                                handles.size(), handles.data());
    });
    if (!called)
        return called;
    // The buffer: baseAlignment more bytes than the table, so that its start can be moved up to a multiple of it.
    if (auto made = Resources::BufferBuilder()
                        .SetSize(layout.totalSize + limits.baseAlignment)
                        .AddUsage(VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                        .SetMemory(GpuMemory::MemoryUsage::HostVisible)
                        .SetDebugName("binding table")
                        .Build(Device(), Allocator())
                        .MoveInto(table_);
        !made)
        return made;
    auto address = table_->DeviceAddress();
    if (!address)
        return address.GetError();
    const VkDeviceAddress start = RayTracing::AlignUp(*address, limits.baseAlignment);
    if (const auto problems = RayTracing::ValidateSbt(layout, limits, start); !problems.empty())
        return Failed(ErrorCode::InvalidArgument, problems.front());
    const uint32_t miss[] = {kSkyGroup};
    const uint32_t hit[]  = {kFloorGroup, kMirrorGroup};
    const std::span<std::byte> table(static_cast<std::byte*>(table_->MappedData()) + (start - *address), layout.totalSize);
    if (!RayTracing::FillSbt(table, layout, limits, handles, kRaygenGroup, miss, hit, {}))
        return Failed(ErrorCode::InvalidArgument, "FillSbt refused the table");
    if (auto flushed = table_->Flush(); !flushed)
        return flushed;
    raygenRegion_   = RayTracing::StridedRegion(layout.raygen, start);
    missRegion_     = RayTracing::StridedRegion(layout.miss, start);
    hitRegion_      = RayTracing::StridedRegion(layout.hit, start);
    callableRegion_ = RayTracing::StridedRegion(layout.callable, start);
    LogInfo() << LogCategory() << "the binding table: " << layout.totalSize << " bytes; the miss record at "
              << layout.miss.offset << ", hit records at " << layout.hit.offset << ", " << layout.hit.stride
              << " bytes apart" << End();
    return Ok();
}
//@@ step 8

Result<void> Mirrors::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 11

    // 1. The trace: one camera ray a pixel; the hit shaders trace the mirror rays.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    pipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, pipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, pipeline_->Layout(), VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, 0u, sizeof(uint32_t), &bounces_);
    Functions().vkCmdTraceRaysKHR(cb, &raygenRegion_, &missRegion_, &hitRegion_, &callableRegion_, TargetWidth(),
                                  TargetHeight(), 1u);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 8

//@@ step 8 until 11
    // The target: cleared to the horizon's colour, then left as the framework expects.
//@@ step 11
    // 2. The picture onto the target, pixel for pixel, which is then left as the framework expects.
//@@ step 8
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//@@ step 8 until 11
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kHorizon, 1u, &all);
//@@ step 11
    const VkOffset3D corner{static_cast<int32_t>(TargetWidth()), static_cast<int32_t>(TargetHeight()), 1};
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = corner;
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[1]  = corner;
    vkCmdBlitImage(cb, picture, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &blit,
                   VK_FILTER_NEAREST);
//@@ step 8
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
