kind: tests
title: Their sweep leaves some out
whose: a colleague's tests

A colleague's `MyTests.cpp` sweeps Lesson 54's `PlanUpload` over every format of the table and three sizes, checking
that each image's `totalBytes` is Lesson 51's `ImageBytes`. It passes. FixIt judges it as `JudgeTests.bat` judged
yours: on the correct `PlanUpload` and on one planted bug. It builds on your Lesson 51, so FixIt runs it only once
`TestEngine.bat 51` has passed. Fix `MyTests.cpp`; leave `subject\` and `planted\` as they are.

@output
The sweep passes on the correct code, and on the planted bug too.

@hint1
Lesson 54, Step 1: each axis is there because `PlanUpload` treats its values differently. Which formats does their
`continue` leave out, and which of those does `PlanUpload` count differently?

@hint2
`f.blockExtent.width > 1u` is true for every compressed format, so the sweep never plans one, and the bug, which counts
a compressed level's bytes in texels instead of whole blocks, is never run. The depth and stencil formats are a
different matter: their levels may be padded to 4 bytes, so their total can be more than `ImageBytes`, and leaving them
out of this check is right, with the reason said.

@answer
```
        if (depthOrStencil) continue;   // their levels may be padded to 4 bytes: their total is ImageBytes plus that
```

in place of their `continue`. The compressed formats are back in the sweep, and the planted bug fails it with the first
compressed image it plans.
