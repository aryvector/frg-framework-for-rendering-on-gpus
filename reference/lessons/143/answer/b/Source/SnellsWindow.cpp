//@@ step 14
#include "SnellsWindow.hpp"

//@@ step 15
#include <Common/Maths.hpp>
//@@ step 14
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 16
#include <RayTracing/RtPipelineBuilder.hpp>
//@@ step 14
#include <Resources/Image.hpp>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{
//@@ step 15

namespace
{
// One ball as the shaders read it (std430): its centre and radius, then its colour and a float of padding.
struct Ball
{
    glm::vec4 centreRadius;
    glm::vec4 colour;
};

// The pool: the water fills this box; its top, y = 0, is the surface. Primitive 0 of the bottom level.
constexpr glm::vec3 kPoolMin{-4.f, -3.f, -4.f}, kPoolMax{4.f, 0.f, 4.f};

// The balls, primitives 1 to 4: three on the floor, one floating under the surface.
constexpr std::array<Ball, 4> kBalls{{
    {{-1.3f, -2.45f, -0.9f, 0.55f}, {0.85f, 0.18f, 0.12f, 0.f}},
    {{1.0f, -2.6f, -1.8f, 0.40f}, {0.92f, 0.78f, 0.15f, 0.f}},
    {{0.2f, -2.5f, -0.3f, 0.50f}, {0.90f, 0.90f, 0.88f, 0.f}},
    {{1.5f, -0.9f, -0.6f, 0.45f}, {0.95f, 0.45f, 0.10f, 0.f}},
}};
//@@ step 16

// The groups, in the order they are added: the binding table's records name them by these numbers.
constexpr uint32_t kRaygenGroup = 0u, kMissGroup = 1u, kHitGroup = 2u;
constexpr uint32_t kGroups = 3u;
static_assert(sizeof(SnellsWindow::Push) == 8u, "the shader's push block is 8 bytes");
//@@ step 15
} // namespace

//@@ step 14
SnellsWindow::SnellsWindow() : App("SnellsWindow", "Snell's window: the sky from the bottom of a pool, and the mirror around it")
{
    AddOption("samples", "Paths a pixel", samples_);
    AddOption("seed", "Mixed into every pixel's random numbers", seed_);
}

Result<void> SnellsWindow::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations()
                 .RequireExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)
                 .RequireExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)
                 .RequireExtension(VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME)
                 .Require(&VkPhysicalDeviceAccelerationStructureFeaturesKHR::accelerationStructure)
                 .Require(&VkPhysicalDeviceRayTracingPipelineFeaturesKHR::rayTracingPipeline)
                 .Require(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress);
             return CreateDevice(std::move(features));
         }},
//@@ step 15
        {"scene", [&] { return BuildScene(); }},
//@@ step 16
        {"picture", [&] { return MakePicture(); }},
        {"set", [&] { return MakeSet(); }},
        {"pipeline", [&] { return MakePipeline(); }},
        {"binding table", [&] { return MakeTable(); }},
//@@ step 14
    });
}

//@@ step 15
Result<void> SnellsWindow::BuildScene()
{
    // The balls, for the shaders; and the boxes, for the build: the pool's own box first, then one round each ball.
    std::vector<VkAabbPositionsKHR> boxes{{kPoolMin.x, kPoolMin.y, kPoolMin.z, kPoolMax.x, kPoolMax.y, kPoolMax.z}};
    for (const Ball& ball : kBalls)
    {
        const glm::vec3 c = glm::vec3(ball.centreRadius);
        const float     r = ball.centreRadius.w;
        boxes.push_back({c.x - r, c.y - r, c.z - r, c.x + r, c.y + r, c.z + r});
    }
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Ball>(kBalls),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "balls")
                        .MoveInto(balls_);
        !made)
        return made;
    std::optional<Resources::Buffer> boxBuffer;   // read by the build only: it may go once the build is done
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const VkAabbPositionsKHR>(boxes),
                                          VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR |
                                              VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
                                          "boxes")
                        .MoveInto(boxBuffer);
        !made)
        return made;
    auto boxAddress = boxBuffer->DeviceAddress();
    if (!boxAddress)
        return boxAddress.GetError();

    RayTracing::BlasGeometry geometry;
    geometry.geometry.sType        = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
    geometry.geometry.geometryType = VK_GEOMETRY_TYPE_AABBS_KHR;
    geometry.geometry.flags        = VK_GEOMETRY_OPAQUE_BIT_KHR;
    geometry.geometry.geometry.aabbs.sType              = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_AABBS_DATA_KHR;
    geometry.geometry.geometry.aabbs.data.deviceAddress = *boxAddress;
    geometry.geometry.geometry.aabbs.stride             = sizeof(VkAabbPositionsKHR);
    geometry.range.primitiveCount = static_cast<uint32_t>(boxes.size());
    if (auto built = RayTracing::BuildBottomLevel(Device(), Allocator(), SetupPool(), Functions(), std::span(&geometry, 1u),
                                                  "boxes")
                         .MoveInto(boxes_);
        !built)
        return built;

    // One instance, as the shapes are: the pool and the balls are given where they are.
    RayTracing::AsInstanceDesc desc;
    const glm::mat4 one(1.f);
    std::copy_n(glm::value_ptr(one), 16, desc.transform.begin());
    desc.blas = boxes_->Address();
    const auto record = RayTracing::MakeInstance(desc);
    if (!record)
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused the pool");
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(), std::span(&*record, 1u), "pool")
                         .MoveInto(scene_);
        !built)
        return built;
    LogInfo() << LogCategory() << "the pool and " << kBalls.size() << " balls in " << boxes.size()
              << " boxes: a bottom level of " << boxes_->Size() << " bytes" << End();
    return Ok();
}

