# fixit.spec - given. One group of 64; the value at place k is 1 + k % 3, place being Lesson 62's; row 0, column k:
# the running total of the values at places 0 to k, as a grey of total / 255.
lesson L62 The running totals restart every 8
render size 64 1 compute dispatch 1 1 1

pixel 2 0 rgb 6 6 6 tol 0
title The first three values add up
why 1 + 2 + 3 is 6. On a GPU whose subgroups are 4 wide or more, all three are in the first subgroup.

pixel 8 0 rgb 18 18 18 tol 0
title The total runs on past the first subgroup
why Places 0 to 7 add up to 15 and place 8 holds 3: 18. A 3 here means the total started again at place 8, where this GPU's second subgroup starts.
hint The values before a subgroup are summed by the subgroups before it: their totals, through shared memory.

pixel 16 0 rgb 33 33 33 tol 0
title And past the second
why Places 0 to 16 add up to 33.
hint Every subgroup before this one, not only the one just before.

pixel 63 0 rgb 127 127 127 tol 0
title The last total is the group's sum
why All 64 values: 127, the group sum of Lesson 58.
hint gl_SubgroupID subgroups come before this one.

requires OpGroupNonUniformIAdd
title The running totals are subgroup operations
why subgroupInclusiveAdd, as in Lesson 62.
hint #extension GL_KHR_shader_subgroup_arithmetic : require.

requires OpControlBarrier
title The subgroups' totals are shared with a barrier
why Each subgroup's sum is written to shared memory by one of its invocations and read by the subgroups after it: one barrier between, after the if, reached by every invocation. Without it a subgroup may read a total not yet written. A shader without it can still draw the right totals on this GPU, so only this check sees it.
hint barrier() after the if that writes the totals, before any total is read.
