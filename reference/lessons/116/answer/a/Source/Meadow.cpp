//@@ step 8
#include "Meadow.hpp"

//@@ step 10
#include <Common/CpuRandom.hpp>
#include <Common/Maths.hpp>
#include <Core/Log.hpp>
//@@ step 12
#include <Descriptors/DescriptorCommands.hpp>
//@@ step 8
#include <Framework/Steps.hpp>
//@@ step 12
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 10
#include <Sync/Sync.hpp>
//@@ step 8

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 8 until 12
constexpr VkClearColorValue kSky{{0.80f, 0.88f, 0.95f, 1.f}};   // the sky at the horizon: the shader's kSkyLow
//@@ step 10

// ---- The meadow (given in the README). ----

// The field: kRows x kRows blades, one every kSpacing, centred on the origin.
constexpr uint32_t kRows      = 32u;
constexpr float    kSpacing   = 0.1f;
constexpr float    kHalfWidth = 0.022f;   // half a blade's width at its root; it narrows to nothing at the tip

// A blade: kLevels pairs of points up its two edges and one point at the tip, nine points and seven triangles.
constexpr uint32_t kLevels         = 4u;
constexpr uint32_t kPointsPerBlade = 2u * kLevels + 1u;

// The wind: how far a blade bends at a time, in seconds.
constexpr float kPeriod = 2.f;    // seconds for one sway
constexpr float kWave   = 1.5f;   // radians of phase for each unit of x: the gust runs across the field

// Where each blade grows: four draws each, in this order, from one generator with its default seed.
std::vector<Meadow::Blade> PlantBlades()
{
    Common::CpuRandom          random;
    std::vector<Meadow::Blade> blades;
    for (uint32_t row = 0u; row < kRows; ++row)
        for (uint32_t column = 0u; column < kRows; ++column)
        {
            const float   x = (static_cast<float>(column) - 0.5f * static_cast<float>(kRows - 1u)) * kSpacing;
            const float   z = (static_cast<float>(row) - 0.5f * static_cast<float>(kRows - 1u)) * kSpacing;
            Meadow::Blade blade{};
            blade.root.x = x + random.Range(-0.4f, 0.4f) * kSpacing;
            blade.root.y = z + random.Range(-0.4f, 0.4f) * kSpacing;
            blade.height = random.Range(0.35f, 0.65f);
            blade.facing = random.Range(0.f, Common::kPi);
            blades.push_back(blade);
        }
    return blades;
}

// Every blade's nine points at a time: a blade's centre line leans downwind (+x) by bend x h^2 x its height at the
// share h of its height, so its root stays put and its tip goes furthest; bend rises and falls with the gust.
void ShapeBlades(const std::vector<Meadow::Blade>& blades, float wind, float seconds, std::vector<glm::vec3>& points)
{
    points.resize(blades.size() * kPointsPerBlade);
    for (size_t b = 0; b < blades.size(); ++b)
    {
        const Meadow::Blade& blade = blades[b];
        const float bend = wind * (0.55f + 0.45f * std::sin(2.f * Common::kPi * seconds / kPeriod - kWave * blade.root.x));
        const glm::vec3 across{std::cos(blade.facing), 0.f, std::sin(blade.facing)};
        for (uint32_t k = 0u; k <= kLevels; ++k)
        {
            const float     h = static_cast<float>(k) / static_cast<float>(kLevels);
            const glm::vec3 centre{blade.root.x + bend * h * h * blade.height, h * blade.height, blade.root.y};
            if (k == kLevels)
            {
                points[b * kPointsPerBlade + 2u * k] = centre;
                break;
            }
            const glm::vec3 side = across * (kHalfWidth * (1.f - h));
            points[b * kPointsPerBlade + 2u * k]      = centre - side;
            points[b * kPointsPerBlade + 2u * k + 1u] = centre + side;
        }
    }
}

