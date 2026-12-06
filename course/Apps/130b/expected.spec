# Lesson 130, App B: neon. Eight neon bars stand at z = -2.5 over a wet floor of four strips, each 2 wide, from glassy
# (left, roughness 0.02) to rough (right, 0.55); two bars over each strip. Each floor pixel averages 64 lobe rays. The
# bars' reflections hang below their feet (row 232) and fan in towards the middle as they come nearer. 640 x 360 (the
# args line), the camera at (0, 1.1, 4.2) looking at (0, 0.8, -2.5). The regions' expected means are the reference
# app's on the course's GPU; the lobe rays' directions come from a hash of the pixel and the ray's number, so every run
# and every GPU draws the same random numbers.
lesson L130b Traced reflections: neon
render size 640 360 compute
shader Shaders/floor.rchit
methods rchit
args --width 640 --height 360

requires OpTraceRayKHR
title The floor traces its lobe rays
why A rough floor shows what its lobe rays see: its closest-hit shader traces them itself, with traceRayEXT, which compiles to OpTraceRayKHR. A floor that only adds its own colour shows no reflection at all (measured, Lesson 130, Step 6).
hint For each of the rays: traceRayEXT(scene, gl_RayFlagsOpaqueEXT, 0xFF, 1, 2, 0, origin, 0.0, l, 100.0, 1), the lobe ray's payload at location 1.

region 348 120 357 180 mean 0.65 0.80
title A bar seen by the camera runs the bars' camera-ray record: white down its middle
why A camera ray is ray type 0: it runs record offset + geometry x 2 + 0 of the instance it hits. Every bar's instance has the plan's offset, 8, whose ray type 0 record runs neon.rchit, the tube with its white-hot middle. With the bars' offset 0 they run the floor's record and come out nearly black (measured, Lesson 130, Step 6).
hint Each instance's sbtOffset is plan.instanceOffsets of its place; HitGroupsFor gives the bars' ray type 0 record the neon group.

region 90 236 98 250 mean 0.34 0.44
title The glassy strip shows bar 0's reflection, bright
why Just below bar 0's foot, strip 0, roughness 0.02, mirrors it nearly as a mirror would: the lobe is narrow, nearly every ray meets the bar, and each, through seen.rchit, brings back 4 times its colour. With the lobe rays mirrored the wrong way, drawn evenly, traced from the floor itself, or run as ray type 0, this patch goes dark or grainy (measured, Lesson 130, Step 6).
hint l = reflect(dir, h) with h drawn from GGX's D; the lobe ray with record offset 1, stride 2, from the point 0.001 up, tmin 0.

region 118 236 134 250 mean 0.0 0.035
title Between the glassy strip's reflections, the floor stays dark
why A narrow lobe keeps each reflection to its bar: between bar 0 and bar 1 the glassy strip shows the night. Facets drawn evenly in height, or no G, spread light into the gap (measured, Lesson 130, Step 6).
hint cos h = sqrt((1 - u) / (1 + (a x a - 1) u)), a the roughness squared; G = G1(n . l) G1(n . v).

region 219 236 227 250 mean 0.29 0.36
title Strip 1 reads its own record: roughness 0.12
why Strip 1 is the floor's geometry 1; a camera ray that hits it runs record 0 + 1 x 2 + 0 = 2, whose data say roughness 0.12, and bar 2's reflection below its foot is a little softer than strip 0's. With the camera's stride 1, it runs record 1, a lobe-ray record, and is black; with a = roughness in place of its square, it is dimmer and wider (measured, Lesson 130, Step 6).
hint The camera's traceRayEXT passes record offset 0 and stride 2; strip g's data after the handle of RecordFor(plan, 0, g, 0).

region 376 236 392 250 mean 0.02 0.045
title Strip 2's reflections stay apart
why Strip 2, roughness 0.3, blurs each reflection but keeps a dark gap between bar 4's and bar 5's. With GGX's a taken as the roughness, not its square, the lobe is far wider and the gap fills; with the strips' data written into the wrong records, strip 2 reads data never written and shows nothing (measured, Lesson 130, Step 6).
hint a = roughness x roughness; the data after the handle of each strip's ray type 0 record.

region 412 236 420 250 mean 0.31 0.37
title Strip 2 shows bar 5's reflection as bright as the BRDF says
why Each lobe ray brings back what it saw times G F (v . h) / ((n . v)(n . h)): Lesson 39's BRDF times the cosine, over the chance of drawing the ray. Fresnel of n . v in place of v . h, or a sum divided by only the rays that left above the floor, makes this patch too bright; the weight without (v . h) / ((n . v)(n . h)) too dark (measured, Lesson 130, Step 6).
hint F = f0 + (1 - f0) (1 - v . h)^5; the weight G F vh / (nv cosH); the sum over every ray, divided by rays.

region 470 240 600 300 mean 0.095 0.115
title The rough strip glows evenly under its bars
why Strip 3, roughness 0.55, spreads bar 6's and bar 7's light over a wide patch: a mean over 7,800 pixels is steady even though each pixel is grainy. Its brightness moves with every term: G, F, the weight, the division, and the strip's own record (measured, Lesson 130, Step 6).
hint Strip 3's record: roughness 0.55, F0 0.6; G with k = (roughness + 1)^2 / 8.
