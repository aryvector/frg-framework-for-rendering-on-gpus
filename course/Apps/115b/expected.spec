# Lesson 115, App B: a chequered planet, its moon and a lamp over a chequered floor. The picture is 500 x 300 (the
# args line): neither side is a multiple of the shader's group, 8. The planet is in the middle, the moon to its left,
# the lamp at the top right, and the planet's shadow lies on the floor to its left. The expected colours are the
# reference app's on the course's GPU.
lesson L115b BLAS and TLAS: a chequered planet
render size 500 300 compute
shader Shaders/planet.comp
args --width 500 --height 300

requires OpRayQueryGetIntersectionInstanceCustomIndexKHR
title The material comes from the custom index
why The custom index is the number the app stored with each instance: which material it has. It does not change when the top level is built in another order.
hint Ask the committed intersection for its instance's custom index.

forbids OpRayQueryGetIntersectionInstanceIdKHR
title Not from the instance id
why The instance id is where the instance's record sits in the top level's array: the planet is first, so its id is 0, the floor's material. With each custom index set to that position, which gives every instance the number its id is, the planet came out grey and the moon shone like the lamp (measured, Lesson 115, Step 6).
hint Keep the instance id for what really is positional, if anything.

pixel 458 23 rgb 255 242 178 tol 2
title The lamp is seen, and shines
why This pixel is on the lamp: material 3, (1.00, 0.95, 0.70), drawn as it is, since nothing lights a lamp. The rays from the eye carry the cull mask 0x01, and the lamp's mask is 0x01: they share a bit, so the lamp can be hit. With the lamp's mask 0x02 the eye's rays skip it and this pixel is sky. With the lamp scaled after it is moved, not before, it is no longer here (both measured, Lesson 115, Step 6).
hint The lamp's instance: custom index 3, mask 0x01, and a transform that scales the sphere first and moves it second.

pixel 230 284 rgb 171 171 162 tol 4
title The floor is lit: the lamp does not stand in its own light
why This pixel is a light square of the floor with nothing between it and the lamp. The ray towards the lamp carries the cull mask 0x02; the lamp's mask is 0x01, so that ray passes through the lamp's own sphere and reaches the light at its centre. With the lamp's mask 0x03, or the rays towards the lamp carrying 0xFF, every such ray stops at the lamp's sphere and the whole picture is in shadow (measured, Lesson 115, Step 6).
hint The rays towards the lamp: cull mask 0x02. The lamp's mask must share no bit with it.

pixel 206 208 rgb 38 38 36 tol 3
title The planet's shadow lies on the floor
why This pixel is a light square of the floor behind the planet, seen from the lamp: the ray from here towards the lamp hits the planet, so only the ambient light, 0.18, reaches it. Without the second ray, or with every mask 0x01, which the rays towards the lamp do not share, this square is as bright as its neighbours (measured, Lesson 115, Step 6).
hint A second ray query, from the point hit towards the lamp, no farther than the lamp. The planet, the moon and the floor have mask 0x03.

pixel 302 114 rgb 245 219 158 tol 6
title The planet has material 1, and its squares lean with it
why This pixel is on a cream square of the planet: (0.96, 0.86, 0.62), the second colour of material 1, lit almost fully. The planet is the first instance stored and its custom index is 1. The squares are counted in the planet's own space, so they lean and turn with its transform: counted in the world, this pixel is in an orange square (measured, Lesson 115, Step 6).
hint The square comes from the hit in the instance's own space: the object-space origin plus t times the object-space direction.

pixel 308 133 rgb 214 86 33 tol 8
title The next square is the other colour
why One square down on the planet: orange, (0.90, 0.36, 0.14), the first colour of material 1.
hint Twelve squares around the sphere's own y axis, six from pole to pole; first colour where the two numbers add up to an even number.

pixel 119 129 rgb 217 219 226 tol 10
title The moon is the same sphere, with its own material
why This pixel is on a white square of the moon: material 2. The moon is a fourth instance, of the sphere's bottom level again: no third mesh. A top level built with a count of 3 has no moon, and this pixel is floor (measured, Lesson 115, Step 6).
hint The top level's count is the number of records, 4. The moon's record names the sphere's bottom level.

pixel 498 123 rgb 143 173 219 tol 3
title The last columns are traced
why 500 is not a multiple of 8: 62 groups reach column 495, so a row of the picture needs 63. With the count rounded down, columns 496 to 499 are never written, and what they hold is not defined (measured, Lesson 115, Step 6). This pixel is sky.
hint DispatchFor of 500 x 300 for groups of 8 x 8 is 63 x 38.

pixel 330 298 rgb 52 57 71 tol 3
title The last rows are traced
why 300 is not a multiple of 8 either: 37 groups reach row 295, and rows 296 to 299 need a 38th. This pixel is a dark square of the floor, lit by the lamp.
hint The group count has a y as well as an x, and both round up.
