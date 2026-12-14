# fixit.spec - given. One group of 64; the value at place k is 1 + k % 3, place being Lesson 62's. Row 0: the places
# whose value is 3, packed in order from column 0, each as a grey of place + 1; the rest of row 0 black.
lesson L63 The list starts one late
render size 64 1 compute dispatch 1 1 1

pixel 0 0 rgb 3 3 3 tol 0
title The list starts at column 0
why The first value 3 is at place 2: column 0 holds 3. Black here means the list started a column late.
hint A kept value's slot is the kept values before it: the bits of the ballot below its own.

pixel 1 0 rgb 6 6 6 tol 0
title The second kept value is next to it
why The second 3 is at place 5: column 1 holds 6.
hint The same slot rule for every kept value.

pixel 20 0 rgb 63 63 63 tol 0
title The last of the 21 is in column 20
why 21 places hold a 3, the last at place 62: column 20 holds 63. Its slot counts the kept values of every subgroup before its own.
hint Each subgroup's count, from shared memory, added to the slot within the subgroup.

pixel 21 0 rgb 0 0 0 tol 0
title Nothing is written past the list
why 21 kept, columns 0 to 20. A 63 at column 21 means the last one landed a column late.
hint The slot of the first kept value is 0.

requires OpGroupNonUniformBallotBitCount
title The slots come from the ballot's bit counts
why As in Lesson 63.
hint subgroupBallotExclusiveBitCount.
