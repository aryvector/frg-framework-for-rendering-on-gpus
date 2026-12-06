//@@ step 14
#include "Asteroids.hpp"

//@@ step 17
#include <Common/CpuRandom.hpp>
#include <Common/Maths.hpp>
//@@ step 16
#include <Common/Shapes.hpp>
#include <Core/Log.hpp>
//@@ step 14
#include <Framework/Steps.hpp>
//@@ step 17
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 16
#include <RayTracing/AccelerationInputs.hpp>
#include <Sync/Sync.hpp>
//@@ step 14

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 14 until 17
constexpr VkClearColorValue kSpace{{0.01f, 0.012f, 0.03f, 1.f}};   // empty space: the shader's colour where no star is
//@@ step 16

// ---- The rocks (given in the README). ----

// Three spheres of radius 1 at three levels of detail (slices around, stacks from pole to pole), made lumpy.
constexpr uint32_t kSlices[3] = {10u, 20u, 40u};
constexpr uint32_t kStacks[3] = {5u, 10u, 20u};

// How far a rock's surface is from its centre in the direction p (a point of the unit sphere): lumps of two sizes.
float Lumps(const glm::vec3& p)
{
    return 1.f + 0.22f * std::sin(2.7f * p.x + 1.3f) * std::sin(3.1f * p.y + 0.4f) * std::sin(2.3f * p.z + 2.2f) +
           0.10f * std::sin(6.1f * p.x + 0.5f) * std::sin(5.3f * p.y) * std::sin(6.7f * p.z + 1.1f);
}

// ---- The app's own. ----
//@@ step 17

// The camera.
constexpr glm::vec3 kEye{0.f, 1.7f, 5.6f};
constexpr float     kFovY = 50.f;   // degrees, top to bottom
constexpr float     kNear = 1.f;
constexpr float     kFar  = 12.f;

constexpr uint32_t kGroup = 8u;   // the shader's local size, 8 x 8
//@@ step 16

// The rocks are built once, to be traced, and compacted: both flags at the build.
constexpr VkBuildAccelerationStructureFlagsKHR kCompactable =
    VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_COMPACTION_BIT_KHR | VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
//@@ step 14
} // namespace

Asteroids::Asteroids() : App("Asteroids", "A moon in a belt of rocks; three structures compacted, their sizes as bars")
{
    AddOption("count", "How many rocks in the belt: from 30 to 300", count_);
    AddOption("tilt", "Degrees the belt is tilted about x", tilt_);
}

Result<void> Asteroids::Setup()
{
    if (count_ < 30u || count_ > 300u)
        return Failed(ErrorCode::InvalidArgument, "--count must be from 30 to 300; it is " + std::to_string(count_));
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations()
                 .RequireExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)
                 .RequireExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)
                 .RequireExtension(VK_KHR_RAY_QUERY_EXTENSION_NAME)
                 .Require(&VkPhysicalDeviceAccelerationStructureFeaturesKHR::accelerationStructure)
                 .Require(&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery)
                 .Require(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress)
                 .Require(&VkPhysicalDeviceVulkan12Features::scalarBlockLayout);
             return CreateDevice(std::move(features));
         }},
//@@ step 16
        {"rocks", [&] { return MakeRocks(); }},
        {"bottom levels", [&] { return BuildRocks(); }},
//@@ step 18
        {"compacted sizes", [&] { return AskCompactedSizes(); }},
//@@ step 19
        {"compaction", [&] { return Compact(); }},
//@@ step 17
        {"top level", [&] { return BuildBelt(); }},
        {"picture", [&] { return MakePicture(); }},
        {"set", [&] { return MakeSet(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 14
    });
}
//@@ step 16

Result<void> Asteroids::MakeRocks()
{
    for (uint32_t k = 0u; k < 3u; ++k)
    {
        // The sphere's points pushed out or in by the lumps; its indices as they are.
        const Common::Mesh     sphere = Common::MakeSphere(1.f, kSlices[k], kStacks[k]);
        std::vector<glm::vec3> points;
        for (const Common::Vertex3D& v : sphere.vertices)
            points.push_back(v.position * Lumps(v.position));
        Rock& rock = rocks_[k];
        // A build reads them by their addresses, and so does the shader, for the struck triangle's corners.
        const VkBufferUsageFlags usage = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR |
                                         VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
        const std::string name = "rock " + std::to_string(k);
        if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const glm::vec3>(points), usage, name + " points")
                            .MoveInto(rock.points);
            !made)
            return made;
        if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(sphere.indices), usage,
                                              name + " indices")
                            .MoveInto(rock.indices);
            !made)
            return made;
        auto pointsAddress = rock.points->DeviceAddress();
        if (!pointsAddress)
            return pointsAddress.GetError();
        auto indicesAddress = rock.indices->DeviceAddress();
        if (!indicesAddress)
            return indicesAddress.GetError();
        rock.pointsAddress  = *pointsAddress;
        rock.indicesAddress = *indicesAddress;
        rock.triangles      = static_cast<uint32_t>(sphere.indices.size() / 3u);
    }
    return Ok();
}

