# fixit.spec - given. The cube at time 1.9635: its front (+z), right (+x) and top (+y) faces show.
lesson L08 The top of the box never lights up
render size 256 256 time 1.9635 geometry cube

pixel 115 67 rgb 255 153 26 tol 6
title The top face is orange where its first triangle is
why The top is face 4 of shadertool's cube. This point is inside one of its two triangles.

pixel 161 67 rgb 255 153 26 tol 6
title The top face is orange where its second triangle is
why A face is two triangles, and both are the face: the highlight must cover the whole square, not half of it.

pixel 67 177 rgb 128 128 128 tol 6
title The front face stays grey
why Only the top is picked out; this point is on the front face, which must keep the plain grey.
