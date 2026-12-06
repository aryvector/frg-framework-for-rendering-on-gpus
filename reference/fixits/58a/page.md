kind: debug
title: Their sums are half
whose: a colleague's shader

A colleague's `sum.comp` is Lesson 58's reduction: four groups of 64, each summing its values with a tree in shared
memory, and invocation 0 writing the sum at its group's column. Their sums come out at about half: 63 where the CPU
says 127. Nothing races: every run gives the same numbers. FixIt runs the shader with shadertool, as Lesson 58's app
runs its shader, and checks the four sums against `fixit.spec`. Fix `sum.comp`; leave `fixit.spec` as it is.

@output
The four sums are 63, 65, 64 and 63, where 127, 128, 129 and 127 belong. The barrier check passes: the barriers are
there.

@hint1
Lesson 58, Step 2: 64 values take six steps, and the first step's stride is 32. What is this loop's first stride, and
which entries does the tree then never read?

@hint2
The loop starts at 16, a group of 32's first stride (they say the shader once ran in groups of 32). The first step adds
entries 16 to 31 into 0 to 15, and nothing ever reads entries 32 to 63: invocation 0 ends with the sum of the first
32 values, 63 for group 0.

@answer
```
    for (uint stride = gl_WorkGroupSize.x / 2u; stride > 0u; stride /= 2u)   // from half the declared group: 32 here
```

`gl_WorkGroupSize` is the size the shader declares, 64 here, so the first stride is 32 and the tree reads all 64
entries. `32u` passes the checks as well. Neither makes the shader right for any group size: `partial` still has 64
entries, so a group of 128 would write past its end, and halving reaches every entry only for a power of two (a group
of 48 halves to 24, 12, 6, 3 and 1, and leaves entry 2 out: 48 where 96 belongs). For another size, declare
`shared uint partial[gl_WorkGroupSize.x];` as well, and keep the size a power of two.
