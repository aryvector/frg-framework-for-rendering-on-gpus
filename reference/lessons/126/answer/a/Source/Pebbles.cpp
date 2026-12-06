//@@ step 8
#include "Pebbles.hpp"

//@@ step 10
#include <Commands/Command.hpp>
//@@ step 9
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <Core/Log.hpp>
//@@ step 8
#include <Framework/Steps.hpp>
//@@ step 12
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 9
#include <RayTracing/AccelerationInputs.hpp>
//@@ step 12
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
// Until the picture is drawn: the target cleared to the clay's colour where every ray gets out (clay.comp's kClay).
constexpr VkClearColorValue kClay{{0.95f, 0.91f, 0.85f, 1.f}};
//@@ step 9
// The custom indices: what a ray hit.
constexpr uint32_t kFloor = 0u, kStone = 1u;

// The stones: each the sphere of radius 1, scaled by its radius and moved so that it rests on the floor at (x, z), or
// floats `lift` above it.
struct StoneDesc final
{
    float x, z, radius, lift;
};
constexpr StoneDesc kStones[] = {
    {-0.95f, 0.05f, 0.60f, 0.f},   {0.40f, -0.45f, 0.45f, 0.f}, {1.10f, 0.40f, 0.32f, 0.f},
    {0.30f, 0.70f, 0.24f, 0.f},    {-0.25f, 1.05f, 0.17f, 0.f}, {0.62f, 1.15f, 0.13f, 0.f},
    {1.45f, -0.95f, 0.40f, 0.10f}, // held 0.1 above the floor: a gap under it
    {-1.75f, -1.05f, 0.25f, 0.f},  {-0.35f, -1.25f, 0.20f, 0.f},
};
//@@ step 12

constexpr uint32_t kPixelGroup = 8u;     // ao.comp's and clay.comp's local size, 8 x 8
//@@ step 14
constexpr uint32_t kAverageGroup = 16u;  // average.comp's local size, 16 x 16
//@@ step 8
} // namespace

Pebbles::Pebbles() : App("Pebbles", "Stones on a floor in an even sky: ambient occlusion by ray queries from compute") {}

Result<void> Pebbles::Setup()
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
//@@ step 9
        {"scene", [&] { return BuildScene(); }},
//@@ step 10
        {"images", [&] { return MakeImages(); }},
//@@ step 12
        {"sets", [&] { return MakeSets(); }},
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 8
    });
}
//@@ step 9

Result<void> Pebbles::BuildScene()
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
        // A Vertex3D is a position, a normal and a uv: the build reads the position, the first 12 bytes of every 32.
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
    if (auto built = bottom(Common::MakeSphere(1.f, 64u, 32u), "stone", stone_); !built)
        return built;

    // The floor, 24 across, at y = 0; then each stone. The custom index says which of the two a ray hit.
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
    if (!add(glm::scale(one, glm::vec3{24.f}), *floor_, kFloor))
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused the floor");
    for (const StoneDesc& s : kStones)
        if (!add(glm::translate(one, {s.x, s.radius + s.lift, s.z}) * glm::scale(one, glm::vec3{s.radius}), *stone_, kStone))
            return Failed(ErrorCode::InvalidArgument, "MakeInstance refused a stone");
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                               std::span<const VkAccelerationStructureInstanceKHR>(records), "scene")
                         .MoveInto(scene_);
        !built)
        return built;
    LogInfo() << LogCategory() << "the scene: " << std::size(kStones) << " stones on a floor, a top level of "
              << scene_->Size() << " bytes" << End();
    return Ok();
}
//@@ step 10

Result<void> Pebbles::MakeImages()
{
    // The ambient-occlusion buffer: a whole number a pixel (how many of its 16 rays got out), one layer a frame.
    Resources::ImageBuilder occlusion;
    occlusion.SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R32_UINT)
        .SetArrayLayers(kLayers)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT)
        .SetDebugName("occlusion");
    occlusionDesc_ = occlusion.Desc();
    if (auto made = occlusion.Build(Device(), Allocator()).MoveInto(occlusion_); !made)
        return made;
    // A 2D view of each layer, for the shader that writes it; the image's own view sees all four, as a 2D array.
    for (uint32_t k = 0u; k < kLayers; ++k)
    {
        Resources::ImageViewDesc view;
        view.type      = VK_IMAGE_VIEW_TYPE_2D;
        view.range     = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, k, 1u};
        view.debugName = "occlusion layer " + std::to_string(k);
        if (auto made = Resources::ImageView::Create(Device(), occlusion_->Handle(), occlusionDesc_, view).MoveInto(layer_[k]);
            !made)
            return made;
    }
    // The buffer stays in GENERAL, the layout a storage image is used in, from here on.
    if (auto moved = Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
            Resources::TransitionImage(cb, occlusion_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                       VK_IMAGE_LAYOUT_GENERAL);
        });
        !moved)
        return moved;
    LogInfo() << LogCategory() << "the occlusion buffer: " << kLayers << " layers of " << TargetWidth() << " x "
              << TargetHeight() << " counts" << End();

    // The picture, which clay.comp writes and the frame blits onto the target; and the total, which average.comp adds
    // up and clay.comp reads.
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(TargetWidth(), TargetHeight())
                        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                        .SetDebugName("picture")
                        .Build(Device(), Allocator())
                        .MoveInto(picture_);
        !made)
        return made;
    const uint32_t zero = 0u;
    return Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(&zero, 1u),
                                 VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, "total")
        .MoveInto(total_);
}
//@@ step 12

