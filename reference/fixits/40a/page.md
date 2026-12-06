kind: debug
title: The mirror looks the wrong way
whose: a colleague's shader

A colleague's shader, `sphere.frag`, is Lesson 40's model with one change: "The mirror direction is the view
reflected about the normal: reflect(V, N)." Since then the sphere's rim shows a dark wall where the lesson's shows the
warm one. The checks draw Lesson 40's sphere in Lesson 40's surroundings and expect, at three pixels, what the lesson's
model gives. Fix `sphere.frag`.

@output
Two checks fail, both darker: (154, 89, 75) where (198, 119, 87) is expected, 44 darker in red, and 23 darker in red
at (176, 146). The check at the top passes, and so does the `reflect` check. The checks' titles are Lesson 40's: here it is the
mirror, not the diffuse, that moves the first one.

@hint1
Lesson 40, Step 5: which way does the eye's ray arrive at the surface, and what does `reflect` expect as its first
argument?

@hint2
`reflect(I, N)` is I − 2 dot(N, I) N: it bounces a direction I that arrives at the surface. V points from the surface
to the eye, so the eye's ray arrives as −V. Given V, `reflect` returns exactly −R, the opposite of the mirror direction:
at the first pixel R points right, at the warm +X face, and −R left, at the dark −X face. The top passes by luck: there
R points mostly at −Z and −R mostly at +Z, and in these surroundings those two faces are the same grey.

@answer
```
    vec3 R = reflect(-V, N);                                    // where the eye's ray goes after the mirror
```

The eye's ray, −V, bounced. A check that passes because two faces share a colour is a weak check: Lesson 40, Step 7
chose its pixels against the wrong models it measured, and this one was not among them.
