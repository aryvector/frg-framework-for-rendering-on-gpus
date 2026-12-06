//@@ step 14
#include "Lookout.hpp"

#include <Common/Colour.hpp>
//@@ step 15
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <Common/Vertices.hpp>
//@@ step 16
#include <Core/Log.hpp>
//@@ step 14
#include <Framework/Steps.hpp>
//@@ step 15
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 14

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 15
constexpr uint32_t kSide      = 512u;        // the picture and the depth buffer, each way
//@@ step 14
constexpr uint32_t kSky       = 0x1B2440u;   // the clear colour, stored as it is (the target is UNORM)
//@@ step 15
constexpr VkFormat kDepthFormat = VK_FORMAT_D32_SFLOAT;
constexpr uint32_t kOccluders = 13u;         // the ground, the wall's three parts, nine merlons
constexpr uint32_t kBuildings = 24u;
constexpr float    kGateHalf = 1.1f, kGateTop = 3.2f;   // the gate: 2.2 wide, 3.2 high
const glm::vec3    kEye{0.f, 2.2f, 14.f};
const glm::vec3    kLookAt{0.f, 2.2f, 0.f};
const glm::vec3    kUnknown{0.60f, 0.60f, 0.60f};   // a building no query has answered for yet
//@@ step 16
const glm::vec3    kCold{0.16f, 0.30f, 0.48f};      // a building the queries call hidden
//@@ step 17
constexpr uint32_t kBoard = kBuildings;             // the tiles' shader draws the board for this instance
//@@ step 18
constexpr VkBufferUsageFlags kPredicateUsage =
    VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
//@@ step 15

// The city (given in the README): each building's middle (x, z), half its width (along x) and half its depth (along
// z), its height, and its colour as stored. Buildings 0 to 21 stand behind the wall, row by row; 22 is the palace, far
// behind; 23 is the sentry box, in front of the wall.
struct Building final
{
    float    x, z, halfX, halfZ, height;
    uint32_t colour;
};
constexpr std::array<Building, kBuildings> kCity{{
    {-7.0f, -4.f, 1.2f, 1.0f, 2.4f, 0xC9B79Cu},  {-4.0f, -4.f, 1.2f, 1.0f, 3.0f, 0xA4583Fu},
    {-1.4f, -4.f, 1.0f, 1.0f, 2.6f, 0xD8C38Au},  {1.5f, -4.f, 1.0f, 1.0f, 2.2f, 0x7C8F6Au},
    {4.3f, -4.f, 0.8f, 0.8f, 8.0f, 0xE0D6C2u},   {7.0f, -4.f, 1.2f, 1.0f, 2.0f, 0xB98A8Au},
    {-7.5f, -9.f, 1.2f, 1.0f, 3.2f, 0x6F7F95u},  {-4.5f, -9.f, 0.8f, 0.8f, 9.6f, 0xD9C7A7u},
    {-2.4f, -9.f, 1.2f, 1.0f, 3.6f, 0x4FA3A5u},  {1.5f, -9.f, 1.0f, 1.0f, 3.4f, 0xC9B79Cu},
    {4.5f, -9.f, 1.2f, 1.0f, 2.6f, 0xA4583Fu},   {7.5f, -9.f, 1.2f, 1.0f, 3.0f, 0xD8C38Au},
    {-7.5f, -14.f, 0.8f, 0.8f, 11.0f, 0xCFC4B4u}, {-4.5f, -14.f, 1.2f, 1.0f, 3.0f, 0x7C8F6Au},
    {-1.5f, -14.f, 1.0f, 1.0f, 3.6f, 0xB98A8Au}, {1.5f, -14.f, 1.0f, 1.0f, 2.4f, 0x6F7F95u},
    {4.5f, -14.f, 0.6f, 0.6f, 1.4f, 0xC9B79Cu},  {7.5f, -14.f, 0.8f, 0.8f, 9.4f, 0xE0D6C2u},
    {-14.0f, -19.f, 0.6f, 0.6f, 1.6f, 0xA4583Fu}, {-4.5f, -19.f, 1.2f, 1.0f, 3.4f, 0xD8C38Au},
    {-1.5f, -19.f, 0.8f, 0.8f, 12.5f, 0xD9C7A7u}, {1.5f, -19.f, 1.0f, 1.0f, 2.8f, 0xA4583Fu},
    {0.0f, -27.f, 11.0f, 1.5f, 14.0f, 0x8A4B4Bu}, {-1.7f, 3.f, 0.5f, 0.5f, 1.7f, 0x3C6FB0u},
}};

