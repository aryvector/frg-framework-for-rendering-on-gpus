//@@ step 14
#include "ReservoirDebug.hpp"

//@@ step 15
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
//@@ step 14
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 15
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <RayTracing/AccelerationInputs.hpp>
//@@ step 14
#include <Resources/Image.hpp>
//@@ step 17
#include <Sync/Sync.hpp>
//@@ step 14

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{
//@@ step 15

namespace
{
//@@ step 16
constexpr uint32_t kRows  = 8u;
//@@ step 15
constexpr uint32_t kGroup = 8u;   // reservoirs.comp's local size, 8 x 8
//@@ step 18
constexpr uint32_t kSlots = ReservoirDebug::kLit + ReservoirDebug::kChanged * 1u;
//@@ step 15
static_assert(sizeof(ReservoirDebug::Lamp) == 32u, "the shader's lamp is 32 bytes");
static_assert(sizeof(ReservoirDebug::LightList) == 256u, "the shader's list is 256 bytes");
static_assert(sizeof(ReservoirDebug::Push) == 24u, "the shader's push block is 24 bytes");
static_assert(sizeof(PathTracing::GpuReservoir) == 16u, "the shader's reservoir is 16 bytes");

// The three blocks on the floor, 0.3 wide and 0.2 high: their centres.
constexpr glm::vec3 kBlocks[3] = {{0.0f, 0.1f, 0.0f}, {-1.0f, 0.1f, 1.0f}, {1.0f, 0.1f, -0.5f}};

//@@ step 16
// Fixture f's lamp: column f % 8 and row f / 8 of a grid 0.5 apart, at one of four heights, in one of four colours;
// one lamp in seven is two and a half times as bright as the rest. Each lights nothing further than 0.8 away.
ReservoirDebug::Lamp FixtureLamp(uint32_t f)
{
    const uint32_t c = f % 8u, r = f / 8u;
    static const glm::vec3 kColours[4] = {
        {1.0f, 0.85f, 0.6f}, {1.0f, 0.55f, 0.2f}, {1.0f, 0.4f, 0.55f}, {0.35f, 0.8f, 1.0f}};
    const glm::vec3 intensity = kColours[(r + 3u * c) % 4u] * (f % 7u == 3u ? 0.75f : 0.3f);
    ReservoirDebug::Lamp lamp{};
    lamp.position[0] = -1.75f + 0.5f * static_cast<float>(c);
    lamp.position[1] = 0.4f + 0.05f * static_cast<float>((3u * r + 5u * c) % 4u);
    lamp.position[2] = -1.75f + 0.5f * static_cast<float>(r);
    lamp.range       = 0.8f;
    std::copy_n(&intensity.x, 3, lamp.intensity);
    lamp.brightness = 0.2126f * intensity.r + 0.7152f * intensity.g + 0.0722f * intensity.b;
    return lamp;
}
//@@ step 15
} // namespace
//@@ step 14

ReservoirDebug::ReservoirDebug()
    : App("ReservoirDebug", "64 little lamps, a reservoir a pixel, and a heat-map of what the reservoirs kept")
{
    AddOption("candidates", "Lamps a reservoir weighs", candidates_);
    AddOption("seed", "Mixed into every pixel's random numbers", seed_);
//@@ step 16
    slotOf_.fill(kNone);
//@@ step 14
}

Result<void> ReservoirDebug::Setup()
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
//@@ step 15
        {"scene", [&] { return BuildScene(); }},
        {"buffers", [&] { return MakeBuffers(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 14
    });
}
//@@ step 15

Result<void> ReservoirDebug::BuildScene()
{
    const VkBufferUsageFlags usage =
        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    auto bottom = [&](const Common::Mesh& mesh, const char* name, std::optional<RayTracing::AccelerationStructure>& out)
        -> Result<void> {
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
    if (auto built = bottom(Common::MakePlane(8.f, 1u), "floor", floor_); !built)
        return built;
    if (auto built = bottom(Common::MakeCube(1.f), "block", block_); !built)
        return built;

    // The floor, custom index 0, and three blocks, custom indices 1 to 3. The lamps are not in the scene.
    std::vector<VkAccelerationStructureInstanceKHR> records;
    auto add = [&](const glm::mat4& place, uint32_t customIndex, const RayTracing::AccelerationStructure& blas) {
        RayTracing::AsInstanceDesc instance;
        std::copy_n(glm::value_ptr(place), 16, instance.transform.begin());
        instance.customIndex = customIndex;
        instance.blas        = blas.Address();
        const auto record = RayTracing::MakeInstance(instance);
        if (record)
            records.push_back(*record);
        return record.has_value();
    };
    bool placed = add(glm::mat4(1.f), 0u, *floor_);
    for (uint32_t i = 0; i < 3u; ++i)
        placed = placed && add(glm::scale(glm::translate(glm::mat4(1.f), kBlocks[i]), glm::vec3(0.3f, 0.2f, 0.3f)), 1u + i, *block_);
    if (!placed)
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused an instance");
    return RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                     std::span<const VkAccelerationStructureInstanceKHR>(records), "scene")
        .MoveInto(scene_);
}

Result<void> ReservoirDebug::MakeBuffers()
{
    if (TargetWidth() != 2u * TargetHeight())
        return Failed(ErrorCode::InvalidArgument, "the width must be twice the height: two square views");
    if (candidates_ == 0u)
        return Failed(ErrorCode::InvalidArgument, "--candidates must be at least 1");
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(TargetWidth(), TargetHeight())
                        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                        .SetDebugName("picture")
                        .Build(Device(), Allocator())
                        .MoveInto(picture_);
        !made)
        return made;
    // The table, one lamp a slot, and the list: both written by the CPU every frame, read by the shader.
    const std::vector<Lamp> table(slots_.Capacity());
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Lamp>(table),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "lamp table")
                        .MoveInto(table_);
        !made)
        return made;
    const LightList list{};
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const LightList>(&list, 1u),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "light list")
                        .MoveInto(list_);
        !made)
        return made;
    // The reservoirs: one for each pixel of the left half, written by the shader, read by the heat-map and the CPU.
    const std::vector<PathTracing::GpuReservoir> empty(size_t(TargetWidth() / 2u) * TargetHeight());
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const PathTracing::GpuReservoir>(empty),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "reservoirs")
                        .MoveInto(reservoirs_);
        !made)
        return made;
    LogInfo() << LogCategory() << "a lamp table of " << slots_.Capacity() << " slots; " << empty.size()
              << " reservoirs of 16 bytes" << End();
    return Ok();
}