// Seven triangles a blade: two between each level and the next, one up to the tip.
std::vector<uint32_t> BladeIndices(size_t blades)
{
    std::vector<uint32_t> indices;
    for (uint32_t b = 0u; b < blades; ++b)
    {
        const uint32_t first = b * kPointsPerBlade;
        for (uint32_t k = 0u; k + 1u < kLevels; ++k)
            for (uint32_t i : {2u * k, 2u * k + 1u, 2u * k + 2u, 2u * k + 1u, 2u * k + 3u, 2u * k + 2u})
                indices.push_back(first + i);
        for (uint32_t i : {2u * kLevels - 2u, 2u * kLevels - 1u, 2u * kLevels})
            indices.push_back(first + i);
    }
    return indices;
}

// ---- The app's own. ----
//@@ step 13

constexpr float kFramesPerSecond = 24.f;   // frame N is at N / 24 seconds
//@@ step 12

// The camera.
constexpr glm::vec3 kEye{0.f, 1.5f, 5.2f};
constexpr glm::vec3 kLookAt{0.f, 0.2f, 0.f};
constexpr float     kFovY = 50.f;   // degrees, top to bottom
constexpr float     kNear = 1.f;
constexpr float     kFar  = 30.f;

constexpr uint32_t kGroup = 8u;   // the shader's local size, 8 x 8
//@@ step 10

// The meadow is refitted every frame, and the top level updated: both are built to allow it, and to build fast.
constexpr VkBuildAccelerationStructureFlagsKHR kUpdatable =
    VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR | VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_BUILD_BIT_KHR;
//@@ step 8
} // namespace

Meadow::Meadow() : App("Meadow", "A field of grass swaying in the wind: one bottom level, refitted every frame")
{
    AddOption("wind", "How far the wind bends a blade's tip, as a share of its height: from 0 to 1", wind_);
}

Result<void> Meadow::Setup()
{
    if (!(wind_ >= 0.f && wind_ <= 1.f))
        return Failed(ErrorCode::InvalidArgument, "--wind must be from 0 to 1; it is " + std::to_string(wind_));
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations()
                 .RequireExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)
                 .RequireExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)
                 .RequireExtension(VK_KHR_RAY_QUERY_EXTENSION_NAME)
                 .RequireExtension(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME)
                 .Require(&VkPhysicalDeviceAccelerationStructureFeaturesKHR::accelerationStructure)
                 .Require(&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery)
                 .Require(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress);
             return CreateDevice(std::move(features));
         }},
//@@ step 10
        {"meadow", [&] { return MakeMeadow(); }},
        {"meadow's bottom level", [&] { return BuildGrass(); }},
//@@ step 11
        {"leaf", [&] { return MakeLeaf(); }},
        {"leaf's bottom level", [&] { return BuildLeaf(); }},
        {"top level", [&] { return BuildField(); }},
//@@ step 12
        {"picture", [&] { return MakePicture(); }},
        {"set layout", [&] { return MakeSetLayout(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 8
    });
}
//@@ step 10

Result<void> Meadow::MakeMeadow()
{
    // The blades, and their points in the first frame's shape: the shape the bottom level is built from. The indices
    // never change: a refit keeps the triangles and moves their corners.
    blades_ = PlantBlades();
    ShapeBlades(blades_, wind_, 0.f, points_);
    const std::vector<uint32_t> indices = BladeIndices(blades_.size());

    // A build reads its inputs by their addresses; the CPU writes the points again every frame, so they stay where it
    // can reach them: host-visible memory.
    const VkBufferUsageFlags usage =
        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const glm::vec3>(points_), usage, "blade points")
                        .MoveInto(vertices_);
        !made)
        return made;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(indices), usage, "blade indices")
                        .MoveInto(indices_);
        !made)
        return made;

    auto vertexAddress = vertices_->DeviceAddress();
    if (!vertexAddress)
        return vertexAddress.GetError();
    auto indexAddress = indices_->DeviceAddress();
    if (!indexAddress)
        return indexAddress.GetError();
    RayTracing::TriangleMeshDesc mesh;
    mesh.vertexAddress = *vertexAddress;
    mesh.vertexCount   = static_cast<uint32_t>(points_.size());
    mesh.vertexStride  = sizeof(glm::vec3);
    mesh.indexAddress  = *indexAddress;
    mesh.indexCount    = static_cast<uint32_t>(indices.size());
    if (const auto problems = RayTracing::ValidateTriangles(mesh); !problems.empty())
        return Failed(ErrorCode::InvalidArgument, "the blades' mesh: " + problems.front());
    grassGeometry_ = RayTracing::DescribeTriangles(mesh);
    return Ok();
}
//@@ step 11

