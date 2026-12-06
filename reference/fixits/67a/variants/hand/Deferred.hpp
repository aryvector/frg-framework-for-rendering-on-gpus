// fixit 67a - the colleague's render pass. Fix this file; leave main.cpp as it is.
// "Two subpasses: the first draws the albedo, the second lights it, reading the albedo as an input attachment, and
// writes the lit picture, which a copy reads after the render pass. The dependencies are written out by hand."
#pragma once

#include <FrameGraph/RenderPass.hpp>

namespace deferred
{
inline FRG::FrameGraph::RenderPassDesc Pass()
{
    FRG::FrameGraph::RenderPassDesc d;
    FRG::FrameGraph::AttachmentDesc albedo;                           // 0: read by the lighting, not kept
    albedo.format = VK_FORMAT_R8G8B8A8_UNORM;
    albedo.store = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    albedo.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    FRG::FrameGraph::AttachmentDesc lit;                              // 1: the picture, copied out after
    lit.format = VK_FORMAT_R8G8B8A8_UNORM;
    lit.store = VK_ATTACHMENT_STORE_OP_STORE;
    lit.finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    d.attachments = {albedo, lit};
    FRG::FrameGraph::SubpassDesc gbuffer, lighting;
    gbuffer.colour = {0u};
    lighting.input = {0u};
    lighting.colour = {1u};
    d.subpasses = {gbuffer, lighting};
    d.dependencies = {
        // the albedo, written by the first subpass, before the lighting reads it
        {0u, 1u, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
         VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
         VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, true},
        // the lit picture, written by the second, before the copy after the render pass
        {1u, VK_SUBPASS_EXTERNAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
         VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT, false},
    };
    return d;
}
} // namespace deferred
