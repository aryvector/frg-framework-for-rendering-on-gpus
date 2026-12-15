kind: debug
title: The third mesh reads past the pool
whose: a colleague's mesh pool

A colleague's `MeshPool.hpp` appends meshes to one vertex array and one index array, each mesh's indices counted from
its own first vertex, and returns the indexed indirect command that draws each. `main.cpp` adds a triangle, a quad and
a triangle, checks the call with your Lesson 82 `ValidateIndirectDraw`, and works out, as `vkCmdDrawIndexedIndirect`
does, which vertices each command reads: index `firstIndex + k`, plus `vertexOffset`. It passes when every command
reads exactly its own mesh's vertices. It builds on your Lesson 82, so FixIt runs it only once `TestEngine.bat 82` has
passed. Fix `MeshPool.hpp`; leave `main.cpp` as it is.

@output
The first two meshes read their own vertices. The third reads 9, 10 and 11, from a pool of 10.

@hint1
Lesson 83, Step 3: what does `firstIndex` say, and what does `vertexOffset` say? Then: what does the colleague set
each from?

@hint2
`firstIndex` is where the mesh's indices begin, a count of indices; `vertexOffset` is where its vertices begin, a
count of vertices. The colleague sets both from the indices so far. The quad came out right by chance: the triangle
before it has 3 indices and 3 vertices. After the quad, 9 indices but only 7 vertices.

@answer
```
        c.vertexOffset = static_cast<int32_t>(vertices_.size()); // added to each: the mesh's first vertex in the pool
```

Each mesh's indices are counted from its own first vertex, so the number added to them is where its vertices begin in
the pool: the vertices before it, not the indices.