Lookout::Box MakeBox(glm::vec3 centre, glm::vec3 halfSize, glm::vec3 colour)
{
    return {glm::vec4(centre, 1.f), glm::vec4(halfSize, 0.f), glm::vec4(colour, 1.f)};
}
//@@ step 14
} // namespace

Lookout::Lookout() : App("Lookout", "A city behind a wall, each building coloured by how much of it the wall leaves seen")
{
//@@ step 15
    AddOption("wall", "The wall's height, from 3.5 to 12", wall_);
//@@ step 16
    AddOption("threshold", "A building with fewer samples seen than this counts as hidden", threshold_);
//@@ step 14
}
//@@ step 16

glm::vec3 Lookout::Heat(float fraction)
{
    const glm::vec3 low{0.38f, 0.12f, 0.50f}, middle{0.95f, 0.45f, 0.15f}, high{1.00f, 0.95f, 0.60f};
    const float f = std::clamp(fraction, 0.f, 1.f);
    return f < 0.5f ? glm::mix(low, middle, f / 0.5f) : glm::mix(middle, high, (f - 0.5f) / 0.5f);
}
//@@ step 14

Result<void> Lookout::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
//@@ step 14 until 16
             features.GraphicsOperations();
//@@ step 16 until 18
             features.GraphicsOperations().Require(&VkPhysicalDeviceFeatures::occlusionQueryPrecise);
//@@ step 18
             features.GraphicsOperations()
                 .RequireExtension(VK_EXT_CONDITIONAL_RENDERING_EXTENSION_NAME)
                 .Require(&VkPhysicalDeviceConditionalRenderingFeaturesEXT::conditionalRendering)
                 .Require(&VkPhysicalDeviceFeatures::occlusionQueryPrecise);
//@@ step 14
             return CreateDevice(std::move(features));
         }},
//@@ step 15
        {"city", [&] { return MakeCity(); }},
        {"scene", [&] { return MakeScene(); }},
//@@ step 16
        {"queries", [&] { return MakeQueries(); }},
//@@ step 17
        {"tiles", [&] { return MakeTiles(); }},
//@@ step 18
        {"predicates", [&] { return MakePredicates(); }},
//@@ step 14
    });
}
//@@ step 15

Result<void> Lookout::MakeCity()
{
    if (TargetWidth() != kSide || TargetHeight() != kSide)
        return Failed(ErrorCode::InvalidArgument, "the picture is 512 x 512: leave --width and --height alone");
    if (wall_ < 3.5f || wall_ > 12.f)
        return Failed(ErrorCode::InvalidArgument, "--wall must be from 3.5 to 12");

    // The occluders first: the ground, the wall left and right of the gate, the lintel over it, nine merlons.
    const glm::vec3 ground = Common::Colour::FromHex(0x2E3B2Bu).AsVec3(), stone = Common::Colour::FromHex(0x8C8778u).AsVec3();
    boxes_.clear();
    boxes_.push_back(MakeBox({0.f, -0.5f, -10.f}, {40.f, 0.5f, 34.f}, ground));
    const float side = (13.f - kGateHalf) * 0.5f;   // half the width of the wall on one side of the gate
    boxes_.push_back(MakeBox({-kGateHalf - side, wall_ * 0.5f, 0.f}, {side, wall_ * 0.5f, 0.5f}, stone));
    boxes_.push_back(MakeBox({kGateHalf + side, wall_ * 0.5f, 0.f}, {side, wall_ * 0.5f, 0.5f}, stone));
    boxes_.push_back(MakeBox({0.f, (kGateTop + wall_) * 0.5f, 0.f}, {kGateHalf, (wall_ - kGateTop) * 0.5f, 0.5f}, stone));
    for (int m = 0; m < 9; ++m)
        boxes_.push_back(MakeBox({-8.f + 2.f * static_cast<float>(m), wall_ + 0.3f, 0.f}, {0.5f, 0.3f, 0.5f}, stone));
    // Then the buildings, each standing on the ground, grey until a query has answered for it.
    for (const Building& b : kCity)
        boxes_.push_back(MakeBox({b.x, b.height * 0.5f, b.z}, {b.halfX, b.height * 0.5f, b.halfZ}, kUnknown));

    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Box>(boxes_),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "boxes")
                        .MoveInto(boxBuffer_);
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
//@@ step 16

