lesson: 8
title: Built-ins you use daily
emoji: 🎛️
kind: Shader
time: about an hour and a half: ten minutes of warm-up, thirty-five of reading with pictures, two short edits, then Step 10, a shader of your own.

# Warm-up

One fixit from Lesson 06, about ten minutes. It is someone else's code: work out by hand what their check computes
before you open a hint.

@fixit 06a

# Before you start

@outcome
A debug [[view]] of the cube that tells its twelve triangles apart: one colour for each face, from `gl_PrimitiveID`, and
the second triangle of each face darker. The six checks in `shader-specs/lesson08.spec` passing.

**Time:** about an hour and a half. Ten minutes of warm-up, thirty-five of reading with pictures, two short edits,
then Step 10, a shader of your own.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What each stage is told {background}

Most of a shader's inputs are yours: the values a vertex shader hands on through a location (Lesson 03, Step 3), the
push constants a program hands to the draw (Lesson 04, Step 1). A few come from the GPU, unasked, because only the GPU
knows them: which vertex this is, which triangle, which side of it you see. Those are built-ins (Lesson 02, Step 3:
variables the GPU fills in for every run of a shader, such as `gl_FragCoord`). You have met some one by one; here are
the ones this lesson uses, old and new:

| Stage | Built-in | Type | What it is | Where |
|---|---|---|---|---|
| vertex, in | `gl_VertexIndex` | `int` | which vertex | Lesson 03, and Step 2 |
| vertex, in | `gl_InstanceIndex` | `int` | which copy, when one draw draws several | Step 2 |
| vertex, out | `gl_Position` | `vec4` | where the vertex is, in clip space | Lessons 03 and 07 |
| fragment, in | `gl_FragCoord` | `vec4` | where the pixel is; `z` its depth, and `w` is 1 divided by the w the vertex shader wrote, blended for this pixel | Lessons 02, 04 and 07 (Step 3) |
| fragment, in | `gl_PrimitiveID` | `int` | which triangle of the draw (of the copy) | Step 3 |
| fragment, in | `gl_FrontFacing` | `bool` | whether you see the triangle's front | Step 4 |
| fragment, in | `gl_HelperInvocation` | `bool` | whether this is a helper | Lesson 07, Step 5, and Step 5 here |

A built-in needs no declaration: `gl_PrimitiveID` exists in every fragment shader.

## Step 2 · Which vertex, and which copy {background}

