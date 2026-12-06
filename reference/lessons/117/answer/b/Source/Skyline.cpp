//@@ step 14
#include "Skyline.hpp"

//@@ step 16
#include <Common/CpuRandom.hpp>
#include <Common/Maths.hpp>
//@@ step 14
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 17
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 16
#include <Sync/Sync.hpp>
//@@ step 14

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{

//@@ step 16
// ---- The city and the drones (given in the README). ----

// The city: kBlocks x kBlocks towers, one every kStreet, centred on the origin.
constexpr uint32_t kBlocks     = 16u;
constexpr float    kStreet     = 0.5f;
constexpr float    kTowerWidth = 0.3f;

// Where each tower stands, how tall it is and its colour: two draws each, in this order, from one generator with its
// default seed.
std::vector<Skyline::Tower> PlanCity()
{
    Common::CpuRandom           random;
    std::vector<Skyline::Tower> towers;
    for (uint32_t row = 0u; row < kBlocks; ++row)
        for (uint32_t column = 0u; column < kBlocks; ++column)
        {
            Skyline::Tower tower{};
            tower.at.x       = (static_cast<float>(column) - 0.5f * static_cast<float>(kBlocks - 1u)) * kStreet;
            tower.at.y       = (static_cast<float>(row) - 0.5f * static_cast<float>(kBlocks - 1u)) * kStreet;
            const float u    = random.Uniform();
            tower.height     = 0.25f + 1.5f * u * u;
            tower.colour     = random.Below(4u);
            towers.push_back(tower);
        }
    return towers;
}

//@@ step 17
// Drone d's centre in a frame: on a circle about the city's middle, at its own height, half of them each way round.
constexpr float kDroneRadius = 0.16f;
glm::vec3 DroneAt(uint32_t d, uint64_t frame)
{
    const float radius = 1.2f + 0.45f * static_cast<float>(d);
    const float height = 0.9f + 0.2f * static_cast<float>(d % 6u);
    const float speed  = (d % 2u == 0u ? 1.f : -1.f) * (0.20f - 0.012f * static_cast<float>(d));   // radians a frame
    const float angle  = 1.05f * static_cast<float>(d) + speed * static_cast<float>(frame);
    return {radius * std::cos(angle), height, radius * std::sin(angle)};
}

//@@ step 16
// ---- The app's own. ----

//@@ step 17
constexpr uint32_t kGroup = 8u;   // the shader's local size, 8 x 8

//@@ step 16
// Built once and traced every frame: the shapes and the city. Rebuilt every frame: the drones.
constexpr VkBuildAccelerationStructureFlagsKHR kTraceOften = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
//@@ step 17
constexpr VkBuildAccelerationStructureFlagsKHR kBuildOften = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_BUILD_BIT_KHR;
//@@ step 16

// A transform for an instance, as AsInstanceDesc keeps it: glm keeps a matrix column by column too.
std::array<float, 16> Columns(const glm::mat4& m)
{
    std::array<float, 16> out{};
    std::copy_n(glm::value_ptr(m), 16, out.begin());
    return out;
}
//@@ step 16 until 17

//@@ step 14 until 17
// The colour the target is cleared to, until there is a picture.
constexpr VkClearColorValue kSky{{0.70f, 0.78f, 0.88f, 1.f}};
//@@ step 14
} // namespace

Skyline::Skyline() : App("Skyline", "A city built once and drones rebuilt every frame: two top levels, traced together")
{
    AddOption("drones", "How many drones fly through the city: from 1 to 12", drones_);
}

