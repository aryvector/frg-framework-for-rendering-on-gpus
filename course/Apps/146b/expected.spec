# Lesson 146, App B: a floor and three low blocks under 64 little lamps, 40 lit at a time, seen from straight above,
# twice side by side, 512 x 256, after 4 frames (the args line). Each pixel of the left half keeps one lamp in a
# reservoir, stored in a buffer: the left half is the floor lit through the reservoirs, the right half a heat-map of
# the same buffer and seven tiles of checks made on it by hand. The expected values are the reference app's on the
# course's GPU, and hold for 20 other seeds (Lesson 146, Step 6).
lesson L146b ReSTIR for direct light: a reservoir debug view
render size 512 256 compute
shader Shaders/reservoirs.comp
args --width 512 --height 256 --frames 4

requires OpRayQueryProceedKHR
title Every ray query is run to its end
why A ray query finds nothing until rayQueryProceedEXT has run it: without the loop no camera ray meets the floor and no shadow ray meets a block.
hint Run each query with a loop over rayQueryProceedEXT before you read what it committed.

pixel 384 18 rgb 26 38 128 tol 24
title A reservoir that kept nothing is drawn as nothing
why Rows 0 to 2 are out after the fourth frame, and near the top no lit lamp reaches: every candidate's target is 0, the reservoir keeps nothing, W is 0, and the heat-map draws it dark blue. With the target the lamp's brightness alone, every candidate is wanted, and the pixel is white (measured, Lesson 146, Step 7).
hint A lamp's target is brightness x cos(theta) / d^2 x its falloff, 0 beyond its range; draw kEmpty where W is 0.

region 424 168 440 184 mean 0.45 0.8
title The heat-map is hottest round a bright lamp
why The heat-map is weightSum / count, the reservoir's estimate of all the light that could reach the point: round the bright lamp of fixture 45 it averages 0.6035. Candidates weighed by their target alone, not over their chance 1 / count, give 0.0267; with the target the lamp's brightness alone it is white, 1.0000 (measured, Lesson 146, Step 7).
hint Offer each candidate with the weight target x count, and draw Heat(weightSum / count / kHeatScale).

region 330 140 362 156 mean 0.10 0.25
title Between the lamps the heat-map is cooler
why Where no lamp is near, the reservoirs see less light: the region averages 0.1667. With the target the lamp's brightness alone it is white, 1.0000; candidates weighed by their target alone give 0.0070 (measured, Lesson 146, Step 7).
hint The target must fall with the distance: cos(theta) / d^2 and the falloff.

region 40 128 120 160 mean 0.13 0.24
title The floor is lit through W
why The left half's pixel is the kept lamp's light times W = weightSum / (count x target kept): the region averages 0.1775. W without the count gives 0.9045; candidates weighed by their target alone 0.0222 (measured, Lesson 146, Step 7).
hint Lesson 145's FinalizeReservoir, in GLSL: W = sum / (count x target), 0 when nothing was kept.

region 8 72 248 88 mean 0 0.08
title The lamps put out are out
why After the fourth frame rows 0 to 2 are out: the strip under row 2 gets only a little light from row 3, 0.0211. A list taken as slots 0 to 39 reads row 2's old slots, and so does a lamp put out that stays in the list: 0.2240 and 0.2235 (measured, Lesson 146, Step 7).
hint Build the list every frame from the lamps lit now: each lit lamp's slot, as Acquire gave it; forget a slot when you Release it.

region 8 168 248 184 mean 0.18 0.36
title The lamps lit in fresh slots shine
why Row 5 was lit in frame 1, in slots never used before, 40 to 47. A list taken as slots 0 to 39 leaves them out, and the strip under row 5 is 0.0340 where it should be 0.2672 (measured, Lesson 146, Step 7).
hint A lamp's slot is whatever Acquire gave it: keep it beside the lamp, and put that in the list.

pixel 277 239 rgb 26 204 26 tol 40
title Tile 0: Every reservoir of the last frame passes the checks
why The app reads the last frame's 65,536 reservoirs back and checks each by hand: none has a problem, and tile 0 is green. Without the guard in FinalizeReservoir, 17,549 reservoirs fail, the first with a NaN, 0 / 0 where no lamp reaches; with the list taken as slots 0 to 39, 11,822 fail, the first for a lamp not lit; checked after this frame's lamps change, 11,676 fail, the first for a lamp gone out since (measured, Lesson 146, Step 7). Without the guard the picture is the same as the right one: only the checks see it.
hint Check the last frame's reservoirs before this frame's lamps change; W = 0 when nothing was kept; the list holds each lit lamp's own slot.

pixel 311 239 rgb 26 204 26 tol 40
title Tile 1: The checks find a NaN
why Tile 1 is a reservoir made with a NaN weight: the checks must call it kNotFinite and nothing else. A NaN is below nothing and above nothing, so a test of W < 0 lets it through; without std::isfinite tile 1 is red (measured, Lesson 146, Step 7).
hint Test std::isfinite on W and on the weight sum.

pixel 345 239 rgb 26 204 26 tol 40
title Tile 2: The checks find a negative weight
why Tile 2 is a reservoir with W = -0.5: the checks must call it kNegative and nothing else. Without the test tile 2 is red (measured, Lesson 146, Step 7).
hint Test W < 0 and the weight sum < 0.

pixel 379 239 rgb 26 204 26 tol 40
title Tile 3: The checks find a lamp that is not lit
why Tile 3 is a reservoir with W = 1 and the first slot of the table that holds no lit lamp: the checks must call it kLampNotLit. Tested only as a slot of the table, as Lesson 149's lightOutOfRange is, it passes, and tile 3 is red (measured, Lesson 146, Step 7).
hint With W above 0, the slot must be in the table and hold a lamp lit when the reservoir was made.

pixel 413 239 rgb 26 204 26 tol 40
title Tile 4: The checks find a count over the cap
why Tile 4 is a reservoir that saw one candidate more than the app gives a reservoir: the checks must call it kCountOverCap. Without the test tile 4 is red (measured, Lesson 146, Step 7).
hint Test count > cap, cap being --candidates.

pixel 447 239 rgb 26 204 26 tol 40
title Tile 5: The checks find a weight with no candidates
why Tile 5 is a reservoir with W = 1 and a count of 0, a weight that stands for nothing: the checks must call it kWeightWithoutCount. Without the test tile 5 is red (measured, Lesson 146, Step 7).
hint Test W > 0 with count == 0.

pixel 481 239 rgb 26 204 26 tol 40
title Tile 6: An empty reservoir passes the checks
why Tile 6 is a reservoir that kept nothing, W = 0, its sample a slot with no lit lamp: healthy, since a reservoir that kept nothing has no lamp to be wrong about. Testing the lamp even when W is 0 calls it kLampNotLit, and tile 6 is red (measured, Lesson 146, Step 7).
hint Test the lamp only when W is above 0.
