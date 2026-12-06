kind: debug
title: The stretched mesh is still missed
whose: a colleague's update plan

A colleague's `Plan.hpp` plans a frame's acceleration structure work, for a renderer whose meshes deform and whose
instances move: which updates to record, in order. After a mesh is stretched, the rays still miss its new triangles.
`main.cpp` asks the colleague's `PlanUpdates` about three frames, a mesh stretched, an instance moved, and both, and
compares each plan with the one Lesson 116 measured to work. It passes when all three agree. It needs no engine. Fix
`Plan.hpp`; leave `main.cpp` as it is.

@output
A stretched mesh gets a refit and no top-level update; with both, the top level is updated before the refit.

@hint1
Lesson 116, Step 2: the bottom level refitted and the top level not updated: what did the rays hit?

@hint2
The top level is built over its bottom levels as they were: after a refit, the rays missed the stretched parts until
the top level was updated too, so a changed mesh needs both, the refit first. Updated before the refit, the top level
is built over the old bottom level again.

@answer
```
    if (meshChanged) steps.push_back("refit the BLAS");
    if (meshChanged || instanceMoved) steps.push_back("update the TLAS");
```

The refit first, then the top level, which is updated whenever anything below it changed: an instance's record or a
bottom level's shape.
