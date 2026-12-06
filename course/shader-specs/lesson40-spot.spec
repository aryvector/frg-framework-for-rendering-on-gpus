# Lesson 40 — the same model in a test scene: every face of the cube map black but +Z, the face behind the camera, and
# on it a white disc of the texels less than 7 degrees from +Z (spot7deg_*.png; Lesson 40's turn/spot/make_spot.py).
# Where N points within a few degrees of +Z, a gathering whose first ring sits on N itself sees the disc, and one whose
# first ring is taken at its middle, 10.2 degrees out, does not, whatever frame it is built round. Measured on the
# course's software GPU (Lesson 40's turn/variants.out).
lesson T40 Image-based lighting, in a spot of light
render size 256 256 time 0.0 geometry sphere cubemap spot7deg_px.png,spot7deg_nx.png,spot7deg_py.png,spot7deg_ny.png,spot7deg_pz.png,spot7deg_nz.png

region 121 144 133 156 mean 0.0 0.0200
title Facing the spot, (121, 144) to (133, 156), the gathering misses it: mean at most 0.0200, about 5 levels
why The 12 by 12 pixels where N points within a few degrees of +Z, at the small white disc. The rings are taken at their middles, so the nearest directions gathered are 10.2 degrees from N and miss the 7-degree disc: the patch stays almost black, its mean 0.0057 (1.5 levels), and a correct shader built round another frame, with its slices started at 0 or with its colour stored rounded either way stays at most 0.0071, and with its sample moved a quarter or a sixteenth of a pixel, at most 0.0060. With the rings taken at their starts, the 16 directions of ring 0 all fall on N itself, inside the disc, and the patch's mean is 0.0361, 7.8 levels above the answer's; with r = u the rings crowd towards N and the patch lights up too.
hint Where does your first ring of directions sit? Work out its u, and its distance from the middle of the disc: is it on N itself, or a little way out, where the middle of the first ring would be (Lesson 40, Step 9)?