Result<void> Pebbles::MakeSets()
{
    // One set layout for all three shaders; each reads the bindings it declares.
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)                // one layer, written
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, compute)   // the scene
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)                // every layer, read
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)               // the total
                        .AddBinding(4, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)                // the picture
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(kLayers)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 3)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    // Set k writes layer k: the four sets differ only in binding 0.
    for (uint32_t k = 0u; k < kLayers; ++k)
    {
        if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_[k]); !made)
            return made;
        Descriptors::DescriptorWriter()
            .WriteImage(0, layer_[k]->Handle(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .WriteAccelerationStructure(1, scene_->Handle())
            .WriteImage(2, occlusion_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .WriteBuffer(3, total_->Handle(), 0u, sizeof(uint32_t), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
            .WriteImage(4, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .Update(Device(), set_[k]);
    }
    return Ok();
}

Result<void> Pebbles::MakePipelines()
{
    // One invocation a pixel, in groups of 8 x 8, the counts rounded up.
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    pixelGroups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {kPixelGroup, kPixelGroup, 1u});
    if (const auto problems = Pipelines::ValidateDispatch(pixelGroups_, {kPixelGroup, kPixelGroup, 1u}, limits);
        !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << "the picture: " << TargetWidth() << " x " << TargetHeight() << ", " << pixelGroups_.x
              << " x " << pixelGroups_.y << " groups of 8 x 8" << End();
//@@ step 14
    // The reduction: one invocation a pixel too, in groups of 16 x 16, each with 256 numbers in shared memory.
    averageGroups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {kAverageGroup, kAverageGroup, 1u});
    if (const auto problems = Pipelines::ValidateDispatch(averageGroups_, {kAverageGroup, kAverageGroup, 1u}, limits);
        !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    if (!Pipelines::SharedMemoryFits(kAverageGroup * kAverageGroup * sizeof(uint32_t), limits))
        return Failed(ErrorCode::NotSupported, "the reduction's 1024 bytes of shared memory do not fit");
    LogInfo() << LogCategory() << "the average: " << averageGroups_.x << " x " << averageGroups_.y << " groups of 16 x 16"
              << End();
//@@ step 12
    auto make = [&](const char* file, std::optional<Pipelines::Pipeline>& out) {
        return Pipelines::ComputePipelineBuilder()
            .SetShader(ShaderPath(file))
            .AddDescriptorSetLayout(*setLayout_)
            .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push))
            .Build(Device())
            .MoveInto(out);
    };
    if (auto made = make("Shaders/ao.comp", trace_); !made)
        return made;
//@@ step 14
    if (auto made = make("Shaders/average.comp", average_); !made)
        return made;
//@@ step 12
    return make("Shaders/clay.comp", clay_);
}
//@@ step 8

Result<void> Pebbles::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 12

    // Frame f writes layer f % 4; the shaders average the layers written so far, at most four.
    const uint32_t index = static_cast<uint32_t>(frame.Index());
    const uint32_t layer = index % kLayers;
    const Push     push{index, std::min(index + 1u, kLayers)};
    const VkPipelineStageFlags2 shader = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    auto run = [&](const Pipelines::Pipeline& pipeline, const Pipelines::DispatchSize& groups) {
        pipeline.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 1, &set_[layer], 0, nullptr);
        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push), &push);
        vkCmdDispatch(cb, groups.x, groups.y, groups.z);
    };

    // This frame's layer: every pixel's count of open rays. The frame before is over: the framework waited for it.
    run(*trace_, pixelGroups_);
//@@ step 14

    // The total, from 0: the clear, which the reduction's atomics must come after.
    vkCmdFillBuffer(cb, total_->Handle(), 0u, sizeof(uint32_t), 0u);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, shader,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
//@@ step 12
    // The layer just written, made readable.
    Sync::RecordMemoryBarrier(cb, shader, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, shader, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
//@@ step 14
    // The reduction adds every count into the total; its result, made readable.
    run(*average_, averageGroups_);
    Sync::RecordMemoryBarrier(cb, shader, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, shader, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
//@@ step 12

    // The picture, from the layers and the total.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    run(*clay_, pixelGroups_);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 8

//@@ step 8 until 12
    // The target: cleared to the clay's colour, then left as the framework expects.
//@@ step 12
    // The picture onto the target, which is then left as the framework expects.
//@@ step 8
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//@@ step 8 until 12
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kClay, 1u, &all);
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

} // namespace Apps
//@@ end