//@@ step 16
Result<void> SnellsWindow::MakePicture()
{
    if (samples_ == 0u)
        return Failed(ErrorCode::InvalidArgument, "--samples must be at least 1");
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}

Result<void> SnellsWindow::MakeSet()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                                    VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_INTERSECTION_BIT_KHR)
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
        .WriteBuffer(2, balls_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> SnellsWindow::MakePipeline()
{
    RayTracing::RtPipelineBuilder rt;
    const uint32_t paths   = rt.AddShader(ShaderPath("Shaders/paths.rgen"));
    const uint32_t nothing = rt.AddShader(ShaderPath("Shaders/nothing.rmiss"));
    const uint32_t shapes  = rt.AddShader(ShaderPath("Shaders/shapes.rint"));
    const uint32_t found   = rt.AddShader(ShaderPath("Shaders/shapes.rchit"));
    rt.AddGeneralGroup(paths);                     // group 0, kRaygenGroup
    rt.AddGeneralGroup(nothing);                   // group 1, kMissGroup
    rt.AddProceduralHitGroup(shapes, found);       // group 2, kHitGroup: the intersection, then the closest hit
    return rt.SetMaxRecursionDepth(1u)
        .AddDescriptorSetLayout(setLayout_->Handle())
        .AddPushConstantRange(VK_SHADER_STAGE_RAYGEN_BIT_KHR, 0u, sizeof(Push))
        .Build(Device())
        .MoveInto(pipeline_);
}

Result<void> SnellsWindow::MakeTable()
{
    VkPhysicalDeviceRayTracingPipelinePropertiesKHR rt{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR};
    VkPhysicalDeviceProperties2 properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    properties.pNext = &rt;
    vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);
    const VkDeviceSize handleSize = rt.shaderGroupHandleSize, base = rt.shaderGroupBaseAlignment;
    const VkDeviceSize stride = RayTracing::AlignUp(handleSize, rt.shaderGroupHandleAlignment);

    // Three regions of one record each, every region on the base alignment.
    const VkDeviceSize raygenSize = RayTracing::AlignUp(stride, base);
    const VkDeviceSize missAt     = raygenSize;
    const VkDeviceSize hitAt      = RayTracing::AlignUp(missAt + stride, base);
    const VkDeviceSize bytes      = hitAt + stride;

    std::vector<std::byte> handles(kGroups * handleSize);
    Result<void> called = Core::Call("vkGetRayTracingShaderGroupHandlesKHR", [&] {
        return Functions().vkGetRayTracingShaderGroupHandlesKHR(Device().Handle(), pipeline_->Handle(), 0u, kGroups,
                                                                handles.size(), handles.data());
    });
    if (!called)
        return called;
    if (auto made = Resources::BufferBuilder()
                        .SetSize(bytes + base)
                        .AddUsage(VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                        .SetMemory(GpuMemory::MemoryUsage::HostVisible)
                        .SetDebugName("binding table")
                        .Build(Device(), Allocator())
                        .MoveInto(table_);
        !made)
        return made;
    auto address = table_->DeviceAddress();
    if (!address)
        return address.GetError();
    const VkDeviceAddress start = RayTracing::AlignUp(*address, base);
    std::byte* table = static_cast<std::byte*>(table_->MappedData()) + (start - *address);
    auto put = [&](VkDeviceSize offset, uint32_t group) {
        std::memcpy(table + offset, handles.data() + group * handleSize, handleSize);
    };
    put(0u, kRaygenGroup);
    put(missAt, kMissGroup);
    put(hitAt, kHitGroup);
    if (auto flushed = table_->Flush(); !flushed)
        return flushed;

    raygenRegion_ = {start, raygenSize, raygenSize};
    missRegion_   = {start + missAt, stride, stride};
    hitRegion_    = {start + hitAt, stride, stride};
    return Ok();
}

//@@ step 14
Result<void> SnellsWindow::ExecuteIteration(Frame& frame)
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
//@@ step 16
    // The paths write the picture, in GENERAL; one ray generation for each of its pixels.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    pipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, pipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    const Push push{samples_, seed_};
    vkCmdPushConstants(cb, pipeline_->Layout(), VK_SHADER_STAGE_RAYGEN_BIT_KHR, 0u, sizeof(Push), &push);
    Functions().vkCmdTraceRaysKHR(cb, &raygenRegion_, &missRegion_, &hitRegion_, &callableRegion_, TargetWidth(),
                                  TargetHeight(), 1u);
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
//@@ step 14

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
