kind: debug
title: The second frame waits for nothing
whose: a colleague's frame

A colleague's `Frame.hpp` lists their frame's event commands as Lesson 69's `EventStep`s. Each step is a command
(`Set`, `Wait` or `Reset`), the number of its event, and the number of its dependency info. Two events split two
barriers: each is set after its writer and waited for before the lighting. The frame's command buffer is recorded once
and submitted every frame. `main.cpp` checks the steps with your Lesson 69 `CheckEventSteps`, as a recording submitted
more than once. It passes when nothing is reported. It builds on your Lesson 69, so FixIt runs it only once
`TestEngine.bat 69` has passed. Fix `Frame.hpp`; leave `main.cpp` as it is.

@output
`CheckEventSteps: event 0 is still set at the end: the next submission's wait finds it set, and waits for nothing`,
then `FAIL: 1 problem`.

@hint1
Lesson 69, Step 5: an event is one flag. What does each frame have to do to every event it set, before the next frame
runs the same commands?

@hint2
Event 1 is reset at the end of the frame; event 0 is not. In the second frame, the lighting's wait for event 0 finds
it set by the first frame, so the lighting can start before this frame's shadow pass has finished. On a GPU that
happens to finish the shadow pass first, the picture still looks right: nothing on screen shows the mistake.

@answer
```
        {EventCommand::Reset, 0u, 0u},   // both ready for the next frame
        {EventCommand::Reset, 1u, 0u},
```

Every event a frame sets, it resets, after the wait that needed it.
