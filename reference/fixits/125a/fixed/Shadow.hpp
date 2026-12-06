// A colleague's CPU copy of Lesson 125's shadow test, for a test that predicts which shadow rays the shaft blocks. The
// rasteriser cuts the shaft where fract(objectPos.x x 10) < 0.5; the shadow must be cut by the same rule, at the same
// points. The arrow is drawn, and placed in the top level, scaled by 2 and moved 0.3 along x. The shadow's stripes come
// out where the arrow's are not.
#pragma once

#include <cmath>

namespace colleague
{

struct Model { float scale, moveX; };          // the arrow's model matrix, as far as x goes

inline float Fract(float v) { return v - std::floor(v); }

// Whether a shadow ray that crosses the shaft at world x is blocked: the stripe there is solid.
inline bool BlocksLight(const Model& model, float worldX)
{
    const float objectX = (worldX - model.moveX) / model.scale;   // back into the space the rasteriser cuts in
    return Fract(objectX * 10.f) >= 0.5f;
}

} // namespace colleague