Result<void> ReservoirDebug::MakePipeline()
{
    // The set: the picture at binding 0, the scene at 1, the table at 2, the list at 3, the reservoirs at 4.
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, compute)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .AddBinding(4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 3)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteAccelerationStructure(1, scene_->Handle())
        .WriteBuffer(2, table_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(3, list_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(4, reservoirs_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);

    const Pipelines::DispatchSize local{kGroup, kGroup, 1u};
    groups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, local);
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    if (const auto problems = Pipelines::ValidateDispatch(groups_, local, limits); !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << groups_.x << " x " << groups_.y << " groups of 8 x 8, twice a frame; "
              << candidates_ << " candidates a reservoir" << End();

    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/reservoirs.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push))
        .Build(Device())
        .MoveInto(shade_);
}
//@@ step 16

Result<void> ReservoirDebug::LightRow(uint32_t row)
{
    for (uint32_t f = row * kRows; f < (row + 1u) * kRows; ++f)
    {
        const std::optional<uint32_t> slot = slots_.Acquire();
        if (!slot)
            return Failed(ErrorCode::OutOfMemory, "the lamp table is full: no slot for lamp " + std::to_string(f));
        const Lamp lamp = FixtureLamp(f);
        if (auto written = table_->Write(std::as_bytes(std::span(&lamp, 1u)), *slot * sizeof(Lamp)); !written)
            return written;
        slotOf_[f] = *slot;
    }
    return Ok();
}

