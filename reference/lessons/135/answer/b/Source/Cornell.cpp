//@@ step 14
#include "Cornell.hpp"

#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 15
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Rasterizer/Multisample.hpp>
//@@ step 14
#include <Resources/Image.hpp>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 15
constexpr VkFormat kDepthFormat = VK_FORMAT_D32_SFLOAT;
//@@ step 14
static_assert(sizeof(Cornell::Vertex) == 40u, "four attributes, no padding");
//@@ step 15
static_assert(sizeof(Cornell::Push) == 80u, "the shaders' push block is 80 bytes");
//@@ step 14

// The colours the walls reflect: Cornell's red and green, and a warm white.
constexpr glm::vec3 kWhite{0.725f, 0.71f, 0.68f}, kRed{0.63f, 0.065f, 0.05f}, kGreen{0.14f, 0.45f, 0.091f};

// The two balls: centre and radius. terms.frag has the same numbers, for its shadows.
struct BallDesc final
{
    glm::vec3 centre;
    float     radius;
    glm::vec3 albedo;
};
constexpr std::array<BallDesc, 2> kBalls{{
    {{-0.40f, 0.50f, -0.30f}, 0.50f, {0.75f, 0.75f, 0.75f}},
    {{0.45f, 0.33f, 0.35f}, 0.33f, {0.35f, 0.55f, 0.85f}},
}};
} // namespace

Cornell::Cornell() : App("Cornell", "A Cornell box drawn six times: the rendering equation, one term a view") {}

Result<void> Cornell::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.GraphicsOperations();
             return CreateDevice(std::move(features));
         }},
        {"box", [&] { return MakeBox(); }},
//@@ step 15
        {"samples", [&] { return MakeSamples(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 14
    });
}

Result<void> Cornell::MakeBox()
{
    std::vector<Vertex>   vertices;
    std::vector<uint32_t> indices;
    // A rectangle from corner, along u and along v, all of it facing normal.
    auto quad = [&](glm::vec3 corner, glm::vec3 u, glm::vec3 v, glm::vec3 normal, glm::vec3 albedo, float emission) {
        const uint32_t first = static_cast<uint32_t>(vertices.size());
        for (const glm::vec3 p : {corner, corner + u, corner + u + v, corner + v})
            vertices.push_back({p, normal, albedo, emission});
        for (const uint32_t k : {0u, 1u, 2u, 0u, 2u, 3u})
            indices.push_back(first + k);
    };
    // The box: x and z from -1 to 1, y from 0 to 2, open at z = 1 towards the camera. Every normal points in.
    quad({-1, 0, -1}, {2, 0, 0}, {0, 0, 2}, {0, 1, 0}, kWhite, 0.f);    // floor
    quad({-1, 2, -1}, {2, 0, 0}, {0, 0, 2}, {0, -1, 0}, kWhite, 0.f);   // ceiling
    quad({-1, 0, -1}, {2, 0, 0}, {0, 2, 0}, {0, 0, 1}, kWhite, 0.f);    // back
    quad({-1, 0, -1}, {0, 0, 2}, {0, 2, 0}, {1, 0, 0}, kRed, 0.f);      // left
    quad({1, 0, -1}, {0, 0, 2}, {0, 2, 0}, {-1, 0, 0}, kGreen, 0.f);    // right
    // The lamp: a square half a unit across, just under the ceiling, facing down. It reflects nothing.
    quad({-0.25f, 1.99f, -0.25f}, {0.5f, 0, 0}, {0, 0, 0.5f}, {0, -1, 0}, glm::vec3{0.f}, 1.f);
    // The balls: a coarse sphere each, 12 slices by 6 stacks, Lesson 09's: a triangle's corners have normals 15 to 41
    // degrees apart, so the blend between them is visibly shorter than 1.
    const Common::Mesh sphere = Common::MakeSphere(1.f, 12u, 6u);
    for (const BallDesc& ball : kBalls)
    {
        const uint32_t first = static_cast<uint32_t>(vertices.size());
        for (const Common::Vertex3D& v : sphere.vertices)
            vertices.push_back({ball.centre + ball.radius * v.position, v.normal, ball.albedo, 0.f});
        for (const uint32_t k : sphere.indices)
            indices.push_back(first + k);
    }
    indexCount_ = static_cast<uint32_t>(indices.size());
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Vertex>(vertices),
                                          VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "box vertices")
                        .MoveInto(vertices_);
        !made)
        return made;
    LogInfo() << LogCategory() << "the box: " << vertices.size() << " vertices, " << indexCount_ / 3u << " triangles" << End();
    return Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(indices), VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                                 "box indices")
        .MoveInto(indices_);
}
//@@ step 15

