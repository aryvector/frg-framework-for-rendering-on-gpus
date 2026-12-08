kind: debug
title: The second submission waits at the wrong stage
whose: a colleague's hand-over

A colleague's `Handover.hpp` names the two stages of Lesson 70's hand-over: where the first submission signals the
timeline semaphore, and where the second waits for it. `main.cpp` runs Lesson 70's two submissions with your engine:
the first writes A, the second reads it, writes B and copies B out. The validation layer runs with its synchronization
checks. It passes when both submissions are accepted, the layer reports nothing, and every column of B is right. It
builds on your Lesson 66, so FixIt runs it only once `TestEngine.bat 66` has passed. Fix `Handover.hpp`; leave `main.cpp`
as it is.

@output
B is right, and the second submission returned an error: the layer (version 1.4.357) reports a
`READ_AFTER_WRITE` hazard at `vkQueueSubmit2`, which your `Queue::Submit` returns as `ValidationFailed`. Your
engine's messenger (Lesson 10) lets the call go on, so the work still runs, and B comes out right on this GPU;
`main.cpp` reports that the second submission "returned an error" because `Submit` returned one.

@hint1
Lesson 70, Step 2: a wait at a stage holds back the work at that stage and after it. Which stage does the work that
reads A run at?

@hint2
The comment thinks in draws, and the second submission has none: it dispatches. A wait at `VERTEX_SHADER` holds back
vertex shaders, and a dispatch is not one, so nothing holds back the read of A. Lesson 66's table gives the stage of a
storage read.

@answer
```
inline VkPipelineStageFlags2 WaitStage() { return VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT; }     // before the read: a dispatch reads it
```

or `FRG::FrameGraph::StageAccessFor(FRG::FrameGraph::Usage::StorageRead).stage`, which says the same from the table.
