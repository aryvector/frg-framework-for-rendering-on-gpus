// A colleague's particles: C++ writes them, a compute shader moves them. The shader declares, in a std430 block,
//
//     struct Particle { vec3 position; vec3 velocity; float life; };
//     layout(std430, set = 0, binding = 0) buffer Particles { Particle particles[]; };
//
// and this is the C++ side: "the same three members, in the same order".
#pragma once

#include <cstdint>
#include <vector>

namespace colleague
{

struct Particle
{
    float position[3];
    float pad0;          // the shader starts a vec3 on a multiple of 16
    float velocity[3];
    float life;          // fills velocity's fourth slot, at 28
};

// n particles in a row, particle i at (i, 0, 0), moving up at 1 + i, living 10 + i seconds.
inline std::vector<Particle> MakeParticles(uint32_t n)
{
    std::vector<Particle> out(n);
    for (uint32_t i = 0; i < n; ++i)
        out[i] = Particle{{float(i), 0.0f, 0.0f}, 0.0f, {0.0f, 1.0f + float(i), 0.0f}, 10.0f + float(i)};
    return out;
}

} // namespace colleague
