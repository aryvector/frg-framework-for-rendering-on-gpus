//@@ step 15
#include "Planet.hpp"

//@@ step 18
#include <Common/Maths.hpp>
//@@ step 17
#include <Core/Log.hpp>
//@@ step 15
#include <Framework/Steps.hpp>
//@@ step 19
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 17
#include <RayTracing/AccelerationInputs.hpp>
#include <Sync/Sync.hpp>
//@@ step 15

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 15 until 19
constexpr VkClearColorValue kHorizon{{0.56f, 0.68f, 0.86f, 1.f}};   // the sky at the horizon: the shader's kHorizon
//@@ step 18
// The custom indices: which material each instance has (the shader's tables).
constexpr uint32_t kFloorMaterial = 0u, kPlanetMaterial = 1u, kMoonMaterial = 2u, kLampMaterial = 3u;
// The masks: which rays may hit an instance. The shader's rays from the eye carry 0x01, its rays towards the lamp 0x02.
constexpr uint8_t kSeenAndShadows = 0x03u;   // the eye sees it, and it casts a shadow
constexpr uint8_t kSeenOnly       = 0x01u;   // the eye sees it; the rays towards the lamp pass through it
//@@ step 19

constexpr uint32_t kGroup = 8u;   // the shader's local size, 8 x 8
//@@ step 15
} // namespace

Planet::Planet() : App("Planet", "A chequered planet, its moon and a lamp: two bottom levels, four instances")
{
    AddOption("tilt", "Degrees the planet's axis leans", tilt_);
    AddOption("spin", "Degrees the planet has turned about its axis", spin_);
    AddOption("lamp_angle", "Degrees the lamp has gone around the planet", lampAngle_);
}

Result<void> Planet::Setup()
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
//@@ step 17
        {"sphere", [&] { return BuildBottom(Common::MakeSphere(1.f, 64u, 32u), sphereMesh_, sphere_); }},
        {"plane", [&] { return BuildBottom(Common::MakePlane(1.f, 1u), planeMesh_, plane_); }},
//@@ step 18
        {"top level", [&] { return BuildScene(); }},
//@@ step 19
        {"picture", [&] { return MakePicture(); }},
        {"set", [&] { return MakeSet(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 15
    });
}
//@@ step 17

Result<void> Planet::BuildStructure(VkAccelerationStructureTypeKHR type, const VkAccelerationStructureGeometryKHR& geometry,
                                   uint32_t primitives, Structure& out)
{
    const Devices::DeviceFunctions& vk = Functions();
    if (auto loaded = vk.Require("vkCmdBuildAccelerationStructuresKHR"); !loaded)
        return loaded;

    // 1. What is built, and how many bytes the device wants for it.
    VkAccelerationStructureBuildGeometryInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
    info.type          = type;
    info.flags         = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
    info.mode          = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
    info.geometryCount = 1u;
    info.pGeometries   = &geometry;
    VkAccelerationStructureBuildSizesInfoKHR sizes{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
    vk.vkGetAccelerationStructureBuildSizesKHR(Device().Handle(), VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info,
                                               &primitives, &sizes);

    // 2. The buffer the structure lives in, and the structure on it.
    if (auto made = Resources::BufferBuilder()
                        .SetSize(sizes.accelerationStructureSize)
                        .AddUsage(VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR |
                                  VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                        .SetMemory(GpuMemory::MemoryUsage::DeviceLocal)
                        .Build(Device(), Allocator())
                        .MoveInto(out.storage);
        !made)
        return made;
    VkAccelerationStructureCreateInfoKHR create{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR};
    create.buffer = out.storage->Handle();
    create.size   = sizes.accelerationStructureSize;
    create.type   = type;
    Result<void> called = Core::Call("vkCreateAccelerationStructureKHR", [&] {
        return vk.vkCreateAccelerationStructureKHR(Device().Handle(), &create, nullptr, &out.handle);
    });
    if (!called)
        return called;
    out.bytes = sizes.accelerationStructureSize;

    // 3. Scratch memory for the build, at an address the device accepts: a multiple of its alignment.
    VkPhysicalDeviceAccelerationStructurePropertiesKHR limits{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR};
    VkPhysicalDeviceProperties2 properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    properties.pNext = &limits;
    vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);
    const VkDeviceSize alignment = limits.minAccelerationStructureScratchOffsetAlignment;
    auto scratch = Resources::BufferBuilder()
                       .SetSize(sizes.buildScratchSize + alignment)
                       .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                       .SetMemory(GpuMemory::MemoryUsage::DeviceLocal)
                       .Build(Device(), Allocator());
    if (!scratch)
        return scratch.GetError();
    auto scratchAddress = scratch->DeviceAddress();
    if (!scratchAddress)
        return scratchAddress.GetError();
    info.dstAccelerationStructure  = out.handle;
    info.scratchData.deviceAddress = RayTracing::AlignUp(*scratchAddress, alignment);

    // 4. The build, and a barrier after it: what it wrote, visible to the builds and the shaders that read it later.
    VkAccelerationStructureBuildRangeInfoKHR range{};
    range.primitiveCount = primitives;
    const VkAccelerationStructureBuildRangeInfoKHR* ranges = &range;
    if (auto built = Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
            vk.vkCmdBuildAccelerationStructuresKHR(cb, 1u, &info, &ranges);
            Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                                      VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
                                      VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR |
                                          VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                      VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
        });
        !built)
        return built;

    // 5. Where it is: what an instance names its bottom level by.
    VkAccelerationStructureDeviceAddressInfoKHR where{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
    where.accelerationStructure = out.handle;
    out.address = vk.vkGetAccelerationStructureDeviceAddressKHR(Device().Handle(), &where);
    return Ok();
}

