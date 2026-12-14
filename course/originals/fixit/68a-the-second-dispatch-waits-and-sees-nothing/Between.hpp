// fixit 68a - the colleague's barrier. Fix this file; leave main.cpp as it is.
// "Between the two dispatches: the second must not start before the first has finished."
#pragma once

#include <FrameGraph/RenderGraph.hpp>

namespace colleague
{
inline FRG::FrameGraph::Barrier BetweenDispatches()
{
    return FRG::FrameGraph::Barrier{VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, 0u,     // the first dispatch finishes
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, 0u,     // before the second starts
                        VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL};
}
} // namespace colleague
