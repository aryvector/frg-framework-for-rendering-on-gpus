# Lesson 143, App A: a glass ball above a tiled floor, lit by a ball of light, path traced in a compute shader, 512 x 384,
# 1024 paths a pixel. The ball bends the light into a caustic in its own shadow. The expected values are the reference
# app's on the course's GPU, and hold for 8 other seeds (Lesson 143, Step 6).
lesson L143a Refraction and caustics: a glass ball
render size 512 384 compute
args --width 512 --height 384

region 146 190 174 200 mean 0.50 0.555
title The floor in the light, found two ways and weighed by MIS
why At the floor the light is found by a point chosen on the light and by the floor's own cosine-weighted direction, each over the sum of both pdfs (the balance heuristic, Lesson 141): this tile reads 0.5256. Both counted in full, 0.7580; the point on the light over its own pdf alone, 0.5819; the floor's direction that meets the light counted in full, 0.7263; the point on the light left out, 0.1642; the floor's direction that meets the light left out, 0.4604 (measured, Lesson 143, Step 7).
hint Point on the light: albedo / pi x L x cos / (pdfLight + pdfFloor). The floor's direction that meets the light: throughput x L x pdfFloor / (pdfFloor + pdfLight).

region 282 248 300 262 mean 0.90 0.97
title The ball focuses the light into a caustic
why Light that enters the ball bends towards the normal (eta 1 / 1.5 going in, 1.5 coming out) and leaves bent again: the ball is a lens, and its focus lands on the floor as a bright patch in its own shadow, 0.9342 here. The index ratio upside down, 0.1444; the outward normal used inside, 0.0849; the refracted direction with a plus, 0.1077; F0 not squared, 0.8605; a light met through the glass weighed as if met from the floor, 0.6354 (measured, Lesson 143, Step 7).
hint eta is the index on the incoming side over the far side's; n faces the ray; the new direction is eta d + (eta cos i - cos t) n; a light met right after the glass counts in full.

region 228 108 240 116 mean 0.62 0.74
title The light, reflected in the glass
why The ball reflects a share F of the light that meets it, Schlick's F with F0 = ((n - 1) / (n + 1))^2 = 0.04 (Lesson 38): the light's reflection on top of the ball reads 0.6821. F ignored, 0.2844; the path weighted by F as well as chosen with it, 0.2706; F0 not squared, 0.9585; Schlick's power 2 for 5, 0.9575 (measured, Lesson 143, Step 7).
hint Reflect when a new number is below F, refract otherwise, and leave the throughput alone: the choice is the weighting.

region 252 230 272 240 mean 0 0.10
title The ball casts a shadow round its caustic
why A point on the light is counted only if the glass ball is not in the way: the light through the glass comes back by the floor's own directions, which go through the ball and meet the light. This patch of the shadow reads 0.0626. With the ball not tested, the light is counted straight through the glass: 0.2886 (measured, Lesson 143, Step 7).
hint Before counting a point on the light, test the ray towards it against the glass ball; a hit nearer than the light means nothing.

region 264 204 288 212 mean 0.14 0.21
title Light reflected inside the ball
why At the bottom of the ball you see light that was reflected inside the glass, by Fresnel's F at the angle on the air side: 0.1743 here. F ignored, 0.0647; weighted as well as chosen, 0.0573; F0 not squared, 0.2628; Schlick's power 2 for 5, 0.3556; the outward normal used inside, 0.8185 (measured, Lesson 143, Step 7).
hint Inside the glass, F is Schlick's at cos(t), the angle in the air; where no refracted ray exists, F is 1.
