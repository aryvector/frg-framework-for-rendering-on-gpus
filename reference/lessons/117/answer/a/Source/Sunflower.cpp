//@@ step 8
#include "Sunflower.hpp"

//@@ step 10
#include <Common/Maths.hpp>
//@@ step 8
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 11
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Sync/Sync.hpp>
//@@ step 8

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{

//@@ step 10
// ---- The head (given in the README). ----

// A seed: a low cone of kSides triangles around its centre, which stands kDome towards the eye.
constexpr uint32_t kSides         = 32u;
constexpr uint32_t kPointsPerSeed = kSides + 1u;   // the centre, then the rim
constexpr float    kDome          = 0.3f;          // the centre's height, as a share of the seed's radius
constexpr float    kSeedShare     = 0.85f;         // a seed's radius, as a share of the spacing

// The head grows by --growth seeds every second frame, kGrowths times, to its largest, which has radius 1.
constexpr uint32_t kGrowths     = 8u;
constexpr float    kGoldenAngle = 2.39996323f;   // pi (3 - sqrt 5) radians: seed k is turned k times this
constexpr float    kSwirl       = 0.08f;         // radians a frame, at radius 1: the outer seeds turn fastest

// How many seeds the head has in a frame: one growth more every second frame, until it is full.
uint32_t SeedsAt(uint64_t frame, uint32_t growth)
{
    return growth * static_cast<uint32_t>(std::min<uint64_t>(frame / 2u + 1u, kGrowths));
}

// Every seed's points in a frame: seed k at radius spacing x sqrt(k + 0.5), turned k golden angles and swirled by the
// frame; its centre, then its rim, counter-clockwise seen from the eye.
void PlaceSeeds(uint32_t seeds, uint64_t frame, float spacing, std::vector<glm::vec3>& points)
{
    points.resize(static_cast<size_t>(seeds) * kPointsPerSeed);
    const float radius = kSeedShare * spacing;
    for (uint32_t k = 0u; k < seeds; ++k)
    {
        const float     r     = spacing * std::sqrt(static_cast<float>(k) + 0.5f);
        const float     angle = static_cast<float>(k) * kGoldenAngle + kSwirl * static_cast<float>(frame) * r;
        const glm::vec2 centre{r * std::cos(angle), r * std::sin(angle)};
        points[k * kPointsPerSeed] = glm::vec3{centre, kDome * radius};
        for (uint32_t j = 0u; j < kSides; ++j)
        {
            const float around = 2.f * Common::kPi * static_cast<float>(j) / static_cast<float>(kSides);
            points[k * kPointsPerSeed + 1u + j] =
                glm::vec3{centre + radius * glm::vec2{std::cos(around), std::sin(around)}, 0.f};
        }
    }
}

// kSides triangles a seed, each the centre and two neighbours on the rim.
std::vector<uint32_t> SeedIndices(uint32_t seeds)
{
    std::vector<uint32_t> indices;
    indices.reserve(static_cast<size_t>(seeds) * kSides * 3u);
    for (uint32_t k = 0u; k < seeds; ++k)
        for (uint32_t j = 0u; j < kSides; ++j)
            for (uint32_t i : {0u, 1u + j, 1u + (j + 1u) % kSides})
                indices.push_back(k * kPointsPerSeed + i);
    return indices;
}

// ---- The app's own. ----

//@@ step 11
constexpr uint32_t kGroup     = 8u;    // the shader's local size, 8 x 8
constexpr uint32_t kChartBars = 16u;   // the chart shows the last 16 frames whose times were read

//@@ step 10
// The head is rebuilt when it grows and refitted when it only swirls: built to allow updates, and to build fast. The
// top level, one record, is built anew every frame: its bottom level has changed under it.
constexpr VkBuildAccelerationStructureFlagsKHR kHeadFlags =
    VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR | VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_BUILD_BIT_KHR;
constexpr VkBuildAccelerationStructureFlagsKHR kFieldFlags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_BUILD_BIT_KHR;

//@@ step 8 until 11
// The colour the target is cleared to, until there is a picture.
constexpr VkClearColorValue kSky{{0.26f, 0.48f, 0.78f, 1.f}};

//@@ step 13
std::string Milliseconds(double nanoseconds)
{
    char text[32];
    std::snprintf(text, sizeof(text), "%.3f", nanoseconds / 1.0e6);
    return text;
}
//@@ step 8
} // namespace

Sunflower::Sunflower() : App("Sunflower", "A sunflower that grows and swirls: its seeds rebuilt or refitted, and timed")
{
    AddOption("growth", "How many seeds the head gains every second frame: from 16 to 160", growth_);
}

