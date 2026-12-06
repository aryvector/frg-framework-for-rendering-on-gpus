# Lesson 75, App B: particle soup. 512 x 512, 150 frames: the capture is frame 149, showing the positions at time 150.
# Particle i = 64 s + j is particle j of strand s, the head j = 0. At time 150: strand 16's head at (207.66, 90.80),
# moving 4.59 pixels a frame; strand 45's at (331.85, 377.58); particle 148 (strand 2, j 20) at (144.31, 396.72);
# particle 104 (strand 1, j 40) at (213.41, 435.37). The expected colours are the reference app's on the course's GPU,
# and a model of the app (renders/modelb.py) gives the same picture.
lesson L75b Buffer device address: particle soup
render size 512 512 compute
shader Shaders/soup.comp
args --frames 150

requires OpConvertUToPtr
title The positions' addresses are numbers, made references
why The compute shader is pushed two addresses, the positions it reads and the positions it writes, as uint64_t numbers; a cast to the Positions reference type makes each a reference to follow. Each cast compiles to OpConvertUToPtr.
hint Positions read = Positions(move.read); the same for written.

pixel 256 256 rgb 16 36 42 tol 1
title The bowl is cleared
why The rendering clears the target to 10242A before the points are drawn; the middle of the bowl has no particle in it.
hint loadOp CLEAR, with Colour::FromHex(0x10242A) as the clear colour.

pixel 207 90 rgb 255 93 115 tol 2
title A head is where its path is at time 150
why Strand 16's head is at (207.66, 90.80) at time 150, in the strand's colour FF5D73, and heads are drawn last, so nothing covers it. Its place is worked out by the compute shader and written through the written positions' address; the vertex shader reads it through the address it is pushed.
hint Frame f writes the positions of time f + 1: a head at Head(s, time), every other particle mixed towards the one ahead.

pixel 328 377 rgb 123 140 255 tol 2
title A head is 9 pixels across
why Pixel (328, 377) is 3.4 pixels ahead of strand 45's head at (331.85, 377.58): inside a point of size 9, outside one of size 4. The vertex shader writes gl_PointSize 9 for a head, 4 for any other particle; the device needs the largePoints feature for a size other than 1.
hint gl_PointSize = 9.0 when j is 0, 4.0 otherwise.

pixel 203 86 rgb 16 36 42 tol 1
title A head is round: the corners of its square are left out
why A point is drawn as a square; (203, 86) is inside the square of strand 16's head but 6 pixels from its middle, where gl_PointCoord is more than 0.5 from (0.5, 0.5), so the fragment shader discards it and the bowl shows.
hint In the fragment shader: discard when length(gl_PointCoord - 0.5) > 0.5.

pixel 144 396 rgb 190 189 86 tol 2
title Each particle's colour comes through the colours' address
why Particle 148, j = 20 of strand 2, is at (144.31, 396.72); its colour, F9F871 dimmed by 1 - 0.75 x 20 / 63, is the vec4 the CPU wrote at index 148 of the colours, which start 65536 bytes into the buffer. The vertex shader reads it through the colours' address: the buffer's address plus 65536.
hint Two addresses into one buffer: the positions' at the start of their array, the colours' at its own offset. Push both, and read colours.c[i] for the particle i the vertex draws.

pixel 213 435 rgb 134 94 37 tol 2
title Each particle follows the one ahead as it was the frame before
why Particle 104, j = 40 of strand 1, is at (213.41, 435.37) only if every frame read the positions the frame before wrote and wrote the other array: each particle moves half way towards where the particle ahead of it was. Read and written in one array, a particle may see the one ahead already moved this frame.
hint Frame f reads positions SlotFor(f) of the ring and writes positions SlotFor(f + 1).

pixel 210 92 rgb 255 93 115 tol 2
title The points drawn are the positions this frame wrote
why Pixel (210, 92) is 3.3 pixels ahead of strand 16's head at time 150, in its direction of travel; at time 149 the head was 4.6 pixels further back, and the pixel was outside it. Drawn from the positions the frame read, the picture is a frame late.
hint Push the draw the written positions' address, the one the compute shader wrote, after a barrier from the compute shader's writes to the vertex shader's reads.
