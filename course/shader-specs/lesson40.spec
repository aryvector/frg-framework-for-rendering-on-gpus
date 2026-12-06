# Lesson 40 — Image-based lighting, second edition
# shadertool's sphere at time 0, the camera at (0, 1.2, 3.5), lit only by the cube map env_*.png (six faces, one flat
# colour each). The model: (1 - F) times kAlbedo times the average of the environment over kRings by kRings directions
# spread over the hemisphere round N as the cosine weights them, plus F times the environment along reflect(-V, N),
# with Schlick's F of dot(N, V), all times kEnvironment, with the constants of Lesson 40. Every colour below was
# measured on the course's software GPU from exactly that (Lesson 40, Step 7).
lesson L40 Image-based lighting
render size 256 256 time 0.0 geometry sphere cubemap env_px.png,env_nx.png,env_py.png,env_ny.png,env_pz.png,env_nz.png

pixel 182 112 rgb 198 119 87 tol 8
title The diffuse gathers the whole hemisphere
why Here N points mostly right, at the warm +X face, but the hemisphere round N also takes in the sky and the grey faces round it. With the face along N alone, 57 too bright in the channel furthest off; with one colour for every direction, 52 too dark; without the cosine weight, 15 too dark; with F0 in place of F, which is 0.11 here, 35 too dark.
hint Is the diffuse the plain average of many directions round N, spread over a disc evenly (as many per unit of area) and lifted straight up onto the hemisphere? Not the one face N points at.

pixel 128 70 rgb 139 105 108 tol 8
title The top mirrors what R points at
why Near the top N points at the sky, but the eye's ray bounces off up and away, mostly towards the far face, -Z, which is darker. With N for the mirror too, 27 too bright; with the face along N for the diffuse as well, 49; with F0 in place of F, which is 0.14 here, 27 too dark; with the whole diffuse, not times 1 - F, 19 too bright.
hint Which direction does the mirror look along: where does the eye's ray go after it bounces? Which way does that ray arrive, and what does reflect expect? Then the share: F of the angle between N and V on the mirror, the rest on the diffuse.

pixel 176 146 rgb 161 93 69 tol 8
title The diffuse looks round N, the mirror along R
why Here N points mostly towards you, at the grey +Z face behind the camera, and R points right, at the warm +X face. With the diffuse from the one face R points at, 83 too bright; gathered round R instead of N, 11 off, its blue too dark; with the face along N alone, 49 too dark; with one colour, 35 too dark.
hint The diffuse gathers round the normal, the mirror looks along the bounced ray: is each built round the right one?

requires GLSL.Reflect
title The mirror uses reflect
why The mirror shows the environment along the direction the eye's ray bounces to, which GLSL's reflect works out. This check sees only that reflect is called.
hint GLSL's reflect bounces a direction arriving at the surface. Which way does the eye's ray arrive?

requires OpImageSampleExplicitLod
title The gathering reads a chosen level
why textureLod compiles to OpImageSampleExplicitLod; texture() to OpImageSampleImplicitLod, the GPU choosing the level from how fast the direction changes between neighbouring pixels. shadertool's cube map has only level 0, so here both draw the same picture; with a mip chain the 256 look-ups would read blurred levels. The mirror may use either.
hint Which call lets you say which mip level the gathering reads, rather than the GPU choosing from the pixels round it (Lesson 29)?
