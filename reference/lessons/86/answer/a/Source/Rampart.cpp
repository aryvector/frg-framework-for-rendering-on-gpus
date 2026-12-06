//@@ step 8
#include "Rampart.hpp"

#include <Common/Colour.hpp>
//@@ step 9
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <Common/Vertices.hpp>
//@@ step 12
#include <Core/Log.hpp>
//@@ step 8
#include <Framework/Steps.hpp>
//@@ step 10
#include <Pipelines/Compute.hpp>
//@@ step 9
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 10
#include <Sync/Sync.hpp>
//@@ step 8

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr uint32_t kSky       = 0x1B2440u;   // the clear colour, stored as it is (the target is UNORM)
//@@ step 9
constexpr uint32_t kSide      = 512u;        // the picture and the depth buffer, each way
constexpr VkFormat kDepthFormat = VK_FORMAT_D32_SFLOAT;
constexpr uint32_t kOccluders = 13u;         // the ground, the wall's three parts, nine merlons
constexpr uint32_t kBuildings = 24u;
//@@ step 10
constexpr uint32_t kLevels       = 8u;       // the pyramid: 256 x 256 down to 2 x 2
constexpr uint32_t kPyramidGroup = 8u;       // pyramid.comp's local size, 8 x 8: four levels a dispatch
//@@ step 12
constexpr uint32_t kCullGroup    = 16u;      // cull.comp's local size
//@@ step 9
constexpr float    kGateHalf = 1.1f, kGateTop = 3.2f;   // the gate: 2.2 wide, 3.2 high
const glm::vec3    kEye{0.f, 2.2f, 14.f};
const glm::vec3    kLookAt{0.f, 2.2f, 0.f};

// The city (given in the README): each building's middle (x, z), half its width (along x) and half its depth (along
// z), its height, and its colour as stored. Buildings 0 to 21 stand behind the wall, row by row; 22 is the palace, far
// behind; 23 is the sentry box, in front of the wall.
struct Building final
{
    float    x, z, halfX, halfZ, height;
    uint32_t colour;
};
constexpr std::array<Building, kBuildings> kCity{{
    {-7.0f, -4.f, 1.2f, 1.0f, 2.4f, 0xC9B79Cu},   {-4.0f, -4.f, 1.2f, 1.0f, 3.0f, 0xA4583Fu},
    {-1.4f, -4.f, 1.0f, 1.0f, 2.6f, 0xD8C38Au},   {1.5f, -4.f, 1.0f, 1.0f, 2.2f, 0x7C8F6Au},
    {4.3f, -4.f, 0.8f, 0.8f, 8.0f, 0xE0D6C2u},    {7.0f, -4.f, 1.2f, 1.0f, 2.0f, 0xB98A8Au},
    {-7.5f, -9.f, 1.2f, 1.0f, 3.2f, 0x6F7F95u},   {-4.5f, -9.f, 0.8f, 0.8f, 9.6f, 0xD9C7A7u},
    {-2.4f, -9.f, 1.2f, 1.0f, 3.6f, 0x4FA3A5u},   {1.5f, -9.f, 1.0f, 1.0f, 3.4f, 0xC9B79Cu},
    {4.5f, -9.f, 1.2f, 1.0f, 2.6f, 0xA4583Fu},    {7.5f, -9.f, 1.2f, 1.0f, 3.0f, 0xD8C38Au},
    {-7.5f, -14.f, 0.8f, 0.8f, 11.0f, 0xCFC4B4u}, {-4.5f, -14.f, 1.2f, 1.0f, 3.0f, 0x7C8F6Au},
    {-1.5f, -14.f, 1.0f, 1.0f, 3.6f, 0xB98A8Au},  {1.5f, -14.f, 1.0f, 1.0f, 2.4f, 0x6F7F95u},
    {4.5f, -14.f, 0.6f, 0.6f, 1.4f, 0xC9B79Cu},   {7.5f, -14.f, 0.8f, 0.8f, 9.4f, 0xE0D6C2u},
    {-14.0f, -19.f, 0.6f, 0.6f, 1.6f, 0xA4583Fu},  {-4.5f, -19.f, 1.2f, 1.0f, 3.4f, 0xD8C38Au},
    {-1.5f, -19.f, 0.8f, 0.8f, 12.5f, 0xD9C7A7u}, {1.5f, -19.f, 1.0f, 1.0f, 2.8f, 0xA4583Fu},
    {0.0f, -27.f, 11.0f, 1.5f, 14.0f, 0x8A4B4Bu}, {-1.7f, 3.f, 0.5f, 0.5f, 1.7f, 0x3C6FB0u},
}};

