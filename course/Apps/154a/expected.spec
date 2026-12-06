# Lesson 154, App A: a courtyard in one frame. The target is 1024 x 640: the view, 512 x 512, on the left; four of the
# passes' images at half size on the right (the albedo, the sunlight, the bounce as traced, the bounce filtered); the
# strip of 128 rows under them (the frame before's times, and the image barriers of this frame). Three frames: the
# capture is frame 2, whose bars show frame 1's times. The expected colours are the reference app's on the course's
# GPU, at points the scene decides on any GPU: away from every edge, and the bounce's only where it is filtered or
# measured over a region. No check reads a time.
lesson L154a Capstone integration: a courtyard in one frame
render size 1024 640 compute
shader Shaders/bounce.comp
args --width 1024 --height 640 --frames 3

requires OpRayQueryInitializeKHR
title The bounce asks ray queries
why The light the courtyard bounces is found by rays: from every pixel's point, rays leave in cosine-weighted directions, and each is one ray query, which rayQueryInitializeEXT starts and which compiles to OpRayQueryInitializeKHR. A compute shader without one traces nothing.
hint rayQueryInitializeEXT(query, courtyard, gl_RayFlagsOpaqueEXT, 0xFF, origin, 0.0, direction, 100.0), then rayQueryProceedEXT until it returns false.

requires OpRayQueryGetIntersectionPrimitiveIndexKHR
title The bounce finds what it hit by the triangle's number
why The courtyard is one bottom level of every triangle, one instance of it: the instance's custom index is the same for every surface. What a bounce ray met is found by the triangle's number in the bottom level, rayQueryGetIntersectionPrimitiveIndexEXT, which picks that triangle's record: its normal and its surface.
hint triangle[rayQueryGetIntersectionPrimitiveIndexEXT(query, true)]: xyz the normal, w the surface's number.

pixel 598 140 rgb 107 143 230 tol 2
title The G-buffer: the blue box's albedo
why The albedo image at half size, top left of the right half: pixel (598, 140) is on the blue box's top, whose albedo is (0.15, 0.28, 0.80), shown with a gamma of 2.2: 107, 143, 230. The surface's number reaches the fragment shader flat from the vertex shader, and picks the albedo from the table.
hint The vertex shader passes uv.x, the surface's number, as a flat uint; the fragment shader writes kAlbedo[surface] into the first colour attachment.

pixel 938 125 rgb 0 0 0 tol 2
title The G-buffer keeps the nearer face: the tall box's front, turned from the sun
why The sunlight image, top right: pixel (938, 125) shows the tall box's front, the face at z = -0.3, which faces +z, away from the sun: 0. Its back face, at z = -1.5, faces the sun (0.27), and is drawn after it: without the depth test the back face is drawn over the front, and the pixel is 69.
hint The G-buffer pipeline: a depth attachment of D32_SFLOAT, cleared to 1, the test LESS and depth writes on.

pixel 896 158 rgb 0 0 0 tol 2
title The shadows: the tall box's shadow on the floor
why Pixel (896, 158) of the sunlight image is the floor at (0.02, 0, 0.17), where the tall box stands between the floor and the sun: the ray query towards the sun meets the box, and the sunlight is 0. Without the shadow ray it is the floor's cosine, 152.
hint SeesSun: one ray query from the point, along the way to the sun, opaque and ended at its first hit; the sun is seen when nothing is committed.

pixel 968 210 rgb 152 152 152 tol 2
title The shadows: the floor in the sun has the sun's cosine
why Pixel (968, 210) of the sunlight image is the floor at (3.0, 0, 1.4), open to the sun: its sunlight is the cosine between the floor's normal, up, and the way to the sun, 0.595, 152.
hint max(dot(normal, toSun), 0), with the normal the G-buffer wrote and the sun's direction from the scene block.

region 940 190 1000 240 spread 0 0.002
title The shadows: no speckles on the open floor
why Pixels (940, 190) to (999, 239) of the sunlight image are all open floor, every one 152. A shadow ray that starts on the floor itself can meet the floor's own triangle again, rounded to just below the start, and speckle the floor with false shadow: Lesson 129's OffsetRayOrigin moves the start off the surface by a number of float steps.
hint The ray starts at OffsetRayOrigin(point, normal), with tMin 0.

region 562 446 592 466 spread 0.02 1
title The bounce as traced is noisy
why The bounce image, bottom left: two rays a pixel, each a random direction, so neighbouring pixels of the open floor differ (0.032 measured here). Every pixel draws its own numbers, PixelRng of its own place and the frame: with the same numbers in every pixel, the floor here would be one even colour, every pixel's rays the same.
hint uint rng = PixelRng(x, y, view, frame); each CosineAround draws two numbers from it.

region 818 446 848 466 spread 0 0.006
title The filter takes the noise out
why The same floor in the filtered image, bottom right: four a-trous passes, the taps 1, 2, 4 and 8 pixels apart, leave it smooth (0.0020 measured). Taps 1 apart in every pass reach 2 pixels, not 30, and leave the noise.
hint The pass's gap is 1 << iteration: pass 0 takes taps 1 apart, pass 3 taps 8 apart.