Result<void> Sunflower::Setup()
{
    if (growth_ < 16u || growth_ > 160u)
        return Failed(ErrorCode::InvalidArgument, "--growth must be from 16 to 160; it is " + std::to_string(growth_));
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
//@@ step 10
        {"head", [&] { return MakeHead(); }},
        {"structures", [&] { return MakeStructures(); }},
//@@ step 13
        {"timer", [&] { return MakeTimer(); }},
//@@ step 11
        {"picture", [&] { return MakePicture(); }},
        {"set", [&] { return MakeSet(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 8
    });
}

//@@ step 10
Result<void> Sunflower::MakeHead()
{
    // Buffers for the largest head: the CPU writes the points of every frame's seeds into the same buffer, which a
    // build or a refit then reads; the indices of the largest head serve every smaller one, its first seeds.
    const uint32_t most = growth_ * kGrowths;
    PlaceSeeds(most, 0u, 1.f / std::sqrt(static_cast<float>(most)), points_);
    const std::vector<uint32_t> indices = SeedIndices(most);
    const VkBufferUsageFlags usage =
        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const glm::vec3>(points_), usage, "seed points")
                        .MoveInto(vertices_);
        !made)
        return made;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(indices), usage, "seed indices")
                        .MoveInto(indices_);
        !made)
        return made;
    return Ok();
}

// The geometry of the first `seeds` seeds of the buffers: as many points and indices as they use.
static Result<void> DescribeSeeds(const Resources::Buffer& vertices, const Resources::Buffer& indices, uint32_t seeds,
                                  RayTracing::BlasGeometry& out)
{
    auto vertexAddress = vertices.DeviceAddress();
    if (!vertexAddress)
        return vertexAddress.GetError();
    auto indexAddress = indices.DeviceAddress();
    if (!indexAddress)
        return indexAddress.GetError();
    RayTracing::TriangleMeshDesc mesh;
    mesh.vertexAddress = *vertexAddress;
    mesh.vertexCount   = seeds * kPointsPerSeed;
    mesh.vertexStride  = sizeof(glm::vec3);
    mesh.indexAddress  = *indexAddress;
    mesh.indexCount    = seeds * kSides * 3u;
    if (const auto problems = RayTracing::ValidateTriangles(mesh); !problems.empty())
        return Failed(ErrorCode::InvalidArgument, "the seeds' mesh: " + problems.front());
    out = RayTracing::DescribeTriangles(mesh);
    return Ok();
}

