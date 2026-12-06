# Lesson 58, App B: ribbons of running totals. The target is 512 x 512 (the default): 121 columns from x = 16, 4 pixels
# apart, the baseline at y = 488, one pixel a unit of height.
lesson L58b Reductions and prefix sums: ribbons of running totals
render size 512 512 compute
shader Shaders/ribbons.comp

requires OpGroupNonUniformIAdd
title The running totals come from subgroup operations
why Inside a subgroup the running total of the heights is one operation, subgroupInclusiveAdd, and its whole total another, subgroupAdd; both compile to OpGroupNonUniformIAdd. Without them the scan is not the one the lesson asks for.
hint subgroupInclusiveAdd(height) for this band and the ones before it in its subgroup; subgroupAdd(height), outside any if, for the subgroup's total. Both need GL_KHR_shader_subgroup_arithmetic.

requires OpControlBarrier
title The subgroups' totals are written before they are read
why Each subgroup's total is written to shared memory by one of its invocations and read by the invocations of every later subgroup. barrier(), which compiles to OpControlBarrier, holds the whole group until every total is written.
hint One barrier(), after the totals are written and before the loop that adds the totals of the subgroups before this one; outside any if.

pixel 276 482 rgb 90 42 130 tol 2
title The bottom ribbon is band 0, on the baseline
why Column 65 (x = 276) has band 0 from y = 488 up to 477, 11 high; this pixel is in its middle. Band 0's lower edge is the running total of no bands at all, 0: the baseline. A lower edge that counts the band's own height lifts every band by its own height and leaves a gap here.
hint A band's lower edge is the sum of the bands under it: the inclusive running total less the band's own height (an exclusive prefix sum).

pixel 224 263 rgb 237 132 48 tol 2
title Band 40 stands on the 40 bands under it
why Column 52 (x = 224) has band 40 from y = 269 up to 258: 219 units of the 40 bands below it, then 11 of its own. On the course's GPU, with subgroups of 8, band 40 is in the sixth subgroup: its edges are right only if the totals of the five subgroups before it are added to its subgroup's running total.
hint before = the totals of the subgroups with a smaller gl_SubgroupID, from shared memory, after the barrier; the lower edge is before + the inclusive total - the height.

pixel 28 98 rgb 204 186 130 tol 2
title The top ribbon is band 63, up to the column's total
why Column 3 (x = 28) has band 63 from y = 102 up to the top, 95: the column's whole total, 393. The top is the 65th vertex of the column, written by the invocation of band 63 with its inclusive total. With the totals of earlier subgroups missing, or the top never written (the buffer's zeros put it at the middle of the target), this pixel is something else.
hint The invocation whose band is 63 writes one more vertex, the 65th of its column: the running total with its own height in it.

pixel 28 92 rgb 18 20 28 tol 1
title Nothing above the column's total
why Three pixels above column 3's top, y = 95, the target keeps its clear colour, 12141C. A subgroup that counts its own total among the ones before it lifts every band above the first subgroup, and the top with them.
hint The loop over the subgroups before this one stops before this subgroup's own index.

region 224 260 228 268 spread 0 0.002
title Each ribbon is one colour
why This 4 x 8 rectangle lies inside band 40 between columns 52 and 53, across both triangles of the quad. Flat colour comes from each triangle's provoking vertex, its first; when that vertex is on the band's lower edge the whole quad is band 40's colour, and the rectangle's brightness does not vary at all.
hint Each triangle's first index is a vertex of the band's lower edge: b0, b1, t0 and b1, t1, t0. The colour is a flat output of the vertex shader and a flat input of the fragment shader.
