//@@ step 15
#include "Saltflat.hpp"

//@@ step 16
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <Common/Vertices.hpp>
#include <Core/Log.hpp>
//@@ step 15
#include <Framework/Steps.hpp>
//@@ step 16
#include <RayTracing/AccelerationInputs.hpp>
#include <RayTracing/HitRecordPlan.hpp>
//@@ step 17
#include <RayTracing/RtPipelineBuilder.hpp>
#include <RayTracing/ShaderBindingTable.hpp>
//@@ step 15

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 15 until 17
constexpr VkClearColorValue kDusk{{0.16f, 0.26f, 0.52f, 1.f}};   // until the rays draw: the evening sky's blue
//@@ step 16
constexpr float kHeight = 3000.f;   // the flat's height above the world's origin
constexpr float kTilt   = -2.f;     // degrees about x: the flat falls gently away from the camera

// The ray types: every trace passes sbtRecordStride kRayTypes and sbtRecordOffset its type.
constexpr uint32_t kColourRay = 0u, kShadowRay = 1u, kRayTypes = 2u;

// The groups, numbered in the order the pipeline adds them: the hit records name them by these numbers.
constexpr uint32_t kRaygenGroup = 0u, kSkyGroup = 1u, kSunGroup = 2u, kFloorGroup = 3u, kStoneGroup = 4u, kShadowGroup = 5u;
constexpr uint32_t kGroups = 6u;

// What a colour ray's hit record carries after its handle: a colour, and the centre of the stone in its cairn's space.
struct Material final
{
    glm::vec4 colour;
    glm::vec4 centre;
};
const Material kFloorMaterial{{0.62f, 0.60f, 0.56f, 1.f}, {0.f, 0.f, 0.f, 0.f}};
const Material kStoneMaterial{{0.46f, 0.43f, 0.40f, 1.f}, {0.f, 0.6f, 0.f, 0.f}};
const Material kCapMaterial{{0.80f, 0.16f, 0.10f, 1.f}, {0.f, 1.55f, 0.f, 0.f}};

// The cairns, on the flat: x and z.
constexpr std::array<std::pair<float, float>, 5> kCairns{{{-2.2f, -7.f}, {1.8f, -12.f}, {-4.5f, -22.f}, {6.f, -40.f}, {-10.f, -75.f}}};
//@@ step 15
} // namespace

Saltflat::Saltflat() : App("Saltflat", "A wet salt flat at sundown: rays that leave a surface at a grazing angle, and where they start")
{
//@@ step 18
    AddChoiceOption("ray_start", "Where a ray that leaves a surface starts: offset (Lesson 129) or tmin (the hit point, tmin 0.001)",
                    ChoiceTable<uint32_t>{{"offset", 0u}, {"tmin", 1u}}, rayStart_, "offset");
//@@ step 15
}

Result<void> Saltflat::Setup()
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
//@@ step 16
        {"scene", [&] { return BuildScene(); }},
//@@ step 17
        {"picture", [&] { return MakePicture(); }},
        {"set", [&] { return MakeSet(); }},
        {"pipeline", [&] { return MakePipeline(); }},
        {"binding table", [&] { return MakeTable(); }},
//@@ step 15
    });
}

//@@ step 16
Result<void> Saltflat::Upload(const char* name, float lift, float radius, uint32_t slices, uint32_t stacks, Mesh& out)
{
    // radius 0: the square of Common::MakePlane; otherwise a sphere, lifted by `lift`.
    Common::Mesh mesh = radius == 0.f ? Common::MakePlane(1.f, 1u) : Common::MakeSphere(radius, slices, stacks);
    for (Common::Vertex3D& v : mesh.vertices)
        v.position.y += lift;
    out.vertexCount = static_cast<uint32_t>(mesh.vertices.size());
    out.indexCount  = static_cast<uint32_t>(mesh.indices.size());
    const VkBufferUsageFlags usage =
        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(mesh.vertices), usage,
                                          std::string(name) + " vertices")
                        .MoveInto(out.vertices);
        !made)
        return made;
    return Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(mesh.indices), usage, std::string(name) + " indices")
        .MoveInto(out.indices);
}

Result<void> Saltflat::Describe(const Mesh& mesh, RayTracing::BlasGeometry& out) const
{
    auto vertexAddress = mesh.vertices->DeviceAddress();
    if (!vertexAddress)
        return vertexAddress.GetError();
    auto indexAddress = mesh.indices->DeviceAddress();
    if (!indexAddress)
        return indexAddress.GetError();
    RayTracing::TriangleMeshDesc desc;
    desc.vertexAddress = *vertexAddress;
    desc.vertexCount   = mesh.vertexCount;
    desc.vertexStride  = sizeof(Common::Vertex3D);
    desc.indexAddress  = *indexAddress;
    desc.indexCount    = mesh.indexCount;
    for (const std::string& problem : RayTracing::ValidateTriangles(desc))
        return Failed(ErrorCode::InvalidArgument, problem);
    out = RayTracing::DescribeTriangles(desc);
    return Ok();
}

