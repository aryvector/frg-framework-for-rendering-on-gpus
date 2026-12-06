// fixit 69a - the colleague's frame. Fix this file; leave main.cpp as it is.
// "Each frame's event commands, in the order they are recorded. The frame's command buffer is recorded once and
// submitted every frame. Event 0 splits the barrier on the shadow map; event 1 the barrier on the G-buffer."
#pragma once

#include <Sync/Events.hpp>

#include <vector>

namespace frame
{
inline std::vector<FRG::Sync::EventStep> EventSteps()
{
    using FRG::Sync::EventCommand;
    return {
        {EventCommand::Set, 0u, 0u},     // after the shadow pass
        {EventCommand::Set, 1u, 1u},     // after the G-buffer pass
        {EventCommand::Wait, 0u, 0u},    // before the lighting reads the shadow map
        {EventCommand::Wait, 1u, 1u},    // before the lighting reads the G-buffer
        {EventCommand::Reset, 0u, 0u},   // both ready for the next frame
        {EventCommand::Reset, 1u, 0u},
    };
}
} // namespace frame
