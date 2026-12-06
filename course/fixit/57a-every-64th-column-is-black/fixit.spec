# fixit.spec - given. Not the correct picture: the picture the bug report describes. It passes only for a blur that
# fails exactly as reported.
#
# The report: "Our horizontal blur looks correct across most of the image, but every 64th column is black where it
# should be a dark grey. It is always the same columns, 63, 127 and 191, and always exactly black rather than merely
# dark. The column immediately after each of them, 64 and 128, looks correct. It reproduces identically on every
# machine and every run, so it is not a race. We have not changed the synchronisation."
lesson L57 Every 64th column is black
render size 256 64 compute dispatch 4 64 1

pixel 4 32 rgb 255 255 255 tol 4
title Away from the boundaries the blur is untouched
why The fault is local. A program that is wrong everywhere is a different bug, and reproducing the wrong one teaches nothing about this one.
hint Whatever you change must affect only invocations near the edge of a group.

pixel 63 32 rgb 0 0 0 tol 4
title The last column of each group reads zero
why The correct blur gives 85 here: one of its three samples, column 64, is white. The report says black, so that one white sample is replaced by a black one, the same way on every machine.
hint 85 is one third. The only sample that is not zero must become a zero.

pixel 127 32 rgb 0 0 0 tol 4
title It repeats at every group boundary
why The report says every 64 columns. One bad column is a different bug.
hint Whatever you did should happen in every group, not only the first.

pixel 64 32 rgb 170 170 170 tol 6
title The first column of each group is unaffected
why The report says so. Note what it cannot see: at x = 64 the left halo should hold column 63, which is black, so a left halo that loaded another black column would give the same 170.
hint Two invocations of each group load a halo value. Work out what the left one should load at x = 64 before deciding whether it matters.

requires OpControlBarrier
title The barrier is still present
why The report says it happens identically on every machine and every run: not a race. A reproduction that removes the barrier may give similar pixels for another reason, and would reproduce the wrong bug.
hint Leave the synchronisation alone. The fault is in what is loaded, not when.
