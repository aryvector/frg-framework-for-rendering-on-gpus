kind: debug
title: The rebuild does not wait for the fragment pass
whose: a colleague's barrier plan

A colleague's `Plan.hpp` plans the barriers for one top-level structure, rebuilt each frame and read by a fragment
pass's ray query and then a compute pass's, as Lesson 128 plans them: one barrier after a build, shared by the queries
after it, and before each rebuild one that waits for the build before it and for every query since. `main.cpp` asks
`PlanTopLevel` for two frames, prints the plan, and passes when every rebuild waits for every query before it. It needs
no engine. Fix `Plan.hpp`; leave `main.cpp` as it is.

@output
The second build waits for the build before it and for the compute query, but not for the fragment query, which read
the top level before the compute query did.

@hint1
Lesson 128, Step 2: a write after a read needs the reader's stage in the barrier's source. How many readers can there be
between two builds?

@hint2
Every query since the last build must be waited for, so the stages since the build are collected, one bit each, until
the next build clears them. The colleague keeps only the last query's stage: each query replaces the one before.

@answer
```
        readStages |= StageOf(steps[i]);                         // every query's stage since the build, for the next to wait for
```

The barrier before step 3 now waits for the build and for both queries' stages.
