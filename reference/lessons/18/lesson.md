lesson: 18
title: Viewport arrays
emoji: 🪟
kind: Shader
time: about an hour and a half: fifteen minutes of warm-up, thirty of reading, then six questions and one shader of your own.

# Warm-up

One fixit from Lesson 16, about fifteen minutes. A colleague's version of `MakeMappedRange` passes all of their tests:
before you write your test, read which number they round up, and why none of their tests shows it.

@fixit 16a

# Before you start

@outcome
One draw that fills two parts of the picture at once, each with its own rectangle. `shadertool`'s vertex shader sends
each instance to its own viewport; your fragment shader learns which viewport it is in, and draws the same picture in
each. Why `gl_FragCoord` alone is the wrong ruler inside a viewport, and what to measure with instead. And `gl_Layer`,
the same idea for the layers of an image, described here. The fourteen checks in `shader-specs/lesson18.spec` passing,
and the three of `shader-specs/lesson18-size.spec`, which draws the same picture at another size.

**Time:** about an hour and a half: fifteen minutes of warm-up, thirty of reading, then six questions and one shader
of your own, with no lines given.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Several rectangles, one draw {background}

A vertex shader places each vertex in clip space (Lesson 03, Step 2): once divided by `w`, x and y run from -1 to +1,
with -1 at the picture's left edge and at its top. A {{viewport|viewport|viewport,viewports|The rectangle of the picture a primitive is drawn into: the GPU maps the -1 to 1 square of clip space onto it.}} is the rectangle of pixels that square is
mapped onto. So far there has been one, the whole picture.

Make the viewport the right half of a picture 320 pixels wide, from x = 160 to x = 320. Then clip x = -1 lands on
x = 160, clip x = 0 on 240, and clip x = +1 on 320: the -1 to +1 range is stretched over the viewport's 160 pixels, and
[[moved]] to start at its left edge. That mapping, from the divided -1 to +1 square to the viewport's pixels in the
picture, is the *viewport transform* ([Lesson 24](lesson:24) writes it out in full).

A split-screen game, or an editor that shows four [[views]] of one scene, wants several rectangles, and drawing the
scene once per rectangle repeats every draw. Vulkan lets one draw use several viewports at once. Each viewport also has
a {{scissor|scissor|scissor,scissors,scissor rectangle|A rectangle of the picture outside which nothing is drawn; with several viewports, each has its own.}} rectangle of its own: nothing is drawn outside it. `shadertool` makes each scissor the
same rectangle as its viewport, so what is drawn into one viewport never [[spills]] into its neighbour. For this lesson it
sets up two viewports, side by side.