namespace
{
// One of the scene's pipelines: the same two shaders, with or without the depth test, its write and the colour's.
Pipelines::GraphicsPipelineBuilder ScenePipeline(const std::filesystem::path& vertex, const std::filesystem::path& fragment,
                                                 VkFormat colourFormat, const Descriptors::DescriptorSetLayout& set,
                                                 bool depthTest, bool depthWrite, bool colourWrite)
{
    Pipelines::GraphicsPipelineBuilder b;
    // The cube's positions and normals; its texture coordinates are not used. Seen from outside, the cube's
    // triangles run counter-clockwise, on the target too (Common/Shapes.hpp): the back faces are left out, so a
    // query counts each pixel of a building once.
    b.AddShader(vertex)
        .AddShader(fragment)
        .AddVertexBinding(0u, sizeof(Common::Vertex3D))
        .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, position))
        .AddVertexAttribute(1u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, normal))
        .SetFrontFace(Pipelines::FrontFace::CounterClockwise)
        .SetCullMode(Pipelines::CullMode::Back)
        .SetColorFormat(colourFormat)
        .SetDepthFormat(kDepthFormat)
        .SetDepthTest(depthTest, VK_COMPARE_OP_LESS)
        .SetDepthWrite(depthWrite)
        .AddDescriptorSetLayout(set)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Lookout::Draw));
    if (!colourWrite)
        b.SetColorWriteMask(0u, 0u);
    return b;
}
} // namespace
//@@ step 15

Result<void> Lookout::MakeScene()
{
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(kSide, kSide)
                        .SetFormat(kDepthFormat)
                        .AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)
                        .SetDebugName("depth")
                        .Build(Device(), Allocator())
                        .MoveInto(depth_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_VERTEX_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, boxBuffer_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
//@@ step 15 until 16

    // The cube's positions and normals; its texture coordinates are not used. Seen from outside, the cube's
    // triangles run counter-clockwise, on the target too (Common/Shapes.hpp): the back faces are left out.
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/scene.vert"))
        .AddShader(ShaderPath("Shaders/scene.frag"))
        .AddVertexBinding(0u, sizeof(Common::Vertex3D))
        .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, position))
        .AddVertexAttribute(1u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, normal))
        .SetFrontFace(Pipelines::FrontFace::CounterClockwise)
        .SetCullMode(Pipelines::CullMode::Back)
        .SetColorFormat(TargetFormat())
        .SetDepthFormat(kDepthFormat)
        .SetDepthTest(true, VK_COMPARE_OP_LESS)
        .SetDepthWrite(true)
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Draw))
        .SetDebugName("scene")
        .Build(Device())
        .MoveInto(scene_);
//@@ step 16

    const auto vertex = ShaderPath("Shaders/scene.vert"), fragment = ShaderPath("Shaders/scene.frag");
//@@ step 16 until 18
    return ScenePipeline(vertex, fragment, TargetFormat(), *setLayout_, true, true, true)
        .SetDebugName("scene")
        .Build(Device())
        .MoveInto(scene_);
//@@ step 18
    if (auto made = ScenePipeline(vertex, fragment, TargetFormat(), *setLayout_, true, true, true)
                        .SetDebugName("scene")
                        .Build(Device())
                        .MoveInto(scene_);
        !made)
        return made;
    // The stripes: no depth test, so a building shows through the wall.
    return ScenePipeline(vertex, fragment, TargetFormat(), *setLayout_, false, false, true)
        .SetDebugName("stripes")
        .Build(Device())
        .MoveInto(stripes_);