Result<void> Cornell::MakeSamples()
{
    // Four samples a pixel, if the target's format and the depth format can both be drawn with four (Lesson 45).
    const std::array<VkFormat, 2> formats{TargetFormat(), kDepthFormat};
    if (auto chosen = Rasterizer::ChooseSampleCount(Device().PhysicalHandle(), formats, VK_SAMPLE_COUNT_4_BIT)
                          .MoveInto(samples_);
        !chosen)
        return chosen;
    if (samples_ != VK_SAMPLE_COUNT_4_BIT)
        return Failed(ErrorCode::NotSupported, "this GPU cannot draw the target's format and D32_SFLOAT with 4 samples");
    LogInfo() << LogCategory() << "4 samples a pixel, resolved into the target" << End();
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(TargetWidth(), TargetHeight())
                        .SetFormat(TargetFormat())
                        .SetSamples(samples_)
                        .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)
                        .SetDebugName("samples")
                        .Build(Device(), Allocator())
                        .MoveInto(colour_);
        !made)
        return made;
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(kDepthFormat)
        .SetSamples(samples_)
        .AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)
        .SetDebugName("depth")
        .Build(Device(), Allocator())
        .MoveInto(depth_);
}

Result<void> Cornell::MakePipeline()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/box.vert"))
        .AddShader(ShaderPath("Shaders/terms.frag"))
        .AddVertexBinding(0u, sizeof(Vertex))
        .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, position))
        .AddVertexAttribute(1u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, normal))
        .AddVertexAttribute(2u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, albedo))
        .AddVertexAttribute(3u, 0u, VK_FORMAT_R32_SFLOAT, offsetof(Vertex, emission))
        .SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .SetDepthTest(true, VK_COMPARE_OP_LESS)
        .SetDepthWrite(true)
        .SetDepthFormat(kDepthFormat)
        .SetSampleCount(samples_)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Push))
        .SetDebugName("terms")
        .Build(Device())
        .MoveInto(terms_);
}
//@@ step 14

Result<void> Cornell::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

//@@ step 14 until 15
    // For now the target is cleared to black, and left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue black{{0.f, 0.f, 0.f, 1.f}};
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &black, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 15
    // Drawn into four samples a pixel and resolved into the target when the rendering ends.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, colour_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    Resources::TransitionImage(cb, depth_->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
    const VkRenderingAttachmentInfo colour =
        Rasterizer::MakeResolvingColorAttachment(colour_->View(), frame.Target().View(), VkClearColorValue{});
    VkRenderingAttachmentInfo depth{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    depth.imageView               = depth_->View();
    depth.imageLayout             = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    depth.loadOp                  = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depth.storeOp                 = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.clearValue.depthStencil = {1.f, 0u};
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    rendering.pDepthAttachment     = &depth;
    vkCmdBeginRendering(cb, &rendering);

    // The same box in each view, from the same camera; the view's term picks what its pixels show.
    terms_->Bind(cb);
    vertices_->BindAsVertexBuffer(cb, 0u, 0u);
    indices_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32, 0u);
    const uint32_t width = TargetWidth() / 3u, height = TargetHeight() / 2u;
    Push push{};
    push.viewProjection = Common::Perspective(glm::radians(40.f), static_cast<float>(width) / static_cast<float>(height),
                                              0.1f, 10.f) *
                          Common::LookAt({0.f, 1.f, 3.6f}, {0.f, 1.f, 0.f});
    for (uint32_t view = 0u; view < kViews; ++view)
    {
        const int32_t    x = static_cast<int32_t>(view % 3u * width), y = static_cast<int32_t>(view / 3u * height);
        const VkViewport viewport{static_cast<float>(x), static_cast<float>(y), static_cast<float>(width),
                                  static_cast<float>(height), 0.f, 1.f};
        const VkRect2D   scissor{{x, y}, {width, height}};
        vkCmdSetViewport(cb, 0u, 1u, &viewport);
        vkCmdSetScissor(cb, 0u, 1u, &scissor);
        push.term = view;
        vkCmdPushConstants(cb, terms_->Layout(), VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u,
                           sizeof(Push), &push);
        vkCmdDrawIndexed(cb, indexCount_, 1u, 0u, 0, 0u);
    }

    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 14
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
