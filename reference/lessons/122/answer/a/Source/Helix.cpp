//@@ step 8
#include "Helix.hpp"

//@@ step 9
#include <Common/Maths.hpp>
#include <Core/Log.hpp>
//@@ step 8
#include <Framework/Steps.hpp>
//@@ step 12
#include <RayTracing/RtPipelineBuilder.hpp>
//@@ step 8

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 8 until 12
// Until the rays draw: the target cleared to a dark backdrop.
constexpr VkClearColorValue kBackdrop{{0.10f, 0.12f, 0.18f, 1.f}};
//@@ step 9
// One bead as the shaders read it (std430): its centre and radius, then its colour and a float of padding.
struct Bead
{
    glm::vec4 centreRadius;
    glm::vec4 colour;
};

// The helix, in its own space: 20 rungs up the y axis, 0.45 apart, each turned 30 degrees from the one below.
constexpr uint32_t kRungs      = 20u;
constexpr float    kRise       = 0.45f;
constexpr float    kTwist      = 30.f;    // degrees a rung
constexpr float    kStrand     = 1.00f;   // the backbones' distance from the axis
constexpr float    kStrandBead = 0.30f;
constexpr float    kBase       = 0.45f;   // the bases' distance from the axis
constexpr float    kBaseBead   = 0.22f;

constexpr glm::vec3 kStrandColour[2] = {{0.85f, 0.45f, 0.12f}, {0.20f, 0.42f, 0.85f}};
// The base pairs, by rung % 4: A-T, T-A, G-C, C-G.
constexpr glm::vec3 kA{0.25f, 0.70f, 0.25f}, kT{0.80f, 0.20f, 0.20f}, kG{0.85f, 0.75f, 0.15f}, kC{0.55f, 0.25f, 0.80f};
constexpr glm::vec3 kPairs[4][2] = {{kA, kT}, {kT, kA}, {kG, kC}, {kC, kG}};
//@@ step 12

// The groups, in the order they are added: the binding table's records name them by these numbers.
constexpr uint32_t kRaygenGroup = 0u, kSkyGroup = 1u, kHitGroup = 2u;
constexpr uint32_t kGroups = 3u;
//@@ step 9

std::vector<Bead> MakeBeads()
{
    std::vector<Bead> beads;
    for (uint32_t k = 0; k < kRungs; ++k)
    {
        const float     angle = glm::radians(kTwist * static_cast<float>(k));
        const float     y     = kRise * (static_cast<float>(k) - 0.5f * static_cast<float>(kRungs - 1u));
        const glm::vec3 out{std::cos(angle), 0.f, std::sin(angle)};   // from the axis towards strand 0
        const glm::vec3 axis{0.f, y, 0.f};
        beads.push_back({glm::vec4(axis + out * kStrand, kStrandBead), glm::vec4(kStrandColour[0], 0.f)});
        beads.push_back({glm::vec4(axis - out * kStrand, kStrandBead), glm::vec4(kStrandColour[1], 0.f)});
        beads.push_back({glm::vec4(axis + out * kBase, kBaseBead), glm::vec4(kPairs[k % 4u][0], 0.f)});
        beads.push_back({glm::vec4(axis - out * kBase, kBaseBead), glm::vec4(kPairs[k % 4u][1], 0.f)});
    }
    return beads;
}
//@@ step 8
} // namespace

Helix::Helix() : App("Helix", "A strand of DNA: every bead an exact sphere, found by an intersection shader") {}

Result<void> Helix::Setup()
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
//@@ step 9
        {"scene", [&] { return BuildScene(); }},
//@@ step 12
        {"picture", [&] { return MakePicture(); }},
        {"set", [&] { return MakeSet(); }},
        {"pipeline", [&] { return MakePipeline(); }},
        {"binding table", [&] { return MakeTable(); }},
//@@ step 8
    });
}
//@@ step 9

