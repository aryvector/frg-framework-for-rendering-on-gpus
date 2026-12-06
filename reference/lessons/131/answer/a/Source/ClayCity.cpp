//@@ step 8
#include "ClayCity.hpp"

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
// Until the picture is drawn: the target cleared to the clay's colour where every ray gets out (filter.comp's kClay).
constexpr VkClearColorValue kClay{{0.95f, 0.91f, 0.85f, 1.f}};
//@@ step 9
// The buildings: each the cube of side 1, scaled to its width (x), height and depth (z), and moved so that it stands
// on the ground at (x, z). Building k, counted from 1, gets the custom index k; the ground's is 0.
struct BuildingDesc final
{
    float x, z, width, depth, height;
};
constexpr BuildingDesc kBuildings[] = {
    {-3.6f, -3.6f, 1.6f, 1.6f, 2.2f}, {-1.2f, -3.6f, 1.6f, 1.2f, 4.0f}, {1.2f, -3.6f, 1.4f, 1.6f, 1.4f},
    {3.6f, -3.6f, 1.6f, 1.6f, 3.0f},  {-3.6f, -1.2f, 1.2f, 1.6f, 1.0f}, {1.2f, -1.2f, 1.6f, 1.6f, 2.6f},
    {3.6f, -1.2f, 1.0f, 1.0f, 5.0f},  {-3.6f, 1.2f, 1.6f, 1.6f, 3.4f},  {-1.2f, 1.2f, 1.6f, 1.0f, 1.2f},
    {1.2f, 1.2f, 1.8f, 1.8f, 0.6f},   {3.6f, 1.2f, 1.6f, 1.4f, 1.8f},   {-3.6f, 3.6f, 1.4f, 1.4f, 1.6f},
    {-1.2f, 3.6f, 1.6f, 1.6f, 2.0f},  {1.2f, 3.6f, 1.6f, 1.6f, 0.8f},   {3.6f, 3.6f, 1.6f, 1.6f, 1.2f},
};
//@@ step 10

//@@ step 12
constexpr uint32_t     kGroup      = 8u;   // both shaders' local size, 8 x 8
//@@ step 10
constexpr VkDeviceSize kPixelBytes = 32u;  // one pixel's record in the buffer: Pixel in the shaders
//@@ step 8
} // namespace

//@@ step 8 until 14
ClayCity::ClayCity() : App("ClayCity", "A city of boxes in an even sky, drawn as clay: one occlusion ray a pixel a frame") {}
//@@ step 14
ClayCity::ClayCity() : App("ClayCity", "A city of boxes in an even sky, drawn as clay: one occlusion ray a pixel a frame")
{
    AddOption("radius", "The filter's radius in pixels; 0 draws the running mean as it is", radius_);
    AddOption("plain", "The plain Gaussian filter: no guides, only the distance", plain_);
}
//@@ step 8

Result<void> ClayCity::Setup()
{
    return RunSteps("Setup", {
//@@ step 14
        {"options", [&]() -> Result<void> {
             if (radius_ < 0 || radius_ > 8)
                 return Failed(ErrorCode::InvalidArgument, "--radius must be 0 to 8, not " + std::to_string(radius_));
             return Ok();
         }},
//@@ step 8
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
        {"city", [&] { return BuildCity(); }},
//@@ step 10
        {"buffers", [&] { return MakeBuffers(); }},
//@@ step 12
        {"sets", [&] { return MakeSets(); }},
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 8
    });
}
//@@ step 9

Result<void> ClayCity::BuildCity()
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
    if (auto built = bottom(Common::MakePlane(1.f, 1u), "ground", ground_); !built)
        return built;
    if (auto built = bottom(Common::MakeCube(1.f), "box", box_); !built)
        return built;

    // Every building, one box each, custom index k; then the ground, 400 across, at y = 0, custom index 0. Stored
    // last, the ground's place in the top level, 15, is not its custom index.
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
    uint32_t k = 0u;
    for (const BuildingDesc& b : kBuildings)
        if (!add(glm::translate(one, {b.x, b.height * 0.5f, b.z}) * glm::scale(one, {b.width, b.height, b.depth}), *box_,
                 ++k))
            return Failed(ErrorCode::InvalidArgument, "MakeInstance refused building " + std::to_string(k));
    if (!add(glm::scale(one, glm::vec3{400.f}), *ground_, 0u))
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused the ground");
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                               std::span<const VkAccelerationStructureInstanceKHR>(records), "city")
                         .MoveInto(city_);
        !built)
        return built;
    LogInfo() << LogCategory() << "the city: " << std::size(kBuildings) << " buildings of one box, a top level of "
              << city_->Size() << " bytes" << End();
    return Ok();
}
//@@ step 10

Result<void> ClayCity::MakeBuffers()
{
    // Each pixel's record: its normal, its depth, its running sum and its surface. Only the GPU reads and writes it.
    if (auto made = Resources::BufferBuilder()
                        .SetSize(VkDeviceSize{TargetWidth()} * TargetHeight() * kPixelBytes)
                        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                        .SetMemory(GpuMemory::MemoryUsage::DeviceLocal)
                        .SetDebugName("pixels")
                        .Build(Device(), Allocator())
                        .MoveInto(pixels_);
        !made)
        return made;
    LogInfo() << LogCategory() << "the pixels: " << TargetWidth() << " x " << TargetHeight() << " records of "
              << kPixelBytes << " bytes" << End();
    // The picture, which filter.comp writes and the frame blits onto the target.
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}
//@@ step 12

Result<void> ClayCity::MakeSets()
{
    // One set for both shaders; each reads the bindings it declares.
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, compute)   // the city
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)               // the pixels
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)                // the picture
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteAccelerationStructure(0, city_->Handle())
        .WriteBuffer(1, pixels_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteImage(2, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .Update(Device(), set_);
    return Ok();
}

Result<void> ClayCity::MakePipelines()
{
    // One invocation a pixel, in groups of 8 x 8, the counts rounded up; the same counts for both shaders.
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    groups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {kGroup, kGroup, 1u});
    if (const auto problems = Pipelines::ValidateDispatch(groups_, {kGroup, kGroup, 1u}, limits); !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << "the picture: " << TargetWidth() << " x " << TargetHeight() << ", " << groups_.x
              << " x " << groups_.y << " groups of 8 x 8" << End();
    auto make = [&](const char* file, std::optional<Pipelines::Pipeline>& out) {
        return Pipelines::ComputePipelineBuilder()
            .SetShader(ShaderPath(file))
            .AddDescriptorSetLayout(*setLayout_)
            .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push))
            .Build(Device())
            .MoveInto(out);
    };
    if (auto made = make("Shaders/trace.comp", trace_); !made)
        return made;
    return make("Shaders/filter.comp", filter_);
}
//@@ step 8

Result<void> ClayCity::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 12 until 14

    const Push push{TargetWidth(), TargetHeight(), static_cast<uint32_t>(frame.Index())};
//@@ step 14

    const Push push{TargetWidth(), TargetHeight(), static_cast<uint32_t>(frame.Index()), radius_, plain_ ? 0u : 1u};
//@@ step 12
    const VkPipelineStageFlags2 shader = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    auto run = [&](const Pipelines::Pipeline& pipeline) {
        pipeline.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 1, &set_, 0, nullptr);
        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push), &push);
        vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    };

    // This frame's ray at every pixel, added to its sum. The frame before is over: the framework waited for it.
    run(*trace_);
    // The sums and the guides, made readable to the filter.
    Sync::RecordMemoryBarrier(cb, shader, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, shader, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);

    // The picture: the mean so far, filtered.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    run(*filter_);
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
