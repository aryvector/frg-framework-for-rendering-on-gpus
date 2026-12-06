kind: debug
title: The furnace dims with every sample
whose: a colleague's pixel

A colleague's `Pixel.hpp` averages the paths of one pixel, each through Lesson 134's bounce loop: a miss adds the
throughput times the sky and ends the path; a hit adds the throughput times its emission, then multiplies the
throughput by its albedo. `main.cpp` asks it for three pixels whose answers are known: a furnace pixel of one sample,
the same pixel of four samples, and a pixel whose four samples all see only the sky. It needs no engine. Fix
`Pixel.hpp`; leave `main.cpp` as it is.

@output
One furnace sample comes out exactly right, and four of the same sample come out far too dark; the sky is right.

@hint1
Lesson 134, Step 5's table: which mistake leaves the furnace darker than its formula, and the panel seen by its first
sample only?

@hint2
The throughput is made once, before the loop over the samples, so the second path starts with what the first one left:
0.8 to the fifth power in red, 0.33. Every path starts with all of the light, (1, 1, 1). The sky pixel hides it, because
its paths end at their first step, before any albedo is multiplied in.

@answer
```
    Rgb sum{0.0f, 0.0f, 0.0f};
    for (const Path& path : samples)
    {
        Rgb throughput{1.0f, 1.0f, 1.0f};                           // each path starts with all of the light
        Rgb radiance{0.0f, 0.0f, 0.0f};
```

The four-sample furnace pixel now comes out (0.6723, 0.3875, 0.2499), as one sample does.
