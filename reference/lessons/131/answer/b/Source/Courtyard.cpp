//@@ step 15
#include "Courtyard.hpp"

//@@ step 17
#include <Commands/Command.hpp>
//@@ step 16
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <Core/Log.hpp>
//@@ step 15
#include <Framework/Steps.hpp>
//@@ step 19
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 16
#include <RayTracing/AccelerationInputs.hpp>
//@@ step 17
#include <Resources/ImageView.hpp>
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
// Until the picture is drawn: the target cleared to the floor's stone colour (picture.comp's kStone).
constexpr VkClearColorValue kStoneColour{{0.80f, 0.76f, 0.70f, 1.f}};
//@@ step 16
// The balls: each the sphere of radius 1, scaled by its radius and moved so that it rests on the floor at (x, z).
struct BallDesc final
{
    float x, z, radius;
};
constexpr BallDesc kBalls[] = {
    {-1.7f, -0.6f, 0.75f}, {0.7f, -1.2f, 0.55f}, {1.6f, 0.5f, 0.38f}, {-0.3f, 0.9f, 0.25f},
};
//@@ step 17

constexpr uint32_t kMapSide    = 64u;   // the normal map: 64 x 64 texels, one cobble
//@@ step 19
constexpr uint32_t kPixelGroup = 8u;    // ao.comp's and picture.comp's local size, 8 x 8
//@@ step 20
constexpr uint32_t kTreeSide   = 16u;   // tiles.comp's local size, 16 x 16: 256 invocations, a tree of 256
//@@ step 17

// One texel of the normal map, as stored: the cobble's normal n in tangent space, x the way u grows, y the way v
// grows, z out of the floor, each as (n + 1) / 2 in 8 bits. A cobble is a dome of radius 0.42 of the texel square,
// its sides leaning out by up to 0.75; outside it, the mortar, flat.
uint32_t CobbleTexel(uint32_t x, uint32_t y)
{
    const float dx = (static_cast<float>(x) + 0.5f) / kMapSide - 0.5f;
    const float dy = (static_cast<float>(y) + 0.5f) / kMapSide - 0.5f;
    const float r  = std::sqrt(dx * dx + dy * dy);
    glm::vec3 n{0.f, 0.f, 1.f};
    if (r < 0.42f)
    {
        const float lean = 0.75f * r / 0.42f;
        n = {dx / std::max(r, 1e-6f) * lean, dy / std::max(r, 1e-6f) * lean, std::sqrt(1.f - lean * lean)};
    }
    auto stored = [](float v) { return static_cast<uint32_t>(std::lround((v + 1.f) * 0.5f * 255.f)); };
    return stored(n.x) | stored(n.y) << 8u | stored(n.z) << 16u | 255u << 24u;
}
//@@ step 15
} // namespace

//@@ step 15 until 20
Courtyard::Courtyard() : App("Courtyard", "Stone balls on cobbles in an even sky: bent normals, a needle a tile") {}
//@@ step 20
Courtyard::Courtyard() : App("Courtyard", "Stone balls on cobbles in an even sky: bent normals, a needle a tile")
{
    AddOption("hide_needles", "The picture alone, without each tile's needle", hideNeedles_);
}
//@@ step 15

Result<void> Courtyard::Setup()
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
//@@ step 17
        {"normal map", [&] { return MakeNormalMap(); }},
//@@ step 19
        {"buffers", [&] { return MakeBuffers(); }},
        {"sets", [&] { return MakeSets(); }},
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 15
    });
}
//@@ step 16

