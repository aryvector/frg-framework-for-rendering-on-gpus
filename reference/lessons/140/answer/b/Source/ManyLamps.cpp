//@@ step 15
#include "ManyLamps.hpp"

//@@ step 16
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
//@@ step 15
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 16
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <RayTracing/AccelerationInputs.hpp>
//@@ step 15
#include <Resources/Image.hpp>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{
//@@ step 16

namespace
{
//@@ step 17
constexpr uint32_t kColumns = 8u;
//@@ step 16
constexpr uint32_t kGroup   = 8u;   // lamps.comp's local size, 8 x 8
//@@ step 17
static_assert(sizeof(ManyLamps::Lamp) == 32u, "the shader's lamp is 32 bytes");
static_assert(sizeof(ManyLamps::LightList) == 512u, "the shader's list is 512 bytes");
//@@ step 16
static_assert(sizeof(ManyLamps::Push) == 20u, "the shader's push block is 20 bytes");

// The balls on the floor, radius 0.2: lamps.comp has the same centres.
constexpr glm::vec3 kBalls[3] = {{-1.0f, 0.2f, 0.5f}, {0.5f, 0.2f, -1.0f}, {1.0f, 0.2f, 1.0f}};
//@@ step 17

// Fixture f's lamp: column f % 8 and row f / 8 of a grid 0.5 apart, at one of four heights, in one of five colours;
// one lamp in seven is ten times as bright as the rest.
ManyLamps::Lamp FixtureLamp(uint32_t f)
{
    const uint32_t c = f % kColumns, r = f / kColumns;
    static const glm::vec3 kColours[5] = {
        {1.0f, 0.75f, 0.45f}, {1.0f, 0.5f, 0.15f}, {1.0f, 0.35f, 0.5f}, {0.25f, 0.85f, 0.8f}, {0.6f, 0.4f, 1.0f}};
    const glm::vec3 light = kColours[(r + 2u * c) % 5u] * (f % 7u == 3u ? 120.f : 12.f);
    ManyLamps::Lamp lamp{};
    lamp.centre[0] = -1.75f + 0.5f * static_cast<float>(c);
    lamp.centre[1] = 0.55f + 0.1f * static_cast<float>((3u * r + 5u * c) % 4u);
    lamp.centre[2] = -1.75f + 0.5f * static_cast<float>(r);
    lamp.halfSide  = 0.05f;
    std::copy_n(&light.x, 3, lamp.light);
    lamp.weight = (0.2126f * light.r + 0.7152f * light.g + 0.0722f * light.b) * 4.f * lamp.halfSide * lamp.halfSide;
    return lamp;
}
//@@ step 16
} // namespace
//@@ step 15

ManyLamps::ManyLamps() : App("ManyLamps", "A floor under 64 little lamps: next event estimation with a lamp chosen a sample")
{
    AddOption("samples", "Lamps chosen a pixel", samples_);
    AddOption("seed", "Mixed into every pixel's random numbers", seed_);
//@@ step 17
    slotOf_.fill(kNone);
//@@ step 15
}

Result<void> ManyLamps::Setup()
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
//@@ step 16
        {"scene", [&] { return BuildScene(); }},
        {"buffers", [&] { return MakeBuffers(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 15
    });
}
//@@ step 16

Result<void> ManyLamps::BuildScene()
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
    if (auto built = bottom(Common::MakeSphere(1.f, 48u, 24u), "ball", ball_); !built)
        return built;

    // The floor, custom index 0, and three balls of radius 0.2, custom indices 1 to 3. The lamps are not in the scene:
    // the shader knows them from the table, and its shadow rays stop short of them.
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
        placed = placed && add(glm::scale(glm::translate(glm::mat4(1.f), kBalls[i]), glm::vec3(0.2f)), 1u + i, *ball_);
    if (!placed)
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused an instance");
    return RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                     std::span<const VkAccelerationStructureInstanceKHR>(records), "scene")
        .MoveInto(scene_);
}

Result<void> ManyLamps::MakeBuffers()
{
    if (TargetWidth() != 2u * TargetHeight())
        return Failed(ErrorCode::InvalidArgument, "the width must be twice the height: two square views");
    if (samples_ == 0u)
        return Failed(ErrorCode::InvalidArgument, "--samples must be at least 1");
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(TargetWidth(), TargetHeight())
                        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                        .SetDebugName("picture")
                        .Build(Device(), Allocator())
                        .MoveInto(picture_);
        !made)
        return made;
