//@@ step 12
#include "Meadow.hpp"

//@@ step 13
#include <Commands/Command.hpp>
#include <Common/CpuRandom.hpp>
#include <Common/Maths.hpp>
//@@ step 12
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Rasterizer/Multisample.hpp>
//@@ step 13
#include <Resources/ImageView.hpp>
//@@ step 12

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr VkFormat kDepthFormat = VK_FORMAT_D32_SFLOAT;
//@@ step 13
constexpr VkFormat kGrassFormat = VK_FORMAT_R8G8B8A8_UNORM;
constexpr uint32_t kGrassSize   = 128u;
//@@ step 13 until 14
constexpr uint32_t kGrassLevels = 1u;   // level 0 alone, for now
//@@ step 14
constexpr uint32_t kGrassLevels = 8u;   // 128, 64, ... 1
//@@ step 13
static_assert(sizeof(Meadow::Corner) == 20u, "the vertex shader reads 20 bytes a corner");

// ---- The grass (given in the README). ----

// Level 0 of the grass: kGrassSize x kGrassSize texels, RGBA8 packed as r | g << 8 | b << 16 | a << 24, row 0 at the
// top. Sixteen blades a tile, each standing on the bottom row, tapering to its tip and leaning its own way; alpha 255 in a
// blade and 0 between them. The tile wraps across, as the sampler repeats it.
std::vector<uint32_t> PaintGrass(uint32_t seed)
{
    struct Blade final
    {
        float x, halfWidth, height, lean;
    };
    constexpr uint32_t kBlades = 16u;
    constexpr float    kSize   = static_cast<float>(kGrassSize);
    Common::CpuRandom  random(seed);
    std::vector<Blade> blades;
    for (uint32_t i = 0u; i < kBlades; ++i)
    {
        const float x         = (static_cast<float>(i) + random.Range(0.2f, 0.8f)) * kSize / kBlades;
        const float halfWidth = random.Range(2.5f, 4.0f);
        const float height    = random.Range(0.55f, 0.95f) * kSize;
        const float lean      = random.Range(-18.f, 18.f);
        blades.push_back({x, halfWidth, height, lean});
    }
    std::vector<uint32_t> texels(kGrassSize * kGrassSize);
    for (uint32_t y = 0u; y < kGrassSize; ++y)
        for (uint32_t x = 0u; x < kGrassSize; ++x)
        {
            const float up    = kSize - 0.5f - static_cast<float>(y);   // above the bottom row, in texels
            bool        blade = false;
            for (const Blade& b : blades)
            {
                const float t = up / b.height;
                if (t >= 1.f)
                    continue;
                float d = static_cast<float>(x) + 0.5f - (b.x + b.lean * t * t);
                d -= kSize * std::round(d / kSize);   // the nearest copy of the blade, across the wrap
                blade = blade || std::abs(d) < b.halfWidth * (1.f - t);
            }
            const float    shade = up / kSize;   // darker at the root, lighter towards the tips
            const uint32_t r     = static_cast<uint32_t>(std::lround(26.f + (120.f - 26.f) * shade));
            const uint32_t g     = static_cast<uint32_t>(std::lround(77.f + (196.f - 77.f) * shade));
            const uint32_t b     = static_cast<uint32_t>(std::lround(20.f + (64.f - 20.f) * shade));
            texels[y * kGrassSize + x] = r | g << 8u | b << 16u | (blade ? 255u : 0u) << 24u;
        }
    return texels;
}

// ---- End of the given part. ----
//@@ step 14

// The next level of @p level (size x size): each texel the mean of the four it covers, channel by channel, rounded.
std::vector<uint32_t> NextLevel(const std::vector<uint32_t>& level, uint32_t size)
{
    const uint32_t        half = size / 2u;
    std::vector<uint32_t> next(half * half);
    for (uint32_t y = 0u; y < half; ++y)
        for (uint32_t x = 0u; x < half; ++x)
        {
            const std::array<uint32_t, 4> four{level[2u * y * size + 2u * x], level[2u * y * size + 2u * x + 1u],
                                               level[(2u * y + 1u) * size + 2u * x],
                                               level[(2u * y + 1u) * size + 2u * x + 1u]};
            uint32_t texel = 0u;
            for (uint32_t shift = 0u; shift < 32u; shift += 8u)
            {
                uint32_t sum = 0u;
                for (const uint32_t t : four)
                    sum += (t >> shift) & 0xFFu;
                texel |= ((sum + 2u) / 4u) << shift;
            }
            next[y * half + x] = texel;
        }
    return next;
}
//@@ step 12
} // namespace

Meadow::Meadow() : App("Meadow", "Hedges of grass near to far: cut-outs on the left, alpha to coverage on the right")
{
//@@ step 13
    AddOption("seed", "How the blades stand and lean", seed_);
//@@ step 12
}

Result<void> Meadow::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
//@@ step 12 until 15
             features.GraphicsOperations();
