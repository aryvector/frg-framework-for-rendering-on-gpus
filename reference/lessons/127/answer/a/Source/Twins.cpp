//@@ step 8
#include "Twins.hpp"

//@@ step 9
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <Core/Log.hpp>
//@@ step 8
#include <Framework/Steps.hpp>
//@@ step 12
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 9
#include <RayTracing/AccelerationInputs.hpp>
//@@ step 10
#include <RayTracing/RtPipelineBuilder.hpp>
#include <RayTracing/ShaderBindingTable.hpp>
//@@ step 13
#include <Sync/Sync.hpp>
//@@ step 8

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 8 until 13
// Until the panel draws the strip, the target is cleared to its colour.
constexpr VkClearColorValue kStrip{{0.07f, 0.08f, 0.10f, 1.f}};
//@@ step 9
// The custom indices: the floor 0, the balls 1 to 3 (their colours). The inline shader branches on them.
constexpr uint32_t kFloor = 0u;

// The binding table offsets: which hit record each instance's rays use. The pipeline chooses by them.
constexpr uint32_t kFloorRecord = 0u, kBallRecord = 1u;
//@@ step 10

// The groups, in the order they are added.
constexpr uint32_t kRaygenGroup = 0u, kSkyGroup = 1u, kShadowGroup = 2u, kFloorGroup = 3u, kBallGroup = 4u;
constexpr uint32_t kGroups = 5u;
//@@ step 9

// One ball: its centre and its radius.
struct BallDesc final
{
    float x, y, z, radius;
};
constexpr BallDesc kBalls[] = {{-1.05f, 0.5f, 0.2f, 0.5f}, {0.25f, 0.35f, -0.7f, 0.35f}, {1.05f, 0.6f, 0.35f, 0.6f}};
//@@ step 8

constexpr uint32_t kGroup     = 8u;    // the compute shaders' local size, 8 x 8
constexpr uint32_t kStripRows = 74u;   // the strip under the views needs this many rows at least
//@@ step 10
constexpr float    kElevation = 30.f;  // the sun's height above the horizon, in degrees
//@@ step 14

std::string Milliseconds(double nanoseconds)
{
    char text[32];
    std::snprintf(text, sizeof(text), "%.3f", nanoseconds / 1e6);
    return text;
}
//@@ step 8
} // namespace

Twins::Twins() : App("Twins", "One scene twice: by a ray tracing pipeline and inline by ray queries, compared and timed")
//@@ step 8 until 10
{}
//@@ step 10
{
    AddOption("sun_azimuth", "Where the sun stands, in degrees from straight ahead (-z), towards +x", sunAzimuth_);
}
//@@ step 8

Result<void> Twins::Setup()
{
    return RunSteps("Setup", {
        {"layout", [&]() -> Result<void> {
             const StandardOptions& s = Standard();
             if (s.width % (2u * kGroup) != 0u || s.height < s.width / 2u + kStripRows)
                 return Failed(ErrorCode::InvalidArgument,
                               "--width must be a multiple of 16, and --height at least half the width plus 74");
             view_ = s.width / 2u;
//@@ step 10
             const float azimuth = glm::radians(sunAzimuth_), elevation = glm::radians(kElevation);
             toSun_ = glm::vec4{std::cos(elevation) * std::sin(azimuth), std::sin(elevation),
                                -std::cos(elevation) * std::cos(azimuth), 0.f};
//@@ step 8
             return Ok();
         }},
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations()
                 .RequireExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)
                 .RequireExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)
                 .RequireExtension(VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME)
                 .RequireExtension(VK_KHR_RAY_QUERY_EXTENSION_NAME)
                 .Require(&VkPhysicalDeviceAccelerationStructureFeaturesKHR::accelerationStructure)
                 .Require(&VkPhysicalDeviceRayTracingPipelineFeaturesKHR::rayTracingPipeline)
                 .Require(&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery)
                 .Require(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress);
             return CreateDevice(std::move(features));
         }},
//@@ step 9
        {"scene", [&] { return BuildScene(); }},
//@@ step 10
        {"resources", [&] { return MakeResources(); }},
        {"ray tracing pipeline", [&] { return MakeRayTracingPipeline(); }},
//@@ step 11
        {"binding table", [&] { return MakeTable(); }},
//@@ step 12
        {"compute pipelines", [&] { return MakeComputePipelines(); }},
//@@ step 14
        {"timer", [&] { return MakeTimer(); }},
//@@ step 8
    });
}
//@@ step 9