Rampart::Box MakeBox(glm::vec3 centre, glm::vec3 halfSize, uint32_t colour, float building)
{
    return {glm::vec4(centre, 1.f), glm::vec4(halfSize, 0.f), glm::vec4(Common::Colour::FromHex(colour).AsVec3(), building)};
}
//@@ step 8
} // namespace

Rampart::Rampart() : App("Rampart", "A city behind a wall, culled against a pyramid of the wall's depth")
{
//@@ step 9
    AddOption("wall", "The wall's height, from 3.5 to 12", wall_);
//@@ step 11
    AddOption("first_level", "The level the first panel shows, 0 to 3; the others show two and four above", firstLevel_);
//@@ step 8
}

Result<void> Rampart::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
//@@ step 8 until 10
             features.GraphicsOperations();
//@@ step 10
             features.GraphicsOperations().ComputeOperations();
//@@ step 8
             return CreateDevice(std::move(features));
         }},
//@@ step 9
        {"city", [&] { return MakeCity(); }},
        {"depth", [&] { return MakeDepth(); }},
        {"city set", [&] { return MakeCitySet(); }},
        {"scene pipelines", [&] { return MakeScenePipelines(); }},
//@@ step 10
        {"pyramid", [&] { return MakePyramid(); }},
//@@ step 11
        {"panel", [&] { return MakePanel(); }},
//@@ step 12
        {"test", [&] { return MakeCullPass(); }},
//@@ step 8
    });
}
//@@ step 9

Result<void> Rampart::MakeCity()
{
    if (TargetWidth() != kSide || TargetHeight() != kSide)
        return Failed(ErrorCode::InvalidArgument, "the picture is 512 x 512: leave --width and --height alone");
    if (wall_ < 3.5f || wall_ > 12.f)
        return Failed(ErrorCode::InvalidArgument, "--wall must be from 3.5 to 12");

    // The occluders first: the ground, the wall left and right of the gate, the lintel over it, nine merlons.
    constexpr uint32_t kGround = 0x2E3B2Bu, kStone = 0x8C8778u;
    std::vector<Box> boxes;
    boxes.push_back(MakeBox({0.f, -0.5f, -10.f}, {40.f, 0.5f, 34.f}, kGround, 0.f));
    const float side = (13.f - kGateHalf) * 0.5f;   // half the width of the wall on one side of the gate
    boxes.push_back(MakeBox({-kGateHalf - side, wall_ * 0.5f, 0.f}, {side, wall_ * 0.5f, 0.5f}, kStone, 0.f));
    boxes.push_back(MakeBox({kGateHalf + side, wall_ * 0.5f, 0.f}, {side, wall_ * 0.5f, 0.5f}, kStone, 0.f));
    boxes.push_back(MakeBox({0.f, (kGateTop + wall_) * 0.5f, 0.f}, {kGateHalf, (wall_ - kGateTop) * 0.5f, 0.5f}, kStone, 0.f));
    for (int m = 0; m < 9; ++m)
        boxes.push_back(MakeBox({-8.f + 2.f * static_cast<float>(m), wall_ + 0.3f, 0.f}, {0.5f, 0.3f, 0.5f}, kStone, 0.f));
    // Then the buildings, each standing on the ground.
    for (const Building& b : kCity)
        boxes.push_back(MakeBox({b.x, b.height * 0.5f, b.z}, {b.halfX, b.height * 0.5f, b.halfZ}, b.colour, 1.f));
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Box>(boxes),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "boxes")
                        .MoveInto(boxes_);
        !made)
        return made;

    // One cube from -1 to 1 each way: every box is this cube, scaled by its half sizes and moved to its centre.
    const Common::Mesh cube = Common::MakeCube(2.f);
    indexCount_ = static_cast<uint32_t>(cube.indices.size());
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(cube.vertices),
                                          VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "cube vertices")
                        .MoveInto(vertices_);
        !made)
        return made;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(cube.indices),
                                          VK_BUFFER_USAGE_INDEX_BUFFER_BIT, "cube indices")
                        .MoveInto(indices_);
        !made)
        return made;

    viewProjection_ = Common::Perspective(glm::radians(50.f), 1.f, 4.f, 48.f) * Common::LookAt(kEye, kLookAt);
    return Ok();
}

Result<void> Rampart::MakeDepth()
{
    return Resources::ImageBuilder()
        .SetExtent(kSide, kSide)
        .SetFormat(kDepthFormat)
//@@ step 9 until 10
        .AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)
//@@ step 10
        .AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT)
//@@ step 9
        .SetDebugName("depth")
        .Build(Device(), Allocator())
        .MoveInto(depth_);
}

