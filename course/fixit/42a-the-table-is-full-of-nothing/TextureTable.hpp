// fixit 42a - the colleague's texture table: as many slots as there are textures, "and not one more".
#pragma once
#include <Descriptors/BindlessTable.hpp>

// A bindless table for `live` textures at a time, of which `replacedPerFrame` are swapped for new ones every frame,
// in a program that runs `framesInFlight` frames in flight.
inline FRG::Core::Result<FRG::Descriptors::BindlessTable> MakeTextureTable(const FRG::Devices::Device& device, uint32_t live, uint32_t replacedPerFrame,
                                                        uint32_t framesInFlight)
{
    (void)replacedPerFrame;
    // "A removed texture's slot is free again for the one that replaces it, so the table holds what is live."
    return FRG::Descriptors::BindlessTable::Create(device, live, framesInFlight);
}
