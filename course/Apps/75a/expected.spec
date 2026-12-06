# Lesson 75, App A: an orrery. 512 x 512, 60 frames: the capture is frame 59 (time 59). The chain, first to last, with
# the slot of the pool each body sits in: the sun (slot 5), the planet (2), its moon (7), the moon's moon (0), the last
# (3). At time 59 their centres are (256, 256), (330.77, 386.04), (372.28, 345.54), (387.27, 326.79), (377.15, 331.10);
# at time 0 the planet was at (394.2, 314.4). The expected colours are the bodies' own, and the reference app's on the
# course's GPU.
lesson L75a Buffer device address: an orrery
render size 512 512
shader Shaders/orrery.frag
args --frames 60

requires OpConvertUToPtr
title The fragment shader makes the body's address a reference again
why The vertex shader hands the fragment shader the body's node as a number, two 32-bit halves; the fragment shader joins them into a uint64_t and casts it to the Node reference type, then reads the colour through it. That cast from a number to a reference compiles to OpConvertUToPtr. A colour handed down from the vertex shader needs no address at all, and is not what this step teaches.
hint Node(packUint2x32(body)), then its colour member, unpacked with unpackUnorm4x8.

pixel 20 20 rgb 10 14 31 tol 1
title The sky is cleared
why The rendering clears the target to 0A0E1F before anything is drawn. The target is UNORM, so the clear's numbers are stored as they are.
hint loadOp CLEAR, with Colour::FromHex(0x0A0E1F) as the clear colour.

pixel 256 256 rgb 255 201 74 tol 1
title The first body, at the pushed address, is the sun in the middle
why The vertex shader's walk starts at the address in the push constants: the head of the chain, the node in slot 5, 160 bytes into the pool. Its orbit is 0, so the sun sits at the middle of the target, in FFC94A.
hint The head is the pool's address plus 5 x 32 bytes; push it, at offset 0 of the push constants, before each draw.

pixel 330 386 rgb 79 163 255 tol 1
title The planet is found by following the sun's next address, at time 59
why The planet's node is the one the sun's next holds: slot 2, not the slot after the sun's. At time 59 it is 150 pixels from the sun at angle 0.4 + 0.011 x 59 radians: centre (330.77, 386.04), in 4FA3FF. With the time not pushed, the planet is still where it was at time 0, (394.2, 314.4).
hint Follow node.next, never the address plus 32: the chain's order is not the pool's. The time pushed is the frame's index.

pixel 372 345 rgb 229 233 240 tol 1
title The moon orbits the planet
why Body 2 is reached by following two addresses from the head, and its centre is the planet's plus 58 pixels at angle 2.0 - 0.047 x 59: (372.28, 345.54), in E5E9F0. Each body's place adds to the place of the body before it, so a body found out of order is drawn in the wrong place.
hint In the walk, add each node's orbit offset to the running centre, and stop at the instance's body.

pixel 387 326 rgb 255 107 107 tol 1
title The moon's moon orbits the moon
why Body 3, three addresses from the head (slot 0), is the moon's centre plus 24 pixels at angle 4.0 + 0.13 x 59: (387.27, 326.79), in FF6B6B.
hint Instance k walks k addresses from the head; the five bodies are one draw of five instances.

pixel 377 331 rgb 163 230 53 tol 1
title The last body ends the chain
why Body 4 (slot 3) is the moon's moon's centre plus 11 pixels at angle 1.0 - 0.29 x 59: (377.15, 331.10), in A3E635. Its next is 0, and the walk stops there.
hint The last node's next is 0; stop the walk at a next of 0, and after 8 nodes at most.

region 380 130 480 190 mean 0.10 0.13
title The trails show where the bodies were
why Each orbiting body leaves a trail: a line strip of 720 points, point j where the body was j frames ago, its colour fading into the sky. The loops of the moons' trails cross this box (mean 0.113 on the reference); without the trails it is the sky alone, 0.072.
hint One draw of 720 vertices and 4 instances, from instance 1: the trail vertex shader walks to body gl_InstanceIndex at the time minus gl_VertexIndex.

pixel 222 250 rgb 132 108 53 tol 12
title Edges are smoothed: four samples a pixel, resolved
why The sun's rim crosses pixel (222, 250) through its middle: two of its four samples are inside the sun and two are the sky, and the resolve averages them, (132, 108, 53). Drawn with one sample a pixel, the pixel is all sun or all sky.
hint Draw into an image of 4 samples (ChooseSampleCount, SetSamples, the pipelines' SetSampleCount) and resolve it into the target with MakeResolvingColorAttachment.
