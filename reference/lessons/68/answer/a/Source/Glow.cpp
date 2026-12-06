//@@ step 8
#include "Glow.hpp"

//@@ step 8 until 11
#include <Common/Colour.hpp>
//@@ step 9
#include <Core/Log.hpp>
//@@ step 8
#include <Framework/Steps.hpp>
//@@ step 10
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 8

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;
//@@ step 10
using FrameGraph::StageAccess;
//@@ step 8

namespace Apps
{

//@@ step 8 until 11
namespace
{
constexpr uint32_t kWall = 0x120F2Au;   // until the second pass draws the wall: the colour it will have
} // namespace

//@@ step 9
namespace
{
constexpr uint32_t kSign  = 256u;   // the sign is 256 x 256 texels, drawn over the whole target
//@@ step 10
constexpr uint32_t kGroup = 8u;     // sign.comp's local size, 8 x 8

//@@ step 12
// The two sides of a barrier, as Lesson 66's StageAccess: the stage, the access, the layout. A blit runs at the BLIT
// stage; Lesson 66's copy rows name COPY, which covers vkCmdCopyImage and its kind, not vkCmdBlitImage.
//@@ step 10
constexpr StageAccess kNothing{VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, VK_IMAGE_LAYOUT_UNDEFINED};
//@@ step 12
constexpr StageAccess kBlitRead{VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_READ_BIT,
                                VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL};
constexpr StageAccess kBlitWrite{VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                                 VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL};
// A level a blit only read: the stage it was read at, and no access, since a read leaves nothing to make available.
constexpr StageAccess kBlitReadDone{VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_NONE, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL};
//@@ step 10

// One image barrier on mip levels first to first + count - 1 of the image, colour, its one layer.
VkImageMemoryBarrier2 Levels(VkImage image, uint32_t first, uint32_t count, const StageAccess& before,
                             const StageAccess& after)
{
    VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    b.srcStageMask        = before.stage;
    b.srcAccessMask       = before.access;
    b.dstStageMask        = after.stage;
    b.dstAccessMask       = after.access;
    b.oldLayout           = before.layout;
    b.newLayout           = after.layout;
    b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image               = image;
    b.subresourceRange    = {VK_IMAGE_ASPECT_COLOR_BIT, first, count, 0u, 1u};
    return b;
}

// The barriers, recorded as one dependency.
void Record(VkCommandBuffer cb, std::span<const VkImageMemoryBarrier2> barriers)
{
    VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dependency.imageMemoryBarrierCount = static_cast<uint32_t>(barriers.size());
    dependency.pImageMemoryBarriers    = barriers.data();
    vkCmdPipelineBarrier2(cb, &dependency);
}
//@@ step 9
} // namespace

//@@ step 8 until 9
Glow::Glow() : App("Glow", "A neon sign and its glow: compute writes it, blits shrink it, a fragment shader samples it") {}
//@@ step 9
Glow::Glow() : App("Glow", "A neon sign and its glow: compute writes it, blits shrink it, a fragment shader samples it")
{
    AddOption("strength", "How bright the glow is: 0 is none", strength_);
    AddOption("widest", "The coarsest mip level the glow reads, 1 to 7", widest_);
}
//@@ step 8

Result<void> Glow::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.GraphicsOperations().ComputeOperations();
             return CreateDevice(std::move(features));
         }},
//@@ step 9
        {"chain", [&] { return MakeChain(); }},
        {"sampler", [&] { return MakeSampler(); }},
//@@ step 10
        {"set", [&] { return MakeSet(); }},
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 8
    });
}
//@@ step 9

Result<void> Glow::MakeChain()
{
    Resources::ImageBuilder builder;
    builder.SetExtent(kSign, kSign)
        .SetFormat(VK_FORMAT_R16G16B16A16_SFLOAT)
        .SetFullMipChain()
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT |
                  VK_IMAGE_USAGE_SAMPLED_BIT)
        .SetDebugName("chain");
    chainDesc_ = builder.Desc();
    levels_    = chainDesc_.mipLevels;
    if (widest_ < 1u || widest_ >= levels_ - 1u)
        return Failed(ErrorCode::InvalidArgument,
                      "--widest must be from 1 to " + std::to_string(levels_ - 2u) + ", got " + std::to_string(widest_));
    if (auto made = builder.Build(Device(), Allocator()).MoveInto(chain_); !made)
        return made;
    // The compute shader stores to level 0 only: a view of that one level.
    Resources::ImageViewDesc view;
    view.range = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    view.debugName = "chain level 0";
    LogInfo() << LogCategory() << "the chain: " << kSign << " x " << kSign << ", " << levels_ << " levels" << End();
    return Resources::ImageView::Create(Device(), chain_->Handle(), chainDesc_, view).MoveInto(level0_);
}

Result<void> Glow::MakeSampler()
{
    return Resources::SamplerBuilder()
        .SetFilter(Resources::Filter::Linear)
        .SetMipmapMode(Resources::MipmapMode::Linear)
        .SetAddressMode(Resources::AddressMode::ClampToEdge)
        .SetDebugName("chain sampler")
        .Build(Device())
        .MoveInto(sampler_);
}
//@@ step 10

