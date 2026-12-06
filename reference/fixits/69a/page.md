kind: debug
title: The second frame waits for nothing
whose: a colleague's frame

A colleague's `Frame.hpp` lists their frame's event commands, as Lesson 69's `EventStep`s: two events splitting two
barriers, each set after its writer and waited for before the lighting. The frame's command buffer is recorded once
and submitted every frame. `main.cpp` checks the steps with your Lesson 69 `CheckEventSteps`, as a recording submitted
more than once. It passes when nothing is reported. It builds on your Lesson 69, so FixIt runs it only once
`TestEngine 69` has passed. Fix `Frame.hpp`; leave `main.cpp` as it is.

@output
`CheckEventSteps` reports event 0 still set at the end: the next frame's wait for the shadow map finds it set, and
waits for nothing.

@hint1
Lesson 69, Step 5: an event is one flag. What does each frame have to do to every event it set, before the next frame
runs the same commands?

@hint2
Event 1 is reset at the end of the frame; event 0 is not. In the second frame, the lighting's wait for event 0 finds
it set by the first frame, so it can start before this frame's shadow pass has finished. Nothing in the picture says
so on a GPU that happens to finish the shadow pass first.

@answer
```
        {EventCommand::Reset, 0u, 0u},   // both ready for the next frame
        {EventCommand::Reset, 1u, 0u},
```

Every event a frame sets, it resets, after the wait that needed it.