Result<void> Sunflower::CreateStructure(VkAccelerationStructureTypeKHR type, const VkAccelerationStructureGeometryKHR& geometry,
                                        uint32_t maxPrimitives, VkBuildAccelerationStructureFlagsKHR flags, Structure& out)
{
    const Devices::DeviceFunctions& vk = Functions();
    if (auto loaded = vk.Require("vkCmdBuildAccelerationStructuresKHR"); !loaded)
        return loaded;

    // 1. How many bytes the device wants for the largest scene this structure will ever hold: the sizes hold for
    //    every build of as many primitives or fewer.
    VkAccelerationStructureBuildGeometryInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
    info.type          = type;
    info.flags         = flags;
    info.mode          = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
    info.geometryCount = 1u;
    info.pGeometries   = &geometry;
    VkAccelerationStructureBuildSizesInfoKHR sizes{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
    vk.vkGetAccelerationStructureBuildSizesKHR(Device().Handle(), VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info,
                                               &maxPrimitives, &sizes);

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

    // 3. Scratch at addresses the device accepts, kept for every frame's build and, where allowed, refit.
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
    if (auto made = makeScratch(sizes.buildScratchSize, out.buildScratch, out.buildScratchAddress); !made)
        return made;
    if ((flags & VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR) != 0u)
        if (auto made = makeScratch(sizes.updateScratchSize, out.updateScratch, out.updateScratchAddress); !made)
            return made;

    // 4. Where it is: what an instance names its bottom level by. Nothing is built yet: every frame builds.
    VkAccelerationStructureDeviceAddressInfoKHR where{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
    where.accelerationStructure = out.handle;
    out.address = vk.vkGetAccelerationStructureDeviceAddressKHR(Device().Handle(), &where);
    LogInfo() << LogCategory() << (type == VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR ? "the top" : "the bottom")
              << " level, for up to " << maxPrimitives
              << (type == VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR ? " instances: " : " triangles: ")
              << sizes.accelerationStructureSize << " bytes; scratch " << sizes.buildScratchSize << " bytes for a build, "
              << sizes.updateScratchSize << " for an update" << End();
    return Ok();
}

//@@ step 11
// A build (mode BUILD) or a refit (mode UPDATE, the structure its own source) of the structure, in place.
void Sunflower::RecordBuild(VkCommandBuffer cb, VkAccelerationStructureTypeKHR type,
                            const VkAccelerationStructureGeometryKHR& geometry, uint32_t primitives,
                            VkBuildAccelerationStructureModeKHR mode, const Structure& structure) const
{
    VkAccelerationStructureBuildGeometryInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
    info.type                     = type;
    info.flags                    = structure.flags;
    info.mode                     = mode;
    info.dstAccelerationStructure = structure.handle;
    info.geometryCount            = 1u;
    info.pGeometries              = &geometry;
//@@ step 11 until 12
    info.scratchData.deviceAddress = structure.buildScratchAddress;
//@@ step 12
    if (mode == VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR)
    {
        info.srcAccelerationStructure  = structure.handle;
        info.scratchData.deviceAddress = structure.updateScratchAddress;
    }
    else
        info.scratchData.deviceAddress = structure.buildScratchAddress;
//@@ step 11
    VkAccelerationStructureBuildRangeInfoKHR range{};
    range.primitiveCount = primitives;
    const VkAccelerationStructureBuildRangeInfoKHR* ranges = &range;
    Functions().vkCmdBuildAccelerationStructuresKHR(cb, 1u, &info, &ranges);
}

//@@ step 10
Result<void> Sunflower::MakeStructures()
{
    // The bottom level, made for the largest head; its first build is frame 0's.
    const uint32_t most = growth_ * kGrowths;
    if (auto described = DescribeSeeds(*vertices_, *indices_, most, headGeometry_); !described)
        return described;
    if (auto made = CreateStructure(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, headGeometry_.geometry,
                                    headGeometry_.range.primitiveCount, kHeadFlags, head_);
        !made)
        return made;

    // One record: the head where it is, unmoved.
    RayTracing::AsInstanceDesc desc;
    desc.transform = {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f};
    desc.blas      = head_.address;
    const auto record = RayTracing::MakeInstance(desc);
    if (!record)
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused the head's record");
    // A build reads the records at an address that is a multiple of 16, and nothing promises a buffer's address is one:
    // the buffer is made 15 bytes larger than the records, and they go at its first address that is.
    const std::span<const VkAccelerationStructureInstanceKHR> all(&*record, 1u);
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
    fieldGeometry_                                       = {VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
    fieldGeometry_.geometryType                          = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    fieldGeometry_.geometry.instances.sType              = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
    fieldGeometry_.geometry.instances.data.deviceAddress = address;
    return CreateStructure(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, fieldGeometry_, 1u, kFieldFlags, field_);
}

//@@ step 13
Result<void> Sunflower::MakeTimer()
{
    // The graphics family's timer: its period turns ticks into nanoseconds, its valid bits say where it wraps.
    auto props = Profiling::QueryTimestampProperties(Device().PhysicalHandle(), Device().GraphicsQueue().FamilyIndex());
    if (!props)
        return props.GetError();
    LogInfo() << LogCategory() << "the timer: " << props->period << " ns a tick, " << props->validBits << " valid bits"
              << End();
    return Profiling::GpuTimer::Create(Device(), 2u, *props).MoveInto(timer_);
}

//@@ step 11
Result<void> Sunflower::MakePicture()
{
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(TargetWidth(), TargetHeight())
                        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                        .SetDebugName("picture")
                        .Build(Device(), Allocator())
                        .MoveInto(picture_);
        !made)
        return made;
    // The chart's bars, written by the CPU at the start of every frame.
    const std::vector<ChartBar> empty(kChartBars);
    return Resources::HostBuffer(Device(), Allocator(), std::span<const ChartBar>(empty), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                                 "chart")
        .MoveInto(chart_);
}

Result<void> Sunflower::MakeSet()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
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
        .WriteAccelerationStructure(1, field_.handle)
        .WriteBuffer(2, chart_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Sunflower::MakePipeline()
{
    groups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {kGroup, kGroup, 1u});
    const auto problems =
        Pipelines::ValidateDispatch(groups_, {kGroup, kGroup, 1u}, Pipelines::QueryComputeLimits(Device().PhysicalHandle()));
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/sunflower.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Head))
        .Build(Device())
        .MoveInto(pipeline_);
}

//@@ step 13
// The last frame's times: its work has run, since the framework waited for its fence. A region is a time only when
// both its queries are available and it lies inside the frame's own region.
Result<void> Sunflower::ReadLastFrame()
{
    auto times = timer_->Read();
    if (!times)
        return times.GetError();
    Bar bar = *pending_;
    pending_.reset();
    const std::optional<double>& frameTime = (*times)[0];
    const std::optional<double>& workTime  = (*times)[1];
    std::string said;
    if (frameTime && workTime)
    {
        const auto problems = Profiling::ValidateTimings({{"the bottom level's work", *workTime}}, *frameTime);
        if (problems.empty())
            bar.nanoseconds = *workTime;
        else
            said = problems.front();
    }
    else
        said = "a query was not available";
    LogInfo() << LogCategory() << (bar.work == Work::Rebuild ? "a rebuild of " : "a refit of  ") << bar.triangles
              << " triangles: " << (bar.nanoseconds ? Milliseconds(*bar.nanoseconds) + " ms" : "no time: " + said)
              << End();
    bars_.push_back(bar);
    if (bars_.size() > kChartBars)
        bars_.pop_front();
    return Ok();
}

