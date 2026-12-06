/**
 * @file    PathTracer.hpp
 * @brief   Path tracer scaffolding: a camera ray for each pixel, the bounce loop's arithmetic, an answer known in advance,
 *          and the plan of a frame.
 * @details Design discussion: lessons/134-path-tracer-scaffolding.html
 *
 * A path tracer is a loop. A ray leaves the camera; wherever it lands, the light that surface emits is added, scaled by
 * how much light has survived the path so far, its throughput; then the throughput is multiplied by what the surface
 * reflects, the ray bounces, and the loop goes round, until the ray escapes to the sky or the bounces run out. The
 * lessons after this one change where the next ray goes and how what it brings back is weighted; none of them changes
 * this loop.
 *
 * Random directions make a path tracer hard to test: a pixel differs from run to run. The furnace is the way out. Inside
 * a closed room whose every wall emits E and reflects a fraction a, every step of every path finds a wall like that,
 * whichever way it went, so a path brings back E + a E + a^2 E + ..., exactly, for every pixel. Measured on the course's
 * GPU: 256 x 128 at 64 samples and 4 bounces, all 16,384 furnace pixels equal to FurnaceRadiance to the last of 255
 * steps.
 *
 *   - CameraRay: the ray from a pinhole camera through a point of a pixel.
 *   - PathRadiance: what a path brings back, given what each of its steps found.
 *   - FurnaceRadiance: the furnace's exact answer.
 *   - PlanPathTracer: the most rays a frame traces, the bytes it accumulates into, its workgroups.
 */
#pragma once

#include <Pipelines/Compute.hpp>      // DispatchSize, DispatchFor: Lesson 55
#include <RayTracing/ShadowRays.hpp>   // Vec3: Lesson 129

#include <cstdint>
#include <span>

#include <vulkan/vulkan_core.h>

namespace FRG::PathTracing
{

/// A pinhole camera.
struct PathCamera final
{
    RayTracing::Vec3  position{0.0f, 0.0f, 0.0f};
    RayTracing::Vec3  forward{0.0f, 0.0f, -1.0f};   ///< unit length: where the image's centre looks
    RayTracing::Vec3  up{0.0f, 1.0f, 0.0f};         ///< unit length; need not be at right angles to forward
    float verticalFovDegrees{50.0f};    ///< from the top edge of the image to the bottom edge
};

/// A ray: where it starts, and a unit direction.
struct Ray final
{
    RayTracing::Vec3 origin{0.0f, 0.0f, 0.0f};
    RayTracing::Vec3 direction{0.0f, 0.0f, -1.0f};
};

/**
 * @brief   The ray from @p camera through a point of pixel (@p x, @p y) of an image @p extent in size. Row 0 is the top
 *          of the image, column 0 its left. (@p jitterX, @p jitterY), each from 0 to 1, is where in the pixel the ray
 *          passes: (0.5, 0.5) is its centre, (0, 0) its top left corner, (1, 1) its bottom right. The direction is
 *          unit length; the field of view is vertical, and the horizontal one follows from the width over the height.
 */
[[nodiscard]] Ray CameraRay(const PathCamera& camera, uint32_t x, uint32_t y, VkExtent2D extent,
                            float jitterX = 0.5f, float jitterY = 0.5f) noexcept;

/// What one step of a path found: a surface, with what it emits and reflects, or nothing.
struct Bounce final
{
    bool hit{false};
    RayTracing::Vec3 emission{0.0f, 0.0f, 0.0f};   ///< the light the surface gives off towards the ray
    RayTracing::Vec3 albedo{0.0f, 0.0f, 0.0f};     ///< the fraction it reflects, per channel, in [0, 1]
};

/**
 * @brief   What a path brings back, given what each of its @p steps found. Step 0 is what the camera ray found;
 *          @p maxBounces is how many times the path may bounce after it, so at most maxBounces + 1 steps count, and 0
 *          bounces is what the camera sees directly. A miss adds the throughput times @p sky and ends the path; a hit
 *          adds the throughput times its emission, then multiplies the throughput by its albedo, per channel. Steps
 *          after the first miss do not count.
 */
[[nodiscard]] RayTracing::Vec3 PathRadiance(std::span<const Bounce> steps, RayTracing::Vec3 sky, uint32_t maxBounces) noexcept;

/**
 * @brief   The furnace's answer: inside a closed room whose every wall emits @p emission and reflects @p albedo, what
 *          a path of @p maxBounces bounces brings back, E (1 - a^(n + 1)) / (1 - a) per channel for n bounces, and
 *          E (n + 1) where a is 1, at which the formula would divide 0 by 0.
 */
[[nodiscard]] RayTracing::Vec3 FurnaceRadiance(RayTracing::Vec3 emission, RayTracing::Vec3 albedo, uint32_t maxBounces) noexcept;

/// What a frame of path tracing costs and needs, before a resource is made.
struct PathTracerPlan final
{
    VkExtent2D   extent{0u, 0u};
    uint32_t     samplesPerPixel{1u};
    uint32_t     maxBounces{0u};
    uint64_t     maxRaysPerFrame{0u};     ///< every path running to its last bounce: the most a frame can trace
    uint64_t     accumulationBytes{0u};   ///< one RGBA32F texel a pixel, 16 bytes, for the running sums
    Pipelines::DispatchSize groups{};                ///< workgroups for one thread a pixel
};

/**
 * @brief   The plan for tracing @p extent at @p samplesPerPixel with at most @p maxBounces bounces, one thread a pixel
 *          in workgroups of @p local: the rays, width x height x samples x (maxBounces + 1), counted in 64 bits; the
 *          accumulation, 16 bytes a pixel; the groups, DispatchFor({width, height, 1}, local).
 */
[[nodiscard]] PathTracerPlan PlanPathTracer(VkExtent2D extent, uint32_t samplesPerPixel, uint32_t maxBounces,
                                            Pipelines::DispatchSize local) noexcept;

} // namespace FRG::PathTracing