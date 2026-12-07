kind: debug
title: The texture of the frame after
whose: a colleague's code

A colleague's texture streamer, `Streamer.hpp`, gives each texture a slot of one table with your Lesson 41
`BindlessIndexAllocator`, and gives the slot back when the texture goes: "A texture is given back after its draw is
submitted, so one frame of waiting is plenty." `main.cpp` runs 16 frames with a `FrameRing` of 2 frame slots, with no
window and the validation layer on: each frame waits for its frame slot's fence, loads one texture, records some GPU
work and then a draw (here, a copy of what the texture's slot holds into the frame's own result), submits, unloads
the texture and ends the frame. It passes when every frame drew its own texture and the layer reports no error. It
builds on your Lesson 41, so `FixIt.bat` runs it only once `TestEngine.bat 41` has passed. Fix `Streamer.hpp`; leave
`main.cpp` as it is.

@output
Every texture got slot 0, and every frame but the last drew the texture of the frame after it (15 of 16 wrong in the
run shown; how many varies from run to run). `validation errors: 0`: the validation layer 1.4.357, through FRG's
messenger, reported no error.

@hint1
Lesson 41, Steps 3 and 4: from which frame does the wait count, and how many frames can still be reading a slot when
it is given back?

@hint2
Submitted is not finished. Texture k's slot is given back at the end of frame k, while frame k's draw has only been
submitted: with 2 frames in flight it may run while the CPU records frame k + 1. Deferred by 1, the slot is free at
frame k + 1, which takes it at once and writes texture k + 1 into it before frame k's draw has read it. A slot given
back in frame N is safe from frame N + 2, the first frame that waits for frame N's fence: as many frames as the ring
has slots. The layer reports no error because the early write is the CPU's, through mapped memory (Lesson 41, Step 3).

@answer
```
    // A slot given back waits as many frames as are in flight: submitted is not finished.
    FRG::Descriptors::BindlessIndexAllocator slots{capacity, ring.Slots()};
```

The deferral is the ring's slot count, taken from the ring so that it stays right when someone changes the number of
frames in flight. Writing 2 gives the same allocator here, since this ring has 2 slots. With a ring of 3 slots it
would hand a slot given back in frame N out again at frame N + 2, which waits only for frame N − 1's fence (Lesson 37,
Step 1; reasoned, not run).