//@@ step 15
}
//@@ step 16

Result<void> Lookout::MakeQueries()
{
    // Two queries a building: 2b counts its samples the wall leaves seen, 2b + 1 all its samples.
    if (auto made = Profiling::QueryPool::CreateOcclusion(Device(), 2u * kBuildings).MoveInto(queries_); !made)
        return made;
    const auto vertex = ShaderPath("Shaders/scene.vert"), fragment = ShaderPath("Shaders/scene.frag");
    // The probe: tested against the depth the occluders left, and writing nothing, neither depth nor colour.
    if (auto made = ScenePipeline(vertex, fragment, TargetFormat(), *setLayout_, true, false, false)
                        .SetDebugName("probe")
                        .Build(Device())
                        .MoveInto(probe_);
        !made)
        return made;
    // The count: the same, with no depth test, so every sample of the building passes.
    return ScenePipeline(vertex, fragment, TargetFormat(), *setLayout_, false, false, false)
        .SetDebugName("count")
        .Build(Device())
        .MoveInto(count_);
}
//@@ step 17

Result<void> Lookout::MakeTiles()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/tile.vert"))
        .AddShader(ShaderPath("Shaders/tile.frag"))
        .SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .SetDepthFormat(kDepthFormat)
        .SetDepthTest(false)
        .SetDepthWrite(false)
        .AddDescriptorSetLayout(*setLayout_)
        .SetDebugName("tiles")
        .Build(Device())
        .MoveInto(tiles_);
}
//@@ step 18

Result<void> Lookout::MakePredicates()
{
    // One 32-bit predicate a building, each written by a copy of a query's count.
    const VkDeviceSize size = kBuildings * sizeof(uint32_t);
    for (uint32_t b = 0; b < kBuildings; ++b)
    {
        const auto problems = Commands::ValidatePredicate(kPredicateUsage, size, b * sizeof(uint32_t), true);
        if (!problems.empty())
            return Failed(ErrorCode::InvalidArgument, problems.front());
    }
    if (auto made = Resources::BufferBuilder()
                        .SetSize(size)
                        .AddUsage(kPredicateUsage)
                        .SetDebugName("predicates")
                        .Build(Device(), Allocator())
                        .MoveInto(predicates_);
        !made)
        return made;
    return Commands::ConditionalRendering::Load(Device()).MoveInto(conditional_);
}
//@@ step 16

Result<void> Lookout::ReadQueries(uint64_t frame)
{
    // The frame before recorded the queries, and the framework has waited for its fence.
    auto read = queries_->Read();
    if (!read)
        return read.GetError();
    const auto& results = *read;
    uint32_t seenCount = 0u;
    std::string hidden, counts;
    for (uint32_t b = 0; b < kBuildings; ++b)
    {
        const auto& seen = results[2u * b];
        const auto& all  = results[2u * b + 1u];
        std::optional<uint64_t> samples;
        if (seen)
            samples = (*seen)[0];
        if (seen && all)
            counts += " " + std::to_string((*seen)[0]) + "/" + std::to_string((*all)[0]);
        glm::vec3 colour = kUnknown;   // no answer yet: drawn, and grey
        if (!Profiling::IsVisible(samples, threshold_))
        {
            colour = kCold;
            hidden += " " + std::to_string(b);
        }
        else if (seen && all && (*all)[0] != 0u)
        {
            colour = Heat(static_cast<float>((*seen)[0]) / static_cast<float>((*all)[0]));
            ++seenCount;
        }
        boxes_[kOccluders + b].colour = glm::vec4(colour, 1.f);
    }
    LogInfo() << LogCategory() << "frame " << frame << ": the queries saw " << seenCount << " of " << kBuildings
              << " buildings; hidden:" << (hidden.empty() ? " none" : hidden) << End();
    LogInfo() << LogCategory() << "samples seen/all, buildings 0 to 23:" << counts << End();
    return boxBuffer_->Write(std::as_bytes(std::span<const Box>(boxes_)));
}
//@@ step 14

