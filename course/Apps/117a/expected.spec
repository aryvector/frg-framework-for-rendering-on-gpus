# Lesson 117, App A: a growing sunflower. The target is 512 x 512 (the default). RunApps runs 16 frames and captures the
# last, frame 15: 640 seeds, refitted after the rebuild of frame 14, and the chart of frames 0 to 14. The expected colours
# are the reference app's on the course's GPU. No check reads a time: the bars' heights are this machine's, and change
# from run to run; the checks read only each bar's colour, at its foot.
lesson L117a When build cost dominates: a growing sunflower
render size 512 512 compute
shader Shaders/sunflower.comp
args --frames 16

requires OpRayQueryProceedKHR
title The shader walks each ray through the top level
why A ray query does nothing until it is walked: rayQueryProceedEXT is the walk, through the top level and the bottom level under it. It compiles to OpRayQueryProceedKHR. A query never walked commits no hit, and no seed would ever be drawn (measured, Lesson 117, Step 6).
hint Start the query with rayQueryInitializeEXT, then call rayQueryProceedEXT until it returns false.

pixel 256 75 rgb 202 147 33 tol 8
title The newest seeds are in the head
why This pixel, at the top of the head, is on a seed of the last growth, which frame 14 added: seeds 560 to 639. Frame 14 rebuilt the bottom level with them and frame 15 refitted it. With the geometry described every frame for the first growth's seeds, or the top level built in frame 0 only, which keeps the bounds of frame 0's head, no seed is here: the head's backing, rgb(33, 17, 5) (measured, Lesson 117, Step 6).
hint When the head has more seeds than at its last build, describe the geometry again for the new count and rebuild: mode BUILD. A refit cannot add a triangle.

pixel 273 93 rgb 177 126 29 tol 8
title A seed is where frame 15's swirl has carried it
why This pixel is on a seed as frame 15 places it; in frame 14 it was a gap between seeds. Frame 15 adds no seed, so its bottom level is refitted: an update over the points the CPU wrote for frame 15. With the points never copied into the vertex buffer, the seeds stay where MakeHead placed them, and this pixel is the backing, rgb(33, 17, 5) (measured, Lesson 117, Step 6).
hint Every frame: place the seeds for this frame, copy the points into the vertex buffer, then build or refit before the trace.

pixel 322 112 rgb 33 17 5 tol 4
title Where a seed was in frame 14, the head's backing shows now
why In frame 14 a seed covered this pixel; frame 15's swirl has carried it away. With the points never copied into the vertex buffer, or read by a stride of 16 bytes where a point is 12, a seed is still here (measured, Lesson 117, Step 6).
hint The refit reads the vertex buffer as it is when the command runs: write it first, in the same frame.

pixel 31 500 rgb 242 115 31 tol 6
title Frame 0's bar is a rebuild, and its time was read
why The chart's first bar is frame 0's: its head was built for the first time, so its bar is orange. A bar has a colour of its kind only when its time was read and is a time: both of its region's timestamps available, and the region inside the frame's own, as ValidateTimings checks. With the region's End written before its Begin, or the region never ended, every bar is red, rgb(217, 26, 26): no time (measured, Lesson 117, Step 6).
hint Read the timer at the start of the next frame, before this frame's commands reset it, and keep each time with the work of the frame that wrote it.

pixel 61 500 rgb 51 178 217 tol 6
title Frame 1's bar is a refit
why Frame 1 has the same seeds as frame 0, which only swirled: its bottom level was refitted, and its bar is blue. A head rebuilt every frame draws an orange bar here (measured, Lesson 117, Step 6).
hint A head with as many seeds as at its last build is refitted: mode UPDATE, the structure as its own source.

pixel 421 500 rgb 51 178 217 tol 6
title Frame 13's bar is a refit
why Frame 13 has the same 560 seeds as frame 12: a refit, blue. A head rebuilt every frame draws an orange bar here too (measured, Lesson 117, Step 6).
hint The decision is made every frame: compare this frame's seeds with those of the last build.

pixel 451 500 rgb 242 115 31 tol 6
title Frame 14's bar is a rebuild
why Frame 14 added the last growth: 640 seeds where frame 13 had 560, so a rebuild, orange. It is the last bar: frame 15's own time is read only after its work has run, and no frame follows to read it. A region never ended gives no time, and a red bar (measured, Lesson 117, Step 6).
hint The bar of frame N is written in frame N + 1, from the timer frame N's commands wrote.
