//@@ step 14
#include "Neighbours.hpp"

//@@ step 15
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
//@@ step 14
#include <Core/Log.hpp>
#include <Devices/FeatureChain.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Framework/Steps.hpp>
//@@ step 15
#include <PathTracing/Reservoir.hpp>
//@@ step 16
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 15
#include <RayTracing/AccelerationInputs.hpp>
//@@ step 14
#include <Resources/Image.hpp>
//@@ step 16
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
constexpr uint32_t kGroup = 8u;   // neighbours.comp's local size, 8 x 8
//@@ step 15
static_assert(sizeof(Neighbours::Lamp) == 32u, "the shader's lamp is 32 bytes");
//@@ step 16
static_assert(sizeof(Neighbours::Push) == 16u, "the shader's push block is 16 bytes");
//@@ step 15

// The three blocks, each 0.5 high on the floor: centre x and z, width along x, depth along z.
constexpr glm::vec4 kBlocks[3] = {{-0.9f, -0.7f, 0.9f, 0.6f}, {0.8f, 0.2f, 0.6f, 1.0f}, {-0.3f, 1.0f, 1.0f, 0.5f}};
constexpr float     kBlockHeight = 0.5f;

float Fraction(float x) { return x - std::floor(x); }

// Lamp i: on a grid of 8 by 8 over the floor, each nudged a little, at a height from 0.15 to 0.65, lifted 0.6 more
// when it stands over a block; its colour a hue of its own.
Neighbours::Lamp MakeLamp(uint32_t i)
{
    const float n = static_cast<float>(i);
    float x = -1.75f + 0.5f * static_cast<float>(i % 8u) + 0.3f * (Fraction(0.618034f * n) - 0.5f);
    float z = -1.75f + 0.5f * static_cast<float>(i / 8u) + 0.3f * (Fraction(0.7548777f * n) - 0.5f);
    float height = 0.15f + 0.5f * Fraction(0.5698403f * n);
    for (const glm::vec4& b : kBlocks)
        if (std::abs(x - b.x) < 0.5f * b.z + 0.05f && std::abs(z - b.y) < 0.5f * b.w + 0.05f)
            height += 0.6f;
    const float hue = Fraction(0.381966f * n);
    const glm::vec3 colour = glm::clamp(glm::vec3(std::abs(6.f * hue - 3.f) - 1.f, 2.f - std::abs(6.f * hue - 2.f),
                                                  2.f - std::abs(6.f * hue - 4.f)),
                                        0.f, 1.f);
    const glm::vec3 intensity = 0.15f * colour;
    Neighbours::Lamp lamp{};
    lamp.position[0] = x;
    lamp.position[1] = height;
    lamp.position[2] = z;
    lamp.brightness  = (intensity.r + intensity.g + intensity.b) / 3.0f;
    std::copy_n(&intensity.x, 3, lamp.intensity);
    return lamp;
}
} // namespace
//@@ step 14

Neighbours::Neighbours()
    : App("Neighbours", "Spatial reuse: every pixel's reservoir combined with 16 neighbours', two ways of choosing them")
{
    AddOption("candidates", "Fresh candidate lamps a pixel", candidates_);
    AddOption("seed", "Mixed into every pixel's random numbers", seed_);
}

Result<void> Neighbours::Setup()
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
        {"subgroups", [&] { return AskSubgroups(); }},
//@@ step 15
        {"scene", [&] { return BuildScene(); }},
        {"buffers", [&] { return MakeBuffers(); }},
//@@ step 16
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 14
    });
}

Result<void> Neighbours::AskSubgroups()
{
    // What the device's subgroups can do, chained behind VkPhysicalDeviceProperties2 (Lesson 62).
    VkPhysicalDeviceSubgroupProperties subgroups{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES};
    VkPhysicalDeviceProperties2        properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    properties.pNext = Devices::LinkExtensionStructs({&subgroups});
    vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);

    const Devices::SubgroupOps needed = Devices::SubgroupOp::Basic | Devices::SubgroupOp::Arithmetic;
    if ((subgroups.supportedStages & VK_SHADER_STAGE_COMPUTE_BIT) == 0u)
        return Failed(ErrorCode::NotSupported, "this GPU has no subgroup operations in compute shaders");
    if (!Devices::SubgroupOps::FromMask(subgroups.supportedOperations).Contains(needed))
        return Failed(ErrorCode::NotSupported, "this GPU's compute shaders lack the subgroup operations basic and arithmetic");
    LogInfo() << LogCategory() << "subgroups: " << subgroups.subgroupSize << " lanes" << End();
    return Ok();
}
//@@ step 15

