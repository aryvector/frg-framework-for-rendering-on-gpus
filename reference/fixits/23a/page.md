kind: debug
title: The line test fails the new GPU
whose: a colleague's code

A colleague's `CheckLine`, in `LineCheck.hpp`, is the line check of the driver team's nightly suite: it compares the
pixels a GPU drew in Bresenham mode with the reference, your `BresenhamLine`. The suite has started failing on a new
GPU. `main.cpp` gives the check two lines such a GPU draws (the course's GPU drew them, Lesson 23, Step 4) and one line
with a pixel two rows out of place. It builds on your Lesson 23, so FixIt runs it only once `TestEngine.bat 23` has
passed. Fix `LineCheck.hpp`; leave `main.cpp` as it is.

@output
The check calls both of the GPU's lines wrong, each for one pixel at a tie, and calls the broken line wrong too. Two of
the three verdicts are mistakes: a nightly suite like this one fails a correct GPU every night, and the team learns to
ignore its line results, the broken line's among them.

@hint1
Lesson 23, Step 4: what does the specification require of a GPU's Bresenham line, and what does it only describe as
the ideal? Compare that with what `CheckLine` demands.

@hint2
The specification lets a GPU draw a line other than the diamond-exit rule's, within limits: each pixel within one unit
of the rule's, a count within one, never two in one column of an x-major line (one row of a y-major one). At a tie the
course's GPU sometimes takes the other pixel, which those limits allow. `CheckLine` demands equality. Your Lesson 23
already has a check of the limits.

@answer
```
inline std::vector<std::string> CheckLine(FRG::Rasterizer::Pixel from, FRG::Rasterizer::Pixel to, std::span<const FRG::Rasterizer::Pixel> drawn)
{
    return FRG::Rasterizer::CheckBresenhamLine(from, to, drawn);
}
```

`CheckBresenhamLine` (Lesson 23, Step 14) checks what the specification requires, not what one GPU happens to draw: it
passes both of the GPU's lines and still names the broken one's pixel. A reference rule tells you what the ideal is; a
test of hardware checks the tolerance the specification gives it.
