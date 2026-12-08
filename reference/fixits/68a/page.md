kind: debug
title: The second dispatch waits, and sees nothing
whose: a colleague's barrier

A colleague's `Between.hpp` gives the barrier between Lesson 68's two dispatches: the first writes image A, the second
reads it at the next column and writes B. Their comment says what they wanted, the second dispatch not starting before
the first has finished. `main.cpp` runs both with your engine, the colleague's barrier on A between them, with the
validation layer's synchronization checks on. It passes when the layer reports nothing and every column of B is right.
It builds on your Lesson 66, so FixIt runs it only once `TestEngine.bat 66` has passed. Fix `Between.hpp`; leave
`main.cpp` as it is.

@output
Every column of B is right, and the layer reports one error: a `READ_AFTER_WRITE` hazard at the second dispatch.

@hint1
Lesson 68, Step 1: a barrier makes two promises. Which of them does the colleague's barrier make, and which is left
out?

@hint2
Both access masks are 0. The stages order the two dispatches: the second starts after the first finishes. What the
first wrote is made available and visible to no one, so the second's read is not promised to see it. Lesson 68, Step 3
measured exactly this barrier, case 3.

@answer
```
    return *FRG::FrameGraph::BarrierFor(FRG::FrameGraph::Usage::StorageWrite, FRG::FrameGraph::Usage::StorageRead);   // the stages, and the accesses
```

or the same masks by hand: `SHADER_STORAGE_WRITE` in the source, `SHADER_STORAGE_READ` in the destination. B was
right before and after: the fix shows only in what the layer says.
