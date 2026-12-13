kind: debug
title: Two levels lose their last row
whose: a colleague's plan

A colleague's `TilePlan.hpp` plans a sparse image streamed whole: every tile of every level, one page each. "Each
level has half the tiles of the one before, across and down, and never fewer than one." `main.cpp` checks the plan
for Lesson 73's 1000 by 600 image of 10 levels, with tiles of 128 by 128 and no mip tail, with your engine:
`ValidateTileBindings` must find nothing, and every tile of every level must be in the plan once. It builds on your
Lesson 73, so FixIt runs it only once `TestEngine.bat 73` has passed. Fix `TilePlan.hpp`; leave `main.cpp` as it is.

@output
Level 1 has 8 of its 12 tiles planned, level 2 has 2 of its 4: the plan has 57 tiles where the image has 63, and the
first missing tile of each is in its last row.

@hint1
Lesson 73, Step 3: how many tiles down is level 0, and how many is level 1? Halve the first, and compare.

@hint2
Level 0 is 600 texels high, 5 tiles: 4.7, rounded up. Level 1 is 300 high, 3 tiles: 2.3, rounded up. Half of 5 tiles
is 2. Halving the count drops the rounding up that the part-full last row needed; the level's own extent keeps it.

@answer
```
        const VkExtent2D tiles = FRG::GpuMemory::TilesInLevel(layout, level);   // from the level's own extent, rounded up
        const uint32_t across = tiles.width;
        const uint32_t down = tiles.height;
```

`TilesInLevel` halves the texels, with a floor of 1, and then rounds each side up to whole tiles: the order Lesson 73,
Step 9 gives its reason for. The first line before the loop, `first`, goes.
