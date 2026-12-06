kind: debug
title: The round light is an egg
whose: a colleague's shader

The status bar is twice as wide as it is tall, and the "recording" light in its middle should be a circle whose
radius is 30% of the bar's height. It comes out as a wide oval, twice as wide as it is tall. Fix `light.frag`.

@output

@hint1
The check that fails is the one to the side. How long is 0.3 in `uv` going across the bar, in pixels, and how long
going down? Lesson 04, Step 4 has the trap.

@hint2
`uv` runs from 0 to 1 across 128 pixels and also from 0 to 1 down 64 pixels, so one unit of `uv` is 128 pixels
sideways and 64 pixels down. A distance of 0.3 is then 38 pixels sideways and 19 down: an oval. Distances only make a
circle in units that are the same length on both axes.

@answer
Measure in units of the bar's height on both axes: stretch `uv.x` by the bar's aspect ratio, and move the centre the
same way.

```
vec2 uv = gl_FragCoord.xy / pc.u_resolution;              // 0 to 1 across the bar, both ways
float aspect = pc.u_resolution.x / pc.u_resolution.y;     // 2 for this bar
uv.x *= aspect;                                          // now one unit is the bar's height, on both axes
float dist = distance(uv, vec2(0.5 * aspect, 0.5));      // the middle, in the same units
```

The radius 0.3 is now 0.3 of the height, 19 pixels, both ways. `length((gl_FragCoord.xy - 0.5 * pc.u_resolution) /
pc.u_resolution.y)` is the same distance in one line: pixels from the middle, divided by the height.
