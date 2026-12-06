kind: debug
title: The first material is never bound
whose: a colleague's command estimate

A colleague's `Recorder.hpp` records a CPU-driven frame for a tool that estimates a frame's commands: "the engine's
`RecordCpuDriven`, with one variable fewer: the bound material starts at 0, so a change from it is all there is to
check". A frame whose first objects are of material 0 draws them with no pipeline bound. `main.cpp` takes six visible
objects, sorted, two of each of materials 0, 1 and 2, records them with the colleague's `Record` and with your Lesson
110 `RecordCpuDriven`, and checks that every draw has a material bound before it. It passes when the two recordings
agree. It builds on your Lesson 110, so FixIt runs it only once `TestEngine 110` has passed. Fix `Recorder.hpp`; leave
`main.cpp` as it is.

@output
The colleague records 16 commands and 2 pipeline binds, `RecordCpuDriven` 18 and 3; two draws come before any pipeline
is bound.

@hint1
Lesson 110, Step 8: what is bound before the first object is recorded?

@hint2
Nothing is bound when a frame's recording starts. `bound` set to 0 says material 0 is bound already, so the first
objects, which are material 0's, skip the bind, and their draws run with whatever the command buffer has: here, no
pipeline at all. A flag that says whether anything is bound yet makes the first object bind, whatever its material.

@answer
```
    bool anyBound = false;                                       // nothing is bound before the first object
    uint32_t bound = 0u;
    for (const FRG::Profiling::ObjectDraw& o : visible)
    {
        if (!anyBound || o.material != bound)
        {
            ...
            bound = o.material;
            anyBound = true;
        }
```

The count is then one bind higher, and right. On the GPU the colleague's frame would be worse than miscounted: a draw
with no pipeline bound is invalid.
