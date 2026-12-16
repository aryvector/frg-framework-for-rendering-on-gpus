kind: debug
title: The draws start where they end
whose: a colleague's batcher

A colleague's `Batcher.hpp` makes one instanced draw per mesh "as the engine's `GenerateInstancedDraws` does, in three
phases, with no copy of the starts: each mesh's start moves along its range as objects are placed, and the commands are
written once, at the end". `main.cpp` batches Lesson 93's scene with it, checks the draws with your Lesson 93
`ValidateGeneratedDraws`, and compares them with your `GenerateInstancedDraws`. It passes when neither reports anything.
It builds on your Lesson 93, so FixIt runs it only once `TestEngine.bat 93` has passed. Fix `Batcher.hpp`; leave
`main.cpp` as it is.

@output
Every `instanceCount` right, every `firstInstance` one count late: 10, 21 and 32. The check's first four lines are
quads in the triangles' range; its last three are the diamonds' range past the list and two runs of slots in no
command's range. 24 problems in all.

@hint1
Lesson 93, Step 8: what is `start[m]` when the placing loop has finished with mesh m's objects?

@hint2
Placing moves each mesh's start to the next free slot of its range, so after the last object it is the range's end,
which is the next mesh's start. The commands written after it take those ends as their `firstInstance`: Step 3's
inclusive sum, by another road. The reference keeps the starts and moves a copy, the cursor.

@answer
```
    FRG::GpuDriven::GeneratedDraws draws;
    for (size_t m = 0; m < meshes.size(); ++m)   // the commands while start[m] is still each range's start
        draws.commands.push_back({meshes[m].vertexCount, count[m], meshes[m].firstVertex, start[m]});
    draws.instances.assign(total, 0u);
    for (const uint32_t object : visible) draws.instances[start[meshOf[object]]++] = object;   // the next slot of its range
```

The commands are written before the placing moves the starts. Keeping `start` and placing with a copy of it, as the
reference does, works as well, and leaves the starts there for whatever reads them next.
