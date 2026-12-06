// A colleague's reprojection step on the CPU, as Lesson 147's shader does it: a point projected into last frame's
// image lands at a position in pixels, pixel centres whole numbers; the nearest pixel, and whether it is in the image.
#pragma once

namespace colleague
{

// The nearest pixel to position p along one axis: round half up.
inline int NearestPixel(float p) { return int(p + 0.5f); }

// Whether the nearest pixel to p is one of the image's size pixels, 0 to size - 1.
inline bool OnScreen(float p, int size)
{
    const int n = NearestPixel(p);
    return n >= 0 && n < size;
}

} // namespace colleague