// A buffer of `bytes` and a structure on it, with its address: for a build, and for a compacted copy.
Result<void> Asteroids::MakeStructure(VkAccelerationStructureTypeKHR type, VkDeviceSize bytes, Structure& out)
{
    const Devices::DeviceFunctions& vk = Functions();
    if (auto made = Resources::BufferBuilder()
                        .SetSize(bytes)
                        .AddUsage(VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR |
                                  VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                        .SetMemory(GpuMemory::MemoryUsage::DeviceLocal)
                        .Build(Device(), Allocator())
                        .MoveInto(out.storage);
        !made)
        return made;
    VkAccelerationStructureCreateInfoKHR create{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR};
    create.buffer = out.storage->Handle();
    create.size   = bytes;
    create.type   = type;
    Result<void> called = Core::Call("vkCreateAccelerationStructureKHR", [&] {
        return vk.vkCreateAccelerationStructureKHR(Device().Handle(), &create, nullptr, &out.handle);
    });
    if (!called)
        return called;
    out.bytes = bytes;
    VkAccelerationStructureDeviceAddressInfoKHR where{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
    where.accelerationStructure = out.handle;
    out.address = vk.vkGetAccelerationStructureDeviceAddressKHR(Device().Handle(), &where);
    return Ok();
}

Result<void> Asteroids::BuildStructure(VkAccelerationStructureTypeKHR type, const VkAccelerationStructureGeometryKHR& geometry,
                                       uint32_t primitives, VkBuildAccelerationStructureFlagsKHR flags, Structure& out)
{
    const Devices::DeviceFunctions& vk = Functions();
    if (auto loaded = vk.Require("vkCmdBuildAccelerationStructuresKHR"); !loaded)
        return loaded;

    // 1. What is built, and how many bytes the device wants for it.
    VkAccelerationStructureBuildGeometryInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
    info.type          = type;
    info.flags         = flags;
    info.mode          = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
    info.geometryCount = 1u;
    info.pGeometries   = &geometry;
    VkAccelerationStructureBuildSizesInfoKHR sizes{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
    vk.vkGetAccelerationStructureBuildSizesKHR(Device().Handle(), VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info,
                                               &primitives, &sizes);

    // 2. The structure, on a buffer of its own.
    if (auto made = MakeStructure(type, sizes.accelerationStructureSize, out); !made)
        return made;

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

    // 4. The build, and a barrier after it: what it wrote, visible to the commands that read it later.
    VkAccelerationStructureBuildRangeInfoKHR range{};
    range.primitiveCount = primitives;
    const VkAccelerationStructureBuildRangeInfoKHR* ranges = &range;
    return Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
        vk.vkCmdBuildAccelerationStructuresKHR(cb, 1u, &info, &ranges);
        Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                                  VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
                                  VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR |
                                      VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                  VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
    });
}

Result<void> Asteroids::BuildRocks()
{
    for (uint32_t k = 0u; k < 3u; ++k)
    {
        Rock& rock = rocks_[k];
        RayTracing::TriangleMeshDesc mesh;
        mesh.vertexAddress = rock.pointsAddress;
        mesh.vertexCount   = static_cast<uint32_t>(rock.points->Size() / sizeof(glm::vec3));
        mesh.vertexStride  = sizeof(glm::vec3);
        mesh.indexAddress  = rock.indicesAddress;
        mesh.indexCount    = rock.triangles * 3u;
        if (const auto problems = RayTracing::ValidateTriangles(mesh); !problems.empty())
            return Failed(ErrorCode::InvalidArgument, "rock " + std::to_string(k) + "'s mesh: " + problems.front());
        const RayTracing::BlasGeometry geometry = RayTracing::DescribeTriangles(mesh);
        if (auto built = BuildStructure(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, geometry.geometry,
                                        geometry.range.primitiveCount, kCompactable, rock.built);
            !built)
            return built;
    }
    return Ok();
}
//@@ step 18

Result<void> Asteroids::AskCompactedSizes()
{
    const Devices::DeviceFunctions& vk = Functions();
    if (auto loaded = vk.Require("vkCmdWriteAccelerationStructuresPropertiesKHR"); !loaded)
        return loaded;

    // A pool of three queries, one for each rock, of the compacted-size type.
    VkQueryPoolCreateInfo create{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
    create.queryType  = VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR;
    create.queryCount = 3u;
    VkQueryPool pool{VK_NULL_HANDLE};
    Result<void> called = Core::Call("vkCreateQueryPool", [&] {
        return vkCreateQueryPool(Device().Handle(), &create, nullptr, &pool);
    });
    if (!called)
        return called;

    // Reset first: a query must be unavailable when it is written. Then the three sizes, written by the GPU.
    const VkAccelerationStructureKHR structures[3] = {rocks_[0].built.handle, rocks_[1].built.handle,
                                                      rocks_[2].built.handle};
    auto asked = Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
        vkCmdResetQueryPool(cb, pool, 0u, 3u);
        vk.vkCmdWriteAccelerationStructuresPropertiesKHR(cb, 3u, structures,
                                                         VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR, pool, 0u);
    });

    // Read as Lesson 81 reads a query: 64-bit values, each followed by its availability, without waiting
    // (ImmediateSubmit has waited for the commands already). The pool is destroyed whatever happened.
    uint64_t       results[3][2] = {};
    const VkResult read = asked ? vkGetQueryPoolResults(Device().Handle(), pool, 0u, 3u, sizeof(results), results,
                                                        sizeof(results[0]),
                                                        VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT)
                                : VK_ERROR_UNKNOWN;
    vkDestroyQueryPool(Device().Handle(), pool, nullptr);
    if (!asked)
        return asked;
    if (read != VK_SUCCESS)
        return Failed(ErrorCode::VulkanCallFailed, "vkGetQueryPoolResults of the compacted sizes: " + std::to_string(read));
    for (uint32_t k = 0u; k < 3u; ++k)
    {
        if (results[k][1] == 0u || results[k][0] == 0u)
            return Failed(ErrorCode::VulkanCallFailed, "rock " + std::to_string(k) + "'s compacted size did not come back");
        compactedBytes_[k] = results[k][0];
    }

    // What the bars show: each rock's compacted size as a share of its size as built, and all three together's.
    VkDeviceSize built = 0u, compacted = 0u;
    for (uint32_t k = 0u; k < 3u; ++k)
    {
        const Rock& rock = rocks_[k];
        LogInfo() << LogCategory() << "rock " << k << ", " << rock.triangles << " triangles: built " << rock.built.bytes
                  << " bytes, compacted " << compactedBytes_[k] << End();
        kept_[static_cast<int>(k)] = static_cast<float>(compactedBytes_[k]) / static_cast<float>(rock.built.bytes);
        built += rock.built.bytes;
        compacted += compactedBytes_[k];
    }
    kept_[3] = static_cast<float>(compacted) / static_cast<float>(built);
    return Ok();
}
//@@ step 19

