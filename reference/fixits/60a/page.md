kind: debug
title: The next frame resets this one
whose: a colleague's code

A colleague's `Frame.hpp` has one function, `BeginFrame`, called at the start of every frame before its threads
record: "every pool is reset, so that no frame starts with stale commands". `main.cpp` makes your Lesson 60 pools for 2
threads and 2 frames in flight and runs two frames, each recorded on two threads. Frame 0 is kept running on the GPU
while frame 1 begins, as a slow frame would be. It passes when every `BeginFrame` succeeds, the validation layer
reports nothing, and both frames' fills land. It builds on your Lesson 60, so FixIt runs it only once
`TestEngine.bat 60` has passed. Fix `Frame.hpp`; leave `main.cpp` as it is.

@output
Frame 1's `BeginFrame` fails: the validation layer (1.4.357) reports VUID-vkResetCommandPool-commandPool-00040, a
pool reset while one of its buffers is pending, and `CommandPool::Reset` returns it. The words end as 0, 101, 0
and 0: frame 1 never ran, and of frame 0's two fills only thread 1's landed. Thread 0's buffer was reset while it
waited to run: the framework's own messenger lets a call the layer reports go on (it returns `VK_FALSE`), so the reset
reached the driver. The handle in the layer's message, `0x1d43e25e430` here, is an address, and differs on every run.

@hint1
Lesson 60, Step 2: which pools hold the buffers of the frame still on the GPU, and which ones belong to the frame that
is beginning?

@hint2
With two frames in flight, frame 1 begins while frame 0 may still be running, and frame 0's buffers came from its own
row of pools. `BeginFrame` resets both rows. Only the beginning frame's row is free: your `ResetFramePools` resets just
that one.

@answer
```
inline FRG::Core::Result<void> BeginFrame(std::vector<FRG::Commands::CommandPool>& pools, const FRG::Commands::CommandPoolSet& set, uint64_t frame)
{
    // Only this frame's slot: the other slot's pools may hold buffers the GPU is still running.
    return FRG::Commands::ResetFramePools(pools, set, static_cast<uint32_t>(frame % set.Frames()));
}
```

The reset of a frame's row belongs after that frame's fence, which a real loop waits for first (Lesson 37). The words
show what a reset of a pending pool can do on this driver: a fill that was submitted, and never happened.