//@@ step 17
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
    LogInfo() << LogCategory() << "a lamp table of " << slots_.Capacity() << " slots for " << kLit << " lamps lit and "
              << kChanged << " changed a frame" << End();
//@@ step 16
    return Ok();
}

Result<void> ManyLamps::MakePipeline()
{
//@@ step 16 until 17
    // The set: the picture at binding 0, the scene at 1 (Step 17 adds the table and the list).
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, compute)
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
//@@ step 17
    // The set: the picture at binding 0, the scene at 1, the table at 2, the list at 3.
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, compute)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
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
        .WriteBuffer(2, table_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(3, list_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
//@@ step 16

    const Pipelines::DispatchSize local{kGroup, kGroup, 1u};
    groups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, local);
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    if (const auto problems = Pipelines::ValidateDispatch(groups_, local, limits); !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << groups_.x << " x " << groups_.y << " groups of 8 x 8; " << samples_
              << " lamps chosen a pixel" << End();

    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/lamps.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push))
        .Build(Device())
        .MoveInto(shade_);
}
//@@ step 17

Result<void> ManyLamps::LightColumn(uint32_t column)
{
    for (uint32_t f = column; f < kFixtures; f += kColumns)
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

Result<void> ManyLamps::DarkenColumn(uint32_t column)
{
    for (uint32_t f = column; f < kFixtures; f += kColumns)
    {
        if (!slots_.Release(slotOf_[f]))
            return Failed(ErrorCode::InvalidArgument, "lamp " + std::to_string(f) + " had no slot to give back");
        slotOf_[f] = kNone;
    }
    return Ok();
}

Result<float> ManyLamps::WriteList(uint32_t& count)
{
    // Every lit lamp's slot, in the fixtures' order, and the running total of their weights.
    LightList list{};
    float     total = 0.f;
    count = 0u;
    for (uint32_t f = 0; f < kFixtures; ++f)
        if (slotOf_[f] != kNone)
        {
            total += FixtureLamp(f).weight;
            list.slot[count] = slotOf_[f];
            list.cdf[count]  = total;
            ++count;
        }
    for (uint32_t i = 0; i < count; ++i)
        list.cdf[i] /= total;
    if (auto written = list_->Write(std::as_bytes(std::span(&list, 1u))); !written)
        return written.GetError();
    if (auto flushed = table_->Flush(); !flushed)
        return flushed.GetError();
    if (auto flushed = list_->Flush(); !flushed)
        return flushed.GetError();
    return total;
}
//@@ step 15

Result<void> ManyLamps::ExecuteIteration(Frame& frame)
{
//@@ step 17
    // The lamps this frame: six columns lit at first; then every frame one column goes out and another lights up, so
    // after frame k the columns k to k + 5 are lit, counted round the eight.
    const uint32_t k = static_cast<uint32_t>(frame.Index());
    if (k == 0u)
    {
        for (uint32_t column = 0; column < kLit / kColumns; ++column)
            if (auto lit = LightColumn(column); !lit)
                return lit;
    }
    else
    {
        if (auto dark = DarkenColumn((k - 1u) % kColumns); !dark)
            return dark;
        if (auto lit = LightColumn((k + 5u) % kColumns); !lit)
            return lit;
    }
    uint32_t count = 0u;
    float    total = 0.f;
    if (auto written = WriteList(count).MoveInto(total); !written)
        return written;
    LogInfo() << LogCategory() << "frame " << k << ": " << count << " lamps lit, " << slots_.Pending()
              << " slots waiting" << End();
    const Push push{k, seed_, samples_, count, total};
//@@ step 15

    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 15 until 16

    // For now the target is cleared to one dark grey, and left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &grey, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 16 until 17

    // For now no lamp: Step 17 lights them.
    const Push push{static_cast<uint32_t>(frame.Index()), seed_, samples_, 0u, 0.f};
//@@ step 16

    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    shade_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, shade_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, shade_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push), &push);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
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
//@@ step 15
    vkEndCommandBuffer(cb);
//@@ step 15 until 17
    return frame.Submit(cb);
//@@ step 17
    if (auto submitted = frame.Submit(cb); !submitted)
        return submitted;

    // The frame's last Release is done: the slots released this frame start their wait (Lesson 41).
    slots_.EndFrame();
    return Ok();
//@@ step 15
}

} // namespace Apps
