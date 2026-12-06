kind: debug
title: The backdrop is drawn as a head
whose: a colleague's branch

A colleague's `Branch.hpp` is a CPU copy of Lesson 127's inline branch: what a pipeline's binding table chose by
records, chosen by the committed hit's custom index and geometry index. The arrows are custom indices 0 and 1, each of
two geometries, head 0 and shaft 1; the backdrop is custom index 2, one geometry. The backdrop comes out red, as a head.
`main.cpp` asks `Which` about every hit the scene can commit and passes when each is the part it is. It needs no
engine. Fix `Branch.hpp`; leave `main.cpp` as it is.

@output
Every arrow's part is right; the backdrop, custom index 2, geometry 0, is drawn as a head.

@hint1
Lesson 127, Step 1: a geometry index says which part of an instance's bottom level was hit. Which instance's?

@hint2
Geometry indices are counted within each bottom level: the backdrop's only geometry is index 0, as the arrow's head is.
The colleague decides by the geometry first, so the backdrop never reaches its own test. Decide the instance first, by
its custom index, as the binding table did with the record offset.

@answer
```
    if (customIndex == 2u) return Part::Backdrop;     // the instance first: its geometry 0 is not a head
    return geometryIndex == 0u ? Part::Head : Part::Shaft;
```

The backdrop is now taken by its custom index, before any geometry is looked at.
