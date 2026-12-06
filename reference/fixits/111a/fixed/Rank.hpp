// A colleague's CPU copy of Lesson 111's rank, for a test that predicts the sorted list: "the objects that come before
// me: smaller keys, and equal keys up to my own index". Every object lands one slot late, and slot 0 is empty.
#pragma once

#include <cstdint>
#include <vector>

namespace colleague
{

struct Object { uint32_t visible, material, mesh; };

inline uint32_t Key(const Object& o) { return (o.material << 8) | o.mesh; }

// Object o's slot in the sorted list of the visible objects.
inline uint32_t Rank(const std::vector<Object>& objects, uint32_t o)
{
    uint32_t rank = 0u;
    for (uint32_t k = 0; k < objects.size(); ++k)
    {
        if (!objects[k].visible) continue;
        if (Key(objects[k]) < Key(objects[o]) || (Key(objects[k]) == Key(objects[o]) && k < o)) ++rank;   // before me: not me
    }
    return rank;
}

} // namespace colleague