Result<void> Asteroids::Compact()
{
    const Devices::DeviceFunctions& vk = Functions();
    if (auto loaded = vk.Require("vkCmdCopyAccelerationStructureKHR"); !loaded)
        return loaded;

    // A structure of the compacted size for each rock, and the three copies in compact mode.
    for (uint32_t k = 0u; k < 3u; ++k)
        if (auto made = MakeStructure(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, compactedBytes_[k], rocks_[k].compacted);
            !made)
            return made;
    if (auto copied = Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
            for (const Rock& rock : rocks_)
            {
                VkCopyAccelerationStructureInfoKHR copy{VK_STRUCTURE_TYPE_COPY_ACCELERATION_STRUCTURE_INFO_KHR};
                copy.src  = rock.built.handle;
                copy.dst  = rock.compacted.handle;
                copy.mode = VK_COPY_ACCELERATION_STRUCTURE_MODE_COMPACT_KHR;
                vk.vkCmdCopyAccelerationStructureKHR(cb, &copy);
            }
            Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                                      VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
                                      VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR |
                                          VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                      VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
        });
        !copied)
        return copied;

    // The originals are no longer needed: their memory is what compaction gives back.
    VkDeviceSize before = 0u, after = 0u;
    for (Rock& rock : rocks_)
    {
        before += rock.built.storage->Size();
        after += rock.compacted.storage->Size();
        vk.vkDestroyAccelerationStructureKHR(Device().Handle(), rock.built.handle, nullptr);
        rock.built.handle = VK_NULL_HANDLE;
        rock.built.storage.reset();
    }
    LogInfo() << LogCategory() << "the rocks' structures: " << before << " bytes of buffers before compaction, " << after
              << " after" << End();
    return Ok();
}
//@@ step 17