//@@ step 15
             features.GraphicsOperations()
                 .RequireExtension("VK_EXT_extended_dynamic_state3")
                 .Require(&VkPhysicalDeviceExtendedDynamicState3FeaturesEXT::extendedDynamicState3AlphaToCoverageEnable);
//@@ step 12
             return CreateDevice(std::move(features));
         }},
        {"samples", [&] { return MakeSamples(); }},
        {"backdrop", [&] { return MakeBackdrop(); }},
//@@ step 13
        {"grass", [&] { return MakeGrass(); }},
        {"hedges", [&] { return MakeHedges(); }},
//@@ step 12
    });
}

Result<void> Meadow::MakeSamples()
{
    const std::array<VkFormat, 2> formats{TargetFormat(), kDepthFormat};
    if (auto chosen = Rasterizer::ChooseSampleCount(Device().PhysicalHandle(), formats, VK_SAMPLE_COUNT_4_BIT)
                          .MoveInto(samples_);
        !chosen)
        return chosen;
    if (samples_ != VK_SAMPLE_COUNT_4_BIT)
        return Failed(ErrorCode::NotSupported, "this GPU cannot draw the target's format and D32_SFLOAT with 4 samples");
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

Result<void> Meadow::MakeBackdrop()
{
    // The sky and the field: one triangle over the whole target, under everything, with no depth of its own.
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/fullscreen.vert"))
        .AddShader(ShaderPath("Shaders/backdrop.frag"))
        .SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .SetDepthFormat(kDepthFormat)
        .SetSampleCount(samples_)
        .SetDebugName("backdrop")
        .Build(Device())
        .MoveInto(backdrop_);
}
//@@ step 13

Result<void> Meadow::MakeGrass()
{
    // Every level made on the CPU, one after another in one buffer, and copied in one go.
    Resources::ImageBuilder builder;
    builder.SetExtent(kGrassSize, kGrassSize)
        .SetFormat(kGrassFormat)
        .SetMipLevels(kGrassLevels)
        .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
        .SetDebugName("grass");
    std::vector<uint32_t>          texels;
    std::vector<VkBufferImageCopy> regions;
    std::vector<uint32_t>          level = PaintGrass(seed_);
    for (uint32_t k = 0u, size = kGrassSize; k < kGrassLevels; ++k, size /= 2u)
    {
        regions.push_back(Resources::MakeBufferImageCopy(builder.Desc(), k, 0u, 1u, texels.size() * sizeof(uint32_t)));
        texels.insert(texels.end(), level.begin(), level.end());
        uint32_t alpha = 0u;
        for (const uint32_t t : level)
            alpha += t >> 24u;
        LogInfo() << LogCategory() << "level " << k << ": " << size << " x " << size << ", mean alpha "
                  << static_cast<float>(alpha) / (255.f * static_cast<float>(level.size())) << End();
//@@ step 14
        if (size > 1u)
            level = NextLevel(level, size);
//@@ step 13
    }
    auto made = builder.Build(Device(), Allocator());
    if (!made)
        return made.GetError();
    auto staging = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(texels),
                                         VK_BUFFER_USAGE_TRANSFER_SRC_BIT, "staging");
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
    grass_.emplace(std::move(made).Value());

    // Linear within a level and between levels; the tile repeats across, and is clamped at its top and bottom.
    if (auto made = Resources::SamplerBuilder()
                        .SetFilter(Resources::Filter::Linear)
                        .SetMipmapMode(Resources::MipmapMode::Linear)
                        .SetAddressModes(Resources::AddressMode::Repeat, Resources::AddressMode::ClampToEdge,
                                         Resources::AddressMode::ClampToEdge)
                        .SetDebugName("grass")
                        .Build(Device())
                        .MoveInto(sampler_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .Build(Device())
                        .MoveInto(layout_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*layout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, grass_->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Meadow::MakeHedges()
{
    // Two hedges along the path, one each side of the camera, from just behind it to far down the path.
    constexpr float kSide = 0.8f, kHeight = 1.f, kNear = 0.5f, kFar = 60.f;   // one tile of the grass is kHeight long
    std::vector<Corner> corners;
    for (const float x : {-kSide, kSide})
    {
        const Corner nearLow{{x, 0.f, -kNear}, {kNear / kHeight, 1.f}}, farLow{{x, 0.f, -kFar}, {kFar / kHeight, 1.f}};
        const Corner nearHigh{{x, kHeight, -kNear}, {kNear / kHeight, 0.f}};
        const Corner farHigh{{x, kHeight, -kFar}, {kFar / kHeight, 0.f}};
        corners.insert(corners.end(), {nearLow, farLow, farHigh, nearLow, farHigh, nearHigh});
    }
    viewProjection_ = Common::Perspective(glm::radians(50.f), 1.f, 0.1f, 100.f) *
                      Common::LookAt({0.f, 0.35f, 0.f}, {0.f, 0.35f, -1.f});
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Corner>(corners),
                                          VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "hedges")
                        .MoveInto(corners_);
        !made)
        return made;

//@@ step 13 until 15
    // One pipeline for both hedges.
//@@ step 15
    // One pipeline for both hedges: alpha to coverage is set at draw time.
//@@ step 13
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/hedge.vert"))
        .AddShader(ShaderPath("Shaders/hedge.frag"))
        .AddVertexBinding(0u, sizeof(Corner))
        .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Corner, position))
        .AddVertexAttribute(1u, 0u, VK_FORMAT_R32G32_SFLOAT, offsetof(Corner, uv))
        .SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .SetDepthTest(true, VK_COMPARE_OP_LESS)
        .SetDepthWrite(true)
        .SetDepthFormat(kDepthFormat)
        .SetSampleCount(samples_)
//@@ step 15
        .AddDynamicState(VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT)
//@@ step 13
        .AddDescriptorSetLayout(*layout_)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::mat4))
