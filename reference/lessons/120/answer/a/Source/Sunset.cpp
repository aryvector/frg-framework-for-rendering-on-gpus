//@@ step 8
#include "Sunset.hpp"

//@@ step 9
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <Core/Log.hpp>
//@@ step 8
#include <Framework/Steps.hpp>
//@@ step 11
#include <RayTracing/RtPipelineBuilder.hpp>
//@@ step 8

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 8 until 11
// Until the rays draw: the target cleared to the horizon's colour.
constexpr VkClearColorValue kHorizon{{1.00f, 0.42f, 0.12f, 1.f}};
//@@ step 9
// The custom indices: the closest-hit shader's materials.
constexpr uint32_t kGround = 0u, kStone = 1u;

// One stone: where it stands on the plain, its size, and how far it is turned about the vertical.
struct StoneDesc final
{
    float x, z, width, height, depth, turn;
};
constexpr StoneDesc kStones[] = {
    {-6.5f, -12.f, 0.8f, 2.2f, 0.6f, 30.f}, {-4.0f, -15.f, 1.0f, 3.0f, 0.6f, 10.f}, {-1.6f, -17.f, 1.1f, 3.6f, 0.6f, -5.f},
    {1.2f, -16.f, 0.9f, 2.6f, 0.6f, 15.f},  {6.0f, -14.f, 1.0f, 3.2f, 0.6f, -20.f},
};
//@@ step 11

// The groups, in the order they are added: the binding table's records name them by these numbers.
//@@ step 11 until 13
constexpr uint32_t kRaygenGroup = 0u, kSkyGroup = 1u, kHitGroup = 2u;
constexpr uint32_t kGroups = 3u, kMissRecords = 1u;
//@@ step 13
constexpr uint32_t kRaygenGroup = 0u, kSkyGroup = 1u, kShadowGroup = 2u, kHitGroup = 3u;
constexpr uint32_t kGroups = 4u, kMissRecords = 2u;
//@@ step 8
} // namespace

Sunset::Sunset() : App("Sunset", "Standing stones at sundown: a sky and a sun by miss shader, and shadow rays") {}

Result<void> Sunset::Setup()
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
//@@ step 9
        {"scene", [&] { return BuildScene(); }},
//@@ step 11
        {"picture", [&] { return MakePicture(); }},
        {"set", [&] { return MakeSet(); }},
        {"pipeline", [&] { return MakePipeline(); }},
        {"binding table", [&] { return MakeTable(); }},
//@@ step 8
    });
}
//@@ step 9

Result<void> Sunset::BuildScene()
{
    // A bottom level of one mesh, built by Lesson 118's BuildBottomLevel. The mesh's buffers are read by the build
    // only, which BuildBottomLevel waits for: they may go when this returns.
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
        const RayTracing::BlasGeometry triangles = RayTracing::DescribeTriangles(desc);
        return RayTracing::BuildBottomLevel(Device(), Allocator(), SetupPool(), Functions(), std::span(&triangles, 1u), name)
            .MoveInto(out);
    };
    if (auto built = bottom(Common::MakePlane(1.f, 1u), "ground", ground_); !built)
        return built;
    if (auto built = bottom(Common::MakeCube(1.f), "stone", stone_); !built)
        return built;

    // The plain: the square, 4,000 across; then each stone: the cube, sized, turned, stood on the plain.
    std::vector<VkAccelerationStructureInstanceKHR> records;
    auto add = [&](const glm::mat4& place, uint32_t material, const RayTracing::AccelerationStructure& mesh) -> Result<void> {
        RayTracing::AsInstanceDesc desc;
        std::copy_n(glm::value_ptr(place), 16, desc.transform.begin());
        desc.customIndex = material;
        desc.blas        = mesh.Address();
        const auto record = RayTracing::MakeInstance(desc);
        if (!record)
            return Failed(ErrorCode::InvalidArgument, "MakeInstance refused an instance");
        records.push_back(*record);
        return Ok();
    };
    const glm::mat4 one(1.f);
    if (auto added = add(glm::scale(one, glm::vec3{4000.f}), kGround, *ground_); !added)
        return added;
    for (const StoneDesc& s : kStones)
    {
        const glm::mat4 place = glm::translate(one, {s.x, s.height * 0.5f, s.z}) *
                                glm::rotate(one, glm::radians(s.turn), glm::vec3{0.f, 1.f, 0.f}) *
                                glm::scale(one, {s.width, s.height, s.depth});
        if (auto added = add(place, kStone, *stone_); !added)
            return added;
    }
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                               std::span<const VkAccelerationStructureInstanceKHR>(records), "plain")
                         .MoveInto(scene_);
        !built)
        return built;
    LogInfo() << LogCategory() << "the plain and " << std::size(kStones) << " stones: a top level of " << scene_->Size()
              << " bytes" << End();
    return Ok();
}
//@@ step 11