Result<void> Skyline::Setup()
{
    if (drones_ < 1u || drones_ > 12u)
        return Failed(ErrorCode::InvalidArgument, "--drones must be from 1 to 12; it is " + std::to_string(drones_));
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
//@@ step 16
        {"shapes", [&] { return MakeShapes(); }},
        {"city", [&] { return MakeCity(); }},
//@@ step 17
        {"ring", [&] { return MakeRing(); }},
        {"picture", [&] { return MakePicture(); }},
        {"sets", [&] { return MakeSets(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 14
    });
}

//@@ step 16
Result<void> Skyline::CreateStructure(VkAccelerationStructureTypeKHR type, const VkAccelerationStructureGeometryKHR& geometry,
                                      uint32_t primitives, VkBuildAccelerationStructureFlagsKHR flags, Structure& out)
{
    const Devices::DeviceFunctions& vk = Functions();
    if (auto loaded = vk.Require("vkCmdBuildAccelerationStructuresKHR"); !loaded)
        return loaded;

    // 1. How many bytes the device wants for it.
    VkAccelerationStructureBuildGeometryInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
    info.type          = type;
    info.flags         = flags;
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
    out.flags = flags;

    // 3. Scratch at an address the device accepts, kept with the structure for every build of it.
    VkPhysicalDeviceAccelerationStructurePropertiesKHR limits{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR};
    VkPhysicalDeviceProperties2 properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    properties.pNext = &limits;
    vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);
    const VkDeviceSize alignment = limits.minAccelerationStructureScratchOffsetAlignment;
    if (auto made = Resources::BufferBuilder()
                        .SetSize(sizes.buildScratchSize + alignment)
                        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                        .SetMemory(GpuMemory::MemoryUsage::DeviceLocal)
                        .Build(Device(), Allocator())
                        .MoveInto(out.scratch);
        !made)
        return made;
    auto at = out.scratch->DeviceAddress();
    if (!at)
        return at.GetError();
    out.scratchAddress = RayTracing::AlignUp(*at, alignment);

    // 4. Where it is: what an instance names a bottom level by.
    VkAccelerationStructureDeviceAddressInfoKHR where{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
    where.accelerationStructure = out.handle;
    out.address = vk.vkGetAccelerationStructureDeviceAddressKHR(Device().Handle(), &where);
    return Ok();
}

// A build of the structure from the geometry, with the scratch kept for it.
void Skyline::RecordBuild(VkCommandBuffer cb, VkAccelerationStructureTypeKHR type,
                          const VkAccelerationStructureGeometryKHR& geometry, uint32_t primitives,
                          const Structure& structure) const
{
    VkAccelerationStructureBuildGeometryInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
    info.type                      = type;
    info.flags                     = structure.flags;
    info.mode                      = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
    info.dstAccelerationStructure  = structure.handle;
    info.geometryCount             = 1u;
    info.pGeometries               = &geometry;
    info.scratchData.deviceAddress = structure.scratchAddress;
    VkAccelerationStructureBuildRangeInfoKHR range{};
    range.primitiveCount = primitives;
    const VkAccelerationStructureBuildRangeInfoKHR* ranges = &range;
    Functions().vkCmdBuildAccelerationStructuresKHR(cb, 1u, &info, &ranges);
}

// A build in Setup, waited for: the build and a barrier after it, so later builds and the shader see what it wrote.
Result<void> Skyline::BuildNow(VkAccelerationStructureTypeKHR type, const VkAccelerationStructureGeometryKHR& geometry,
                               uint32_t primitives, const Structure& structure)
{
    return Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
        RecordBuild(cb, type, geometry, primitives, structure);
        Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                                  VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
                                  VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR |
                                      VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                  VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
    });
}

// A shape's bottom level: its points (read out of Vertex3D by its stride) and indices in buffers a build reads.
Result<void> Skyline::MakeShape(const Common::Mesh& mesh, const char* name, Structure& out)
{
    const VkBufferUsageFlags usage =
        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    auto points = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(mesh.vertices), usage, name);
    if (!points)
        return points.GetError();
    auto indices = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(mesh.indices), usage, name);
    if (!indices)
        return indices.GetError();
    auto vertexAddress = points->DeviceAddress();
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
    const RayTracing::BlasGeometry geometry = RayTracing::DescribeTriangles(desc);
    shapeBuffers_.push_back(std::move(*points));
    shapeBuffers_.push_back(std::move(*indices));
    if (auto made = CreateStructure(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, geometry.geometry,
                                    geometry.range.primitiveCount, kTraceOften, out);
        !made)
        return made;
    return BuildNow(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, geometry.geometry, geometry.range.primitiveCount, out);
}

