// fixit 55a - the colleague's file. Fix this one.
// "How many workgroups a picture needs": the brighten shader works on 8 x 8 pixels a group, so a picture of
// width x height needs width / 8 by height / 8 groups.
#pragma once
#include <Pipelines/Compute.hpp>

#include <cstdint>

inline FRG::Pipelines::DispatchSize GroupsFor(uint32_t width, uint32_t height)
{
    return FRG::Pipelines::DispatchSize{width / 8u, height / 8u, 1u};
}
