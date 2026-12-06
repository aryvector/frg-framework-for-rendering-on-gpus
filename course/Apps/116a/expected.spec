# Lesson 116, App A: swaying grass. The target is 512 x 512 (the default). RunApps runs 31 frames and captures the
# last, frame 30, 1.25 seconds in: the gust's crest is at the right of the meadow, and the leaf has crossed most of
# the way from the left. The expected colours are the reference app's on the course's GPU.
lesson L116a Build, update, compaction: swaying grass
render size 512 512 compute
shader Shaders/meadow.comp
args --frames 31

requires OpRayQueryProceedKHR
title The shader walks each ray through the top level
why A ray query does nothing until it is walked: rayQueryProceedEXT is the walk, through the top level and the bottom levels under it. It compiles to OpRayQueryProceedKHR. A query never walked commits no hit: no blade and no leaf would ever be drawn. Measured without it: stage 3 stops here (Lesson 116, Step 6).
hint Start the query with rayQueryInitializeEXT, then call rayQueryProceedEXT until it returns false.

pixel 183 301 rgb 55 95 25 tol 8
title A blade leans where frame 30's gust has bent it
why This pixel is on a blade near the front of the meadow, bent over by the gust as it is 1.25 seconds in. In the first frame's shape, which the bottom level was built from, this pixel is bare ground. The bottom level is only as current as its last build or refit: with no refit each frame, with the new points never copied into the vertex buffer, with the time taken as 0, or with the frame's index taken as seconds, this pixel was the ground's rgb(62, 51, 30) (all measured, Lesson 116, Step 6).
hint Each frame: shape the blades for this frame's time, copy the points into the vertex buffer, then refit the bottom level, mode UPDATE, before the trace.

pixel 477 295 rgb 65 53 32 tol 8
title Where a blade stood in the first frame, the ground shows now
why This pixel, at the meadow's right edge, was on a blade in the first frame's shape; by frame 30 the gust has bent that blade away, and the pixel is bare ground. A bottom level not refitted, or refitted to points never copied into its buffer, still holds the blade here, rgb(67, 104, 29) (measured, Lesson 116, Step 6).
hint The refit reads the vertex buffer as it is when the command runs: write it first, in the same frame.

pixel 208 182 rgb 230 97 20 tol 8
title The leaf is where frame 30 has carried it
why This pixel is on the leaf, which the wind has carried 1.75 to the right of where it started. The leaf's place is its record in the instance buffer, and the top level holds a copy of it from its last build or update: with no update each frame, with the new record never copied into the instance buffer, or with a frame time that never moves, the leaf stayed where it started and this pixel was ground (all measured, Lesson 116, Step 6).
hint Each frame: make the leaf's record for this frame's time with MakeInstance, copy the records into the instance buffer, then update the top level, after the refit.

pixel 11 176 rgb 84 69 41 tol 8
title The leaf has left where it started
why This pixel, at the left edge, is where the leaf was in the first frame: now it is bare ground. A frame time that never moves, the top level never updated, or the leaf's record never written again: each left the leaf here (measured, Lesson 116, Step 6). Frame N is at N / 24 seconds.
hint The time comes from the frame's own index: frame.Index() divided by 24.
