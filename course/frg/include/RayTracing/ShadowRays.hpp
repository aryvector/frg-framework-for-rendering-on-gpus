/**
 * @file    ShadowRays.hpp
 * @brief   Traced shadow integration: shadow rays that start off their surface at any distance from the origin.
 * @details Design discussion: lessons/129-traced-shadow-integration.html
 *
 * A shadow ray starts on a surface and must not hit that surface again. Floats are spaced further apart the larger
 * they are: one step is 0.00012 at 1,024, 0.002 at 16,384 and 0.0078 at 65,536, so a point computed on a triangle far
 * from the origin can lie a little behind it, and a fixed tmin such as 0.001 no longer clears it. Measured on the CPU
 * in plain float, 20,000 rays a magnitude leaving a triangle about 1 across: from the computed point with tmin 0.001,
 * 0.21% of them hit their own triangle again at 1,024, 20.79% at 16,384 and 41.05% at 65,536; from OffsetRayOrigin
 * with tmin 0, none. On the course's GPU, at 65,536 the fixed tmin put every pixel of a floor in shadow.
 *
 * OffsetRayOrigin is Wächter and Binder's method, "A Fast and Robust Method for Avoiding Self-Intersection", Ray
 * Tracing Gems (2019), chapter 6, with its published constants: each coordinate moves along the normal by a number of
 * float steps, so the move grows with the coordinate; below 1/32, where float steps are tiny, by a small fixed amount.
 * The cost is the lift: on the course's GPU, an arrow 0.1 above a floor at 16,384 cast no shadow from the offset
 * origin, which lay 0.25 above the floor. OffsetLift and LargestMagnitudeFor say how far a scene may reach before its
 * coordinates must be taken relative to the camera; relative to the camera, at 65,536, the shadow was the one at the
 * origin, pixel for pixel.
 */
#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace FRG::RayTracing
{

using Vec3 = std::array<float, 3>;

/// Below this magnitude a coordinate is offset by a fixed amount; above, by float steps.
inline constexpr float kOffsetOrigin = 1.0f / 32.0f;
/// The fixed offset near the origin, per unit of the normal.
inline constexpr float kOffsetFloatScale = 1.0f / 65536.0f;
/// Float steps per unit of the normal, elsewhere.
inline constexpr float kOffsetIntScale = 256.0f;

/**
 * @brief   @p p moved off its surface along the unit normal @p n. Each coordinate moves by int(kOffsetIntScale x n)
 *          steps of its float's bit pattern, which is away from zero when n points away from zero; or, where its
 *          magnitude is under kOffsetOrigin, by kOffsetFloatScale x n. Start rays here with tmin 0.
 */
[[nodiscard]] Vec3 OffsetRayOrigin(Vec3 p, Vec3 n) noexcept;

/**
 * @brief   How far OffsetRayOrigin moves a coordinate of magnitude @p magnitude along a normal component of 1, away
 *          from zero, in world units: kOffsetFloatScale under kOffsetOrigin; otherwise the distance of 256 float steps
 *          up from the magnitude, which grows where the steps cross a power of two: 0.03125 at 1,024, 0.115 at
 *          4,095.99, 0.125 at 4,096, 0.5 at 16,384, 2 at 65,536. Anything nearer the surface than this no longer
 *          shadows it.
 */
[[nodiscard]] float OffsetLift(float magnitude) noexcept;

/**
 * @brief   The largest power of two P such that every coordinate of magnitude under P lifts less than @p gap, the
 *          smallest distance at which an occluder must still cast a shadow: 2,048 for a gap of 0.1, 16,384 for 0.5,
 *          65,536 for 2; at most 2^100, where the doubling stops (a chosen cap: from 1e30 on it doubles no more).
 *          Zero if kOffsetFloatScale is not under the gap, a NaN gap among them. Beyond it, take coordinates
 *          relative to the camera, so they stay small.
 */
[[nodiscard]] float LargestMagnitudeFor(float gap) noexcept;

/// A shadow ray: trace from origin along direction, over [tmin, tmax].
struct ShadowRay final
{
    Vec3  origin{};
    Vec3  direction{};
    float tmin{0.0f};
    float tmax{0.0f};
};

/**
 * @brief   The ray from @p p, on a surface with unit normal @p n, towards @p light: its origin offset to the light's
 *          side of the surface (the normal flipped when the light is behind it); its direction, from that origin to
 *          the light, normalised, or the normal if the light is at the origin; tmin 0; and tmax the distance times
 *          (1 - 1e-4), just short of the light, so geometry at the light itself does not count.
 */
[[nodiscard]] ShadowRay MakeShadowRay(Vec3 p, Vec3 n, Vec3 light) noexcept;

/// A light a shadow ray could be traced towards.
struct LightCandidate final
{
    Vec3  position{};
    float intensity{1.0f};
};

/**
 * @brief   Which lights get a traced shadow at @p point, when only @p budget rays can be afforded: the indices of
 *          those with the largest intensity / distance squared, largest first, equal ones in index order. A light at
 *          the point itself counts as the largest, whatever its intensity.
 */
[[nodiscard]] std::vector<uint32_t> ChooseShadowedLights(const std::vector<LightCandidate>& lights,
                                                         Vec3 point, uint32_t budget);

} // namespace FRG::RayTracing