Result<void> Neighbours::BuildScene()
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
    if (auto built = bottom(Common::MakePlane(4.f, 1u), "floor", floor_); !built)
        return built;
    if (auto built = bottom(Common::MakeCube(1.f), "block", block_); !built)
        return built;

    // The floor, custom index 0, and the three blocks, 1 to 3: the unit cube scaled to each block, standing on y = 0.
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
    {
        const glm::vec4& b = kBlocks[i];
        const glm::mat4 place = glm::scale(glm::translate(glm::mat4(1.f), glm::vec3(b.x, 0.5f * kBlockHeight, b.y)),
                                           glm::vec3(b.z, kBlockHeight, b.w));
        placed = placed && add(place, 1u + i, *block_);
    }
    if (!placed)
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused an instance");
    return RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                     std::span<const VkAccelerationStructureInstanceKHR>(records), "scene")
        .MoveInto(scene_);
}

Result<void> Neighbours::MakeBuffers()
{
    if (TargetWidth() != 4u * TargetHeight())
        return Failed(ErrorCode::InvalidArgument, "the width must be four times the height: four square panels");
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

    std::vector<Lamp> lamps;
    for (uint32_t i = 0; i < kLamps; ++i)
        lamps.push_back(MakeLamp(i));
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Lamp>(lamps),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "lamps")
                        .MoveInto(lamps_);
        !made)
        return made;

//@@ step 15 until 19
    // One reservoir and one height a pixel of the view.
//@@ step 19
    // One reservoir and one height a pixel of the view, and two counters.
//@@ step 15
    const uint64_t pixels = uint64_t{TargetHeight()} * TargetHeight();
    auto storage = [&](uint64_t bytes, VkBufferUsageFlags extra, const char* name, std::optional<Resources::Buffer>& out) {
        return Resources::BufferBuilder()
            .SetSize(bytes)
            .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | extra)
            .SetMemory(GpuMemory::MemoryUsage::DeviceLocal)
            .SetDebugName(name)
            .Build(Device(), Allocator())
            .MoveInto(out);
    };
    if (auto made = storage(pixels * sizeof(PathTracing::GpuReservoir), 0u, "reservoirs", reservoirs_); !made)
        return made;
    if (auto made = storage(pixels * sizeof(float), 0u, "heights", heights_); !made)
        return made;
//@@ step 19
    if (auto made = storage(2u * sizeof(uint32_t), VK_BUFFER_USAGE_TRANSFER_DST_BIT, "counts", counts_); !made)
        return made;
//@@ step 15
    LogInfo() << LogCategory() << kLamps << " lamps; " << pixels << " reservoirs of 16 bytes" << End();
    return Ok();
}
//@@ step 16

Result<void> Neighbours::MakePipeline()
{
//@@ step 16 until 19
    // The set: the picture, the scene, the lamps, the reservoirs and the heights.
//@@ step 19
    // The set: the picture, the scene, the lamps, the reservoirs, the heights and the counts.
//@@ step 16
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, compute)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .AddBinding(4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
//@@ step 19
                        .AddBinding(5, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
//@@ step 16
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
//@@ step 16 until 19
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 3)
//@@ step 19
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 4)
//@@ step 16
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteAccelerationStructure(1, scene_->Handle())
        .WriteBuffer(2, lamps_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(3, reservoirs_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(4, heights_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
//@@ step 19
        .WriteBuffer(5, counts_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
//@@ step 16
        .Update(Device(), set_);

    // Every pass runs one invocation a pixel of the view, a square the target's height.
    const Pipelines::DispatchSize local{kGroup, kGroup, 1u};
    groups_ = Pipelines::DispatchFor({TargetHeight(), TargetHeight(), 1u}, local);
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    if (const auto problems = Pipelines::ValidateDispatch(groups_, local, limits); !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << groups_.x << " x " << groups_.y << " groups of 8 x 8, three passes; " << candidates_
              << " fresh candidates a pixel; 16 neighbours" << End();

    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/neighbours.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push))
        .Build(Device())
        .MoveInto(shade_);
}
//@@ step 14

Result<void> Neighbours::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

//@@ step 14 until 16
    // For now the target is cleared to one dark grey, and left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &grey, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 16 until 19
    // Last frame read the reservoirs this frame writes again: its work first.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
//@@ step 19
    // Last frame read the counters and the reservoirs this frame writes again: its work first. Then the counters to 0.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT |
                                  VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    vkCmdFillBuffer(cb, counts_->Handle(), 0u, VK_WHOLE_SIZE, 0u);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
//@@ step 16

    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    shade_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, shade_->Layout(), 0, 1, &set_, 0, nullptr);
    for (uint32_t pass = 0u; pass < 3u; ++pass)
    {
//@@ step 16 until 19
        // Pass 1 reads the reservoirs and heights pass 0 wrote, at other pixels; and every pass writes the picture.
//@@ step 19
        // Pass 1 reads the reservoirs and heights pass 0 wrote, at other pixels; pass 2 reads the counts pass 1 added
        // up; and every pass writes the picture.
//@@ step 16
        if (pass > 0u)
            Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                      VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                      VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
        const Push push{pass, static_cast<uint32_t>(frame.Index()), seed_, candidates_};
        vkCmdPushConstants(cb, shade_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push), &push);
        vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    }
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
    return frame.Submit(cb);
}

} // namespace Apps
