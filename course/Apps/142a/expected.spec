# Lesson 142, App A: a mirror box, 512 x 256, two panels of the same camera inside a closed box of glossy metal walls,
# its edges lit by strips, a ball of light inside. Left: every path stops after its third wall. Right: every path goes
# on, ended by Russian roulette after three sure walls. Every wall lit by multiple importance sampling; 16 frames of 16
# paths a pixel averaged. The expected values are the reference app's on the course's GPU, and hold for 10 other seeds
# and for a store rounded down or up (Lesson 142, Step 6).
lesson L142a Russian roulette: deep bounces in a mirror box
render size 512 256 compute
shader Shaders/mirrors.comp
args --width 512 --height 256 --frames 16

requires OpRayQueryProceedKHR
title Every ray query is walked through the scene
why A ray query commits nothing until rayQueryProceedEXT walks it through the top level: every camera ray would meet nothing and the whole picture would be black.
hint After each rayQueryInitializeEXT, call rayQueryProceedEXT until it returns false.

region 110 122 146 144 mean 0 0.03
title The left panel stops every path after its third wall
why The left panel ends every path after its third wall, so the light that took four bounces or more is never counted: this far end of the corridor, beyond the third reflection, averages 0.0081 there. With the left panel playing the roulette too, it shows the deep reflections: 0.3232 (measured, Lesson 142, Step 7).
hint In the left panel, the half of the picture with x below half the width, leave the loop over walls after wall 3, the walls counted from 1.

region 366 122 402 144 mean 0.30 0.345
title Russian roulette keeps the deep reflections, at their right brightness
why From its third wall on, a right-panel path goes on with the chance p of its throughput's largest channel, at most 0.95, and is divided by p: the far end of the corridor averages 0.3222. Not divided by p, 0.1104; divided by 1 - p, white; ended when the number is below p, 0.0385; stopped after three walls as on the left, 0.0103; the lobe's direction that meets the ball left out, 0.2057; every frame given the weight 1, 0.2908 (measured, Lesson 142, Step 7).
hint From wall 3 on, in the right panel: p = min(the throughput's largest channel, 0.95); a new number at or above p ends the path; otherwise divide the throughput by p.

region 128 205 152 240 mean 0.41 0.445
title MIS lights the floor under the ball, in the left panel
why The rough floor's glow under the ball is found both ways, by a point on the ball and by the floor's lobe, each over the sum of both pdfs at its own direction: 0.4236 here. Both counted in full, each over its own pdf, 0.4891; the point on the ball over its own pdf alone, 0.4641; the lobe's direction that meets the ball counted in full, 0.4504; the point on the ball left out, 0.4009; the lobe's direction left out, 0.0808. The floor and the ceiling swapped in the box's corners make the floor a sharp mirror facing out of the box, 0.0000; the floor's corners across it, 0.3881 (measured, Lesson 142, Step 7).
hint At each wall: f L cos / (p_light + p_lobe) for the point on the ball; for the lobe's direction that meets the ball, the throughput (which holds f cos / p_lobe) times L times p_lobe / (p_lobe + p_light).

region 384 205 408 240 mean 0.565 0.595
title MIS lights the floor under the ball, in the right panel
why The same glow in the right panel, with every bounce after it: 0.5785. Both counted in full, 0.6438; the point on the ball over its own pdf alone, 0.6175; the lobe's hit counted in full, 0.6076; the point on the ball left out, 0.5533; the lobe's hit left out, 0.1761. The roulette's mistakes darken it too: not divided, 0.4658; the wrong way round, 0.5398 (measured, Lesson 142, Step 7).
hint Each of the two ways of finding the ball is divided by the sum of both pdfs at its own direction; the roulette divides a path that goes on by its chance.

region 296 205 346 235 spread 0 0.1
title Sixteen frames averaged leave the floor smooth
why Sixteen frames of 16 paths, averaged with NextAccumulationFrame's weights, are 256 paths a pixel: this stretch of the right panel's floor spreads by 0.0766. Every frame given the weight 1, 0.1977; every frame the same random numbers, 0.1945; the key changed every frame, 0.1977; the update the wrong way round, 0.1882 (measured, Lesson 142, Step 7).
hint Each frame: NextAccumulationFrame of the state, a key that does not change, and the samples; push the frame's index and the weight; average + (estimate - average) x weight.
