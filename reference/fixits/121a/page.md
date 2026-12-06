kind: debug
title: The corners have the wrong colours
whose: a colleague's weights

A colleague's `Weights.hpp` is a CPU copy of Lesson 121's closest-hit colour, for a test that predicts a pixel from the
hit attributes: the two barycentrics Vulkan reports, the weights of vertices 1 and 2, made into three, one a vertex. Every
corner of every triangle comes out in another corner's colour. `main.cpp` asks the colleague's `FromHit` about the three
corners of a triangle, where Vulkan reports (0, 0) at vertex 0, (1, 0) at vertex 1 and (0, 1) at vertex 2, and
passes when each corner's own weight is 1. It needs no engine. Fix `Weights.hpp`; leave `main.cpp` as it is.

@output
At every corner the weight of 1 lands on another vertex: vertex 0's goes to vertex 2, vertex 1's to vertex 0, vertex 2's
to vertex 1.

@hint1
Lesson 121, Step 1: whose weights are `bary.x` and `bary.y`?

@hint2
Vulkan reports vertex 1's weight as `bary.x` and vertex 2's as `bary.y`; vertex 0's is what is left, one minus
both. The colleague gives `bary.x` to vertex 0, which is Step 4's mistake: the colours turn round.

@answer
```
    return {1.f - baryX - baryY, baryX, baryY};
```

At (0, 0) the weights are 1, 0, 0: all vertex 0; at (1, 0), all vertex 1; at (0, 1), all vertex 2.
