//@@ step 14
#include "Terrain.hpp"

//@@ step 15
#include <Common/Maths.hpp>
#include <Core/Log.hpp>
//@@ step 14
#include <Framework/Steps.hpp>
//@@ step 18
#include <RayTracing/RtPipelineBuilder.hpp>
//@@ step 14

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 14 until 18
// Until the rays draw: the target cleared to the sky's colour at the horizon.
constexpr VkClearColorValue kHorizon{{0.62f, 0.72f, 0.84f, 1.f}};
//@@ step 15
// The ground: 12 tiles across and 10 deep, each 6 across, from x -36 to 36 and z -60 to 0.
constexpr uint32_t kTilesAcross = 12u, kTilesDeep = 10u;
constexpr float    kTileWide    = 6.f;
constexpr float    kLeft = -36.f, kFar = -60.f;
constexpr float    kWater       = -1.2f;   // the lakes' surface: the ground is never lower
constexpr uint32_t kSamples     = 33u;     // a tile's heights are sampled on a grid of 33 x 33 for its box's top
constexpr float    kMargin      = 0.3f;    // more than the ground can rise between two samples

//@@ step 19
// The cloud layer: one thin box at height 10, wider than the view.
constexpr VkAabbPositionsKHR kCloudBox{-80.f, 9.9f, -120.f, 80.f, 10.1f, 10.f};

//@@ step 15
// The height field, as terrain.rint has it: three waves.
float Height(float x, float z)
{
    return 2.2f * std::sin(0.21f * x + 0.4f) * std::cos(0.17f * z) + 1.1f * std::sin(0.43f * x - 0.31f * z + 1.3f) +
           0.45f * std::sin(0.9f * x + 0.83f * z);
}
float Ground(float x, float z) { return std::max(Height(x, z), kWater); }
//@@ step 18

// The groups, in the order they are added: the binding table's records name them by these numbers.
//@@ step 18 until 19
constexpr uint32_t kRaygenGroup = 0u, kSkyGroup = 1u, kGroundGroup = 2u;
constexpr uint32_t kGroups = 3u, kMissRecords = 1u, kHitRecords = 1u;
//@@ step 19 until 20
constexpr uint32_t kRaygenGroup = 0u, kSkyGroup = 1u, kGroundGroup = 2u, kCloudGroup = 3u;
constexpr uint32_t kGroups = 4u, kMissRecords = 1u, kHitRecords = 2u;
//@@ step 20
constexpr uint32_t kRaygenGroup = 0u, kSkyGroup = 1u, kShadowGroup = 2u, kGroundGroup = 3u, kCloudGroup = 4u;
constexpr uint32_t kGroups = 5u, kMissRecords = 2u, kHitRecords = 2u;
//@@ step 14
} // namespace

Terrain::Terrain() : App("Terrain", "Hills, lakes and broken cloud: a height field and a cloud layer, both found by intersection shaders") {}

Result<void> Terrain::Setup()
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
//@@ step 15
        {"scene", [&] { return BuildScene(); }},
//@@ step 18
        {"picture", [&] { return MakePicture(); }},
        {"set", [&] { return MakeSet(); }},
        {"pipeline", [&] { return MakePipeline(); }},
        {"binding table", [&] { return MakeTable(); }},
//@@ step 14
    });
}
//@@ step 15

Result<void> Terrain::BuildScene()
{
    // A box around each tile: from just below the lakes to just above the tile's highest sampled point.
    std::vector<VkAabbPositionsKHR> tiles;
    float highest = kWater;
    for (uint32_t j = 0; j < kTilesDeep; ++j)
        for (uint32_t i = 0; i < kTilesAcross; ++i)
        {
            const float x0 = kLeft + kTileWide * static_cast<float>(i), z0 = kFar + kTileWide * static_cast<float>(j);
            float top = kWater;
            for (uint32_t v = 0; v < kSamples; ++v)
                for (uint32_t u = 0; u < kSamples; ++u)
                    top = std::max(top, Ground(x0 + kTileWide * static_cast<float>(u) / (kSamples - 1u),
                                               z0 + kTileWide * static_cast<float>(v) / (kSamples - 1u)));
            highest = std::max(highest, top);
            tiles.push_back({x0, kWater - 0.05f, z0, x0 + kTileWide, top + kMargin, z0 + kTileWide});
        }

    const VkBufferUsageFlags build = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR |
                                     VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    // The tiles' boxes are read by the build and, through the set, by the ground's intersection shader: kept.
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const VkAabbPositionsKHR>(tiles),
                                          build | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "tiles")
                        .MoveInto(tiles_);
        !made)
        return made;