Result<void> Glow::MakeSet()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, level0_->Handle(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteImage(1, chain_->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Glow::MakePipelines()
{
//@@ step 10 until 11
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/sign.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .Build(Device())
        .MoveInto(sign_);
//@@ step 11
    if (auto made = Pipelines::ComputePipelineBuilder()
                        .SetShader(ShaderPath("Shaders/sign.comp"))
                        .AddDescriptorSetLayout(*setLayout_)
                        .Build(Device())
                        .MoveInto(sign_);
        !made)
        return made;
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/glow.vert"))
        .AddShader(ShaderPath("Shaders/glow.frag"))
        .AddColorAttachment(TargetFormat())
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 2u * sizeof(float))
        .Build(Device())
        .MoveInto(glow_);
//@@ step 10
}

//@@ step 10 until 12
// The sign into level 0, then every level ready to be sampled.
//@@ step 12
// The sign into level 0, then each level blitted from the one before, then every level ready to be sampled.
//@@ step 10
void Glow::RecordChain(VkCommandBuffer cb) const
{
    const VkImage chain = chain_->Handle();
    const StageAccess written = FrameGraph::StageAccessFor(FrameGraph::Usage::StorageWrite);
//@@ step 11
    const StageAccess sampled = FrameGraph::StageAccessFor(FrameGraph::Usage::SampledTexture);
//@@ step 10

    // 1. Level 0 from nothing to where the compute shader writes it.
    const std::array<VkImageMemoryBarrier2, 1> toWrite{Levels(chain, 0u, 1u, kNothing, written)};
    Record(cb, toWrite);
    sign_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, sign_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDispatch(cb, kSign / kGroup, kSign / kGroup, 1u);
//@@ step 11 until 12

    // 2. Every level to the fragment shader: level 0 written by the dispatch, the others from nothing (until Step 12).
    const std::array<VkImageMemoryBarrier2, 2> toSample{Levels(chain, 0u, 1u, written, sampled),
                                                        Levels(chain, 1u, levels_ - 1u, kNothing, sampled)};
    Record(cb, toSample);
//@@ step 12

    // 2. Level 0, written by the dispatch, read by the first blit; the other levels, from nothing, written by blits.
    const std::array<VkImageMemoryBarrier2, 2> toBlit{Levels(chain, 0u, 1u, written, kBlitRead),
                                                      Levels(chain, 1u, levels_ - 1u, kNothing, kBlitWrite)};
    Record(cb, toBlit);

    // 3. Each level from the one before, at half its size, with a linear filter: each new texel the mean of four.
    for (uint32_t level = 1u; level < levels_; ++level)
    {
        const VkExtent3D from = Resources::MipExtent({kSign, kSign, 1u}, level - 1u);
        const VkExtent3D to   = Resources::MipExtent({kSign, kSign, 1u}, level);
        VkImageBlit blit{};
        blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, level - 1u, 0u, 1u};
        blit.srcOffsets[1]  = {static_cast<int32_t>(from.width), static_cast<int32_t>(from.height), 1};
        blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, level, 0u, 1u};
        blit.dstOffsets[1]  = {static_cast<int32_t>(to.width), static_cast<int32_t>(to.height), 1};
        vkCmdBlitImage(cb, chain, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, chain, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u,
                       &blit, VK_FILTER_LINEAR);
        // The level just written is the next blit's source: that level alone.
        if (level + 1u < levels_)
        {
            const std::array<VkImageMemoryBarrier2, 1> next{Levels(chain, level, 1u, kBlitWrite, kBlitRead)};
            Record(cb, next);
        }
    }

    // 4. Every level to the fragment shader: the last one written by a blit, the others only read since.
    const std::array<VkImageMemoryBarrier2, 2> toSample{Levels(chain, 0u, levels_ - 1u, kBlitReadDone, sampled),
                                                        Levels(chain, levels_ - 1u, 1u, kBlitWrite, sampled)};
    Record(cb, toSample);
//@@ step 10
}
//@@ step 8

Result<void> Glow::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 10

    RecordChain(cb);
//@@ step 8

//@@ step 8 until 11
    // The target: one rendering that only clears it to the wall.
//@@ step 11
    // The second pass: one triangle over the target, the fragment shader sampling the chain.
//@@ step 8
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = frame.Target().View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
//@@ step 8 until 11
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.clearValue.color = Common::Colour::FromHex(kWall).AsClearColor();
//@@ step 11
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_DONT_CARE;   // the triangle covers every pixel
//@@ step 8
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
//@@ step 11
    glow_->Bind(cb);
    frame.SetViewportAndScissor(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, glow_->Layout(), 0, 1, &set_, 0, nullptr);
    const std::array<float, 2> glow{strength_, static_cast<float>(widest_)};
    vkCmdPushConstants(cb, glow_->Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(glow), glow.data());
    vkCmdDraw(cb, 3u, 1u, 0u, 0u);
//@@ step 8
    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
