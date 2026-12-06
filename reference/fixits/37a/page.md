kind: debug
title: Three slots and two copies
whose: a colleague's code

A colleague's frame loop runs three frames in flight "for smoothness", and keeps the CPU's per-frame data in
`FrameData.hpp`: "double-buffered data, as every renderer does it", two host-visible buffers, frame k writing into
buffer k mod 2 after waiting for its slot's fence. `main.cpp` runs 24 frames with a `FrameRing` of 3 slots on your
Lesson 37 engine, with no window and the validation layer on: each frame writes its number into its `FrameData`
buffer, then records some GPU work and a copy of the number into a result of its own. It passes when every frame's
result is its own number and the layer reports nothing. It builds on your Lesson 37, so FixIt runs it only once
`TestEngine.bat 37` has passed. Fix `FrameData.hpp`; leave `main.cpp` as it is.

@output
Almost every frame read the number of the frame two after it (22 of 24 wrong in the run shown; how many varies from
run to run), and the validation layer reported nothing.

@hint1
Lesson 37, Steps 2 and 5: which ring does per-frame data belong to, and what tells you a copy is free again?

@hint2
Frame k + 2 writes buffer k mod 2 again, the one frame k wrote. Before writing it, frame k + 2 waited for its own
slot's fence, slot (k + 2) mod 3, which frame k − 1 last signalled: nothing has waited for frame k, which may still
be reading. The data has two copies and the slots are three: the copies form a ring of their own, reused when that
ring says so, which is too early. The layer is silent because the write is the CPU's, through mapped memory: even synchronization
validation, which this fixit does not turn on, cannot see it (Lesson 37, Step 2).

@answer
```
    // The buffer frame `frame` writes its data into, after waiting for its slot's fence: the slot's own.
    FRG::Resources::Buffer& For(uint64_t frame) { return buffers[ring.SlotFor(frame)]; }
```
and, in `MakeFrameData`, one buffer per slot:
```
    for (uint32_t copy = 0; copy < ring.Slots(); ++copy) {
```

One copy per frame slot, picked by the slot: a copy is then written again only after the fence of the frame that
last read it. Three copies indexed by `frame % 3` would also pass here, but only because they happen to match the
slots; taking both the count and the index from the ring keeps them matched when someone changes the number of frames
in flight.
