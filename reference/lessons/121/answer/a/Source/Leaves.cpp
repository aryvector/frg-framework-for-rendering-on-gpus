//@@ step 8
#include "Leaves.hpp"

//@@ step 10
#include <Commands/Command.hpp>
//@@ step 9
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <Core/Log.hpp>
//@@ step 8
#include <Framework/Steps.hpp>
//@@ step 13
#include <RayTracing/RtPipelineBuilder.hpp>
//@@ step 10
#include <Resources/ImageView.hpp>
//@@ step 8

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 8 until 13
// Until the rays draw: the target cleared to the sky's colour at the horizon.
constexpr VkClearColorValue kHorizon{{0.70f, 0.78f, 0.86f, 1.f}};
//@@ step 10
// ---- The leaf (given in the README): level 0, in light, 0 to 1. ----

constexpr uint32_t kSide   = 128u;   // the leaf's texture is kSide x kSide texels
constexpr uint32_t kLevels = 8u;     // 128, 64, 32, 16, 8, 4, 2, 1

struct Texel final
{
    float r, g, b, a;
};

// A leaf from its stalk at the bottom (v = 0) to its tip (v = 1): green, lighter towards the tip, a pale vein down the
// middle and seven pairs of side veins, and a fine chequer of light and dark texels. Around it, clear texels (alpha 0)
// of a pale grey: the colour a card shows where nothing cuts it away.
Texel PaintLeaf(uint32_t x, uint32_t y)
{
    const float u = (static_cast<float>(x) + 0.5f) / kSide, v = (static_cast<float>(y) + 0.5f) / kSide;
    const float across = std::abs(u - 0.5f);                       // 0 down the middle
    const float along  = (v - 0.08f) / 0.88f;                      // 0 at the leaf's base, 1 at its tip
    if (along <= 0.f || along >= 1.f)
        return across < 0.018f && v < 0.08f ? Texel{0.30f, 0.20f, 0.06f, 1.f}   // the stalk
                                            : Texel{0.80f, 0.80f, 0.80f, 0.f};  // clear
    const float halfWidth = 0.40f * std::pow(std::sin(3.14159265f * along), 0.7f) * (1.f - 0.25f * along);
    if (across >= halfWidth)
        return {0.80f, 0.80f, 0.80f, 0.f};
    const bool vein = across < 0.014f || (std::fmod((along - across * 1.1f) * 7.f + 7.f, 1.f) < 0.09f && across < halfWidth * 0.85f);
    const float shade = ((x + y) & 1u) ? 1.12f : 0.88f;           // the chequer: averaged away by the first level
    if (vein)
        return {0.42f * shade, 0.52f * shade, 0.14f * shade, 1.f};
    return {(0.08f + 0.14f * along) * shade, (0.30f + 0.12f * along) * shade, 0.04f * shade, 1.f};
}

//@@ step 9
// ---- The scene ----

constexpr float kCard = 0.5f;   // every card is the same size: the leaf's texels per unit are one number

// One leaf: where its card's centre is, its turn about the card's own normal, and its turn about the vertical.
struct LeafDesc final
{
    float x, y, z, spin, tilt;
};
constexpr LeafDesc kLeaves[] = {
    {-0.36f, -0.14f, -0.95f, 30.f, 10.f},                                         // close: the leaf is magnified
    {0.10f, 0.05f, -2.2f, -20.f, 25.f},   {0.38f, 0.22f, -2.6f, 40.f, -15.f},   {-0.05f, 0.30f, -2.9f, 170.f, 20.f},
    {0.55f, -0.18f, -2.4f, -60.f, 30.f},  {0.30f, -0.05f, -3.1f, 95.f, -30.f},  {-0.55f, 0.35f, -3.3f, -130.f, 0.f},
    {0.85f, 0.30f, -3.6f, 15.f, 35.f},    {1.10f, -0.25f, -4.0f, -35.f, -20.f}, {-0.95f, -0.40f, -3.8f, 120.f, 15.f},
    {-1.30f, 0.45f, -5.0f, 60.f, -25.f},  {1.60f, 0.70f, -6.0f, -100.f, 10.f},  {-2.0f, 0.9f, -7.5f, 10.f, 30.f},
    {2.6f, -0.9f, -5.5f, 150.f, -10.f},   {3.4f, 0.5f, -7.0f, -150.f, 20.f},    {-0.6f, -1.5f, -12.f, 0.f, 0.f},  
    {-6.3f, 4.5f, -16.f, 20.f, 0.f},      {5.8f, 5.4f, -18.f, -40.f, 0.f},      {1.4f, 4.4f, -20.f, 75.f, 0.f},
};

//@@ step 13
// ---- The pipeline's groups, in the order they are added: the binding table's records name them by these numbers. ----

constexpr uint32_t kRaygenGroup = 0u, kSkyGroup = 1u, kHitGroup = 2u;
constexpr uint32_t kGroups = 3u;
//@@ step 8
} // namespace

