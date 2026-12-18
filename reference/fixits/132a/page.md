kind: debug
title: The shadow ray starts on the facet after all
whose: a colleague's shift

A colleague's `Shift.hpp` is a CPU copy of Lesson 132's Hanika shift: a point on a flat triangle moved towards the
round surface its vertex normals describe, by lifting it onto each vertex's tangent plane where it lies below it and
blending the three by the barycentrics. `main.cpp` takes one triangle of Lesson 132's 224, on the unit sphere, shifts
three points on it, and passes when each moves out towards the sphere and ends no further outside it than it was inside.
It needs no engine. Fix `Shift.hpp`; leave `main.cpp` as it is.

@output
Every point comes back where it was on the facet: the triangle's centre, for one, is 0.96752 from the sphere's centre before and after.

@hint1
Lesson 132, Step 2: which points does the shift move, those below a vertex's tangent plane or those above it?

@hint2
`t` runs from the vertex to the point, so `Dot(t, normal[v])` is negative for a point below the vertex's tangent plane.
The colleague keeps only a positive one, `max(..., 0)`, so the points below, which are all the facet's points, are not
moved. Keep the negative part, `min(..., 0)`, and subtracting it lifts the point onto the plane.

@answer
```
        const float below = std::min(Dot(t, normal[v]), 0.0f);                       // how far p is below the plane, as a negative
```

The three points now move out to 1.029, 1.021 and 1.027 from the centre: onto the blended tangent planes, just
outside the sphere, about as far as they were inside it.
