//@@ step 15
#include "Divergence.hpp"

//@@ step 17
#include <Common/CpuRandom.hpp>
//@@ step 16
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
//@@ step 15
#include <Core/Log.hpp>
#include <Devices/FeatureChain.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Framework/Steps.hpp>
//@@ step 18
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 16
#include <RayTracing/AccelerationInputs.hpp>
//@@ step 18
#include <Sync/Sync.hpp>
//@@ step 15

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 16
// One ball: its centre and its radius. Its custom index is its place here plus 1: matte, striped, mirror.
struct BallDesc final
{
    float x, y, z, radius;
};
constexpr BallDesc kBalls[] = {{-0.9f, 0.45f, 0.3f, 0.45f}, {0.15f, 0.55f, -0.5f, 0.55f}, {1.0f, 0.4f, 0.5f, 0.4f}};
//@@ step 15

constexpr uint32_t        kGroup = 8u;   // the shader's local size, 8 x 8
constexpr VkClearColorValue kHole{{1.f, 0.f, 1.f, 1.f}};   // magenta: a pixel no ray wrote
} // namespace

Divergence::Divergence() : App("Divergence", "The same rays in order and shuffled: how many branches each subgroup takes")
//@@ step 15 until 17
{}
//@@ step 17
{
    AddOption("seed", "The seed of the shuffle", seed_);
}
//@@ step 15

Result<void> Divergence::Setup()
{
    return RunSteps("Setup", {
        {"layout", [&]() -> Result<void> {
             const StandardOptions& s = Standard();
             if (s.width % (2u * kGroup) != 0u || s.height != s.width)
                 return Failed(ErrorCode::InvalidArgument, "--width must be a multiple of 16, and --height the same");
             view_ = s.width / 2u;
             return Ok();
         }},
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
        {"scene", [&] { return BuildScene(); }},
//@@ step 17
        {"shuffle", [&] { return MakeShuffle(); }},
//@@ step 18
        {"resources", [&] { return MakeResources(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 15
    });
}

Result<void> Divergence::AskSubgroups()
{
    VkPhysicalDeviceSubgroupProperties subgroups{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES};
    VkPhysicalDeviceProperties2        properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    properties.pNext = Devices::LinkExtensionStructs({&subgroups});
    vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);
    if ((subgroups.supportedStages & VK_SHADER_STAGE_COMPUTE_BIT) == 0u)
        return Failed(ErrorCode::NotSupported, "this GPU has no subgroup operations in compute shaders");
    if (!Devices::SubgroupOps::FromMask(subgroups.supportedOperations)
             .Contains(Devices::SubgroupOp::Basic | Devices::SubgroupOp::Ballot))
        return Failed(ErrorCode::NotSupported, "this GPU's compute shaders lack the subgroup operations basic and ballot");
    LogInfo() << LogCategory() << "subgroups: " << subgroups.subgroupSize << " lanes" << End();
    return Ok();
}
//@@ step 16

Result<void> Divergence::BuildScene()
{
    auto bottom = [&](const Common::Mesh& mesh, const char* name,
                      std::optional<RayTracing::AccelerationStructure>& out) -> Result<void> {
        const VkBufferUsageFlags usage =
            VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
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
    if (auto built = bottom(Common::MakePlane(1.f, 1u), "floor", floor_); !built)
        return built;
    if (auto built = bottom(Common::MakeSphere(1.f, 48u, 24u), "ball", ball_); !built)
        return built;

    std::vector<VkAccelerationStructureInstanceKHR> records;
    auto add = [&](const glm::mat4& place, uint32_t customIndex, const RayTracing::AccelerationStructure& mesh) -> Result<void> {
        RayTracing::AsInstanceDesc desc;
        std::copy_n(glm::value_ptr(place), 16, desc.transform.begin());
        desc.customIndex = customIndex;
        desc.blas        = mesh.Address();
        const auto made = RayTracing::MakeInstance(desc);
        if (!made)
            return Failed(ErrorCode::InvalidArgument, "MakeInstance refused an instance");
        records.push_back(*made);
        return Ok();
    };
    const glm::mat4 one(1.f);
    if (auto added = add(glm::scale(one, glm::vec3{12.f}), 0u, *floor_); !added)
        return added;
    for (uint32_t k = 0u; k < std::size(kBalls); ++k)
    {
        const BallDesc& b = kBalls[k];
        if (auto added = add(glm::translate(one, {b.x, b.y, b.z}) * glm::scale(one, glm::vec3{b.radius}), k + 1u, *ball_);
            !added)
            return added;
    }
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                               std::span<const VkAccelerationStructureInstanceKHR>(records), "scene")
                         .MoveInto(scene_);
        !built)
        return built;
    LogInfo() << LogCategory() << "the scene: a floor and " << std::size(kBalls) << " balls, a top level of "
              << scene_->Size() << " bytes" << End();
    return Ok();
}
//@@ step 17

// The shuffle: every ray of a picture once, in an order from the seed (Fisher and Yates: each place from the last
// down takes a place chosen from those not yet taken).
Result<void> Divergence::MakeShuffle()
{
    std::vector<uint32_t> rays(static_cast<size_t>(view_) * view_);
    std::iota(rays.begin(), rays.end(), 0u);
    Common::CpuRandom random(seed_);
    for (uint32_t i = static_cast<uint32_t>(rays.size()) - 1u; i > 0u; --i)
        std::swap(rays[i], rays[random.Below(i + 1u)]);
    LogInfo() << LogCategory() << "the shuffle: " << rays.size() << " rays, seed " << seed_ << "; the first lane traces ray "
              << rays[0] << End();
    return Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(rays), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                                 "shuffle")
        .MoveInto(shuffle_);
}
//@@ step 18

