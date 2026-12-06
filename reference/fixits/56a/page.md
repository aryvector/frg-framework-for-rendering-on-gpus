kind: debug
title: Only the corner is drawn
whose: a colleague's shader

A colleague's `gradient.comp` draws a gradient over a whole picture of 160 by 120: red across, green down, one
invocation a pixel in groups of 8 by 8. FixIt runs it with shadertool, which dispatches it over the 160 by 120 picture,
one invocation a pixel, as Lesson 56's app does with its own; then it checks three pixels of the picture against
`fixit.spec`, and that the shader writes the image. Fix `gradient.comp`; leave `fixit.spec` as it is.

@output
Every checked pixel is black, rgb(0, 0, 0): only the top-left 8 by 8 pixels are ever written, by every group, in no
particular order.

@hint1
Lesson 56, Step 1: of the built-ins, which one is where an invocation is in the whole grid, and which is where it is in
its group?

@hint2
`gl_LocalInvocationID` runs from 0 to 7 in every group, so all 300 groups write into the same 64 pixels, in the top
left corner, and in no particular order. The colours are right, from `gl_GlobalInvocationID`; the place is not.

@answer
```
const ivec2 p = ivec2(gl_GlobalInvocationID.xy);             // this invocation's pixel: where in the whole grid
```

The bounds check and the colours were right already; only the pixel each invocation writes changes.
