# fixit.spec - given. One group of 64; the key at place p is (p * 11) % 7, place being Lesson 62's. Row 1: the keys
# sorted, smallest first, each as a grey of key + 1. Ten keys are 0, and nine each are 1 to 6.
lesson L64 The fours come before the ones
render size 64 3 compute dispatch 1 1 1

pixel 9 1 rgb 1 1 1 tol 0
title The ten zeros come first
why Ten keys are 0: columns 0 to 9 hold a grey of 1.
hint Every pass puts the keys whose bit is 0 first.

pixel 10 1 rgb 2 2 2 tol 0
title The ones follow the zeros
why The nine 1s are columns 10 to 18: a grey of 2. A 5 here is a key 4, the next key by its bits read backwards.
hint Which pass decides the order last, and so has the last word on it?

pixel 37 1 rgb 5 5 5 tol 0
title The fours are in the middle
why Columns 37 to 45 hold the nine 4s: a grey of 5.
hint The same rule as the 1s.

pixel 63 1 rgb 7 7 7 tol 0
title The largest key is last
why The nine 6s are columns 55 to 63: a grey of 7.
hint The highest bit matters most to the order, so its pass must be the one whose order stands: the last.

requires OpGroupNonUniformBallotBitCount
title The places come from the ballot's bit counts
why As in Lesson 64.
hint subgroupBallotExclusiveBitCount.
