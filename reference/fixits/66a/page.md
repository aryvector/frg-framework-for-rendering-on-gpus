kind: debug
title: The shadow map is moved as a colour attachment
whose: a colleague's shadow pass

A colleague's `Shadow.hpp` names what each step does with a shadow map, as Lesson 66's usages: the shadow pass draws
it, the debug view copies it out. `main.cpp` makes a 16 by 16 `D32_SFLOAT` map, renders it with a depth clear of 0.5,
and copies one pixel out, with both barriers from your Lesson 66 `StageAccessFor` and `BarrierFor` and the usages the
header names. The validation layer runs with its synchronization checks. It passes when the layer reports nothing and
the copy reads 0.5. It builds on your Lesson 66, so FixIt runs it only once `TestEngine.bat 66` has passed. Fix
`Shadow.hpp`; leave `main.cpp` as it is.

@output
The copy reads 0.5, and layer 1.4.357 reports five errors. Twice VUID 01208: a barrier into or out of
`COLOR_ATTACHMENT_OPTIMAL`, for an image made without colour attachment use. Once the rendering, which uses the map as
`DEPTH_STENCIL_ATTACHMENT_OPTIMAL` while the barrier left it in `COLOR_ATTACHMENT_OPTIMAL`. And two write-after-write
hazards: the depth clear at the start of the rendering, after a barrier that waited at `COLOR_ATTACHMENT_OUTPUT`; and
the barrier after it, whose source waited there too, against the depth store at `LATE_FRAGMENT_TESTS`.

@hint1
Lesson 66, Step 1: a barrier's halves come from two rows of the table. Which row does the shadow pass's use of the map
belong to?

@hint2
The table is right about each usage; the usage is wrong. A shadow map is rendered as a depth attachment: its row has
the fragment test stages, the depth accesses and `DEPTH_STENCIL_ATTACHMENT_OPTIMAL`. The colour row moves the map to
`COLOR_ATTACHMENT_OPTIMAL`, a layout the rendering does not use it in, and waits at a stage at which nothing writes
it. The copy itself is right: it reads `TRANSFER_SRC_OPTIMAL`, the layout the second barrier gives. Layer 1.4.357
reports the mismatch at `vkCmdBeginRendering`.

@answer
```
inline FRG::FrameGraph::Usage DrawnAs() { return FRG::FrameGraph::Usage::DepthAttachment; }    // what the shadow pass does with the map: depth
```

A graph's barriers are only as right as the usages it is told, which is why each usage is a word a pass author can
check against what the pass does.
