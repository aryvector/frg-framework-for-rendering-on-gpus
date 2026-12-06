kind: debug
title: The dimmest lights are never chosen
whose: a colleague's light picker

A colleague's `Pick.hpp` chooses one light of many in proportion to its power, in one pass and constant memory, with
Lesson 145's reservoir. `main.cpp` offers four lights of power 1, 2, 3 and 4, in that order, 100,000 times, and passes
when each is kept its share of the power, 10%, 20%, 30% and 40%, within one percentage point. It needs no engine. Fix
`Pick.hpp`; leave `main.cpp` as it is.

@output
Lights 0 and 1 are never kept; light 2 is kept 33.6% of the time and light 3 66.4%.

@hint1
Lesson 145, Step 8: the weight is added to the sum before the keep test, not after. What is the sum when light 1 is
offered, and what does `u x sum < 2` then say?

@hint2
Tested before it is added, the sum leaves the offered light out. Light 0 meets a sum of 0: always kept. Light 1 meets
1, and `u x 1 < 2` holds for every u: always kept, so light 0 is always replaced. Light 2 meets 3, and `u x 3 < 3`
always holds too. Only light 3 is a real choice, `u x 6 < 4`, two times in three: 66.7% for light 3, 33.3% for light 2.
Add the power first: light k is then kept with its power over everything offered so far, itself included, and each
ends up kept its share of the total.

@answer
```
    pick.powerSum += power;                                        // the total first: the light's share is of it
    if (u * pick.powerSum < power) pick.light = k;
```

Each light is now kept its share: 10.2%, 20.1%, 29.8% and 39.9%.
