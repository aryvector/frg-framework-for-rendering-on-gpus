//@@ step 8
#include "Courtyard.hpp"

//@@ step 9
#include <Common/Maths.hpp>
#include <Common/Vertices.hpp>
//@@ step 8
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 10
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 9
#include <RayTracing/AccelerationInputs.hpp>
//@@ step 8
#include <Resources/Image.hpp>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;
//@@ step 10
using FRG::FrameGraph::Usage;
//@@ step 8

namespace Apps
{

namespace
{
//@@ step 10
constexpr uint32_t kGroup = 8u;      // every compute shader's local size, 8 x 8
//@@ step 8
constexpr uint32_t kStrip = 128u;    // rows under the view: the times and the barriers
//@@ step 14
constexpr uint32_t kPasses = 5u;     // timed: the G-buffer, the shadows, the bounce, the filter, the compose
constexpr uint32_t kFrameRegion = kPasses;   // the timer's region round the whole frame
//@@ step 9
static_assert(sizeof(Courtyard::Scene) == 112u, "the shaders' Scene block is 112 bytes");
//@@ step 14
static_assert(sizeof(Courtyard::Strip) == 48u, "compose.comp's Strip block is 48 bytes");
//@@ step 9

constexpr VkFormat kDepthFormat = VK_FORMAT_D32_SFLOAT;

// The courtyard (given in the README): every surface is a patch, a corner and two edges cut into quads across and
// down; its normal is the cross product of the edges. The surface numbers: 0 the floor, 1 the red wall, 2 the white
// wall, 3 the tall box, 4 the blue box.
struct Patch final
{
    glm::vec3 corner, across, down;
    uint32_t  quadsAcross, quadsDown, surface;
};

std::vector<Patch> CourtyardPatches()
{
    std::vector<Patch> patches;
    // The floor: 24 m by 24 m, 6 x 6 patches of 4 m, each 4 x 4 quads of 1 m.
    for (int row = 0; row < 6; ++row)
        for (int column = 0; column < 6; ++column)
            patches.push_back({{-12.f + 4.f * column, 0.f, -12.f + 4.f * row}, {0.f, 0.f, 4.f}, {4.f, 0.f, 0.f}, 4u, 4u, 0u});
    patches.push_back({{-3.f, 0.f, 3.f}, {0.f, 0.f, -6.f}, {0.f, 3.f, 0.f}, 4u, 2u, 1u});    // the red wall, facing +x
    patches.push_back({{-3.f, 0.f, -3.f}, {6.f, 0.f, 0.f}, {0.f, 3.f, 0.f}, 4u, 2u, 2u});    // the white wall, facing +z
    // A box from (x0, 0, z0) to (x1, h, z1): four sides and its top.
    const auto box = [&](float x0, float z0, float x1, float z1, float h, uint32_t surface) {
        const float w = x1 - x0, d = z1 - z0;
        patches.push_back({{x1, 0.f, z1}, {0.f, 0.f, -d}, {0.f, h, 0.f}, 1u, 2u, surface});   // +x
        patches.push_back({{x0, 0.f, z0}, {0.f, 0.f, d}, {0.f, h, 0.f}, 1u, 2u, surface});    // -x
        patches.push_back({{x0, 0.f, z1}, {w, 0.f, 0.f}, {0.f, h, 0.f}, 1u, 2u, surface});    // +z
        patches.push_back({{x1, 0.f, z0}, {-w, 0.f, 0.f}, {0.f, h, 0.f}, 1u, 2u, surface});   // -z
        patches.push_back({{x0, h, z1}, {w, 0.f, 0.f}, {0.f, 0.f, -d}, 1u, 1u, surface});     // the top, +y
    };
    box(0.3f, -1.5f, 1.5f, -0.3f, 2.0f, 3u);
    box(-1.7f, 0.3f, -0.7f, 1.3f, 0.8f, 4u);
    return patches;
}

// The camera and the sun.
const glm::vec3 kEye{5.0f, 3.6f, 6.5f};
const glm::vec3 kLookAt{-0.6f, 0.7f, -0.6f};
constexpr float kFovY = 50.0f;   // degrees
const glm::vec3 kToSun = glm::normalize(glm::vec3{0.7f, 0.55f, -0.25f});

// The images the passes share: format, and whether it is a colour attachment as well as a storage image.
struct SlotInfo final
{
    const char*       name;
    VkFormat          format;
    VkImageUsageFlags usage;
};
constexpr VkImageUsageFlags kStorage = VK_IMAGE_USAGE_STORAGE_BIT;
constexpr VkImageUsageFlags kColour  = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_STORAGE_BIT;
constexpr SlotInfo kSlotInfo[Courtyard::kSlots] = {
    {"albedo", VK_FORMAT_R8G8B8A8_UNORM, kColour},
    {"position", VK_FORMAT_R32G32B32A32_SFLOAT, kColour},
    {"normal", VK_FORMAT_R16G16B16A16_SFLOAT, kColour},
    {"depth", kDepthFormat, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT},
    {"direct", VK_FORMAT_R16G16B16A16_SFLOAT, kStorage},
    {"bounce", VK_FORMAT_R16G16B16A16_SFLOAT, kStorage},
    {"ping", VK_FORMAT_R16G16B16A16_SFLOAT, kStorage},
    {"pong", VK_FORMAT_R16G16B16A16_SFLOAT, kStorage},
    {"picture", VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT},
};
//@@ step 13

// The pairs set 1 is written with, source and destination: the filter's first pass, then its turns.
constexpr Courtyard::Slot kPair[3][2] = {{Courtyard::Bounce, Courtyard::Ping}, {Courtyard::Ping, Courtyard::Pong},
                                         {Courtyard::Pong, Courtyard::Ping}};
// Which pair a filter pass reads and writes: 0 for the first, then 1, 2, 1, 2 ...
uint32_t PairFor(uint32_t iteration) { return iteration == 0u ? 0u : 2u - iteration % 2u; }
//@@ step 14

const char* const kPassName[kPasses] = {"G-buffer", "shadows", "bounce", "filter", "compose"};
//@@ step 8
} // namespace

Courtyard::Courtyard()
    : App("Courtyard", "A courtyard in five passes: G-buffer, ray-queried shadows, one bounce, a filter, the compose")
{
    AddOption("samples", "Bounce rays a pixel", samples_);
    AddOption("passes", "A-trous passes of the filter, 0 to 5", passes_);
}

Result<void> Courtyard::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             const uint32_t width = Standard().width, height = Standard().height;
             if (width % 2u != 0u || height != width / 2u + kStrip || width < 256u)
                 return Result<void>(Failed(ErrorCode::InvalidArgument,
                                            "the target must be twice the view across and the view plus 128 down"));
             if (samples_ == 0u || passes_ > 5u)
                 return Result<void>(Failed(ErrorCode::InvalidArgument, "--samples at least 1, --passes 0 to 5"));
             view_ = width / 2u;
             Devices::DeviceFeatureSet features;
             features.GraphicsOperations()
                 .ComputeOperations()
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
        {"images", [&] { return MakeImages(); }},
        {"sets", [&] { return MakeSets(); }},
//@@ step 10
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 14
        {"timer", [&] { return MakeTimer(); }},
//@@ step 8
    });
}
//@@ step 9

