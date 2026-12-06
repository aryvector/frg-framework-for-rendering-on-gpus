# Lesson 122, App A: a strand of DNA, every bead an exact sphere. The picture is 640 x 360 (the args line). The helix
# lies across the picture from lower left to upper right, lit from the upper left, in front. The expected colours are
# the reference app's on the course's GPU, stored as the sRGB curve encodes the light.
lesson L122a Intersection shaders: a strand of DNA
render size 640 360
shader Shaders/bead.rint
methods rint
args --width 640 --height 360

requires OpReportIntersectionKHR
title The intersection shader reports what it found
why A box is all the bottom level knows of a bead: nothing is hit inside it until the intersection shader calls reportIntersectionEXT with the distance to the point it found. Without the call no ray ever hits a bead.
hint reportIntersectionEXT(t, 0u), once the distance and the normal are worked out.

requires GLSL.Sqrt
title It solves the quadratic
why The ray meets the sphere where a quadratic in t is zero: its roots are (-b plus or minus the square root of b squared less ac) over a. Without the square root the distance is not a point on the sphere.
hint disc = b x b - a x c; t = (-b - sqrt(disc)) / a.

pixel 20 20 rgb 69 80 101 tol 4
title The backdrop where no bead is
why A ray that enters no box is never handed to the intersection shader and ends in the miss shader. The helix stands in front of the camera only if its instance's transform is given column by column, as AsInstanceDesc keeps it: given row by row, its move is lost and the helix stands around the camera.
hint MakeInstance takes the 16 floats of glm's matrix as they lie, column by column.

pixel 465 141 rgb 225 170 92 tol 4
title A bead's lit front
why This orange bead faces the light here. Its colour depends on the point reported being the nearer root, on the normal at that point being written, turned into the world and made of length 1.
hint t = (-b - sqrt(disc)) / a; the normal (o + t d) / r; in the closest hit, normalize(mat3(gl_ObjectToWorldEXT) x normal).

region 583 157 596 170 mean 0.84 0.91
title The highlight: a white spot, Blinn's size
why Blinn-Phong adds a white highlight, pow(max(0, N.H), 32), where the bead's normal points halfway between the light and the camera. H must be made of length 1, V must point towards the camera, and the highlight is added, not multiplied by the bead's colour.
hint H = normalize(L + V), V = -normalize(gl_WorldRayDirectionEXT); colour = (ambient + diffuse) x material + specular.

pixel 80 203 rgb 39 58 82 tol 4
title A bead's side turned from the light: ambient only
why Where the normal turns away from the light, N.L is negative: light cannot be, so the diffuse term is cut off at 0 and only the ambient, a tenth of the bead's colour, is left. The same for the highlight: pow of a negative number is undefined.
hint max(0.0, dot(N, L)), and max(0.0, dot(N, H)) inside the pow.

pixel 180 183 rgb 82 60 29 tol 4
title A bead's edge, at the edge of its box
why The intersection shader runs only for rays that enter a box: a box smaller than its bead cuts the bead down to what is seen through the box. Each box is the bead's centre less and plus its radius on x, y and z.
hint The box: centre - r and centre + r on each axis, in the helix's own space.

pixel 567 154 rgb 82 77 33 tol 4
title The last bead
why The bottom level builds as many boxes as the range's primitiveCount says, whatever the buffer holds: one too few, and the last bead, the yellow base at the top of the helix, is never there.
hint primitiveCount is the number of boxes, 80.

pixel 277 237 rgb 103 146 200 tol 4
title A ray through a box that misses its bead
why A ray can enter a box and pass the bead inside it by: then b squared less ac is negative, and the shader must report nothing. The square root of a negative number is undefined, and this GPU reported the distance it gave as a hit, a dark patch over the bead behind.
hint if (disc < 0.0) return; before the square root.
