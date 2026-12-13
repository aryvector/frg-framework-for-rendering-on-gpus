kind: tests
title: Their barrier test never asks the layer
whose: a colleague's tests

A colleague's `MyTests.cpp` tests Lesson 72's `PrefixSum` for its barriers: "a missing barrier is a race, and a race
shows in some runs and not others", so it sums the same 1000 values a hundred times and checks every run. It passes.
FixIt judges it as `JudgeTests.bat` judged yours: on the correct `PrefixSum`, with the validation layer and without it,
and on one planted bug, which records no barrier between the two passes. It builds on your Lesson 69, so FixIt runs
it only once `TestEngine.bat 69` has passed.
Fix `MyTests.cpp`; leave `subject\` and `planted\` as they are.

@output
The test passes on the correct code, and on the planted bug too: a hundred runs, every sum right, and no validation
error. Where the judge hides the validation layer, it passes as well, where it should say it was skipped.

@hint1
Lesson 72, Step 2: how many of the 50 runs without the barrier came out wrong on the course's GPU? Then what in Step 3
saw the missing barrier?

@hint2
On the course's GPU the passes ran one after the other whatever the barriers said: 50 runs of 50 were right without
the barrier. More runs do not change that. What reported the missing barrier was the validation layer's synchronization
checks, and they are off unless the kit asks for them.

@answer
```
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed: nothing checks the barriers");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit({}, false, true);                // synchronization validation: what sees the barriers
```

With the checks on, the layer reports the missing barrier as `SYNC-HAZARD-READ-AFTER-WRITE` and
`SYNC-HAZARD-WRITE-AFTER-WRITE` errors (Lesson 72, Step 3), and the watch counts them. The hundred runs can stay: on a
GPU that overlaps the passes, they give the race its chances too.