Result<void> Courtyard::BuildScene()
{
    // Every patch cut into quads, each quad two triangles; one record a triangle: its normal and its surface.
    std::vector<Common::Vertex3D> vertices;
    std::vector<uint32_t>         indices;
    std::vector<glm::vec4>        triangles;
    const std::vector<Patch>      patches = CourtyardPatches();
    for (const Patch& p : patches)
    {
        const glm::vec3 normal = glm::normalize(glm::cross(p.across, p.down));
        const uint32_t  first  = static_cast<uint32_t>(vertices.size());
        for (uint32_t j = 0u; j <= p.quadsDown; ++j)
            for (uint32_t i = 0u; i <= p.quadsAcross; ++i)
            {
                Common::Vertex3D v;
                v.position = p.corner + p.across * (static_cast<float>(i) / p.quadsAcross) +
                             p.down * (static_cast<float>(j) / p.quadsDown);
                v.normal   = normal;
                v.uv       = {static_cast<float>(p.surface), 0.f};
                vertices.push_back(v);
            }
        const uint32_t row = p.quadsAcross + 1u;
        for (uint32_t j = 0u; j < p.quadsDown; ++j)
            for (uint32_t i = 0u; i < p.quadsAcross; ++i)
            {
                const uint32_t a = first + j * row + i, b = a + 1u, c = b + row, d = a + row;
                indices.insert(indices.end(), {a, b, c, a, c, d});
                triangles.push_back(glm::vec4(normal, static_cast<float>(p.surface)));
                triangles.push_back(glm::vec4(normal, static_cast<float>(p.surface)));
            }
    }
    indexCount_ = static_cast<uint32_t>(indices.size());

    const VkBufferUsageFlags input =
        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(vertices),
                                          input | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "vertices")
                        .MoveInto(vertices_);
        !made)
        return made;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(indices),
                                          input | VK_BUFFER_USAGE_INDEX_BUFFER_BIT, "indices")
                        .MoveInto(indices_);
        !made)
        return made;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const glm::vec4>(triangles),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "triangles")
                        .MoveInto(triangles_);
        !made)
        return made;

    // One bottom level of every triangle, one instance of it.
    auto vertexAddress = vertices_->DeviceAddress();
    if (!vertexAddress)
        return vertexAddress.GetError();
    auto indexAddress = indices_->DeviceAddress();
    if (!indexAddress)
        return indexAddress.GetError();
    RayTracing::TriangleMeshDesc desc;
    desc.vertexAddress = *vertexAddress;
    desc.vertexCount   = static_cast<uint32_t>(vertices.size());
    desc.vertexStride  = sizeof(Common::Vertex3D);
    desc.indexAddress  = *indexAddress;
    desc.indexCount    = indexCount_;
    if (const auto problems = RayTracing::ValidateTriangles(desc); !problems.empty())
        return Failed(ErrorCode::InvalidArgument, "the courtyard: " + problems.front());
    const RayTracing::BlasGeometry geometry = RayTracing::DescribeTriangles(desc);
    if (auto built = RayTracing::BuildBottomLevel(Device(), Allocator(), SetupPool(), Functions(),
                                                  std::span(&geometry, 1u), "patches")
                         .MoveInto(patches_);
        !built)
        return built;
    RayTracing::AsInstanceDesc instance;
    const glm::mat4 identity(1.f);
    std::copy_n(glm::value_ptr(identity), 16, instance.transform.begin());
    instance.blas = patches_->Address();
    const auto record = RayTracing::MakeInstance(instance);
    if (!record)
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused the courtyard");
    LogInfo() << LogCategory() << "the courtyard: " << patches.size() << " patches, " << vertices.size() << " vertices, "
              << indexCount_ / 3u << " triangles" << End();
    return RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                     std::span<const VkAccelerationStructureInstanceKHR>(&*record, 1u), "scene")
        .MoveInto(scene_);
}