Result<void> Planet::BuildBottom(const Common::Mesh& mesh, MeshBuffers& buffers, Structure& out)
{
    // The mesh where a build reads it: by address, so both usages, on both buffers.
    const VkBufferUsageFlags usage =
        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(mesh.vertices), usage)
                        .MoveInto(buffers.vertices);
        !made)
        return made;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(mesh.indices), usage)
                        .MoveInto(buffers.indices);
        !made)
        return made;
    auto vertexAddress = buffers.vertices->DeviceAddress();
    if (!vertexAddress)
        return vertexAddress.GetError();
    auto indexAddress = buffers.indices->DeviceAddress();
    if (!indexAddress)
        return indexAddress.GetError();
    // A Vertex3D is a position, a normal and a uv: the build reads the position, the first 12 bytes of every 32.
    RayTracing::TriangleMeshDesc desc;
    desc.vertexAddress = *vertexAddress;
    desc.vertexCount   = static_cast<uint32_t>(mesh.vertices.size());
    desc.vertexStride  = sizeof(Common::Vertex3D);
    desc.indexAddress  = *indexAddress;
    desc.indexCount    = static_cast<uint32_t>(mesh.indices.size());
    if (const auto problems = RayTracing::ValidateTriangles(desc); !problems.empty())
        return Failed(ErrorCode::InvalidArgument, "a mesh: " + problems.front());
    const RayTracing::BlasGeometry triangles = RayTracing::DescribeTriangles(desc);
    if (auto built = BuildStructure(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, triangles.geometry,
                                    triangles.range.primitiveCount, out);
        !built)
        return built;
    LogInfo() << LogCategory() << "a mesh of " << triangles.range.primitiveCount << " triangles: a bottom level of "
              << out.bytes << " bytes" << End();
    return Ok();
}
//@@ step 18

glm::vec3 Planet::LampPosition() const
{
    const float around = glm::radians(lampAngle_);
    return {2.6f * std::cos(around), 1.9f, 2.6f * std::sin(around)};
}

