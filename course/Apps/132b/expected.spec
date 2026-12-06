# Lesson 132, App B: a salt flat at sundown. The picture is 512 x 256 (the args line). A wet salt flat at a height of
# 3,000, tilted 2 degrees away from the camera, five cairns of two stones on it, the sun low ahead and to the left. A
# ray tracing pipeline with two ray types; every ray that leaves a surface starts from Lesson 129's offset origin. The
# expected colours are the reference app's on the course's GPU, stored as they are (the target is UNORM).
lesson L132b Where the seams show: a salt flat at sundown
render size 512 256
shader Shaders/floor.rchit
methods rchit
args --width 512 --height 256

requires OpTraceRayKHR
title The flat sends rays of its own
why The flat's colour needs two more rays: a shadow ray towards the sun and a reflection ray along the mirror direction. Without traceRayEXT in its closest hit shader, the flat is lit everywhere and reflects nothing.
hint In floor.rchit: a shadow ray (ray type 1) towards the sun, and a reflection ray (ray type 0) along reflect(-v, n).

requires OpBitcast
title Those rays start by float steps
why At a height of 3,000 a float's steps are 0.00024 apart, so a hit point is off the flat by up to half of one. Lesson 129's OffsetRayOrigin moves the start by steps of the float itself, on its bit pattern (compiled to OpBitcast), and a ray from there with tmin 0 clears the flat at any angle.
hint With --ray_start offset (the default): the start OffsetRayOrigin(p, n), tmin 0.

region 340 104 500 118 spread 0 0.06
title The far flat mirrors the sky evenly: no seams
why Out here the reflection rays leave the flat at a grazing angle. A ray that starts a hair below the flat with a fixed tmin of 0.001 travels on under it until it crosses it again, past its tmin, and brings back the flat instead of the sky: dark seams across the far flat, row after row.
hint The reflection ray starts from OffsetRayOrigin of the hit point along the flat's normal, with tmin 0.

region 200 150 280 175 spread 0 0.025
title The flat in the sun is evenly lit: no seams
why The shadow rays leave the flat towards a sun 10 degrees above it: grazing too. From the hit point with a fixed tmin, some of them meet the flat again and leave bands of shadow across it.
hint The shadow ray starts from OffsetRayOrigin too, with tmin 0.

region 200 150 280 175 mean 0.30 0.42
title The flat is lit at all
why OffsetRayOrigin moves the start along the normal it is given. Given the normal turned inwards, every ray starts under the flat and meets it at once: no sun reaches it and the reflections bring back the flat.
hint The flat's normal: its square's up, (0, 1, 0), taken through the instance's turn, pointing to the side the camera sees.

region 150 230 250 256 mean 0.15 0.22
title Near the camera the flat is mostly its own colour
why Fresnel: looked at steeply, the flat reflects 4 per cent (Lesson 38's F0, 0.04), so near the camera the flat is mostly its own lit colour. A mirror share of 1 everywhere, a power of 1 in place of 5, or the two colours mixed the other way round, make it a bright mirror here.
hint Schlick: 0.04 + 0.96 (1 - cos)^5, with cos the dot product of the normal and the direction back to the eye; then mix(diffuse, mirror, fresnel).

region 340 104 500 118 mean 0.45 0.66
title Far away the flat is mostly a mirror of the sky
why Fresnel again: at a grazing angle nearly all the light is reflected, so the far flat shows the evening sky. A constant 0.04, or the two colours mixed the other way round, leave it the dull colour of salt.
hint The same Schlick formula: its (1 - cos)^5 goes to 1 as the angle grazes.

pixel 60 200 rgb 119 98 87 tol 8
title The sun's glow lies in the flat where its tilt puts it
why The flat is tilted 2 degrees, so its normal is its square's up turned by the instance, not the world's up. With (0, 1, 0), every reflection and every shadow ray leaves at the wrong angle: the glow of the sun in the flat moves, and the flat darkens.
hint In floor.rchit: n = normalize(mat3(gl_ObjectToWorldEXT) * vec3(0.0, 1.0, 0.0)).

pixel 145 100 rgb 45 10 8 tol 6
title The nearest cairn's cap is painted
why The cap is geometry 1 of the cairn's bottom level, so its colour ray uses the record at the instance's offset + 1 x sbtRecordStride + 0. With a stride of 1 that is the stone's shadow record, which brings back black; with the materials written for one ray type, records 1 and 2, the cap reads no colour.
hint Every traceRayEXT passes sbtRecordStride 2 (the ray types); the materials go to RecordFor(plan, 1, 0, 0) and RecordFor(plan, 1, 1, 0).

pixel 145 135 rgb 26 26 31 tol 6
title The nearest cairn's stone is stone
why A cairn's records start at the instance's offset the plan gave it, 2. An instance left at offset 0 reads the flat's records: the stone shaded as the flat is, and the cap as the stone.
hint Each instance's sbtOffset is plan.instanceOffsets[i].

pixel 308 100 rgb 45 10 8 tol 6
title A farther cairn's cap is painted too
why The five cairns share one block of records: the same mesh, the same materials. The materials are written once, into instance 1's block; a cairn given a block of its own reads records that hold no material, and comes out black.
hint Every cairn's InstanceHitRequest: 2 geometries and the same share key.

pixel 225 225 rgb 50 47 53 tol 6
title The nearest cairn's shadow lies on the flat
why A shadow ray must run the shadow records, ray type 1, which bring back black on a hit. Traced with sbtRecordOffset 0, it runs the colour records instead and brings back a colour: the shadow comes out too light.
hint The shadow ray's traceRayEXT: sbtRecordOffset 1, sbtRecordStride 2, miss index 1.
