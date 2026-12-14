# fixit.spec - given. Lesson 40's sphere at time 0 in Lesson 40's surroundings (the six env_*.png here), and Lesson 40's
# constants. The colours are the lesson's model, measured on the course's GPU (Lesson 40, Step 7).
lesson L40 The mirror looks the wrong way
render size 256 256 time 0.0 geometry sphere cubemap env_px.png,env_nx.png,env_py.png,env_ny.png,env_pz.png,env_nz.png

pixel 182 112 rgb 198 119 87 tol 8
title The diffuse gathers the whole hemisphere
why Here N leans right, and the eye's ray, bounced off, goes right too, to the warm +X face, which F of 0.11 adds to the diffuse. A mirror that looks the opposite way sees the dark -X face instead.
hint Lesson 40, Step 5: which way does the eye's ray arrive at the surface, and what does reflect expect?

pixel 128 70 rgb 139 105 108 tol 8
title The top mirrors what R points at
why Near the top the bounced ray goes mostly towards -Z. The opposite way is mostly +Z, behind you, and in these surroundings +Z and -Z are the same grey: this check cannot tell the two apart.
hint This one passes, but only because two faces have the same colour.

pixel 176 146 rgb 161 93 69 tol 8
title The diffuse looks round N, the mirror along R
why Here the bounced ray goes right, to the warm face; the opposite way it reaches the dark -X face.
hint reflect(I, N) bounces a direction I that arrives at the surface.

requires GLSL.Reflect
title The mirror uses reflect
why The reflection is the environment along the direction the eye's ray bounces to.
hint This one passes: reflect is there; what it is given is the question.
