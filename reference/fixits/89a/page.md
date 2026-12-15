kind: debug
title: Meshlets go missing
whose: a colleague's launch arithmetic

A colleague's mesh shader finds its meshlet from its group's place in the launch, and `Meshlets.hpp` has the same
arithmetic in C++, `MeshletOf`, which their tests use to check a launch before it is drawn. `main.cpp` spreads a launch
for 2500 meshlets with your Lesson 89 `SplitGroupCount`, on a GPU whose x limit is 1000, then walks every group of the
launch as the GPU would and asks `MeshletOf` which meshlet it draws. It passes when every meshlet is drawn exactly once.
It builds on your Lesson 89, so `FixIt.bat 89a` runs it only once `TestEngine.bat 89` has passed. Fix `Meshlets.hpp`;
leave `main.cpp` as it is.

@output
The launch is 834 by 3. 334 groups exit as if past the last meshlet, and 332 meshlets are never drawn, the first of
them 834.

@hint1
Lesson 89, Step 2: which number gives each group its place, the launch's width or the limit's? Then: how wide is each
row of this launch?

@hint2
`SplitGroupCount` made rows of 834, the fewest groups that cover 2500 in three rows, not rows of 1000. `MeshletOf`
counts each row as 1000 wide, so row 1 starts at meshlet 1000 and row 2 at 2000: meshlets 834 to 999 and 1834 to 1999
are skipped, 332 in all, and the last row's numbers run from 2000 to 2833, so its 334 groups from 2500 on exit.

@answer
```
inline uint32_t MeshletOf(uint32_t x, uint32_t y, uint32_t launchX)
{
    return x + y * launchX;   // a row is as wide as the launch, not as wide as the limit
}
```

`MeshletOf` was given the launch's width all along, `gl_NumWorkGroups.x` in the shader, and now uses it. Every meshlet
is drawn once, and only the two groups past meshlet 2499 exit.
