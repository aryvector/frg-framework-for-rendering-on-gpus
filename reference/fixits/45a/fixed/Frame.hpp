// fixit 45a - the colleague's file. Fix this one.
// The frame is drawn in two renderings into one multisampled target, the sky first and then the window over it, and
// each rendering is resolved into the picture: "every rendering into a multisampled target is a resolving one, and
// MakeResolvingColorAttachment does all of it".
#pragma once
#include <Rasterizer/Multisample.hpp>

// The first rendering: the sky, cleared into every sample. Its samples are kept for the second rendering, and nothing
// is resolved yet: the picture is made once, at the end.
inline VkRenderingAttachmentInfo SkyAttachment(VkImageView samples, VkImageView picture, VkClearColorValue sky)
{
    VkRenderingAttachmentInfo a = FRG::Rasterizer::MakeResolvingColorAttachment(samples, picture, sky);
    a.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    a.resolveMode = VK_RESOLVE_MODE_NONE;
    a.resolveImageView = VK_NULL_HANDLE;
    return a;
}

// The second rendering: the window, drawn over the sky, so it starts from the samples the first one kept.
inline VkRenderingAttachmentInfo WindowAttachment(VkImageView samples, VkImageView picture)
{
    VkRenderingAttachmentInfo a = FRG::Rasterizer::MakeResolvingColorAttachment(samples, picture, VkClearColorValue{});
    a.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
    return a;
}
