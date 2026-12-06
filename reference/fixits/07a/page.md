kind: debug
title: The floor tiles bend along a diagonal
whose: a colleague's shaders

A floor of eight by eight tiles, seen in perspective. On the screen the tiles do not look like a floor: their rows are
evenly spaced from the near edge to the far one instead of shrinking with distance, and the lines between the columns
of tiles bend where they cross a diagonal from one corner of the floor to the other. The fixit's spec checks three points against where the tiles should be. Find out
why, and fix the shaders.

@output

@hint1
The tiles come from `v_uv`, so look at how `v_uv` reaches the fragment shader: the qualifiers on it, in both files.
Lesson 07, Step 2 drew this same floor both ways.

@hint2
`noperspective` blends `v_uv` evenly across the screen, ignoring `w`. On a floor seen at an angle, equal steps on the
screen are not equal steps on the floor, so the rows come out evenly spaced on the screen instead of shrinking with
distance. The plane is two triangles, each blended evenly on its own: they agree on the diagonal they share, but change at
different rates on either side of it, so the columns' edges bend there.

@answer
Remove `noperspective` from both files, so `v_uv` is blended the default way, `smooth`, corrected for perspective:

```
// floor.vert
layout(location = 0) out vec2 v_uv;

// floor.frag
layout(location = 0) in vec2 v_uv;
```

The fragment shader's qualifier is the one that decides (Lesson 03, Step 5): removing it from `floor.frag` alone
passes all three checks, and removing it from `floor.vert` alone passes none. Change both anyway, so the two files say
the same thing to whoever reads them next. `v_uv` is a position on the floor, a quantity in 3D, so it wants
perspective correction; `noperspective` is for values measured on the screen.
