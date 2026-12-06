//@@ step 14
#include "Neon.hpp"

//@@ step 16
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
//@@ step 14
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 16
#include <RayTracing/AccelerationInputs.hpp>
//@@ step 17
#include <RayTracing/RtPipelineBuilder.hpp>
//@@ step 18
#include <RayTracing/ShaderBindingTable.hpp>
//@@ step 14

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 14 until 18
// Until the trace draws the picture, the target is cleared to the night sky's colour at the horizon.
constexpr VkClearColorValue kNight{{0.06f, 0.07f, 0.12f, 1.f}};
//@@ step 15
// The ray types: every trace passes sbtRecordStride kRayTypes and sbtRecordOffset its type.
constexpr uint32_t kCameraRay = 0u, kLobeRay = 1u, kRayTypes = 2u;
//@@ step 17

// The groups, in the order they are added.
constexpr uint32_t kRaygenGroup = 0u, kNightGroup = 1u, kFloorGroup = 2u, kNeonGroup = 3u, kSeenGroup = 4u;
//@@ step 18
constexpr uint32_t kGroups = 5u;
//@@ step 15

// The floor: four strips side by side, each 2 wide in x and 16 long in z, each a geometry of its own.
constexpr uint32_t kStrips = 4u;
//@@ step 16
constexpr float    kStripWidth = 2.f, kFloorNear = 8.f, kFloorFar = -8.f;
//@@ step 18
// Each strip's record: its roughness, from glassy to rough, and its F0.
constexpr Neon::StripRecord kStripRecords[kStrips] = {{0.02f, 0.06f}, {0.12f, 0.06f}, {0.3f, 0.3f}, {0.55f, 0.6f}};
//@@ step 15

// The bars: eight, two over each strip, standing on the floor at z = -2.5, 2.4 tall.
constexpr uint32_t kBars = 8u;
//@@ step 16
constexpr float    kBarZ = -2.5f, kBarHeight = 2.4f, kBarSide = 0.18f;
//@@ step 14
} // namespace

Neon::Neon() : App("Neon", "Neon bars over a wet floor of four roughnesses: rough reflections by a microfacet lobe")
{
    AddOption("rays", "Rays into the lobe for each floor pixel (1 or more)", rays_);
}

Result<void> Neon::Setup()
{
    return RunSteps("Setup", {
        {"rays", [&]() -> Result<void> {
             if (rays_ == 0u)
                 return Failed(ErrorCode::InvalidArgument, "--rays must be 1 or more");
             return Ok();
         }},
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
//@@ step 15
        {"hit records", [&] { return PlanRecords(); }},
//@@ step 16
        {"scene", [&] { return BuildScene(); }},
//@@ step 17
        {"resources", [&] { return MakeResources(); }},
        {"ray tracing pipeline", [&] { return MakePipeline(); }},
//@@ step 18
        {"binding table", [&] { return MakeTable(); }},
//@@ step 14
    });
}
//@@ step 15

// Lesson 124's plan: the floor's instance has a block of 4 geometries x 2 ray types; the bars, eight copies of one box
// with one way of being shaded, share one block of 1 x 2.
Result<void> Neon::PlanRecords()
{
    requests_.clear();
    requests_.push_back({kStrips, RayTracing::kUniqueBlock});
    for (uint32_t k = 0u; k < kBars; ++k)
        requests_.push_back({1u, 1u});
    plan_ = RayTracing::PlanHitRecords(requests_, kRayTypes);
    if (const auto problems = RayTracing::ValidateHitPlan(plan_, requests_); !problems.empty())
        return Failed(ErrorCode::InvalidArgument, problems.front());
    LogInfo() << LogCategory() << "hit records: " << plan_.recordCount << " for " << requests_.size()
              << " instances and " << kRayTypes << " ray types; the floor's at " << plan_.instanceOffsets[0]
              << ", the bars' at " << plan_.instanceOffsets[1] << End();
    return Ok();
}
//@@ step 16

