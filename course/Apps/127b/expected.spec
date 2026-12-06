# Lesson 127, App B: divergence. A floor and three balls, matte, striped and mirror, traced by one compute shader with
# ray queries, one invocation a ray. Upper left: the rays in order, each lane through its own pixel. Upper right: the
# same rays shuffled among the lanes (a Fisher-Yates shuffle of CpuRandom with seed 127), each colour stored at its
# ray's own pixel, so the picture comes out whole. Lower half: for each lane, how many different branches its subgroup
# took, from dark blue for 1 to pale yellow for 5, each brighter than the one before. 512 x 512, one frame. The expected
# colours are the reference app's on the course's GPU, whose subgroups have 8 lanes: one row of 8 pixels of an 8 x 8
# group. The heat maps' checks hold for any subgroup of 8 to 64 lanes: more lanes can only take more branches.
lesson L127b When inline beats a pipeline: divergence
render size 512 512 compute
shader Shaders/divergence.comp

requires OpRayQueryProceedKHR
title Each ray query is walked through the scene
why A ray query finds nothing until rayQueryProceedEXT walks it: every ray would be sky. Without it, stage 3 stops here (measured, Lesson 127, Step 6).
hint After each rayQueryInitializeEXT, rayQueryProceedEXT until it returns false.

requires OpGroupNonUniformBallot
title The subgroup votes with a ballot
why subgroupBallot gives every lane one mask, a bit for each lane whose condition is true: the whole subgroup's answer to "who takes this branch?" in one operation. Without it, stage 3 stops here (measured, Lesson 127, Step 6).
hint For each branch b, every lane: subgroupBallot(branch == b).

requires OpGroupNonUniformBallotBitCount
title The votes are counted
why A branch is taken by the subgroup when at least one lane votes for it: subgroupBallotBitCount of its mask is above 0. It compiles to OpGroupNonUniformBallotBitCount.
hint taken counts the branches whose ballot has a bit set.

pixel 128 20 rgb 104 141 206 tol 4
title In order: the sky
why A ray that meets nothing takes the sky's branch: the colour from the direction's height.
hint Branch 0 when the camera's query committed nothing.

pixel 60 128 rgb 129 38 30 tol 4
title In order: the matte ball
why Custom index 1 is branch 2: the matte red, shaded by the light's cosine.
hint The branch is the custom index plus 1; 0 is the sky.

pixel 120 105 rgb 58 162 81 tol 4
title In order: the striped ball
why Custom index 2 is branch 3: green and white bands by the point's height, fract(y x 8) below a half green.
hint The point is the eye plus the direction times the committed distance.

pixel 205 128 rgb 73 115 188 tol 4
title In order: the mirror ball shows the sky
why Custom index 3 is branch 4: a second query along the reflection. This point of the mirror ball reflects the sky above.
hint reflect(dir, normal); the second query from the point, tmin 0.001: what it commits colours the mirror.

pixel 316 128 rgb 129 38 30 tol 4
title Shuffled: each colour goes to its own ray's pixel
why A lane of the right half traces the ray the shuffle gives it, and stores the colour at that ray's pixel, not its own: the right picture is the left one again. Stored at the lane's own pixel, the right half is confetti and this pixel is not the matte ball's (measured, Lesson 127, Step 6).
hint Store at (ray % view + view, ray / view): the ray's own pixel, moved into the right half.

region 256 0 512 256 mean 0.555 0.557
title Shuffled: every pixel is written once
why The shuffle is a permutation: every ray exactly once. The picture is cleared to magenta first, so a pixel no ray wrote stays magenta and the mean rises above the left half's 0.556. Rays drawn at random with repeats leave such holes (measured, Lesson 127, Step 6).
hint Fisher and Yates: from the last place down to the second, swap the place with one chosen by Below(i + 1).

pixel 128 300 rgb 26 31 76 tol 4
title In order, a subgroup in the sky takes one branch
why Every lane of this subgroup, a row of 8 pixels on the course's GPU, meets the sky: one branch, dark blue. The group's 64 pixels are all open sky, far from the horizon: a subgroup never reaches past its group, so one of 32 or 64 lanes would meet only sky here as well.
hint Take the ballots after the query, before the switch, where every lane of the subgroup is.

region 0 256 256 512 mean 0.17 0.25
title In order, nearly every subgroup takes one branch
why Neighbouring pixels mostly meet the same thing: only the subgroups across an edge take two. On the course's GPU, 1.04 branches a subgroup, and the lower left half is nearly all dark blue, mean 0.181.
hint Count the branches, not the lanes: a branch counts once however many lanes take it.

region 256 256 512 512 mean 0.40 0.90
title Shuffled, the subgroups take many branches
why Shuffled, the lanes of a subgroup look at pixels from anywhere in the picture: 2.93 branches a subgroup on the course's GPU, against 1.04 in order, and the lower right half has mean 0.455. Ballots taken inside the branches, after the lanes have parted, see only the lanes that took them: every subgroup counts one branch, and the half is dark blue (measured, Lesson 127, Step 6).
hint Every lane votes in every ballot: the ballot loop runs before the switch, outside any if.