Result<void> Rampart::MakeCitySet()
{
    // Room for the app's three sets: this one, and the pyramid's two.
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(3)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 4)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
//@@ step 9 until 12
    // The city's set: the boxes, for the scene's vertex shader.
//@@ step 12
    // The city's set: the boxes and the verdicts, for the scene's vertex shader and the test; the pyramid, every
    // level, for the test and the panel.
//@@ step 9
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
//@@ step 9 until 12
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_VERTEX_BIT)
//@@ step 12
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_COMPUTE_BIT)
//@@ step 11 until 12
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
//@@ step 12
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                                    VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_FRAGMENT_BIT)
//@@ step 9
                        .Build(Device())
                        .MoveInto(cityLayout_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*cityLayout_).MoveInto(citySet_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, boxes_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), citySet_);
    return Ok();
}

Result<void> Rampart::MakeScenePipelines()
{
//@@ step 9 until 13
    // The cube's positions and normals; its texture coordinates are not used.
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/scene.vert"))
        .AddShader(ShaderPath("Shaders/scene.frag"))
        .AddVertexBinding(0u, sizeof(Common::Vertex3D))
        .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, position))
        .AddVertexAttribute(1u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, normal))
        .SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .SetDepthFormat(kDepthFormat)
        .SetDepthTest(true, VK_COMPARE_OP_LESS)
        .SetDepthWrite(true)
        .AddDescriptorSetLayout(*cityLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Draw))
        .SetDebugName("scene")
        .Build(Device())
        .MoveInto(scene_);
//@@ step 13
    // The scene's pipeline, with the depth test and its write, or with neither.
    const auto builder = [&](bool depthTest) {
        Pipelines::GraphicsPipelineBuilder b;
        // The cube's positions and normals; its texture coordinates are not used.
        b.AddShader(ShaderPath("Shaders/scene.vert"))
            .AddShader(ShaderPath("Shaders/scene.frag"))
            .AddVertexBinding(0u, sizeof(Common::Vertex3D))
            .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, position))
            .AddVertexAttribute(1u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, normal))
            .SetCullMode(Pipelines::CullMode::None)
            .SetColorFormat(TargetFormat())
            .SetDepthFormat(kDepthFormat)
            .SetDepthTest(depthTest, VK_COMPARE_OP_LESS)
            .SetDepthWrite(depthTest)
            .AddDescriptorSetLayout(*cityLayout_)
            .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Draw));
        return b;
    };
    if (auto made = builder(true).SetDebugName("scene").Build(Device()).MoveInto(scene_); !made)
        return made;
    // The stripes: the same shaders with no depth test, so a culled building shows through the wall.
    return builder(false).SetDebugName("stripes").Build(Device()).MoveInto(stripes_);
//@@ step 9
}
//@@ step 10