// The chart as the shader reads it: each bar's kind, and its time as a share of the longest time shown.
void Sunflower::WriteChart() const
{
    double longest = 0.0;
    for (const Bar& bar : bars_)
        if (bar.nanoseconds)
            longest = std::max(longest, *bar.nanoseconds);
    std::vector<ChartBar> chart(kChartBars);
    for (size_t k = 0; k < bars_.size(); ++k)
    {
        const Bar& bar = bars_[k];
        chart[k].value = bar.nanoseconds ? glm::vec4{static_cast<float>(bar.work), static_cast<float>(*bar.nanoseconds / longest), 0.f, 0.f}
                                         : glm::vec4{3.f, 1.f, 0.f, 0.f};
    }
    std::memcpy(chart_->MappedData(), chart.data(), chart.size() * sizeof(ChartBar));
}

//@@ step 8
Result<void> Sunflower::ExecuteIteration(Frame& frame)
{
//@@ step 13
    // The last frame's times first: before this frame's commands reset the timer's queries.
    if (pending_)
        if (auto read = ReadLastFrame(); !read)
            return read;
    WriteChart();

//@@ step 11
    // This frame's seeds, written where the bottom level's build reads them: the GPU reads neither buffer now, since
    // the framework waited for the last frame's fence.
    const uint64_t index = frame.Index();
    const uint32_t seeds   = SeedsAt(index, growth_);
    const float    spacing = 1.f / std::sqrt(static_cast<float>(growth_ * kGrowths));
    PlaceSeeds(seeds, index, spacing, points_);
    std::memcpy(vertices_->MappedData(), points_.data(), points_.size() * sizeof(glm::vec3));
//@@ step 11 until 12
    if (auto described = DescribeSeeds(*vertices_, *indices_, seeds, headGeometry_); !described)
        return described;
//@@ step 12
    // A head that has grown is rebuilt; one that has only swirled, with the same triangles, is refitted.
    const bool grew = seeds != builtSeeds_;
    if (grew)
    {
        if (auto described = DescribeSeeds(*vertices_, *indices_, seeds, headGeometry_); !described)
            return described;
        builtSeeds_ = seeds;
    }
//@@ step 8

    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 13
    timer_->Reset(cb);
    timer_->Begin(cb, 0u);

//@@ step 11
    // The bottom level, then the top level built over it, then the trace.
//@@ step 13
    timer_->Begin(cb, 1u);
//@@ step 11 until 12
    RecordBuild(cb, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, headGeometry_.geometry,
                headGeometry_.range.primitiveCount, VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR, head_);
//@@ step 12
    RecordBuild(cb, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, headGeometry_.geometry,
                headGeometry_.range.primitiveCount,
                grew ? VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR : VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR,
                head_);
//@@ step 13
    timer_->End(cb, 1u);
//@@ step 8 until 11
    // Until there is a picture: the target cleared to the sky's colour, and left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kSky, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 11
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
                              VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
    RecordBuild(cb, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, fieldGeometry_, 1u,
                VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR, field_);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);

    // The trace: the picture in GENERAL, the layout a storage image is written in.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    pipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    const Head head{seeds, spacing * (std::sqrt(static_cast<float>(seeds) - 0.5f) + kSeedShare)};
    vkCmdPushConstants(cb, pipeline_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Head), &head);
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
//@@ step 13
    timer_->End(cb, 0u);
//@@ step 8

    vkEndCommandBuffer(cb);
//@@ step 13
    pending_ = Bar{grew ? Work::Rebuild : Work::Refit, seeds * kSides, std::nullopt};
//@@ step 8
    return frame.Submit(cb);
}

//@@ step 10
Result<void> Sunflower::Cleanup()
{
    // The structures are Vulkan handles the app made itself: nothing else destroys them. Cleanup also runs after a
    // Setup that failed, perhaps before there was a device: the device is asked for only where a structure exists.
    for (Structure* s : {&field_, &head_})
        if (s->handle != VK_NULL_HANDLE)
        {
            Functions().vkDestroyAccelerationStructureKHR(Device().Handle(), s->handle, nullptr);
            s->handle = VK_NULL_HANDLE;
        }
    return Ok();
}

//@@ step 8
} // namespace Apps
