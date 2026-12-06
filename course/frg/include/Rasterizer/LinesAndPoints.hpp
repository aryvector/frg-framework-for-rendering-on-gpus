/**
 * @file    LinesAndPoints.hpp
 * @brief   How points and lines become pixels: the square a point covers and the sprite coordinate across it, the pixels
 *          a Bresenham line produces and how far a GPU may stray from them, the width a Bresenham line is drawn at, and
 *          which fragments a line stipple keeps.
 * @details Design discussion: lessons/23-lines-points-and-polygon-mode.html
 *
 *          These are the rules of the Vulkan specification's Rasterization chapter ("Points", "Line Segments",
 *          "Bresenham Line Segment Rasterization", "Line Stipple"), written out so they can be tested and compared with
 *          what a GPU draws. Coordinates are framebuffer coordinates: pixel (x, y) covers [x, x + 1) by [y, y + 1), and
 *          its centre is (x + 0.5, y + 0.5).
 */
#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace FRG::Rasterizer
{

/// Where a sample lies against the square of a point: inside it, outside it, or exactly on one of its edges, where the
/// specification does not say whether it is covered.
enum class PointCoverage { Outside, Inside, OnEdge };

/// gl_PointCoord: s from 0 at the point's left edge to 1 at its right, t from 0 at its top to 1 at its bottom.
struct PointCoordinate final
{
    float s{0.0f};
    float t{0.0f};
};

/**
 * @brief   Whether the sample at (@p x, @p y) lies in the square of side @p size centred on the point at
 *          (@p pointX, @p pointY).
 * @return  Inside when strictly inside the square, Outside when beyond half a side from the point in x or in y, and
 *          OnEdge exactly on the boundary, which the specification leaves to the GPU.
 */
[[nodiscard]] PointCoverage PointCovers(float x, float y, float pointX, float pointY, float size) noexcept;

/// @brief The point sprite coordinate at (@p x, @p y) of the point at (@p pointX, @p pointY) of side @p size:
///        s = 1/2 + (x - pointX) / size, t = 1/2 + (y - pointY) / size.
[[nodiscard]] PointCoordinate PointCoord(float x, float y, float pointX, float pointY, float size) noexcept;

/// A pixel, by its column and row.
struct Pixel final
{
    int32_t x{0};
    int32_t y{0};
    bool operator==(const Pixel&) const = default;
};

/**
 * @brief   The pixels the specification's diamond-exit rule produces for a line from the centre of pixel @p from to the
 *          centre of pixel @p to, in the order they are produced: one per column for a line whose slope is between -1
 *          and 1 (x-major), one per row otherwise, and never @p to itself, so that joined lines share no pixel.
 * @par What must hold
 * One pixel at each step along the major axis, from @p from towards @p to, @p to left out. At each step the minor
 * coordinate is the line's, rounded to the nearest pixel. A line that passes exactly between two pixels (a tie) is
 * decided as the specification's perturbation decides it: for an x-major line, the larger y if the slope is positive
 * and the smaller if it is negative; for a y-major line, the smaller x.
 */
[[nodiscard]] std::vector<Pixel> BresenhamLine(Pixel from, Pixel to);

/**
 * @brief   What is wrong with @p drawn, the pixels a GPU produced for the line from @p from to @p to, by the rules the
 *          specification gives any algorithm other than its own: every pixel within one unit, in x and in y, of a
 *          pixel of the diamond-exit rule's line; a count within one of the rule's; never two pixels in one column (one
 *          row, for a y-major line). The fourth rule, that joined lines share no pixel, needs two lines to check.
 * @return  A message for each break: each pixel too far, each pair of pixels in one column (row), and a count out by
 *          more than one; empty when @p drawn is a line the specification allows.
 */
[[nodiscard]] std::vector<std::string> CheckBresenhamLine(Pixel from, Pixel to, std::span<const Pixel> drawn);

/// @brief The width, in pixels, at which a Bresenham line of @p lineWidth is drawn: rounded to the nearest whole number,
///        clamped to the device's lineWidthRange (both ends rounded), and never below 1.
[[nodiscard]] uint32_t BresenhamWidth(float lineWidth, float rangeMin, float rangeMax) noexcept;

/// @brief Whether a line stipple of @p pattern, each bit used @p factor times, keeps the fragment its stipple counter
///        numbers @p counter: bit (counter / factor) mod 16 of the pattern. A factor outside 1 to 256, which Vulkan does
///        not allow, keeps nothing.
[[nodiscard]] bool StippleKeeps(uint16_t pattern, uint32_t factor, uint32_t counter) noexcept;

} // namespace FRG::Rasterizer