kind: debug
title: A click on the seam picks two triangles
whose: a colleague's code

A colleague's `TrianglesUnder`, in `Picking.hpp`, is the level editor's mouse picking: it finds the triangles under the
cursor, "the ones the GPU drew there", so that a click selects what the user sees. Users report that a click on the
line between two triangles selects both, and that a click exactly on the right edge of a mesh selects a triangle the
screen does not show there. `main.cpp` gives the picking Lesson 25's square of two triangles and four clicks at pixel
centres, each with the triangle the course's GPU drew there (Lesson 25, Step 4). It builds on your Lesson 25, so FixIt
runs it only once `TestEngine.bat 25` has passed. Fix `Picking.hpp`; leave `main.cpp` as it is.

@output
The clicks inside the upper triangle and on its left edge are right. The click on the long edge, which both triangles
share, picks both, where the GPU drew only the lower one. The click on the lower triangle's right edge picks it, where
the GPU drew nothing at all.

@hint1
Lesson 25, Step 4: a centre exactly on an edge. How many of two triangles sharing an edge may cover it, and what does
"inside or on every edge" give for one?

@hint2
"0 or more on every edge" counts a centre on an edge as covered by every triangle that has the edge: both, on a shared
one, and the triangle alone on its own right edge, which the course's GPU leaves unlit. The rule the GPU uses for those
centres is the top-left rule, and your Lesson 25 already has it, with the vertices snapped as the GPU snaps them.

@answer
```
inline std::vector<size_t> TrianglesUnder(std::span<const Triangle> mesh, float x, float y)
{
    std::vector<size_t> hits;
    for (size_t i = 0; i < mesh.size(); ++i)
        if (FRG::Rasterizer::TopLeftCovers(mesh[i], x, y))
            hits.push_back(i);
    return hits;
}
```

`TopLeftCovers` (Lesson 25, Step 15) gives a centre on a shared edge to exactly one of the two triangles, and leaves a
centre on a right or bottom edge to the triangle beyond it, as the course's GPU does: every click now picks what was
drawn there. It also snaps the positions to the subpixel grid, as the GPU does, so a vertex a hair off a centre behaves
the same in both. A picker meant to match another GPU must use that GPU's rule for a centre on an edge; Vulkan asks
only that exactly one of the two triangles covers it.
