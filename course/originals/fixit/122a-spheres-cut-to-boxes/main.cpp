// fixit 122a - "The spheres are cut to their boxes." Run it, read what it reports, and fix Boxes.hpp; leave main.cpp as it
// is. main.cpp asks the colleague's BoxAround for Lesson 122's three spheres, at their object-space centres, and passes
// when each box holds the six points of its sphere that lie furthest along each axis: the centre less and plus the
// radius on x, y and z.
#include "Boxes.hpp"

#include <cstdio>
#include <initializer_list>

int main()
{
    const float spheres[3][4] = {{-0.45f, 0.35f, 0.5f, 0.28f}, {0.45f, 0.35f, 0.5f, 0.28f}, {0.f, -0.40f, 0.5f, 0.33f}};
    int outside = 0;
    for (int k = 0; k < 3; ++k)
    {
        const float x = spheres[k][0], y = spheres[k][1], z = spheres[k][2], r = spheres[k][3];
        const colleague::Box b = colleague::BoxAround(x, y, z, r);
        int out = 0;
        for (int axis = 0; axis < 3; ++axis)
            for (float side : {-1.f, 1.f})
            {
                const float p[3] = {x + (axis == 0 ? side * r : 0.f), y + (axis == 1 ? side * r : 0.f), z + (axis == 2 ? side * r : 0.f)};
                out += !(p[0] >= b.minX && p[0] <= b.maxX && p[1] >= b.minY && p[1] <= b.maxY && p[2] >= b.minZ && p[2] <= b.maxZ);
            }
        std::printf("sphere %d, radius %.2f: box %.2f wide; of its six furthest points, %d outside\n", k, r, b.maxX - b.minX, out);
        outside += out;
    }
    if (outside == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d points of the spheres lie outside their boxes\n", outside);
    return 1;
}
