# Lesson 19 — Subgroup operations
lesson L19 Subgroup operations
render size 320 200 time 0.0 geometry quad subgroups

pixel 80 100 rgb 64 32 191 tol 16
title The averaged ramp matches the ramp
why Each pixel's value is replaced by the mean of that value across its subgroup. A subgroup is a few neighbouring pixels, and for a ramp the mean over a few neighbours is close to the pixel's own value, so the picture should look unchanged. The tolerance, 16 levels, still holds for the mean over a full subgroup up to 41 pixels wide, or one cut by a straight edge up to 32 pixels wide in blocks of 1, 2 or 4 rows, so a correct shader passes on GPUs whose subgroups are wider than this one's (Lesson 19, Step 10, computed for 32 and 64 lanes). A colour far off here means the sum was divided by the wrong number.
hint Divide the sum by the number of lanes that took part, counted by the hardware rather than assumed: which subgroup operation counts them?

pixel 240 100 rgb 192 96 63 tol 16
title And at the other end
why Two points confirm the ramp is intact across its whole range rather than right at one place by coincidence.
hint Nothing new. If one passes and the other does not, look at whether you clamped something.

mean 0.40 0.43
title Overall brightness is unchanged by the averaging
why Averaging moves value between neighbouring pixels but must not brighten or darken the picture: the ramp's mean brightness is 0.417. A sum left undivided is far brighter; a sum divided by a number larger than the subgroup, such as a hard-coded 32 on a GPU whose subgroups are smaller, is darker.
hint Far brighter means the sum was not divided; darker means it was divided by more than the lanes that took part. The count must be those lanes, whatever the hardware's width is.

requires OpGroupNonUniformFAdd
title The sum is a subgroup reduction
why This is the point of the lesson. subgroupAdd adds a value across every active lane of the subgroup and gives every lane the total, with no shared memory and no barrier.
hint The sum must come from one subgroup operation over the active lanes, from the arithmetic set, and that set needs its own extension line (Lesson 19, Step 2's table).

forbids OpBranchConditional
title The shader is branch-free
why A reduction inside divergent control flow adds only the lanes that took that path, which is rarely what was meant. Keeping this shader branch-free avoids the question.
hint No if is needed here, and no ?: between two expressions either: glslang compiles that to a branch too.

pixel 256 53 rgb 204 102 51 tol 16
title A pixel in a part-full subgroup matches the ramp
why On the course's GPU, pixel (256, 53) is the only active lane of its subgroup: it lies on one of the lines of part-full subgroups (Lesson 19, Step 4). Divided by the lanes that took part, its mean is its own x, 0.80; divided by 8, by gl_SubgroupSize or by a cluster's 4, it is an eighth or a quarter of that, far outside 16 levels. On another GPU this pixel is most likely in a full subgroup: a correct shader still passes (its mean is within 16 levels of the ramp for a full subgroup up to 41 pixels wide), and so does a wrong count that is right in full subgroups, which this check then cannot see.
hint How many lanes took part in this pixel's sum? Count them; a number written in, or the subgroup's width, also counts lanes that took no part.

forbids BuiltIn.SubgroupSize
title The count does not read the subgroup's width
why gl_SubgroupSize is how many lanes the subgroup has, active or not; the mean needs how many took part. glslang declares the built-in in the compiled shader only when the shader reads it, and this shader has no need to.
hint The width of the subgroup is not the number of values in the sum. Count the lanes that gave a value.
