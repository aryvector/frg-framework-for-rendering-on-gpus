kind: debug
title: The side wall smears
whose: a colleague's shader

A colleague's brick shader, `wall.frag`, is Lesson 34's march in 32 steps, with one change: "V goes into tangent
space with the same matrix the normal map uses: one matrix for the frame, both ways." On the front wall the bricks
stand out as they should; the side wall smears into streaks. The checks draw Lesson 34's cube with `height.png` and
expect, at six pixels on its two faces, what the 512-step march gives. Fix `wall.frag`.

@output
The three checks on the front face pass. The three on the side face fail: bricks' tops where the ray should find them
come out darker, and a brick is drawn where the mortar should show.

@hint1
Lesson 34, Step 4: `mat3(T, B, N) * tn` turns a direction out of tangent space. Which way does V need to go?

@hint2
`mat3(T, B, N)` has T, B and N as its columns: times a vector of tangent space it gives a direction in the world,
which is what Lesson 33 needed for the map's normal. V starts in the world, and the march needs how much of it lies
along T, along B and along N: the transpose, whose rows are T, B and N, three dot products. On the front face T, B and
N are +x, +y and +z, the matrix is the identity and its own transpose, so the colleague's shader is right there by
accident. On the side face T is -z, B +y and N +x: the dot products give (-V.z, V.y, V.x), the matrix (V.z, V.y, -V.x).
Its z, the part of V out of the surface, comes out negative, the clamp holds it at 0.05, and the shift is twenty times
Vt.xy where Vt.xy / Vt.z, about one and a half to three times, is right: some seven to fourteen times too long, and the wrong way
across: the streaks.

@answer
```
    vec3 Vt = vec3(dot(V, T), dot(V, B), dot(V, N));    // the same direction in tangent space
```

`transpose(mat3(T, B, N)) * V` is the same thing written as a matrix: T, B and N are of length 1 and square to one
another, so the transpose is the inverse, and turns back what the matrix turns. Deleting the matrix, `Vt = V`, is not
a cure: on the side face V in the world is not V in tangent space, and the sixth check fails.