Result<void> Planet::BuildScene()
{
    const glm::mat4 one(1.f);
    const glm::vec3 x{1.f, 0.f, 0.f}, y{0.f, 1.f, 0.f}, z{0.f, 0.f, 1.f};
    struct Row final
    {
        const Structure* mesh;
        glm::mat4        place;
        uint32_t         material;
        uint8_t          mask;
    };
    // In the order they are stored, which is not the order of their materials. Read each product from the right.
    const Row rows[] = {
        // The planet: turned about its own axis, the axis leant over, then lifted a little.
        {&sphere_,
         glm::translate(one, {0.f, 0.3f, 0.f}) * glm::rotate(one, glm::radians(tilt_), z) * glm::rotate(one, glm::radians(spin_), y),
         kPlanetMaterial, kSeenAndShadows},
        // The lamp: a small sphere around the light itself.
        {&sphere_, glm::translate(one, LampPosition()) * glm::scale(one, glm::vec3{0.15f}), kLampMaterial, kSeenOnly},
        // The floor: the square, 16 metres across, a metre under the origin.
        {&plane_, glm::translate(one, {0.f, -1.f, 0.f}) * glm::scale(one, glm::vec3{16.f}), kFloorMaterial, kSeenAndShadows},
        // The moon: the same sphere, smaller, its axis leant away from the eye.
        {&sphere_,
         glm::translate(one, {-1.75f, 0.55f, 1.1f}) * glm::rotate(one, glm::radians(-35.f), x) * glm::scale(one, glm::vec3{0.36f}),
         kMoonMaterial, kSeenAndShadows},
    };
    std::vector<VkAccelerationStructureInstanceKHR> records;
    for (const Row& row : rows)
    {
        RayTracing::AsInstanceDesc desc;
        std::copy_n(glm::value_ptr(row.place), 16, desc.transform.begin());   // column by column, as glm keeps it
        desc.customIndex = row.material;
        desc.mask        = row.mask;
        desc.blas        = row.mesh->address;
        const auto record = RayTracing::MakeInstance(desc);
        if (!record)
            return Failed(ErrorCode::InvalidArgument, "MakeInstance refused instance " + std::to_string(records.size()));
        records.push_back(*record);
    }
    // A build reads the records at an address that is a multiple of 16, and nothing promises a buffer's address is one:
    // the buffer is made 15 bytes larger than the records, and they go at its first address that is.
    const std::span<const VkAccelerationStructureInstanceKHR> all(records);
    if (auto made = Resources::BufferBuilder()
                        .SetSize(all.size_bytes() + 15u)
                        .AddUsage(VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR |
                                  VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                        .SetMemory(GpuMemory::MemoryUsage::HostVisible)
                        .SetDebugName("instances")
                        .Build(Device(), Allocator())
                        .MoveInto(instances_);
        !made)
        return made;
    auto start = instances_->DeviceAddress();
    if (!start)
        return start.GetError();
    const VkDeviceAddress address = RayTracing::AlignUp(*start, 16u);
    if (auto written = instances_->Write(std::as_bytes(all), address - *start); !written)
        return written;

    VkAccelerationStructureGeometryKHR geometry{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
    geometry.geometryType                          = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    geometry.geometry.instances.sType              = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
    geometry.geometry.instances.data.deviceAddress = address;
    if (auto built = BuildStructure(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, geometry,
                                    static_cast<uint32_t>(records.size()), scene_);
        !built)
        return built;
    LogInfo() << LogCategory() << records.size() << " instances of 2 bottom levels: a top level of " << scene_.bytes << " bytes"
              << End();
    return Ok();
}
//@@ step 19

Result<void> Planet::MakePicture()
{
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}

Result<void> Planet::MakeSet()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_COMPUTE_BIT)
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
        .WriteAccelerationStructure(1, scene_.handle)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Planet::MakePipeline()
{
    // The groups that cover the picture: its size divided by the group's, rounded up.
    groups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {kGroup, kGroup, 1u});
    const auto problems =
        Pipelines::ValidateDispatch(groups_, {kGroup, kGroup, 1u}, Pipelines::QueryComputeLimits(Device().PhysicalHandle()));
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << "the picture: " << TargetWidth() << " x " << TargetHeight() << ", " << groups_.x << " x "
              << groups_.y << " groups of 8 x 8" << End();
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/planet.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Light))
        .Build(Device())
        .MoveInto(pipeline_);
}
//@@ step 15

Result<void> Planet::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 19

    // The shader writes the picture: in GENERAL, the layout a storage image is written in.
    const VkImage picture = picture_->Handle();
    const Light   light{LampPosition(), 0.f};
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    pipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, pipeline_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Light), &light);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 15

//@@ step 15 until 19
    // The target: cleared to the horizon's colour, then left as the framework expects.
//@@ step 19
    // The picture onto the target, which is then left as the framework expects.
//@@ step 15
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//@@ step 15 until 19
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kHorizon, 1u, &all);
//@@ step 19
    const VkOffset3D corner{static_cast<int32_t>(TargetWidth()), static_cast<int32_t>(TargetHeight()), 1};
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = corner;
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[1]  = corner;
    vkCmdBlitImage(cb, picture, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &blit,
                   VK_FILTER_NEAREST);
//@@ step 15
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}
//@@ step 17

Result<void> Planet::Cleanup()
{
    // The structures are Vulkan handles the app made itself: nothing else destroys them. Their buffers follow, as
    // members. Cleanup also runs after a Setup that failed, perhaps before there was a device: the device is asked for
    // only where a structure exists.
//@@ step 17 until 18
    for (Structure* s : {&sphere_, &plane_})
//@@ step 18
    for (Structure* s : {&scene_, &sphere_, &plane_})
//@@ step 17
        if (s->handle != VK_NULL_HANDLE)
        {
            Functions().vkDestroyAccelerationStructureKHR(Device().Handle(), s->handle, nullptr);
            s->handle = VK_NULL_HANDLE;
        }
    return Ok();
}
//@@ step 15

} // namespace Apps
//@@ end
