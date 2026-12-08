kind: debug
title: The opaque pass is dropped
whose: a colleague's frame

A colleague's `Frame.hpp` describes a frame as Lesson 65's passes: a `depth prepass`, which first writes only the
depth (how far away the nearest surface is at each pixel), the opaque objects, the transparent ones blended over them,
and a tonemap into the picture the frame keeps. `main.cpp` asks your Lesson 65
`PassesNeeded` which passes the picture needs, and `TopologicalOrder` for an order. Every pass contributes to what
ends up on screen, so it passes when all four are needed and the order is valid. It builds on your Lesson 65, so
FixIt runs it only once `TestEngine.bat 65` has passed. Fix `Frame.hpp`; leave `main.cpp` as it is.

@output
`opaque` is not needed: a graph that trusted this would never draw the opaque objects, and the transparent ones would
be blended over whatever the colour target held.

@hint1
Lesson 65, Step 4: which access takes a resource out of the set of values still needed, and which keeps it in?

@hint2
Walking back from the tonemap, `transparent` is needed for the colour. It says it writes the colour with `Write`, so
the colour's value before it is taken out of the set, and `opaque`, which wrote that value, is not needed. A blend
reads what is there: the transparent pass uses the opaque pass's colour.

@answer
```
        {"transparent",   {{Depth, Access::Read}, {Colour, Access::ReadWrite}}},   // blended over the opaque objects: it reads them
```

`PassesNeeded` was right about what it was told; what it was told was wrong. A pass's declared accesses are the whole
of what a graph knows, so a blend declared as a plain write loses the pass under it.
