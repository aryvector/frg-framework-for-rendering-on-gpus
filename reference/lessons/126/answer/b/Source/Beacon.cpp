//@@ step 15
#include "Beacon.hpp"

//@@ step 19
#include <Commands/Command.hpp>
//@@ step 16
#include <Common/Maths.hpp>
//@@ step 15
#include <Core/Log.hpp>
#include <Devices/FeatureChain.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Framework/Steps.hpp>
//@@ step 19
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 16
#include <RayTracing/AccelerationInputs.hpp>
//@@ step 19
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
// Until the map is drawn: the target cleared to the night's colour (bar.comp's kTrack).
constexpr VkClearColorValue kNight{{0.08f, 0.09f, 0.14f, 1.f}};
//@@ step 16
// ---- The terrain (given in the README) ----

constexpr float    kHalfSide = 4.f;    // the terrain covers x and z from -4 to 4
constexpr uint32_t kCells    = 160u;   // 160 x 160 squares, two triangles each

float Bump(float x, float z, float cx, float cz, float height, float width)
{
    const float dx = x - cx, dz = z - cz;
    return height * std::exp(-(dx * dx + dz * dz) / width);
}

// The ground's height at (x, z): five hills and a gentle swell.
float Height(float x, float z)
{
    return Bump(x, z, -1.4f, -0.5f, 0.75f, 0.30f) + Bump(x, z, 1.5f, 0.8f, 0.95f, 0.40f) +
           Bump(x, z, 0.3f, -1.5f, 0.60f, 0.20f) + Bump(x, z, -2.3f, 1.2f, 0.85f, 0.50f) +
           Bump(x, z, 2.4f, -1.3f, 0.50f, 0.25f) + 0.08f * std::sin(2.3f * x + 0.5f) * std::cos(1.9f * z - 0.3f);
}
//@@ step 19

constexpr float    kMapHalf = 3.5f;   // the map covers x from -3.5 to 3.5: the shader's kMapHalf
constexpr uint32_t kGroup   = 8u;     // both shaders' local size, 8 x 8
constexpr uint32_t kBarRows = 8u;     // the bar covers the map's first rows: bar.comp's kBarRows
//@@ step 15
} // namespace

Beacon::Beacon() : App("Beacon", "A lamp over hills: a map of where its light reaches, by ray queries from compute")
{
    AddOption("lamp_x", "The lamp's x, in the world", lampX_);
    AddOption("lamp_z", "The lamp's z, in the world", lampZ_);
    AddOption("lamp_height", "The lamp's height above y = 0", lampHeight_);
}

Result<void> Beacon::Setup()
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
//@@ step 16
        {"terrain", [&] { return BuildTerrain(); }},
//@@ step 19
        {"resources", [&] { return MakeResources(); }},
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 15
    });
}

Result<void> Beacon::AskSubgroups()
{
    VkPhysicalDeviceSubgroupProperties subgroups{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES};
    VkPhysicalDeviceProperties2        properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    properties.pNext = Devices::LinkExtensionStructs({&subgroups});
    vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);
    const Devices::SubgroupOps needed = Devices::SubgroupOp::Basic | Devices::SubgroupOp::Arithmetic;
    if ((subgroups.supportedStages & VK_SHADER_STAGE_COMPUTE_BIT) == 0u)
        return Failed(ErrorCode::NotSupported, "this GPU has no subgroup operations in compute shaders");
    if (!Devices::SubgroupOps::FromMask(subgroups.supportedOperations).Contains(needed))
        return Failed(ErrorCode::NotSupported, "this GPU's compute shaders lack the subgroup operations basic and arithmetic");
    lanes_ = subgroups.subgroupSize;
    LogInfo() << LogCategory() << "subgroups: " << lanes_ << " lanes" << End();
    return Ok();
}
//@@ step 16

Result<void> Beacon::BuildTerrain()
{
    // The ground: (kCells + 1) x (kCells + 1) points, positions only, 12 bytes each.
    std::vector<glm::vec3> points;
    points.reserve((kCells + 1u) * (kCells + 1u));
    for (uint32_t j = 0u; j <= kCells; ++j)
        for (uint32_t i = 0u; i <= kCells; ++i)
        {
            const float x = -kHalfSide + 2.f * kHalfSide * static_cast<float>(i) / kCells;
            const float z = -kHalfSide + 2.f * kHalfSide * static_cast<float>(j) / kCells;
            points.push_back({x, Height(x, z), z});
        }
    std::vector<uint32_t> indices;
    indices.reserve(kCells * kCells * 6u);
    for (uint32_t j = 0u; j < kCells; ++j)
        for (uint32_t i = 0u; i < kCells; ++i)
        {
            const uint32_t a = j * (kCells + 1u) + i, b = a + 1u, c = a + kCells + 1u, d = c + 1u;
            for (uint32_t k : {a, c, b, b, c, d})
                indices.push_back(k);
        }
    const VkBufferUsageFlags usage =
        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    auto vertices = Resources::HostBuffer(Device(), Allocator(), std::span<const glm::vec3>(points), usage);
    if (!vertices)
        return vertices.GetError();
    auto corners = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(indices), usage);
    if (!corners)
        return corners.GetError();
    auto vertexAddress = vertices->DeviceAddress();
    if (!vertexAddress)
        return vertexAddress.GetError();
    auto indexAddress = corners->DeviceAddress();
    if (!indexAddress)
        return indexAddress.GetError();
    RayTracing::TriangleMeshDesc desc;
    desc.vertexAddress = *vertexAddress;
    desc.vertexCount   = static_cast<uint32_t>(points.size());
    desc.vertexStride  = sizeof(glm::vec3);
    desc.indexAddress  = *indexAddress;
    desc.indexCount    = static_cast<uint32_t>(indices.size());
    if (const auto problems = RayTracing::ValidateTriangles(desc); !problems.empty())
        return Failed(ErrorCode::InvalidArgument, "the terrain: " + problems.front());
    const RayTracing::BlasGeometry triangles = RayTracing::DescribeTriangles(desc);
    if (auto built = RayTracing::BuildBottomLevel(Device(), Allocator(), SetupPool(), Functions(), std::span(&triangles, 1u),
                                                  "terrain")
                         .MoveInto(ground_);
        !built)
        return built;

    RayTracing::AsInstanceDesc one;
    const glm::mat4 identity(1.f);
    std::copy_n(glm::value_ptr(identity), 16, one.transform.begin());
    one.blas = ground_->Address();
    const auto record = RayTracing::MakeInstance(one);
    if (!record)
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused the terrain");
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(), std::span(&*record, 1u), "scene")
                         .MoveInto(scene_);
        !built)
        return built;
    LogInfo() << LogCategory() << "the terrain: " << triangles.range.primitiveCount << " triangles, a bottom level of "
              << ground_->Size() << " bytes" << End();
    return Ok();
}
//@@ step 19