Result<void> Courtyard::MakeImages()
{
    for (uint32_t s = 0u; s < kSlots; ++s)
    {
        const bool picture = s == Picture;
        if (auto made = Resources::ImageBuilder()
                            .SetExtent(picture ? TargetWidth() : view_, picture ? TargetHeight() : view_)
                            .SetFormat(kSlotInfo[s].format)
                            .AddUsage(kSlotInfo[s].usage)
                            .SetDebugName(kSlotInfo[s].name)
                            .Build(Device(), Allocator())
                            .MoveInto(images_[s]);
            !made)
            return made;
    }
    const Scene first{};
    return Resources::HostBuffer(Device(), Allocator(), std::span(&first, 1), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, "scene")
        .MoveInto(block_);
}

Result<void> Courtyard::MakeSets()
{
//@@ step 9 until 13
    // Set 0, for every pass: the scene's block, the structure, the triangles' records, then the images every pass
    // sees under one name.
//@@ step 13
    // Set 0, for every pass: the scene's block, the structure, the triangles' records, then the images every pass
    // sees under one name. Set 1, for the filter and the compose: a source and a destination, so that each filter
    // pass reads one image and writes another; three sets of it, one for each pair the passes take turns with.
//@@ step 9
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    const std::array<Slot, 6> shared{Albedo, Position, Normal, Direct, Bounce, Picture};   // bindings 3 to 8
    Descriptors::DescriptorSetLayoutBuilder layout;
    layout.AddBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, compute | VK_SHADER_STAGE_VERTEX_BIT)
        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, compute)
        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute);
    for (uint32_t k = 0u; k < shared.size(); ++k)
        layout.AddBinding(3u + k, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute);
    if (auto made = layout.Build(Device()).MoveInto(setLayout_); !made)
        return made;