@details Deeper: what a program sets up for several viewports
- `viewportCount` in the pipeline's viewport state, and `scissorCount` equal to it;
- the rectangles themselves: in the pipeline, or, when they are dynamic state as in `shadertool`, set while recording
  with one `vkCmdSetViewport` and one `vkCmdSetScissor` that set them all (dynamic state is a setting given with the
  draw instead of fixed in the pipeline, as Lesson 08, Step 4's Deeper box said);
- the `multiViewport` feature, for more than one.

On the course's machine, Windows 11, measured:

@terminal renders/make.out 1-3

Sixteen viewports, and the four features this lesson names (Step 3), all present on lavapipe, the course's GPU.
The last two limits are how many [[array layers]] (Step 5) a framebuffer and an image may have. A hardware GPU's numbers may
differ, and none were measured here; `shadertool.bat --info` prints `max viewports` for yours.
@end

## Step 2 · Who chooses the viewport {background}

A draw is made of *primitives*: the shapes it draws, here triangles (a draw can also be made of lines or points;
[Lesson 22](lesson:22) has the full story). Each primitive goes to one viewport: viewport 0, unless a shader writes
another number into the built-in `gl_ViewportIndex`. The shader that writes it is the last one before the rasteriser
(Lesson 03, Step 4: the fixed stage that finds the pixels a triangle covers). In `shadertool` that is the vertex
shader:

@figure stages

`shadertool`'s vertex shader for this lesson, in full (from its source, `default_quad_vert_viewports`):

```
#version 450
#extension GL_ARB_shader_viewport_layer_array : require
// Fullscreen triangle, one instance per viewport.
layout(location = 0) out vec2 v_uv;

void main() {
    v_uv = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    gl_Position = vec4(v_uv * 2.0 - 1.0, 0.0, 1.0);
    gl_ViewportIndex = gl_InstanceIndex;
}
```

Line by line:

- `#extension GL_ARB_shader_viewport_layer_array : require`: an `#extension` line, under `#version`, turns on
  a named piece of GLSL beyond the core language; `require` makes the compiler stop with an error if it does not
  support that extension. This one lets a vertex shader write `gl_ViewportIndex`.
- `gl_VertexIndex` (Lesson 03, Step 1) is 0, 1 or 2, one triangle's three vertices. The two bit operations turn those
  into `v_uv` (0, 0), (2, 0) and (0, 2); the box below works them.
- `v_uv * 2.0 - 1.0` puts the three in clip space at (-1, -1), (3, -1) and (-1, 3): one triangle twice the size of
  the viewport, with its square corner at the viewport's top left. Inside the viewport, `v_uv` runs from 0 to 1,
  blended for each pixel by the rasteriser (Lesson 03, Step 4).
- `gl_InstanceIndex` (Lesson 08, Step 2) says which copy this is, when one draw draws the same vertices several times
  over. It counts from the draw's `firstInstance`, which `shadertool` sets to 0. So one draw of two [[instances]] puts
  the same triangle into viewport 0 and viewport 1:

@details Need a reminder? Shifts and & on bits
`i << 1` [[moves]] the bits of `i` one place left, which doubles it: `1 << 1` is 2. `a & b` keeps the bits set in both:
`4 & 2` is 0, `2 & 2` is 2.

| `gl_VertexIndex` | `(gl_VertexIndex << 1) & 2` | `gl_VertexIndex & 2` | `v_uv` |
|---|---|---|---|
| 0 | 0 & 2 = 0 | 0 | (0, 0) |
| 1 | 2 & 2 = 2 | 0 | (2, 0) |
| 2 | 4 & 2 = 0 | 2 | (0, 2) |
@end

@figure split

## Step 3 · What each use needs {background}

A fragment shader can read `gl_ViewportIndex`: the number written for its primitive. The same code runs in both
viewports, with the same `v_uv`. `gl_FragCoord` differs too (Step 4), but only this number says which viewport.
The fragment shader cannot choose a viewport: by the time it runs, its pixel already has its place in the picture.

Reading it needs no `#extension` line; writing it from a vertex shader does (the box below shows glslang refusing
without it). Each use also needs a feature, through a capability:

- a feature (Lesson 06) is an optional ability of a GPU, turned on when a program creates the device;
- a capability (Lesson 08, Step 3's box) is a line near the top of the compiled shader's SPIR-V, the binary form
  Vulkan reads (Lesson 17, Step 2): `OpCapability` and a name, for something the code uses.

Vulkan accepts a shader only when the feature each of its capabilities needs is turned on; in Lesson 08, reading `gl_PrimitiveID` declared Geometry, which needs
`geometryShader`. Reading `gl_ViewportIndex` declares MultiViewport, which needs `multiViewport`. `shadertool` turns
that feature on whenever the GPU has it; lavapipe, the course's GPU, has it (Step 1's box), and no hardware GPU was
checked here.

@details Deeper: every use, its capability and its feature
Without the `#extension` line, glslang, the GLSL compiler `shadertool` runs (Lesson 08, Step 3), refuses the vertex
shader's write. Measured, with `glslangValidator`, glslang 16.4.0's command-line tool (its lines wrapped here at 80
columns; another glslang version was not checked, and may word it differently):

@terminal renders/make.out 11-15

It names the [[extensions]] that would allow the write; the first of them is the one `shadertool`'s vertex shader uses.

A pipeline can have optional stages between the vertex shader and the rasteriser, and then the last of them writes
`gl_ViewportIndex`: a geometry shader, which can turn each primitive into others, or the tessellation stages, a pair
that cut each primitive into many smaller ones, the second of them the tessellation evaluation shader (Lesson 08,
Step 3's Deeper box met both). This course writes neither. A *mesh shader* replaces the vertex shader and makes the
primitives itself ([Lesson 90](lesson:90)).

Measured, compiled for Vulkan 1.3 as `shadertool` compiles, with `glslangValidator` and `spirv-dis` (Lesson 17, Step 2:
the SPIR-V disassembler), one line per shader (every module also declares the capability of its stage: Shader,
Geometry or Tessellation):

@terminal renders/make.out 4-10

| Use | Capabilities declared | Feature it needs | In GLSL |
|---|---|---|---|
| fragment shader reads `gl_ViewportIndex` | MultiViewport (glslang's choice) | `multiViewport` | nothing extra |
| fragment shader reads `gl_Layer` | Geometry (glslang's choice) | `geometryShader` | nothing extra |
| vertex or tessellation evaluation shader writes `gl_ViewportIndex` | ShaderViewportIndex | Vulkan 1.2's `shaderOutputViewportIndex` | `#extension GL_ARB_shader_viewport_layer_array : require` |
| vertex or tessellation evaluation shader writes `gl_Layer` | ShaderLayer | Vulkan 1.2's `shaderOutputLayer` | the same extension |
| geometry shader writes `gl_ViewportIndex` | Geometry, MultiViewport | `geometryShader` and `multiViewport` | nothing extra |

"glslang's choice": SPIR-V allows each of the two built-ins under several capabilities (ViewportIndex under
MultiViewport, ShaderViewportIndex, ShaderViewportIndexLayerEXT and two mesh-shading ones; Layer under Geometry,
ShaderLayer, ShaderViewportIndexLayerEXT and the same two), and the compiler picks one. Another compiler may declare
another, which needs its own feature.

Which feature each capability needs is listed in the Vulkan registry (`vk.xml`, its `spirvcapability` entries).
Besides `multiViewport`, `shadertool` turns on the two output
features when the spec asks for two viewports, so its vertex shader's write is allowed.
@end

## Step 4 · Where am I: two rulers {background}

The *framebuffer* is the whole picture a draw writes into: here 320 by 200 pixels, with both viewports in it. Inside a
viewport, a fragment has two different answers to "where am I?":

@figure coords

Lesson 02, Step 3 gave `gl_FragCoord`: the position of the pixel being coloured, in pixels, measured to the pixel's
centre, so the top-left pixel is at (0.5, 0.5) and the one to its right at (1.5, 0.5). Its shader turned it into 0 to 1
across a picture 800 pixels wide with `gl_FragCoord.x / 800.0`. It counts across the whole framebuffer: in the right
viewport it runs from 160 to 320, not from 0. It is not wrong, but a picture placed by it alone ignores the viewports:
a disc at the framebuffer's centre lands on the split. To use it, the fragment shader must subtract the viewport's own
corner, which means knowing how `shadertool` laid the viewports out. `v_uv` runs from 0 to 1 across whichever viewport
the fragment is in (Step 2). For the same picture in each viewport, measure with `v_uv`.

One more trap, which Lesson 07, Step 10 met on a picture wider than tall: a radius in 0-to-1 units is a different
number of pixels across and down, so the disc comes out an oval. Here a viewport is 160 pixels wide and 200 tall, so a
radius in `v_uv` units reaches fewer pixels across than down: an ellipse, taller than wide.

Three wrong discs against the lesson's checks (the maintainer's shaders, not in your copy): `naive.frag` measures with
`gl_FragCoord` from the framebuffer's centre; `ellipse.frag` takes a radius of 0.25 in `v_uv` units; `square.frag`
measures in the viewport's pixels, which is right, but compares the distance across and the distance down each with
40, which draws a square:

@terminal renders/make.out 16-30

## Step 5 · Layers: the same idea, a whole picture each {background}

An *image* is Vulkan's object for a picture the GPU draws into or reads: the 320 by 200 picture the checks draw into
is one ([Lesson 26](lesson:26) makes them). One image can hold several pictures of the same size, its {{array layers|array-layer|array layer,array layers|One of several same-sized pictures held in one image, such as the six faces of a cube map.}} (not Lesson 05's
layers, such as the validation layer: the same word, another thing). Writing `gl_Layer` sends a primitive to one of them, as
`gl_ViewportIndex` sends it to one rectangle:

@figure layers

A cube map is one such image: six square pictures, the faces of a cube round one point ([Lesson 40](lesson:40) looks
one up). By the specification's rule, one draw of six [[instances]], each writing its own number to `gl_Layer`, can
fill all six faces of an image drawn into with six [[layers]]; that was not run here. `shadertool` draws into one
picture, never into several [[layers]], so this lesson checks viewports and only describes [[layers]]; Lesson 26 draws
into a [[layer]] with `gl_Layer`. Steps 2 and 3 hold for `gl_Layer` too (its rows are in Step 3's table).

# Part 2 · Where the code goes

## Step 6 · The task {background}

**Colour each viewport by its index, then draw a white disc of radius 40 pixels at the centre of each viewport**, with
the colours Step 9 gives. The checks draw 320 by 200 with two viewports side by side; Step 9 names every case they
read.

# Part 3 · Work it out

From here this lesson gives no lines. It gives the mechanism whole, asks you to work it with numbers first, then asks
for the shader, and the checks say whether it does what the mechanism says. A hint and the answer wait behind each
question and the task.

## Step 7 · The mechanism, whole {background}

For one fragment of a picture `W` by `H` pixels with two viewports side by side:

```
viewport i:        corner = (i × W/2, 0),    size = (W/2, H)
gl_FragCoord.xy  = corner + v_uv × size            in the framebuffer's pixels
pixel            = v_uv × size                     in the viewport's own pixels
colour           = orange where i = 0, blue where i = 1,
                   white where length(pixel − size/2) < 40
```

| Symbol | What it is | In the checks |
|---|---|---|
| `W`, `H` | the framebuffer's size, `pc.u_resolution` | 320 by 200 |
| `i` | the viewport's index, `gl_ViewportIndex` (Step 2) | 0 on the left, 1 on the right |
| `corner` | where viewport `i` starts: `shadertool` gives each viewport an equal slice of the width, all of the height | (0, 0) and (160, 0) |
| `size` | one viewport's width and height, in pixels | 160 by 200 |
| `v_uv` | 0 to 1 across the fragment's viewport (Step 2) | (0.5, 0.5) at each viewport's centre |
| `gl_FragCoord.xy` | the fragment's pixel centre in the framebuffer (Step 4) | 160 to 320 across the right viewport |
| `pixel` | the fragment's place in its own viewport, in pixels | 0 to 160 across, 0 to 200 down, in either viewport |
| 40 | the disc's radius, in pixels | (119, 100) inside, (120, 100) outside |

The second line is the viewport transform of Step 1: it is how the GPU placed the fragment. The fragment at pixel
(200, 100) has its centre at `gl_FragCoord.x` = 200.5; it is in viewport 1, so its `v_uv.x` is
(200.5 − 160) / 160 = 0.253.

@details Deeper: that fragment, measured
A shader that writes `v_uv.x` as its red gives 65 of 255 at pixel (200, 100), which is 0.255, the nearest of the 256
levels to 0.253 (the maintainer's `turn/probe.frag`, not in your copy).
@end

Each part, and what it does to the picture:

- **`i` chooses the colour**, whatever the [[layout]]. Choosing by where the pixel is instead, `gl_FragCoord.x` against
  half the width, draws the same two colours here and the wrong ones in any other [[layout]] of viewports. Pixels
  cannot tell the two apart, so one check reads the compiled shader: it passes only if the shader marks a variable as
  the built-in ViewportIndex, which glslang does only for a shader that uses it.
- **`pixel` from `v_uv`**: Step 4's ruler, which needs no knowledge of where `shadertool` put each viewport.
- **`size` from `W` and `H`.** Half the width and all of the height, because the two viewports split the framebuffer
  side by side. `pc.u_resolution` is the framebuffer's size, which each spec's `render size` line sets (Step 10's
  second table says why there are two).
- **`v_uv × size`.** Pixels across and pixels down are then the same unit, so a distance is a true distance and the
  disc is round, not Step 4's ellipse.
- **`size/2`** is the viewport's centre in its own pixels: (80, 100), in either viewport.
- **`length(...) < 40`.** A disc is everything closer than 40 pixels to the centre: one distance, not Step 4's square.
  `length(v)` (Lesson 04, Step 5) is how long a vector is, the square root of the sum of its parts' squares:
  `length(vec2(3.0, 4.0))` is 5.

## Step 8 · Work it with numbers {think}

Each answer is a number. Type it and press Check; the page keeps nothing. Work each one on paper or with a calculator
before you look at a hint. The picture is the checks': 320 by 200, two viewports of 160 by 200.

@question 240 0.05
**The two rulers.** The right viewport's centre is where its `v_uv` is (0.5, 0.5). What is `gl_FragCoord.x` there?
@hint
Step 7's second line: the right viewport's corner, plus `v_uv.x` times a viewport's width.
@worked
`corner.x + v_uv.x × size.x = 160 + 0.5 × 160 = 240`. In the left viewport the same `v_uv` gives 80. One `v_uv`, two
places in the framebuffer: that is why the checks look for white at both (80, 100) and (240, 100). Answering 80 is
forgetting the corner, and 160 is the corner alone.
@end

@question 0.5656 0.002
**From a pixel to `v_uv`.** Pixel (250, 100) is in the right viewport. Its centre is at `gl_FragCoord.x` = 250.5. What
is its `v_uv.x`?
@hint
Run the second line backwards: take away the corner, then divide by a viewport's width.
@worked
`(250.5 − 160) / 160 = 0.5656`. Dividing by the framebuffer's width instead, `250.5 / 320 = 0.783`, measures the
whole picture, not the viewport; leaving out the corner, `250.5 / 160 = 1.566`, is past the viewport's edge. The
picture measured it: 144 of 255 there, 0.565.
@end

@question 45.5 0.05
**How far below the centre.** Pixel (80, 145) has its centre at (80.5, 145.5) in the left viewport's own pixels. How
far is that from the viewport's centre, (80, 100), in pixels?
@hint
The difference is (0.5, 45.5). Its length is the square root of the sum of its squares.
@worked
`√(0.5² + 45.5²) = 45.503`, so 45.5: outside a radius of 40, so the viewport's colour. That is the check "The disc is
round, not squashed". Leaving out the pixel's half, 45, is close but not where the GPU samples.
@end

@question 50 0.5
**The ellipse.** A radius of 0.25 measured in `v_uv` units: how many pixels does it reach straight down from the
centre?
@hint
Down, one `v_uv` unit is the viewport's whole height.
@worked
`0.25 × 200 = 50` pixels down, but `0.25 × 160 = 40` across. So (80, 145), 45.5 pixels down, is inside that shape:
white where the check wants orange. Answering 40 is assuming the viewport is square.
@end

@question 43.13 0.05
**The diagonal.** Pixel (110, 130) has its centre 30.5 pixels across and 30.5 down from the centre. How far is it from
the centre?
@hint
The same as two questions ago, with the two differences equal.
@worked
`√(30.5² + 30.5²) = 30.5 × √2 = 43.13`: outside the disc, so the viewport's colour. Comparing across and down
separately, the larger is 30.5, under 40, so a square would make it white: the check "The disc is a disc, not a
square". Adding the two, 61, measures something else again.
@end

@question 80.5 0.05
**The disc measured in the framebuffer's pixels.** A shader that measures from the framebuffer's centre, (160, 100),
with `gl_FragCoord`, and draws white within 40: how far from that centre is pixel (240, 100)'s centre, (240.5, 100.5)?
@hint
The difference is (80.5, 0.5).
@worked
`√(80.5² + 0.5²) = 80.50`, twice the radius: no white at the right viewport's centre, the check "The right viewport has
its disc at its own centre too" fails, and the disc sits on the split instead, white at (150, 100). Step 4 ran that
shader, `naive.frag`: six checks fail.
@end

## Step 9 · Your shader {think}

Where the checks look, to scale, over the left viewport and the split. Each dot is a pixel's centre; the task below
names each by its letter. Three more, (80, 40), (240, 40) and (240, 100), are not drawn.

@figure checks

@practice
**Colour each viewport by its index, then draw a white disc of radius 40 pixels at the centre of each.** The left
viewport orange, (1.0, 0.5, 0.0); the right one blue, (0.0, 0.5, 1.0). The colour comes from the viewport's index, not
from where the pixel is. The disc is measured in the viewport's own pixels, with the viewport's size worked out from
`pc.u_resolution`, not written in.

The input and the push-constant block are given. The block is Lesson 04, Step 1's: the numbers `shadertool` hands to
each draw. The shader finds each member by the byte it starts at, so it declares the members up to the last one it
reads, here `u_resolution`, in order; the ones after it may be left out. Start a file with these:

```
#version 450

layout(location = 0) in vec2 v_uv;       // 0 to 1 across this fragment's viewport
layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC
{
    mat4  u_mvp;
    vec4  u_camera;
    vec4  u_light;
    vec2  u_resolution;   // the framebuffer's size, in pixels
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;
```

Then write `main` yourself, and run both specs:

```
shadertool.bat --file yours.frag --check shader-specs/lesson18.spec --verbose
shadertool.bat --file yours.frag --check shader-specs/lesson18-size.spec --verbose
```

Each spec's `render` line ends with `viewports 2`, so the commands need no option for them. The picture the checks
expect:

@image 18-step-9.png The checks' picture, 320 by 200: orange on the left, blue on the right, a white disc of radius 40 at the centre of each.

The checks test the cases where this goes wrong, each at one pixel or in the compiled shader:

- **each viewport's colour**, away from the disc, at (80, 40) and (240, 40);
- **the split**, H and I, a few pixels to each side of x = 160: each keeps its viewport's colour;
- **each viewport's own centre**, A and (240, 100), white; and G, beside the split, not white: that is where a disc
  measured in the framebuffer's pixels would be;
- **the edge, across and down**: B and C inside, D outside (Step 10 gives their distances);
- **round, not an ellipse**: E keeps the viewport's colour;
- **a disc, not a square**: F keeps it too;
- **the compiled shader**: it reads the built-in `gl_ViewportIndex`, and has no `OpImageSampleImplicitLod`, the
  instruction that reads a texture;
- **another size**, in `lesson18-size.spec`: the same two viewports at 480 by 200, each 240 by 200.

Step 10 lists every check and what it measures.
@hint
Two decisions for each fragment, in that order. First its colour: the index says which viewport it is in, and each
has its own colour. Then whether it is in the disc: find where the fragment is in its viewport's own pixels (`v_uv`
runs 0 to 1, so it needs scaling by one viewport's size, which `pc.u_resolution` gives you), take its distance from the
viewport's centre in those same pixels, and compare that with 40. If a check fails, its hint names the piece to look
at.
@answer
```
#version 450
// Lesson 18, Step 9: a white disc at the centre of each viewport, measured in the viewport's own pixels.
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC {
    mat4  u_mvp;
    vec4  u_camera;
    vec4  u_light;
    vec2  u_resolution;
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;

void main()
{
    // which viewport: shadertool's vertex shader wrote the index, the fragment shader reads it
    vec3 colour = (gl_ViewportIndex == 0) ? vec3(1.0, 0.5, 0.0) : vec3(0.0, 0.5, 1.0);

    // v_uv runs 0 to 1 across this viewport, whichever it is; two side by side: each half as wide
    vec2 viewport = vec2(pc.u_resolution.x * 0.5, pc.u_resolution.y);
    vec2 pixel = v_uv * viewport;                       // this fragment, in the viewport's own pixels
    if (length(pixel - 0.5 * viewport) < 40.0)          // a disc of radius 40 pixels at the viewport's centre
        colour = vec3(1.0);

    out_color = vec4(colour, 1.0);
}
```

The `if` is allowed here: no check forbids a branch, and the lesson is about where the fragment is, not about
branches (Lesson 12 is). The mistakes the checks were measured against, each made in this answer alone (the
maintainer's runs, kept out of your copy because each holds the answer with one change):

- **the colour chosen by `gl_FragCoord.x`**, against half the width: every pixel comes out right, and only the check
  on the compiled shader fails. 13 of 14.
- **the two colours swapped**, `== 1` for orange: 6 of 14; every check that wants a viewport's colour fails.
- **Step 4's three wrong discs**, each made in this answer: the disc measured in the framebuffer's pixels, 8 of 14; a
  radius of 0.25 in `v_uv` units, 12 of 14; a square, the larger of the two distances against 40, 13 of 14. Step 4's run
  shows the same checks failing.
- **the whole framebuffer as the size**, `pc.u_resolution` not halved: 13 of 14. Across, the disc is then measured in
  half-pixels: it reaches only 20 pixels to each side, and (119, 100) keeps the viewport's colour.
- **the centre in `v_uv` units**, `pixel - 0.5`: 10 of 14. The centre is then half a pixel from the viewport's top-left
  corner, so the disc is a quarter of one in that corner, and neither viewport's centre is white.
- **the squared distance against 40**, `dot(pixel - 0.5 * viewport, pixel - 0.5 * viewport) < 40.0`: 12 of 14. That is a disc of radius √40, about 6.3 pixels,
  and the two checks at 39.5 pixels fail.
- **the size written in**, `vec2(160.0, 200.0)`: all fourteen of `lesson18.spec` pass, because at 320 by 200 the
  numbers are right. `lesson18-size.spec` catches it, 2 of 3: at 480 by 200 it counts 240 pixels across as 160, so
  the disc reaches 60 pixels to each side of the centre, not 40 (measured: 120 pixels wide and 80 tall), and
  (161, 100) is white.

`lesson18-size.spec` also catches these, measured: the disc in the framebuffer's pixels and the centre in `v_uv` units
(1 of 3), the whole framebuffer as the size and the squared distance (both fail "The disc still reaches 40 pixels
across"), the radius in `v_uv` units and the colours swapped (both fail "And no further, at this size too"). The
colour by `gl_FragCoord.x` and the square pass it, and `lesson18.spec` catches them.
@end

# Run the checks

## Step 10 · Run the checks {quick}

Run Step 9's two commands. The first, `lesson18.spec`:

@tests
The left viewport is drawn | pixel (80, 40) is orange
The right viewport is drawn, and differently | pixel (240, 40) is blue
The boundary is sharp on the left side | pixel (152, 180), H, is still orange
And sharp on the right side | pixel (168, 180), I, is already blue
The left viewport has its disc at its own centre | pixel (80, 100), A, is white
The right viewport has its disc at its own centre too | pixel (240, 100) is white
Nothing is drawn where the two viewports meet | pixel (150, 100), G, is orange
The disc reaches 40 pixels from the centre | pixel (119, 100), B, 39.5 pixels from the centre, is white
And 40 pixels down, too | pixel (80, 139), C, 39.5 pixels below the centre, is white
And no further | pixel (120, 100), D, 40.5 pixels from the centre, is orange
The disc is round, not squashed | pixel (80, 145), E, 45.5 pixels below the centre, is orange
The disc is a disc, not a square | pixel (110, 130), F, 43.1 pixels away on the diagonal, is orange
The fragment shader reads gl_ViewportIndex | the built-in ViewportIndex declared in the SPIR-V
The colours are computed, not sampled | no `OpImageSampleImplicitLod` in the SPIR-V

The second, the same picture at another size:

| Check in `lesson18-size.spec` | What it proves |
|---|---|
| At 480 by 200 the left viewport's disc is at its own centre | pixel (120, 100) is white: each viewport is now 240 by 200 |
| The disc still reaches 40 pixels across | pixel (159, 100), 39.5 pixels from that centre, is white |
| And no further, at this size too | pixel (161, 100), 41.5 pixels away, is orange; a size written in as 160 by 200 makes it white |

**Done when** all fourteen of `lesson18.spec` pass, and all three of `lesson18-size.spec`.

@details Deeper: which spec records your result
Only `lesson18.spec` records its result on the course's progress page. `lesson18-size.spec`'s heading also starts
"Lesson 18" ("Lesson 18 · Viewport arrays, at another size"), but it records nothing, so a pass at the other size
never hides a failure at the first.
@end

Every render and every measured number on this page comes from the course's software GPU, lavapipe; none from a
hardware GPU.

@box At work
In a renderer, the viewport index [[moves]] the choice of rectangle into the shader: the scene is walked, and its draws
recorded, once, for all the [[views]]. Test such code with more than one viewport, as these checks do. With one
full-screen viewport, the framebuffer's centre is the viewport's (Step 7's second line, with the corner at 0), and the
first of Step 4's wrong discs looks right: measured at 320 by 200, it draws a round white disc of radius 40 at the
centre.
@end

# Going deeper

@details Instancing is one way to choose; there are others
Here the instance number picks the viewport. A shader can pick by anything it knows: a value in a vertex attribute, a
per-object index read from a buffer, or the result of a test the shader makes. Every primitive still goes to exactly
one viewport. To draw one primitive into several viewports at once, it must be drawn several times, by instancing as
here, or copied by a geometry shader that emits one for each viewport. (That is core Vulkan; an Nvidia extension,
`VK_NV_viewport_array2`, adds `gl_ViewportMask` to send one primitive to several: the registry says so; not run here,
since lavapipe does not have it.)
@end

# Where this shows up next

- [Lesson 19](lesson:19) goes back to subgroups (Lesson 02, Step 5): their lanes exchange values, with no memory between
  them.
- [Lesson 26](lesson:26) makes images, including images with several array layers.