Result<void> Saltflat::BuildScene()
{
    if (auto made = Upload("floor", 0.f, 0.f, 0u, 0u, floor_); !made)
        return made;
    if (auto made = Upload("stone", kStoneMaterial.centre.y, 0.6f, 48u, 24u, stone_); !made)
        return made;
    if (auto made = Upload("cap", kCapMaterial.centre.y, 0.35f, 32u, 16u, cap_); !made)
        return made;
    // The flat, one geometry; a cairn, two: geometry 0 the stone, geometry 1 the cap, the order its hit records count in.
    RayTracing::BlasGeometry floor{};
    std::array<RayTracing::BlasGeometry, 2> cairn{};
    if (auto described = Describe(floor_, floor); !described)
        return described;
    if (auto described = Describe(stone_, cairn[0]); !described)
        return described;
    if (auto described = Describe(cap_, cairn[1]); !described)
        return described;
    if (auto built = RayTracing::BuildBottomLevel(Device(), Allocator(), SetupPool(), Functions(), std::span(&floor, 1u), "flat")
                         .MoveInto(flat_);
        !built)
        return built;
    if (auto built = RayTracing::BuildBottomLevel(Device(), Allocator(), SetupPool(), Functions(), cairn, "cairn").MoveInto(cairn_);
        !built)
        return built;

    // The hit records: the flat a block of its own, the five cairns one shared block, two ray types each.
    std::vector<RayTracing::InstanceHitRequest> requests{{1u, RayTracing::kUniqueBlock}};
    for (std::size_t k = 0; k < kCairns.size(); ++k)
        requests.push_back({2u, 1u});
    plan_ = RayTracing::PlanHitRecords(requests, kRayTypes);
    const RayTracing::HitRecordPlan& plan = plan_;
    for (const std::string& problem : RayTracing::ValidateHitPlan(plan, requests))
        return Failed(ErrorCode::InvalidArgument, problem);
    hitGroups_  = RayTracing::HitGroupsFor(plan, requests, [](uint32_t instance, uint32_t, uint32_t rayType) {
        return rayType == kShadowRay ? kShadowGroup : instance == 0u ? kFloorGroup : kStoneGroup;
    });

    // The instances: the flat, 4,000 across at kHeight; each cairn moved onto it.
    std::vector<VkAccelerationStructureInstanceKHR> records;
    for (uint32_t i = 0; i < requests.size(); ++i)
    {
        // The flat's own space: at kHeight, tilted by kTilt about x. The square is stretched to 4,000 across in it; a
        // cairn is moved to its place on it.
        const glm::mat4 flat = glm::translate(glm::mat4(1.f), {0.f, kHeight, 0.f}) *
                               glm::rotate(glm::mat4(1.f), glm::radians(kTilt), glm::vec3{1.f, 0.f, 0.f});
        const glm::mat4 place = i == 0u ? flat * glm::scale(glm::mat4(1.f), {4000.f, 1.f, 4000.f})
                                        : flat * glm::translate(glm::mat4(1.f), {kCairns[i - 1u].first, 0.f, kCairns[i - 1u].second});
        RayTracing::AsInstanceDesc desc;
        std::copy_n(glm::value_ptr(place), 16, desc.transform.begin());
        desc.sbtOffset = plan.instanceOffsets[i];
        desc.blas      = i == 0u ? flat_->Address() : cairn_->Address();
        const auto record = RayTracing::MakeInstance(desc);
        if (!record)
            return Failed(ErrorCode::InvalidArgument, "MakeInstance refused an instance");
        records.push_back(*record);
    }
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(), records, "saltflat").MoveInto(scene_);
        !built)
        return built;
    LogInfo() << LogCategory() << "the hit records: the flat at " << RayTracing::RecordFor(plan, 0u, 0u, kColourRay)
              << ", the cairns' cap at " << RayTracing::RecordFor(plan, 1u, 1u, kColourRay) << ", " << plan.recordCount
              << " in all" << End();
    return Ok();
}

//@@ step 17
Result<void> Saltflat::MakePicture()
{
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}

Result<void> Saltflat::MakeSet()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR,
                                    VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR)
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
    return Ok();
}

