# Lesson 34 — Parallax and height mapping
# shadertool's cube at time 1.9635, seen from (2.47, 1.2, 2.47): the front (+z) face on the left, the side (+x) face on
# the right. height.png: bricks of height 1 in mortar of height 0, with kScale 0.04 and Shade(h) (Lesson 34, Step 12).
# The five pixels are the ray marched in 512 steps (with max(Vt.z, 0.001)), measured on the course's GPU (Lesson 34,
# Step 7); 32 steps gives exactly the same colour at each (Lesson 34, Step 9). The region on a brick's side wall is the
# 32-step march's. Every check here was measured again with the march's texture level moved by -1, -0.5, -0.25, +0.25,
# +0.5 and +1, and passes each time (the maintainer's turn/levels.out). Vulkan lets a GPU's level lie from half a level
# below the length formula to a whole level above it (Lesson 29, Step 3), so -1 goes further below than it allows.
# lesson34-plane.spec checks the frame on the plane, whose handedness is -1; lesson34-nomips.spec the clamp, on one
# texture level.
lesson L34 Parallax and height mapping
render size 256 256 time 1.9635 geometry cube texture height.png

pixel 119 160 rgb 178 115 89 tol 6
title A brick seen where the flat surface is mortar
why On the front face, near its right edge. Without relief, and with one step, this pixel is mortar (45 in red); the ray, marched down from height 1, meets the brick beside it first.
hint March the ray: from where it is at height 1 down to where it meets the flat surface, and stop at the first texel at or above it.

pixel 125 205 rgb 45 29 22 tol 6
title Mortar the bricks leave visible
why On the front face, low down. With the shift turned the wrong way (minus along), a brick is drawn here (178 in red).
hint The shift points from here towards the camera: going back up the ray moves towards the eye, so the texels seen lie on that side, not the other.

pixel 163 76 rgb 178 115 89 tol 6
title The side face's bricks, raised the right way
why On the side (+x) face, the top of a brick, magnified (the texture's level of detail about -0.75, so the level a GPU chooses cannot change it). Without relief, and with one step, this pixel is mortar (45 in red); with V turned by mat3(T, B, N), 91.
hint Into tangent space is the other way round from Lesson 33's turn out of it: how much of V lies along each of T, B and N.

pixel 205 99 rgb 45 29 22 tol 6
title The side face's mortar, where V is turned the right way
why On the side face the matrix of T, B and N is not symmetric, so mat3(T, B, N) * V is not the transpose's answer: a brick appears here (178 in red). On the front face the two agree.
hint mat3(T, B, N) turns a direction out of tangent space; into it is the other way round.

region 134 78 138 82 mean 0.215 0.258
title Enough steps to find a brick's side
why A patch of 4 by 4 pixels on a brick's side wall on the side face, magnified (level of detail -1.2 to -1.1). The ray passes over the mortar and meets the wall: 32 steps give a mean brightness of 0.237, 16 steps 0.241, 64 steps 0.230, and the 512-step march 0.224. With 9 steps the march steps over the wall and the mean is 0.319; with 4 steps 0.362. The range is about 5 levels of mean brightness each way of 0.237: moving the texture level by up to a whole level moves it by less than 0.002.
hint More steps: the ray's height goes down by 1 / kSteps each step, and a step that is too long jumps over a thin wall.

pixel 206 76 rgb 178 115 89 tol 6
title The side face's bricks, where V must be in tangent space
why On the side face, high up. With V left as it is, in the world (Vt = V), this pixel is mortar (45 in red). On the front face the frame is +x, +y, +z and V is the same in both: only a face turned another way shows it.
hint Vt is three dot products: how much of V lies along T, along B and along N.

region 122 62 134 74 spread 0.015 0.150
title On the top face, far off, the bricks are filtered from the level the derivatives choose
why A patch of 12 by 12 pixels of the top face, seen almost edge-on and minified, where the bricks blur into a soft grain: the spread of its brightness is 0.053, and 0.034 to 0.053 with the texture's level moved by -1 to +1. Read with textureLod at level 0 in the loop, which gives each sample a level and so passes the checks of the SPIR-V, every pixel of it is a brick's top, sharp, and the spread is 0.
hint Each sample is given the coordinate's derivatives, and the GPU chooses its level from them: a level written in reads the far top face from the sharpest level, as if it were near.

requires OpDPdx
title A derivative is taken, as the frame needs
why The cube carries no tangents: the frame is Lesson 33's, from how v_world and v_uv change across the screen. This check sees only that some derivative is taken: once the march is written, its own dFdx(v_uv) is one, so the check cannot tell whether the frame itself comes from derivatives (Lesson 34, Step 13).
hint Lesson 33, Step 12's frame, as it is.

requires OpImageSampleExplicitLod
title The samples in the loop are given their derivatives
why A loop that pixels leave at different steps is not uniform control flow, so texture() there has undefined derivatives (Lesson 29, Step 8).
hint Give each sample in the loop the coordinate's derivatives, taken once before the loop, where every pixel runs them.

forbids OpImageSampleImplicitLod
title No texture() left to choose its own level
why Every sample is in or beside the loop: give each the derivatives taken before it.
hint Every sample, in the loop or beside it, takes the derivatives it is given instead of working its own out.