Result<void> Lookout::ExecuteIteration(Frame& frame)
{
//@@ step 16
    // Frame k (from 1) colours the buildings by what frame k - 1's queries counted.
    if (frame.Index() >= 1u)
        if (auto read = ReadQueries(frame.Index()); !read)
            return read;

//@@ step 14
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

    const VkImage target = frame.Target().Image();
//@@ step 14 until 15
    // The dusk sky, and nothing in front of it yet.
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue sky = Common::Colour::FromHex(kSky).AsClearColor();
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &sky, 1u, &all);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 15
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    Resources::TransitionImage(cb, depth_->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
//@@ step 16
    // Every query reset before any is begun, outside the rendering.
    queries_->Reset(cb);
//@@ step 15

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
        vertices_->BindAsVertexBuffer(cb);
        indices_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32);
    };
    // Some of the boxes, with one of the scene's pipelines.
    const auto drawBoxes = [&](const Pipelines::Pipeline& pipeline, uint32_t mode, uint32_t count, uint32_t first) {
        pipeline.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline.Layout(), 0, 1, &set_, 0, nullptr);
        const Draw draw{viewProjection_, mode};
        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u,
                           sizeof(Draw), &draw);
        vkCmdDrawIndexed(cb, indexCount_, count, 0u, 0, first);
    };

//@@ step 15 until 16
    // Every box, the wall and the city behind it, in one rendering.
    beginRendering(VK_ATTACHMENT_LOAD_OP_CLEAR);
    drawBoxes(*scene_, 0u, kOccluders + kBuildings, 0u);
//@@ step 16
    // 1. The occluders, into the picture and the depth buffer; then each building twice, each time in a query of its
    //    own: against that depth, and against nothing. Neither draw writes anything.
    beginRendering(VK_ATTACHMENT_LOAD_OP_CLEAR);
    drawBoxes(*scene_, 0u, kOccluders, 0u);
    for (uint32_t b = 0; b < kBuildings; ++b)
    {
        queries_->Begin(cb, 2u * b, true);
        drawBoxes(*probe_, 0u, 1u, kOccluders + b);
        queries_->End(cb, 2u * b);
        queries_->Begin(cb, 2u * b + 1u, true);
        drawBoxes(*count_, 0u, 1u, kOccluders + b);
        queries_->End(cb, 2u * b + 1u);
    }
//@@ step 16 until 18
    // 2. Every building, over the occluders.
    drawBoxes(*scene_, 0u, kBuildings, kOccluders);
//@@ step 18
    vkCmdEndRendering(cb);

    // 2. Each building's count of samples seen, copied on the GPU into its predicate.
    for (uint32_t b = 0; b < kBuildings; ++b)
        Commands::RecordPredicateFromOcclusion(cb, queries_->Handle(), 2u * b, predicates_->Handle(), b * sizeof(uint32_t));

    // 3. Each building inside a condition on its predicate, turned round: as stripes, drawn if no sample of it was
    //    seen. Then inside the condition as it is: drawn if one was. Then the board, and each tile inside the
    //    condition.
    beginRendering(VK_ATTACHMENT_LOAD_OP_LOAD);
    for (uint32_t b = 0; b < kBuildings; ++b)
    {
        conditional_->Begin(cb, predicates_->Handle(), b * sizeof(uint32_t), true);
        drawBoxes(*stripes_, 1u, 1u, kOccluders + b);
        conditional_->End(cb);
    }
    for (uint32_t b = 0; b < kBuildings; ++b)
    {
        conditional_->Begin(cb, predicates_->Handle(), b * sizeof(uint32_t));
        drawBoxes(*scene_, 0u, 1u, kOccluders + b);
        conditional_->End(cb);
    }
//@@ step 17
    tiles_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, tiles_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDraw(cb, 6u, 1u, 0u, kBoard);
//@@ step 17 until 18
    vkCmdDraw(cb, 6u, kBuildings, 0u, 0u);
//@@ step 18
    for (uint32_t b = 0; b < kBuildings; ++b)
    {
        conditional_->Begin(cb, predicates_->Handle(), b * sizeof(uint32_t));
        vkCmdDraw(cb, 6u, 1u, 0u, b);
        conditional_->End(cb);
    }
//@@ step 15
    vkCmdEndRendering(cb);

    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 14
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
