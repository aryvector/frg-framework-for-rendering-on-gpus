# Lesson 141, App B: a white ball under a sunset sky, 768 x 256, three panels of the same ball from the same random
# numbers. Each pixel draws 32 pairs of directions, one cosine-weighted and one from the sky map's light, each weighed
# by the balance heuristic. Left: the estimate, the two shares added. Middle: the cosine directions' share. Right: the
# map directions' share. The expected values are the reference app's on the course's GPU, and hold for 20 other seeds
# and for a store rounded down or up (Lesson 141, Step 6).
lesson L141b Multiple importance sampling: the weights, seen
render size 768 256 compute
shader Shaders/weights.comp
args --width 768 --height 256

region 48 96 80 144 mean 0.55 0.62
title The sum: the sunlit side
why The sunlit side of the ball, the two shares added: 0.584. Each sample over its own pdf alone and the two added gives 0.840; the pair halved, 0.292; each sample weighed by the other strategy's share, 0.374; the map's pdf without its 256 x 128, white; the rows' running sums not over their totals, 0.186; the marginal not over the map's total, 0.248; the stream started again for every pair, 0.522 (measured, Lesson 141, Step 7).
hint Add the two shares; each sample over p_cos + p_map at its own direction; the map's pdf is the texel's weight over the total, times 256 x 128, over 2 pi^2 sin(theta).

region 48 96 80 144 spread 0.06 0.12
title The sum: little grain, and every pixel its own
why The region's spread, 0.081, is the grain the sun leaves and the light's fall-off across it, not measured apart. The cosine sample over its own pdf alone leaves the sun's specks, 0.156; the weights swapped, 0.291; the stream started again for every pair, 0.328, every pair the same; the state passed by value, 0.365, every number the same; every pixel the same stream, 0.033, every pixel the same error and no grain at all (measured, Lesson 141, Step 7).
hint Each pixel's stream from PixelRng of its place in its panel, once, before the loop; every number from it in order, the state passed inout.

region 176 96 208 144 mean 0.22 0.26
title The sum: the side in shadow
why The side away from the sun, lit by the sky: 0.239. The map's sample over its own pdf alone gives 0.419; the cosine's alone, 0.297; each sample's other pdf at the other sample's direction, 0.177 (measured, Lesson 141, Step 7).
hint Both pdfs of a sample are taken at that sample's own direction.

region 304 96 336 144 mean 0.16 0.21
title Cosine-weighted directions bring the sky, and hardly the sun
why The middle panel, the cosine directions' share, on the sunlit side: 0.185, the sky's light. A cosine direction that finds the sun counts for almost nothing, since the map's pdf there is far larger. The cosine sample over its own pdf alone brings the sun back, 0.369; the weights swapped, 0.220 (measured, Lesson 141, Step 7).
hint The cosine share gains g1 / (p_cos(l1) + p_map(l1)).

region 560 96 592 144 mean 0.36 0.44
title The map's directions bring the sun
why The right panel, the map directions' share, on the sunlit side: 0.399, nearly all of it the sun. The map's sample over its own pdf alone gives 0.584; the weights swapped, 0.186; the rows' running sums not over their totals, 0.001; the marginal not over the map's total, 0.063 (measured, Lesson 141, Step 7).
hint The map share gains g2 / (p_cos(l2) + p_map(l2)); a row is the first whose running sum, over the map's total, is above u.

region 688 96 720 144 mean 0.04 0.08
title The map's directions bring little to the side in shadow
why On the side away from the sun the map's directions mostly go to the sun, behind the surface, and the sky they find is carried by the cosine directions: 0.058. The map's sample over its own pdf alone gives 0.237; the weights swapped, 0.180; the power heuristic, which squares the pdfs, 0.028 (measured, Lesson 141, Step 7).
hint The balance heuristic: each sample over the plain sum of both pdfs, not their squares.
