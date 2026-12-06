# Lesson 95, App A: a table of marbles as a visibility buffer. The target is 512 x 512 (the default). The scene is
# 14 objects: the table, object 0, whose two triangles are triangles 0 and 1 of the buffers, and thirteen marbles,
# objects 1 to 13, each the sphere's triangles 2 to 211 in 7 meshlets. The expected colours are the reference app's on
# the course's GPU.
lesson L95a The visibility buffer: a table of marbles
render size 512 512
shader Shaders/resolve.frag

requires OpImageFetch
title The second pass reads the ids with texelFetch
why An id is a whole number in an R32_UINT target, read at the pixel's own texel. texelFetch takes the texel's integer address, and compiles to OpImageFetch. A second pass that reads no id is not rebuilding from a visibility buffer.
hint texelFetch of the usampler2D, at the pixel's own integer coordinates, level 0.

forbids OpImageSampleImplicitLod
title Nothing is sampled at a level the GPU works out
why texture() compiles to an implicit-level sample. For an id it takes a coordinate from 0 to 1 that the sampler turns back into a texel, which is the right one only while the target and the screen are the same size (Lesson 94, Step 2). For a material it works the level out from how fast the coordinate changes between neighbouring pixels, and in a full-screen pass a neighbour can be another triangle of another object (Lesson 96 rebuilds that rate from the triangle).
hint texelFetch for every id; textureLod, level 0, for the material.

pixel 256 40 rgb 14 17 28 tol 2
title Where no object is, the night
why No triangle covers this pixel: the first pass leaves the 0 it was cleared to, and the second pass draws the night, rgb(14, 17, 28), and reads nothing else for it. If the pixel is black, the second pass did not run here: its triangle is culled, or does not cover the screen.
hint Read the id first; 0 is the night. The full-screen triangle needs a pipeline with no culling.

pixel 25 354 rgb 101 67 40 tol 3
title The first triangle of the first object is drawn
why This pixel is on the table's first triangle: object 0, triangle 0, the number 0. The first pass writes the number plus 1, so that 0 can mean nothing is here; written without the 1, this triangle writes 0 and the second pass draws the night over it. It is the wood, rgb(101, 67, 40).
hint Which pass adds the 1, and which takes it off?

pixel 148 449 rgb 101 67 40 tol 3
title The weights are corrected for perspective
why The table is two triangles that run from under the camera to the far edge. A pixel's weights among a triangle's corners on the screen are right for the screen, not for the table: each is divided by its corner's w, and the three made to add up to 1 again. This pixel is on a dark board, rgb(101, 67, 40); with the weights as the screen gives them, the boards stretch towards the camera and it lands on a light one.
hint Divide the screen's weights by each corner's clip-space w, then all three by their sum.

pixel 347 329 rgb 133 94 58 tol 3
title The 1 is taken off: the table's second triangle
why This pixel is on the table's second triangle, triangle 1: rgb(133, 94, 58). The second pass takes the 1 off the id before it splits it. With the 1 left on, it rebuilds triangle 2 here, the sphere's first, with the table's matrix: the weights fall far outside that triangle, and the colour is whatever they point at.
hint The object and the triangle come out of the id less 1.

pixel 34 463 rgb 101 67 40 tol 3
title The table wears the wood, many times over
why A dark board near the camera: rgb(101, 67, 40). The table's material is the wood, at the place the allocator gave it, and its texture coordinate is multiplied by the object's uvScale, 5.5, so the texture's two boards repeat across the table. With the material's number, 0, used as its place, the table shows the missing material, magenta and black; without uvScale it is two boards by two.
hint An object's material is the place its texture was given. The coordinate sampled is the pixel's uv times the object's uvScale.

pixel 144 205 rgb 243 208 55 tol 4
title A marble wears its own material
why This pixel is on a marble of material 3, the sun: rgb(243, 208, 55). The object comes out of the id's upper 24 bits, and it carries the place of its material in the table of textures. The place is what the allocator gave: the missing material took place 0, so material 3 is at place 4. An object given its material's number shows the texture before its own.
hint Each object's material is the place kept when its texture was added. The object is the id less 1, shifted right by 8.

pixel 441 300 rgb 224 220 210 tol 4
title A marble's pixel is rebuilt from its own triangle
why This pixel is on a white stripe of the large marble at the right: rgb(224, 220, 210). The id's lower 8 bits are the triangle's number in the scene's buffers, which the mesh shader wrote: the meshlet's first triangle plus the triangle's place in the meshlet. With the place in the meshlet alone, or with the 1 left on the id, the corners fetched are another triangle's, the pixel's weights fall outside it, and on a curved marble the texture coordinate they give is somewhere else.
hint The mesh shader writes gl_PrimitiveID for every triangle: the object shifted left by 8, joined with the triangle's number in the buffers. The second pass takes the 1 off first.

pixel 409 293 rgb 222 30 40 tol 4
title The nearer marble hides the farther
why Here a small marble stands behind the large one, and it is drawn after it. This pixel is the large marble's red stripe, rgb(222, 30, 40): the first pass tests depth, and a triangle drawn later does not cover a nearer one. Without the test the small marble shows through.
hint A depth target, cleared to 1.0; depth test LESS, depth written.

pixel 276 113 rgb 10 20 14 tol 4
title The last meshlet is launched
why This pixel is on the last marble, at the back, near the pole it turns to the camera: rgb(10, 20, 14). Those triangles are the sphere's last 18, the marble's seventh meshlet and the scene's 92nd. A launch one workgroup short leaves a hole here, and the table shows through it.
hint One mesh workgroup for each meshlet: the launch is the number of meshlets.

pixel 266 203 rgb 133 94 58 tol 3
title A meshlet writes only its own triangles
why A light board in the middle of the table: rgb(133, 94, 58). The table is one meshlet of 2 triangles. A mesh shader that writes 32 triangles for every meshlet draws 30 more here, the top of the sphere with the table's matrix, lying at the table's centre.
hint SetMeshOutputsEXT is told the meshlet's own count of triangles, and three times that for the vertices; the loop runs to that count.

pixel 61 174 rgb 45 6 8 tol 4
title An object is outlined on every side
why This pixel is just inside the left edge of a marble: its red, darkened to a quarter, rgb(45, 6, 8). A pixel is on the outline when the object 2 pixels to its right, to its left, below or above is not its own. Looking only to the right leaves it bright. If it is dark and not red, the pixel took its neighbour's texture: the index into the table of textures must be qualified nonuniformEXT.
hint Four places, two pixels away each way, each clamped into the target; objects are compared, not whole ids.

pixel 510 303 rgb 101 67 40 tol 3
title No outline runs along the picture's edge
why This pixel is on the table, one pixel from the right edge of the picture: rgb(101, 67, 40). Two pixels further right there is no texel, and what a read of it returns is not defined. Each place the outline looks at is clamped into the target first; without that, on the course's GPU, the read gives 0, "nothing here", and a dark line runs down the frame.
hint clamp() each place between (0, 0) and the size less 1 before texelFetch.
