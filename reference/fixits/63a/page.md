kind: debug
title: The list starts one late
whose: a colleague's shader

A colleague's `keep.comp` is Lesson 63's compaction for one group: the places whose value is 3, packed in order from
column 0, each as a grey of `place + 1`. Their list is all there, but every value is one column to the right of where
it belongs. FixIt runs the shader with shadertool and checks four columns against `fixit.spec`. Fix `keep.comp`; leave
`fixit.spec` as it is.

@output
Column 0 is black, column 1 holds 3 where 6 belongs, column 20 holds 60, and column 21, which should be black, holds
63: the whole list, one column late.

@hint1
Lesson 63, Step 1: of the ballot's three counts, which one counts this invocation's own bit, and which only the bits
below it?

@hint2
The inclusive count is 1 for the first kept invocation of a subgroup, so the first kept value goes to column 1, and
each after it one further. A slot is the number of kept values before this one: the exclusive count, 0 for the first.

@answer
```
    const uint slot = subgroupBallotExclusiveBitCount(mask);     // the kept ones before this one: its slot
```

The inclusive count is the right one for a running count, as `subgroupInclusiveAdd` was for Lesson 62's running totals;
for a place to write to, the exclusive one.
