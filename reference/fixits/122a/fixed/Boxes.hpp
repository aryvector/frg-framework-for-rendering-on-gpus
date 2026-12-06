// A colleague's helper for Lesson 122's box geometry: the box around a sphere, as the six floats of a
// VkAabbPositionsKHR. With these boxes in the bottom level, every sphere is cut down to its box.
#pragma once

namespace colleague
{

struct Box { float minX, minY, minZ, maxX, maxY, maxZ; };

// The smallest box that holds the sphere of centre (x, y, z) and radius r.
inline Box BoxAround(float x, float y, float z, float r)
{
    return {x - r, y - r, z - r, x + r, y + r, z + r};
}

} // namespace colleague