//@@ step 13
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
                        .Build(Device())
                        .MoveInto(pairLayout_);
        !made)
        return made;
//@@ step 9
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(4)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, static_cast<uint32_t>(shared.size()))
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter writer;
    writer.WriteBuffer(0, block_->Handle(), 0u, sizeof(Scene), VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)
        .WriteAccelerationStructure(1, scene_->Handle())
        .WriteBuffer(2, triangles_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
    for (uint32_t k = 0u; k < shared.size(); ++k)
        writer.WriteImage(3u + k, images_[shared[k]]->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL,
                          VK_DESCRIPTOR_TYPE_STORAGE_IMAGE);
    writer.Update(Device(), set_);
//@@ step 13
    for (uint32_t k = 0u; k < 3u; ++k)
    {
        if (auto made = sets_->Allocate(*pairLayout_).MoveInto(pairs_[k]); !made)
            return made;
        Descriptors::DescriptorWriter()
            .WriteImage(0, images_[kPair[k][0]]->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL,
                        VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .WriteImage(1, images_[kPair[k][1]]->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL,
                        VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .Update(Device(), pairs_[k]);
    }
//@@ step 9
    return Ok();
}
//@@ step 10

Result<void> Courtyard::MakePipelines()
{
    // The groups: one invocation a pixel of the view, and one a pixel of the picture.
    const Pipelines::DispatchSize local{kGroup, kGroup, 1u};
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    viewGroups_    = Pipelines::DispatchFor({view_, view_, 1u}, local);
    pictureGroups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, local);
    for (const Pipelines::DispatchSize& groups : {viewGroups_, pictureGroups_})
        if (const auto problems = Pipelines::ValidateDispatch(groups, local, limits); !problems.empty())
            return Failed(ErrorCode::NotSupported, problems.front());

    // The G-buffer: the patches' triangles, three colour attachments and a depth attachment.
    if (auto made = Pipelines::GraphicsPipelineBuilder()
                        .AddShader(ShaderPath("Shaders/gbuffer.vert"))
                        .AddShader(ShaderPath("Shaders/gbuffer.frag"))
                        .AddVertexBinding(0u, sizeof(Common::Vertex3D))
                        .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, position))
                        .AddVertexAttribute(1u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, normal))
                        .AddVertexAttribute(2u, 0u, VK_FORMAT_R32G32_SFLOAT, offsetof(Common::Vertex3D, uv))
                        .AddColorAttachment(kSlotInfo[Albedo].format)
                        .AddColorAttachment(kSlotInfo[Position].format)
                        .AddColorAttachment(kSlotInfo[Normal].format)
                        .SetDepthFormat(kDepthFormat)
                        .SetDepthTest(true, VK_COMPARE_OP_LESS)
                        .SetDepthWrite(true)
                        .SetCullMode(Pipelines::CullMode::None)
                        .AddDescriptorSetLayout(*setLayout_)
                        .SetDebugName("G-buffer")
                        .Build(Device())
                        .MoveInto(gbuffer_);
        !made)
        return made;
    const auto build = [&](const char* shader, uint32_t pushBytes, std::optional<Pipelines::Pipeline>& out) {
        Pipelines::ComputePipelineBuilder builder;
//@@ step 10 until 13
        builder.SetShader(ShaderPath(shader)).AddDescriptorSetLayout(*setLayout_);
//@@ step 13
        builder.SetShader(ShaderPath(shader)).AddDescriptorSetLayout(*setLayout_).AddDescriptorSetLayout(*pairLayout_);
//@@ step 10
        if (pushBytes > 0u)
            builder.AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, pushBytes);
        return builder.Build(Device()).MoveInto(out);
    };
//@@ step 10 until 11
    return build("Shaders/compose.comp", 0u, compose_);
//@@ step 11 until 12
    return build("Shaders/direct.comp", 0u, direct_) && build("Shaders/compose.comp", 0u, compose_);
//@@ step 12 until 13
    return build("Shaders/direct.comp", 0u, direct_) && build("Shaders/bounce.comp", 0u, bounce_) &&
           build("Shaders/compose.comp", 0u, compose_);
