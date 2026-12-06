//@@ step 14
#include "Ball.hpp"

//@@ step 15
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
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
// The custom indices: which surface the closest-hit shader colours.
constexpr uint32_t kBall = 0u, kGreen = 1u;
//@@ step 18

// The groups, in the order they are added: the binding table's records name them by these numbers.
//@@ step 18 until 19
constexpr uint32_t kRaygenGroup = 0u, kSkyGroup = 1u, kHitGroup = 2u;
constexpr uint32_t kGroups = 3u, kMissRecords = 1u;
//@@ step 19
constexpr uint32_t kRaygenGroup = 0u, kSkyGroup = 1u, kShadowGroup = 2u, kHitGroup = 3u;
constexpr uint32_t kGroups = 4u, kMissRecords = 2u;
//@@ step 14
} // namespace

Ball::Ball() : App("Ball", "A golf ball on the green: normals from barycentrics, dimples in tangent space") {}

Result<void> Ball::Setup()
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

Result<void> Ball::BuildScene()
{
    // A bottom level of one mesh. The ball's two buffers are also read by the closest-hit shader, through the set:
    // they are kept as members; the green's may go when its build is done.
    auto bottom = [&](const Common::Mesh& mesh, const char* name, std::optional<Resources::Buffer>& vertices,
                      std::optional<Resources::Buffer>& indices,
                      std::optional<RayTracing::AccelerationStructure>& out) -> Result<void> {
        const VkBufferUsageFlags usage = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR |
                                         VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
        if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(mesh.vertices), usage)
                            .MoveInto(vertices);
            !made)
            return made;
        if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(mesh.indices), usage)
                            .MoveInto(indices);
            !made)
            return made;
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
    const Common::Mesh sphere = Common::MakeSphere(1.f, 16u, 8u);
    if (auto built = bottom(sphere, "ball", ballVertices_, ballIndices_, ball_); !built)
        return built;
    std::optional<Resources::Buffer> greenVertices, greenIndices;
    if (auto built = bottom(Common::MakePlane(1.f, 1u), "green", greenVertices, greenIndices, green_); !built)
        return built;

    std::vector<VkAccelerationStructureInstanceKHR> records;
    auto add = [&](const glm::mat4& place, uint32_t surface, const RayTracing::AccelerationStructure& mesh) -> Result<void> {
        RayTracing::AsInstanceDesc desc;
        std::copy_n(glm::value_ptr(place), 16, desc.transform.begin());
        desc.customIndex = surface;
        desc.blas        = mesh.Address();
        const auto record = RayTracing::MakeInstance(desc);
        if (!record)
            return Failed(ErrorCode::InvalidArgument, "MakeInstance refused an instance");
        records.push_back(*record);
        return Ok();
    };
    const glm::mat4 one(1.f);
    // The ball: tipped 30 degrees towards the camera and turned 20 about the vertical, so its poles are not straight up.
    const glm::mat4 ball = glm::translate(one, {0.f, 1.f, -4.5f}) *
                           glm::rotate(one, glm::radians(20.f), glm::vec3{0.f, 1.f, 0.f}) *
                           glm::rotate(one, glm::radians(30.f), glm::vec3{1.f, 0.f, 0.f});
    if (auto added = add(ball, kBall, *ball_); !added)
        return added;
    if (auto added = add(glm::scale(one, glm::vec3{200.f}), kGreen, *green_); !added)
        return added;
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                               std::span<const VkAccelerationStructureInstanceKHR>(records), "green")
                         .MoveInto(scene_);
        !built)
        return built;
    LogInfo() << LogCategory() << "the ball, " << sphere.indices.size() / 3u << " triangles, on the green: a top level of "
              << scene_->Size() << " bytes" << End();
    return Ok();
}
//@@ step 18

Result<void> Ball::MakePicture()
{
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}

Result<void> Ball::MakeSet()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
//@@ step 18 until 19
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
//@@ step 19
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR,
                                    VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR)
//@@ step 18
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR)
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR)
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
        .WriteBuffer(2, ballVertices_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(3, ballIndices_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Ball::MakePipeline()
{
    RayTracing::RtPipelineBuilder rt;
    const uint32_t camera  = rt.AddShader(ShaderPath("Shaders/camera.rgen"));
    const uint32_t sky     = rt.AddShader(ShaderPath("Shaders/sky.rmiss"));
//@@ step 19
    const uint32_t shadow  = rt.AddShader(ShaderPath("Shaders/shadow.rmiss"));
//@@ step 18
    const uint32_t surface = rt.AddShader(ShaderPath("Shaders/surface.rchit"));
    rt.AddGeneralGroup(camera);        // group 0, kRaygenGroup
    rt.AddGeneralGroup(sky);           // group 1, kSkyGroup: miss index 0
//@@ step 18 until 19
    rt.AddTriangleHitGroup(surface);   // group 2, kHitGroup
    return rt.SetMaxRecursionDepth(1u).AddDescriptorSetLayout(setLayout_->Handle()).Build(Device()).MoveInto(pipeline_);
//@@ step 19
    rt.AddGeneralGroup(shadow);        // group 2, kShadowGroup: miss index 1
    rt.AddTriangleHitGroup(surface);   // group 3, kHitGroup
    // The closest-hit shader traces the green's shadow rays: two levels deep.
    return rt.SetMaxRecursionDepth(2u).AddDescriptorSetLayout(setLayout_->Handle()).Build(Device()).MoveInto(pipeline_);
//@@ step 18
}

Result<void> Ball::MakeTable()
{
    VkPhysicalDeviceRayTracingPipelinePropertiesKHR rt{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR};
    VkPhysicalDeviceProperties2 properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    properties.pNext = &rt;
    vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);
    const VkDeviceSize handleSize = rt.shaderGroupHandleSize, base = rt.shaderGroupBaseAlignment;
    const VkDeviceSize stride = RayTracing::AlignUp(handleSize, rt.shaderGroupHandleAlignment);

    // The ray generation region, one record; the miss region, kMissRecords records a stride apart; the hit region, one
    // record: each region on the base alignment.
    const VkDeviceSize raygenSize = RayTracing::AlignUp(stride, base);
    const VkDeviceSize missAt     = raygenSize;
    const VkDeviceSize hitAt      = RayTracing::AlignUp(missAt + kMissRecords * stride, base);
    const VkDeviceSize bytes      = hitAt + stride;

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
//@@ step 19
    put(missAt + stride, kShadowGroup);
//@@ step 18
    put(hitAt, kHitGroup);
    if (auto flushed = table_->Flush(); !flushed)
        return flushed;

    raygenRegion_ = {start, raygenSize, raygenSize};
    missRegion_   = {start + missAt, stride, kMissRecords * stride};
    hitRegion_    = {start + hitAt, stride, stride};
//@@ step 18 until 19
    LogInfo() << LogCategory() << "the binding table: " << bytes << " bytes, the miss record at " << missAt
              << ", the hit record at " << hitAt << End();
//@@ step 19
    LogInfo() << LogCategory() << "the binding table: " << bytes << " bytes, " << kMissRecords << " miss records at "
              << missAt << ", the hit record at " << hitAt << End();
//@@ step 18
    return Ok();
}
//@@ step 14

Result<void> Ball::ExecuteIteration(Frame& frame)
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
