kind: debug
title: The glass is never skipped
whose: a colleague's mask test

A colleague's `Masks.hpp` is a CPU copy of the rule the specification gives for an instance's mask, for a tool that
lists which instances each kind of ray can see. It lists the glass for every ray, though the rays' cull mask has none of
its bits. `main.cpp` asks the colleague's `CanBeHit` about four pairs of masks, Lesson 115's, and compares each answer
with the one the rule gives. It passes when all four agree. It needs no engine. Fix `Masks.hpp`; leave `main.cpp` as it
is.

@output
Every pair comes out "can be hit", the first too: rays 0x01 against the glass's 0x02.

@hint1
Lesson 115, Step 1: which operation does the specification's rule put between the cull mask and the instance's mask?

@hint2
"The instance may only be hit if Cull Mask & instance.mask != 0": the bits the two masks share. The colleague's `|` is
the bits either has, which is not 0 whenever either mask is not 0, so nothing is ever skipped.

@answer
```
    return (cullMask & instanceMask) != 0u;
```

`&`: an instance is seen only by rays that share at least one of its bits, so 0x01 skips 0x02 and hits 0x03.