// The leaf: a diamond in its own xy plane, 0.5 long and 0.26 wide, two triangles either side of its long axis.
Result<void> Meadow::MakeLeaf()
{
    const std::vector<glm::vec3> points{{-0.25f, 0.f, 0.f}, {0.f, -0.13f, 0.f}, {0.25f, 0.f, 0.f}, {0.f, 0.13f, 0.f}};
    const std::vector<uint32_t>  indices{0u, 1u, 2u, 0u, 2u, 3u};
    const VkBufferUsageFlags usage =
        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const glm::vec3>(points), usage, "leaf points")
                        .MoveInto(leafVertices_);
        !made)
        return made;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(indices), usage, "leaf indices")
                        .MoveInto(leafIndices_);
        !made)
        return made;
    auto vertexAddress = leafVertices_->DeviceAddress();
    if (!vertexAddress)
        return vertexAddress.GetError();
    auto indexAddress = leafIndices_->DeviceAddress();
    if (!indexAddress)
        return indexAddress.GetError();
    RayTracing::TriangleMeshDesc mesh;
    mesh.vertexAddress = *vertexAddress;
    mesh.vertexCount   = static_cast<uint32_t>(points.size());
    mesh.vertexStride  = sizeof(glm::vec3);
    mesh.indexAddress  = *indexAddress;
    mesh.indexCount    = static_cast<uint32_t>(indices.size());
    if (const auto problems = RayTracing::ValidateTriangles(mesh); !problems.empty())
        return Failed(ErrorCode::InvalidArgument, "the leaf's mesh: " + problems.front());
    leafGeometry_ = RayTracing::DescribeTriangles(mesh);
    return Ok();
}
//@@ step 10

Result<void> Meadow::BuildStructure(VkAccelerationStructureTypeKHR type, const VkAccelerationStructureGeometryKHR& geometry,
                                    uint32_t primitives, VkBuildAccelerationStructureFlagsKHR flags, Structure& out)
{
    const Devices::DeviceFunctions& vk = Functions();
    if (auto loaded = vk.Require("vkCmdBuildAccelerationStructuresKHR"); !loaded)
        return loaded;

    // 1. What is built, and how many bytes the device wants for it, for the build and for an update.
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
    out.bytes = sizes.accelerationStructureSize;
    out.flags = flags;

    // 3. Scratch memory at an address the device accepts, a multiple of its alignment: one for this build, and one
    //    the app keeps for every update of this structure, of the update's own size.
    VkPhysicalDeviceAccelerationStructurePropertiesKHR limits{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR};
    VkPhysicalDeviceProperties2 properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    properties.pNext = &limits;
    vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);
    const VkDeviceSize alignment = limits.minAccelerationStructureScratchOffsetAlignment;
    const auto makeScratch = [&](VkDeviceSize bytes, std::optional<Resources::Buffer>& buffer,
                                 VkDeviceAddress& address) -> Result<void> {
        if (auto made = Resources::BufferBuilder()
                            .SetSize(bytes + alignment)
                            .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                            .SetMemory(GpuMemory::MemoryUsage::DeviceLocal)
                            .Build(Device(), Allocator())
                            .MoveInto(buffer);
            !made)
            return made;
        auto at = buffer->DeviceAddress();
        if (!at)
            return at.GetError();
        address = RayTracing::AlignUp(*at, alignment);
        return Ok();
    };
    std::optional<Resources::Buffer> buildScratch;
    VkDeviceAddress                  buildScratchAddress{0u};
    if (auto made = makeScratch(sizes.buildScratchSize, buildScratch, buildScratchAddress); !made)
        return made;
    if ((flags & VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR) != 0u)
        if (auto made = makeScratch(sizes.updateScratchSize, out.updateScratch, out.updateScratchAddress); !made)
            return made;
    info.dstAccelerationStructure  = out.handle;
    info.scratchData.deviceAddress = buildScratchAddress;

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
    LogInfo() << LogCategory() << (type == VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR ? "a top" : "a bottom")
              << " level of " << primitives << (type == VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR ? " instances: " : " triangles: ")
              << sizes.accelerationStructureSize << " bytes; scratch " << sizes.buildScratchSize << " bytes for a build, "
              << sizes.updateScratchSize << " for an update" << End();
    return Ok();
}
//@@ step 13