One draw can draw the same vertices several times over, trees of one model across a forest, say. Each time is a copy,
which Vulkan calls an [[instance]] (a different thing from Lesson 05's `VkInstance`, with the same word). The vertex
shader puts each copy in its own place by its number, `gl_InstanceIndex`.

`vkCmdDraw` is the Vulkan command for one draw, written into a command buffer (Lesson 15, Step 4: a list of commands
for the GPU). It takes four numbers: how many vertices (`vertexCount`), how many copies (`instanceCount`), and the
number each count starts from, not from zero (`firstVertex`, `firstInstance`). The table is the Vulkan
specification's rule; the pictures below measure its second row:

| Built-in | Its value |
|---|---|
| `gl_VertexIndex` | `firstVertex`, then one more for each vertex |
| `gl_InstanceIndex` | `firstInstance`, then one more for each copy |

A draw can also take its vertices through an index buffer. A buffer (Lesson 11, Step 1) is a Vulkan object that
stands for a run of bytes the GPU will use; its bytes are memory bound to it. This one holds a list of vertex numbers,
so a corner two triangles share is stored once and named twice. `shadertool` draws its meshes that way;
Lesson 21, Step 26 binds one.

@details Deeper: the indexed draw's numbers
`vkCmdDrawIndexed` takes five numbers: how many indices (`indexCount`), how many copies (`instanceCount`), which entry
of the list to start at (`firstIndex`), a number added to every index read (`vertexOffset`), and `firstInstance`. There
`gl_VertexIndex` is the value read from the index buffer plus `vertexOffset`, and `gl_InstanceIndex` counts as above
(the specification's rule; not measured here).
@end

This vertex shader draws a small triangle for each copy, four side by side, with the copy's number as a grey:

```
// inst.vert
#version 450

layout(location = 0) out vec3 v_color;

vec2 corners[3] = vec2[](vec2(0.0, -0.2), vec2(0.2, 0.2), vec2(-0.2, 0.2));

void main()
{
    // four copies side by side: instance 0 at the left
    float x = -0.75 + 0.5 * float(gl_InstanceIndex % 4);
    gl_Position = vec4(corners[gl_VertexIndex] + vec2(x, 0.0), 0.0, 1.0);
    // the instance number, as a grey: instance 0 is 1/20, instance 19 white
    v_color = vec3(float(gl_InstanceIndex + 1) / 20.0);
}
```

`%` is the remainder after dividing, the `int` form of Lesson 07, Step 2's `mod` (`5 % 4` is 1). The picture spans
x from -1 to +1, left to right (Lesson 03, Step 2), so copies 0 to 3 sit at x = -0.75, -0.25, 0.25 and 0.75. Drawn
twice, four copies each time, with a fragment shader that writes `v_color`; only the draw's `firstInstance` differs,
and `gl_InstanceIndex` follows it:

@image 08-first0.png,08-first16.png Left, firstInstance 0: greys 13, 26, 38 and 51 (copies 0 to 3). Right, firstInstance 16: greys 217, 230, 242 and 255 (copies 16 to 19).

@details Deeper: how these two pictures were drawn
`shadertool --indirect-table FILE` draws with the four numbers on each line of a file, in the order
`vertexCount instanceCount firstVertex firstInstance`: here two runs, each with a file of one line, `3 4 0 0`, then
`3 4 0 16`. (Both lines in one file would be two draws into one picture, the second on top of the first, because
`gl_InstanceIndex % 4` puts copy 16 where copy 0 was.) These draws read their numbers from a buffer on the GPU, an
indirect draw (Lesson 82). There a `firstInstance` other than 0 needs the `drawIndirectFirstInstance` feature;
`shadertool` turns it on, with `multiDrawIndirect`, when the device offers them.
@end

@details Deeper: OpenGL counts copies from 0
OpenGL's `gl_InstanceID` starts at 0 whatever the first copy is; Vulkan's `gl_InstanceIndex` starts at
`firstInstance`. Code ported from one to the other can be off by exactly `firstInstance`.
@end

## Step 3 · Which triangle {background}

`gl_PrimitiveID` is the number of the triangle the pixel belongs to, counted within the draw: the first triangle is 0.
In an instanced draw it starts again at 0 for every copy. Step 2's four copies, drawn with a fragment shader that
writes `float(gl_PrimitiveID + 1) / 4.0` as a grey, come out the same grey, 64. All four do, because each copy's one
triangle is triangle 0 (a quarter of 255 is 63.75, stored as 64).

A mesh is a shape made of triangles. `shadertool`'s cube is a mesh of six faces, two triangles each, drawn face by
face. So triangles 0 and 1 are face 0, 2 and 3 face 1, and so on. The face is `gl_PrimitiveID / 2`, the remainder
dropped (Lesson 02, Step 10: `7 / 2` is 3). Face 0 is the front (+z), 3 the right (+x) and 4 the top (+y).
`shadertool`'s camera circles the cube as time passes; at time 1.9635 it has turned an eighth of a turn, and those
three faces show: triangles 0, 1, 6, 7, 8 and 9, and no others. Colouring each triangle by its number is what this
lesson's task builds:

@image 08-faces.png The finished task at time 1.9635: face 0 red, face 3 yellow, face 4 cyan, each with its second triangle darker.

One cost: with the compiler `shadertool` runs, glslang, a fragment shader that reads `gl_PrimitiveID` needs the
device's `geometryShader` feature (the box says why). A feature (Lesson 06) is an optional ability of a GPU, which a
program must ask to have turned on when it creates the device. Not every GPU offers this one: each device reports
whether it does. This machine's software GPU does; no other GPU was checked here. `shadertool` turns the feature on
when the device has it.

@details Deeper: why a fragment shader needs a geometry feature
Vulkan's rule (VUID-PrimitiveId-Fragment-04333, in the 1.4.357 specification): a fragment shader that reads
`gl_PrimitiveID` must also declare one of four capabilities, Geometry, Tessellation, MeshShadingEXT or MeshShadingNV,
in its SPIR-V. SPIR-V (Lesson 02, Step 6) is the binary form Vulkan reads. A capability is a line near the top of the
SPIR-V naming something the code uses. `glslangValidator` (glslang 16.4.0 here) picks Geometry: Step 8's answer
compiles with `OpCapability Geometry`, and Step 2's fragment shader, which reads no `gl_PrimitiveID`, without it.
Vulkan accepts Geometry only when `geometryShader` is on, and Tessellation only with `tessellationShader` (the
registry's capability table, vk.xml 1.4.357). Geometry and tessellation shaders are optional stages that can run
between the vertex and fragment shaders.
@end

## Step 4 · Which side {background}

A triangle has two sides. Which one you see is decided on the screen: the order its three corners come in, clockwise
or counter-clockwise, is its winding. The pipeline (Lesson 02, Step 6: the Vulkan object that holds a draw's shaders
and settings) says which winding is the front; `shadertool`'s says counter-clockwise. `gl_FrontFacing` is `true` when
you see the front:

@figure winding

```
// face.frag
#version 450
layout(location = 0) out vec4 out_color;
void main()
{
    // green where the triangle's front faces you, red where its back does
    out_color = gl_FrontFacing ? vec4(0.2, 0.8, 0.3, 1.0) : vec4(0.9, 0.2, 0.2, 1.0);
}
```

@image 08-face.png,08-face-mirror.png Left, the cube: every face you see is a front, green. Right, the same cube through a vertex shader that negates x: the same faces, now red.

The right-hand picture used `shadertool`'s own vertex shader (`shadertool.bat --dump-defaults DIR` writes it into
DIR, as `default_mesh.vert`) with one change: `vec4(in_pos, 1.0)` became `vec4(-in_pos.x, in_pos.y, in_pos.z, 1.0)`.
A mirror flips the order of every triangle's corners on the screen, so every front becomes a back.

Why the left picture has no red: the cube's back faces are drawn, but hidden. A pipeline can cull them: throw away
every triangle whose back (or front) faces you before any of its pixels is coloured; `shadertool` culls none. The
depth test hides them. At each pixel it keeps only the nearest [[surface]], by its depth, Lesson 03, Step 2's z
(Lesson 07, Step 3's box; Lesson 21, Step 19 turns it on). On a cube, each back face you could see is behind a front
one.

@details Deeper: mirrored objects in a real scene
Real scenes mirror with a negative scale (a model flipped to make its left-hand twin, say), and a shader that shades
backs differently then shades the whole object as its back. The fix is on the CPU. A transform mirrors when the
determinant of its 3 by 3 part, a number worked out from the matrix, is negative. For such an object, flip which
winding is the front. Build a second pipeline with Lesson 21's `SetFrontFace`, or set the front face at draw time as
dynamic state, a setting given with the draw instead of fixed in the pipeline (Lesson 100).
@end

## Step 5 · The rest, in one place {background}

The promised one from Lesson 07, Step 5: `gl_HelperInvocation` is `true` in a helper. A helper is a run of the fragment
shader for a pixel just outside the triangle. It is made only so that the triangle's pixels in its quad (the two by
two block that runs together) have a neighbour to subtract for a derivative. Its colour is thrown away. A shader can use
`gl_HelperInvocation` to skip work whose result only ever becomes that colour. It must not skip work a derivative uses:
the helper's value is exactly what its neighbours subtract, and a skipped one leaves them nothing. (An `if` on it
splits a quad: its helpers take one side and the triangle's pixels the other, and a derivative needs all four at the
same point in the shader, Lesson 07, Step 6.)

A few more built-ins are each taught where they are needed; the box lists them.

@details Deeper: the built-ins later lessons use
| Built-in | What it is | Needs | Where |
|---|---|---|---|
| `gl_PointSize`, `gl_PointCoord` | the size of a point being drawn, and where in it this pixel is | | Lesson 23 |
| `gl_ViewportIndex`, `gl_Layer` | which viewport, or which [[layer]] of a layered image, to draw into | read in a fragment shader: `multiViewport` for the first, `geometryShader` for the second | Lesson 18 |
| `gl_SampleID`, `gl_SamplePosition`, `gl_SampleMaskIn`, `gl_SampleMask` | the samples inside a pixel, with multisampling | the first two: `sampleRateShading` | Lesson 45 |
| `gl_BaseInstance`, `gl_DrawID` | the draw's `firstInstance`, and which draw of a multi-draw | `shaderDrawParameters`, and `#version 460` | not used in this course: Lessons 82 and 83 tell the draws of a multi-draw apart by their `firstInstance`, which arrives as `gl_InstanceIndex` and needs neither |

One warning about the sample row: a fragment shader that reads `gl_SampleID` or `gl_SamplePosition` runs once per
sample, not once per pixel (Vulkan treats it as sample shading with a minimum of 1.0). With four samples, that is four
times the fragment shaders.
@end

# Part 2 · Where the code goes

## Step 6 · The task {background}

**Draw `shadertool`'s cube so that each face has its own colour and the two triangles of a face can be told apart.
The face is `gl_PrimitiveID / 2`; its colour, in face order, red, green, blue, yellow, cyan, magenta; a face's first
triangle at full strength, its second at 0.6.** The checks draw the cube (`geometry cube` in the spec), 256 by 256,
with `shadertool`'s own vertex shader, at time 1.9635, and read one pixel in each of the six triangles that show.

To look at it yourself, say which geometry: without `--geometry cube`, `shadertool` draws one triangle over the whole
picture, `gl_PrimitiveID` is 0 everywhere, and the picture is plain red.

```
shadertool.bat --file yours.frag --geometry cube --time 1.9635 --headless --out cube.png --size 256 256
shadertool.bat --file yours.frag --check shader-specs/lesson08.spec --verbose
```

In a window (no `--headless`), the camera keeps circling, and the other faces come round too:

```
shadertool.bat --file yours.frag --geometry cube
```

# Part 3 · Build it

## Step 7 · One colour for each face {quick}

@write
1. `#version 450` on the first line, as Lesson 02, Step 2 explained. Then declare `layout(location = 0) out vec4 out_color;`.
2. In `main`, the face: `int face = gl_PrimitiveID / 2;`.
3. The palette, six colours in face order: `vec3 palette[6] = vec3[](vec3(1.0, 0.0, 0.0), ...);` with red, green,
   blue, yellow, cyan and magenta.
4. `out_color = vec4(palette[face], 1.0);`.

@why
`gl_PrimitiveID / 2` | both numbers are `int`, so `/` drops the remainder (Step 3): one face, one number.
an array, indexed by the face | a lookup says "face N has colour N" in one line; a chain of `if`s would say it six times, with six chances to get one wrong.
no inputs declared | the face comes from a built-in, so the shader needs nothing from the vertex shader. `shadertool`'s vertex shader writes outputs this shader does not read, which is allowed.

@seen Three of six pass: each face has its colour, but the second triangles are not darker yet.

@mine

## Step 8 · The second triangle, darker {think}

@write
1. Which triangle of its face this is: `int second = gl_PrimitiveID % 2;`, 0 for the first and 1 for the second.
2. Its strength: `float strength = 1.0 - 0.4 * float(second);`, 1.0 for the first and 0.6 for the second.
3. Multiply: `out_color = vec4(palette[face] * strength, 1.0);`.

@why
`% 2` | 0 for even triangles, 1 for odd ones. With `/ 2` above, the two together split the number into "which face" and "which of its two".
`float(second)` | GLSL 4.50 converts the `int` by itself, as Lesson 02, Step 10's `255` was, so `0.4 * second` compiles; OpenGL ES's GLSL, WebGL 2's too, does not: glslang 16.4.0 refuses it under `#version 300 es` and `310 es`. Written out, it compiles everywhere and says a conversion is meant.
`1.0 - 0.4 * ...` | arithmetic in place of an `if`: 1.0 when `second` is 0, 0.6 when it is 1. Either way is correct here; this one reads as the rule it is.
`palette[face] * strength` | a `vec3` times a `float` scales all three components: red stays red, only darker. 0.6 of 255 is 153, the number the checks expect.
`palette[face]` with a face from 0 to 5 | GLSL does not check array bounds: `palette[8]`, from a face number that forgot the `/ 2`, is undefined, and the software GPU here happened to return magenta (measured: with `int face = gl_PrimitiveID;`, the check pixel in triangle 8 is rgb(255, 0, 255)).

@seen All six pass.

@mine

# Run the checks

## Step 9 · Run the checks {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson08.spec --verbose
```

@tests
The front face's first triangle is full red | pixel (67, 177), inside triangle 0, is rgb(255, 0, 0) within 6
The front face's second triangle is darker red | pixel (98, 101), inside triangle 1, is rgb(153, 0, 0) within 6
The right face's first triangle is full yellow | pixel (187, 166), inside triangle 6, is rgb(255, 255, 0) within 6
The right face's second triangle is darker yellow | pixel (159, 119), inside triangle 7, is rgb(153, 153, 0) within 6
The top face's first triangle is full cyan | pixel (115, 67), inside triangle 8, is rgb(0, 255, 255) within 6
The top face's second triangle is darker cyan | pixel (161, 67), inside triangle 9, is rgb(0, 153, 153) within 6

**Done when** all six pass. Three faces never show to these checks (1, 2 and 5), so a palette with green and blue
swapped still passes all six (measured): the order there is on you.

@box At work
Built-ins make good driver tests, because each one's right answer can be worked out in advance and drawn as a picture.
Step 2's pictures are the classic test. A colour per `gl_PrimitiveID`, as in this task, is the fastest way to see
whether a mesh's triangles arrive in the order you sent them. A mirrored transform with `gl_FrontFacing` is how you
check that a driver flips the winding with it.
@end

# Your turn

## Step 10 · A chequered ball, with no lines given {think}

Everything this needs is on this page or in Lessons 04 and 07:

- Step 3's triangle numbers and two triangles to a face;
- Steps 7 and 8's `/`, `%` and arithmetic in place of an `if`;
- `mix` (Lesson 04, Step 5: `mix(a, b, t)` goes from `a` at `t = 0` to `b` at `t = 1`);
- Lesson 07, Step 2's chequered floor, which coloured squares by the evenness of `cell.x + cell.y`.

Nothing new, but a new mesh. No lines are given: each check that fails says what is
usually behind it, and a hint and the answer wait if you are stuck.

@practice
**Paint `shadertool`'s low sphere as a chequerboard of its tiles, from `gl_PrimitiveID` alone.** The mesh is
`geometry sphere-low`, made ring by ring; a tile is one four-cornered patch of it, and a tile's sector is how far round
its ring it is:

- 6 rings, from the top pole (+y) down, ring 0 first;
- 12 tiles round each ring, sector 0 first, starting at +x and going round towards +z;
- each tile two triangles, one after the other, as each face of the cube is (Step 3). So ring 0 is triangles 0 to
  23, ring 1 is 24 to 47, and so on: 144 in all.

The rules:

- A tile is white, rgb(1.0, 1.0, 1.0), when its ring number plus its sector number is even, and red,
  rgb(0.9, 0.2, 0.2), when it is odd. Ring 0, sector 0 is white, and every step round or down changes the colour.
- Both triangles of a tile have the tile's colour.
- The colour comes from `gl_PrimitiveID` and nothing else: like Step 7's shader, this one declares only its output.
- No branch: no `if`, and a `?:` can compile to one too.

The checks draw it 256 by 256 at time 1.9635, the camera looking at the middle of sector 1 from a little above. They try:

- **a white tile and a red one**, side by side round ring 1, and a second red one, below the white one, in ring 2;
- **the second triangle** of the white tile and of the red one, as well as the first;
- **a tile next to the pole**: a tile of ring 0 has its two top corners at the pole, one point, and its first
  triangle uses both, so it has no area and never shows. It is numbered all the same. Vulkan counts every triangle a
  draw lists, in the order the index buffer lists them, whether or not it covers a pixel, the same on every GPU (the
  specification's rule for `gl_PrimitiveID`, Step 3);
- **the two halves**: sectors 0 and 2 sit either side of sector 1, with the same colours ring by ring. So the left and
  right halves of the picture are equally bright, and the whole picture is as bright as a ball half white, half red;

@image 08-ball.png What the checks expect, as the answer draws it on the course's GPU: rings 0 to 4 show, with sectors 11 to 3 in rings 1 to 3, 0 to 2 in ring 4, and 10 to 4 round the pole.

Run, from the course folder, and to look at it yourself:

```
shadertool.bat --file ball.frag --check shader-specs/lesson08-ball.spec --verbose
shadertool.bat --file ball.frag --geometry sphere-low --time 1.9635 --headless --out ball.png --size 256 256
```

**Done when** all 11 checks pass, the two on the compiled shader included. The check pixels were chosen on the
course's software GPU (Going deeper says why each sits well inside its triangle).
@hint
Work from the triangle out, one number at a time. The cube's face was the triangle's number divided by 2, because a face
is two triangles: a tile is the same. Then the tiles are counted like the words on a page, 12 to a line: which line is
a tile on, and how far along it? Step 8 split one number into "which" and "which of" with `/` and `%`. A chequerboard
changes colour at every step across and at every step down, as Lesson 07, Step 2's floor did with `cell.x + cell.y`:
what number goes up by one at each of those steps here? Its
evenness, 0 or 1, is the colour, and Step 8 turned a 0 or 1 into a strength with arithmetic, not an `if`.
@answer
The tile is the triangle's number divided by 2, in whole numbers, as the cube's face was. Its ring is how many whole
rings of 12 come before it, `/ 12`, and its sector what is left over, `% 12`. One step round adds 1 to the sector, one
step down adds 1 to the ring, so their sum goes up by one at every step, and its evenness is the chequer. Turned into a
float, it is exactly 0 or 1, and `mix` takes it from white to red with no branch:

```
#version 450

layout(location = 0) out vec4 out_color;

void main()
{
    int tile = gl_PrimitiveID / 2;              // two triangles to a tile, as two to a face on the cube
    int ring = tile / 12;                       // twelve tiles to a ring, counted from the top
    int sector = tile % 12;                     // which of the twelve, around the ring
    float odd = float((ring + sector) % 2);     // 0 or 1, changing at every step across or down
    vec3 white = vec3(1.0, 1.0, 1.0);           // ring 0, sector 0, and every tile an even number of steps from it
    vec3 red = vec3(0.9, 0.2, 0.2);             // the tiles in between
    out_color = vec4(mix(white, red, odd), 1.0);
}
```

The mistakes the checks were measured against, each made in this answer alone (the maintainer's
`turn/variants.py` and `turn/variants.out`, not in your copy):

- **no `/ 2`**, the triangle's number taken as the tile's: the two triangles of a tile differ, and the pattern is
  lost (7 of 11 pass). **`gl_PrimitiveID % 2`** as the colour does the same: every tile half white, half red (7 of 11).
- **the sector alone** gives stripes from pole to pole, **the ring alone** bands round the sphere (8 and 6 of 11).
- **13 to a ring**, from the 13 vertices round each ring of the mesh (the first and last are at the same place, the
  seam): 8 of 11. **`/ 6` and `% 6`**, the six rings mistaken for the row length: 7 of 11.
- **the ring or the sector from the triangle's number**, `gl_PrimitiveID / 12` or `% 12`, not the tile's: 7 and 9 of
  11.
- **floats with the halves kept**, `float(gl_PrimitiveID) / 2.0`: every second triangle's sum has a half in it, 0.5 or
  1.5. At 0.5 the triangle is pink, half way from white to red (pixel (124, 100) is rgb(242, 153, 153)). At 1.5 `mix`
  goes past red and leaves no green (pixel (121, 139) is rgb(217, 0, 0)). 5 of 11 pass.
- **an `if`** around the colour fails only the branch-free check (10 of 11). **A `?:`** may or may not. That is up to
  the compiler, glslang, which `shadertool` runs, not to the GPU. The version here, glslang 16.4.0, writes a branch
  when a side is built in place, as in `odd > 0.5 ? vec4(red, 1.0) : vec4(white, 1.0)` (10 of 11). Between two plain
  variables it writes a choice with no branch, `OpSelect`, as in `vec4(odd > 0.5 ? red : white, 1.0)`, which passes
  all 11 (Lesson 12, Step 5 shows the plain case). Another glslang version may choose differently.
- **the colours swapped**: red where white belongs (5 of 11).
@end

# Going deeper

@details Why the checks keep away from edges
Each check pixel has every pixel within three of it the same colour in the picture `shadertool` draws here. It
draws on Windows 11, on Mesa's software GPU, lavapipe (`llvmpipe (LLVM 21.1.7, 256 bits)`, Mesa 25.2.8, Vulkan
1.4.318), with validation layer 1.4.357. Nothing on this page was drawn on a hardware GPU. Another GPU may place an edge a pixel
differently; a check on the edge itself would then fail for the wrong reason. A test that reads pixels back reads them
away from edges, or it tests the rasteriser instead of the shader. For the same reason Step 10's checks compare each
half's mean brightness, not pixel with pixel: an edge placed a fraction of a pixel differently would flip single
pixels. The answer, with the whole picture moved right by 1/512, 1/256, 1/64 or 1/2 of a pixel, still passes all 11
(measured).
@end

@details gl_PrimitiveID in a buffer of triangle data
The number does more than colour a debug [[view]]: it can index a buffer with one entry per triangle, a material number,
say. A visibility buffer (Lesson 95) stores, for every pixel, which triangle covered it, and shades later from that.
@end

# Where this shows up next

- [Lesson 09](lesson:9) builds lighting from the surface's normal and `dot`.
- [Lesson 12](lesson:12) is what an `if` on a value like `gl_FrontFacing` costs when neighbouring pixels disagree.
- [Lesson 21](lesson:21) writes the pipeline builder's `SetCullMode` and `SetFrontFace`.
