kind: debug
title: The stripes go flat
whose: a colleague's rate check

A colleague's `Rates.hpp` is a CPU copy of Lesson 102's rate decision, for checking rate images in a test: "one
neighbour a pixel, the one to the right: half the reads". `main.cpp` makes Lesson 102's frame: the same pixels as
`previous_frame.png`, without its speck, which none of these tiles holds. It asks the colleague's `TileRate` for one
tile of each quadrant and for the flat tile at (7, 7), and compares each with the rate Lesson 102's checks expect. It passes when all five agree. It needs no engine. Fix
`Rates.hpp`; leave `main.cpp` as it is.

@output
The horizontal stripes' tile gets 10, 4 by 4, where full rate, 0, is expected. The other four tiles are right.

@hint1
Lesson 102, Step 4: which mistake gave the horizontal stripes 4 by 4, and how many pixels did the emulation then put off?

@hint2
The horizontal stripes change only from one row to the next. Each pixel equals the one to its right, so the step seen is
0 and the tile looks flat. The vertical stripes are right only because they change across. Compare each pixel with the
one below it as well, inside the tile.

@answer
```
            if (x + 1 < 8) step = std::max(step, std::fabs(f.At(px + 1, py) - f.At(px, py)));   // the neighbour to the right
            if (y + 1 < 8) step = std::max(step, std::fabs(f.At(px, py + 1) - f.At(px, py)));   // and the one below
```

Both neighbours, inside the tile: detail in either direction counts. Twice the reads of the colleague's, and still the
same 64 pixels.