region 818 446 848 466 mean 0.45 0.50
title The filter keeps the light
why A filter moves light between pixels, and must not add or lose any: the filtered floor here is 0.4736, the traced one 0.4656. The weights of the taps that count do not add up to 1 once some are skipped or weighed down, so the sum is divided by them.
hint sum += w * tap; weights += w; then sum / weights.

pixel 828 406 rgb 149 103 114 tol 8
title The bounce: the red wall's light on the floor beside it
why Pixel (828, 406) of the filtered image is the floor beside the red wall, in the blue box's shadow: the light it gets bounced off the red wall, lit by the sun, so it is red: 149, 103, 114. A bounce ray that meets a surface brings back that surface's albedo times the sunlight on it.
hint Incoming: the hit's record gives its surface; kAlbedo[surface] * kSun * the hit's cosine, when the sun is seen from the hit.

pixel 256 316 rgb 89 85 99 tol 6
title The view: the floor in the shadow is lit by the bounce
why Pixel (256, 316) of the view is the floor in the tall box's shadow: no sunlight, only the light the courtyard bounces, filtered, times the floor's albedo: 89, 85, 99, bluish from the sky. Without the bounce added it is black.
hint light = kSun * the sunlight image + the filtered bounce; the colour is the albedo times the light, then Show().

region 100 380 160 420 mean 0.64 0.69
title The view: the floor in the sun
why Pixels (100, 380) to (159, 419) are the open floor in the sun: the albedo times the sun's light times its cosine, plus the bounce: 0.6634 measured.
hint Show(albedo * (kSun * sunlight + filtered)): x / (1 + x), then a gamma of 2.2.

pixel 18 531 rgb 242 140 38 tol 4
title The G-buffer pass was timed
why The first bar is the G-buffer's time in the frame before: orange when both of its timestamps came back and ValidateTimings found it a time inside the frame's; red when not. With its End recorded before its Begin, the region is not a time, and the bar is red.
hint Region 0: Begin before vkCmdBeginRendering, End after vkCmdEndRendering; the timer read at the start of the next frame, before Reset.

pixel 18 597 rgb 76 166 242 tol 4
title The filter's passes were timed
why The fourth bar is the filter's four passes together, region 3: blue when it is a time. A region never ended has no second timestamp, and is no time: the bar is red.
hint Begin(3) before the first filter pass, End(3) after the last.

pixel 776 560 rgb 217 230 242 tol 4
title The graph recorded 20 image barriers
why The ticks under the right half, one for each image barrier the graph recorded this frame: 20, each needed. The 20th tick, at x = 772 to 779, is lit.
hint Before each pass, for each image it uses: from UNDEFINED at its first use in the frame, else BarrierFor(the last use, this use), recorded when it is not empty.

pixel 788 560 rgb 51 51 56 tol 4
title The graph records no barrier that is not needed
why The 21st tick, at x = 784 to 791, is dark: no more than 20. A read after a read in the same layout needs no barrier, and BarrierFor says so by returning nothing (Lesson 66): a graph that recorded one anyway would never be told by the validation layer.
hint Skip the use when BarrierFor returns nullopt, and remember the use all the same.

region 1004 404 1012 412 mean 0.42 0.45
title The filter keeps the wall's light off the floor at its foot
why Pixels (1004, 404) to (1011, 411) of the filtered image are the floor at the foot of the white wall, right of the tall box (0.4363 measured). The wall faces +z and the floor up: Lesson 151's normal weight, the two normals' dot product to the power 128, keeps the wall's taps out of the floor's sum. Without it the floor here takes the wall's light: 0.4611.
hint NormalWeight(nP, nQ): pow(max(dot(nP, nQ), 0.0), 128.0), one factor of every tap's weight.

region 276 236 288 248 mean 0.34 0.39
title The white wall beside the tall box keeps its own light
why Pixels (276, 236) to (287, 247) of the view are the white wall in the shadow, just left of the tall box's front (0.3678 measured). The box's front faces +z as the wall does, so the normal weight cannot tell them apart; their depths differ by more than 2 m, and Lesson 151's depth weight, with the depth's slope from pixel to pixel, keeps the box's taps out. Without it the box's light comes through: 0.4144.
hint DepthWeight(zP, zQ, gradient, distance): exp(-|zP - zQ| / max(|gradient| x distance, 1e-4)), the gradient the larger of two changes of depth, across and down, each the smaller of the changes to its two sides.

region 240 228 252 240 mean 0.27 0.33
title The white wall in the shadow is lit only by what the sun reaches
why Pixels (240, 228) to (251, 239) of the view are the white wall in the shadow, near the red wall (0.2976 measured). Much of its bounce rays meet the floor between the wall and the boxes, itself in the shadow: they bring back nothing. A bounce ray's hit is lit by the sun only when a second ray, from the hit towards the sun, meets nothing; counted without it, the shadowed floor shines, and so does the wall: 0.5216.
hint In Incoming: the hit's cosine, then SeesSun(hit, the hit's normal); no light when either says no.

region 256 220 272 236 spread 0 0.04
title The view is lit by the filtered bounce
why Pixels (256, 220) to (271, 235) of the view are the white wall in the shadow, lit by the bounce alone: lit by the filtered bounce it is smooth (0.0144 measured); by the bounce as traced, two rays a pixel, it is speckled: 0.1956.
hint The compose adds the filtered result, the image of set 1's binding 0, not the bounce image of set 0's binding 7.
