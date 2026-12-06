# Lesson 08 — Built-ins you use daily
# The cube seen from 45 degrees (time 1.9635 turns shadertool's orbiting camera an eighth of a turn), so three faces
# show: face 0 (the front, +z), face 3 (the right, +x) and face 4 (the top, +y), both triangles of each.
lesson L08 Built-ins you use daily
render size 256 256 time 1.9635 geometry cube

pixel 67 177 rgb 255 0 0 tol 6
title The front face's first triangle is full red
why The front is the cube's face 0: triangles 0 and 1. Triangle 0, gl_PrimitiveID 0, takes the face's colour at full strength.
hint The face is gl_PrimitiveID / 2, an integer division: triangles 0 and 1 are face 0. Look the colour up in the palette by that number.

pixel 98 101 rgb 153 0 0 tol 6
title The front face's second triangle is darker red
why Triangle 1 is the same face, so the same red, at 0.6 of its strength: 0.6 of 255 is 153. Two triangles of one face told apart is what a triangle debug view is for.
hint gl_PrimitiveID % 2 is 0 for a face's first triangle and 1 for its second: turn that into 1.0 or 0.6 and multiply the colour by it. Not red at all here means the face number is wrong: it is gl_PrimitiveID / 2, not gl_PrimitiveID.

pixel 187 166 rgb 255 255 0 tol 6
title The right face's first triangle is full yellow
why The right is the cube's face 3: triangles 6 and 7, and the palette's fourth colour, yellow. Triangle 6 is its first.
hint If the right face is another colour, check the palette order: red, green, blue, yellow, cyan, magenta.

pixel 159 119 rgb 153 153 0 tol 6
title The right face's second triangle is darker yellow
why Triangle 7 is the right face's second triangle: yellow at 0.6, rgb(153, 153, 0).
hint The same rule as the front face's second triangle: gl_PrimitiveID % 2 decides the strength.

pixel 115 67 rgb 0 255 255 tol 6
title The top face's first triangle is full cyan
why The top is the cube's face 4: triangles 8 and 9, and the palette's fifth colour, cyan. Triangle 8 is its first.
hint If the top is a different colour, check the palette order and that the face number is gl_PrimitiveID / 2.

pixel 161 67 rgb 0 153 153 tol 6
title The top face's second triangle is darker cyan
why Triangle 9 is the top face's second triangle: cyan at 0.6, rgb(0, 153, 153).
hint The same rule as the front face's second triangle: gl_PrimitiveID % 2 decides the strength.
