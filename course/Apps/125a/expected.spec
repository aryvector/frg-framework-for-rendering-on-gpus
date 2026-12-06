# Lesson 125, App A: a courtyard at night. The picture is 512 x 512 (the args line). A lamp under its hood at the upper
# left, against the wall; the paving with its painted lines; an orange crate at the left, a blue one in front of it, a
# red one at the lower right, the pillar in the middle, and two trellis screens at the right, one behind the other. The
# expected colours are the reference app's on the course's GPU, stored as they are (the target is UNORM).
lesson L125a Ray queries from a fragment shader: a courtyard at night
render size 512 512
shader Shaders/scene.frag
args --width 512 --height 512

requires OpRayQueryProceedKHR
title It lets the traversal run
why rayQueryInitializeEXT only sets the ray up: nothing is searched until rayQueryProceedEXT runs the traversal, and the committed result read after it is "nothing" until then.
hint Call rayQueryProceedEXT in a while loop, and read the committed intersection's type once it returns false.

requires OpRayQueryConfirmIntersectionKHR
title It confirms the candidates that block the lamp
why The trellises are not opaque: each of their triangles a ray crosses is handed to the shader as a candidate, and is a hit only if the shader confirms it. Never confirmed, no trellis casts a shadow.
hint Inside the loop, for a candidate triangle, find the point crossed in the trellis's own space and call rayQueryConfirmIntersectionEXT where that point is on a bar.

pixel 208 245 rgb 102 98 90 tol 6
title The paving in the lamp's light is lit
why Nothing stands between this point and the lamp. A ray that goes on past the lamp (a tmax longer than the distance to it, or a direction not of length 1) meets the lamp's hood above it; a ray that can hit the lamp's own cube (its instance's mask sharing a bit with the ray's cull mask) stops there. Either way the whole yard falls into shadow.
hint The ray: towards the lamp, made of length 1, its tmax the distance to the lamp, its cull mask 0x01; the lamp's instance has the mask 0x02.

region 30 50 60 80 spread 0 0.07
title The wall is evenly lit: no shadow acne
why A ray that starts on a surface can meet that very surface at a distance of almost nothing, where rounding puts its start a hair behind it: then the surface shadows itself in speckles. A tmin a little above 0 lets the ray leave the surface it starts on.
hint The ray's tmin: 0.001, not 0.

pixel 47 306 rgb 21 20 19 tol 6
title The orange crate's shadow, where the crate's turn puts it
why Each instance's transform is the object's model matrix, the same one it is drawn with, so the shadow is the drawn crate's. A transform given row by row, or without the turns, puts the crate the rays meet somewhere else, and the shadow with it.
hint The instance's transform: the model matrix of the scene table, its 16 floats column by column, as glm keeps it.

pixel 457 309 rgb 21 20 19 tol 6
title A trellis bar's shadow on the paving
why The candidate is confirmed where the ray crosses a bar, and the bar is found by the rule that cuts the trellis when it is drawn, in the trellis's own space. Found in world space, the bars the rays meet are not the bars on the screen.
hint The point crossed: the candidate's object-space origin plus its object-space direction times its distance.

pixel 457 317 rgb 49 47 43 tol 6
title Light through a trellis's hole
why A ray that crosses a hole is handed a candidate the shader leaves unconfirmed, and it goes on to the lamp. A ray flagged opaque, a trellis built opaque, or a result read from the last candidate in place of the committed one, makes every hole cast a shadow.
hint The trellises' bottom level built not opaque; the ray flagged gl_RayFlagsTerminateOnFirstHitEXT only; after the loop, the committed intersection's type.

pixel 459 324 rgb 21 20 19 tol 6
title Behind both trellises, a bar of the far one
why This point's ray first crosses a hole of the near trellis, then a bar of the far one: two candidates. A single rayQueryProceedEXT decides only the first, and the bar behind is never asked about.
hint Keep calling rayQueryProceedEXT until it returns false.

pixel 375 173 rgb 87 129 60 tol 6
title The trellis drawn with its bars, and its holes cut out
why The fragment shader cuts a trellis's holes by the same rule the shadow rays use, on the position as the vertex came in. Cut by another rule, or on the world position, the trellis on the screen is not the trellis that casts the shadow.
hint discard where the object-space position is not on a bar; scene.vert passes the vertex's own position through untouched.

region 240 340 243 365 mean 0.53 0.65
title The painted line is whole
why The paint lies in the paving's plane, so its depths are the paving's to within rounding: the depth test picks between the two at random, and on this slant the paving wins. A depth bias towards the eye, with a slope factor, lets the paint win everywhere.
hint The paint's pipeline: SetDepthBias with a constant factor of -1 and a slope factor of -1, and the depth test LESS.