//@@ step 19
    std::optional<Resources::Buffer> cloudBuffer;   // read by the build only
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const VkAabbPositionsKHR>(&kCloudBox, 1u),
                                          build, "cloud layer")
                        .MoveInto(cloudBuffer);
        !made)
        return made;
//@@ step 15
    auto tileAddress = tiles_->DeviceAddress();
    if (!tileAddress)
        return tileAddress.GetError();
//@@ step 19
    auto cloudAddress = cloudBuffer->DeviceAddress();
    if (!cloudAddress)
        return cloudAddress.GetError();
//@@ step 15

//@@ step 15 until 19
    // One geometry of boxes, the ground's, opaque.
//@@ step 19
    // Two geometries of boxes in one bottom level: geometry 0, the ground, opaque; geometry 1, the clouds, not opaque,
    // so that every candidate on them goes to the cloud's any-hit shader.
//@@ step 15
    auto boxes = [](VkDeviceAddress address, uint32_t count, VkGeometryFlagsKHR flags) {
        RayTracing::BlasGeometry g;
        g.geometry.sType        = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
        g.geometry.geometryType = VK_GEOMETRY_TYPE_AABBS_KHR;
        g.geometry.flags        = flags;
        g.geometry.geometry.aabbs.sType              = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_AABBS_DATA_KHR;
        g.geometry.geometry.aabbs.data.deviceAddress = address;
        g.geometry.geometry.aabbs.stride             = sizeof(VkAabbPositionsKHR);
        g.range.primitiveCount = count;
        return g;
    };
//@@ step 15 until 19
    const RayTracing::BlasGeometry ground = boxes(*tileAddress, static_cast<uint32_t>(tiles.size()), VK_GEOMETRY_OPAQUE_BIT_KHR);
    if (auto built = RayTracing::BuildBottomLevel(Device(), Allocator(), SetupPool(), Functions(), std::span(&ground, 1u), "land")
//@@ step 19
    const std::array<RayTracing::BlasGeometry, 2> geometries{
        boxes(*tileAddress, static_cast<uint32_t>(tiles.size()), VK_GEOMETRY_OPAQUE_BIT_KHR),
        boxes(*cloudAddress, 1u, 0u)};
    if (auto built = RayTracing::BuildBottomLevel(Device(), Allocator(), SetupPool(), Functions(), geometries, "land")
//@@ step 15
                         .MoveInto(land_);
        !built)
        return built;

    // One instance, where the bottom level stands: the world is the bottom level's own space.
    RayTracing::AsInstanceDesc desc;
    std::copy_n(glm::value_ptr(glm::mat4(1.f)), 16, desc.transform.begin());
    desc.blas = land_->Address();
    const auto record = RayTracing::MakeInstance(desc);
    if (!record)
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused the land");
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(), std::span(&*record, 1u), "scene")
                         .MoveInto(scene_);
        !built)
        return built;
//@@ step 15 until 19
    LogInfo() << LogCategory() << tiles.size() << " tiles, the highest box top " << highest + kMargin
              << ": a bottom level of " << land_->Size() << " bytes" << End();
//@@ step 19
    LogInfo() << LogCategory() << tiles.size() << " tiles, the highest box top " << highest + kMargin
              << ", and the cloud layer: a bottom level of " << land_->Size() << " bytes" << End();
//@@ step 15
    return Ok();
}
//@@ step 18

Result<void> Terrain::MakePicture()
{
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}

Result<void> Terrain::MakeSet()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
//@@ step 18 until 20
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
//@@ step 20
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR,
                                    VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR)