//@@ step 15
        .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, sizeof(glm::mat4), sizeof(uint32_t))
//@@ step 13
        .SetDebugName("hedges")
        .Build(Device())
        .MoveInto(hedges_);
}

//@@ step 13 until 15
// One hedge, its six corners from @p first, as a cut-out.
void Meadow::DrawHedge(VkCommandBuffer cb, uint32_t first) const
{
    hedges_->Bind(cb);
    const VkViewport viewport = TargetViewport();
    const VkRect2D   scissor  = TargetScissor();
    vkCmdSetViewport(cb, 0u, 1u, &viewport);
    vkCmdSetScissor(cb, 0u, 1u, &scissor);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, hedges_->Layout(), 0u, 1u, &set_, 0u, nullptr);
    vkCmdPushConstants(cb, hedges_->Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::mat4), &viewProjection_);
    const VkBuffer     buffer = corners_->Handle();
    const VkDeviceSize offset = 0u;
    vkCmdBindVertexBuffers(cb, 0u, 1u, &buffer, &offset);
    vkCmdDraw(cb, 6u, 1u, first, 0u);
}
//@@ step 15
// One hedge, its six corners from @p first: as a cut-out, or with alpha to coverage. @p tracker is the command
// buffer's: it hears of every bind and every state set, and says what a draw still lacks.
Result<void> Meadow::DrawHedge(VkCommandBuffer cb, Pipelines::DynamicStateTracker& tracker, uint32_t first,
                               bool cutout) const
{
    // The hedges pipeline's dynamic states: the builder's two, and alpha to coverage.
    constexpr std::array<VkDynamicState, 3> kDynamic{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR,
                                                     VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT};
    hedges_->Bind(cb);
    tracker.BindPipeline(kDynamic);
    const VkViewport viewport = TargetViewport();
    const VkRect2D   scissor  = TargetScissor();
    vkCmdSetViewport(cb, 0u, 1u, &viewport);
    tracker.Set(VK_DYNAMIC_STATE_VIEWPORT);
    vkCmdSetScissor(cb, 0u, 1u, &scissor);
    tracker.Set(VK_DYNAMIC_STATE_SCISSOR);
    Functions().vkCmdSetAlphaToCoverageEnableEXT(cb, cutout ? VK_FALSE : VK_TRUE);
    tracker.Set(VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, hedges_->Layout(), 0u, 1u, &set_, 0u, nullptr);
    const uint32_t cut = cutout ? 1u : 0u;
    vkCmdPushConstants(cb, hedges_->Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::mat4), &viewProjection_);
    vkCmdPushConstants(cb, hedges_->Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, sizeof(glm::mat4), sizeof(uint32_t), &cut);
    const VkBuffer     buffer = corners_->Handle();
    const VkDeviceSize offset = 0u;
    vkCmdBindVertexBuffers(cb, 0u, 1u, &buffer, &offset);
    for (const std::string& problem : tracker.CheckDraw())
        return Failed(ErrorCode::InvalidArgument, problem);
    vkCmdDraw(cb, 6u, 1u, first, 0u);
    return Ok();
}
//@@ step 12

Result<void> Meadow::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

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

//@@ step 12 until 13
    // The sky and the field over the whole target.
//@@ step 13 until 15
    // The sky and the field over the whole target, then the two hedges, both cut out.
//@@ step 15
    // The sky and the field over the whole target, then the hedges: the left one cut out, the right one by coverage.
//@@ step 12
    frame.SetViewportAndScissor(cb);
    backdrop_->Bind(cb);
    vkCmdDraw(cb, 3u, 1u, 0u, 0u);
//@@ step 13 until 15
    DrawHedge(cb, 0u);
    DrawHedge(cb, 6u);
//@@ step 15
    Pipelines::DynamicStateTracker tracker;
    if (auto drawn = DrawHedge(cb, tracker, 0u, true); !drawn)
        return drawn;
    if (auto drawn = DrawHedge(cb, tracker, 6u, false); !drawn)
        return drawn;
//@@ step 12

    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
