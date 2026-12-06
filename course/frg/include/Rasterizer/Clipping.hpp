/**
 * @file    Clipping.hpp
 * @brief   What happens to gl_Position before a primitive becomes pixels: which planes of the view volume a position is
 *          outside, a polygon clipped to the volume, the viewport transform to framebuffer coordinates and depth, depth
 *          clamping, a viewport turned upside down, and the rules a viewport must keep.
 * @details Design discussion: lessons/24-clipping-depth-clamp-and-the-viewport.html
 *
 *          These are the rules of the Vulkan specification's Fixed-Function Vertex Post-Processing chapter ("Primitive
 *          Clipping", "Coordinate Transformations", "Controlling the Viewport") and of depth clamping ("Depth Clamping
 *          and Range Adjustment"), written out so they can be tested and compared with what a GPU draws.
 */
#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace FRG::Rasterizer
{

/// A position in clip coordinates, as a vertex shader writes it to gl_Position.
struct ClipPosition final
{
    float x{0.0f};
    float y{0.0f};
    float z{0.0f};
    float w{1.0f};
};

/// A position after the divide by w and the viewport transform: x and y in pixels, z the depth.
struct FramebufferPosition final
{
    float x{0.0f};
    float y{0.0f};
    float z{0.0f};
};

/// The six planes of the view volume, one bit each, as OutsidePlanes reports them.
namespace ClipPlane
{
inline constexpr uint32_t MinusX = 1u << 0;   ///< x < -w: left of the screen
inline constexpr uint32_t PlusX  = 1u << 1;   ///< x > w: right of it
inline constexpr uint32_t MinusY = 1u << 2;   ///< y < -w: above it, with a viewport of positive height
inline constexpr uint32_t PlusY  = 1u << 3;   ///< y > w: below it, likewise
inline constexpr uint32_t Near   = 1u << 4;   ///< z < 0: nearer than the near plane
inline constexpr uint32_t Far    = 1u << 5;   ///< z > w: beyond the far plane
} // namespace ClipPlane

/**
 * @brief   The planes of the view volume -w <= x <= w, -w <= y <= w, 0 <= z <= w that @p p is outside, as ClipPlane bits;
 *          0 when it is inside. Without @p depthClip (depth clamp on), the near and far planes are not tested.
 */
[[nodiscard]] uint32_t OutsidePlanes(const ClipPosition& p, bool depthClip = true) noexcept;

/**
 * @brief   @p p divided by w and taken through @p viewport: x_f = (width / 2) x_d + x + width / 2, y_f likewise, and
 *          z_f = minDepth + (maxDepth - minDepth) z_d.
 * @warning Meaningful only for a position inside the view volume with w > 0: clip first. A position with w exactly 0 at
 *          x = y = z = 0 passes every plane of OutsidePlanes, and dividing by its w gives NaN.
 */
[[nodiscard]] FramebufferPosition ToFramebuffer(const ClipPosition& p, const VkViewport& viewport) noexcept;

/// @brief The depth @p depth clamped to the viewport's depth range, [min(minDepth, maxDepth), max(minDepth, maxDepth)],
///        as depth clamp does it.
[[nodiscard]] float ClampDepth(float depth, const VkViewport& viewport) noexcept;

/// @brief A viewport covering @p width by @p height pixels with y running up: y at the bottom edge (y = height), height
///        negative. Clip coordinates with y up, as OpenGL's are, then land the right way up.
[[nodiscard]] VkViewport FlippedViewport(float width, float height, float minDepth = 0.0f, float maxDepth = 1.0f) noexcept;

/**
 * @brief   @p polygon (its vertices in order) clipped to the view volume, one plane at a time: the vertices inside each
 *          plane kept, and a new vertex wherever an edge crosses it. Without @p depthClip, only the four side planes.
 * @return  The clipped polygon's vertices in order; empty if nothing of it is inside.
 */
[[nodiscard]] std::vector<ClipPosition> ClipPolygon(std::span<const ClipPosition> polygon, bool depthClip = true);

/**
 * @brief   What is wrong with @p viewport by Vulkan's rules for it (VkViewport's valid usage), against @p limits: one
 *          message each, naming the rule; empty when it is a valid viewport. Depth outside [0, 1] needs
 *          VK_EXT_depth_range_unrestricted, which the engine does not enable.
 */
[[nodiscard]] std::vector<std::string> ViewportProblems(const VkViewport& viewport, const VkPhysicalDeviceLimits& limits);

} // namespace FRG::Rasterizer