Result<void> ReservoirDebug::DarkenRow(uint32_t row)
{
    for (uint32_t f = row * kRows; f < (row + 1u) * kRows; ++f)
    {
        if (!slots_.Release(slotOf_[f]))
            return Failed(ErrorCode::InvalidArgument, "lamp " + std::to_string(f) + " had no slot to give back");
        slotOf_[f] = kNone;
    }
    return Ok();
}

Result<uint32_t> ReservoirDebug::WriteList()
{
    // Every lit lamp's slot, in the fixtures' order.
    LightList list{};
    uint32_t  count = 0u;
    for (uint32_t f = 0; f < kFixtures; ++f)
        if (slotOf_[f] != kNone)
            list.slot[count++] = slotOf_[f];
    if (auto written = list_->Write(std::as_bytes(std::span(&list, 1u))); !written)
        return written.GetError();
    if (auto flushed = table_->Flush(); !flushed)
        return flushed.GetError();
    if (auto flushed = list_->Flush(); !flushed)
        return flushed.GetError();
    return count;
}
//@@ step 18

uint32_t ReservoirDebug::Problems(const PathTracing::GpuReservoir& r, std::span<const bool> lit, uint32_t cap)
{
    uint32_t problems = 0u;
    if (!std::isfinite(r.contributionWeight) || !std::isfinite(r.weightSum))
        problems |= kNotFinite;
    if (r.contributionWeight < 0.f || r.weightSum < 0.f)
        problems |= kNegative;
    if (r.contributionWeight > 0.f && (r.sample >= lit.size() || !lit[r.sample]))
        problems |= kLampNotLit;
    if (r.count > cap)
        problems |= kCountOverCap;
    if (r.contributionWeight > 0.f && r.count == 0u)
        problems |= kWeightWithoutCount;
    return problems;
}

Result<uint32_t> ReservoirDebug::CheckReservoirs(uint64_t frame)
{
    // Frame 0 has no lamp lit yet and no reservoir written: nothing to check, and every tile stays grey.
    if (frame == 0u)
        return 0u;

    // Which slots hold a lamp lit now: before this frame changes the lamps, those the last frame's reservoirs chose from.
    std::array<bool, kSlots> lit{};
    for (uint32_t f = 0; f < kFixtures; ++f)
        if (slotOf_[f] != kNone)
            lit[slotOf_[f]] = true;
    const auto firstLit   = static_cast<uint32_t>(std::find(lit.begin(), lit.end(), true) - lit.begin());
    const auto firstUnlit = static_cast<uint32_t>(std::find(lit.begin(), lit.end(), false) - lit.begin());

    // Tiles 1 to 6: the checks tried on reservoirs made wrong one way each, and on one empty and healthy. Each must
    // find exactly its own problem, and the last none.
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const PathTracing::GpuReservoir planted[6] = {{firstLit, nan, 1u, nan},           {firstLit, 1.f, 1u, -0.5f},
                                                  {firstUnlit, 1.f, 1u, 1.f},         {firstLit, 1.f, candidates_ + 1u, 1.f},
                                                  {firstLit, 1.f, 0u, 1.f},           {firstUnlit, 0.f, candidates_, 0.f}};
    const uint32_t expected[6] = {kNotFinite, kNegative, kLampNotLit, kCountOverCap, kWeightWithoutCount, 0u};
    uint32_t tiles = 0u;
    for (uint32_t i = 0; i < 6u; ++i)
        tiles |= (Problems(planted[i], lit, candidates_) == expected[i] ? 1u : 2u) << (2u * (i + 1u));

    // Tile 0: the last frame's reservoirs, read back.
    if (auto read = reservoirs_->Invalidate(); !read)
        return read.GetError();
    const std::span<const PathTracing::GpuReservoir> all(
        static_cast<const PathTracing::GpuReservoir*>(reservoirs_->MappedData()), size_t(TargetWidth() / 2u) * TargetHeight());
    uint64_t bad = 0u, first = 0u;
    uint32_t firstProblems = 0u;
    for (size_t i = 0; i < all.size(); ++i)
        if (const uint32_t problems = Problems(all[i], lit, candidates_); problems != 0u && bad++ == 0u)
        {
            first         = i;
            firstProblems = problems;
        }
    LogInfo() << LogCategory() << "frame " << frame - 1u << "'s " << all.size() << " reservoirs checked: " << bad
              << " with a problem" << End();
    if (bad != 0u)
        LogInfo() << LogCategory() << "the first, reservoir " << first << ", problems " << firstProblems << End();
    return tiles | (bad == 0u ? 1u : 2u);
}
//@@ step 14

