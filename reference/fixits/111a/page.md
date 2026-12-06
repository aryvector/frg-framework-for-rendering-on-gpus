kind: debug
title: Every object one slot late
whose: a colleague's rank

A colleague's `Rank.hpp` is a CPU copy of Lesson 111's rank, for a test that predicts the sorted list: "the objects that
come before me: smaller keys, and equal keys up to my own index". Every object lands one slot late, and slot 0 is empty.
`main.cpp` has six objects, five visible, of two materials and two meshes, ranks each visible one with the colleague's
`Rank`, and compares the list that makes with a stable sort of the same objects. It passes when the two lists agree. It
needs no engine. Fix `Rank.hpp`; leave `main.cpp` as it is.

@output
The colleague's list starts with an empty slot, and every object is one slot after the stable sort's.

@hint1
Lesson 111, Step 1: which objects does a rank count?

@hint2
A rank counts the objects that come before this one. With `k <= o`, the object also counts itself (its key is equal to
its own, and its index is not smaller), so every rank is one too many: slot 0 is never written, and the last object lands
one past the end of the visible ones. Strictly smaller indices only.

@answer
```
        if (Key(objects[k]) < Key(objects[o]) || (Key(objects[k]) == Key(objects[o]) && k < o)) ++rank;
```

`k < o`: the objects before this one, never itself. On the GPU the colleague's version would also write one slot past
the visible objects, over a slot that should be black.
