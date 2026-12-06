# Lesson 03 — GLSL fluency
lesson L03 GLSL fluency
render size 256 256 time 0.0 geometry plane

pixel 128 128 rgb 128 128 0 tol 20
title The centre of the plane is olive: half red, half green
why The interpolated UV at the centre of the surface is roughly (0.5, 0.5). Writing that into red and green gives half intensity in both.
hint You receive v_uv already interpolated. Do not recompute it from gl_FragCoord.

monotonic 128 r increasing from 70 to 185 rise 128
title Red increases across the surface
why The coordinate is blended across the plane, so along a row of the plane it changes gradually and one way: red driven by it must rise without jumping back. The check reads the columns the plane covers on this row, 68 to 187, a little inside them, and red must also climb by at least 128 levels between them: a red that never changes never jumps back either.
hint If red does not change along the row, or jumps, check that it comes from v_uv.x, and that you did not declare the input with the flat qualifier by mistake.

pixel 60 150 rgb 17 241 0 tol 30
title Near the plane's corner, the colour comes from the plane, not the screen
why Pixel (60, 150) is close to the corner where the surface coordinate is (0, 1): green high, red low. A shader that rebuilt the coordinate from gl_FragCoord would give it about (60, 150, 0) instead, because that is where the pixel is on the screen, not where it is on the plane.
hint Read v_uv, the input the vertex stage writes, rather than working a coordinate out from gl_FragCoord.

requires OpExtInst
title The shader calls a GLSL built-in
why Built-ins such as clamp and mix say in one word what you mean, and the driver's compiler knows them: many GPUs clamp to 0 to 1 as part of the instruction before it, at no cost. Reaching for them rather than writing the arithmetic yourself is a habit worth forming now.
hint Clamp the interpolated coordinate rather than assuming it is already in range.

forbids OpImageSampleImplicitLod
title No texture is sampled
why This lesson is about the wire between vertex and fragment stages, not about textures. Sampling one would hide whether the interpolation is doing what you think.
hint Produce the colour from the interpolated coordinate alone.