Result<void> Saltflat::MakePipeline()
{
    RayTracing::RtPipelineBuilder rt;
    const uint32_t camera = rt.AddShader(ShaderPath("Shaders/camera.rgen"));
    const uint32_t sky    = rt.AddShader(ShaderPath("Shaders/sky.rmiss"));
    const uint32_t sun    = rt.AddShader(ShaderPath("Shaders/sun.rmiss"));
    const uint32_t floor  = rt.AddShader(ShaderPath("Shaders/floor.rchit"));
    const uint32_t stone  = rt.AddShader(ShaderPath("Shaders/stone.rchit"));
    const uint32_t shadow = rt.AddShader(ShaderPath("Shaders/shadow.rchit"));
    rt.AddGeneralGroup(camera);          // kRaygenGroup
    rt.AddGeneralGroup(sky);             // kSkyGroup: miss 0, a colour ray that meets nothing
    rt.AddGeneralGroup(sun);             // kSunGroup: miss 1, a shadow ray that reaches the sun
    rt.AddTriangleHitGroup(floor);       // kFloorGroup
    rt.AddTriangleHitGroup(stone);       // kStoneGroup
    rt.AddTriangleHitGroup(shadow);      // kShadowGroup
//@@ step 17 until 18
    return rt.SetMaxRecursionDepth(3u).AddDescriptorSetLayout(setLayout_->Handle()).Build(Device()).MoveInto(pipeline_);
//@@ step 18
    // The push constants: --ray_start, for the closest hit shaders, which send the rays that leave a surface.
    return rt.SetMaxRecursionDepth(3u)
        .AddDescriptorSetLayout(setLayout_->Handle())
        .AddPushConstantRange(VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, 0u, sizeof(uint32_t))
        .Build(Device())
        .MoveInto(pipeline_);
//@@ step 17
}

Result<void> Saltflat::MakeTable()
{
    const RayTracing::SbtLimits limits = RayTracing::QuerySbtLimits(Device().PhysicalHandle());
    const RayTracing::SbtLayout layout = RayTracing::PlanSbt(limits, 2u, plan_.recordCount, 0u, sizeof(Material));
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
    for (const std::string& problem : RayTracing::ValidateSbt(layout, limits, start))
        return Failed(ErrorCode::InvalidArgument, problem);
    std::span<std::byte> table(static_cast<std::byte*>(table_->MappedData()) + (start - *address), layout.totalSize);
    const std::array<uint32_t, 2> miss{kSkyGroup, kSunGroup};
    if (!RayTracing::FillSbt(table, layout, limits, handles, kRaygenGroup, miss, hitGroups_, {}))
        return Failed(ErrorCode::InvalidArgument, "FillSbt refused the table");
    // Each colour ray's record: its material after the handle, in the record the plan gives the flat, a cairn's stone
    // (instance 1, geometry 0) and a cairn's cap (instance 1, geometry 1). The other cairns share instance 1's block.
    const std::array<std::pair<uint32_t, Material>, 3> materials{{{RayTracing::RecordFor(plan_, 0u, 0u, kColourRay), kFloorMaterial},
                                                                  {RayTracing::RecordFor(plan_, 1u, 0u, kColourRay), kStoneMaterial},
                                                                  {RayTracing::RecordFor(plan_, 1u, 1u, kColourRay), kCapMaterial}}};
    for (const auto& [record, material] : materials)
        std::memcpy(table.data() + layout.hit.offset + record * layout.hit.stride + limits.handleSize, &material, sizeof(Material));
    if (auto flushed = table_->Flush(); !flushed)
        return flushed;
    raygenRegion_   = RayTracing::StridedRegion(layout.raygen, start);
    missRegion_     = RayTracing::StridedRegion(layout.miss, start);
    hitRegion_      = RayTracing::StridedRegion(layout.hit, start);
    callableRegion_ = RayTracing::StridedRegion(layout.callable, start);
    LogInfo() << LogCategory() << "the binding table: " << layout.totalSize << " bytes, " << plan_.recordCount
              << " hit records of " << layout.hit.stride << " bytes" << End();
    return Ok();
}

//@@ step 15
Result<void> Saltflat::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

//@@ step 15 until 17
    // For now the target is cleared to the evening sky's blue, then left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kDusk, 1u, &all);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 17
    // The rays write the picture, in GENERAL: one ray generation a pixel.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    pipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, pipeline_->Layout(), 0, 1, &set_, 0, nullptr);
//@@ step 18
    vkCmdPushConstants(cb, pipeline_->Layout(), VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, 0u, sizeof(uint32_t), &rayStart_);
//@@ step 17
    Functions().vkCmdTraceRaysKHR(cb, &raygenRegion_, &missRegion_, &hitRegion_, &callableRegion_, TargetWidth(), TargetHeight(), 1u);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);

    // The picture onto the target, which is then left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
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
//@@ end
