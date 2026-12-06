# Lesson 146, App A: a floor and four balls under 1,024 coloured point lights, seen at a slant, twice side by side,
# 512 x 256. Both halves spend 4 shadow rays a pixel: on the left each goes to a light chosen uniformly, on the right
# to the light a reservoir kept of 32 candidates weighed by their unshadowed contribution. The expected values are the
# reference app's on the course's GPU, and hold for 20 other seeds (Lesson 146, Step 6).
lesson L146a ReSTIR for direct light: a thousand lights
render size 512 256 compute
shader Shaders/lights.comp
args --width 512 --height 256

requires OpRayQueryProceedKHR
title Every ray query is run to its end
why A ray query finds nothing until rayQueryProceedEXT has run it: without the loop every camera ray misses, and the whole picture is the sky.
hint Run each query with a loop over rayQueryProceedEXT before you read what it committed.

region 416 192 448 208 spread 0 0.14
title A reservoir's shadow rays leave less grain
why On the right each shadow ray goes to the light a reservoir kept of 32 candidates, weighed by what each gives this point: the region spreads by 0.0932. With one light chosen uniformly there too it spreads by 0.2185; with the target the light's brightness alone, without cos(theta) / d^2, by 0.1901 (measured, Lesson 146, Step 7).
hint Weigh each candidate by its target over its chance: target = brightness x cos(theta) / d^2, chance 1 / 1024.

region 160 192 192 208 spread 0.17 1
title Lights chosen uniformly leave more grain
why The left half is the comparison: the same floor spreads by 0.2245 there, one light chosen uniformly a shadow ray. With the reservoir on the left too it spreads by 0.0915 (measured, Lesson 146, Step 7).
hint In the left half, the light is min(floor(u x 1024), 1023), and no reservoir.

region 416 192 448 208 mean 0.36 0.45
title The reservoir's W weighs the light it kept
why The sample is the kept light's contribution times W = weightSum / (count x target kept): the region averages 0.4009. W without the count gives 0.7921; candidates weighed by their target alone, not over their chance, 0.0000; the keep test reversed 0.5578; the target times W in place of the contribution, white (measured, Lesson 146, Step 7).
hint Lesson 145's UpdateReservoir and FinalizeReservoir, in GLSL: the weight target x 1024, kept when u x sum < weight, and W = sum / (count x target).

region 160 192 192 208 mean 0.28 0.42
title A light chosen uniformly counts 1,024 times
why A light chosen with the chance 1 / 1024 stands for all 1,024: its contribution is divided by its chance. The region averages 0.3473; counted once, it is black, 0.0001 (measured, Lesson 146, Step 7).
hint Add the contribution times 1024 when the light is seen.

region 264 96 296 112 mean 0.10 0.16
title Light falls off with cos(theta) over d squared
why Out on the floor beyond the disc of lights, 3.3 to 5.2 from the middle, the lights are far away and shine in at a slant: the region averages 0.1246. Without cos(theta) it is 0.2912; divided by d where d squared belongs, 0.3725 (measured, Lesson 146, Step 7).
hint A light's contribution is albedo / pi x intensity x cos(theta) / d^2, cos(theta) = n . d / |d|, and its target the same without albedo / pi.

region 330 140 350 146 mean 0 0.40
title The balls cast shadows
why The floor just in front of the biggest ball lies in its shadow: the region averages 0.2829 on the right. With every light counted as seen, no shadow ray, it is 0.5560 (measured, Lesson 146, Step 7).
hint Give the kept light a shadow ray from OffsetRayOrigin of the point, along d / |d|, tMax |d| x (1 - 1e-4), and add nothing when it meets something.
