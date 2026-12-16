kind: debug
title: The far floor is too sharp
whose: a colleague's mip level, on the CPU

A colleague's `Level.hpp` works out on the CPU the mip level the sampler will take, "to choose which levels to stream
in": from the two rates of change of a texture coordinate, a pixel right and a pixel down, and the texture's size.
`main.cpp` asks it for five pixels of a floor seen from above, Lesson 96's checker of 64 by 64 texels and 7 levels,
against the level the sampler takes. It passes when all five agree. It needs no engine. Fix `Level.hpp`; leave `main.cpp`
as it is.

@output
Four of the five levels too fine, by more the further back the pixel is, up to 3: 0 for 1 near the camera, 1 for 3
halfway back, 2 for 5 far back, 3 for 6 at the horizon. Only the pixel whose two rates are equal agrees.

@hint1
Lesson 96, Step 2: which of the two rates did the level follow, and which one, left out, changed the fewest pixels?

@hint2
The sampler takes its level from the larger rate: a pixel must average every texel it spans, in the direction it spans
the most. On a floor seen from above that is the vertical rate. At the horizon the two rates are 8 and 512 texels a
pixel, 64 times apart: the finer gives level 3, the larger level 9, held to the last level, 6.

@answer
```
    const float texels = std::max(alongX, alongY);                          // the larger of the two, as the sampler takes
```

The larger rate, as the sampler takes it: then a level the colleague's streamer leaves out is one no pixel asks for.
