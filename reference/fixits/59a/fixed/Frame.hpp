// fixit 59a - the colleague's code. Fix this file; leave main.cpp as it is.
// "The clear is the same every frame, so it is recorded once and submitted every frame: recording it again each frame
// would be wasted work."
#pragma once

#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>

// Records the frame's clear into cb, once, before the first frame: every word of target set to 0x600D.
inline FRG::Core::Result<void> RecordClear(FRG::Commands::CommandBuffer& cb, const FRG::Resources::Buffer& target)
{
    if (auto begun = cb.Begin(0u); !begun)                    // not ONE_TIME_SUBMIT: executable again after each run
        return begun;
    vkCmdFillBuffer(cb.Handle(), target.Handle(), 0u, VK_WHOLE_SIZE, 0x600Du);
    return cb.End();
}