Result<void> Divergence::MakeResources()
{
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(TargetWidth(), TargetHeight())
                        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
                        .SetDebugName("picture")
                        .Build(Device(), Allocator())
                        .MoveInto(picture_);
        !made)
        return made;
//@@ step 19
    const uint32_t zeros[4] = {0u, 0u, 0u, 0u};
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(zeros),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, "counts")
                        .MoveInto(counts_);
        !made)
        return made;
//@@ step 18
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, compute)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
//@@ step 19
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
//@@ step 18
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
//@@ step 18 until 19
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
//@@ step 19
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2)
//@@ step 18
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteAccelerationStructure(0, scene_->Handle())
        .WriteImage(1, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteBuffer(2, shuffle_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
//@@ step 19
        .WriteBuffer(3, counts_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
//@@ step 18
        .Update(Device(), set_);
    return Ok();
}

Result<void> Divergence::MakePipeline()
{
    // One invocation a ray: both halves side by side, the width of the target and the height of one picture.
    groups_ = Pipelines::DispatchFor({TargetWidth(), view_, 1u}, {kGroup, kGroup, 1u});
    const auto problems =
        Pipelines::ValidateDispatch(groups_, {kGroup, kGroup, 1u}, Pipelines::QueryComputeLimits(Device().PhysicalHandle()));
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << "the dispatch: " << groups_.x << " x " << groups_.y << " groups of 8 x 8, "
              << TargetWidth() * view_ << " rays" << End();
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/divergence.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .Build(Device())
        .MoveInto(pipeline_);
}
//@@ step 15

Result<void> Divergence::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 18

//@@ step 18 until 19
    // The picture magenta: a pixel no ray writes stays magenta.
//@@ step 19
    // The counts from 0, and the picture magenta: a pixel no ray writes stays magenta.
    vkCmdFillBuffer(cb, counts_->Handle(), 0u, VK_WHOLE_SIZE, 0u);
//@@ step 18
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, picture, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kHole, 1u, &all);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               VK_IMAGE_LAYOUT_GENERAL);

    // Every ray, both halves, in one dispatch.
    pipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
//@@ step 19
    Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
//@@ step 18
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 15

//@@ step 15 until 18
    // The target: magenta, the colour of a pixel no ray wrote, then left as the framework expects.
//@@ step 18
    // The picture onto the target, which is then left as the framework expects.
//@@ step 15
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//@@ step 15 until 18
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kHole, 1u, &all);
//@@ step 18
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

Result<void> Divergence::Cleanup()
{
    // The last frame is over (the framework waited for it): its counts. Cleanup also runs after a Setup that failed.
    if (!counts_)
        return Ok();
    if (auto read = counts_->Invalidate(); !read)
        return read;
    uint32_t c[4] = {};
    std::memcpy(c, counts_->MappedData(), sizeof(c));
    const char* names[2] = {"in order", "shuffled"};
    for (int h = 0; h < 2; ++h)
    {
        char mean[16];
        std::snprintf(mean, sizeof(mean), "%.2f", c[2 + h] ? static_cast<double>(c[h]) / c[2 + h] : 0.0);
        LogInfo() << LogCategory() << names[h] << ": " << c[2 + h] << " subgroups took " << c[h] << " branches, "
                  << mean << " each" << End();
    }
    return Ok();
}
//@@ step 15

} // namespace Apps
//@@ end
