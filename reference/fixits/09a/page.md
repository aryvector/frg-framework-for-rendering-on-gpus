kind: debug
title: The light comes from the wrong side
whose: a colleague's shader

A colleague's Blinn-Phong shader for a red ball. The light is at (3, 4, 2): above the ball, to the right, and in front
of it, on the camera's side. In the picture it draws (FixIt saves it, and prints where) the ball is lit from the lower left instead, white highlight and all, and
its upper right, the side facing the light, is dark. The fixit's spec checks three points. Find out why, and fix the
shader.

@output

@hint1
Every term here depends on one direction. Which way does `toLight` point: from the surface towards the light, or from
the light towards the surface? Lesson 09, Step 7 says which it must be.

@hint2
A direction from here to there is "there minus here". `v_world - pc.u_light.xyz` is "here minus there": it points from
the light to the surface, exactly opposite to the direction to the light. Every `dot(n, toLight)` changes sign, so the
side facing the light gets the ambient only and the side facing away is lit, and the halfway vector, built from it,
puts the highlight on the wrong side too.

@answer
Subtract the other way round:

```
vec3 toLight = normalize(pc.u_light.xyz - v_world);   // from the point, towards the light
```

One line fixes all three checks, because the diffuse term and the highlight both read `toLight`. `toEye` was right
all along: `pc.u_camera.xyz - v_world` is "there minus here".
