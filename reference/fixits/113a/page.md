kind: tests
title: Their broken copy breaks two rules
whose: a colleague's tests

A colleague's `MyTests.cpp` tests Lesson 113's `QueryCopy` for its 64-bit alignment rule: a copy of 64-bit results at
offset 4, "with a buffer too short as well, to be sure it is refused", must give a problem. It passes. FixIt judges it
as `JudgeTests` judged yours: on the correct `QueryCopy` and on one planted bug, which checks 64-bit results against 4,
as if they were 32-bit. It builds on your Lesson 110, so FixIt runs it only once `TestEngine.bat 110` has passed. Fix
`MyTests.cpp`; leave `subject\` and `planted\` as they are.

@output
The test passes on the correct code, and on the planted bug too: the copy is refused by both.

@hint1
Lesson 113, Step 3: the copy at offset 4 with a buffer of 91 bytes. How many VUIDs did the layer report for it, and
which?

@hint2
The colleague's copy breaks two rules: offset 4 is not a multiple of 8 (00823), and its results end at
4 + 3 * 24 + 16 = 92, past a buffer of 91 (00824). The planted bug forgets the first, and still finds the second, so the
copy is refused all the same, and a test that asks only "refused?" cannot tell. A negative test breaks one rule and
checks for that rule's VUID.

@answer
```
    c.dstOffset = 4u;      // not a multiple of 8, and the only rule broken:
    c.bufferSize = 128u;   // the results end at 4 + 3 * 24 + 16 = 92, inside the buffer
    const std::vector<std::string> problems = QueryCopyProblems(c);
    REQUIRE_MESSAGE(problems.size() == 1u, problems.size() << " problems for a copy that breaks one rule");
    CHECK_MESSAGE(problems[0].ends_with("(VUID-vkCmdCopyQueryPoolResults-flags-00823)"), problems[0]);
```

With the buffer big enough, the misaligned offset is all that is wrong, so the one problem must be 00823's. On the
planted bug there is no problem at all, and the test fails.