Result<void> Courtyard::BuildScene()
{
    // Two meshes, each in a bottom level of its own. Their buffers are read only by the build: locals.
    const VkBufferUsageFlags usage =
        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    auto bottom = [&](const Common::Mesh& mesh, const char* name,
                      std::optional<RayTracing::AccelerationStructure>& out) -> Result<void> {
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
    if (auto built = bottom(Common::MakeSphere(1.f, 64u, 32u), "ball", ball_); !built)
        return built;

    // The floor, 200 across, at y = 0, custom index 0; then each ball, custom index 1.
    const glm::mat4 one(1.f);
    std::vector<VkAccelerationStructureInstanceKHR> records;
    auto add = [&](const glm::mat4& place, const RayTracing::AccelerationStructure& mesh, uint32_t customIndex) {
        RayTracing::AsInstanceDesc desc;
        std::copy_n(glm::value_ptr(place), 16, desc.transform.begin());   // column by column, as glm keeps it
        desc.customIndex = customIndex;
        desc.blas        = mesh.Address();
        const auto record = RayTracing::MakeInstance(desc);
        if (record)
            records.push_back(*record);
        return record.has_value();
    };
    if (!add(glm::scale(one, glm::vec3{200.f}), *floor_, 0u))
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused the floor");
    for (const BallDesc& b : kBalls)
        if (!add(glm::translate(one, {b.x, b.radius, b.z}) * glm::scale(one, glm::vec3{b.radius}), *ball_, 1u))
            return Failed(ErrorCode::InvalidArgument, "MakeInstance refused a ball");
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                               std::span<const VkAccelerationStructureInstanceKHR>(records), "scene")
                         .MoveInto(scene_);
        !built)
        return built;
    LogInfo() << LogCategory() << "the scene: " << std::size(kBalls) << " balls on a floor, a top level of "
              << scene_->Size() << " bytes" << End();
    return Ok();
}
//@@ step 17

Result<void> Courtyard::MakeNormalMap()
{
    std::vector<uint32_t> texels(kMapSide * kMapSide);
    for (uint32_t y = 0u; y < kMapSide; ++y)
        for (uint32_t x = 0u; x < kMapSide; ++x)
            texels[y * kMapSide + x] = CobbleTexel(x, y);
    // UNORM, not SRGB: the numbers are directions, not colours, and must reach the shader as they were stored.
    Resources::ImageBuilder builder;
    builder.SetExtent(kMapSide, kMapSide)
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
        .SetDebugName("cobbles");
    auto made = builder.Build(Device(), Allocator());
    if (!made)
        return made.GetError();
    auto staging = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(texels),
                                         VK_BUFFER_USAGE_TRANSFER_SRC_BIT, "staging");
    if (!staging)
        return staging.GetError();
    const VkImage           image  = made->Handle();
    const VkBufferImageCopy region = Resources::MakeBufferImageCopy(builder.Desc(), 0u, 0u, 1u, 0u);
    if (auto copied = Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
            Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                       VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdCopyBufferToImage(cb, staging->Handle(), image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &region);
            Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                       VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        });
        !copied)
        return copied.GetError();
    cobbles_.emplace(std::move(made).Value());
    LogInfo() << LogCategory() << "the normal map: " << kMapSide << " x " << kMapSide << " texels, one cobble" << End();
    // Linear between texels; repeated, so that one cobble tiles the whole floor.
    return Resources::SamplerBuilder()
        .SetFilter(Resources::Filter::Linear)
        .SetAddressMode(Resources::AddressMode::Repeat)
        .SetDebugName("cobbles")
        .Build(Device())
        .MoveInto(sampler_);
}
//@@ step 19

Result<void> Courtyard::MakeBuffers()
{
//@@ step 19 until 20
    // Each pixel's record, 32 bytes: its bent sum and open count, its mapped normal and its surface. Only the GPU reads
    // and writes it.
//@@ step 20
    // Each pixel's record, 32 bytes: its bent sum and open count, its mapped normal and its surface. Each tile's: its
    // mean bent normal and its openness, 16 bytes. Only the GPU reads and writes them.
    const uint32_t tiles = ((TargetWidth() + kTile - 1u) / kTile) * ((TargetHeight() + kTile - 1u) / kTile);
//@@ step 19
    auto make = [&](VkDeviceSize bytes, const char* name, std::optional<Resources::Buffer>& out) {
        return Resources::BufferBuilder()
            .SetSize(bytes)
            .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
            .SetMemory(GpuMemory::MemoryUsage::DeviceLocal)
            .SetDebugName(name)
            .Build(Device(), Allocator())
            .MoveInto(out);
    };
    if (auto made = make(VkDeviceSize{TargetWidth()} * TargetHeight() * 32u, "pixels", pixels_); !made)
        return made;
//@@ step 20
    if (auto made = make(VkDeviceSize{tiles} * 16u, "tiles", tiles_); !made)
        return made;
    LogInfo() << LogCategory() << "the tiles: " << tiles << " of " << kTile << " x " << kTile << " pixels" << End();
//@@ step 19
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}