//@@ step 13 until 14
    return build("Shaders/direct.comp", 0u, direct_) && build("Shaders/bounce.comp", 0u, bounce_) &&
           build("Shaders/filter.comp", sizeof(FilterPass), filter_) && build("Shaders/compose.comp", 0u, compose_);
//@@ step 14
    return build("Shaders/direct.comp", 0u, direct_) && build("Shaders/bounce.comp", 0u, bounce_) &&
           build("Shaders/filter.comp", sizeof(FilterPass), filter_) &&
           build("Shaders/compose.comp", sizeof(Strip), compose_);
//@@ step 10
}
//@@ step 14

Result<void> Courtyard::MakeTimer()
{
    // Lesson 80's timer on the queue the frames run on: one region a pass, and one round the whole frame.
    auto props = Profiling::QueryTimestampProperties(Device().PhysicalHandle(), Device().GraphicsQueue().FamilyIndex());
    if (!props)
        return props.GetError();
    LogInfo() << LogCategory() << "the timer: " << props->period << " ns a tick, " << props->validBits << " valid bits"
              << End();
    return Profiling::GpuTimer::Create(Device(), kPasses + 1u, *props).MoveInto(timer_);
}

// The frame before's times: the framework waited on its fence, so its work has run, and this frame has not yet reset
// the queries.
Result<void> Courtyard::ReadTimes()
{
    auto times = timer_->Read();
    if (!times)
        return times.GetError();
    const std::optional<double>& whole = (*times)[kFrameRegion];
    std::string line = "the frame before:";
    for (uint32_t p = 0u; p < kPasses; ++p)
    {
        const std::optional<double>& took = (*times)[p];
        const bool timed = took && whole && Profiling::ValidateTimings({{kPassName[p], *took}}, *whole).empty();
        strip_.kind[p]  = timed ? 1u : 2u;
        strip_.share[p] = timed ? static_cast<float>(*took / *whole) : 1.f;
        line += std::string(" ") + kPassName[p] + " " +
                (timed ? std::to_string(*took / 1e6) + " ms" : std::string("no time")) + (p + 1u < kPasses ? "," : "");
    }
    LogInfo() << LogCategory() << line << End();
    return Ok();
}
//@@ step 10

