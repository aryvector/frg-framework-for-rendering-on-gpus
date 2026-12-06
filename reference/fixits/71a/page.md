kind: debug
title: The detector finds a race that is not there
whose: a colleague's shader

A colleague's `detector.comp` is Lesson 71's race detector, run against a subject that is right: every lane publishes
its value stamped with the trial, waits at the subject's barrier, and reads its neighbour's. Every group still counts
wrong reads, 199 of them. FixIt runs the shader with shadertool and checks two groups' verdicts against
`fixit.spec`. Fix `detector.comp`; leave `fixit.spec` as it is.

@output
Groups 0 and 7 both show rgb(255, 0, 199): the detector ran, and counted 199 wrong reads in 200 trials, against a
subject with its barrier.

@hint1
Lesson 71, Step 4 measured this count, 199 in every group. Which trial is the one with no wrong read, and why is that
one different?

@hint2
Nothing orders a read before the next trial's publish: the subject's barrier orders the publish before the read, and
then each lane goes straight on. Counted trial by trial on the course's GPU, group 0's 199 are one wrong read in every
trial but the last, each by lane 63: it reads lane 0's cell, and lane 0 has already published its value for the next
trial. The last trial has no next publish, so it counts nothing.

@answer
```
        if (cell[other] != other + trial)                        // the neighbour's value from this trial?
            atomicAdd(violations, 1u);
        barrier();                                               // every read done before the next publish
```

The detector's own barrier at the end of a trial. A detector with a race of its own reports one that is not there,
which is why Lesson 71 checks a detector both ways: against a subject with its race, and against one without.
