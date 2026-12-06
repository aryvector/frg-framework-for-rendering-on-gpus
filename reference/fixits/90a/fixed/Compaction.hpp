// A colleague's model, on the CPU, of their task shader's last step: the survivors written into the payload, and the
// count that EmitMeshTasksEXT launches. Mesh workgroup k then draws payload.meshlets[k]. Their tests use it to say
// which meshlets a frame draws.
#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace colleague
{

struct Payload
{
    std::array<uint32_t, 16> meshlets{};   // the GPU leaves unwritten slots as they were: 0 here
    uint32_t count = 0u;                    // what EmitMeshTasksEXT is given
};

// Invocation i of 16 keeps meshlet i when visible[i]. "Each survivor writes its own entry; the count is how many."
inline Payload Compact(const std::vector<bool>& visible)
{
    Payload p;
    for (uint32_t i = 0; i < 16u && i < visible.size(); ++i)
    {
        if (!visible[i]) continue;
        p.meshlets[p.count++] = i;   // the next slot: atomicAdd on the count, on the GPU
    }
    return p;
}

} // namespace colleague