Result<void> Twins::BuildScene()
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
    if (auto built = bottom(Common::MakeSphere(1.f, 48u, 24u), "ball", ball_); !built)
        return built;

    // Each instance: its place, the custom index the inline shader reads, the binding table offset the pipeline reads.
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
    if (auto added = add(glm::scale(one, glm::vec3{12.f}), kFloor, kFloorRecord, *floor_); !added)
        return added;
    for (uint32_t k = 0u; k < std::size(kBalls); ++k)
    {
        const BallDesc& b = kBalls[k];
        const glm::mat4 place = glm::translate(one, {b.x, b.y, b.z}) * glm::scale(one, glm::vec3{b.radius});
        if (auto added = add(place, k + 1u, kBallRecord, *ball_); !added)
            return added;
    }
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                               std::span<const VkAccelerationStructureInstanceKHR>(records), "scene")
                         .MoveInto(scene_);
        !built)
        return built;
    LogInfo() << LogCategory() << "the scene: a floor and " << std::size(kBalls) << " balls, a top level of "
              << scene_->Size() << " bytes" << End();
    return Ok();
}
//@@ step 10

Result<void> Twins::MakeResources()
{
//@@ step 10 until 13
    // Each way's view, written by its shader and blitted onto the target.
    auto image = [&](uint32_t width, uint32_t height, VkImageUsageFlags usage, const char* name,
                     std::optional<Resources::Image>& out) {
        return Resources::ImageBuilder()
            .SetExtent(width, height)
            .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
            .AddUsage(usage | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
            .SetDebugName(name)
            .Build(Device(), Allocator())
            .MoveInto(out);
    };
//@@ step 13
    // Each way's view, written by its shader and read by the panel; and the picture the panel makes of them.
    auto image = [&](uint32_t width, uint32_t height, VkImageUsageFlags usage, const char* name,
                     std::optional<Resources::Image>& out) {
        return Resources::ImageBuilder()
            .SetExtent(width, height)
            .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
            .AddUsage(usage)
            .SetDebugName(name)
            .Build(Device(), Allocator())
            .MoveInto(out);
    };
//@@ step 10
    if (auto made = image(view_, view_, VK_IMAGE_USAGE_STORAGE_BIT, "the pipeline's view", pipelineView_); !made)
        return made;
//@@ step 12
    if (auto made = image(view_, view_, VK_IMAGE_USAGE_STORAGE_BIT, "the inline view", inlineView_); !made)
        return made;
//@@ step 13
    if (auto made = image(TargetWidth(), TargetHeight(), VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                          "picture", picture_);
        !made)
        return made;
    const uint32_t zero = 0u;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(&zero, 1u),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, "differing")
                        .MoveInto(differing_);
        !made)
        return made;
//@@ step 10
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR,
                                    VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR |
                                        VK_SHADER_STAGE_COMPUTE_BIT)