Result<void> Rampart::MakePyramid()
{
    // The pyramid: half the depth buffer's size, and eight levels, down to 2 x 2. Written a level at a time, each
    // through a view of that level alone; read through the image's own view, which holds every level.
    Resources::ImageBuilder pyramid;
    pyramid.SetExtent(kSide / 2u, kSide / 2u)
        .SetFormat(VK_FORMAT_R32_SFLOAT)
        .SetMipLevels(kLevels)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT)
        .SetDebugName("pyramid");
    if (auto made = pyramid.Build(Device(), Allocator()).MoveInto(pyramid_); !made)
        return made;
    for (uint32_t level = 0; level < kLevels; ++level)
    {
        Resources::ImageViewDesc view;
        view.range     = {VK_IMAGE_ASPECT_COLOR_BIT, level, 1u, 0u, 1u};
        view.debugName = "pyramid level " + std::to_string(level);
        auto made = Resources::ImageView::Create(Device(), pyramid_->Handle(), pyramid.Desc(), view);
        if (!made)
            return made.GetError();
        levelViews_.push_back(std::move(*made));
    }
    // One texel of one level: a depth blended from two is a depth nothing is at.
    if (auto made = Resources::SamplerBuilder()
                        .SetFilter(Resources::Filter::Nearest)
                        .SetMipmapMode(Resources::MipmapMode::Nearest)
                        .SetAddressMode(Resources::AddressMode::ClampToEdge)
                        .SetDebugName("nearest")
                        .Build(Device())
                        .MoveInto(sampler_);
        !made)
        return made;

    // The pass's two sets: what a dispatch reads, and the four levels it writes.
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT, 4u)
                        .Build(Device())
                        .MoveInto(pyramidLayout_);
        !made)
        return made;
    const auto write = [&](VkDescriptorSet set, VkImageView source, VkImageLayout sourceLayout, uint32_t firstLevel) {
        std::array<VkDescriptorImageInfo, 4> levels{};
        for (uint32_t k = 0; k < 4u; ++k)
            levels[k] = {VK_NULL_HANDLE, levelViews_[firstLevel + k].Handle(), VK_IMAGE_LAYOUT_GENERAL};
        Descriptors::DescriptorWriter()
            .WriteImage(0, source, sampler_->Handle(), sourceLayout)
            .WriteImages(1, levels, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .Update(Device(), set);
    };
    if (auto made = sets_->Allocate(*pyramidLayout_).MoveInto(fromDepth_); !made)
        return made;
    write(fromDepth_, depth_->View(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0u);
    if (auto made = sets_->Allocate(*pyramidLayout_).MoveInto(fromLevel3_); !made)
        return made;
    write(fromLevel3_, levelViews_[3].Handle(), VK_IMAGE_LAYOUT_GENERAL, 4u);

    // The device's limits, before anything is recorded: the first dispatch's groups, and the tree's 64 floats.
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    const uint32_t groups = kSide / 2u / kPyramidGroup;
    const auto problems = Pipelines::ValidateDispatch({groups, groups, 1u}, {kPyramidGroup, kPyramidGroup, 1u}, limits);
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    if (!Pipelines::SharedMemoryFits(kPyramidGroup * kPyramidGroup * sizeof(float), limits))
        return Failed(ErrorCode::NotSupported, "the pyramid's 256 bytes of shared memory do not fit this GPU");
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/pyramid.comp"))
        .AddDescriptorSetLayout(*pyramidLayout_)
        .SetDebugName("pyramid")
        .Build(Device())
        .MoveInto(pyramidPass_);
}
//@@ step 11

Result<void> Rampart::MakePanel()
{
    if (firstLevel_ > 3u)
        return Failed(ErrorCode::InvalidArgument, "--first_level must be from 0 to 3");
    // The pyramid, every level, at the city set's binding 2: read once the frame has built it.
    Descriptors::DescriptorWriter()
        .WriteImage(2, pyramid_->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
        .Update(Device(), citySet_);
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/panel.vert"))
        .AddShader(ShaderPath("Shaders/panel.frag"))
        .SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .SetDepthFormat(kDepthFormat)
        .SetDepthTest(false)
        .SetDepthWrite(false)
        .AddDescriptorSetLayout(*cityLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Panel))
        .SetDebugName("panel")
        .Build(Device())
        .MoveInto(panel_);
}
//@@ step 12

Result<void> Rampart::MakeCullPass()
{
    // One verdict a building, written by the test: 1 for kept. Host-visible, so the CPU can count them at the end.
    const std::array<uint32_t, kBuildings> none{};
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(none),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "verdicts")
                        .MoveInto(verdicts_);
        !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(1, verdicts_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), citySet_);
    cullGroups_ = Pipelines::DispatchFor({kBuildings, 1u, 1u}, {kCullGroup, 1u, 1u});
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/cull.comp"))
        .AddDescriptorSetLayout(*cityLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(glm::mat4))
        .SetDebugName("cull")
        .Build(Device())
        .MoveInto(cullPass_);
}
//@@ step 8

Result<void> Rampart::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

    const VkImage target = frame.Target().Image();
//@@ step 8 until 9
    // The dusk sky, and nothing in front of it yet.
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue sky = Common::Colour::FromHex(kSky).AsClearColor();
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &sky, 1u, &all);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 9
    const VkImage depth  = depth_->Handle();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    Resources::TransitionImage(cb, depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);

    // A rendering on the target and the depth buffer: cleared, or loaded as an earlier rendering left them.
    const auto beginRendering = [&](VkAttachmentLoadOp load) {
        VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        colour.imageView   = frame.Target().View();
        colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colour.loadOp      = load;
        colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
        colour.clearValue  = Common::Colour::FromHex(kSky).AsClearValue();
        VkRenderingAttachmentInfo depthInfo{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        depthInfo.imageView               = depth_->View();
        depthInfo.imageLayout             = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        depthInfo.loadOp                  = load;
        depthInfo.storeOp                 = VK_ATTACHMENT_STORE_OP_STORE;
        depthInfo.clearValue.depthStencil = {1.f, 0u};
        VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
        rendering.renderArea           = frame.Target().Area();
        rendering.layerCount           = 1u;
        rendering.colorAttachmentCount = 1u;
        rendering.pColorAttachments    = &colour;
        rendering.pDepthAttachment     = &depthInfo;
        vkCmdBeginRendering(cb, &rendering);
        frame.SetViewportAndScissor(cb);
    };
    // Some of the boxes, `count` of them from box `first`, with one of the scene's pipelines.
    const auto drawBoxes = [&](const Pipelines::Pipeline& pipeline, uint32_t mode, uint32_t count, uint32_t first) {
        pipeline.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline.Layout(), 0, 1, &citySet_, 0, nullptr);
        const Draw draw{viewProjection_, mode};
        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u,
                           sizeof(Draw), &draw);
        vertices_->BindAsVertexBuffer(cb);
        indices_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cb, indexCount_, count, 0u, 0, first);
    };

