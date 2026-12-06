kind: debug
title: The mirrored badge is lit from the wrong side
whose: a colleague's shader

A colleague's badge shader, `decal.frag`, lights a dome from `decal.png` twice on one plate: the left half of the
plate reads the map as it is, and the right half reads it with u running the other way, so the right badge is the
mirror image of the left. Its frame comes from derivatives, as Lesson 33's does, but without the division by `det`:
"dP/du is normalized straight after and only the sign of dP/dv is used, so dividing them by det first would change
nothing but the cost: the division is left out." The checks draw Lesson 33's plane with `decal.png` and expect, at six pixels on the two
badges, what the frame with the division gives. Fix `decal.frag`; keep the mirroring.

@output
The left badge is right. The right one, the mirror image, is lit from the wrong side: its side facing the light is dark
and its side facing away is bright, and its far and near sides are swapped as well.

@hint1
Lesson 33, Step 7: what is the sign of `det` where u runs the other way, and what does normalizing do to a sign?

@hint2
On the right half u' shrinks to the right of the screen, so `det` is negative there, and positive on the left half.
Divided by it, dP/du points to -x on the right half, the way u' grows; left out, dP/du keeps pointing to +x, and dP/dv
turns round too, so the handedness turns B round as well. Normalizing takes away the size of `det`, never its sign.
Both of the map's directions along the surface then point against their meaning on the right badge: left and right
swap, and so do far and near. On the left half `det` is positive, and leaving it out changes nothing there.

@answer
```
    float det = duvdx.x * duvdy.y - duvdx.y * duvdy.x; // negative on the right half, the mirror image
    vec3 dpdu = (dpdx * duvdy.y - dpdy * duvdx.y) / det;   // the world's change per unit of u
    vec3 dpdv = (dpdy * duvdx.x - dpdx * duvdy.x) / det;   // and per unit of v
```

The division solves the two equations of Lesson 33, Step 5 exactly, sign included, on both halves at once. A sign
flipped by hand (dP/du and dP/dv negated, or the map's x and y) mends the right badge and breaks the left one, where
`det` is positive: the checks on the left badge are there for that. A flip made only on the right half, under the
shader's own `v_uv.x > 0.5`, passes these checks: it writes `det`'s sign in by hand for this plate's layout, and on a
surface laid out another way it is wrong again. On Lesson 33's sphere u already runs the other way, so with this
shader's mirroring `det` is negative on the left half and positive on the mirrored right half, the opposite of this
plate: the flip is wrong on both halves.
The division follows whatever layout it is given. Taking the mirroring out leaves no dome on the right half at all.