Result<void> Asteroids::BuildBelt()
{
    // The moon first: rock 2 at the middle, custom index 3. Then the belt, five draws for each rock, in this order.
    const glm::mat4 one(1.f);
    const glm::mat4 tilt = glm::rotate(one, glm::radians(tilt_), glm::vec3{1.f, 0.f, 0.f});
    std::vector<VkAccelerationStructureInstanceKHR> records;
    const auto add = [&](const glm::mat4& place, uint32_t customIndex, uint32_t rock) -> Result<void> {
        RayTracing::AsInstanceDesc desc;
        std::copy_n(glm::value_ptr(place), 16, desc.transform.begin());   // glm keeps a matrix column by column
        desc.customIndex = customIndex;
//@@ step 17 until 19
        desc.blas        = rocks_[rock].built.address;
//@@ step 19
        desc.blas        = rocks_[rock].compacted.address;
//@@ step 17
        const auto record = RayTracing::MakeInstance(desc);
        if (!record)
            return Failed(ErrorCode::InvalidArgument, "MakeInstance refused record " + std::to_string(records.size()));
        records.push_back(*record);
        return Ok();
    };
    if (auto added = add(tilt * glm::scale(one, glm::vec3{0.9f}), 3u, 2u); !added)
        return added;
    Common::CpuRandom random;
    for (uint32_t i = 0u; i < count_; ++i)
    {
        const float     angle  = random.Range(0.f, 2.f * Common::kPi);
        const float     radius = random.Range(1.6f, 2.9f);
        const float     height = random.Range(-0.15f, 0.15f);
        const float     size   = random.Range(0.05f, 0.14f);
        const float     turn   = random.Range(0.f, 2.f * Common::kPi);
        const glm::vec3 at{radius * std::cos(angle), height, radius * std::sin(angle)};
        const glm::mat4 place = tilt * glm::translate(one, at) *
                                glm::rotate(one, turn, glm::normalize(at + glm::vec3{0.f, 1.f, 0.f})) *
                                glm::scale(one, glm::vec3{size});
        if (auto added = add(place, i % 3u, i % 3u); !added)
            return added;
    }

    // A build reads the records at an address that is a multiple of 16, and nothing promises a buffer's address is one:
    // the buffer is made 15 bytes larger than the records, and they go at its first address that is.
    const std::span<const VkAccelerationStructureInstanceKHR> all(records);
    if (auto made = Resources::BufferBuilder()
                        .SetSize(all.size_bytes() + 15u)
                        .AddUsage(VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR |
                                  VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                        .SetMemory(GpuMemory::MemoryUsage::HostVisible)
                        .SetDebugName("belt instances")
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
    return BuildStructure(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, geometry, static_cast<uint32_t>(records.size()),
                          VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR, belt_);
}

Result<void> Asteroids::MakePicture()
{
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}

Result<void> Asteroids::MakeSet()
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
        .WriteAccelerationStructure(1, belt_.handle)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Asteroids::MakePipeline()
{
    groups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {kGroup, kGroup, 1u});
    const auto problems =
        Pipelines::ValidateDispatch(groups_, {kGroup, kGroup, 1u}, Pipelines::QueryComputeLimits(Device().PhysicalHandle()));
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/asteroids.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Frame))
        .Build(Device())
        .MoveInto(pipeline_);
}
//@@ step 14

Result<void> Asteroids::ExecuteIteration(FRG::Framework::Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 17

    // The push constants: the camera, the four shares the bars show, and each rock's two addresses.
    const float     aspect = static_cast<float>(TargetWidth()) / static_cast<float>(TargetHeight());
    const glm::mat4 worldToClip =
        Common::Perspective(glm::radians(kFovY), aspect, kNear, kFar) * Common::LookAt(kEye, glm::vec3{0.f});
    Frame constants{};
    constants.clipToWorld = glm::inverse(worldToClip);
    constants.kept        = kept_;
    for (uint32_t k = 0u; k < 3u; ++k)
    {
        constants.points[k]  = rocks_[k].pointsAddress;
        constants.indices[k] = rocks_[k].indicesAddress;
    }

    // The shader writes the picture: in GENERAL, the layout a storage image is written in.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    pipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, pipeline_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Frame), &constants);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 14

//@@ step 14 until 17
    // The target: cleared to empty space, then left as the framework expects.
//@@ step 17
    // The picture onto the target, which is then left as the framework expects.
//@@ step 14
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//@@ step 14 until 17
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kSpace, 1u, &all);
//@@ step 17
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
//@@ step 16

Result<void> Asteroids::Cleanup()
{
    // The structures are Vulkan handles the app made itself: nothing else destroys them. Cleanup also runs after a
    // Setup that failed, perhaps before there was a device: the device is asked for only where a structure exists.
    std::vector<Structure*> all;
//@@ step 17
    all.push_back(&belt_);
//@@ step 16
    for (Rock& rock : rocks_)
    {
//@@ step 19
        all.push_back(&rock.compacted);
//@@ step 16
        all.push_back(&rock.built);
    }
    for (Structure* s : all)
        if (s->handle != VK_NULL_HANDLE)
        {
            Functions().vkDestroyAccelerationStructureKHR(Device().Handle(), s->handle, nullptr);
            s->handle = VK_NULL_HANDLE;
        }
    return Ok();
}
//@@ step 14

} // namespace Apps
//@@ end