//@@ step 10 until 13
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
//@@ step 13
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_COMPUTE_BIT)
//@@ step 12
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
//@@ step 13
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
//@@ step 10
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
//@@ step 10 until 12
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
//@@ step 12 until 13
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 2)
//@@ step 13
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 3)
//@@ step 10
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
//@@ step 13
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
//@@ step 10
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteAccelerationStructure(0, scene_->Handle())
        .WriteImage(1, pipelineView_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
//@@ step 12
        .WriteImage(2, inlineView_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
//@@ step 13
        .WriteImage(3, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteBuffer(4, differing_->Handle(), 0u, sizeof(uint32_t), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
//@@ step 10
        .Update(Device(), set_);
    return Ok();
}

Result<void> Twins::MakeRayTracingPipeline()
{
    RayTracing::RtPipelineBuilder rt;
    const uint32_t camera = rt.AddShader(ShaderPath("Shaders/camera.rgen"));
    const uint32_t sky    = rt.AddShader(ShaderPath("Shaders/sky.rmiss"));
    const uint32_t shadow = rt.AddShader(ShaderPath("Shaders/shadow.rmiss"));
    const uint32_t floor  = rt.AddShader(ShaderPath("Shaders/floor.rchit"));
    const uint32_t ball   = rt.AddShader(ShaderPath("Shaders/ball.rchit"));
    rt.AddGeneralGroup(camera);       // group 0, kRaygenGroup
    rt.AddGeneralGroup(sky);          // group 1, kSkyGroup: miss index 0
    rt.AddGeneralGroup(shadow);       // group 2, kShadowGroup: miss index 1
    rt.AddTriangleHitGroup(floor);    // group 3, kFloorGroup: hit record 0
    rt.AddTriangleHitGroup(ball);     // group 4, kBallGroup: hit record 1
    // The hit shaders trace the shadow rays: two levels deep.
    return rt.SetMaxRecursionDepth(2u)
        .AddDescriptorSetLayout(setLayout_->Handle())
        .AddPushConstantRange(VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, 0u, sizeof(glm::vec4))
        .Build(Device())
        .MoveInto(rayTracing_);
}
//@@ step 11

Result<void> Twins::MakeTable()
{
    // Lesson 123's table: one ray generation record, two miss records, two hit records, laid out by the device's limits.
    const RayTracing::SbtLimits limits = RayTracing::QuerySbtLimits(Device().PhysicalHandle());
    const RayTracing::SbtLayout layout = RayTracing::PlanSbt(limits, 2u, 2u, 0u);
    std::vector<std::byte> handles(kGroups * limits.handleSize);
    Result<void> called = Core::Call("vkGetRayTracingShaderGroupHandlesKHR", [&] {
        return Functions().vkGetRayTracingShaderGroupHandlesKHR(Device().Handle(), rayTracing_->Handle(), 0u, kGroups,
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
    const uint32_t miss[] = {kSkyGroup, kShadowGroup};
    const uint32_t hit[]  = {kFloorGroup, kBallGroup};
    const std::span<std::byte> table(static_cast<std::byte*>(table_->MappedData()) + (start - *address), layout.totalSize);
    if (!RayTracing::FillSbt(table, layout, limits, handles, kRaygenGroup, miss, hit, {}))
        return Failed(ErrorCode::InvalidArgument, "FillSbt refused the table");
    if (auto flushed = table_->Flush(); !flushed)
        return flushed;
    raygenRegion_   = RayTracing::StridedRegion(layout.raygen, start);
    missRegion_     = RayTracing::StridedRegion(layout.miss, start);
    hitRegion_      = RayTracing::StridedRegion(layout.hit, start);
    callableRegion_ = RayTracing::StridedRegion(layout.callable, start);
    LogInfo() << LogCategory() << "the binding table: " << layout.totalSize << " bytes; miss records at "
              << layout.miss.offset << ", hit records at " << layout.hit.offset << ", " << layout.hit.stride
              << " bytes apart" << End();
    return Ok();
}
//@@ step 12

Result<void> Twins::MakeComputePipelines()
{
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    inlineGroups_ = Pipelines::DispatchFor({view_, view_, 1u}, {kGroup, kGroup, 1u});
//@@ step 12 until 13
    if (const auto problems = Pipelines::ValidateDispatch(inlineGroups_, {kGroup, kGroup, 1u}, limits); !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
//@@ step 13
    panelGroups_  = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {kGroup, kGroup, 1u});
    for (const auto& problems : {Pipelines::ValidateDispatch(inlineGroups_, {kGroup, kGroup, 1u}, limits),
                                 Pipelines::ValidateDispatch(panelGroups_, {kGroup, kGroup, 1u}, limits)})
        if (!problems.empty())
            return Failed(ErrorCode::NotSupported, problems.front());
//@@ step 12
    if (auto made = Pipelines::ComputePipelineBuilder()
                        .SetShader(ShaderPath("Shaders/inline.comp"))
                        .AddDescriptorSetLayout(*setLayout_)
                        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(glm::vec4))
                        .Build(Device())
                        .MoveInto(inline_);
        !made)
        return made;
    LogInfo() << LogCategory() << "two views of " << view_ << " x " << view_ << ": the trace " << view_ << " x " << view_
              << " rays, the dispatch " << inlineGroups_.x << " x " << inlineGroups_.y << " groups of 8 x 8" << End();
//@@ step 12 until 13
    return Ok();
//@@ step 13
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/panel.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Panel))
        .Build(Device())
        .MoveInto(panel_);
//@@ step 12
}
//@@ step 14

Result<void> Twins::MakeTimer()
{
    auto props = Profiling::QueryTimestampProperties(Device().PhysicalHandle(), Device().GraphicsQueue().FamilyIndex());
    if (!props)
        return props.GetError();
    LogInfo() << LogCategory() << "the timer: " << props->period << " ns a tick, " << props->validBits << " valid bits"
              << End();
    return Profiling::GpuTimer::Create(Device(), 3u, *props).MoveInto(timer_);
}
//@@ step 13 until 14

// The last frame's count: its work has run, since the framework waited for its fence, and this frame has not yet
// cleared the count.
Result<void> Twins::ReadLastFrame()
{
//@@ step 14

// The last frame's times and count: its work has run, since the framework waited for its fence, and this frame has
// not yet reset the queries or cleared the count.
Result<void> Twins::ReadLastFrame()
{
    auto times = timer_->Read();
    if (!times)
        return times.GetError();
    const std::optional<double>& frameTime = (*times)[0];
    std::optional<double>        took[2]   = {(*times)[1], (*times)[2]};
    const char*                  names[2]  = {"the pipeline", "inline"};
    for (int k = 0; k < 2; ++k)
        if (took[k] && (!frameTime || !Profiling::ValidateTimings({{names[k], *took[k]}}, *frameTime).empty()))
            took[k].reset();
    const double longest = std::max(took[0].value_or(0.0), took[1].value_or(0.0));
    shown_.pipelineKind  = took[0] ? 1u : 2u;
    shown_.inlineKind    = took[1] ? 1u : 2u;
    shown_.pipelineShare = took[0] ? static_cast<float>(*took[0] / longest) : 1.f;
    shown_.inlineShare   = took[1] ? static_cast<float>(*took[1] / longest) : 1.f;

//@@ step 13
    if (auto read = differing_->Invalidate(); !read)
        return read;
    uint32_t differing = 0u;
    std::memcpy(&differing, differing_->MappedData(), sizeof(differing));
    shown_.lastDiffering = static_cast<int32_t>(differing);
//@@ step 13 until 14
    LogInfo() << LogCategory() << differing << " pixels differ" << End();
//@@ step 14

    auto said = [](const std::optional<double>& t) { return t ? Milliseconds(*t) + " ms" : std::string("no time"); };
    LogInfo() << LogCategory() << "the pipeline " << said(took[0]) << ", inline " << said(took[1]) << "; "
              << differing << " pixels differ" << End();
//@@ step 13
    return Ok();
}
//@@ step 8

Result<void> Twins::ExecuteIteration(Frame& frame)
{
//@@ step 13
    if (pending_)
        if (auto read = ReadLastFrame(); !read)
            return read;

//@@ step 8
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 14
    timer_->Reset(cb);
    timer_->Begin(cb, 0u);
//@@ step 11

//@@ step 11 until 12
    // The view in GENERAL for its shader.
    Resources::TransitionImage(cb, pipelineView_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_GENERAL);
//@@ step 12 until 13
    // The views in GENERAL for their shaders.
    for (const VkImage image : {pipelineView_->Handle(), inlineView_->Handle()})
        Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
//@@ step 13
    // The count from 0; the three images in GENERAL for the shaders.
    vkCmdFillBuffer(cb, differing_->Handle(), 0u, sizeof(uint32_t), 0u);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    const VkImage picture = picture_->Handle();
    for (const VkImage image : {pipelineView_->Handle(), inlineView_->Handle(), picture})
        Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
//@@ step 11

    // 1. The pipeline's view: one ray a pixel.
//@@ step 14
    timer_->Begin(cb, 1u);
//@@ step 11
    rayTracing_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, rayTracing_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, rayTracing_->Layout(), VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, 0u, sizeof(toSun_), &toSun_);
    Functions().vkCmdTraceRaysKHR(cb, &raygenRegion_, &missRegion_, &hitRegion_, &callableRegion_, view_, view_, 1u);
//@@ step 14
    timer_->End(cb, 1u);
//@@ step 12

    // 2. The inline view: one invocation a pixel.
//@@ step 14
    timer_->Begin(cb, 2u);
//@@ step 12
    inline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, inline_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, inline_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(toSun_), &toSun_);
    vkCmdDispatch(cb, inlineGroups_.x, inlineGroups_.y, inlineGroups_.z);
//@@ step 14
    timer_->End(cb, 2u);
//@@ step 13

    // 3. The panel reads both views, after both ways have written them, and makes the picture.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    panel_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, panel_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, panel_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Panel), &shown_);
    vkCmdDispatch(cb, panelGroups_.x, panelGroups_.y, panelGroups_.z);
    Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 11 until 12

    // The view, ready to be copied.
    Resources::TransitionImage(cb, pipelineView_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 12 until 13

    // The views, ready to be copied.
    for (const VkImage image : {pipelineView_->Handle(), inlineView_->Handle()})
        Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                                   VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 8

//@@ step 8 until 11
    // The target: cleared to the strip's colour, then left as the framework expects.
//@@ step 11 until 13
    // 3. The target: cleared to the strip's colour, the views copied onto it, then left as the framework expects.
//@@ step 13
    // 4. The picture onto the target, which is then left as the framework expects.
//@@ step 8
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//@@ step 8 until 13
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kStrip, 1u, &all);
//@@ step 11 until 13
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_BLIT_BIT,
                              VK_ACCESS_2_TRANSFER_WRITE_BIT);
    auto copy = [&](VkImage view, int32_t left) {
        VkImageBlit blit{};
        blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        blit.srcOffsets[1]  = {static_cast<int32_t>(view_), static_cast<int32_t>(view_), 1};
        blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        blit.dstOffsets[0]  = {left, 0, 0};
        blit.dstOffsets[1]  = {left + static_cast<int32_t>(view_), static_cast<int32_t>(view_), 1};
        vkCmdBlitImage(cb, view, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u,
                       &blit, VK_FILTER_NEAREST);
    };
    copy(pipelineView_->Handle(), 0);
//@@ step 12 until 13
    copy(inlineView_->Handle(), static_cast<int32_t>(view_));
//@@ step 13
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
//@@ step 14
    timer_->End(cb, 0u);
//@@ step 8

    vkEndCommandBuffer(cb);
//@@ step 13
    pending_ = true;
//@@ step 8
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
