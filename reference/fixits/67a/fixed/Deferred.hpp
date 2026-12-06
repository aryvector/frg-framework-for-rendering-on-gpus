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
    d.dependencies = FRG::FrameGraph::DeriveDependencies(d, FRG::FrameGraph::Usage::TransferSource);   // worked out, not written: Lesson 67
    return d;
}
} // namespace deferred
