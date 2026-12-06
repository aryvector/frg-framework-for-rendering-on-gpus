# Lesson 57, App B: a histogram poster, 512 x 512. The picture, 470 x 250, lies at (21, 16); the chart's panel at
# (21, 280), 470 x 160, with the bars' viewport at (32, 285), 448 x 150: bin k's bar is the 6 pixels from 32 + 7k,
# rising from row 434. The sweep's eight tiles, 50 x 36, start at (21 + 60c, 452).
lesson L57b Workgroups and shared memory: a histogram poster
render size 512 512 compute
shader Shaders/histogram.comp

requires OpAtomicIAdd
title Each pixel is counted with an atomic add
why 256 invocations of a group add to 64 bins in shared memory, and many of them add to the same bin at the same moment. A plain read, add and write loses every add another invocation made between its read and its write; atomicAdd does all three as one step. The groups' totals go into the buffer the same way, every group at once.
hint atomicAdd(bins[the pixel's bin], 1u) in shared memory, then atomicAdd(counts[i], bins[i]) into the buffer: both compile to OpAtomicIAdd.

requires OpControlBarrier
title The bins are zeroed before anyone counts, and counted before anyone reads them
why Shared memory starts with whatever it held, so 64 invocations set the bins to 0 first; then every invocation adds to a bin another invocation zeroed; then 64 invocations read bins every invocation added to. Each of those hand-overs needs every invocation of the group to have finished the step before: barrier(), twice.
hint barrier() after the bins are zeroed and again after the pixel is counted, both where every invocation of the group reaches them, outside any if.

pixel 340 141 rgb 255 245 204 tol 4
title The picture is painted and on the poster
why Pixel (340, 141) of the poster is pixel (319, 125) of the picture, inside the sun: the colour FFF5CC, give or take the grain of 3 levels. Anything else means the picture was not painted, or was put somewhere else on the poster.
hint paint.comp writes every pixel of the 470 x 250 picture, and the blit puts it at (21, 16) at its own size.

pixel 139 310 rgb 142 120 186 tol 1
title The tallest bar reaches its count
why Bin 15 holds the most pixels, 12394 of the 117500, most of them the middle range of hills: its bar is the square root of 12394 over 128 of the chart's 150 rows, about 130.5, so it rises from row 434 to row 305, and (139, 310) is inside it, in bin 15's colour. An empty chart means the bars did not get their counts: one count an instance.
hint The counts buffer is vertex binding 0 with VK_VERTEX_INPUT_RATE_INSTANCE, stride 4, attribute 0 VK_FORMAT_R32_UINT; draw 6 vertices and 64 instances.

pixel 139 299 rgb 27 30 43 tol 1
title Above the tallest bar is the panel
why (139, 299) is six rows above bin 15's bar. A bar that reaches it was given more than the picture's count: measured, with no fill before the frame's count, which then adds to the sweep's last count, and with the shared bins never set to 0.
hint Fill the counts with 0 before every count, and set each group's 64 bins to 0 before anyone counts into them.

pixel 440 405 rgb 243 200 99 tol 1
title The sun has its bar
why The sun's 1260 pixels are in bins 57 to 59, 866 of them in bin 58: its bar is about 34.5 rows high, rows 401 to 434, at columns 438 to 443, in amber. It shows that every bar is in its place across the chart: the chart's viewport, 448 x 150 at (32, 285), maps bar k to the 6 columns from 32 + 7k.
hint The bars' viewport and scissor are the chart's rectangle, not the target's: set them after binding the pipeline, inside the rendering.

pixel 46 470 rgb 46 158 91 tol 1
title Case 1 x 1: one pixel, one group
why One group of 256 invocations for one pixel: 255 of them are past the area's edge and must count nothing, yet still reach both barriers. Green when the GPU's 64 bins equal the CPU's, red when any differs.
hint An invocation counts its pixel only when its x is below the area's width and its y below its height (the push constants); it reaches both barriers either way.

pixel 106 470 rgb 46 158 91 tol 1
title Case 15 x 15: less than a group
why 15 is one less than the group: rounded down, 15 / 16 is 0 groups, and nothing is counted. Rounded up, 1 group, with 31 invocations past the edge.
hint The groups come from DispatchFor of the area's size, rounded up.

pixel 166 470 rgb 46 158 91 tol 1
title Case 16 x 16: exactly one group
why The case where every invocation has a pixel: the bounds check, the rounding and the edge are all untested here. A count that is right only here is a count that is right only for multiples of 16.
hint Nothing new: this case passes when the counting itself is right.

pixel 226 470 rgb 46 158 91 tol 1
title Case 17 x 17: one past a group
why 17 needs 2 groups each way, 4 groups for 289 pixels, 735 invocations with no pixel. Rounded down it counts 256 pixels; without the bounds check, 1024.
hint DispatchFor rounds up; the bounds check stops every invocation past 17 on x or on y.

pixel 286 470 rgb 46 158 91 tol 1
title Case 1 x 250: one column
why A column a pixel wide: 16 groups down, one invocation in sixteen with a pixel (in the last group, 10 of 256).
hint The bounds check is on x and on y, each against the area's own size, not the picture's.

pixel 346 470 rgb 46 158 91 tol 1
title Case 470 x 1: one row
why A row a pixel high: 30 groups across, 470 pixels; the last group has 6 columns, and 15 of each group's 16 rows have none.
hint As for the column, the other way round.

pixel 406 470 rgb 46 158 91 tol 1
title Case 33 x 47: neither side a multiple
why 33 is 2 groups and 1 column, 47 is 2 groups and 15 rows: 3 x 3 groups for 1551 pixels, the last column of groups with one column of pixels, the last row with 15 rows.
hint As for 17 x 17.

pixel 466 470 rgb 46 158 91 tol 1
title Case 470 x 250: the whole picture
why The poster's own count, 30 x 16 groups for 117500 pixels: the one the bars show.
hint As for 17 x 17; this case also sees every bin the picture has.
