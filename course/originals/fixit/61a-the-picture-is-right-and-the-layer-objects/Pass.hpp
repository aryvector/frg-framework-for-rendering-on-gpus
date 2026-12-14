// fixit 61a - the colleague's code. Fix this file; leave main.cpp as it is.
// "The pass's secondaries are told the attachments they draw into: one colour attachment, the swapchain's format."
#pragma once

#include <Commands/Secondary.hpp>

#include <vulkan/vulkan.h>

// What the pass's secondaries are told, for a pass that draws into `target`, an image of format `targetFormat`.
inline FRG::Commands::InheritedRendering PassAttachments(VkFormat targetFormat)
{
    (void)targetFormat;
    FRG::Commands::InheritedRendering rendering;
    rendering.colorFormats = {VK_FORMAT_B8G8R8A8_UNORM};                  // the swapchain's format, on most desktops
    return rendering;
}
