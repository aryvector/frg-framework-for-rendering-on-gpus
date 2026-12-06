kind: debug
title: The top of the box never lights up
whose: a colleague's shader

A debug view of `shadertool`'s cube: everything grey, except the top face, which should be orange so that it can be
found at a glance. Drawn at time 1.9635, when the front, the right and the top all show, the picture has no orange
anywhere. The fixit's spec checks two points on the top face and one on the front. Find out why, and fix the shader.

@output

@hint1
What does `gl_PrimitiveID` count: faces, or something smaller? Lesson 08, Step 3 says how the cube is drawn.

@hint2
`gl_PrimitiveID` numbers triangles, and the cube is drawn face by face, two triangles to a face: triangles 0 and 1 are
face 0, 2 and 3 face 1, and so on. Triangle 4 is the first triangle of face 2, the left face (-x), which does not show
at this time, so nothing on the screen is orange. The top, face 4, is triangles 8 and 9.

@answer
Turn the triangle's number into its face's number before comparing, as Lesson 08, Step 7 does:

```
bool top = gl_PrimitiveID / 2 == kTopFace;   // two triangles to a face
```

`/` on two `int`s drops the remainder, so triangles 8 and 9 both give 4. Writing `gl_PrimitiveID == 8` instead passes
the first check and fails the second: half the square orange, cut along its diagonal, because a face is two triangles
and that picks one of them.
