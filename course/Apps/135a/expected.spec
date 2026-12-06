# Lesson 135, App A: a banded ball path traced by ray queries from a compute shader, in a furnace on the left and in a
# sky on the right, 64 paths a pixel and 4 bounces, 500 x 250 (the args line). In the furnace every surface gives off
# (0.11, 0.13, 0.15) and every white surface reflects all it receives, so every path that meets only white brings back
# 5 times that, (0.55, 0.65, 0.75): 140, 166 and 191 of 255. The expected values are the reference app's on the
# course's GPU.
lesson L135a The rendering equation: a furnace test
render size 500 250 compute
shader Shaders/furnace.comp
args --width 500 --height 250

requires OpRayQueryProceedKHR
title Every ray query is walked through the scene
why A ray query commits nothing until rayQueryProceedEXT walks it through the top level: every ray would meet nothing, the furnace would be black and the sky half all sky.
hint After each rayQueryInitializeEXT, call rayQueryProceedEXT until it returns false.

pixel 20 20 rgb 140 166 191 tol 2
title The furnace's walls bring back their light times the bounces plus one
why Every surface of the furnace gives off E = (0.11, 0.13, 0.15) and its walls reflect all they receive, so a path of 4 bounces collects E five times: once where the camera's ray lands and once after each bounce, 5 E = (0.55, 0.65, 0.75). A loop that stops one bounce early collects 4 E: (112, 133, 153) (measured, Lesson 135, Step 6).
hint The loop runs for bounce = 0 up to and including maxBounces; it adds the emission at every surface, and leaves after adding it at the last.

region 5 226 120 250 spread 0 0.003
title No seam between the furnace and FurnaceRadiance
why The 12 rows at the bottom of the left half are painted with FurnaceRadiance(E, 1, 4), Lesson 134's closed form, worked out on the CPU and pushed; the rows above them are the GPU's paths. Where both are right they are one colour and this band, half of each, has no spread. A loop with a bounce too few or too many, or the CPU's answer asked for the wrong bounces, draws a line across it: spread 0.065 for both (measured, Lesson 135, Step 6).
hint push.furnace is FurnaceRadiance(kEmission, (1, 1, 1), maxBounces): the same E and the same bounce count as the shader's.

region 100 50 150 72 mean 0.645 0.655
title The white band vanishes in the furnace
why The ball's top band is white, its directions cosine-weighted: f = 1 / pi, pdf = cos(theta) / pi, so f x cos(theta) / pdf is exactly 1 and every path from it brings back 5 E, the walls' colour, brightness 0.650. Without the cosine term the weight is 1 / cos(theta), far above 1; with f the albedo alone, not over pi, every bounce is pi times too bright. Either way the band is white, brightness 1 (measured, Lesson 135, Step 6).
hint f is the albedo over pi; the cosine is dot(w, n); pdf is dot(w, n) over pi; the weight is f x cos(theta) / pdf.

region 100 50 150 72 spread 0 0.003
title Cosine-weighted directions leave no grain on white
why With cosine-weighted directions and an albedo of 1 the weight of every sample is exactly 1, so every path brings back the same light and the band is flat. A weight that changes from direction to direction leaves grain: with the pdf written 1 / pi, without its cosine, spread 0.012 (measured, Lesson 135, Step 6).
hint The direction: r and a random angle, sqrt(r) from the centre of the disc, lifted to height sqrt(1 - r); pdf its height over pi.

region 50 96 200 118 mean 0.645 0.655
title The coated band conserves energy: it vanishes too
why This band is white under a clear coat (Lesson 38): the coat reflects F, Schlick's share, and lets 1 - F through to the white beneath. Chosen with probability F and 1 - F, each is weighted by its share over its probability, 1, and the band is the walls' colour. With the white's f left at 1 / pi, not (1 - F) / pi, the band reflects F + 1 = more than it receives, and comes out brighter at the rim: 0.676. The mirror weighted F, not F over the probability of choosing it, comes out darker: 0.626 (measured, Lesson 135, Step 6).
hint The diffuse f under the coat is (1 - F) / pi, and its pdf (1 - F) x cos(theta) / pi: the probability of choosing the white, times the cosine-weighted density.

region 90 145 160 165 mean 0.385 0.395
title The grey band reflects half: E plus half of four E
why The third band has an albedo of 0.5. Its pixels collect E where the camera's ray lands, and then half of what each of the four bounces brings: E + 0.5 x 4 E = 3 E = (0.33, 0.39, 0.45), brightness 0.390. The throughput multiplied before the emission is added gives 0.259; the emission added without the throughput, 0.650 (measured, Lesson 135, Step 6).
hint f = 0.5 / pi on this band; each surface adds throughput x E, and only then is the throughput multiplied by the bounce's weight.

region 100 188 150 198 mean 0.635 0.665
title Uniform directions: right on average
why The bottom band is white with directions uniform over the hemisphere: pdf = 1 / (2 pi), so each sample's weight is (1 / pi) x cos(theta) x 2 pi = 2 cos(theta), on average 1. Its pixels average the walls' 0.650. A pdf of 1 / pi halves the weight and the band comes out dark: 0.390, the grey band's (measured, Lesson 135, Step 6).
hint The hemisphere is 2 pi of solid angle: the uniform pdf is 1 / (2 pi).

region 100 188 150 198 spread 0.02 1
title Uniform directions: grainy
why The weight 2 cos(theta) is 0 at the horizon and 2 straight up, so each path brings back a different amount and the band is grainy, 0.035 here at 64 paths a pixel. Weighted by the albedo alone, as if the directions were cosine-weighted, every path brings back the same, and the band has no grain, spread 0.0001 (measured, Lesson 135, Step 6): right here only because the furnace is the same in every direction.
hint The weight is f x cos(theta) / pdf for every way of choosing; only the cosine-weighted pdf cancels the cosine.

pixel 499 249 rgb 41 33 28 tol 2
title The last row and column are traced
why 500 x 250 is not a multiple of 8: PlanPathTracer rounds the groups up, 63 x 32, so the last group of each row and column covers the edge. Groups rounded down, 62 x 31, never reach this corner pixel, which is then never written: black here (measured, Lesson 135, Step 6). Here the camera's ray meets nothing: the sky's ground colour.
hint Dispatch the plan's groups, from PlanPathTracer, not the size divided by 8.
