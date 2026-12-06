# Lesson 115, App A: a chain of twelve links. The target is 512 x 512 (the default). The eye is at (0, 2.6, 4.6) and
# looks at the middle of the chain: the near side of the chain is at the bottom of the picture, link 3 (purple,
# upright) nearest the eye, link 9 (yellow-green, upright) farthest. The expected colours are the reference app's on
# the course's GPU.
lesson L115a BLAS and TLAS: a chain of twelve links
render size 512 512 compute
shader Shaders/chain.comp

requires OpRayQueryProceedKHR
title The shader walks each ray through the top level
why A ray query does nothing until it is walked: rayQueryProceedEXT is the walk, through the top level and, under each instance a ray reaches, the bottom level. It compiles to OpRayQueryProceedKHR. A query never walked commits no hit, and every pixel is sky (measured, Lesson 115, Step 6).
hint Start the query with rayQueryInitializeEXT, then call rayQueryProceedEXT until it returns false.

requires OpRayQueryGetIntersectionInstanceCustomIndexKHR
title A link's colour comes from its custom index
why The custom index is the number the app stored with each instance: here, which link it is. The instance id is only where the record sits in the top level's array. In this app the two are equal, so no pixel can tell them apart; this check reads the shader instead. App B stores its instances in another order, and there the picture shows it.
hint Ask the committed intersection for its instance's custom index.

pixel 181 345 rgb 67 10 126 tol 6
title Link 3, nearest the eye, stands upright in its own colour
why This pixel is on link 3, the purple link in the middle of the near side, where it passes through link 4's hole. Purple is custom index 3 of 12 on the colour wheel: with every custom index left at 0 it came out red. An odd link stands upright: laid flat like the even ones, link 3 is still under this pixel, with its top turned to the light, and half again as bright (both measured, Lesson 115, Step 6).
hint Each instance's custom index is its link's number, 0 to 11. Only the even links get the quarter turn about x.

pixel 286 331 rgb 148 2 150 tol 6
title Link 2 lies flat, and is lit as it lies
why This pixel is on link 2, magenta, where it passes through link 3's hole: the top of its tube, facing the light. An even link is laid flat by a quarter turn about x, made before its turn about y and its move. With the quarter turn made last, or the move made before the turn about y, link 2 is not under this pixel. And its normal is worked out in the link's own space, then taken to the world: left in the link's own space, where this link's top faces along its own z axis and not up, this pixel came out dark (all measured, Lesson 115, Step 6).
hint Read a product of matrices from the right: the quarter turn about x, then the turn about y, then the move. In the shader, the normal goes through the instance's object-to-world matrix.

pixel 413 257 rgb 201 16 110 tol 6
title An upright link is turned to follow the chain
why This pixel is on link 1, pink, upright on the right. Every link is turned about y by a quarter turn less its angle around the chain. That points an upright link's own z axis away from the chain's middle: the link then stands along the chain, through the holes of its two neighbours. Turned the other way, it stands at another angle to the chain and is not under this pixel (measured, Lesson 115, Step 6).
hint The turn about y is 90 degrees minus the link's angle, in radians.

pixel 209 184 rgb 35 62 17 tol 6
title The far side of the chain is there, and fainter
why This pixel is on link 9, on the far side: yellow-green, faded most of the way to the sky, because its depth between the near plane and the far plane is about 0.7. A top level built with a count of 1 holds only link 0, and this pixel is sky. A matrix copied row by row puts every link at the middle, and this pixel is sky too (both measured, Lesson 115, Step 6).
hint The top level's count is the number of instance records. glm keeps a matrix column by column, as AsInstanceDesc wants it.

pixel 402 379 rgb 180 1 181 tol 6
title The near side of the chain is at the bottom, and bright
why This pixel is on link 2, low in the picture, near the eye: the eye is above the chain, so its near side is at the bottom, and a ray that starts on the near plane has gone only 7 hundredths of the way to the far plane when it hits here, so the link has nearly its full colour. Upside down, this pixel is sky. With the ray started at clip depth -1, the link is the same and its colour fainter, since the hit is farther along the ray (both measured, Lesson 115, Step 6).
hint Common::Perspective flips y for Vulkan and keeps depth from 0 to 1. The ray starts at clip depth 0 and ends at 1, each point divided by its w.

pixel 172 275 rgb 9 11 22 tol 2
title Inside the chain, the sky
why This pixel is between the links, inside the chain: nothing is hit, and the pixel keeps the sky's colour, (0.035, 0.045, 0.085). With every link laid flat, or every link upright, a link lies here (measured, Lesson 115, Step 6).
hint Even links flat, odd links upright. A ray whose query commits no hit keeps the sky.
