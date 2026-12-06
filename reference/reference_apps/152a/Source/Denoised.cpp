#include "Denoised.hpp"

#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <RayTracing/AccelerationInputs.hpp>
#include <Resources/Image.hpp>
#include <Sync/Sync.hpp>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr uint32_t kGroup  = 8u;   // the shaders' local size, 8 x 8
constexpr uint32_t kPanels = 5u;   // one frame, the average over time, filtered two ways, the history's length
static_assert(sizeof(Denoised::Camera) == 224u, "the shaders' Camera block is 224 bytes");

// The three balls, centre and radius: trace.comp has the same numbers.
constexpr glm::vec4 kBalls[3] = {{-1.1f, 0.7f, 0.2f, 0.7f}, {0.9f, 0.5f, -0.7f, 0.5f}, {0.7f, 0.35f, 1.2f, 0.35f}};

// The camera: frame f's eye on a circle of kRadius round kLookAt, kHeight up, f x step degrees round from +z.
constexpr float kRadius = 5.5f, kHeight = 2.8f;
constexpr float kFovY = 50.0f;   // degrees
constexpr float kNear = 0.1f, kFar = 100.0f;
const glm::vec3 kLookAt{0.0f, 0.5f, 0.0f};
} // namespace

Denoised::Denoised()
    : App("Denoised", "One sample a pixel a frame, averaged over time by reprojection, then filtered by its own noise")
{
    AddOption("step", "How far round the camera moves each frame, in degrees", step_);
    AddOption("seed", "Mixed into every pixel's random numbers", seed_);
}

Result<void> Denoised::Setup()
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
        {"scene", [&] { return BuildScene(); }},
        {"images", [&] { return MakeImages(); }},
        {"pipelines", [&] { return MakePipelines(); }},
    });
}

Result<void> Denoised::BuildScene()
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
    if (auto built = bottom(Common::MakePlane(40.f, 1u), "floor", floor_); !built)
        return built;
    if (auto built = bottom(Common::MakeSphere(1.f, 64u, 32u), "ball", ball_); !built)
        return built;

    // The floor, custom index 0, and the three balls, custom indices 1 to 3. The lamp is not in the scene.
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
        placed = placed && add(glm::scale(glm::translate(glm::mat4(1.f), glm::vec3(kBalls[i])), glm::vec3(kBalls[i].w)),
                               1u + i, *ball_);
    if (!placed)
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused an instance");
    return RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                     std::span<const VkAccelerationStructureInstanceKHR>(records), "scene")
        .MoveInto(scene_);
}

Result<void> Denoised::MakeImages()
{
    if (TargetWidth() != kPanels * TargetHeight())
        return Failed(ErrorCode::InvalidArgument, "the width must be five times the height: five square panels");
    const uint32_t size = TargetHeight();
    auto image = [&](uint32_t width, VkFormat format, VkImageUsageFlags usage, const std::string& name,
                     std::optional<Resources::Image>& out) {
        return Resources::ImageBuilder()
            .SetExtent(width, size)
            .SetFormat(format)
            .AddUsage(usage)
            .SetDebugName(name)
            .Build(Device(), Allocator())
            .MoveInto(out);
    };
    if (auto made = image(TargetWidth(), VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                          "picture", picture_);
        !made)
        return made;

    // Lesson 151's plan: five passes over one panel, their gaps, and the bytes of each kind of image.
    plan_ = PathTracing::PlanDenoiser({size, size}, 5u);
    const VkImageUsageFlags storage = VK_IMAGE_USAGE_STORAGE_BIT;
    for (uint32_t k = 0u; k < 2u; ++k)
    {
        const std::string part = k == 0u ? " 0" : " 1";
        if (auto made = image(size, VK_FORMAT_R16G16B16A16_SFLOAT, storage, "history" + part, history_[k]); !made)
            return made;
        if (auto made = image(size, VK_FORMAT_R32G32_SFLOAT, storage, "moments" + part, moments_[k]); !made)
            return made;
        if (auto made = image(size, VK_FORMAT_R16_UINT, storage, "length" + part, length_[k]); !made)
            return made;
        if (auto made = image(size, VK_FORMAT_R32_SFLOAT, storage, "depth" + part, depth_[k]); !made)
            return made;
        if (auto made = image(size, VK_FORMAT_R16G16_SNORM, storage, "normal" + part, normal_[k]); !made)
            return made;
    }
    if (auto made = image(size, VK_FORMAT_R16G16B16A16_SFLOAT, storage, "plain ping", plainPing_); !made)
        return made;
    if (auto made = image(size, VK_FORMAT_R16G16B16A16_SFLOAT, storage, "plain pong", plainPong_); !made)
        return made;
    if (auto made = image(size, VK_FORMAT_R16G16B16A16_SFLOAT, storage, "ping", ping_); !made)
        return made;
    if (auto made = image(size, VK_FORMAT_R16G16B16A16_SFLOAT, storage, "pong", pong_); !made)
        return made;
    LogInfo() << LogCategory() << plan_.iterations << " passes, gaps " << plan_.stepWidths[0] << " to "
              << plan_.stepWidths[plan_.iterations - 1u] << "; " << plan_.totalBytes << " bytes as planned" << End();

    const Camera first{};
    return Resources::HostBuffer(Device(), Allocator(), std::span(&first, 1), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, "camera")
        .MoveInto(camera_);
}

