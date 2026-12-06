kind: debug
title: The second arrow's head is a shaft
whose: a colleague's offsets

A colleague's `Offsets.hpp` gives each instance its record offset, for a scene traced with some ray types; geometry
`g`'s ray type `r` is record offset + `g` × rayTypes + `r`. With two ray types, three arrows of two geometries each, and
a table of four-record blocks, the second arrow's head runs a shaft's hit group, and its shaft a head's. `main.cpp` asks
`Offsets` for the three arrows, works out every record a hit reads, and passes when no two hits read the same record. It
needs no engine. Fix `Offsets.hpp`; leave `main.cpp` as it is.

@output
The arrows' blocks start 2 records apart, and each block of four overlaps the next: arrow 1's head reads record 2,
arrow 0's shaft's.

@hint1
Lesson 124, Step 1: how many records does an instance of two geometries need with two ray types?

@hint2
Geometry `g` of an instance needs one record for each ray type, so its block is `geometryCount × rayTypes` records. The
colleague moves on by `geometryCount` alone, which is Step 5's mistake: offsets planned for one ray type over blocks
planned for two.

@answer
```
        next += count * rayTypes;                     // a record for each geometry and each ray type
```

The blocks now start at 0, 4 and 8, and the twelve records are each read by one hit.
