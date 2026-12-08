kind: debug
title: The edge of the picture is untouched
whose: a colleague's code

A colleague's `Groups.hpp` works out how many workgroups the brighten shader needs for a picture: the shader takes 8 by
8 pixels a group, "so a picture of width x height needs width / 8 by height / 8 groups". `main.cpp` runs the shader,
which has a bounds check, over a picture of 100 by 75 held in a buffer, with the groups `GroupsFor` gives. It passes
when every pixel was brightened exactly once, the 64 words after the picture are untouched, your Lesson 55
`ValidateDispatch` finds nothing wrong with the dispatch, and the validation layer reports nothing. It builds on your
Lesson 55, so FixIt runs it only once `TestEngine.bat 55` has passed. Fix `Groups.hpp`; leave `main.cpp` as it is.

@output
12 by 9 groups cover 96 by 72 pixels of the 100 by 75: 588 pixels are never brightened, the last 4 columns and the last
3 rows. Nothing else complains: `ValidateDispatch` and the validation layer find nothing wrong, because too few groups
break no rule.

@hint1
Lesson 55, Step 3: 1000 items at 64 a group, rounded down. What is 100 / 8, and what is left over?

@hint2
100 / 8 is 12, with 4 left over: those 4 columns need a thirteenth group, part of which has nothing to do, which the
shader's bounds check is for. Your Lesson 55 `DispatchFor` rounds up.

@answer
```
inline FRG::Pipelines::DispatchSize GroupsFor(uint32_t width, uint32_t height)
{
    return FRG::Pipelines::DispatchFor(FRG::Pipelines::DispatchSize{width, height, 1u}, FRG::Pipelines::DispatchSize{8u, 8u, 1u});   // a part group counts
}
```

13 by 10 groups, 104 by 80 invocations: the 4 columns and 5 rows past the picture return at the bounds check.