Result<void> Beacon::MakeResources()
{
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(TargetWidth(), TargetHeight())
                        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                        .SetDebugName("map")
                        .Build(Device(), Allocator())
                        .MoveInto(picture_);
        !made)
        return made;
    const uint32_t zero = 0u;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(&zero, 1u),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, "lit")
                        .MoveInto(lit_);
        !made)
        return made;
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, compute)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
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
        .WriteAccelerationStructure(1, scene_->Handle())
        .WriteBuffer(2, lit_->Handle(), 0u, sizeof(uint32_t), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Beacon::MakePipelines()
{
    // One invocation a texel, in groups of 8 x 8: the counts rounded up, so the last columns and rows are reached.
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    mapGroups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {kGroup, kGroup, 1u});
    barGroups_ = Pipelines::DispatchFor({TargetWidth(), kBarRows, 1u}, {kGroup, kGroup, 1u});
    for (const auto& problems : {Pipelines::ValidateDispatch(mapGroups_, {kGroup, kGroup, 1u}, limits),
                                 Pipelines::ValidateDispatch(barGroups_, {kGroup, kGroup, 1u}, limits)})
        if (!problems.empty())
            return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << "the map: " << TargetWidth() << " x " << TargetHeight() << ", " << mapGroups_.x << " x "
              << mapGroups_.y << " groups of 8 x 8; the bar: " << barGroups_.x << " x " << barGroups_.y << End();
    auto make = [&](const char* file, std::optional<Pipelines::Pipeline>& out) {
        return Pipelines::ComputePipelineBuilder()
            .SetShader(ShaderPath(file))
            .AddDescriptorSetLayout(*setLayout_)
            .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push))
            .Build(Device())
            .MoveInto(out);
    };
    if (auto made = make("Shaders/visibility.comp", map_); !made)
        return made;
    return make("Shaders/bar.comp", bar_);
}
//@@ step 15

Result<void> Beacon::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 19

    const Push push{{lampX_, lampHeight_, lampZ_}, 2.f * kMapHalf / static_cast<float>(TargetWidth())};
    const VkPipelineStageFlags2 shader = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    auto run = [&](const Pipelines::Pipeline& pipeline, const Pipelines::DispatchSize& groups) {
        pipeline.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 1, &set_, 0, nullptr);
        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push), &push);
        vkCmdDispatch(cb, groups.x, groups.y, groups.z);
    };

    // 1. The count from 0; the map, and its lit texels counted.
    vkCmdFillBuffer(cb, lit_->Handle(), 0u, sizeof(uint32_t), 0u);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, shader,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    run(*map_, mapGroups_);

    // 2. The bar, over the map's first rows: it reads the count, and writes where the map wrote.
    Sync::RecordMemoryBarrier(cb, shader, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, shader,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    run(*bar_, barGroups_);
    Resources::RecordHostReadBarrier(cb, shader, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 15

//@@ step 15 until 19
    // The target: cleared to the night's colour, then left as the framework expects.
//@@ step 19
    // 3. The map onto the target, which is then left as the framework expects.
//@@ step 15
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//@@ step 15 until 19
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kNight, 1u, &all);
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
//@@ step 19

Result<void> Beacon::Cleanup()
{
    // The last frame is over (the framework waited for it): its count, as the CPU reads it. Cleanup also runs after a
    // Setup that failed, perhaps before there was a count.
    if (!lit_)
        return Ok();
    if (auto read = lit_->Invalidate(); !read)
        return read;
    uint32_t lit = 0u;
    std::memcpy(&lit, lit_->MappedData(), sizeof(lit));
    const uint32_t texels = TargetWidth() * TargetHeight();
    LogInfo() << LogCategory() << "lit: " << lit << " of " << texels << " texels" << End();
    return Ok();
}
//@@ step 15

} // namespace Apps
//@@ end
