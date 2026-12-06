// fixit 45a - the colleague's file. Fix this one.
// The frame is drawn in two renderings into one multisampled target, the sky first and then the window over it, and
// each rendering is resolved into the picture: "every rendering into a multisampled target is a resolving one, and
// MakeResolvingColorAttachment does all of it".
#pragma once
#include <Rasterizer/Multisample.hpp>

// The first rendering: the sky, cleared into every sample.
inline VkRenderingAttachmentInfo SkyAttachment(VkImageView samples, VkImageView picture, VkClearColorValue sky)
{
    return FRG::Rasterizer::MakeResolvingColorAttachment(samples, picture, sky);
}

// The second rendering: the window, drawn over the sky.
inline VkRenderingAttachmentInfo WindowAttachment(VkImageView samples, VkImageView picture)
{
    return FRG::Rasterizer::MakeResolvingColorAttachment(samples, picture, VkClearColorValue{});
}
