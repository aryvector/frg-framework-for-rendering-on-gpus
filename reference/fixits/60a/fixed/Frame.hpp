// fixit 60a - the colleague's code. Fix this file; leave main.cpp as it is.
// "At the start of each frame every pool is reset, so that no frame starts with stale commands."
#pragma once

#include <Commands/Command.hpp>
#include <Commands/CommandPoolSet.hpp>

#include <cstdint>
#include <vector>

// Called once at the start of each frame, before its threads record. `frame` counts up from 0.
inline FRG::Core::Result<void> BeginFrame(std::vector<FRG::Commands::CommandPool>& pools, const FRG::Commands::CommandPoolSet& set, uint64_t frame)
{
    // Only this frame's slot: the other slot's pools may hold buffers the GPU is still running.
    return FRG::Commands::ResetFramePools(pools, set, static_cast<uint32_t>(frame % set.Frames()));
}
