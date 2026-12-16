kind: debug
title: Triangles stretch across the screen
whose: a colleague's meshlet cutter

A colleague's `Cutter.hpp` cuts meshes into meshlets "as the engine's `BuildMeshlets` does, but faster: one map for the
whole mesh". Their renderer draws the first meshlet right; every later one has triangles that stretch across the screen.
`main.cpp` cuts a grid of 8 by 8 quads with it, at 16 vertices and 8 triangles, and checks the cut with your Lesson 91
`ValidateMeshlets`. It passes when nothing is reported. It builds on your Lesson 91, so FixIt runs it only once
`TestEngine.bat 91` has passed. Fix `Cutter.hpp`; leave `main.cpp` as it is.

@output
Meshlet 0 is clean. From meshlet 1 on, triangles have local indices past their own meshlet's vertices: dozens of
problems.

@hint1
Lesson 91, Step 7: whose vertices does a local index count? Then: what does the map hold for a vertex meshlet 0 used,
when meshlet 1 meets it?

@hint2
A local index is a place in its own meshlet's list. Kept for the whole mesh, the map gives a vertex meshlet 0 held its
index in meshlet 0's list; meshlet 1 never added it to its own, so the index points past meshlet 1's vertices, at
whatever the next meshlet's list holds there.

@answer
```
            current = FRG::MeshShading::Meshlet{uint32_t(build.vertices.size()), 0u, uint32_t(build.triangles.size() / 3u), 0u};
            local.clear();   // the map belongs to one meshlet: its local indices are this meshlet's
```

The map starts empty in each meshlet. A vertex two meshlets share is then stored in both lists, the cost of cutting,
and each meshlet can be drawn from its own list alone.