Result<void> Sunset::MakePicture()
{
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}

Result<void> Sunset::MakeSet()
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

Result<void> Sunset::MakePipeline()
{
    // Lesson 119's builder: the stages, then the groups that name them, in the order the binding table expects.
    RayTracing::RtPipelineBuilder rt;
    const uint32_t camera  = rt.AddShader(ShaderPath("Shaders/camera.rgen"));
    const uint32_t sky     = rt.AddShader(ShaderPath("Shaders/sky.rmiss"));
//@@ step 13
    const uint32_t shadow  = rt.AddShader(ShaderPath("Shaders/shadow.rmiss"));
//@@ step 11
    const uint32_t surface = rt.AddShader(ShaderPath("Shaders/surface.rchit"));
    rt.AddGeneralGroup(camera);        // group 0, kRaygenGroup
    rt.AddGeneralGroup(sky);           // group 1, kSkyGroup: miss index 0
//@@ step 11 until 13
    rt.AddTriangleHitGroup(surface);   // group 2, kHitGroup
    return rt.SetMaxRecursionDepth(1u).AddDescriptorSetLayout(setLayout_->Handle()).Build(Device()).MoveInto(pipeline_);
//@@ step 13
    rt.AddGeneralGroup(shadow);        // group 2, kShadowGroup: miss index 1
    rt.AddTriangleHitGroup(surface);   // group 3, kHitGroup
    // The closest-hit shader traces the shadow ray: two levels deep.
    return rt.SetMaxRecursionDepth(2u).AddDescriptorSetLayout(setLayout_->Handle()).Build(Device()).MoveInto(pipeline_);
//@@ step 11
}

Result<void> Sunset::MakeTable()
{
    // The device's numbers for the table (Lesson 119, Step 2 measured them here: 32, 16 and 32).
    VkPhysicalDeviceRayTracingPipelinePropertiesKHR rt{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR};
    VkPhysicalDeviceProperties2 properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    properties.pNext = &rt;
    vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);
    const VkDeviceSize handleSize = rt.shaderGroupHandleSize, base = rt.shaderGroupBaseAlignment;
    const VkDeviceSize stride = RayTracing::AlignUp(handleSize, rt.shaderGroupHandleAlignment);

    // Where each region starts, from the table's start: each on the base alignment.
    const VkDeviceSize raygenSize = RayTracing::AlignUp(stride, base);
    const VkDeviceSize missAt     = raygenSize;
    const VkDeviceSize hitAt      = RayTracing::AlignUp(missAt + kMissRecords * stride, base);
    const VkDeviceSize bytes      = hitAt + stride;

    // Every group's handle, handleSize bytes each, in group order.
    std::vector<std::byte> handles(kGroups * handleSize);
    Result<void> called = Core::Call("vkGetRayTracingShaderGroupHandlesKHR", [&] {
        return Functions().vkGetRayTracingShaderGroupHandlesKHR(Device().Handle(), pipeline_->Handle(), 0u, kGroups,
                                                                handles.size(), handles.data());
    });
    if (!called)
        return called;

    // The table: base more bytes than it needs, so that its start can be moved up to a multiple of base.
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
//@@ step 13
    put(missAt + stride, kShadowGroup);
//@@ step 11
    put(hitAt, kHitGroup);
    if (auto flushed = table_->Flush(); !flushed)
        return flushed;

    raygenRegion_ = {start, raygenSize, raygenSize};
    missRegion_   = {start + missAt, stride, kMissRecords * stride};
    hitRegion_    = {start + hitAt, stride, stride};
//@@ step 11 until 13
    LogInfo() << LogCategory() << "the binding table: " << bytes << " bytes, the miss record at " << missAt
              << ", the hit record at " << hitAt << End();
//@@ step 13
    LogInfo() << LogCategory() << "the binding table: " << bytes << " bytes, " << kMissRecords << " miss records at "
              << missAt << ", the hit record at " << hitAt << End();
//@@ step 11
    return Ok();
}
//@@ step 8

Result<void> Sunset::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 11

    // The rays write the picture, in GENERAL; one ray for each of its pixels.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    pipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, pipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    Functions().vkCmdTraceRaysKHR(cb, &raygenRegion_, &missRegion_, &hitRegion_, &callableRegion_, TargetWidth(),
                                  TargetHeight(), 1u);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 8

//@@ step 8 until 11
    // The target: cleared to the horizon's colour, then left as the framework expects.
//@@ step 11
    // The picture onto the target, which is then left as the framework expects.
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
