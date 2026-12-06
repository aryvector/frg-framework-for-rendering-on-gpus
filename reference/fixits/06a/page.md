kind: debug
title: The big GPU is chosen, and it cannot add
whose: a colleague's code

The renderer team picks a GPU with their own `PickGpu`: among the GPUs that support the subgroup operations a shader
needs, the one with the most memory. On a machine with two GPUs, the reduction shader, which needs subgroup arithmetic
and ballot, is sent to `BigGpu`, which has no subgroup arithmetic at all: the shader cannot legally run there.
`main.cpp` asks for three shaders' needs and says what it expected. Find out why, and fix `GpuPicker.hpp`.

@output

@hint1
Look at the line that skips a GPU: `(gpus[i].subgroupOps & needed) == 0`. Work it out by hand for `BigGpu` and the
reduction shader: which bits does `&` keep, and is the result 0?

@hint2
`&` keeps the bits both have. `BigGpu` has ballot, so `ops & needed` is the ballot bit: not 0, so it is not skipped,
though it lacks arithmetic. The test asks "does it have any of them?" where the picker needed "does it have all of
them?". Lesson 06, Step 8 has the two questions side by side.

@answer
Skip a GPU unless every bit asked for is set, which is `Contains` from Lesson 06:

```
if ((gpus[i].subgroupOps & needed) != needed)
    continue;                                   // lacks at least one of them
```

`ops & needed` keeps exactly the bits of `needed` that the GPU has. If that is all of `needed`, the GPU has every
operation; if it is anything less, even one bit less, it does not. The old line asked whether the result was empty,
which is `Intersects`: it let `BigGpu` through on ballot alone for the reduction shader, and `RightGpu` through on
arithmetic alone for the blur shader, which needs quad operations that neither GPU has.

The vote shader was right before and after: it asks for one bit, and for a single bit "any" and "all" are the same
question. That is why a test with one requirement at a time would never have found this.
