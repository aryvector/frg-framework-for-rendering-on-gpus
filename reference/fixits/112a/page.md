kind: debug
title: The doubled object passes
whose: a colleague's verdict

A colleague's `Verdict.hpp` is a CPU copy of Lesson 112's check, for a test that predicts the report: "each object's
appearances in the list, against the reference's flag". An object drawn twice comes out fine. `main.cpp` has six
objects, four visible, and a list of five in its own order, with one of each fault: object 1 missing, object 2 drawn
though culled, object 4 twice. It writes the colleague's verdict for each object next to the one Lesson 112's report
gives, and passes when the two agree. It needs no engine. Fix `Verdict.hpp`; leave `main.cpp` as it is.

@output
Object 4's verdict is G where the report says M; the missing and the culled objects are right.

@hint1
Lesson 112, Step 3: which mistake passed an object drawn twice?

@hint2
The loop stops at the first appearance: `break` leaves `count` at 1 whatever follows, so `count > 1` can never be true
and the magenta verdict is never given. That is Step 3's "whether each object was drawn, not how many times". Every
appearance has to be counted.

@answer
```
        if (id == o) ++count;
```

No `break`: the whole list read, every appearance counted. The missing and the culled verdicts were right before: with the
`break`, a count is still 0 or 1, which is all those two read.
