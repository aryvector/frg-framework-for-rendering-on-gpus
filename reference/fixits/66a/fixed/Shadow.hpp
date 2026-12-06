// fixit 66a - the colleague's shadow pass. Fix this file; leave main.cpp as it is.
// "The shadow pass renders the shadow map; the debug view then copies it out. Every barrier comes from the usage
// table, so this says what each step does with the map."
#pragma once

#include <FrameGraph/RenderGraph.hpp>

namespace shadow
{
inline FRG::FrameGraph::Usage DrawnAs() { return FRG::FrameGraph::Usage::DepthAttachment; }    // what the shadow pass does with the map: depth
inline FRG::FrameGraph::Usage ReadAs() { return FRG::FrameGraph::Usage::TransferSource; }      // what the debug view does with it
} // namespace shadow