Result<void> Skyline::MakeShapes()
{
    if (auto made = MakeShape(Common::MakeCube(1.f), "cube", cube_); !made)
        return made;
    return MakeShape(Common::MakeSphere(1.f, 16u, 8u), "sphere", sphere_);
}

// The geometry of a top level over the records in a buffer made 15 bytes larger than they are. A build reads them at an
// address that is a multiple of 16, and nothing promises a buffer's address is one: they go at its first address that
// is, `at` bytes in.
static Result<void> DescribeInstances(const Resources::Buffer& records, VkAccelerationStructureGeometryKHR& out,
                                      VkDeviceSize& at)
{
    auto start = records.DeviceAddress();
    if (!start)
        return start.GetError();
    const VkDeviceAddress address = RayTracing::AlignUp(*start, 16u);
    at = address - *start;
    out                                       = {VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
    out.geometryType                          = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    out.geometry.instances.sType              = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
    out.geometry.instances.data.deviceAddress = address;
    return Ok();
}

Result<void> Skyline::MakeCity()
{
    // One record a tower: the unit cube made the tower's size, then stood on the ground where it is; its colour as
    // its custom index.
    std::vector<VkAccelerationStructureInstanceKHR> records;
    for (const Tower& tower : PlanCity())
    {
        RayTracing::AsInstanceDesc desc;
        desc.transform   = Columns(glm::translate(glm::mat4(1.f), glm::vec3{tower.at.x, 0.5f * tower.height, tower.at.y}) *
                                   glm::scale(glm::mat4(1.f), glm::vec3{kTowerWidth, tower.height, kTowerWidth}));
        desc.customIndex = tower.colour;
        desc.blas        = cube_.address;
        const auto record = RayTracing::MakeInstance(desc);
        if (!record)
            return Failed(ErrorCode::InvalidArgument, "MakeInstance refused tower " + std::to_string(records.size()));
        records.push_back(*record);
    }
    towers_ = static_cast<uint32_t>(records.size());
    const std::span<const VkAccelerationStructureInstanceKHR> all(records);
    if (auto made = Resources::BufferBuilder()
                        .SetSize(all.size_bytes() + 15u)
                        .AddUsage(VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR |
                                  VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                        .SetMemory(GpuMemory::MemoryUsage::HostVisible)
                        .SetDebugName("towers")
                        .Build(Device(), Allocator())
                        .MoveInto(cityRecords_);
        !made)
        return made;
    VkDeviceSize at = 0u;
    if (auto described = DescribeInstances(*cityRecords_, cityGeometry_, at); !described)
        return described;
    if (auto written = cityRecords_->Write(std::as_bytes(all), at); !written)
        return written;
    if (auto made = CreateStructure(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, cityGeometry_, towers_, kTraceOften, city_);
        !made)
        return made;
    LogInfo() << LogCategory() << "the city: " << towers_ << " towers, one top level, built once" << End();
    return BuildNow(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, cityGeometry_, towers_, city_);
}

//@@ step 17
// The drones' records for a frame, written into a slot's buffer: the unit sphere made a drone's size, then put where
// the frame has it; its number as its custom index.
Result<void> Skyline::WriteDrones(uint64_t frame, Slot& slot) const
{
    std::vector<VkAccelerationStructureInstanceKHR> records;
    for (uint32_t d = 0u; d < drones_; ++d)
    {
        RayTracing::AsInstanceDesc desc;
        desc.transform   = Columns(glm::translate(glm::mat4(1.f), DroneAt(d, frame)) *
                                   glm::scale(glm::mat4(1.f), glm::vec3{kDroneRadius}));
        desc.customIndex = d;
        desc.blas        = sphere_.address;
        const auto record = RayTracing::MakeInstance(desc);
        if (!record)
            return Failed(ErrorCode::InvalidArgument, "MakeInstance refused drone " + std::to_string(d));
        records.push_back(*record);
    }
    return slot.records->Write(std::as_bytes(std::span(records)), slot.recordsAt);
}

Result<void> Skyline::MakeRing()
{
    // Each slot: a buffer for the drones' records, and a top level made for them. Both slots are built once here, from
    // frame 0's drones: frame 0 traces the other slot as the last frame's, and a top level must be built to be traced.
    for (Slot& slot : slots_)
    {
        if (auto made = Resources::BufferBuilder()
                            .SetSize(drones_ * sizeof(VkAccelerationStructureInstanceKHR) + 15u)
                            .AddUsage(VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR |
                                      VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                            .SetMemory(GpuMemory::MemoryUsage::HostVisible)
                            .SetDebugName("drones")
                            .Build(Device(), Allocator())
                            .MoveInto(slot.records);
            !made)
            return made;
        if (auto described = DescribeInstances(*slot.records, slot.geometry, slot.recordsAt); !described)
            return described;
        if (auto made = CreateStructure(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, slot.geometry, drones_, kBuildOften,
                                        slot.drones);
            !made)
            return made;
        if (auto written = WriteDrones(0u, slot); !written)
            return written;
        if (auto built = BuildNow(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, slot.geometry, drones_, slot.drones); !built)
            return built;
    }
    LogInfo() << LogCategory() << "the drones: " << drones_ << ", one top level in each of " << ring_.Slots()
              << " slots, rebuilt every frame" << End();
    return Ok();
}

Result<void> Skyline::MakePicture()
{
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}

Result<void> Skyline::MakeSets()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(2)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 3)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    // Slot s's set: the city, slot s's drones as this frame's, and the other slot's as the last frame's.
    for (uint32_t s = 0u; s < ring_.Slots(); ++s)
    {
        if (auto made = sets_->Allocate(*setLayout_).MoveInto(slots_[s].set); !made)
            return made;
        Descriptors::DescriptorWriter()
            .WriteImage(0, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .WriteAccelerationStructure(1, city_.handle)
            .WriteAccelerationStructure(2, slots_[s].drones.handle)
            .WriteAccelerationStructure(3, slots_[(s + 1u) % ring_.Slots()].drones.handle)
            .Update(Device(), slots_[s].set);
    }
    return Ok();
}

Result<void> Skyline::MakePipeline()
{
    groups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {kGroup, kGroup, 1u});
    const auto problems =
        Pipelines::ValidateDispatch(groups_, {kGroup, kGroup, 1u}, Pipelines::QueryComputeLimits(Device().PhysicalHandle()));
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/skyline.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .Build(Device())
        .MoveInto(pipeline_);
}

//@@ step 14
Result<void> Skyline::ExecuteIteration(Frame& frame)
{
//@@ step 17
    // This frame's slot of the ring. The other slot keeps the last frame's drones, untouched.
    Slot& slot = slots_[ring_.SlotFor(frame.Index())];
//@@ step 18
    // Its drones' records written for this frame, and its top level rebuilt from them. The GPU reads neither slot now:
    // the framework waited for the last frame's fence.
    if (auto written = WriteDrones(frame.Index(), slot); !written)
        return written;
//@@ step 14

    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 18
    RecordBuild(cb, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, slot.geometry, drones_, slot.drones);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
//@@ step 17

    // The trace, with this slot's set: the city, this frame's drones and the last frame's.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    pipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_->Layout(), 0, 1, &slot.set, 0, nullptr);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);

    // The picture onto the target, which is then left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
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

//@@ step 14 until 17
    // Until there is a picture: the target cleared to the sky's colour, and left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kSky, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 14
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

//@@ step 16
Result<void> Skyline::Cleanup()
{
    // The structures are Vulkan handles the app made itself: nothing else destroys them. Cleanup also runs after a
    // Setup that failed, perhaps before there was a device: the device is asked for only where a structure exists.
//@@ step 16 until 17
    for (Structure* s : {&city_, &sphere_, &cube_})
//@@ step 17
    for (Structure* s : {&slots_[0].drones, &slots_[1].drones, &city_, &sphere_, &cube_})
//@@ step 16
        if (s->handle != VK_NULL_HANDLE)
        {
            Functions().vkDestroyAccelerationStructureKHR(Device().Handle(), s->handle, nullptr);
            s->handle = VK_NULL_HANDLE;
        }
    return Ok();
}

//@@ step 14
} // namespace Apps
