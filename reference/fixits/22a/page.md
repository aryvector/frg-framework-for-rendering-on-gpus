kind: debug
title: The terrain has one long strip
whose: a colleague's code

A colleague's `StripMesh`, in `StripMesh.hpp`, joins many triangle strips into one index buffer, ending each strip with
the restart index so that one indexed draw, with primitive restart on, draws them all. Terrain has more than 65,536
vertices, so the buffer holds 32-bit indices. `main.cpp` joins three rows of terrain and asks your Lesson 22 code what a
GPU would make of it: `SplitAtRestart` cuts it where the GPU would, and `PrimitiveVertices` lists each strip's
triangles. It builds on your Lesson 22, so FixIt runs it only once `TestEngine.bat 22` has passed. Fix `StripMesh.hpp`;
leave `main.cpp` as it is.

@output
One strip instead of three, and six triangles that read vertex 65,535 of a 13-vertex mesh. On a GPU that is long
spikes from each row's end out to whatever vertex 65,535 holds, or a read past the end of the vertex buffer. Each of
the six touches a row's last vertex or the next row's first: they are the triangles the restart was meant to stop.

@hint1
Lesson 22, Step 6: which value is the restart index depends on something. Look at what `StripMesh` says its indices
are, and what it pushes between strips.

@hint2
The restart index is the largest value the index type can hold: 0xFFFF for 16-bit indices, 0xFFFFFFFF for 32-bit.
Among 32-bit indices 0xFFFF is an ordinary vertex number, 65,535, so the GPU reads it as one and the strips never end.
Your `RestartIndex` already knows the value for each type.

@answer
```
    static inline const uint32_t kRestart = FRG::Rasterizer::RestartIndex(kIndexType);   // the index type's own: 0xFFFFFFFF
```

The restart value now comes from the same `kIndexType` the draw uses, so the day the terrain shrinks to 16-bit indices
the two cannot disagree. (`static constexpr` no longer works here: `RestartIndex` is defined in your `.cpp`, so its
value is known only when the program runs; `static inline const` keeps one copy of it for every file that includes the
header.)
