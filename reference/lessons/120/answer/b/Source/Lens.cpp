//@@ step 14
#include "Lens.hpp"

//@@ step 15
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
//@@ step 14
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 16
#include <RayTracing/RtPipelineBuilder.hpp>
//@@ step 14

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 14 until 16
// Until the rays draw: the target cleared to the sky's colour at the horizon.
constexpr VkClearColorValue kHorizon{{0.80f, 0.86f, 0.92f, 1.f}};
//@@ step 15
constexpr uint32_t kPillars = 8u;
constexpr float    kRing    = 5.f;   // the pillars stand this far from the camera, one every 45 degrees
//@@ step 16
// The groups, in the order they are added: the binding table's records name them by these numbers.
constexpr uint32_t kRaygenGroup = 0u, kMissGroup = 1u, kHitGroup = 2u;
//@@ step 14
} // namespace

Lens::Lens() : App("Lens", "A ring of pillars seen from its middle: a pinhole and a fisheye, side by side")
{
    AddOption("pinhole_fov", "Degrees the pinhole sees across, more than 0 and less than 180", pinholeFov_);
    AddOption("fisheye_fov", "Degrees the fisheye sees across its circle, more than 0 and at most 360", fisheyeFov_);
    AddOption("yaw", "Degrees the camera is turned to the right", yaw_);
}

Result<void> Lens::Setup()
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
        {"camera", [&] { return MakeCamera(); }},
//@@ step 15
        {"scene", [&] { return BuildScene(); }},
//@@ step 16
        {"picture", [&] { return MakePicture(); }},
        {"set", [&] { return MakeSet(); }},
        {"pipeline", [&] { return MakePipeline(); }},
        {"binding table", [&] { return MakeTable(); }},
//@@ step 14
    });
}

Result<void> Lens::MakeCamera()
{
    if (!(pinholeFov_ > 0.f && pinholeFov_ < 180.f))
        return Failed(ErrorCode::InvalidArgument, "--pinhole_fov must be more than 0 and less than 180");
    if (!(fisheyeFov_ > 0.f && fisheyeFov_ <= 360.f))
        return Failed(ErrorCode::InvalidArgument, "--fisheye_fov must be more than 0 and at most 360");
    const float turn = glm::radians(yaw_);
    CameraBlock block{};
    block.eye         = {0.f, 1.5f, 0.f};
    block.pinholeTan  = std::tan(glm::radians(pinholeFov_) * 0.5f);
    block.forward     = {std::sin(turn), 0.f, -std::cos(turn)};
    block.fisheyeHalf = glm::radians(fisheyeFov_) * 0.5f;
    block.right       = {std::cos(turn), 0.f, std::sin(turn)};
    block.up          = {0.f, 1.f, 0.f};
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const CameraBlock>(&block, 1u),
                                          VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, "camera")
                        .MoveInto(camera_);
        !made)
        return made;
    LogInfo() << LogCategory() << "the camera: a pinhole of " << pinholeFov_ << " degrees, a fisheye of " << fisheyeFov_
              << ", turned " << yaw_ << "; its block " << sizeof(CameraBlock) << " bytes" << End();
    return Ok();
}
//@@ step 15