Result<void> ReservoirDebug::ExecuteIteration(Frame& frame)
{
//@@ step 18
    // First the last frame's reservoirs are checked, while its lamps are still lit.
    const uint32_t k     = static_cast<uint32_t>(frame.Index());
    uint32_t       tiles = 0u;
    if (auto checked = CheckReservoirs(k).MoveInto(tiles); !checked)
        return checked;

//@@ step 16 until 18
    const uint32_t k = static_cast<uint32_t>(frame.Index());
//@@ step 16
    // The lamps this frame: five rows lit at first; then every frame one row goes out and another lights up, so after
    // frame k the rows k to k + 4 are lit, counted round the eight.
    if (k == 0u)
    {
        for (uint32_t row = 0; row < kLit / kRows; ++row)
            if (auto lit = LightRow(row); !lit)
                return lit;
    }
    else
    {
        if (auto dark = DarkenRow((k - 1u) % kRows); !dark)
            return dark;
        if (auto lit = LightRow((k + 4u) % kRows); !lit)
            return lit;
    }
    uint32_t count = 0u;
    if (auto written = WriteList().MoveInto(count); !written)
        return written;
    LogInfo() << LogCategory() << "frame " << k << ": " << count << " lamps lit, " << slots_.Pending()
              << " slots waiting" << End();
//@@ step 15 until 16
    // For now no lamp: Step 16 lights them.
    Push push{static_cast<uint32_t>(frame.Index()), seed_, 0u, candidates_, 0u, 0u};
//@@ step 16 until 18
    Push push{k, seed_, count, candidates_, 0u, 0u};
//@@ step 18
    Push push{k, seed_, count, candidates_, 0u, tiles};
//@@ step 14

    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 14 until 15

    // For now the target is cleared to one dark grey, and left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &grey, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 15

    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    shade_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, shade_->Layout(), 0, 1, &set_, 0, nullptr);
//@@ step 17
    // Pass 0: the reservoirs, and the floor lit through them. Pass 1 reads them: the heat-map and the tiles.
//@@ step 15
    vkCmdPushConstants(cb, shade_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push), &push);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
//@@ step 17
    const VkPipelineStageFlags2 shader = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    Sync::RecordMemoryBarrier(cb, shader, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, shader,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    push.pass = 1u;
    vkCmdPushConstants(cb, shade_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push), &push);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
//@@ step 18
    // The reservoirs are read on the CPU at the start of the next frame.
    Resources::RecordHostReadBarrier(cb, shader, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
//@@ step 15
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);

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
//@@ step 14
    vkEndCommandBuffer(cb);
//@@ step 14 until 16
    return frame.Submit(cb);
//@@ step 16
    if (auto submitted = frame.Submit(cb); !submitted)
        return submitted;

    // The frame's last Release is done: the slots released this frame start their wait (Lesson 41).
    slots_.EndFrame();
    return Ok();
//@@ step 14
}

} // namespace Apps
