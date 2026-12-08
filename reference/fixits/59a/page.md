kind: debug
title: The second frame stops
whose: a colleague's code

A colleague's `Frame.hpp` records a frame's clear once, "so it is not recorded again every frame", into a
`CommandBuffer` of your Lesson 59 engine. `main.cpp` then runs three frames: each sets the buffer to 0 from the host,
submits the clear with a fence, marks the buffer submitted, waits, and marks it complete. It passes when every frame
cleared the buffer, no `FRG_ASSERT` fired, and the validation layer reported nothing. It builds on your Lesson 59, so
FixIt runs it only once `TestEngine.bat 59` has passed. Fix `Frame.hpp`; leave `main.cpp` as it is.

@output
Frame 0 clears the buffer. Frame 1's submission draws the validation layer's (1.4.357)
`UNASSIGNED-DrawState-CommandBufferSingleSubmitViolation`, "has been submitted 2 times", which `Submit` returns and
logs, and your `MarkSubmitted` asserts that the buffer was not executable.

@hint1
Lesson 59, Step 6: what state is a buffer in once its execution completes, and what decides which?

@hint2
`Begin` with no arguments begins with `ONE_TIME_SUBMIT`, Lesson 59's default. A one-time buffer is invalid once it has
run, so `MarkComplete` made it `Invalid`, and the second submission is of an invalid buffer. A buffer recorded once
and submitted every frame must be begun without it.

@answer
```
    if (auto begun = cb.Begin(0u); !begun)                    // not ONE_TIME_SUBMIT: executable again after each run
```

Recording the clear again every frame passes too (`Reset`, then `Begin` and `End` before each submission), and is what
the colleague wanted to avoid: either way the buffer's usage has to match how it is submitted.
