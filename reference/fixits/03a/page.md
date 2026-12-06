kind: debug
title: A material nobody chose
whose: a colleague's shaders

One triangle, whose material is the number its first vertex carries: 5, the brick, orange. The other two vertices
carry 7. The fragment shader looks the material up in a palette, where 6 is deliberately magenta because no material
has that number. The triangle comes out mostly magenta, orange only in the corner nearest the first vertex. Fix the shaders so the triangle is orange
everywhere it covers.

@output

@hint1
The fragment shader turns `v_material` into an `int`. What value does `v_material` have at a pixel between the first
vertex and the other two? Lesson 03, Step 4 says what the rasteriser does with every vertex output.

@hint2
`v_material` is blended across the triangle like any other output: 5 at the first vertex, 7 at the others, and
everything between elsewhere. `int()` cuts off the fraction: 5.3 becomes 5 and 6.9 becomes 6. The value is below 6
only where a pixel is more than halfway from the far edge towards the first vertex, a quarter of the triangle; the
other three quarters are 6. A material number means nothing between two values. Lesson 03, Step 5 has the qualifier for that.

@answer
Do not blend it: declare it `flat`, so every pixel gets the provoking vertex's value, the first vertex's 5. And since
it is a number of a thing, make it an `int`, which GLSL only allows as a fragment input when it is `flat`:

```
// material.vert
int materials[3] = int[](5, 7, 7);
layout(location = 0) flat out int v_material;

// material.frag
layout(location = 0) flat in int v_material;
...
int material = v_material;
```

Writing only `flat in float v_material` in the fragment shader would also pass (measured: all 4 checks): in Vulkan the
fragment shader's input decides (Lesson 03, Step 5), and the value is then exactly 5.0. But an `int` says what the
value is, and GLSL's rule that an integer input must be `flat` means the mistake cannot come back. Change both files:
if one stage writes an `int` and the other reads a `float`, the validation layer reports a type mismatch at location 0
(measured, validation layer 1.4.357: VUID-RuntimeSpirv-OpEntryPoint-07754).
