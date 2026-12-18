kind: debug
title: The shadow's stripes do not line up
whose: a colleague's shadow test

A colleague's `Shadow.hpp` is a CPU copy of Lesson 125's shadow test, for a test that predicts which shadow rays the
shaft blocks. The rasteriser cuts the shaft where `fract(objectPos.x * 10) < 0.5`; the shadow must be cut by the same
rule, at the same points. The arrow is drawn, and placed in the top level, scaled by 2 and moved 0.3 along x, and the
shadow's stripes come out where the arrow's are not. `main.cpp` walks across the shaft in object space, takes each point
to world space by the arrow's model matrix, asks `BlocksLight` about it, and passes when every answer is the
rasteriser's. It needs no engine. Fix `Shadow.hpp`; leave `main.cpp` as it is.

@output
Half the points disagree: solid stripes the test calls lit, and cut ones it calls blocked.

@hint1
Lesson 125, Step 2: in which space does the backdrop's shader, `shader.frag`, work out where the ray crossed the shaft?

@hint2
The rule is the rasteriser's, and `arrow.frag` applies it to `objectPos`, before the model matrix. The colleague applies
it to the world x, which the model matrix has scaled by 2 and moved by 0.3: the same rule, in another space, so other
stripes.

@answer
```
    const float objectX = (worldX - model.moveX) / model.scale;   // back into the space the rasteriser cuts in
    return Fract(objectX * 10.f) >= 0.5f;
```

Taken back into object space, every point gets the rasteriser's answer. The shader needs no such step: the ray query
hands it the ray in object space, `rayQueryGetIntersectionObjectRayOriginEXT` and its direction.
