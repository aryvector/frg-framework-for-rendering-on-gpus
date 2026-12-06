# Lesson 132, App A: two moons at dusk. The picture is 512 x 256 (the args line), drawn with an orthographic camera.
# Two copies of one low-poly moon (16 by 8, 224 triangles, smooth vertex normals), each with a pebble off its lit side
# (0.03 off it along the sun, 0.010 from its triangles at the nearest), lit by a low sun from the right. The left
# moon's shadow rays start from Lesson 129's offset origin alone; the right moon's from Hanika's shift. The right
# moon's edges are drawn over it as lines, with depth bias. The expected colours are the reference app's on the
# course's GPU, stored as they are (the target is UNORM).
lesson L132a Where the seams show: two moons at dusk
render size 512 256
shader Shaders/scene.frag
args --width 512 --height 256

requires OpRayQueryProceedKHR
title It lets the shadow ray's traversal run
why rayQueryInitializeEXT only sets the ray up: nothing is searched until rayQueryProceedEXT runs the traversal, and the committed result read after it is "nothing" until then. Without it, nothing is ever in shadow.
hint Call rayQueryProceedEXT in a while loop, then read the committed intersection's type.

pixel 105 86 rgb 9 8 8 tol 3
title The left moon shows its seams: false shadow just inside the terminator
why The smooth normal here faces the sun, barely; the flat triangle under this pixel faces away. A shadow ray from the offset origin alone leaves that flat triangle and runs into the next facet, so the pixel is in shadow: the step the facets cut into the terminator. The left moon is the one that shows it.
hint The left moon (start 0 in the push constants) starts its shadow rays from the offset origin of the point on the triangle, without the shift.

pixel 343 86 rgb 23 22 20 tol 6
title The right moon, at the same place, is dimly lit
why Hanika's shift moves the shadow ray's start from the flat triangle to just outside the round surface the vertex normals describe, so the ray clears the next facet. From the point on the triangle, or with every point pulled onto the corners' tangent planes (max for min), this pixel falls into shadow.
hint For each corner: the vector from the corner to the point, less its part along the corner's normal where that part is below 0 (min, not max); the three lifted points blended by the point's weights in the triangle.

pixel 416 115 rgb 9 8 8 tol 3
title The pebble's real shadow on the right moon survives
why This point faces the sun and the pebble is between them: whatever the shift does, a shadow that is really there must stay. If the ray's answer is not used, or the ray is never asked, the pebble casts nothing.
hint Where the shadow ray's committed intersection is a triangle, lit is 0.

pixel 407 132 rgb 9 8 8 tol 3
title The contact shadow keeps its rim
why The shift moves a start only as far as the facet sagged inside the round surface. A big fixed offset along the normal, 0.05, lifts every start past the thin gap under the pebble, and the rim of its contact shadow comes out lit.
hint No fixed offset: Hanika's shift, then OffsetRayOrigin along the flat normal.

region 395 140 425 180 mean 0.40 0.50
title The right moon's lit side is lit
why The shift is worked out from the fragment's own triangle: its three corners from the index buffer at 3 times gl_PrimitiveID, each corner eight floats of the vertex buffer, moved to this moon's place. Corners read with another stride, or left where the mesh has them, give the shift other triangles' planes, and starts that lie inside the moon: dark patches across its lit side.
hint A corner's position: floats 8v to 8v + 2 of vertexData, plus draw.place.xyz; its normal, floats 8v + 3 to 8v + 5.

region 437 124 446 130 mean 0 0.08
title Under the pebble, its shadow is whole
why The pebble's vertices come after the moon's 153 in the one list, so its indices must count on from there. Left as MakeSphere gave them, its triangles are made of the wrong vertices, and light shows through where the pebble should block it.
hint Each pebble index plus the number of the moon's vertices, 153.

region 150 55 180 75 mean 0.50 0.64
title The left moon's lit side is lit: no acne
why Every point here faces the sun with nothing in the way. A shadow ray that starts on the triangle with tmin 0 meets its own triangle at random; one moved off it along the inward normal starts inside the moon and meets it at once. Either way the lit side goes dark or speckled.
hint OffsetRayOrigin along the flat normal turned to the smooth normal's side, and tmin 0.

region 310 110 340 140 mean 0.052 0.08
title The right moon's seams are drawn whole
why The lines lie in their triangles' own planes, so their depths are the triangles' to within rounding, and the line's depth is worked out along the line, not across the triangle: without a bias the depth test keeps only scraps of them. A bias towards the eye with a slope factor lets every line win; a constant factor alone moves a D32_SFLOAT depth by about one step of its float, which is not enough.
hint The seam pipeline: polygon mode Line, SetDepthBias with a constant factor of -1 and a slope factor of -1, the depth test LESS, no depth write.