Result<void> Helix::BuildScene()
{
    // The beads, for the shaders; and a box around each, for the build: the box is all the bottom level knows.
    const std::vector<Bead> beads = MakeBeads();
    std::vector<VkAabbPositionsKHR> boxes;
    for (const Bead& bead : beads)
    {
        const glm::vec3 c = glm::vec3(bead.centreRadius);
        const float     r = bead.centreRadius.w;
        boxes.push_back({c.x - r, c.y - r, c.z - r, c.x + r, c.y + r, c.z + r});
    }
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Bead>(beads),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "beads")
                        .MoveInto(beads_);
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
                                                  "beads")
                         .MoveInto(boxes_);
        !built)
        return built;

    // One instance: the helix made smaller, laid across the picture and moved in front of the camera.
    const glm::mat4 one(1.f);
    const glm::mat4 place = glm::translate(one, {0.f, -0.1f, -6.2f}) *
                            glm::rotate(one, glm::radians(-75.f), glm::vec3{0.f, 0.f, 1.f}) * glm::scale(one, glm::vec3{0.8f});
    RayTracing::AsInstanceDesc desc;
    std::copy_n(glm::value_ptr(place), 16, desc.transform.begin());
    desc.blas = boxes_->Address();
    const auto record = RayTracing::MakeInstance(desc);
    if (!record)
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused the helix");
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(), std::span(&*record, 1u), "helix")
                         .MoveInto(scene_);
        !built)
        return built;
    LogInfo() << LogCategory() << beads.size() << " beads in " << boxes.size() << " boxes: a bottom level of "
              << boxes_->Size() << " bytes" << End();
    return Ok();
}
//@@ step 12

Result<void> Helix::MakePicture()
{
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}

Result<void> Helix::MakeSet()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                                    VK_SHADER_STAGE_INTERSECTION_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR)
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
        .WriteBuffer(2, beads_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Helix::MakePipeline()
{
    RayTracing::RtPipelineBuilder rt;
    const uint32_t camera = rt.AddShader(ShaderPath("Shaders/camera.rgen"));
    const uint32_t sky    = rt.AddShader(ShaderPath("Shaders/sky.rmiss"));
    const uint32_t sphere = rt.AddShader(ShaderPath("Shaders/bead.rint"));
    const uint32_t lit    = rt.AddShader(ShaderPath("Shaders/bead.rchit"));
    rt.AddGeneralGroup(camera);                  // group 0, kRaygenGroup
    rt.AddGeneralGroup(sky);                     // group 1, kSkyGroup
    rt.AddProceduralHitGroup(sphere, lit);       // group 2, kHitGroup: the intersection, then the closest hit
    return rt.SetMaxRecursionDepth(1u).AddDescriptorSetLayout(setLayout_->Handle()).Build(Device()).MoveInto(pipeline_);
}

Result<void> Helix::MakeTable()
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
    put(missAt, kSkyGroup);
    put(hitAt, kHitGroup);
    if (auto flushed = table_->Flush(); !flushed)
        return flushed;

    raygenRegion_ = {start, raygenSize, raygenSize};
    missRegion_   = {start + missAt, stride, stride};
    hitRegion_    = {start + hitAt, stride, stride};
    LogInfo() << LogCategory() << "the binding table: " << bytes << " bytes, the miss record at " << missAt
              << ", the hit record at " << hitAt << End();
    return Ok();
}
//@@ step 8

Result<void> Helix::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 12

    // The rays write the picture, in GENERAL; one ray for each of its pixels.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    pipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, pipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    Functions().vkCmdTraceRaysKHR(cb, &raygenRegion_, &missRegion_, &hitRegion_, &callableRegion_, TargetWidth(),
                                  TargetHeight(), 1u);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 8

//@@ step 8 until 12
    // The target: cleared to the backdrop, then left as the framework expects.
//@@ step 12
    // The picture onto the target, which is then left as the framework expects.
//@@ step 8
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//@@ step 8 until 12
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kBackdrop, 1u, &all);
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
