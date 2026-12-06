kind: debug
title: The spheres are cut to their boxes
whose: a colleague's boxes

A colleague's `Boxes.hpp` makes Lesson 122's box geometry: `BoxAround` gives the box around a sphere, as the six floats
of a `VkAabbPositionsKHR`. With its boxes in the bottom level, every sphere is cut down to its box. `main.cpp` asks
`BoxAround` for the lesson's three spheres, at their object-space centres (Lesson 122, Step 2), and passes when each box holds the six points of its sphere that lie
furthest along each axis: the centre less and plus the radius on x, y and z. It needs no engine. Fix `Boxes.hpp`; leave
`main.cpp` as it is.

@output
Every box is as wide as its sphere's radius, not its diameter, and all six of each sphere's furthest points lie outside it.

@hint1
Lesson 122, Step 4: the intersection shader runs only for a ray that enters a box. How far from its centre does a
sphere reach on each axis?

@hint2
A sphere reaches its radius from the centre on every side, so its box runs from the centre less the radius to the
centre plus the radius: as wide as the diameter. The colleague takes half the radius on each side, a box as wide as the
radius: the kind of mistake Step 4 measured, a box smaller than its sphere (there, 60 per cent of the radius). Rays
that miss the box never ask the shader.

@answer
```
    return {x - r, y - r, z - r, x + r, y + r, z + r};
```

Each box is now twice the radius wide, and the six points at the centre less and plus the radius on each axis lie on
its faces, inside it.