Result<void> Neon::BuildScene()
{
    const VkBufferUsageFlags usage =
        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;

    // The floor: one bottom level of four geometries, strip g its own two triangles, in the order the shader's
    // records are planned for: geometry g is strip g.
    Common::Mesh strips;
    for (uint32_t g = 0u; g < kStrips; ++g)
    {
        const float    x0   = (static_cast<float>(g) - kStrips / 2.f) * kStripWidth, x1 = x0 + kStripWidth;
        const uint32_t base = static_cast<uint32_t>(strips.vertices.size());
        for (const glm::vec2 corner : {glm::vec2{x0, kFloorFar}, glm::vec2{x1, kFloorFar}, glm::vec2{x0, kFloorNear},
                                       glm::vec2{x1, kFloorNear}})
            strips.vertices.push_back({{corner.x, 0.f, corner.y}, {0.f, 1.f, 0.f}, {0.f, 0.f}});
        for (uint32_t i : {0u, 2u, 1u, 1u, 2u, 3u})
            strips.indices.push_back(base + i);
    }
    const Common::Mesh box = Common::MakeCube(1.f);

    // Both meshes' vertices and indices, kept until both are built.
    auto vertices = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(strips.vertices), usage);
    if (!vertices)
        return vertices.GetError();
    auto indices = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(strips.indices), usage);
    if (!indices)
        return indices.GetError();
    auto boxVertices = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(box.vertices), usage);
    if (!boxVertices)
        return boxVertices.GetError();
    auto boxIndices = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(box.indices), usage);
    if (!boxIndices)
        return boxIndices.GetError();

    auto describe = [](VkDeviceAddress vertexAddress, uint32_t vertexCount, VkDeviceAddress indexAddress,
                       uint32_t indexCount, std::vector<RayTracing::BlasGeometry>& out) -> Result<void> {
        RayTracing::TriangleMeshDesc desc;
        desc.vertexAddress = vertexAddress;
        desc.vertexCount   = vertexCount;
        desc.vertexStride  = sizeof(Common::Vertex3D);
        desc.indexAddress  = indexAddress;
        desc.indexCount    = indexCount;
        if (const auto problems = RayTracing::ValidateTriangles(desc); !problems.empty())
            return Failed(ErrorCode::InvalidArgument, problems.front());
        out.push_back(RayTracing::DescribeTriangles(desc));
        return Ok();
    };
    auto stripsVertexAddress = vertices->DeviceAddress();
    if (!stripsVertexAddress)
        return stripsVertexAddress.GetError();
    auto stripsIndexAddress = indices->DeviceAddress();
    if (!stripsIndexAddress)
        return stripsIndexAddress.GetError();
    std::vector<RayTracing::BlasGeometry> floorGeometries;
    for (uint32_t g = 0u; g < kStrips; ++g)
        if (auto described = describe(*stripsVertexAddress, static_cast<uint32_t>(strips.vertices.size()),
                                      *stripsIndexAddress + g * 6u * sizeof(uint32_t), 6u, floorGeometries);
            !described)
            return described;
    if (auto built = RayTracing::BuildBottomLevel(Device(), Allocator(), SetupPool(), Functions(),
                                                  std::span<const RayTracing::BlasGeometry>(floorGeometries), "floor")
                         .MoveInto(floor_);
        !built)
        return built;

    auto boxVertexAddress = boxVertices->DeviceAddress();
    if (!boxVertexAddress)
        return boxVertexAddress.GetError();
    auto boxIndexAddress = boxIndices->DeviceAddress();
    if (!boxIndexAddress)
        return boxIndexAddress.GetError();
    std::vector<RayTracing::BlasGeometry> barGeometry;
    if (auto described = describe(*boxVertexAddress, static_cast<uint32_t>(box.vertices.size()), *boxIndexAddress,
                                  static_cast<uint32_t>(box.indices.size()), barGeometry);
        !described)
        return described;
    if (auto built = RayTracing::BuildBottomLevel(Device(), Allocator(), SetupPool(), Functions(),
                                                  std::span<const RayTracing::BlasGeometry>(barGeometry), "bar")
                         .MoveInto(bar_);
        !built)
        return built;

    // The instances, in the plan's order: the floor, then the bars. Each one's binding table offset is the plan's.
    std::vector<VkAccelerationStructureInstanceKHR> records;
    auto add = [&](const glm::mat4& place, uint32_t instance, const RayTracing::AccelerationStructure& mesh) -> Result<void> {
        RayTracing::AsInstanceDesc desc;
        std::copy_n(glm::value_ptr(place), 16, desc.transform.begin());
        desc.customIndex = instance;   // the floor 0, the bars 1 to 8: their colours
        desc.sbtOffset   = plan_.instanceOffsets[instance];
        desc.blas        = mesh.Address();
        const auto made = RayTracing::MakeInstance(desc);
        if (!made)
            return Failed(ErrorCode::InvalidArgument, "MakeInstance refused an instance");
        records.push_back(*made);
        return Ok();
    };
    const glm::mat4 one(1.f);
    if (auto added = add(one, 0u, *floor_); !added)
        return added;
    for (uint32_t k = 0u; k < kBars; ++k)
    {
        const float     x     = (static_cast<float>(k) + 0.5f - kBars / 2.f) * (kStrips * kStripWidth / kBars);
        const glm::mat4 place = glm::translate(one, {x, kBarHeight / 2.f, kBarZ}) *
                                glm::scale(one, glm::vec3{kBarSide, kBarHeight, kBarSide});
        if (auto added = add(place, k + 1u, *bar_); !added)
            return added;
    }
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                               std::span<const VkAccelerationStructureInstanceKHR>(records), "scene")
                         .MoveInto(scene_);
        !built)
        return built;
    LogInfo() << LogCategory() << "the scene: a floor of " << kStrips << " strips and " << kBars
              << " bars, a top level of " << scene_->Size() << " bytes" << End();
    return Ok();
}
//@@ step 17

