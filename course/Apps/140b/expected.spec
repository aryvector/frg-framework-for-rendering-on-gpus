# Lesson 140, App B: a floor under 64 little lamps in a grid, 48 lit at a time, seen from straight above, 512 x 256,
# two views of the same floor. Every frame a column of lamps goes out and another lights up; the run is 4 frames (the
# args line), so the last frame has columns 3 to 7 and 0 lit, 1 and 2 out. Each pixel's light is estimated by next
# event estimation with one lamp a sample: chosen uniformly on the left, by its power on the right. The expected values
# are the reference app's on the course's GPU, and hold for 20 other seeds (Lesson 140, Step 6).
lesson L140b Next event estimation: many little lamps
render size 512 256 compute
shader Shaders/lamps.comp
args --width 512 --height 256 --frames 4

region 396 184 412 200 spread 0 0.15
title Lamps chosen by power leave less grain
why Near a bright lamp, a lamp chosen uniformly is that one only 1 time in 48, and then its light counts 48 times over: the region spreads by 0.205. Chosen by power, the bright lamp comes up about as often as it matters, and the region spreads by 0.099 (measured, Lesson 140, Step 7).
hint In the right half, choose the entry whose running total is the first above a uniform number: a binary search of the list's cdf.

region 140 184 156 200 spread 0.17 1
title Lamps chosen uniformly leave more grain
why The left half is the comparison: the same region spreads by 0.224 there. Lamps chosen by power in the left half too give 0.108 (measured, Lesson 140, Step 7).
hint In the left half, the lamp is entry floor(u x count) of the list, each with the chance 1 / count.

region 396 184 412 200 mean 0.48 0.59
title Lamps chosen by power are divided by their own chance
why A sample is divided by the chance of the lamp that gave it, its weight over the total: the region averages 0.528, as the left half's 0.522. Divided by 1 / count instead, the bright lamp's light is counted too often, and the region is white; running totals not divided by the total send every number to the first five entries, lamps far from the region: 0.012 (measured, Lesson 140, Step 7).
hint The chance of the lamp chosen is its weight over push.total; the running totals in the list end at 1.

region 140 184 156 200 mean 0.45 0.58
title Each lamp's light is weighed by its area and its cosines
why A point on a lamp is chosen uniformly over its square, so the sample is divided by 1 / area, and turned into solid angle that brings the cos(theta'): the region averages 0.522. The area left out gives 1; the cosine at the lamp left out 0.672; the lamp's chance left out 0.011 (measured, Lesson 140, Step 7).
hint The weight is albedo / pi x light x cos(theta) x cos(theta') x area / d^2, over the lamp's chance.

region 70 0 90 256 mean 0.115 0.155
title Light falls off with the distance squared
why The strip under column 2, whose lamps are out, gets only the light of lamps further away: 0.134 in the left half. Divided by d where d squared belongs, the far lamps lose too little and the strip comes out 0.165 (measured, Lesson 140, Step 7).
hint Divide by d2, the squared length of the way from the point to the lamp's point, not by its length.

region 326 0 346 256 mean 0.115 0.155
title The lamps put out are out
why After the fourth frame, columns 1 and 2 are out: the strip under column 2 gets only the light of lamps further away, 0.136. A lamp that gives its slot back but stays in the list still shines, 0.313; a list taken as slots 0 to 47 reads the slots of lamps put out, 0.330 (measured, Lesson 140, Step 7).
hint Build the list every frame from the lamps lit now: each lit lamp's slot, as Acquire gave it.

region 454 0 474 256 mean 0.26 0.31
title The lamps lit in recycled slots shine
why Column 6 was lit in frame 1, in slots never used before, 48 to 55. A list taken as slots 0 to 47 leaves them out, and the strip under column 6 is 0.182 where it should be 0.286 (measured, Lesson 140, Step 7).
hint A lamp's slot is whatever Acquire gave it: keep it beside the lamp, and put that in the list.