Result<void> Lens::BuildScene()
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
    if (auto built = bottom(Common::MakePlane(1.f, 1u), "floor", floor_); !built)
        return built;
    if (auto built = bottom(Common::MakeCube(1.f), "pillar", pillar_); !built)
        return built;

    // The floor first, custom index 0; then pillar k, k times 45 degrees to the right of straight ahead, custom index
    // 8 - k: stored in another order than their custom indices, the colours' numbers.
    std::vector<VkAccelerationStructureInstanceKHR> records;
    auto add = [&](const glm::mat4& place, uint32_t customIndex,
                   const RayTracing::AccelerationStructure& mesh) -> Result<void> {
        RayTracing::AsInstanceDesc desc;
        std::copy_n(glm::value_ptr(place), 16, desc.transform.begin());
        desc.customIndex = customIndex;
        desc.blas        = mesh.Address();
        const auto record = RayTracing::MakeInstance(desc);
        if (!record)
            return Failed(ErrorCode::InvalidArgument, "MakeInstance refused an instance");
        records.push_back(*record);
        return Ok();
    };
    const glm::mat4 one(1.f);
    if (auto added = add(glm::scale(one, glm::vec3{400.f}), 0u, *floor_); !added)
        return added;
    for (uint32_t k = 0; k < kPillars; ++k)
    {
        const float     around = glm::radians(45.f * static_cast<float>(k));
        const glm::mat4 place  = glm::translate(one, {kRing * std::sin(around), 1.5f, -kRing * std::cos(around)}) *
                                glm::scale(one, {0.6f, 3.f, 0.6f});
        if (auto added = add(place, kPillars - k, *pillar_); !added)
            return added;
    }
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                               std::span<const VkAccelerationStructureInstanceKHR>(records), "ring")
                         .MoveInto(scene_);
        !built)
        return built;
    LogInfo() << LogCategory() << "the floor and " << kPillars << " pillars: a top level of " << scene_->Size() << " bytes"
              << End();
    return Ok();
}
//@@ step 16

Result<void> Lens::MakePicture()
{
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}

Result<void> Lens::MakeSet()
{
    // Lesson 30's set layout and allocator: the picture, the scene, and the camera's uniform block, for the stage
    // that reads them, the ray generation stage.
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteAccelerationStructure(1, scene_->Handle())
        .WriteBuffer(2, camera_->Handle(), 0u, sizeof(CameraBlock), VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Lens::MakePipeline()
{
    RayTracing::RtPipelineBuilder rt;
    const uint32_t lens  = rt.AddShader(ShaderPath("Shaders/lens.rgen"));
    const uint32_t sky   = rt.AddShader(ShaderPath("Shaders/sky.rmiss"));
    const uint32_t scene = rt.AddShader(ShaderPath("Shaders/scene.rchit"));
    rt.AddGeneralGroup(lens);         // group 0, kRaygenGroup
    rt.AddGeneralGroup(sky);          // group 1, kMissGroup
    rt.AddTriangleHitGroup(scene);    // group 2, kHitGroup
    return rt.SetMaxRecursionDepth(1u).AddDescriptorSetLayout(setLayout_->Handle()).Build(Device()).MoveInto(pipeline_);
}

Result<void> Lens::MakeTable()
{
    VkPhysicalDeviceRayTracingPipelinePropertiesKHR rt{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR};
    VkPhysicalDeviceProperties2 properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    properties.pNext = &rt;
    vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);
    const VkDeviceSize handleSize = rt.shaderGroupHandleSize, base = rt.shaderGroupBaseAlignment;
    const VkDeviceSize stride = RayTracing::AlignUp(handleSize, rt.shaderGroupHandleAlignment);

    // Three regions of one record each, each starting on the base alignment.
    const VkDeviceSize raygenSize = RayTracing::AlignUp(stride, base);
    const VkDeviceSize missAt     = raygenSize;
    const VkDeviceSize hitAt      = RayTracing::AlignUp(missAt + stride, base);
    const VkDeviceSize bytes      = hitAt + stride;

    std::vector<std::byte> handles(3u * handleSize);
    Result<void> called = Core::Call("vkGetRayTracingShaderGroupHandlesKHR", [&] {
        return Functions().vkGetRayTracingShaderGroupHandlesKHR(Device().Handle(), pipeline_->Handle(), 0u, 3u,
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
    put(missAt, kMissGroup);
    put(hitAt, kHitGroup);
    if (auto flushed = table_->Flush(); !flushed)
        return flushed;

    raygenRegion_ = {start, raygenSize, raygenSize};
    missRegion_   = {start + missAt, stride, stride};
    hitRegion_    = {start + hitAt, stride, stride};
    return Ok();
}
//@@ step 14

Result<void> Lens::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 16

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

//@@ step 14 until 16
    // The target: cleared to the sky's colour at the horizon, then left as the framework expects.
//@@ step 16
    // The picture onto the target, which is then left as the framework expects.
//@@ step 14
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//@@ step 14 until 16
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kHorizon, 1u, &all);
//@@ step 16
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
