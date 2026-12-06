# Lesson 141, App A: Veach's plates, 768 x 256, three panels of the same camera: four metal plates, sharp at the back
# and rough at the front, under four round lights, small to large, each sending out the same power. Left: BRDF
# sampling, directions from the plate's GGX lobe. Middle: light sampling, directions towards a point on a light. Right:
# MIS, one of each, weighed by the balance heuristic. 32 pairs of directions a pixel. The expected values are the
# reference app's on the course's GPU, and hold for 20 other seeds and for a store rounded down or up (Lesson 141,
# Step 6).
lesson L141a Multiple importance sampling: Veach's plates
render size 768 256 compute
shader Shaders/plates.comp
args --width 768 --height 256

requires OpRayQueryProceedKHR
title Every ray query is walked through the scene
why A ray query commits nothing until rayQueryProceedEXT walks it through the top level: every camera ray would meet nothing and the whole picture would be black.
hint After each rayQueryInitializeEXT, call rayQueryProceedEXT until it returns false.

region 178 102 206 117 mean 0.46 0.5
title BRDF sampling finds the large light in the sharpest plate
why The far plate is so sharp that a direction from its lobe lands inside the large light's image every time: the left panel's region there averages 0.480, with almost no grain. The lobe's pdf of the light's direction without its division by 4 (v . h) gives 0.212; GGX's a taken as the roughness, not its square, 0.325; G with the eye's factor only, 0.532; no division by 4 cos cos, 0.611; the left panel drawing towards the lights, 0.050 (measured, Lesson 141, Step 7).
hint Draw h with cos(theta_h)^2 = (1 - u) / (1 + (a^2 - 1) u), take l = reflect(-v, h), and divide by D(n.h) (n.h) / (4 (h.v)), with a the roughness squared.

region 434 102 462 117 spread 0.06 1
title Light sampling seldom finds the sharpest plate's narrow lobe
why The middle panel is the comparison: a point chosen on the large light is almost never inside the far plate's narrow lobe, and a sample that is counts far too much, so the region is speckled: 0.161. Drawn from the lobe there too, it spreads by 0.003 (measured, Lesson 141, Step 7).
hint The middle panel's pairs are two directions towards points on the lights, each divided by the light's pdf.

region 690 102 718 117 mean 0.46 0.5
title MIS finds the large light in the sharpest plate
why Under MIS the far plate's lobe carries the large light's image: 0.480, the left panel's value. The pair halved gives 0.240; one sample of each averaged, each over its own pdf, 0.259; each sample's other pdf taken at the other sample's direction, 0.434; both added, each over its own pdf, 0.501 (measured, Lesson 141, Step 7).
hint Divide each of the pair's two samples by p_lobe + p_light, both at that sample's own direction, and add the two.

region 690 102 718 117 spread 0 0.03
title MIS leaves the large light in the sharpest plate smooth
why The light's samples that land in the narrow lobe weigh almost nothing there, since the lobe's pdf is far larger: the region spreads by 0.008. A light sample divided by its own pdf alone spreads it to 0.075; both samples over their own pdf, 0.074 (measured, Lesson 141, Step 7).
hint The light's sample is divided by p_lobe(w2) + p_light(w2), not by p_light(w2) alone.

region 44 199 80 217 spread 0.045 1
title BRDF sampling seldom finds the small light in the roughest plate
why The left panel is the comparison: the near plate's broad lobe almost never finds the smallest light, and when it does the sample is very large, so the region is a few bright specks on black: 0.118. Drawn towards the lights there too, it spreads by 0.028 (measured, Lesson 141, Step 7).
hint The left panel's pairs are two directions from the plate's lobe, each divided by the lobe's pdf.

region 300 199 336 217 mean 0.06 0.08
title Light sampling weighs each point on a light by its distance, its cosine and the light's area
why A point uniform over the chosen light's sphere has the pdf 1 / 4 x d^2 / (cos(theta') 4 pi r^2) over directions; the middle panel's region on the near plate, lit by the smallest light, averages 0.068. The area left out gives 0.977; d for d squared, 0.570; the cosine at the light left out, 0.136; the chance 1 / 4 left out, 0.017. Lesson 39's model is in every sample too: a for a squared, 0.022; G with one factor, 0.089; no 4 cos cos, 0.055; no pi in D, 0.214 (measured, Lesson 141, Step 7).
hint The light's pdf is a quarter of d^2 over cos(theta') times 4 pi r^2; the BRDF is D G F / (4 (n.l)(n.v)), with a the roughness squared.

region 556 199 592 217 mean 0.06 0.08
title MIS finds the small light in the roughest plate
why Under MIS the light's samples carry the smallest light's image in the near plate: 0.068, the middle panel's value. The pair halved gives 0.034; one sample of each averaged, each over its own pdf, 0.045; the light's area left out, 0.939; the chance left out, 0.017 (measured, Lesson 141, Step 7).
hint Each sample over the sum of both pdfs at its own direction; the two added; the light's pdf as the middle panel's.

region 556 199 592 217 spread 0 0.06
title MIS leaves the small light in the roughest plate smooth
why The lobe's samples that happen to find the smallest light weigh almost nothing there, since the light's pdf is far larger: the region spreads by 0.033. The lobe's sample over its own pdf alone spreads it to 0.103; each sample's other pdf taken at the other sample's direction, 0.097 (measured, Lesson 141, Step 7).
hint The lobe's sample is divided by p_lobe(w1) + p_light(w1), the light's pdf of the point that direction met on the light.
