# Lesson 71, App B: rings of lanterns. Four rings of 64 lanterns, 512 x 512, blitted onto the 512 x 512 target. Ring g
# is group g, centred at (128 + 256 (g % 2), 128 + 256 (g / 2)); lantern L is at the angle (L + 0.5) / 64 of a turn,
# clockwise from the top, 87 pixels out. Rings 0 to 2 run the subject; ring 3 is the control.
lesson L71b Finding a race on purpose: rings of lanterns
render size 512 512 compute
shader Shaders/detector.comp

requires OpControlBarrier
title The subject and the detector wait at their barriers
why Every lane writes its own cell and reads its neighbour's, which another lane wrote. Only barrier() makes every lane of the group finish its writes before any reads, and it compiles to OpControlBarrier.
hint Four barrier() calls: after the reset of the count; in each trial after the publish and again at its end; and after the subgroups' adds, before lane 0 reads the count.

requires OpAtomicIAdd
title The count is added to atomically
why One lane of each subgroup adds its subgroup's sum to the group's count in shared memory, and lanes of different subgroups may add at the same moment. An atomic add keeps every add; a plain one may lose some, and a race detector with a race of its own is not one. atomicAdd compiles to OpAtomicIAdd.
hint atomicAdd(total, sum), by the one lane subgroupElect() chooses.

requires OpGroupNonUniformIAdd
title Each subgroup adds its lanes' counts in one operation
why subgroupAdd gives every lane of a subgroup the sum of the subgroup's values, with no shared memory and no barrier: one atomic a subgroup, not one a lane. It compiles to OpGroupNonUniformIAdd.
hint subgroupAdd(wrong), after the loop, where every lane of the group is active.

requires OpGroupNonUniformElect
title One lane of each subgroup adds its sum
why Every lane of a subgroup holds the same sum. If every lane added it to the count, the count would be the subgroup's size times too large. subgroupElect() is true in exactly one active lane, and compiles to OpGroupNonUniformElect.
hint if (subgroupElect()) atomicAdd(total, sum);

pixel 186 64 rgb 60 200 140 tol 2
title Ring 0 reads nothing wrong
why Lantern 7 of ring 0 is green when its lane read its neighbour's value for the trial in all 200 trials. Lane 7 reads lane 8's cell: on the course's GPU, lanes 0 to 7 and 8 to 15 run in different subgroups, so this is where a read too early shows there. With every barrier in place, no lane anywhere reads a wrong value.
hint The publish, then barrier(), then the read of cell other = (lane + 1) % 64, compared with other + trial, then barrier().

pixel 124 297 rgb 60 200 140 tol 2
title The detector reports no race that is not there
why Lantern 63 of ring 2 reads lane 0's cell, which the next trial's publish overwrites. Without the barrier at the end of each trial, lane 0 may publish trial t + 1 before lane 63 has read trial t, and the detector counts a race in a subject that has none: 199 wrong reads on the course's GPU, one in each trial but the last.
hint barrier() at the end of every trial, after the read: no lane publishes the next trial's value before every lane has read this trial's.

pixel 384 128 rgb 60 200 140 tol 2
title Ring 1 counts nothing
why The middle of ring 1 is green when the group's count is 0: every lane's count, summed by its subgroup, added once a subgroup. A wrong read anywhere in the ring, the subject's race or the detector's own, turns it red.
hint The publish, barrier(), the read, barrier(), in every trial; then subgroupAdd, one atomicAdd a subgroup, barrier(), and lane 0 writes the count.

pixel 388 471 rgb 255 59 48 tol 2
title The control's every read is wrong
why Ring 3 is the control: its subject adds 1000 to every value it publishes, so every read it makes is wrong in every trial, on any GPU, race or none. Lantern 31 is full red: 200 wrong reads of 200. A detector that counts less here misses reads.
hint Group 3 publishes lane + trial + 1000; the read compares with the neighbour's lane + trial, as in every group.

pixel 384 384 rgb 242 193 78 tol 2
title The control counts every read: 12800
why The middle of ring 3 is gold when the group's count is exactly 64 lanes x 200 trials: every subgroup's sum added once, after every subgroup's add. Purple means another number: a sum added by every lane of a subgroup, a running total where the whole sum belongs, or a count read before the last subgroup added. (A count that did not start at 0 would show here too; on the course's GPU shared memory held 0, and it did not.)
hint subgroupAdd, then subgroupElect and atomicAdd, then barrier(), then lane 0 writes the count.
