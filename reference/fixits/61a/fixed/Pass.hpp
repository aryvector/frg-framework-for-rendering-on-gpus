// fixit 61a - the colleague's code. Fix this file; leave main.cpp as it is.
// "The pass's secondaries are told the attachments they draw into: one colour attachment, the swapchain's format."
#pragma once

#include <Commands/Secondary.hpp>

#include <vulkan/vulkan.h>

// What the pass's secondaries are told, for a pass that draws into `target`, an image of format `targetFormat`.
inline FRG::Commands::InheritedRendering PassAttachments(VkFormat targetFormat)
{
    FRG::Commands::InheritedRendering rendering;
    rendering.colorFormats = {targetFormat};                             // the format of what this pass draws into
    return rendering;
}
