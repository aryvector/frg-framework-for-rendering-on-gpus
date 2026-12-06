# Lesson 34 — Parallax and height mapping, on one texture level
# The cube of lesson34.spec at time 1.9635, with height.png, but sampled from its top level only (nomips), so the level
# of detail a GPU chooses cannot change the colour. On the top face, seen almost edge-on, a texture with mips is read
# from high, blurred levels, and which level depends on how the GPU works out the level of detail; with one level the
# patch below depends on the march and the clamp alone. Measured on the course's GPU with the march's derivatives
# scaled to move the level by -1 to +1, and under small shifts of the coordinate (the maintainer's turn/levels.out).
lesson T34 Parallax and height mapping, on one texture level
render size 256 256 time 1.9635 geometry cube texture height.png nomips

region 110 64 146 71 mean 0.480 0.520
title On the top face, the clamp does not hold the relief back
why A patch of the top face, 36 by 7 pixels, where Vt.z is 0.051 to 0.077: above the clamp's 0.05, so the bricks keep their full shift. Its mean brightness is 0.498. With the clamp at 0.3 the shift is held back over the whole face and the mean is 0.454.
hint The floor on Vt.z is for a surface seen edge-on, and should act only there: a floor much above 0.05 holds back faces seen at an ordinary slant.
