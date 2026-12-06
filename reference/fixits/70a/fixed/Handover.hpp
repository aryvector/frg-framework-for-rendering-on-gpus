// fixit 70a - the colleague's hand-over. Fix this file; leave main.cpp as it is.
// "The compute work is submitted first and signals the timeline; the second submission waits for it, before it draws
// anything, so at the first stage a draw has."
#pragma once

#include <vulkan/vulkan.h>

namespace colleague
{
inline VkPipelineStageFlags2 SignalStage() { return VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT; }   // after the write
inline VkPipelineStageFlags2 WaitStage() { return VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT; }     // before the read: a dispatch reads it
} // namespace colleague
