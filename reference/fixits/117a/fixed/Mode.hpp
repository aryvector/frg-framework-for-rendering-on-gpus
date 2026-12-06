// A colleague's frame decision for Lesson 117's sunflower: each frame, rebuild the head's bottom level (BUILD) or
// refit it (UPDATE). Their sixteen frames break the rule for a refit: the grown seeds are never built.
#pragma once

#include <cstdint>

namespace colleague
{

enum class Mode { Build, Update };

// The mode for a frame with this many seeds. builtSeeds remembers the seeds of the last build: 0 before the first.
inline Mode ModeFor(uint32_t seeds, uint32_t& builtSeeds)
{
    const bool grew = seeds != builtSeeds;
    if (grew) builtSeeds = seeds;
    return grew ? Mode::Build : Mode::Update;
}

} // namespace colleague
