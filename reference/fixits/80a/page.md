kind: debug
title: The second frame fails validation
whose: a colleague's profiler

A colleague's `Profiler.hpp` times each pass of a frame with one region of your Lesson 80 `GpuTimer`. `main.cpp` runs
three frames, each one command buffer: the profiler's `BeginFrame`, then two passes, a fill of 1 MiB and one of 4 MiB,
each between `BeginPass` and `EndPass`; after each frame has run it reads the timer. It passes when every frame has a
time for both passes and the validation layer says nothing. It builds on your Lesson 80, so FixIt runs it only once
`TestEngine 80` has passed. Fix `Profiler.hpp`; leave `main.cpp` as it is.

@output
Frame 0 is timed. Frame 1's four timestamps are each reported by the layer (validation layer 1.4.357), and its
submission comes back as an error. FRG's messenger returns `VK_FALSE`, so the driver did take the submission:
`ImmediateSubmit` waited for it, then returned `ValidationFailed` with the layer's last message. The pool's handle
(0x50000000005) differs from run to run. The four log
lines end in the file and line that wrote them; this run used the course's own reference engine, `Reference.cpp`, so on
your machine they name your own file and line instead.

@hint1
Lesson 80, Step 4: what must happen to a query before it is written again? Then: in which frames does the colleague's
`BeginFrame` do it?

@hint2
"All queries used by the command must be unavailable": a query written in frame 0 is available, with frame 0's time,
until it is reset. The colleague resets only in frame 0, as if a reset were part of making the pool, so from frame 1
every timestamp is written into a query that still holds a time.

@answer
```
    void BeginFrame(VkCommandBuffer cmd, uint64_t frame) const
    {
        (void)frame;
        timer_.Reset(cmd);   // every frame: a query must be reset before each time it is written
    }
```

Each frame's command buffer resets the timer before it writes it, so every write finds its query unavailable, and a
read after the frame finds only that frame's times.
