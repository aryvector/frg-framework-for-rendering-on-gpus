kind: debug
title: The tile binner loses a triangle
whose: a colleague's code

A colleague's `PixelsTouched`, in `TileRect.hpp`, is the renderer's tile binner: before a triangle is drawn, it works
out which pixels the triangle can touch, so that the triangle is handed only to the tiles of the screen it overlaps.
Players report that the ground vanishes from the bottom of the screen when the camera looks down. `main.cpp` gives the
binner three triangles: one on the screen, Lesson 24's triangle with a vertex behind the eye (Step 3), and one wholly
behind the eye. It builds on your Lesson 24, so FixIt runs it only once `TestEngine.bat 24` has passed. Fix
`TileRect.hpp`; leave `main.cpp` as it is.

@output
The triangle on the screen is binned right. The one with a vertex behind the eye is binned to rows 0 to 4 and columns
4 to 12: the GPU draws none of it in rows 0 to 3, and most of it in rows 5 to 15 and across every column, which the
binner leaves out. That is the ground that vanishes. The one wholly behind the eye, which the GPU does not draw at all,
is binned to the middle of the screen, where it costs time for nothing.

@hint1
Lesson 24, Step 3: what happens to a vertex with w below 0 if it is divided by w before anything else is done to it?
Which of the three triangles has such a vertex?

@hint2
`ToFramebuffer` divides by w, and its header says it is meaningful only for a position inside the view volume: clip
first. Dividing (0, 2, -0.5, -1) by its w puts it at y = -2, above the screen, when the triangle runs down. Your Lesson
24 already has the function that keeps only what is in front of the eye.

@answer
```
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
```

With `#include <vector>` added. `ClipPolygon` (Lesson 24, Step 13) cuts the triangle to the view volume while w is
still positive, so every vertex it returns can be divided by its w; a triangle wholly behind the eye comes back empty,
and is binned nowhere. The box round the clipped polygon is the box round what the GPU draws. Dividing first is the
mistake Lesson 24 warns of: it is right for every triangle in front of the camera, which is why the binner passed every
test until the camera looked down.