// An update in place: the same structure as source and destination, the same flags it was built with, the same
// geometry with what its buffers hold now, and the scratch kept for it.
void Meadow::RecordUpdate(VkCommandBuffer cb, VkAccelerationStructureTypeKHR type,
                          const VkAccelerationStructureGeometryKHR& geometry, uint32_t primitives,
                          const Structure& structure) const
{
    VkAccelerationStructureBuildGeometryInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
    info.type                      = type;
    info.flags                     = structure.flags;
    info.mode                      = VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR;
    info.srcAccelerationStructure  = structure.handle;
    info.dstAccelerationStructure  = structure.handle;
    info.geometryCount             = 1u;
    info.pGeometries               = &geometry;
    info.scratchData.deviceAddress = structure.updateScratchAddress;
    VkAccelerationStructureBuildRangeInfoKHR range{};
    range.primitiveCount = primitives;
    const VkAccelerationStructureBuildRangeInfoKHR* ranges = &range;
    Functions().vkCmdBuildAccelerationStructuresKHR(cb, 1u, &info, &ranges);
}
//@@ step 10

Result<void> Meadow::BuildGrass()
{
    return BuildStructure(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, grassGeometry_.geometry,
                          grassGeometry_.range.primitiveCount, kUpdatable, grass_);
}
//@@ step 11

Result<void> Meadow::BuildLeaf()
{
    // The leaf never changes shape: built once, for tracing, never updated.
    return BuildStructure(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, leafGeometry_.geometry,
                          leafGeometry_.range.primitiveCount, VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR,
                          leaf_);
}

// Where the wind has carried the leaf at a time: across the meadow from the left, bobbing and turning as it goes.
RayTracing::AsInstanceDesc Meadow::LeafInstance(float seconds) const
{
    const glm::vec3 at{-2.2f + 1.4f * seconds, 1.05f + 0.12f * std::sin(3.f * seconds), 0.3f * std::cos(seconds)};
    const glm::mat4 place = glm::translate(glm::mat4(1.f), at) *
                            glm::rotate(glm::mat4(1.f), 2.f * seconds, glm::vec3{0.f, 1.f, 0.f}) *
                            glm::rotate(glm::mat4(1.f), 0.6f, glm::vec3{1.f, 0.f, 0.f});
    RayTracing::AsInstanceDesc desc;
    std::copy_n(glm::value_ptr(place), 16, desc.transform.begin());   // glm keeps a matrix column by column, as desc does
    desc.customIndex = 1u;
    desc.blas        = leaf_.address;
    return desc;
}

Result<void> Meadow::BuildField()
{
    // Two records: the whole meadow where it is, unmoved, custom index 0; the leaf where the first frame has it,
    // custom index 1.
    RayTracing::AsInstanceDesc meadow;
    meadow.transform = {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f};
    meadow.blas      = grass_.address;
    for (const RayTracing::AsInstanceDesc& desc : {meadow, LeafInstance(0.f)})
    {
        const auto record = RayTracing::MakeInstance(desc);
        if (!record)
            return Failed(ErrorCode::InvalidArgument, "MakeInstance refused record " + std::to_string(records_.size()));
        records_.push_back(*record);
    }
    // In host-visible memory too: every frame writes the leaf's record again.
    // A build reads the records at an address that is a multiple of 16, and nothing promises a buffer's address is one:
    // the buffer is made 15 bytes larger than the records, and they go at its first address that is.
    const std::span<const VkAccelerationStructureInstanceKHR> all(records_);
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
    recordsAt_ = address - *start;
    if (auto written = instances_->Write(std::as_bytes(all), recordsAt_); !written)
        return written;

    fieldGeometry_                                       = {VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
    fieldGeometry_.geometryType                          = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    fieldGeometry_.geometry.instances.sType              = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
    fieldGeometry_.geometry.instances.data.deviceAddress = address;
    return BuildStructure(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, fieldGeometry_,
                          static_cast<uint32_t>(records_.size()), kUpdatable, field_);
}
//@@ step 12

Result<void> Meadow::MakePicture()
{
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}

Result<void> Meadow::MakeSetLayout()
{
    // A push set layout: no pool, no set; each frame's command buffer carries the two descriptors itself.
    Descriptors::DescriptorSetLayoutBuilder builder;
    builder.AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_COMPUTE_BIT)
        .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR);
    const auto problems = Descriptors::ValidatePushDescriptorLayout(builder.Desc(), Descriptors::MaxPushDescriptors(Device()));
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, "the push set layout: " + problems.front());
    return builder.Build(Device()).MoveInto(setLayout_);
}

