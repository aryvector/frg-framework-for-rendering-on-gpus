// A colleague's next event estimate, as in Lesson 140, on the CPU: a matte floor, albedo 0.5, under a square lamp, side
// 0.5, emission 8, at height 1, facing down. Nothing stands between them, so there is no shadow ray.
#pragma once

#include <cmath>
#include <cstdint>

namespace colleague
{

// Lesson 139's PCG: step the state, then permute it; a float from the top 24 bits.
inline uint32_t NextUint(uint32_t& s)
{
    s = s * 747796405u + 2891336453u;
    const uint32_t w = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u;
    return (w >> 22u) ^ w;
}
inline float NextFloat(uint32_t& s) { return float(NextUint(s) >> 8u) * (1.0f / 16777216.0f); }

constexpr float kPi = 3.14159265358979f;
constexpr float kAlbedo = 0.5f, kEmission = 8.0f;
constexpr float kHalf = 0.25f, kHeight = 1.0f;          // the lamp: x and z from -0.25 to 0.25 at y = 1
constexpr float kArea = 4.0f * kHalf * kHalf;

// One sample of the light the floor point (x, 0, z) sends up: a point on the lamp, uniform over its area, and
// f x L_e x cos(theta) x cos(theta') x area / d^2.
inline float NextEventSample(float x, float z, uint32_t& state)
{
    const float u = NextFloat(state);
    const float lx = -kHalf + 2.0f * kHalf * u;
    const float lz = -kHalf + 2.0f * kHalf * NextFloat(state);   // a number of its own: the whole square, not its diagonal
    const float dx = lx - x, dy = kHeight, dz = lz - z;
    const float d2 = dx * dx + dy * dy + dz * dz;
    const float cosTheta = dy / std::sqrt(d2);                // the floor's normal is +y
    const float cosThetaLamp = cosTheta;                        // the lamp's is -y: the same cosine
    return kAlbedo / kPi * kEmission * cosTheta * cosThetaLamp * kArea / d2;
}

} // namespace colleague
