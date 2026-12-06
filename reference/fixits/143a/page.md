kind: debug
title: The light leaves the glass backwards
whose: a colleague's refraction

A colleague's `Refract.hpp` bends a direction through a surface by Snell's law, as Lesson 143's glass does, given the
surface's outward normal, the way their intersection code returns it. `main.cpp` sends four rays through the top face of
a block of glass, index 1.5, outward normal +y: two going in from the air above, two coming out from the glass below, one
of them past the critical angle. It needs no engine. Fix `Refract.hpp`; leave `main.cpp` as it is.

@output
Both rays going in are right, and the ray past the critical angle reflects totally, as it should. The ray coming out at
20 degrees has the right angle, 30.9, but turns back into the glass.

@hint1
Lesson 143, Step 12: at the ball, `glass.comp` turns the outward normal round when the ray is inside the glass,
`n = inside ? -outward : outward`, before it uses it. Which way does the outward normal point for a ray that is inside
the glass?

@hint2
For a ray coming out, the outward normal points the way the ray goes, so `cosi = -Dot(d, n)` is negative, -0.940 at 20
degrees. Squared in `sint2`, its sign does not matter, which is why the critical angle came out right. In the direction it
does: `d x 1.5 + n x (1.5 cosi - cost)` has the y of `d x 1.5` cancelled and `-cost` left, going down. Turn the normal
round when the ray comes from inside, so it is on the ray's side, as `glass.comp`'s `n` is.

@answer
```
    // The normal on d's side: coming from inside, the outward normal points the way d goes, and is turned round.
    const Vec facing = Dot(d, n) > 0.0 ? n * -1.0 : n;
    const double cosi = -Dot(d, facing);
    const double sint2 = eta * eta * (1.0 - cosi * cosi);
    if (sint2 >= 1.0) return false;
    const double cost = std::sqrt(1.0 - sint2);
    out = d * eta + facing * (eta * cosi - cost);
```

All four rays are now right: the one coming out at 20 degrees leaves on the far side at 30.9 degrees, Snell's angle.
