// fixit 42a - the colleague's texture table: as many slots as there are textures, "and not one more".
#pragma once
#include <Descriptors/BindlessTable.hpp>

// A bindless table for `live` textures at a time, of which `replacedPerFrame` are swapped for new ones every frame,
// in a program that runs `framesInFlight` frames in flight.
inline FRG::Core::Result<FRG::Descriptors::BindlessTable> MakeTextureTable(const FRG::Devices::Device& device, uint32_t live, uint32_t replacedPerFrame,
                                                        uint32_t framesInFlight)
{
    // A removed texture's slot waits framesInFlight frames (Lesson 41), and every frame removes replacedPerFrame more.
    return FRG::Descriptors::BindlessTable::Create(device, live + replacedPerFrame * framesInFlight, framesInFlight);
}
