// fixit 65a - the colleague's frame. Fix this file; leave main.cpp as it is.
// "A forward frame: depth first, then the opaque objects, then the transparent ones blended over them, then the
// tonemap into the picture the frame keeps."
#pragma once

#include <FrameGraph/RenderGraph.hpp>

#include <vector>

namespace frame
{
constexpr uint32_t Depth = 0u;    // the depth buffer
constexpr uint32_t Colour = 1u;   // the scene's colour, before tonemapping
constexpr uint32_t Final = 2u;    // the picture the frame presents

inline std::vector<FRG::FrameGraph::PassDescription> ForwardFrame()
{
    using FRG::FrameGraph::Access;
    return {
        {"depth prepass", {{Depth, Access::Write}}},
        {"opaque",        {{Depth, Access::Read}, {Colour, Access::Write}}},
        {"transparent",   {{Depth, Access::Read}, {Colour, Access::ReadWrite}}},   // blended over the opaque objects: it reads them
        {"tonemap",       {{Colour, Access::Read}, {Final, Access::Write}}},
    };
}
} // namespace frame