Leaves::Leaves() : App("Leaves", "Falling leaves: cards cut to a leaf's shape by an any-hit shader") {}

Result<void> Leaves::Setup()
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
//@@ step 10
        {"leaf", [&] { return MakeLeaf(); }},
//@@ step 13
        {"picture", [&] { return MakePicture(); }},
        {"set", [&] { return MakeSet(); }},
        {"pipeline", [&] { return MakePipeline(); }},
        {"binding table", [&] { return MakeTable(); }},
//@@ step 8
    });
}
//@@ step 9

Result<void> Leaves::BuildScene()
{
    // The card: a square of one unit, its texture coordinates 0 to 1 across it. Its two buffers are read by the build
    // and, through the set, by the hit shaders: they are members, kept for every frame.
    const Common::Mesh mesh = Common::MakePlane(1.f, 1u);
    const VkBufferUsageFlags usage = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR |
                                     VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(mesh.vertices), usage,
                                          "card vertices")
                        .MoveInto(vertices_);
        !made)
        return made;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(mesh.indices), usage, "card indices")
                        .MoveInto(indices_);
        !made)
        return made;
    auto vertexAddress = vertices_->DeviceAddress();
    if (!vertexAddress)
        return vertexAddress.GetError();
    auto indexAddress = indices_->DeviceAddress();
    if (!indexAddress)
        return indexAddress.GetError();
    RayTracing::TriangleMeshDesc desc;
    desc.vertexAddress = *vertexAddress;
    desc.vertexCount   = static_cast<uint32_t>(mesh.vertices.size());
    desc.vertexStride  = sizeof(Common::Vertex3D);
    desc.indexAddress  = *indexAddress;
    desc.indexCount    = static_cast<uint32_t>(mesh.indices.size());
    desc.opaque        = false;   // every candidate goes to the any-hit shader
    const RayTracing::BlasGeometry card = RayTracing::DescribeTriangles(desc);
    if (auto built = RayTracing::BuildBottomLevel(Device(), Allocator(), SetupPool(), Functions(), std::span(&card, 1u), "card")
                         .MoveInto(card_);
        !built)
        return built;

    // Each leaf: the card stood up to face the camera, turned about its normal, then about the vertical, then moved.
    std::vector<VkAccelerationStructureInstanceKHR> records;
    const glm::mat4 one(1.f);
    for (const LeafDesc& l : kLeaves)
    {
        const glm::mat4 place = glm::translate(one, {l.x, l.y, l.z}) *
                                glm::rotate(one, glm::radians(l.tilt), glm::vec3{0.f, 1.f, 0.f}) *
                                glm::rotate(one, glm::radians(l.spin), glm::vec3{0.f, 0.f, 1.f}) *
                                glm::rotate(one, glm::radians(90.f), glm::vec3{1.f, 0.f, 0.f}) * glm::scale(one, glm::vec3{kCard});
        RayTracing::AsInstanceDesc instance;
        std::copy_n(glm::value_ptr(place), 16, instance.transform.begin());
        instance.blas = card_->Address();
        const auto record = RayTracing::MakeInstance(instance);
        if (!record)
            return Failed(ErrorCode::InvalidArgument, "MakeInstance refused an instance");
        records.push_back(*record);
    }
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                               std::span<const VkAccelerationStructureInstanceKHR>(records), "leaves")
                         .MoveInto(scene_);
        !built)
        return built;
    LogInfo() << LogCategory() << std::size(kLeaves) << " leaves: a top level of " << scene_->Size() << " bytes" << End();
    return Ok();
}
//@@ step 10