//@@ step 18
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_INTERSECTION_BIT_KHR)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteAccelerationStructure(1, scene_->Handle())
        .WriteBuffer(2, tiles_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Terrain::MakePipeline()
{
    RayTracing::RtPipelineBuilder rt;
    const uint32_t camera  = rt.AddShader(ShaderPath("Shaders/camera.rgen"));
    const uint32_t sky     = rt.AddShader(ShaderPath("Shaders/sky.rmiss"));
//@@ step 20
    const uint32_t shadow  = rt.AddShader(ShaderPath("Shaders/shadow.rmiss"));
//@@ step 18
    const uint32_t ground  = rt.AddShader(ShaderPath("Shaders/terrain.rint"));
//@@ step 19
    const uint32_t layer   = rt.AddShader(ShaderPath("Shaders/cloud.rint"));
    const uint32_t gaps    = rt.AddShader(ShaderPath("Shaders/cloud.rahit"));
//@@ step 18
    const uint32_t surface = rt.AddShader(ShaderPath("Shaders/surface.rchit"));
    rt.AddGeneralGroup(camera);                          // group 0, kRaygenGroup
    rt.AddGeneralGroup(sky);                             // group 1, kSkyGroup: miss index 0
//@@ step 18 until 20
    rt.AddProceduralHitGroup(ground, surface);           // group 2, kGroundGroup: geometry 0's hit record
//@@ step 19 until 20
    rt.AddProceduralHitGroup(layer, surface, gaps);      // group 3, kCloudGroup: geometry 1's hit record
//@@ step 18 until 20
    return rt.SetMaxRecursionDepth(1u).AddDescriptorSetLayout(setLayout_->Handle()).Build(Device()).MoveInto(pipeline_);
//@@ step 20
    rt.AddGeneralGroup(shadow);                          // group 2, kShadowGroup: miss index 1
    rt.AddProceduralHitGroup(ground, surface);           // group 3, kGroundGroup: geometry 0's hit record
    rt.AddProceduralHitGroup(layer, surface, gaps);      // group 4, kCloudGroup: geometry 1's hit record
    // The closest-hit shader traces the ground's shadow rays: two levels deep.
    return rt.SetMaxRecursionDepth(2u).AddDescriptorSetLayout(setLayout_->Handle()).Build(Device()).MoveInto(pipeline_);
//@@ step 18
}

Result<void> Terrain::MakeTable()
{
    VkPhysicalDeviceRayTracingPipelinePropertiesKHR rt{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR};
    VkPhysicalDeviceProperties2 properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    properties.pNext = &rt;
    vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);
    const VkDeviceSize handleSize = rt.shaderGroupHandleSize, base = rt.shaderGroupBaseAlignment;
    const VkDeviceSize stride = RayTracing::AlignUp(handleSize, rt.shaderGroupHandleAlignment);

    // The ray generation region, one record; the miss region, kMissRecords; the hit region, kHitRecords, one for each
    // geometry of the bottom level: each region on the base alignment.
    const VkDeviceSize raygenSize = RayTracing::AlignUp(stride, base);
    const VkDeviceSize missAt     = raygenSize;
    const VkDeviceSize hitAt      = RayTracing::AlignUp(missAt + kMissRecords * stride, base);
    const VkDeviceSize bytes      = hitAt + kHitRecords * stride;

    std::vector<std::byte> handles(kGroups * handleSize);
    Result<void> called = Core::Call("vkGetRayTracingShaderGroupHandlesKHR", [&] {
        return Functions().vkGetRayTracingShaderGroupHandlesKHR(Device().Handle(), pipeline_->Handle(), 0u, kGroups,
                                                                handles.size(), handles.data());
    });
    if (!called)
        return called;
    if (auto made = Resources::BufferBuilder()
                        .SetSize(bytes + base)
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
    const VkDeviceAddress start = RayTracing::AlignUp(*address, base);
    std::byte* table = static_cast<std::byte*>(table_->MappedData()) + (start - *address);
    auto put = [&](VkDeviceSize offset, uint32_t group) {
        std::memcpy(table + offset, handles.data() + group * handleSize, handleSize);
    };
    put(0u, kRaygenGroup);
    put(missAt, kSkyGroup);
//@@ step 20
    put(missAt + stride, kShadowGroup);
//@@ step 18
    put(hitAt, kGroundGroup);
//@@ step 19
    put(hitAt + stride, kCloudGroup);
//@@ step 18
    if (auto flushed = table_->Flush(); !flushed)
        return flushed;

    raygenRegion_ = {start, raygenSize, raygenSize};
    missRegion_   = {start + missAt, stride, kMissRecords * stride};
    hitRegion_    = {start + hitAt, stride, kHitRecords * stride};
    LogInfo() << LogCategory() << "the binding table: " << bytes << " bytes, " << kMissRecords << " miss records at "
              << missAt << ", " << kHitRecords << " hit records at " << hitAt << End();
    return Ok();
}
//@@ step 14

Result<void> Terrain::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 18

    // The rays write the picture, in GENERAL; one ray for each of its pixels.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    pipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, pipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    Functions().vkCmdTraceRaysKHR(cb, &raygenRegion_, &missRegion_, &hitRegion_, &callableRegion_, TargetWidth(),
                                  TargetHeight(), 1u);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 14

//@@ step 14 until 18
    // The target: cleared to the horizon's colour, then left as the framework expects.
//@@ step 18
    // The picture onto the target, which is then left as the framework expects.
//@@ step 14
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//@@ step 14 until 18
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kHorizon, 1u, &all);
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