// The render graph's part: every image a pass uses, the barrier from its last use in this frame to this one. The
// first use in a frame comes from UNDEFINED: nothing an image held in the frame before is kept.
void Courtyard::Pass(VkCommandBuffer cb, std::initializer_list<Use> uses)
{
    std::vector<VkImageMemoryBarrier2> barriers;
    for (const Use& use : uses)
    {
        const FrameGraph::StageAccess after = FrameGraph::StageAccessFor(use.usage);
        FrameGraph::Barrier           b{VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, after.stage, after.access,
                                        VK_IMAGE_LAYOUT_UNDEFINED, after.layout};
        if (last_[use.slot])
        {
            const std::optional<FrameGraph::Barrier> needed = FrameGraph::BarrierFor(*last_[use.slot], use.usage);
            last_[use.slot] = use.usage;
            if (!needed)
                continue;   // a read after a read in the same layout: nothing to wait for
            b = *needed;
        }
        last_[use.slot] = use.usage;
        VkImageMemoryBarrier2 image{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
        image.srcStageMask        = b.srcStage;
        image.srcAccessMask       = b.srcAccess;
        image.dstStageMask        = b.dstStage;
        image.dstAccessMask       = b.dstAccess;
        image.oldLayout           = b.oldLayout;
        image.newLayout           = b.newLayout;
        image.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        image.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        image.image               = images_[use.slot]->Handle();
        image.subresourceRange    = {use.slot == Depth ? VkImageAspectFlags(VK_IMAGE_ASPECT_DEPTH_BIT)
                                                       : VkImageAspectFlags(VK_IMAGE_ASPECT_COLOR_BIT),
                                     0u, 1u, 0u, 1u};
        barriers.push_back(image);
    }
    if (barriers.empty())
        return;
    VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dependency.imageMemoryBarrierCount = static_cast<uint32_t>(barriers.size());
    dependency.pImageMemoryBarriers    = barriers.data();
    vkCmdPipelineBarrier2(cb, &dependency);
    barriers_ += static_cast<uint32_t>(barriers.size());
}
//@@ step 8

Result<void> Courtyard::ExecuteIteration(Frame& frame)
{
//@@ step 8 until 10
    // A dark grey frame, until the courtyard is drawn.
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &grey, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
//@@ step 14
    if (frame.Index() > 0u)
        if (auto read = ReadTimes(); !read)
            return read;

//@@ step 10
    Scene scene{};
    scene.viewProjection = Common::Perspective(glm::radians(kFovY), 1.0f, 0.1f, 100.0f) * Common::LookAt(kEye, kLookAt);
    scene.eye            = glm::vec4(kEye, 1.0f);
    scene.toSun          = glm::vec4(kToSun, 0.0f);
    scene.frame          = static_cast<uint32_t>(frame.Index());
    scene.samples        = samples_;
    scene.view           = view_;
    if (auto written = block_->Write(std::as_bytes(std::span(&scene, 1))); !written)
        return written;
    if (auto flushed = block_->Flush(); !flushed)
        return flushed;

    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 14
    timer_->Reset(cb);
    timer_->Begin(cb, kFrameRegion);
//@@ step 10
    last_.fill(std::nullopt);
    barriers_ = 0u;

    // 1. The G-buffer: what every pixel of the view sees.
    Pass(cb, {{Albedo, Usage::ColourAttachment}, {Position, Usage::ColourAttachment},
              {Normal, Usage::ColourAttachment}, {Depth, Usage::DepthAttachment}});
//@@ step 14
    timer_->Begin(cb, 0u);
//@@ step 10
    const VkImageLayout colourLayout = FrameGraph::StageAccessFor(Usage::ColourAttachment).layout;
    std::array<VkRenderingAttachmentInfo, 3> colour{};
    const Slot targets[3] = {Albedo, Position, Normal};
    for (uint32_t k = 0u; k < 3u; ++k)
    {
        colour[k]             = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        colour[k].imageView   = images_[targets[k]]->View();
        colour[k].imageLayout = colourLayout;
        colour[k].loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colour[k].storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    }
    colour[1].clearValue.color = {{0.f, 0.f, 0.f, -1.f}};   // the sky: surface -1
    VkRenderingAttachmentInfo depth{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    depth.imageView               = images_[Depth]->View();
    depth.imageLayout             = FrameGraph::StageAccessFor(Usage::DepthAttachment).layout;
    depth.loadOp                  = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depth.storeOp                 = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.clearValue.depthStencil = {1.f, 0u};
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = {{0, 0}, {view_, view_}};
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 3u;
    rendering.pColorAttachments    = colour.data();
    rendering.pDepthAttachment     = &depth;
    vkCmdBeginRendering(cb, &rendering);
    gbuffer_->Bind(cb);
    const VkViewport viewport{0.f, 0.f, static_cast<float>(view_), static_cast<float>(view_), 0.f, 1.f};
    vkCmdSetViewport(cb, 0u, 1u, &viewport);
    vkCmdSetScissor(cb, 0u, 1u, &rendering.renderArea);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, gbuffer_->Layout(), 0, 1, &set_, 0, nullptr);
    const VkDeviceSize offset = 0u;
    const VkBuffer     vertexBuffer = vertices_->Handle();
    vkCmdBindVertexBuffers(cb, 0u, 1u, &vertexBuffer, &offset);
    vkCmdBindIndexBuffer(cb, indices_->Handle(), 0u, VK_INDEX_TYPE_UINT32);
    vkCmdDrawIndexed(cb, indexCount_, 1u, 0u, 0, 0u);
    vkCmdEndRendering(cb);
//@@ step 14
    timer_->End(cb, 0u);
//@@ step 10

    const auto run = [&](const Pipelines::Pipeline& pipeline, const Pipelines::DispatchSize& groups) {
        pipeline.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 1, &set_, 0, nullptr);
        vkCmdDispatch(cb, groups.x, groups.y, groups.z);
    };
//@@ step 11

    // 2. The shadows: a ray query towards the sun from every pixel.
    Pass(cb, {{Position, Usage::StorageRead}, {Normal, Usage::StorageRead}, {Direct, Usage::StorageWrite}});
//@@ step 14
    timer_->Begin(cb, 1u);
//@@ step 11
    run(*direct_, viewGroups_);
//@@ step 14
    timer_->End(cb, 1u);
//@@ step 12

    // 3. The bounce: rays out from every pixel, for the light the courtyard sends back.
    Pass(cb, {{Position, Usage::StorageRead}, {Normal, Usage::StorageRead}, {Bounce, Usage::StorageWrite}});
//@@ step 14
    timer_->Begin(cb, 2u);
//@@ step 12
    run(*bounce_, viewGroups_);
//@@ step 14
    timer_->End(cb, 2u);
//@@ step 13

    // 4. The filter: a-trous passes, from the bounce into ping, then ping to pong, pong to ping ...
//@@ step 14
    timer_->Begin(cb, 3u);
//@@ step 13
    for (uint32_t i = 0u; i < passes_; ++i)
    {
        const Slot from = i == 0u ? Bounce : (i % 2u == 1u ? Ping : Pong);
        const Slot to   = i % 2u == 0u ? Ping : Pong;
        Pass(cb, {{Position, Usage::StorageRead}, {Normal, Usage::StorageRead}, {from, Usage::StorageRead},
                  {to, Usage::StorageWrite}});
        const FilterPass pass{i, 1u << i};
        filter_->Bind(cb);
        const VkDescriptorSet sets[2] = {set_, pairs_[PairFor(i)]};
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, filter_->Layout(), 0, 2, sets, 0, nullptr);
        vkCmdPushConstants(cb, filter_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(pass), &pass);
        vkCmdDispatch(cb, viewGroups_.x, viewGroups_.y, viewGroups_.z);
    }