Result<void> Neon::MakeResources()
{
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

Result<void> Neon::MakePipeline()
{
    RayTracing::RtPipelineBuilder rt;
    const uint32_t camera = rt.AddShader(ShaderPath("Shaders/camera.rgen"));
    const uint32_t night  = rt.AddShader(ShaderPath("Shaders/night.rmiss"));
    const uint32_t floor  = rt.AddShader(ShaderPath("Shaders/floor.rchit"));
    const uint32_t neon   = rt.AddShader(ShaderPath("Shaders/neon.rchit"));
    const uint32_t seen   = rt.AddShader(ShaderPath("Shaders/seen.rchit"));
    rt.AddGeneralGroup(camera);      // group 0, kRaygenGroup
    rt.AddGeneralGroup(night);       // group 1, kNightGroup: miss index 0
    rt.AddTriangleHitGroup(floor);   // group 2, kFloorGroup: the floor, camera rays
    rt.AddTriangleHitGroup(neon);    // group 3, kNeonGroup: the bars, camera rays
    rt.AddTriangleHitGroup(seen);    // group 4, kSeenGroup: anything a lobe ray meets
    // The floor's hit shader traces the lobe rays: two levels deep.
    return rt.SetMaxRecursionDepth(2u)
        .AddDescriptorSetLayout(setLayout_->Handle())
        .AddPushConstantRange(VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, 0u, sizeof(uint32_t))
        .Build(Device())
        .MoveInto(pipeline_);
}
//@@ step 18

Result<void> Neon::MakeTable()
{
    // Lesson 123's table, its hit region Lesson 124's records, each a handle and then a StripRecord.
    const RayTracing::SbtLimits limits = RayTracing::QuerySbtLimits(Device().PhysicalHandle());
    const RayTracing::SbtLayout layout = RayTracing::PlanSbt(limits, 1u, plan_.recordCount, 0u, sizeof(StripRecord));
    std::vector<std::byte> handles(kGroups * limits.handleSize);
    Result<void> called = Core::Call("vkGetRayTracingShaderGroupHandlesKHR", [&] {
        return Functions().vkGetRayTracingShaderGroupHandlesKHR(Device().Handle(), pipeline_->Handle(), 0u, kGroups,
                                                                handles.size(), handles.data());
    });
    if (!called)
        return called;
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

    // Which group each hit record runs: the floor's camera rays its own shader; the bars' camera rays the neon
    // shader; every lobe ray, whatever it meets, the plain shader.
    const std::vector<uint32_t> hit = RayTracing::HitGroupsFor(
        plan_, requests_, [](uint32_t instance, uint32_t, uint32_t rayType) {
            if (rayType == kLobeRay)
                return kSeenGroup;
            return instance == 0u ? kFloorGroup : kNeonGroup;
        });
    const uint32_t             miss[] = {kNightGroup};
    const std::span<std::byte> table(static_cast<std::byte*>(table_->MappedData()) + (start - *address), layout.totalSize);
    if (!RayTracing::FillSbt(table, layout, limits, handles, kRaygenGroup, miss, hit, {}))
        return Failed(ErrorCode::InvalidArgument, "FillSbt refused the table");
    // Each strip's data after the handle of its camera-ray record: the record the plan gives geometry g.
    for (uint32_t g = 0u; g < kStrips; ++g)
    {
        const uint32_t record = RayTracing::RecordFor(plan_, 0u, g, kCameraRay);
        std::memcpy(table.data() + layout.hit.offset + record * layout.hit.stride + limits.handleSize, &kStripRecords[g],
                    sizeof(StripRecord));
    }
    if (auto flushed = table_->Flush(); !flushed)
        return flushed;
    raygenRegion_   = RayTracing::StridedRegion(layout.raygen, start);
    missRegion_     = RayTracing::StridedRegion(layout.miss, start);
    hitRegion_      = RayTracing::StridedRegion(layout.hit, start);
    callableRegion_ = RayTracing::StridedRegion(layout.callable, start);
    LogInfo() << LogCategory() << "the binding table: " << layout.totalSize << " bytes; " << plan_.recordCount
              << " hit records at " << layout.hit.offset << ", " << layout.hit.stride << " bytes apart" << End();
    return Ok();
}
//@@ step 14

Result<void> Neon::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 18

    // 1. The trace: one camera ray a pixel; the floor's hit shader traces the lobe rays.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    pipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, pipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, pipeline_->Layout(), VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, 0u, sizeof(uint32_t), &rays_);
    Functions().vkCmdTraceRaysKHR(cb, &raygenRegion_, &missRegion_, &hitRegion_, &callableRegion_, TargetWidth(),
                                  TargetHeight(), 1u);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 14

//@@ step 14 until 18
    // The target: cleared to the night's colour, then left as the framework expects.
//@@ step 18
    // 2. The picture onto the target, pixel for pixel, which is then left as the framework expects.
//@@ step 14
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//@@ step 14 until 18
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kNight, 1u, &all);
//@@ step 18
    const VkOffset3D corner{static_cast<int32_t>(TargetWidth()), static_cast<int32_t>(TargetHeight()), 1};
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = corner;
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[1]  = corner;
    vkCmdBlitImage(cb, picture, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &blit,
                   VK_FILTER_NEAREST);
//@@ step 14
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
