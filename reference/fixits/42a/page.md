kind: debug
title: The table is full of nothing
whose: a colleague's code

A colleague sizes the bindless table in `TextureTable.hpp` for exactly the textures that are live: "A removed
texture's slot is free again for the one that replaces it, so the table holds what is live." `main.cpp` keeps 4
textures in a table made by `MakeTextureTable`, with 2 frames in flight, and for 8 frames replaces one every frame:
`Remove` the oldest, `Add` the new one, `EndFrame`. It passes when every `Add` succeeds, 4 textures are in the table at
the end, and the validation layer reports nothing. It builds on your Lesson 42, so FixIt runs it only once
`TestEngine.bat 42` has passed. Fix `TextureTable.hpp`; leave `main.cpp` as it is.

@output
The table has 4 slots, and the first frame's `Add` already fails: 3 textures in the table and 1 removed and waiting,
and your `Add` logs that the table is full. The layer reports nothing.

@hint1
Lesson 41, Step 5: how many slots does a table need when textures are replaced every frame and a removed slot waits?

@hint2
A removed slot is not free at once: it waits as many frames as are in flight (Lesson 41, Steps 2 and 4), so the
texture that replaces it needs another slot. Every frame removes 1 more, and each waits 2 frames, so up to 2 slots are
waiting at any moment beside the 4 in use: the table needs 4 + 1 × 2 = 6.

@answer
```
    // A removed texture's slot waits framesInFlight frames (Lesson 41), and every frame removes replacedPerFrame more.
    return FRG::Descriptors::BindlessTable::Create(device, live + replacedPerFrame * framesInFlight, framesInFlight);
```

The live textures, plus the ones replaced in each frame times the frames they wait: Lesson 41, Step 5 measured the
same rule with 100 live and 5 replaced per frame. With 6 slots the run shows 2 waiting from frame 1 on, and the slots
come round in turn.