Result<void> Courtyard::MakeSets()
{
    // One set for the three shaders; each reads the bindings it declares.
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, compute)   // the scene
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, compute)       // the normal map
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)               // the pixels
//@@ step 20
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)               // the tiles
//@@ step 19
                        .AddBinding(4, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)                // the picture
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1)
//@@ step 19 until 20
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
//@@ step 20
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2)
//@@ step 19
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteAccelerationStructure(0, scene_->Handle())
        .WriteImage(1, cobbles_->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
        .WriteBuffer(2, pixels_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
//@@ step 20
        .WriteBuffer(3, tiles_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
//@@ step 19
        .WriteImage(4, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Courtyard::MakePipelines()
{
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    // One invocation a pixel, in groups of 8 x 8, the counts rounded up.
    pixelGroups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {kPixelGroup, kPixelGroup, 1u});
    if (const auto problems = Pipelines::ValidateDispatch(pixelGroups_, {kPixelGroup, kPixelGroup, 1u}, limits);
        !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
//@@ step 19 until 20
    LogInfo() << LogCategory() << "the picture: " << TargetWidth() << " x " << TargetHeight() << ", " << pixelGroups_.x
              << " x " << pixelGroups_.y << " groups of 8 x 8" << End();
//@@ step 20
    // The reduction: one group a tile of 32 x 32 pixels, 16 x 16 invocations of four pixels each.
    tileGroups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {kTile, kTile, 1u});
    if (const auto problems = Pipelines::ValidateDispatch(tileGroups_, {kTreeSide, kTreeSide, 1u}, limits);
        !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    if (!Pipelines::SharedMemoryFits(kTreeSide * kTreeSide * 16u, limits))
        return Failed(ErrorCode::NotSupported, "the reduction's 4096 bytes of shared memory do not fit");
    LogInfo() << LogCategory() << "the picture: " << TargetWidth() << " x " << TargetHeight() << ", " << pixelGroups_.x
              << " x " << pixelGroups_.y << " groups of 8 x 8; the tiles: " << tileGroups_.x << " x " << tileGroups_.y
              << " groups of 16 x 16" << End();
//@@ step 19
    auto make = [&](const char* file, std::optional<Pipelines::Pipeline>& out) {
        return Pipelines::ComputePipelineBuilder()
            .SetShader(ShaderPath(file))
            .AddDescriptorSetLayout(*setLayout_)
            .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push))
            .Build(Device())
            .MoveInto(out);
    };
    if (auto made = make("Shaders/ao.comp", ao_); !made)
        return made;
//@@ step 20
    if (auto made = make("Shaders/tiles.comp", average_); !made)
        return made;
//@@ step 19
    return make("Shaders/picture.comp", paint_);
}
//@@ step 15

Result<void> Courtyard::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 19 until 20

    const Push push{TargetWidth(), TargetHeight()};
//@@ step 20

    const Push push{TargetWidth(), TargetHeight(), hideNeedles_ ? 0u : 1u};
//@@ step 19
    const VkPipelineStageFlags2 shader = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    auto run = [&](const Pipelines::Pipeline& pipeline, const Pipelines::DispatchSize& groups) {
        pipeline.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 1, &set_, 0, nullptr);
        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push), &push);
        vkCmdDispatch(cb, groups.x, groups.y, groups.z);
    };
    // A shader's storage writes, made readable to the next shader's reads.
    auto written = [&] {
        Sync::RecordMemoryBarrier(cb, shader, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, shader,
                                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
    };

    run(*ao_, pixelGroups_);        // each pixel's bent sum and openness
    written();
//@@ step 20
    run(*average_, tileGroups_);    // each tile's mean
    written();
//@@ step 19
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    run(*paint_, pixelGroups_);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 15

//@@ step 15 until 19
    // The target: cleared to the floor's colour, then left as the framework expects.
//@@ step 19
    // The picture onto the target, which is then left as the framework expects.
//@@ step 15
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//@@ step 15 until 19
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kStoneColour, 1u, &all);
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

} // namespace Apps
//@@ end