Result<void> Meadow::MakePipeline()
{
    groups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {kGroup, kGroup, 1u});
    const auto problems =
        Pipelines::ValidateDispatch(groups_, {kGroup, kGroup, 1u}, Pipelines::QueryComputeLimits(Device().PhysicalHandle()));
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/meadow.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Camera))
        .Build(Device())
        .MoveInto(pipeline_);
}
//@@ step 8

Result<void> Meadow::ExecuteIteration(Frame& frame)
{
//@@ step 13
    // This frame's meadow and leaf, written where the refit and the update read them. The GPU is not reading either
    // buffer now: the framework waited for the last frame's fence before this frame began.
    const float seconds = static_cast<float>(frame.Index()) / kFramesPerSecond;
    ShapeBlades(blades_, wind_, seconds, points_);
    std::memcpy(vertices_->MappedData(), points_.data(), points_.size() * sizeof(glm::vec3));
    const auto leaf = RayTracing::MakeInstance(LeafInstance(seconds));
    if (!leaf)
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused the leaf");
    records_[1] = *leaf;
    if (auto written = instances_->Write(std::as_bytes(std::span(records_)), recordsAt_); !written)
        return written;

//@@ step 8
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 13

    // The bottom level refitted to the new points, then the top level updated over it: it keeps the bounds of the
    // bottom level as it was when it was last built or updated, and the leaf's new place.
    RecordUpdate(cb, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, grassGeometry_.geometry,
                 grassGeometry_.range.primitiveCount, grass_);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
                              VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
    RecordUpdate(cb, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, fieldGeometry_, static_cast<uint32_t>(records_.size()),
                 field_);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
//@@ step 12

    // The camera: what a rasteriser would multiply each vertex by, and its inverse for the shader.
    const float     aspect = static_cast<float>(TargetWidth()) / static_cast<float>(TargetHeight());
    const glm::mat4 worldToClip =
        Common::Perspective(glm::radians(kFovY), aspect, kNear, kFar) * Common::LookAt(kEye, kLookAt);
    Camera camera{};
    camera.clipToWorld = glm::inverse(worldToClip);

    // The trace: the picture in GENERAL, the layout a storage image is written in; its two descriptors pushed.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    pipeline_->Bind(cb);
    Descriptors::DescriptorWriter writer;
    writer.WriteImage(0, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteAccelerationStructure(1, field_.handle);
    if (auto pushed = Descriptors::PushDescriptors(Device(), cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_->Layout(), 0u, writer);
        !pushed)
        return pushed;
    vkCmdPushConstants(cb, pipeline_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Camera), &camera);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 8

//@@ step 8 until 12
    // The target: cleared to the sky, then left as the framework expects.
//@@ step 12
    // The picture onto the target, which is then left as the framework expects.
//@@ step 8
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//@@ step 8 until 12
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kSky, 1u, &all);
//@@ step 12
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
//@@ step 10

Result<void> Meadow::Cleanup()
{
    // The structures are Vulkan handles the app made itself: nothing else destroys them. Cleanup also runs after a
    // Setup that failed, perhaps before there was a device: the device is asked for only where a structure exists.
//@@ step 10 until 11
    for (Structure* s : {&grass_})
//@@ step 11
    for (Structure* s : {&field_, &leaf_, &grass_})
//@@ step 10
        if (s->handle != VK_NULL_HANDLE)
        {
            Functions().vkDestroyAccelerationStructureKHR(Device().Handle(), s->handle, nullptr);
            s->handle = VK_NULL_HANDLE;
        }
    return Ok();
}
//@@ step 8

} // namespace Apps
//@@ end
