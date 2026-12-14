# fixit.spec - given. Four groups of 64; each sums its values, 1, 2 and 3 in turn from 1 + group, and its invocation 0
# writes the sum at its group's column of row 0, as a grey of sum / 255: Lesson 58's sums.
lesson L58 Their sums are half
render size 4 1 compute dispatch 4 1 1

pixel 0 0 rgb 127 127 127 tol 0
title Group 0 sums all 64 of its values
why 22 ones, 21 twos and 21 threes: 127. 63 is the sum of the first 32 alone.

pixel 1 0 rgb 128 128 128 tol 0
title Group 1 sums all 64 of its values
why Its values start at 2: 21 ones, 22 twos and 21 threes, 128.

pixel 2 0 rgb 129 129 129 tol 0
title Group 2 sums all 64 of its values
why Its values start at 3: 21 ones, 21 twos and 22 threes, 129.

pixel 3 0 rgb 127 127 127 tol 0
title Group 3 sums all 64 of its values
why Group 3's values are group 0's again: 127.

requires OpControlBarrier
title Each step of the tree waits for the one before it
why A step reads what the step before it wrote: a barrier between them, reached by every invocation.
