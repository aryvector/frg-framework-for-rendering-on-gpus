# Lesson 140, App A: a Cornell box lit by one small lamp in its ceiling, 512 x 256, two views of the same box side by
# side, path traced with ray queries and averaged over 16 frames (the args line), the first 4 frames a preview of direct
# light only. Left: brute force, light found only when a bounce happens to hit the lamp. Right: next event estimation,
# a point on the lamp and a shadow ray at every bounce. The expected values are the reference app's on the course's
# GPU, and hold for 20 other seeds (Lesson 140, Step 6).
lesson L140a Next event estimation: a small lamp in a Cornell box
render size 512 256 compute
shader Shaders/box.comp
args --width 512 --height 256 --frames 16

requires OpRayQueryProceedKHR
title Every ray query is walked through the scene
why A ray query commits nothing until rayQueryProceedEXT walks it through the top level: every camera ray would meet nothing and the whole picture would be black.
hint After each rayQueryInitializeEXT, call rayQueryProceedEXT until it returns false.

region 356 225 391 240 mean 0.43 0.51
title The floor in front is lit by next event estimation
why Each sample of the right half's floor adds the albedo over pi, times the lamp's light, times cos(theta) cos(theta') times the lamp's area over d squared, for a point on the lamp the shadow ray can see: the region averages 0.467. The cosine at the lamp left out gives 0.531; d for d squared 0.912; the area left out, or the lamp counted again when a bounce hits it, more still; a shadow ray run past the lamp (tmax 100) finds the lamp itself and gives 0 (measured, Lesson 140, Step 7).
hint The weight is albedo / pi x light x cos(theta) x cos(theta') x area / d^2; the shadow ray stops at d x (1 - 1e-4); a bounce that hits the lamp adds nothing in the right half.

region 396 70 446 120 spread 0 0.2
title Next event estimation leaves little grain
why Every sample of the right half reaches the lamp, so the samples differ only in their distances and cosines: the back wall's region spreads by 0.146, most of it the light's real fall-off. Done by brute force, a few samples a pixel hit the lamp and most do not: 0.418 (measured, Lesson 140, Step 7).
hint In the right half, at every bounce, before the bounce is traced, add the light of one point chosen on the lamp.

region 100 225 135 240 spread 0.3 1
title Brute force finds the lamp only by chance
why The left half is the comparison: a bounce adds the lamp's light only when it happens to hit the lamp, and then a large amount, so the floor is speckled: 0.435. Next event estimation in the left half too gives 0.033 (measured, Lesson 140, Step 7).
hint The left half never chooses a point on the lamp: its paths count the lamp's light when a bounce hits the lamp's face from below.

region 426 226 456 236 mean 0 0.08
title The blue ball casts a shadow
why Behind the blue ball, seen from the lamp, the floor is hidden from almost the whole lamp: 0.018. Without a shadow ray every point on the lamp counts as seen, and the shadow is gone: 0.403 (measured, Lesson 140, Step 7).
hint Trace a ray from OffsetRayOrigin of the point towards the point on the lamp, tMax d x (1 - 1e-4); if it commits anything, the sample adds nothing.

region 316 8 356 28 mean 0.105 0.14
title The ceiling is lit by the walls, and the preview is thrown away
why The lamp faces down, so the ceiling gets only light that has bounced once: 0.121 with 2 bounces. The 4 preview frames trace 1 bounce and leave the ceiling black; an average that is not started over when the bounces change keeps them, 0.091. Rays started on their own surface, not at OffsetRayOrigin, find it again: the ceiling comes out 0.004 (measured, Lesson 140, Step 7).
hint Put this frame's bounces in the accumulation key, so that NextAccumulationFrame starts over when they change; start every ray at OffsetRayOrigin(p, n).

region 316 8 356 28 spread 0 0.048
title Sixteen frames are averaged
why The ceiling's light is all from bounces, so its grain is the paths' noise: 0.034 after the 12 frames of the full average. This frame's estimate alone leaves 0.108; every frame weighing one half leaves 0.063 (measured, Lesson 140, Step 7).
hint The average moves by NextAccumulationFrame's weight towards each frame's estimate: average + (estimate - average) x weight.

region 366 28 411 36 mean 0.12 0.18
title Only points the lamp faces are lit by it
why The ceiling just in front of the lamp is above the lamp's face, so cos(theta') is below 0 there: 0.150, all of it bounced light. With the cosines not checked, the lamp adds negative light there: 0.051 (measured, Lesson 140, Step 7).
hint Add nothing when cos(theta) or cos(theta') is 0 or below.