//@@ step 9 until 10
    // Every box, the wall and the city behind it, in one rendering.
    beginRendering(VK_ATTACHMENT_LOAD_OP_CLEAR);
    drawBoxes(*scene_, 0u, kOccluders + kBuildings, 0u);
    vkCmdEndRendering(cb);
//@@ step 10
    // 1. The occluders: the ground and the wall, into the picture and into the depth buffer.
    beginRendering(VK_ATTACHMENT_LOAD_OP_CLEAR);
    drawBoxes(*scene_, 0u, kOccluders, 0u);
    vkCmdEndRendering(cb);

    // 2. The pyramid of that depth: levels 0 to 3 from the depth buffer, then levels 4 to 7 from level 3.
    Resources::TransitionImage(cb, depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                               VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    const VkImage pyramid = pyramid_->Handle();
    Resources::TransitionImage(cb, pyramid, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    pyramidPass_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pyramidPass_->Layout(), 0, 1, &fromDepth_, 0, nullptr);
    vkCmdDispatch(cb, kSide / 2u / kPyramidGroup, kSide / 2u / kPyramidGroup, 1u);
    // The second dispatch reads level 3, which the first wrote.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pyramidPass_->Layout(), 0, 1, &fromLevel3_, 0, nullptr);
    vkCmdDispatch(cb, kSide / 32u / kPyramidGroup, kSide / 32u / kPyramidGroup, 1u);
    Resources::TransitionImage(cb, pyramid, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
//@@ step 12

    // 3. The test: one invocation a building, its verdict into the buffer the scene's vertex shader reads.
    cullPass_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cullPass_->Layout(), 0, 1, &citySet_, 0, nullptr);
    vkCmdPushConstants(cb, cullPass_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(glm::mat4), &viewProjection_);
    vkCmdDispatch(cb, cullGroups_.x, cullGroups_.y, cullGroups_.z);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
    Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
//@@ step 10

//@@ step 10 until 13
    // 4. The buildings, over what the first rendering left: the depth test hides what the wall hides.
//@@ step 13
    // 4. The buildings the test culled, as stripes, without the depth test; then the ones it kept, with it.
//@@ step 10
    Resources::TransitionImage(cb, depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                               VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
    beginRendering(VK_ATTACHMENT_LOAD_OP_LOAD);
//@@ step 10 until 13
    drawBoxes(*scene_, 0u, kBuildings, kOccluders);
//@@ step 13
    drawBoxes(*stripes_, 2u, kBuildings, kOccluders);
    drawBoxes(*scene_, 1u, kBuildings, kOccluders);
//@@ step 11
    // The three panels, over everything.
    panel_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, panel_->Layout(), 0, 1, &citySet_, 0, nullptr);
    const Panel panel{static_cast<float>(firstLevel_)};
    vkCmdPushConstants(cb, panel_->Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Panel), &panel);
    vkCmdDraw(cb, 3u, 1u, 0u, 0u);
//@@ step 10
    vkCmdEndRendering(cb);
//@@ step 9

    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 8
    vkEndCommandBuffer(cb);
//@@ step 12
    tested_ = true;
//@@ step 8
    return frame.Submit(cb);
}
//@@ step 12

Result<void> Rampart::Cleanup()
{
    // The last frame has run and the device is idle: count what the test kept.
    if (!tested_ || !verdicts_)
        return Ok();
    if (auto ready = verdicts_->Invalidate(); !ready)
        return ready;
    std::array<uint32_t, kBuildings> kept{};
    std::memcpy(kept.data(), verdicts_->MappedData(), sizeof kept);
    uint32_t count = 0u;
    std::string culled;
    for (uint32_t b = 0; b < kBuildings; ++b)
    {
        if (kept[b] != 0u)
            ++count;
        else
            culled += " " + std::to_string(b);
    }
    LogInfo() << LogCategory() << "the pyramid kept " << count << " of " << kBuildings << " buildings; culled:"
              << (culled.empty() ? " none" : culled) << End();
    return Ok();
}
//@@ step 8

} // namespace Apps
//@@ end