//@@ step 14
    timer_->End(cb, 3u);
//@@ step 10

    // 5. The compose: the view lit, the passes' images beside it, and the strip.
//@@ step 10 until 11
    Pass(cb, {{Albedo, Usage::StorageRead}, {Position, Usage::StorageRead}, {Picture, Usage::StorageWrite}});
    run(*compose_, pictureGroups_);
//@@ step 11 until 12
    Pass(cb, {{Albedo, Usage::StorageRead}, {Position, Usage::StorageRead}, {Direct, Usage::StorageRead},
              {Picture, Usage::StorageWrite}});
    run(*compose_, pictureGroups_);
//@@ step 12 until 13
    Pass(cb, {{Albedo, Usage::StorageRead}, {Position, Usage::StorageRead}, {Direct, Usage::StorageRead},
              {Bounce, Usage::StorageRead}, {Picture, Usage::StorageWrite}});
    run(*compose_, pictureGroups_);
//@@ step 13
    const Slot result = passes_ == 0u ? Bounce : (passes_ % 2u == 1u ? Ping : Pong);
    Pass(cb, {{Albedo, Usage::StorageRead}, {Position, Usage::StorageRead}, {Direct, Usage::StorageRead},
              {Bounce, Usage::StorageRead}, {result, Usage::StorageRead}, {Picture, Usage::StorageWrite}});
//@@ step 14
    strip_.barriers = barriers_;
    strip_.passes   = passes_;
    timer_->Begin(cb, 4u);
//@@ step 13
    compose_->Bind(cb);
    // The pair whose source is the result: the pair the next filter pass would read.
    const VkDescriptorSet sets[2] = {set_, pairs_[PairFor(passes_)]};
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compose_->Layout(), 0, 2, sets, 0, nullptr);
//@@ step 14
    vkCmdPushConstants(cb, compose_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Strip), &strip_);
//@@ step 13
    vkCmdDispatch(cb, pictureGroups_.x, pictureGroups_.y, pictureGroups_.z);
//@@ step 14
    timer_->End(cb, 4u);
//@@ step 10

    // The picture onto the target, pixel for pixel: a window's target, a swapchain image, has no storage usage.
    const VkImage picture = images_[Picture]->Handle();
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
    vkCmdBlitImage(cb, picture, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u,
                   &blit, VK_FILTER_NEAREST);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 14
    timer_->End(cb, kFrameRegion);
//@@ step 10
    vkEndCommandBuffer(cb);
    if (frame.Index() == 0u)
        LogInfo() << LogCategory() << "the graph recorded " << barriers_ << " image barriers" << End();
    return frame.Submit(cb);
//@@ step 8
}

} // namespace Apps
//@@ end
