/**
 * @file    Rasterization.hpp
 * @brief   Which samples a triangle covers: framebuffer positions snapped to the subpixel grid, the edge function that
 *          tells a sample's side of an edge exactly, a sample inside, outside or on an edge, the top-left rule that
 *          settles a sample on an edge, and the standard sample locations. Then depth bias: a triangle's depth slope,
 *          the smallest depth difference a depth format keeps, and the bias Vulkan adds.
 * @details Design discussion: lessons/25-rasterisation-rules-sample-locations-and-depth-bias.html
 *
 *          These are the rules of the Vulkan specification's Rasterization chapter ("Basic Polygon Rasterization",
 *          "Sample Locations", "Depth Bias Computation"), written out so they can be tested and compared with what a
 *          GPU draws. Coordinates are framebuffer coordinates: pixel (x, y) covers [x, x + 1) by [y, y + 1), y runs
 *          down the screen, and the pixel's centre is (x + 0.5, y + 0.5).
 */
#pragma once

#include <Rasterizer/Clipping.hpp>

#include <vulkan/vulkan.h>

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace FRG::Rasterizer
{

/// A framebuffer position on the subpixel grid: x and y in steps of 1 / 2^bits of a pixel, as whole numbers. With 8 bits,
/// x = 640 is 2.5 pixels.
struct SubpixelPosition final
{
    int64_t x{0};
    int64_t y{0};
};

/**
 * @brief   (@p x, @p y) rounded to the nearest point of a grid of 2^@p bits steps a pixel: what a GPU keeps of a
 *          vertex's framebuffer position (VkPhysicalDeviceLimits::subPixelPrecisionBits; Vulkan asks for at least 4,
 *          its Roadmap 2026 profile, VP_KHR_roadmap_2026 in the 1.4.357 SDK's VP_KHR_roadmap.json, for 8).
 * @note    A value exactly half-way between two grid points goes to the even one here (std::llrint, in the default
 *          rounding mode). The course's GPU took the lower, even step for the one half-way value Lesson 25 measured,
 *          which cannot tell "to even" from "down"; the specification says only how many bits are kept.
 */
[[nodiscard]] SubpixelPosition SnapToSubpixel(float x, float y, uint32_t bits) noexcept;

/**
 * @brief   (b.x - a.x)(p.y - a.y) - (b.y - a.y)(p.x - a.x), in whole numbers and so exact: 0 when @p p is on the line
 *          through @p a and @p b, positive on one side of it and negative on the other. With y down the screen, it is
 *          positive when a, b, p run clockwise on the screen.
 */
[[nodiscard]] int64_t EdgeFunction(SubpixelPosition a, SubpixelPosition b, SubpixelPosition p) noexcept;

/// Where a sample lies against a triangle: inside it, outside it, or exactly on one of its edges, where the specification
/// asks only that exactly one of two triangles sharing that edge covers it.
enum class SampleCoverage { Outside, Inside, OnEdge };

/**
 * @brief   Where the sample at (@p x, @p y) lies against @p triangle, with the triangle's vertices and the sample snapped
 *          to the grid of @p bits first, and either winding: Inside when it is strictly inside every edge, OnEdge when
 *          it is on at least one edge and inside the others, Outside otherwise.
 * @return  Outside for every sample of a triangle of no area, which covers nothing.
 */
[[nodiscard]] SampleCoverage ClassifySample(const std::array<FramebufferPosition, 3>& triangle, float x, float y,
                                            uint32_t bits = 8u) noexcept;

/**
 * @brief   Whether the edge from @p from to @p to, of a triangle whose vertices run clockwise on the screen, is a top
 *          edge (level, with the triangle below it: it runs to the right) or a left edge (the triangle to its right: it
 *          runs up the screen).
 */
[[nodiscard]] bool IsTopLeftEdge(SubpixelPosition from, SubpixelPosition to) noexcept;

/**
 * @brief   Whether @p triangle covers the sample at (@p x, @p y) under the top-left rule: a sample inside it is
 *          covered, one outside it is not, and one on an edge is covered only if every edge it is on is a top or left
 *          edge. Two triangles sharing an edge have it in opposite directions, so exactly one of them covers a sample on
 *          it, which is what Vulkan asks. Either winding: a counter-clockwise triangle is turned round first.
 * @note    The top-left rule is one rule that meets Vulkan's; Direct3D's documentation describes it, and the course's GPU
 *          follows it, but a Vulkan GPU may settle a sample on an edge another way.
 */
[[nodiscard]] bool TopLeftCovers(const std::array<FramebufferPosition, 3>& triangle, float x, float y,
                                 uint32_t bits = 8u) noexcept;

/// A sample's position in its pixel: (0, 0) the top-left corner, (1, 1) the bottom-right.
struct SampleLocation final
{
    float x{0.5f};
    float y{0.5f};
};

/**
 * @brief   Where the samples of a pixel are with @p samples per pixel, sample 0 first, from the specification's table of
 *          standard sample locations, which a GPU uses when VkPhysicalDeviceLimits::standardSampleLocations is VK_TRUE.
 * @return  Empty for 32 and 64 samples, which have no standard locations, and for a value that is not one sample count.
 */
[[nodiscard]] std::span<const SampleLocation> StandardSampleLocations(VkSampleCountFlagBits samples) noexcept;

/// How fast a triangle's depth changes across the screen: dz/dx and dz/dy, in depth per pixel.
struct DepthSlope final
{
    float dzdx{0.0f};
    float dzdy{0.0f};
};

/**
 * @brief   The depth slope of the plane through @p triangle's three framebuffer positions.
 * @return  Nothing for a triangle of no area, which has no plane.
 */
[[nodiscard]] std::optional<DepthSlope> DepthSlopeOf(const std::array<FramebufferPosition, 3>& triangle) noexcept;

/**
 * @brief   The maximum depth slope m that depth bias scales: sqrt(dzdx^2 + dzdy^2), or, with @p approximate, the
 *          approximation Vulkan allows, max(|dzdx|, |dzdy|).
 */
[[nodiscard]] float MaxDepthSlope(const DepthSlope& slope, bool approximate = false) noexcept;

/**
 * @brief   r, the smallest difference in depth that @p format keeps apart, which depthBiasConstantFactor counts in.
 *          A fixed-point format of n bits: 2^-n, the same at every depth (D16_UNORM 2^-16; X8_D24_UNORM_PACK32 and
 *          D24_UNORM_S8_UINT 2^-24). A floating-point format (D32_SFLOAT, D32_SFLOAT_S8_UINT): 2^(e - 23), where e is the
 *          exponent of @p maxDepth, the largest depth of the triangle (0.5 and 0.9 have e = -1, so 2^-24).
 * @note    For a fixed-point format Vulkan lets a GPU use an r of up to 2 x 2^-n; 2^-n is the value it must use when
 *          VK_EXT_depth_bias_control's depthBiasExact asks for it, and the value returned here.
 * @return  0 for a format with no depth, and for a floating-point format when @p maxDepth is not a normal number: 0,
 *          infinity and NaN have no exponent to take, and a denormal's r would round to 0 anyway.
 */
[[nodiscard]] float MinimumResolvableDifference(VkFormat format, float maxDepth) noexcept;

/**
 * @brief   The depth bias Vulkan adds to every fragment of a triangle: @p maxSlope x @p slopeFactor + @p r x
 *          @p constantFactor, then clamped by @p clamp: left as it is when @p clamp is 0 (or NaN), at most @p clamp when
 *          it is above 0, at least @p clamp when it is below.
 */
[[nodiscard]] float DepthBias(float maxSlope, float r, float constantFactor, float slopeFactor, float clamp) noexcept;

} // namespace FRG::Rasterizer