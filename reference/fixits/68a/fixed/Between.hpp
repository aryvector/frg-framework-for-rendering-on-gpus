// fixit 68a - the colleague's barrier. Fix this file; leave main.cpp as it is.
// "Between the two dispatches: the second must not start before the first has finished."
#pragma once

#include <FrameGraph/RenderGraph.hpp>

namespace colleague
{
inline FRG::FrameGraph::Barrier BetweenDispatches()
{
    return *FRG::FrameGraph::BarrierFor(FRG::FrameGraph::Usage::StorageWrite, FRG::FrameGraph::Usage::StorageRead);   // the stages, and the accesses
}
} // namespace colleague
