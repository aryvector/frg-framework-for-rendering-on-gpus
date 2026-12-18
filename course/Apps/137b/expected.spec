# Lesson 137, App B: a white ball under a sunset sky, 512 x 512. Across the top the environment map, 256 x 128 texels
# drawn 2 x 2 pixels each; under it two strips, the rows' prefix sum (rows 0 to 127, 4 pixels each) and the sun row's
# (columns 0 to 255, 2 pixels each); under them the ball twice, 64 directions a pixel: cosine-weighted on the left,
# drawn from the map's light on the right. The expected values are the reference app's on the course's GPU, and hold
# for 20 other seeds (Lesson 137, Step 6).
lesson L137b Importance sampling: a ball under a sunset sky
render size 512 512 compute

pixel 230 111 rgb 255 255 255 tol 0
title The map has the sun where its direction puts it
why Texel (column, row) of the map is the sky in the direction theta = pi (row + 0.5) / 128 from the zenith and phi = 2 pi (column + 0.5) / 256 around. The sun's centre, 78.1 degrees from the zenith at phi 161.6 degrees, is in texel (114, 55); pixel (230, 111) of the map drawn twice its size is texel (115, 55), inside the sun's disc of 5 degrees: white.
hint Row 0 is the zenith and row 127 the nadir; the direction is (sin theta cos phi, cos theta, sin theta sin phi).

region 0 0 512 16 mean 0.2 0.35
title The map's top rows are the zenith
why The top of the map is the sky straight up, a deep blue: 0.2675. A map whose rows start at the nadir shows the ground there, 0.170 (measured, Lesson 137, Step 7).
hint theta grows with the row, from the zenith down.

monotonic 264 b increasing rise 200
title The rows' prefix sum climbs from 0 to 1
why Entry r of the upper strip is the sum of the totals of rows 0 to r, over the map's total: it never falls, and it climbs from near 0 to 1. A scan that races, or whose sums are not divided by the total, fails (measured, Lesson 137, Step 7).
hint Lesson 58's rounds: at distance 1, 2, 4 ... 64, each invocation adds the running total that far to its left, with a barrier after the reads and one after the writes.

pixel 508 264 rgb 153 230 255 tol 2
title The rows' prefix sum ends at 1
why The last entry is the map's total over itself, 1, drawn as (0.6, 0.9, 1.0). Not divided by the total, the last entry is the map's total, not 1, and this check fails (measured, Lesson 137, Step 7).
hint Divide each running total by the last one, the map's total.

monotonic 280 r increasing rise 200
title The sun row's prefix sum climbs from 0 to 1
why The sun's row is summed along its 256 texels like every row: it rises slowly through the sky's texels, jumps at the sun's, and ends at 1. A scan without its barrier between a round's reads and its writes, or a row not divided by its total, fails (measured, Lesson 137, Step 7).
hint The same rounds along each row: one group a row, 256 invocations, distances 1 to 128.

pixel 508 280 rgb 255 191 102 tol 2
title The sun row's prefix sum ends at 1
why Each row's running totals are divided by the row's own total, so the last texel of every row is 1, drawn as (1.0, 0.75, 0.4). Without the division the last entry is the row's total, not 1, and this check fails (measured, Lesson 137, Step 7).
hint The row's total is its last running total; divide by it.

region 180 392 196 408 mean 0.22 0.25
title The ball's shaded side is the sky's light times albedo / pi
why Away from the sun the cosine-weighted ball averages 0.2345: the light the sky and the ground send, times the cosine, gathered over the hemisphere (Lesson 40's irradiance), times the diffuse BRDF, albedo / pi. Without the pi it is 0.737 (measured, Lesson 137, Step 7).
hint A cosine-weighted sample of a diffuse surface is (albedo / pi) x L x cos(theta) / (cos(theta) / pi), with L the map's texel in the sample's direction.

region 316 392 332 408 spread 0 0.10
title The map's own directions leave little grain on the sunlit side
why On the side facing the sun most of the light comes from a few texels. Directions drawn in proportion to the map's light go there, and every sample brings back nearly the same: 0.061 here. Cosine-weighted directions seldom find the sun: 0.326, and bright specks (measured, Lesson 137, Step 7).
hint Draw a row with the rows' prefix sum, then a column with that row's, each by a binary search for the first entry above a uniform number.

region 316 392 332 408 mean 0.55 0.62
title Samples from the map are divided by their own pdf
why The sunlit side averages 0.592. A texel is drawn with the chance of its weight over the map's total; spread over its area of the map that is the weight over the total times 256 x 128, and as a pdf over directions it is divided by 2 pi^2 sin(theta). Without the sin(theta) the side is 0.655; without the 256 x 128, white; not over the total, black (measured, Lesson 137, Step 7).
hint pdf = weight / total x 256 x 128 / (2 pi^2 sin(theta)), with theta the direction's own, not the texel centre's.

region 436 392 452 408 mean 0.21 0.26
title Directions from the map light the shaded side right too
why Away from the sun the surface hides the sun, and about two thirds of the directions drawn from the map fall behind it, the sun's among them: each adds nothing and still counts. The few that reach the sky keep the mean right, 0.2345, the cosine-weighted ball's. Divided by the samples that count, not by all 64, it is 0.738 (measured, Lesson 137, Step 7).
hint A direction below the surface adds 0 to the sum and 1 to the count.
