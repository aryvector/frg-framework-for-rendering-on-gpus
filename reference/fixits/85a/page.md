kind: debug
title: Objects leave trails
whose: a colleague's model of GPU culling

A colleague models GPU culling on the CPU in `CullModel.hpp`, so their tests can say what a frame will draw before it
runs: the two buffers every frame shares, 64 commands and the count, and `Cull`, which does what the culling shader
does. `main.cpp` culls three frames with it, the region moved each frame, checks each frame's draw with your Lesson 82
`ValidateIndirectDraw`, a count of commands as the count buffer holds it, and draws as `vkCmdDrawIndirectCount` does: as
many commands as the count says, at most 64. It passes when nothing is reported and each frame draws exactly the objects
it keeps. It builds on your Lesson 82, so FixIt runs it only once `TestEngine.bat 82` has passed. Fix `CullModel.hpp`;
leave `main.cpp` as it is.

@output
The first frame is right. The second draws objects it did not keep, and some twice; the third is reported, draws more
it did not keep, and leaves out six it kept.

@hint1
Lesson 85, Step 3: what does the shader do to the count, and what sets it back? Then: what is the count when the second
frame's culling begins?

@hint2
`Cull` only adds to the count, and nothing sets it to 0 after the buffers are made. The second frame's objects take
slots 32 and on, after the first frame's 32 commands, and the draw reads them all: last frame's objects as well as this
frame's. By the third frame the count asks for more commands than the buffer holds.

@answer
```
inline void Cull(CullBuffers& b, const Region& r)
{
    b.count = 0u;   // the fill: every frame, before the shader adds to it
    for (uint32_t i = 0; i < kObjects; ++i)
```

The count set to 0 at the start of every frame, as Lesson 85's `vkCmdFillBuffer` does before the dispatch. Each frame
then writes its commands from slot 0, and the count is the number it kept.
