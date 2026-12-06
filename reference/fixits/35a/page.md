kind: debug
title: Shinier makes the whole ball brighter
whose: a colleague's shader

A colleague's ball shader, `ball.frag`, is Lesson 35's model with one change: "The normalisation keeps the material's
energy right, so it goes on the whole material." Since then, making the ball shinier makes all of it brighter, not
only its highlight: at a shininess of 32 the factor is 1.59, and the dull side of the ball is 1.59 times as bright as
before. The checks draw Lesson 35's sphere and expect, at three pixels, what the lesson's model gives. Fix `ball.frag`.

@output
All three checks fail. The pixel of diffuse light alone is too bright; the two highlight pixels fail only because the
diffuse light under them is too bright too: the highlight itself is as the lesson's.

@hint1
Lesson 35, Step 2: Lambert's BRDF, kAlbedo / kPi, sends back exactly the albedo already. What would multiplying it by
1.59 make it send back?

@hint2
(s + 8) / (8 pi) is there because the Blinn-Phong lobe, as it is, sends back less light the larger s is (Lesson 35,
Step 3): it makes the lobe send back about 1. The diffuse part has no s, and sends back the albedo whatever the
shininess; times 1.59 it sends back 1.59 times the albedo, 0.8 of the red that arrives where it should be 0.5. The
factor belongs to the lobe, the one part it was worked out for.

@answer
```
    vec3 f = kAlbedo / kPi + vec3(kSpecular * norm * lobe);   // the specular part of the BRDF beside the diffuse
```

The factor on the lobe only. Lesson 35, Step 8 measured the colleague's version as "on all": 35 too bright at the
pixel of diffuse light alone.
