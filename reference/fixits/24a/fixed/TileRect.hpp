// TileRect.hpp - a colleague's tile binner, from the renderer's CPU side: the pixels a triangle can touch, so that the
// triangle is handed only to the tiles of the screen it overlaps.
// Fixed: clipped to the view volume first, then each vertex of what is left onto the screen (Lesson 24, Step 3).
#pragma once
#include <Rasterizer/Clipping.hpp>
#include <algorithm>
#include <cmath>
#include <span>
#include <vector>

// Columns x0 to x1 and rows y0 to y1, both ends included; `empty` when there are none.
struct PixelRect
{
    bool empty{true};
    int x0{0}, y0{0}, x1{-1}, y1{-1};
};

// The pixels of `viewport` inside the box from (minX, minY) to (maxX, maxY), in framebuffer coordinates.
inline PixelRect BoxToPixels(float minX, float minY, float maxX, float maxY, const VkViewport& viewport)
{
    PixelRect r;
    r.x0 = std::max(int(std::floor(minX)), int(viewport.x));
    r.y0 = std::max(int(std::floor(minY)), int(viewport.y));
    r.x1 = std::min(int(std::floor(maxX)), int(viewport.x + viewport.width) - 1);
    r.y1 = std::min(int(std::floor(maxY)), int(viewport.y + viewport.height) - 1);
    r.empty = r.x0 > r.x1 || r.y0 > r.y1;
    return r;
}

// The pixels of `viewport` that the triangle with these clip positions (its vertices' gl_Position) can touch.
inline PixelRect PixelsTouched(std::span<const FRG::Rasterizer::ClipPosition> triangle, const VkViewport& viewport)
{
    const std::vector<FRG::Rasterizer::ClipPosition> clipped = FRG::Rasterizer::ClipPolygon(triangle);   // what is in front of the eye, w > 0
    if (clipped.empty()) return PixelRect{};
    float minX = 1e30f, minY = 1e30f, maxX = -1e30f, maxY = -1e30f;
    for (const FRG::Rasterizer::ClipPosition& p : clipped)
    {
        const FRG::Rasterizer::FramebufferPosition f = FRG::Rasterizer::ToFramebuffer(p, viewport);
        minX = std::min(minX, f.x); maxX = std::max(maxX, f.x);
        minY = std::min(minY, f.y); maxY = std::max(maxY, f.y);
    }
    return BoxToPixels(minX, minY, maxX, maxY, viewport);
}
