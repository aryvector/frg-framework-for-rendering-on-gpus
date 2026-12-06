kind: debug
title: Every draw overlaps the next
whose: a colleague's overlap rule

A colleague's `Overlap.hpp` is a CPU copy of Lesson 107's overlap rule, for a test of a culling pass's output: "two
commands overlap when each one's range reaches the other's". On commands that sit side by side in the instance list,
every one is flagged. `main.cpp` takes the three commands Lesson 93's generation made, triangles in slots 0 to 9, quads in
10 to 20, diamonds in 21 to 31, and one pair that does share slots, and asks the colleague's `Overlap` of each pair. It
passes when it answers as the slots do. It needs no engine. Fix `Overlap.hpp`; leave `main.cpp` as it is.

@output
The triangles and the quads overlap, it says, and the quads and the diamonds: two pairs that share no slot.

@hint1
Lesson 107, Step 8: in the overlap test, is the comparison `<` or `<=`, and what is `firstInstance + instanceCount`?

@hint2
`firstInstance + instanceCount` is the slot after the last one drawn: the triangles' 10 is the quads' first, not the
triangles' last. With `<=`, a range that ends where the next begins counts as reaching it, and every command a culling
pass lays down after another is flagged. Strictly less: each start before the other's end.

@answer
```
    return a.firstInstance < b.firstInstance + b.instanceCount && b.firstInstance < a.firstInstance + a.instanceCount;
```

Both comparisons strict, since both ends are one past the last slot. The same reason makes the range rule `<=`: a range
whose end equals the list's size ends at the slot after the list's last, so it still lies inside the list.