Result<void> Leaves::MakeLeaf()
{
    // Level 0 painted; each level after it the mean of four texels of the one before (Lesson 29); every level stored
    // as 8-bit numbers, one level after another, in one staging buffer.
    std::vector<Texel> level(kSide * kSide);
    for (uint32_t y = 0u; y < kSide; ++y)
        for (uint32_t x = 0u; x < kSide; ++x)
            level[y * kSide + x] = PaintLeaf(x, y);

    Resources::ImageBuilder builder;
    builder.SetExtent(kSide, kSide)
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .SetMipLevels(kLevels)
        .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
        .SetDebugName("leaf");
    std::vector<uint32_t>          bytes;
    std::vector<VkBufferImageCopy> regions;
    auto stored = [](float value) { return static_cast<uint32_t>(std::lround(std::clamp(value, 0.f, 1.f) * 255.f)); };
    for (uint32_t k = 0u, size = kSide; k < kLevels; ++k, size /= 2u)
    {
        regions.push_back(Resources::MakeBufferImageCopy(builder.Desc(), k, 0u, 1u, bytes.size() * sizeof(uint32_t)));
        for (const Texel& t : level)
            bytes.push_back(stored(t.r) | stored(t.g) << 8u | stored(t.b) << 16u | stored(t.a) << 24u);
        if (size == 1u)
            break;
        const uint32_t half = size / 2u;
        std::vector<Texel> next(half * half);
        for (uint32_t y = 0u; y < half; ++y)
            for (uint32_t x = 0u; x < half; ++x)
            {
                const Texel& a = level[(2u * y) * size + 2u * x];
                const Texel& b = level[(2u * y) * size + 2u * x + 1u];
                const Texel& c = level[(2u * y + 1u) * size + 2u * x];
                const Texel& d = level[(2u * y + 1u) * size + 2u * x + 1u];
                next[y * half + x] = {(a.r + b.r + c.r + d.r) / 4.f, (a.g + b.g + c.g + d.g) / 4.f,
                                      (a.b + b.b + c.b + d.b) / 4.f, (a.a + b.a + c.a + d.a) / 4.f};
            }
        level = std::move(next);
    }
    auto made = builder.Build(Device(), Allocator());
    if (!made)
        return made.GetError();
    auto staging = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(bytes), VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                                         "staging");
    if (!staging)
        return staging.GetError();
    const VkImage image = made->Handle();
    if (auto copied = Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
            Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                       VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdCopyBufferToImage(cb, staging->Handle(), image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                   static_cast<uint32_t>(regions.size()), regions.data());
            Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                       VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        });
        !copied)
        return copied.GetError();
    leaf_.emplace(std::move(made).Value());
    LogInfo() << LogCategory() << "the leaf: " << kLevels << " levels from " << kSide << " x " << kSide << ", "
              << bytes.size() * sizeof(uint32_t) << " bytes" << End();

    // Linear inside a level and between two levels; clamped at the edges: repeating would blend the stalk's texels,
    // at the bottom edge, into the top edge, by the leaf's tip.
    return Resources::SamplerBuilder()
        .SetFilter(Resources::Filter::Linear)
        .SetMipmapMode(Resources::MipmapMode::Linear)
        .SetAddressMode(Resources::AddressMode::ClampToEdge)
        .SetDebugName("leaf")
        .Build(Device())
        .MoveInto(sampler_);
}
//@@ step 13

Result<void> Leaves::MakePicture()
{
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}

Result<void> Leaves::MakeSet()
{
    const VkShaderStageFlags hits = VK_SHADER_STAGE_ANY_HIT_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, hits)
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, hits)
                        .AddBinding(4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, hits)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1)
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
        .WriteImage(2, leaf_->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
        .WriteBuffer(3, vertices_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(4, indices_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Leaves::MakePipeline()
{
    // The hit group holds two stages: the closest hit first, the any hit second.
    RayTracing::RtPipelineBuilder rt;
    const uint32_t camera  = rt.AddShader(ShaderPath("Shaders/camera.rgen"));
    const uint32_t sky     = rt.AddShader(ShaderPath("Shaders/sky.rmiss"));
    const uint32_t colour  = rt.AddShader(ShaderPath("Shaders/leaf.rchit"));
    const uint32_t cut     = rt.AddShader(ShaderPath("Shaders/leaf.rahit"));
    rt.AddGeneralGroup(camera);              // group 0, kRaygenGroup
    rt.AddGeneralGroup(sky);                 // group 1, kSkyGroup: miss index 0
    rt.AddTriangleHitGroup(colour, cut);     // group 2, kHitGroup
    return rt.SetMaxRecursionDepth(1u).AddDescriptorSetLayout(setLayout_->Handle()).Build(Device()).MoveInto(pipeline_);
}

Result<void> Leaves::MakeTable()
{
    VkPhysicalDeviceRayTracingPipelinePropertiesKHR rt{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR};
    VkPhysicalDeviceProperties2 properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    properties.pNext = &rt;
    vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);
    const VkDeviceSize handleSize = rt.shaderGroupHandleSize, base = rt.shaderGroupBaseAlignment;
    const VkDeviceSize stride = RayTracing::AlignUp(handleSize, rt.shaderGroupHandleAlignment);

    // One record a region, each region on the base alignment.
    const VkDeviceSize region = RayTracing::AlignUp(stride, base);
    const VkDeviceSize missAt = region, hitAt = 2u * region, bytes = 3u * region;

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

    raygenRegion_ = {start, region, region};
    missRegion_   = {start + missAt, stride, stride};
    hitRegion_    = {start + hitAt, stride, stride};
    LogInfo() << LogCategory() << "the binding table: " << bytes << " bytes, the miss record at " << missAt
              << ", the hit record at " << hitAt << End();
    return Ok();
}
//@@ step 8

Result<void> Leaves::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 13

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

//@@ step 8 until 13
    // The target: cleared to the horizon's colour, then left as the framework expects.
//@@ step 13
    // The picture onto the target, which is then left as the framework expects.
//@@ step 8
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//@@ step 8 until 13
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kHorizon, 1u, &all);
//@@ step 13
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
