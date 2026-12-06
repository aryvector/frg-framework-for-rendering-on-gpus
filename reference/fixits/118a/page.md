kind: debug
title: Two structures in the same bytes
whose: a colleague's placement

A colleague's `Place.hpp` places bottom-level structures in one storage buffer, for a tool that packs a scene's
meshes: each at a multiple of 256, as the specification asks. The second structure starts inside the first.
`main.cpp` places Lesson 118's three structures, 320, 208 and 152 bytes, with the colleague's `PlaceStructures`,
checks each offset against the 256-byte rule and each pair for shared bytes, and passes when nothing is wrong. It needs
no engine. Fix `Place.hpp`; leave `main.cpp` as it is.

@output
The offsets, 0, 256 and 256, are all multiples of 256, and still every pair shares bytes: the second and the third both start inside the first.

@hint1
Lesson 118, Step 8: rounded which way, to the next multiple of 256?

@hint2
`at & ~255` clears the low bits: it rounds down, to the multiple at or below where the last structure ended: 320 to 256, inside
the first structure, and 464 to 256 again. A structure has to start at the multiple at or above where the last one ended.

@answer
```
        at = (at + 255u) & ~uint64_t(255u);
```

Adding 255 first carries past the next multiple unless `at` is one already: 320 becomes 512, 512 stays 512. The mask is
exact here because 256 is a power of two and fixed; for an alignment read from the device, Lesson 118's plan divides
instead, which is right for any alignment.
