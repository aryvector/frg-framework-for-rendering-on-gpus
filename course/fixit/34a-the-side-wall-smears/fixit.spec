# fixit.spec - given. Lesson 34's cube at time 1.9635 with height.png: the front (+z) face on the left, the side (+x)
# face on the right. The colours are the 512-step march's, measured on the course's GPU (Lesson 34, Step 9).
lesson L34 The side wall smears
render size 256 256 time 1.9635 geometry cube texture height.png

pixel 119 160 rgb 178 115 89 tol 6
title A brick seen where the flat surface is mortar
why On the front face, near its right edge. Without relief, and with one step, this pixel is mortar (45 in red); the ray, marched down from height 1, meets the brick beside it first.
hint March the ray: from where it is at height 1 (v_uv + along) down to v_uv, and stop at the first texel at or above it.

pixel 125 205 rgb 45 29 22 tol 6
title Mortar the bricks leave visible
why On the front face, low down. With the shift turned the wrong way (minus along), a brick is drawn here (178 in red).
hint along points from here towards the camera: the ray is at height 1 at v_uv + along, and the texels seen lie on that side.

pixel 194 132 rgb 178 114 89 tol 6
title The side face's bricks, raised the right way
why On the side (+x) face. Without relief this pixel is 51 in red, with one step 72; with V turned by mat3(T, B, N), 151.
hint The front face is right and the side face is not: what is different about the frame on the side face?

pixel 205 99 rgb 45 29 22 tol 6
title The side face's mortar, where V is turned the right way
why On the side face the matrix of T, B and N is not symmetric, so mat3(T, B, N) * V is not the transpose's answer: a brick appears here (178 in red). On the front face the two agree.
hint Lesson 34, Step 4: on which face do the two ways round agree, and why there?

pixel 56 131 rgb 171 110 86 tol 40
title Enough steps to find a brick's side
why On the front face, at the side of a brick. The ray passes over the mortar and meets the brick's side wall: with 9 steps or fewer, and with 19, it steps over the wall and lands in the mortar (47 in red); 32 steps finds it. The colour here is a brick's, 178, blended a little with the next mip level, and a GPU may choose that level a little differently: the tolerance is wide, to tell brick from mortar and nothing finer.
hint More steps: the ray's height goes down by 1 / kSteps each step, and a step that is too long jumps over a thin wall.

pixel 206 76 rgb 178 115 89 tol 6
title The side face's bricks, where V must be in tangent space
why On the side face, high up. With V left as it is, in the world (Vt = V), this pixel is mortar (45 in red). On the front face the frame is +x, +y, +z and V is the same in both: only a face turned another way shows it.
hint Deleting the matrix is not the cure: V must still be put in the surface's own terms.