Result<void> Denoised::MakePipelines()
{
    // One set layout for the three passes: the camera, the scene, the picture, this frame's five images, last
    // frame's five, and two ping-pong pairs: Lesson 151's filter, by depth and normal alone, and the one guided by the
    // noise too.
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    Descriptors::DescriptorSetLayoutBuilder layout;
    layout.AddBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, compute)
        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, compute);
    for (uint32_t binding = 2u; binding <= 16u; ++binding)
        layout.AddBinding(binding, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute);
    if (auto made = layout.Build(Device()).MoveInto(setLayout_); !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(2)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 15)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    // Set k is for the frames that write part k: this frame's images are part k, last frame's the other part.
    for (uint32_t k = 0u; k < 2u; ++k)
    {
        if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_[k]); !made)
            return made;
        const uint32_t last = 1u - k;
        Descriptors::DescriptorWriter writer;
        writer.WriteBuffer(0, camera_->Handle(), 0u, sizeof(Camera), VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)
            .WriteAccelerationStructure(1, scene_->Handle());
        uint32_t binding = 2u;
        for (const std::optional<Resources::Image>* image :
             {&picture_, &history_[k], &moments_[k], &length_[k], &depth_[k], &normal_[k], &history_[last],
              &moments_[last], &length_[last], &depth_[last], &normal_[last], &plainPing_, &plainPong_, &ping_, &pong_})
            writer.WriteImage(binding++, (*image)->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL,
                              VK_DESCRIPTOR_TYPE_STORAGE_IMAGE);
        writer.Update(Device(), set_[k]);
    }

    // One invocation a pixel of one panel.
    const Pipelines::DispatchSize local{kGroup, kGroup, 1u};
    groups_ = Pipelines::DispatchFor({TargetHeight(), TargetHeight(), 1u}, local);
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    if (const auto problems = Pipelines::ValidateDispatch(groups_, local, limits); !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());

    const auto build = [&](const char* shader, uint32_t pushBytes, std::optional<Pipelines::Pipeline>& out) {
        Pipelines::ComputePipelineBuilder builder;
        builder.SetShader(ShaderPath(shader)).AddDescriptorSetLayout(*setLayout_);
        if (pushBytes > 0u)
            builder.AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, pushBytes);
        return builder.Build(Device()).MoveInto(out);
    };
    return build("Shaders/trace.comp", 0u, trace_) && build("Shaders/filter.comp", sizeof(FilterPass), filter_) &&
           build("Shaders/show.comp", 0u, show_);
}

Result<void> Denoised::ExecuteIteration(Frame& frame)
{
    // This frame's camera, and last frame's, which the reprojection follows back.
    const float     angle = glm::radians(static_cast<float>(frame.Index()) * step_);
    const glm::vec3 eye   = kLookAt + glm::vec3(kRadius * std::sin(angle), kHeight - kLookAt.y, kRadius * std::cos(angle));
    const glm::mat4 viewProjection =
        Common::Perspective(glm::radians(kFovY), 1.0f, kNear, kFar) * Common::LookAt(eye, kLookAt);
    Camera camera{};
    camera.viewProjection         = viewProjection;
    camera.inverseViewProjection  = glm::inverse(viewProjection);
    camera.previousViewProjection = frame.Index() == 0u ? viewProjection : previousViewProjection_;
    camera.eye                    = glm::vec4(eye, 1.0f);
    camera.frame                  = static_cast<uint32_t>(frame.Index());
    camera.seed                   = seed_;
    camera.hasHistory             = frame.Index() == 0u ? 0u : 1u;
    if (auto written = camera_->Write(std::as_bytes(std::span(&camera, 1))); !written)
        return written;
    if (auto flushed = camera_->Flush(); !flushed)
        return flushed;

    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

    // The denoiser's images go to GENERAL once, on the first frame, and stay there: a history must keep what it holds.
    if (frame.Index() == 0u)
        for (const std::optional<Resources::Image>* image :
             {&history_[0], &history_[1], &moments_[0], &moments_[1], &length_[0], &length_[1], &depth_[0], &depth_[1],
              &normal_[0], &normal_[1], &plainPing_, &plainPong_, &ping_, &pong_})
            Resources::TransitionImage(cb, (*image)->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                       VK_IMAGE_LAYOUT_GENERAL);
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);

    // Every pass reads what the one before wrote: last frame's passes, then this frame's, one after another.
    const auto between = [&] {
        Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    };
    between();
    const VkDescriptorSet set = set_[frame.Index() % 2u];
    const auto run = [&](const Pipelines::Pipeline& pipeline) {
        pipeline.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 1, &set, 0, nullptr);
    };

    // The path trace and the history: one sample a pixel, averaged with what the same surface held last frame.
    run(*trace_);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    between();

    // The filter, twice: five a-trous passes guided by depth and normal alone (Lesson 151's), then five guided by the
    // noise too, each ping to pong, pong to ping, ..., the gaps from the plan.
    run(*filter_);
    for (const uint32_t byNoise : {0u, 1u})
        for (uint32_t i = 0u; i < plan_.iterations; ++i)
        {
            const FilterPass pass{i, plan_.stepWidths[i], byNoise};
            vkCmdPushConstants(cb, filter_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(pass), &pass);
            vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
            between();
        }

    // The panels the trace did not write, then the picture onto the target.
    run(*show_);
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
    vkEndCommandBuffer(cb);
    previousViewProjection_ = viewProjection;   // next frame's "last frame"
    return frame.Submit(cb);
}

} // namespace Apps
