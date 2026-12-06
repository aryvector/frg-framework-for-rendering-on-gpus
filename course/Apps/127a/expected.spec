# Lesson 127, App A: twins. One scene, a checkered floor and three balls in a low sun, drawn twice in each frame: the
# left view by a ray tracing pipeline (a ray generation shader, two miss shaders, two hit groups, a binding table),
# the right view inline, by one compute shader with ray queries. Each view is 320 x 320; under them, a strip of 80
# rows shows the last frame's two times as bars and a tile that is green when the last frame's two views were the
# same, pixel for pixel. 640 x 400 (the args line), three frames: the capture is frame 2, whose strip shows frame 1's
# numbers. The expected colours are the reference app's on the course's GPU. No check reads a time: a bar's length is
# this machine's, and changes from run to run; the checks read the colour at each bar's foot, which says whether its
# time was read and was a time.
lesson L127a When inline beats a pipeline: twins
render size 640 400 compute
shader Shaders/inline.comp
args --width 640 --height 400 --frames 3

requires OpRayQueryInitializeKHR
title The inline view asks ray queries
why The right view is drawn by ray queries: rayQueryInitializeEXT starts each one, the camera's and the shadow's, and compiles to OpRayQueryInitializeKHR. A compute shader without one traces nothing.
hint rayQueryInitializeEXT(query, scene, flags, 0xFF, origin, tmin, direction, tmax), then rayQueryProceedEXT until it returns false.

requires OpRayQueryGetIntersectionInstanceCustomIndexKHR
title The inline view tells the floor from a ball by the custom index
why The pipeline chose the floor's or the balls' hit group by each instance's binding table offset; inline, the shader's branch chooses, by the number the app gave each instance for it: its custom index, which rayQueryGetIntersectionInstanceCustomIndexEXT reads. Here each instance's place in the top level happens to be its custom index, so rayQueryGetIntersectionInstanceIdEXT would draw the same picture; this check is what stops it (measured, Lesson 127, Step 6).
hint rayQueryGetIntersectionInstanceCustomIndexEXT(camera, true): 0 the floor, 1 to 3 a ball, its colour the table's entry one less.

pixel 160 20 rgb 114 153 211 tol 4
title The pipeline's view: the sky miss shader colours a ray that meets nothing
why A camera ray that meets nothing runs the miss shader its miss index names: 0, the binding table's first miss record, the sky. With the two miss records in the other order, the camera's rays run the shadow's miss shader, which writes its own payload, a number, where the camera's colour is: the sky is no longer the sky (measured, Lesson 127, Step 6).
hint The miss region: the sky's group first (miss index 0), the shadow's second (miss index 1); the camera's traceRayEXT gives miss index 0.

pixel 60 290 rgb 128 124 115 tol 4
title The pipeline's view: the floor in the sun
why This light square of the floor sees the sun: the floor's closest-hit shader traces a shadow ray towards it, and only the shadow miss shader, miss index 1, says the way is clear. Its colour is the square's (0.80, 0.78, 0.72) times 0.25 + 0.75 x sin 30 degrees.
hint The hit shader sets the shadow payload to 1, traces with miss index 1 and the flags opaque, first hit and skip closest hit; the shadow miss shader sets it to 0.

pixel 136 205 rgb 51 50 46 tol 4
title The pipeline's view: the red ball's shadow on the floor
why The shadow ray from this point of the floor meets the red ball on its way to the sun: no miss shader runs, the payload stays 1, and the square keeps only its ambient quarter, (0.80, 0.78, 0.72) x 0.25.
hint Set the payload to 1 before traceRayEXT: a ray that meets something runs no miss shader, and with skip closest hit, no hit shader either.

pixel 60 145 rgb 141 33 25 tol 4
title The pipeline's view: the red ball, by its own hit group
why A camera ray that hits a ball runs the hit record its instance's binding table offset chooses: 1, the balls' group, which colours by the custom index and shades by the normal away from the ball's centre. With every instance's offset 0, the balls are drawn by the floor's hit group, checkered (measured, Lesson 127, Step 6).
hint Each ball's instance: binding table offset 1 (the floor's 0); the hit region: the floor's group first, the balls' second.

pixel 200 135 rgb 47 107 202 tol 4
title The pipeline's view: the blue ball
why The blue ball is the third, custom index 3: the balls' hit shader colours it by kBalls[gl_InstanceCustomIndexEXT - 1].
hint The custom index is what the app gave MakeInstance: 1, 2 and 3 for the three balls, in the README's order.

pixel 480 20 rgb 114 153 211 tol 4
title The inline view: the sky where the query commits nothing
why Inline, the miss shader is a branch: where the camera's query committed no intersection, the sky's colour from the direction's height, the same arithmetic as sky.rmiss.
hint Test rayQueryGetIntersectionTypeEXT(camera, true) against gl_RayQueryCommittedIntersectionNoneEXT before reading anything of a hit.

pixel 380 290 rgb 128 124 115 tol 4
title The inline view: the floor in the sun
why The floor's branch asks a second query towards the sun: committing nothing, the point is lit. The same number as the pipeline's view, since the same rays meet the same triangles.
hint A function of its own: the second query, from the point, towards the sun, tmin 0.001, tmax 100, the flags opaque and first hit; lit where it commits nothing.

pixel 456 205 rgb 51 50 46 tol 4
title The inline view: the red ball's shadow on the floor
why The second query from this point meets the red ball. With the shadow query never walked, it commits nothing and the shadow is gone (measured, Lesson 127, Step 6).
hint After rayQueryInitializeEXT, rayQueryProceedEXT until it returns false, then read the committed type.

pixel 380 145 rgb 141 33 25 tol 4
title The inline view: the red ball
why The balls' branch: custom index 1, the colour kBalls[0], the normal away from the ball's centre, which rayQueryGetIntersectionObjectToWorldEXT(camera, true)[3] gives.
hint The centre is the last column of the object-to-world matrix: the ball's translation.

pixel 520 135 rgb 47 107 202 tol 4
title The inline view: the blue ball
why Custom index 3, kBalls[2], lit from the sun's side.
hint The same branch as the red ball's: only the custom index differs.

pixel 568 357 rgb 51 191 89 tol 4
title The two views are the same, pixel for pixel
why The panel compares every pixel of the left view with the same pixel of the right one and counts those that differ; the tile is green when the last frame's count was 0, red otherwise. The same rays against the same structures make the same decisions, whichever code makes them: every mistake that changes one view and not the other turns this tile red (measured, Lesson 127, Step 6).
hint Both ways must do the same arithmetic: the same camera, the same tmin and tmax, the same flags, the same colours.

pixel 24 345 rgb 242 140 38 tol 4
title The pipeline's trace was timed
why The upper bar is the pipeline's time in the last frame: orange when both of its timestamps came back and ValidateTimings found the region a time inside the frame's own; red when not. With its End recorded before its Begin, the bar is red (measured, Lesson 127, Step 6).
hint Region 1: Begin just before vkCmdTraceRaysKHR, End just after; read the timer at the start of the next frame, before Reset.

pixel 24 370 rgb 64 153 242 tol 4
title The inline dispatch was timed
why The lower bar is the inline dispatch's time: blue when it is a time, red when not. A region never ended has no second timestamp, and is no time (measured, Lesson 127, Step 6).
hint Region 2: Begin just before vkCmdDispatch, End just after; the frame's region 0 around everything, ended last.
