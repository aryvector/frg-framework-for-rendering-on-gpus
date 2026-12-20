lesson: 27
title: Texture coordinates and addressing
emoji: 🧭
kind: Shader
time: about an hour and a half: fifteen minutes of warm-up, forty of reading with measurements, then six questions and one shader of your own.

# Warm-up

One fixit from Lesson 26, about fifteen minutes. A colleague's thumbnail bake gives back every pixel and still makes the
validation layer object: before you change anything, read their barrier's source half against Lesson 26's table.

@fixit 26a

# Before you start

@outcome
A texture coordinate is a fraction of the image, and the GPU turns it into a texel number with one `floor`. This lesson
measures where (0, 0) is, and what each of the five address modes does with a coordinate outside 0 to 1. It also
measures two places where addressing bites inside that range: the edge of a picture read by a full-screen pass, and the
edge of an atlas. Then you do the GPU's job by hand, with no lines given. Your shader reads every texel by number,
wraps it pixel for pixel as a sampler with `REPEAT` across and `MIRRORED_REPEAT` down would, and scrolls. It must
pass the sixteen checks in `shader-specs/lesson27.spec` and the four in `shader-specs/lesson27-far.spec`.

**Time:** about an hour and a half. Fifteen minutes of warm-up, forty of reading with measurements, then six questions
and one shader of your own, with no lines given.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A coordinate is a fraction of the image {background}

Four words from earlier lessons come first, because every line of this one uses them.

- An *image* is Vulkan's object for a picture: a grid of texels, with a width, a height and a format that says what
  one texel's bytes mean. It has no memory of its own: device memory is bound to it (Lesson 26, Step 1).
- A *texel* is one element of an image, as a pixel is one element of the screen (Lesson 26, Step 1). An image 8 wide
  and 8 high has 64 texels, numbered by column i, from 0 at the left, and row j, from 0 at the top.
- A *sampler* is a small object that says how a shader reads an image: which filter, and what happens past the edge
  (Lesson 26, Step 10). It holds no image data.
- A *texture* is an image a shader reads, through a sampler (Lesson 07, Step 4 said this lesson starts them). In GLSL
  it is `uniform sampler2D u_tex`, and `texture(u_tex, uv)` reads it at `uv`.

A shader asks for a texel with a coordinate from 0 to 1 on each axis, whatever the image's size. `uv = (0.5, 0.5)` is
the middle of an 8 by 8 image and of a 4096 by 4096 one. Swap a texture for a bigger one and no coordinate changes,
which is the whole point. The code calls the two numbers `uv`; Vulkan's specification calls them (s, t), and so does
this lesson where the difference matters.

To find the texel, the GPU multiplies by the size. With *nearest filtering* the sampler then takes the one texel the
coordinate lies in. That is a floor (`floor(x)`, the whole number at or below x, Lesson 07, Step 2). On an image 8
texels wide, the column is `floor(s * 8)`, so s = 0.3 gives 2.4 and column 2. Texel i therefore covers s from i/8 up
to (i + 1)/8, and its
{{texel centre|texel-centre|texel centre,texel centres,centre of a texel|The middle of a texel in texture coordinates: (i + 0.5) / size on each axis, where a linear filter reads that texel alone.}}
is at (i + 0.5)/8:

@figure coords

Every measurement in this lesson uses one texture, `shader-specs/texels.png`, 8 by 8. Each colour says which texel it
came from: the texel in column i, row j is rgb(16 + 32 i, 16 + 32 j, 96). Red counts columns and green counts
rows, so texel (3, 0) is rgb(112, 16, 96). Each measurement was made with `shadertool` on the course's software GPU,
Mesa's lavapipe on Windows 11, `llvmpipe (LLVM 21.1.7, 256 bits)` (Lesson 02, Step 5), and is in
`lessons/renders/27/make.out`. Sampled with nearest filtering at s = 0/8, 1/8, ... 8/8 exactly, the edges themselves:

@terminal renders/make.out 14-16

At s = 8/8, the right edge of the image, there is no texel on the right, and the two runs differ: that is the address
mode, Step 4.

@details Deeper: a coordinate aimed at an edge
These coordinates were exact fractions, worked out in the shader. A coordinate that comes from a vertex is blended
across a triangle in floating point (Lesson 03, Step 4). So a value meant to be exactly 3/8 may arrive a hair below it,
and land in texel 2 on one GPU and texel 3 on another. That is practical advice rather than a rule of Vulkan's: code
that must read one exact texel does not aim at an edge; it aims at a centre, or reads by number (Step 6).
@end

@details Deeper: how the measurements were made
Three of the maintainer's scripts (not in your copy) made every number on this page: `measure27.py`, whose output is
`make.out`; `claims.py`, whose output is `claims.out`; and `turn/variants.py`, behind Step 12's counts. Every picture
`measure27.py` and `turn/variants.py` read was drawn with `shadertool --strict`, which fails on any message from the
validation layer (Step 6), or with `--check`, which then adds a failed check of its own. No run had a message. The last line of
`make.out` and of `turn/variants.out` names the layer that ran: 1.4.357. `claims.py` draws nothing: it asks
`vulkaninfo`, reads `shadertool`'s source and compiles the answer.
@end

## Step 2 · Texel centres, and the edge of the picture {background}

*Linear filtering*, a sampler's other filter, does not take one texel: it reads the two nearest centres on each axis
and blends them by distance (Lesson 28 is filtering in full). At a centre it reads that texel alone; at an edge between
two texels it reads the two either side, half and half. On the red channel of row 0:

@terminal renders/make.out 17-21

Now take s = 0, the left edge of the image. The texel to its right is column 0; the texel to its left is column -1,
which does not exist, so the address mode decides what it is. Step 4 has all five; two are enough here. *Repeat* makes
column -1 the far side's column 7; *clamp to edge* makes it column 0 again:

@figure seam

@terminal renders/make.out 22-23

Column -1 is read not only at s = 0 but at every s below the first texel's centre, 0.5/8: at s = 0.25/8 it takes a
quarter of the blend. This is how addressing bites inside 0 to 1. A *full-screen pass* is one draw that covers the whole
picture and reads, at each pixel, a picture an earlier draw made. Sampled at pixel centres, with the picture and the
texture the same size, it never goes left of the first texel's centre, where linear reads column 0 alone. A blur that
reads one pixel to the left, a distortion or an enlarged copy does go left of it, and there linear blends in column -1. So
a sampler for reading an earlier pass's picture is set to clamp to edge.

@details Deeper: how finely the blend is weighted
The blend's weights are kept to the device's `subTexelPrecisionBits`, 8 on the course's GPU (`vulkaninfo`, kept in
`lessons/renders/27/claims.out`). Vulkan's specification: "Sub-texel values calculated during image sampling will snap
to these [[locations]] when generating the filtered results." 2^8 = 256 steps between two centres.
@end

## Step 3 · Where (0, 0) is {background}

The first texel in an image's memory is texel (0, 0). A PNG stores its top row first, and `shadertool` copies it in as
it is stored, so texel row 0 is the top of the picture as it was painted. In `shadertool`'s full-screen mode, `v_uv`
runs from (0, 0) at the top-left corner of the picture to (1, 1) at the bottom right (its vertex shader,
`default_quad.vert`, writes it so: `shadertool --dump-defaults DIR` writes that file out).
Drawn with `texture(u_tex, v_uv)`, and again with t turned round, `1.0 - v_uv.y`:

@terminal renders/make.out 1-7

So t = 0 reads the first row in memory, which here is the top of the picture. OpenGL, too, reads the first row in
memory at t = 0, but calls that row the bottom of the picture. So an OpenGL program loads a picture bottom row first,
and coordinates made for OpenGL have t = 0 at the bottom. A common file format for 3D models, glTF, has it the Vulkan
way round.

@figure origin

A model whose coordinates were made for one convention, drawn with the other, has its texture upside down, though its
shape is right. The fix is t = 1 − t, once, where the model is loaded, not in a shader. `1.0 - uv.y` in a shader makes
this model right and every model made the other way wrong. But whoever loads the file knows its convention, so every
shader after the loader sees one, Vulkan's.

@details Deeper: what OpenGL and glTF say
OpenGL's reference page for `glTexImage2D`: "The first element corresponds to the lower left corner of the texture
image." The glTF 2.0 specification: "The origin of the texture coordinates (0, 0) corresponds to the upper left corner
of a texture image."
@end

## Step 4 · Past the edge: five address modes {background}

A coordinate outside 0 to 1 is not an error. The sampler's
{{address mode|address-mode|address mode,address modes,wrap mode|What a sampler does with a texel number outside the image, set per axis: repeat, mirror, clamp to the edge texel, or return a border colour.}},
one per axis (U across, V down, W in depth for a 3D image), says which texel it means. Vulkan's specification applies
it to the texel number i, after the floor, with the image's size n:

| Mode | i becomes |
|---|---|
| `REPEAT` | i mod n |
| `MIRRORED_REPEAT` | (n - 1) - mirror((i mod 2n) - n) |
| `CLAMP_TO_EDGE` | clamp(i, 0, n - 1) |
| `CLAMP_TO_BORDER` | clamp(i, -1, n), and -1 or n is the border colour |
| `MIRROR_CLAMP_TO_EDGE` | clamp(mirror(i), 0, n - 1) |

Two words in it are new.

- i mod n is the remainder of i divided by n, Lesson 07, Step 2's `mod` on whole numbers. Here it is a
  mathematician's mod: always 0 to n - 1, even for a negative i. -1 mod 8 is 7, because -1 = 8 × (-1) + 7.
- mirror(a) is a for a of 0 or more, and -(1 + a) below: -1 becomes 0, -2 becomes 1, and so on, the texels counted
  back from the edge.

`clamp(x, lo, hi)` is Lesson 03, Step 8's: x held between lo and hi. Drawn from s = -1 to 2, 24 texel widths, with each
mode on both axes, the column read every 10 pixels:

@terminal renders/make.out 8-13

@figure modes

Repeat tiles the image. Mirrored repeat tiles it turned round every other time, so neighbouring copies meet edge to
the same edge, and a texture that does not tile cleanly shows no seam (it shows a [[reflection]] instead). Clamp to
edge holds the outermost texel, which is what anything that must not wrap wants:

- a decal (a picture stuck onto a [[surface]], like a sticker);
- a gradient ramp (a strip of colours a shader picks one from by a number from 0 to 1);
- a picture on a sign.

Clamp to border returns a fixed colour. Mirror clamp to edge mirrors once and then clamps. The framework's
`AddressMode` (Lesson 26, Step 22) has the first four.

A clamp-to-edge texture where repeat was meant smears its edge row across the rest of the [[surface]]: it reads as a
stretching bug, not an addressing one. This lesson's task (Step 9) drawn with clamp to edge on both axes shows
that:

@image 27-clamp.png The task's nine copies, clamped on both axes: the middle copy is right, and outside it the edge texels are smeared to the picture's edges.

@details Deeper: the border colours, and why the framework has four modes
Clamp to border's colour is chosen from six: transparent black, opaque black or opaque white, each as floats or as
integers. An extension (Lesson 05, Step 3: an optional piece of Vulkan asked for by name), `VK_EXT_custom_border_color`,
allows any colour. Mirror clamp to edge is core since Vulkan 1.2, but behind the `samplerMirrorClampToEdge` feature, an
optional ability the program must switch on when it makes the device. The older extension
`VK_KHR_sampler_mirror_clamp_to_edge` allows it as well (VUID-VkSamplerCreateInfo-addressModeU-01079). So the
framework's `AddressMode` leaves it out.
@end

## Step 5 · Choosing per axis {background}

The three axes are independent: a sampler can repeat across and clamp down. Your framework sets them with
`SamplerBuilder::SetAddressModes(u, v, w)`, or all three with `SetAddressMode` (the builder Lesson 26, Step 22
writes). A few common pairs:

| Texture | U | V | Why |
|---|---|---|---|
| a brick wall | repeat | repeat | tiles in both directions |
| a [[fence]], a strip of road | repeat | clamp to edge | tiles along its length, must not wrap across |
| a decal, a label | clamp to edge, or to border | the same | one copy, nothing beyond it |
| a mirrored floor pattern | mirrored repeat | mirrored repeat | each tile meets its neighbour edge to edge |

@details Deeper: the border colour of a shadow map
A sampler that compares (a shadow map's: Lesson 26, Step 10's comparison, the field `compareEnable` of `SamplerDesc`
in `Resources/Sampler.hpp`) compares each lookup against a reference value instead of returning the texel. With clamp to border, a lookup outside the map compares against the
border's value, so the border decides whether everything outside the shadow map is lit or in shadow. `SamplerDesc`'s
border starts at transparent black.
@end

## Step 6 · Reading a texel by number {background}

`texelFetch(u_tex, ivec2(i, j), 0)` reads texel (i, j) of mip level 0: integer coordinates, no filter, and no address
mode, because nothing about it goes through the sampler. An `ivec2` holds two `int`s (Lesson 14, Step 8). Mip level 0
is the image's full-size picture; an image can also hold halved copies, its mip levels (Lesson 26, Step 1), which
Lesson 29 reads. `textureSize(u_tex, 0)` gives the size of level 0 in texels, here:

@terminal renders/make.out 30-30

With no address mode, a number outside the image is yours to prevent. Vulkan's specification calls such a number out
of bounds, and says an application must not read there; this lesson calls the texel it names an *invalid texel*. The
course's GPU, asked for columns -1 and 8 anyway:

@terminal renders/make.out 31-36

Zeros, and the validation layer said nothing: the layer of Lesson 10, Step 5, which checks every call against the
specification's rules (`shadertool --strict`, which fails on any message it reports, exited 0). Its silence shows
nothing here: a texel number the shader works out is in no call. Vulkan does not promise those zeros either: on
another GPU, the same read may return another texture's texels, or anything. So every `texelFetch` in this lesson's
task is given a number already inside the image.

@details Deeper: what Vulkan says, and when the zeros are promised
Vulkan-Docs 1.4.357, "Shader Out-of-Bounds Memory Access": "Applications must not execute operations that would
access out of bounds memory [[locations]] unless some form of bounds checking is enabled or behavior is otherwise
explicitly defined". The older text, Vulkan 1.3.275, called the texel such a number names an invalid texel. It said
"The value returned by a read of an invalid texel is undefined, unless that read operation is from a buffer resource
and the robustBufferAccess feature is enabled."

Vulkan promises zeros only when robust image access is enabled: for the whole device, by its `robustImageAccess` or
`robustImageAccess2` feature, or for one pipeline, by `VkPipelineRobustnessCreateInfo`. Then, Vulkan-Docs 1.4.357
says, "fetches from images outside of the checked dimensions will return zero values". The course's GPU has both
features (`vulkaninfo`), and no line of `shadertool`'s source names any robustness, both kept in
`lessons/renders/27/claims.out`: the zeros above are this GPU's own choice.
@end

## Step 7 · % with a negative number {background}

Wrapping by hand needs i mod n for a negative i: column -1 must become column 7. GLSL's `%` (Lesson 08, Step 2: the
remainder after dividing, `5 % 4` is 1) does not promise that. GLSL 4.50, section 5.9, on `%`: "If both operands are
non-negative, then the remainder is non-negative. Results are undefined if one or both operands are negative."
Vulkan says the same of the instruction it compiles to (Deeper, below). What the course's compiler and GPU give anyway:

@terminal renders/make.out 24-29

@terminal renders/make.out 37-39

glslang, the GLSL compiler of Lesson 02, makes `OpSMod` of a `%` on `int`: the SPIR-V instruction for a signed
remainder (SPIR-V is the compiled form of a shader, Lesson 02, Step 6). On the course's GPU, -1 % 8 came out as 7,
the answer wanted, so on this GPU no picture can show a signed `%`. That is one GPU's answer to a question the
specifications leave open: on another, the same shader may give -1, or anything. So no `%` in this lesson's shader is
ever handed a negative number, and every `%` in it is on unsigned values. A check can still see a signed `%` in the
compiled shader. A `%` on `int` becomes `OpSMod` even when both its numbers are 0 or more, so the rule a check can test
is "no `OpSMod`".

@details Need a reminder? uint
GLSL's `uint` is a 32-bit whole number with no sign: 0 to 4,294,967,295, written with a `u` (`5u`). Since neither
side of a `%` between two `uint`s can be negative, that `%` is defined on every GPU; glslang compiles it to `OpUMod`.
@end

The rule for i mod n, in words, for a texel number i and a size n:

- take r, the remainder of |i| (the distance of i from 0, `abs(i)` in GLSL) divided by n, worked on unsigned values:
  both are 0 or more, so the remainder is defined on every GPU;
- for an i of 0 or more, i mod n is r;
- for a negative i, it is counted back from n: n - r, except that a remainder of 0 stays 0.

Worked for n = 8: -1 gives r = 1 and 8 - 1 = 7; -8 gives r = 0, and stays 0; -9 gives r = 1 and 7, as -1 does. The
row "Repeat" in the measurement above is this rule: the same as the plain `%` on this GPU, and defined on every GPU.

The lesson wraps texel numbers as integers, not with the float `mod` of Lesson 07, Step 2: integer arithmetic is
exact, and Vulkan allows the float `mod` to be approximate (Deeper).

@details Deeper: Vulkan on OpSMod, and on the float mod
Vulkan-Docs 1.4.357: if "either operand to `OpSRem` and `OpSMod` instructions is negative the result is poison", a
value that means nothing, unless the device enables the `maintenance8` feature, which `shadertool` does not. `OpSRem` is
SPIR-V's other signed remainder. Vulkan 1.3.275 called the same result undefined.

The float `mod(x, y)` is x - y × floor(x / y), never negative for a positive y in exact arithmetic. glslang makes
`OpFMod` of it (make.out above). Vulkan-Docs 1.4.357's precision table gives `OpFMod` as
"Inherited from x - y × floor(x/y)". It adds: "The OpFRem and OpFMod instructions use cheap approximations of
remainder, and the error can be large due to the discontinuity in trunc() and floor(). This can produce mathematically
unexpected results in some cases, such as FMod(x,x) computing x rather than 0, and can also cause the result to have a
different sign than the infinitely precise result." GLSL 4.60.8 has the same note on `mod` (section 8.3); GLSL 4.50,
this shader's version, has none.

The passages quoted on this page are in `lessons/renders/27/quotes.excerpt.txt`.
@end

## Step 8 · Seams and atlases {background}

An {{atlas|atlas|atlas,atlases,texture atlas|One texture holding many smaller images side by side, each addressed by its own rectangle of coordinates.}}
puts several images into one texture, each addressed by its own rectangle of coordinates: a scale and an offset. With
linear filtering, a sample at one image's edge reads its neighbour's texels as well (the edge at 4/8 in Step 2 gave red 128, half column 3
and half column 4):

@figure atlas

The usual fixes are content decisions, not shader ones: the figure's inset of half a texel, and a border of repeated
edge texels around each image. The border is wider when mipmaps (Lesson 29) shrink the images into each other. Where
the images are all one size, an image with several array layers (Lesson 18, Step 5: several same-sized pictures held
in one image; Lesson 26, Step 8 makes one) holds each in a [[layer]]. A [[layer]] has no neighbours to bleed into: its
edges are its own, and the address mode applies to them.

@details Deeper: seams, where the coordinates are cut
Texture coordinates are made by people, not worked out: an artist cuts the model's [[surface]] along chosen edges and
lays it flat in the image. Along a cut, two triangles that meet in the model are apart in the image, so a corner on
the cut needs two coordinates, and one vertex with one position becomes two vertices. A cube with a separate square of
the texture on each face has 6 faces of 4 corners: 24 vertices for 8 positions. Lesson 33 shows what else differs
across such a cut.
@end

# Part 2 · Where the code goes

## Step 9 · The task {background}

**Draw the texture three times across and three times down, as a sampler with `REPEAT` across and `MIRRORED_REPEAT`
down would draw it, but read every texel yourself with `texelFetch`; and let the picture scroll by `u_time`.** The
coordinate is `v_uv` × 3 − 1 − `u_time` on both axes. At time 0 it runs from -1 to 2, so the middle third of the
picture is the texture once. Every second it [[moves]] one copy on:

@figure task

There are two sets of checks, both drawn at 240 by 240. The first, `shader-specs/lesson27.spec`, draws at time 0 with
`texels.png`, 8 by 8. The second, `shader-specs/lesson27-far.spec`, draws
three copies on, at time 3, with `texels-6x4.png`: 6 texels wide and 4 high, with the same colour rule. There the texel
numbers run as far as -24, which the first set never reaches. The colours both expect are what the GPU's own sampler
gives with `REPEAT` across and `MIRRORED_REPEAT` down. The sampler the checks bind clamps instead, so a shader that
reads through it draws another picture. Step 12 lists what the checks test.

Start a file of your own with the declarations this lesson's measurements used:

```
#version 450
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(set = 0, binding = 0) uniform sampler2D u_tex;

layout(push_constant) uniform PC
{
    mat4  u_mvp;
    vec4  u_camera;
    vec4  u_light;
    vec2  u_resolution;
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;
```

`v_uv` is `shadertool`'s coordinate at location 0 (Step 3). `u_tex` is the texture `shadertool` binds at set 0,
binding 0: a descriptor (Lesson 17, Step 7). That is a small record that tells a shader where one resource is, found
by a set number and a binding number. Lessons 30 and 31 build descriptors. `u_time` comes in
Lesson 04, Step 1's push-constant block, the small block of numbers `shadertool` hands to each draw. The shader finds each member by the
byte it starts at, not by its name. So it declares the members in order up to the last one it reads, here `u_time`;
the one after it, `u_frame`, could be left out. This block keeps it, as Lesson 04 does, so every shader starts from
the same block. The names are yours to choose; the members' types and order are `shadertool`'s.

# Part 3 · Work it out

From here this lesson gives no lines. It gives the wrap whole, asks you to work it with numbers first, then asks for
the shader. A hint and the answer wait behind each question and the task.

## Step 10 · The wrap, whole {background}

Steps 1, 4, 6 and 7 each gave one piece. Put together, one pixel of the task's picture takes four [[moves]] on each
axis, the block's lines in order: the coordinate, the texel number, the wrap and the fetch. Only the wrap differs
between the axes, so it has a line for each:

```
uv      = v_uv × 3 − 1 − u_time                the coordinate (Step 9)
i       = floor(uv × n)                        the texel number it lies in, before any wrap
across:   i mod n                              repeat
down:     (n − 1) − mirror((i mod 2n) − n)     mirrored repeat
colour  = the texel at the two wrapped numbers, read by number
```

| Symbol | What it is | In this task |
|---|---|---|
| `v_uv` | the coordinate `shadertool` sends in its full-screen mode | 0 to 1, (0, 0) at the top left (Step 3) |
| `u_time` | the time, in seconds, from the push constants | 0 for the first checks, 3 for the second |
| uv | the coordinate the picture is drawn with | at time 0, nine copies, the middle one 0 to 1 (Step 9's figure) |
| n | the texture's size on that axis | 8 by 8 for the first checks, 6 by 4 for the second |
| i | a texel number before wrapping | −8 to 15 at time 0 |
| i mod n | the mathematician's mod: 0 to n − 1, for a negative i too | −1 mod 8 is 7 |
| mirror(a) | a for a of 0 or more, −(1 + a) below: counted back from the edge | mirror(−1) is 0, mirror(−8) is 7 |

What each part does to the picture:

- **`× 3 − 1`** makes three copies each way. Without it, `v_uv` would draw the texture once and no wrap would ever
  happen.
- **`− u_time`** scrolls the picture one whole copy a second, on both axes. A shift of one copy leaves repeat's
  picture as it was and turns mirrored repeat's upside down, because mirrored repeat comes round again only every two
  copies. So at time 3 the middle of the picture is upside down against time 0. The scroll also takes the texel
  numbers as far from 0 as the time goes, which is where a wrap that is right only near the middle copy goes wrong.
- **`× n`** turns a fraction of the image into texels (Step 1). The size comes from the texture, the width for the
  column and the height for the row, so the shader is right for any texture. On `texels.png`, 8 by 8, a hard-coded 8
  or the two sizes swapped draw the right picture: that is why the second checks use a texture 6 by 4.
- **`floor`** is Step 1's rule: texel i covers i/n up to (i + 1)/n. The left and top copies have negative coordinates,
  and there `floor` and a conversion to `int` differ. `int()` rounds towards zero (Lesson 14, Step 8), so −0.45 becomes
  0, not −1, and every texel of those copies is read one texel late.
- **i mod n, across**, is repeat (Step 4), on the texel number after the floor, as Vulkan's specification does it, and
  as integers (Step 7). It must give 0 to n − 1 for any negative i, however far from 0: Step 7's rule. A remainder of 0
  stays 0: −8 is column 0, not 8, which is outside the image.
- **mirrored repeat, down**, is Step 4's formula, in three parts, drawn below the list. First i mod 2n, the same
  repeat with 2n, because a mirrored image repeats every two copies, 16 texels here. Less n, so the copy to mirror is
  the negative half. mirror counts back from the edge. And (n − 1) less that turns the result round, so that i from 0
  to 7, the middle copy, gives i itself. The middle copy is the texture as it is, and the two above and below are its
  mirror images.
- **Each axis on its own** (Step 5): across has one rule and down the other, and a pixel in a corner copy takes both.
- **Read by number**: `texelFetch` has no address mode (Step 6), so the wrap is yours and nothing else's, and it must
  hand `texelFetch` numbers inside the image. With both wraps right, every number is inside, and nothing needs a clamp
  at the end. A clamp there would only hide a mistake in a wrap. Without one, the mistake reads an invalid texel and a
  check sees a wrong colour.

Mirrored repeat, part by part, for n = 8:

@figure mirror

@details Deeper: the one int no wrap here can take
−2147483648, the lowest `int`, has no `abs` that is an `int`: 2147483648 is one more than the largest. No texel number
comes near it.
@end

## Step 11 · Work it with numbers {think}

Each answer is a number. Type it and press Check; the page keeps nothing. Work each one on paper first. The picture is
240 by 240 (Step 9), pixel x's centre is at x + 0.5, so `v_uv` there is (x + 0.5) / 240, and uv is `v_uv` × 3 − 1 −
`u_time`. The first four questions are in the second checks' scene: time 3, and `texels-6x4.png`, 6 texels wide and 4
high.

@question 5 0.1
**A column three copies on.** At time 3, on the texture 6 wide, which texel column does pixel (233, 229) read, across,
where the rule is repeat?
@hint
First uv: (233.5 / 240) × 3 − 1 − 3. Then times the width, then the floor, then Step 7's rule for a negative number.
@worked
uv = 2.91875 − 4 = −1.08125; × 6 = −6.4875; floor = −7. Repeat: |−7| = 7, the remainder of 7 divided by 6 is 1, and
counted back, 6 − 1 = 5. That is column 5, red 16 + 32 × 5 = 176, the second checks' pixel "On a texture 6 by 4,
columns wrap by the width and rows by the height". With `int()` in place of `floor`, −6.4875 becomes −6 and the
column is 0. Without counting back, 1. With a hard-coded 8, uv × 8 = −8.65, floor −9, and −9 mod 8 is column 7,
outside a texture 6 wide. With the two sizes swapped, the column wraps by 4: 1 (and the row, −5, by 6: row 4, outside
a texture 4 high, so the pixel is black). A wrap that adds n once gives −1, outside the image.
@end

@question 0 0.1
**Four copies to the left.** At time 3, on the same texture, which column does pixel (6, 229) read?
@hint
The same [[moves]]: (6.5 / 240) × 3 − 1 − 3, times 6, floor, then i mod 6. Watch the remainder.
@worked
uv = −3.91875; × 6 = −23.5125; floor = −24. The remainder of 24 divided by 6 is 0, and a remainder of 0 stays 0:
column 0, the second checks' pixel "Four copies to the left, column −24 is column 0". Three wrong answers meet here.
A wrap that adds n once gives −24 + 6 = −18, outside the image. A rule that counts back from n without first asking
whether the remainder is 0 gives 6 − 0 = 6, one past the last column. And `int()` gives −23, whose remainder is 5,
counted back to column 1. (A hard-coded 8 and a picture without the scroll also give column 0 here, but not the
right row, so this pixel still catches both. A hard-coded 8 reads row 6, outside the image, and without the scroll the
row is 0.)
@end

@question 1 0.1
**The middle of the picture, three copies on.** At time 3, on the texture 4 high, which texel row does pixel
(125, 125) read, down, where the rule is mirrored repeat?
@hint
(125.5 / 240) × 3 − 1 − 3, times the height, then the floor: the row before wrapping. Then Step 10's three parts:
mod 2n, less n; mirror; n − 1 less that.
@worked
uv = −2.43125; × 4 = −9.725; floor = −10. −10 mod 8 = 6, less 4 is a = 2; mirror(2) = 2; (4 − 1) − 2 = 1. Row 1,
green 48: the second checks' pixel "Three copies on, the middle of the picture is upside down", rgb(112, 48, 96). At
time 0 the same pixel reads row 2: three copies is an odd number, so the copy here is upside down, 3 − 2 = 1. Row 2 is
also what repeat gives (−10 mod 4), what the mirror without its turn round gives, and what a shader without the
scroll gives. `int()` gives −9 and row 0. A mirror written for one copy each side gives 9, outside the image.
@end

@question 16 1
**The top of the picture, three copies on.** What green, from 0 to 255, does pixel (233, 9) store at time 3?
@hint
(9.5 / 240) × 3 − 1 − 3, times 4, floor: the row. Its mirrored repeat, then the colour rule: green is 16 + 32 × row.
@worked
uv = −3.88125; × 4 = −15.525; floor = −16. −16 mod 8 = 0, less 4 is a = −4; mirror(−4) = −(1 − 4) = 3;
3 − 3 = 0. Row 0, green 16: the second checks' pixel "Four copies up, row −16 is row 0", rgb(176, 16, 96). A mirror
written for one copy each side gives −(1 − 16) = 15, outside the image: black, green 0. `int()` gives −15 and row 1,
green 48. The mirror not turned round gives row 3, green 112, and so do the two sizes swapped.
@end

@question 7 0.1
**Further still.** What is i mod 8 for i = −17, the way the wrap must work it?
@hint
−17 = 8 × (−3) + 7. Or: the remainder of 17 divided by 8, then counted back from 8.
@worked
The remainder of 17 divided by 8 is 1, and 8 − 1 = 7. A wrap written as "i + n for a negative i" gives −9 there,
outside the image; a remainder that keeps the sign, as C's does, gives −1; the remainder of |i| alone gives 1. Step
13 shows the wrap "i + n" measured: it passes all of the first checks, where no texel number is below −8, and fails
all of the second.
@end

@question 7 0.1
**And the mirror, further out.** What is the mirrored repeat of i = 24, with n = 8?
@hint
24 mod 16, less 8; mirror; 7 less that.
@worked
24 mod 16 = 8, less 8 is 0; mirror(0) = 0; 7 − 0 = 7: row 24 is the last row, as row 8 is, two copies on. A mirror
written for one copy each side only ("−(1 + i) below 0, 2n − 1 − i from n up") gives 2 × 8 − 1 − 24 = −9, outside
the image (Step 13). Repeat would give 0. (Clamping happens to give 7 here too; at 25 it gives 7 again, where the
mirror gives 6.)
@end

## Step 12 · Your shader {think}

@practice
**Draw the texture three times across and three times down, wrapped as `REPEAT` across and `MIRRORED_REPEAT` down,
reading every texel yourself with `texelFetch`, and scrolling by `u_time`.** Step 10's wrap, whole. Start from Step 9's
declarations; the rest is yours: the two wraps, and `main`. The rules:

- the coordinate is `v_uv` × 3 − 1 − `u_time` on each axis;
- the size comes from `textureSize(u_tex, 0)`, the width for the column and the height for the row;
- the texel number is the floor of the coordinate times the size, wrapped after the floor, as a whole number;
- across is repeat, down is mirrored repeat, by the specification's formulas (Step 4), each right for every texel
  number, however far from 0;
- every `%` is on unsigned values (Step 7);
- every texel is read with `texelFetch`, at numbers already inside the image;
- nothing reads through the sampler: not `texture()`, nor `textureLod()` (`texture()` at a mip level you choose).
  Not `textureGather()` either (the four texels a linear filter would blend, one channel of each), nor `textureProj()`
  (`texture()` with the coordinate first divided by its last component).

@image 27-wrap.png What the first checks expect, as the answer draws it on the course's GPU at time 0: nine copies of texels.png, each 80 by 80 pixels; across, each copy as it is; above and below the middle row, upside down.

The checks test the places where a wrap goes wrong, each at one pixel well inside a texel, or in the compiled
shader. At time 0, on `texels.png`:

- **the middle copy's first and last texel**;
- **one texel past each edge**: column −1 and column 8 across, row −1 and row 8 down;
- **a whole copy away**: column −8 and row −8;
- **the bottom row**, row 15;
- **the far corner**, column 15 and row −8;
- **in the SPIR-V**: a texel fetch; none of the instructions `texture()`, `textureLod()` and `textureGather()`
  become; and no signed `%` (`OpSMod` or `OpSRem`, Step 7).

At time 3, on `texels-6x4.png`:

- **four copies to the left and four up**: column −24 and row −16;
- **a column and a row on a texture 6 by 4**;
- **the middle of the picture**.

Step 13 runs both sets. **Done when** all sixteen of the first and all four of the second pass, and the one thing Step
13 lists, which no check can see, holds for your shader.
@hint
Work it as Step 11 did, in the same order: the coordinate, the texel number from the floor, then each axis's wrap on
its own, then the fetch. Write Step 7's rule first, on its own, since the mirror needs it too, with twice the size.
The mirror is three small parts, each a line you can test by hand against Step 10's figure. Try i = −8, −1, 3, 8 and
15 with n = 8, and you should get 7, 0, 3, 7 and 0. If a check fails, its title says which pixel, and Step 11's worked
answers say which mistake gives which wrong colour there.
@answer
```
// i mod n, from 0 to n - 1 for any i. Every % is on uint: GLSL leaves % undefined when an operand is negative.
int Repeat(int i, int n)
{
    int r = int(uint(abs(i)) % uint(n));              // |i| mod n, on unsigned values: defined for every texel number
    return (i < 0 && r != 0) ? n - r : r;             // counted back from the end for a negative i: -1 is n - 1
}

// Vulkan's mirrored repeat: (n - 1) - mirror((i mod 2n) - n), where mirror(a) is a for a >= 0 and -(1 + a) below.
int MirroredRepeat(int i, int n)
{
    int a = Repeat(i, 2 * n) - n;                     // -n to n - 1
    int mirrored = a >= 0 ? a : -(1 + a);             // 0 to n - 1, twice: n - 1 down to 0, then 0 up to n - 1
    return (n - 1) - mirrored;
}

void main()
{
    vec2 uv = v_uv * 3.0 - 1.0 - pc.u_time;           // -1 to 2 at time 0, scrolling one copy a second
    ivec2 size = textureSize(u_tex, 0);               // 8 by 8 for the first checks' texture, 6 by 4 for the second
    ivec2 t = ivec2(floor(uv * vec2(size)));          // the texel the coordinate lies in
    t.x = Repeat(t.x, size.x);                        // across: repeat
    t.y = MirroredRepeat(t.y, size.y);                // down: mirrored repeat
    out_color = texelFetch(u_tex, t, 0);
}
```

Why it is written so. `Repeat` is Step 7's rule: `uint(abs(i))` is |i| as an unsigned number, so its `%` is an
`OpUMod`, defined for every texel number. `MirroredRepeat` is the specification's formula as written, one line for
each of its parts, so each line can be checked against one term of it. `MirroredRepeat` uses `Repeat` for its i mod 2n, so the one
rule that must be safe for a negative i is written once and checked once. The size is asked of the texture, and
each axis has its own. There is no clamp at the end, because both numbers are inside the image already. The two
ternaries (Lesson 12, Step 5) become small branches: glslang makes two `OpBranchConditional` of them and no `OpSelect`
(measured below); nothing here needs to be branch-free, and the checks do not ask. This answer and the GPU's own
sampler, set to `REPEAT` across and `MIRRORED_REPEAT` down and read with `texture()`, were compared pixel by pixel at
time 0 on `texels.png`:

@terminal renders/make.out 40-42

and at time 3 on `texels-6x4.png`, with the same result, 0 of 57,600 pixels different (the maintainer's
`turn/variants.out`).

The mistakes the checks were measured against, each made in this answer alone (the maintainer's `turn/variants.py`
and `turn/variants.out`, not in your copy). The first count is of the sixteen first checks, the second of the four
second ones:

- **`int()` in place of `floor`**: 12 of 16 and 0 of 4. The left and top copies are a texel late: at time 0 pixel
  (75, 85) reads column 0, rgb(16, 16, 96), and the top row reads row 6, rgb(16, 208, 96).
- **clamped, not wrapped**, on both axes: 11 of 16 and 0 of 4. The edge texels smear out to the picture's edges,
  Step 4's picture.
- **repeat down as well**: 11 of 16 and 3 of 4.
- **mirrored repeat across as well**: 12 of 16 and 3 of 4. Pixel (5, 85) reads column 7.
- **the two rules swapped**: 8 of 16 and 3 of 4.
- **`Repeat` counting back without asking whether the remainder is 0**: 15 of 16 and 2 of 4. Column −8 becomes 8,
  outside the image, and pixel (5, 85) is black, rgb(0, 0, 0): this GPU's zeros for an invalid texel.
- **the remainder of |i|, not counted back**: 14 of 16 and 0 of 4. Column −1 becomes 1, red 48, where it should be
  240.
- **mirror(a) as `abs(a)`**, one texel off below 0: 11 of 16 and 1 of 4. The middle copy reads row −1 at its top,
  outside the image: pixel (85, 85) is black.
- **the mirror not turned round**, `mirrored` returned as it is: 6 of 16 and 0 of 4. The middle copy itself is
  upside down.
- **the scroll left out**: 16 of 16 and 0 of 4. At time 0 the picture is the answer's; at time 3 it is the time-0
  picture, and pixel (125, 125) reads row 2, green 80, where it should be row 1.
- **a `%` on `int`**, whether `abs(i) % n`, a plain `i % n` or `((i % n) + n) % n`: 15 of 16 and 4 of 4 each. Every
  pixel is the answer's, because this GPU's signed `%` happens to wrap correctly (Step 7); only the check for no
  `OpSMod` fails.
- **`uint(i) % uint(n)`, with no `abs`**: 16 of 16 and 0 of 4. A negative i becomes 2^32 + i, and that is right only
  when n divides 2^32, as 8 and 16 do: on the texture 6 wide every pixel is wrong.
- **wrap A, "i + n for a negative i"**, and **wrap B, a mirror for one copy each side**: 16 of 16 and 0 of 4 each.
  Both are right from −8 to 15, the only texel numbers the first checks have, and outside the image further out.
- **a hard-coded 8**: 16 of 16 and 0 of 4; **the two sizes swapped**: 16 of 16 and 0 of 4. On an 8 by 8 texture
  neither changes a pixel.
- **the texture sampled with `texture()`**: 9 of 16 and 0 of 4. The bound sampler clamps, so the picture is the
  clamped one, and two checks of the SPIR-V fail. **`textureGather()`**: 4 of 16 and 0 of 4.

And one passes all sixteen and all four, measured, drawing exactly the answer's picture in both scenes, and is still
wrong: **the coordinate wrapped in floats before the floor** (`fract` across, `1.0 - abs(mod(uv.y, 2.0) - 1.0)` down).
At every pixel centre of both pictures it gives the same texel as the answer. Where the coordinate down is exactly an
odd whole number (−1, 1, −3 ...), the second gives exactly 1.0, texel n, outside the image, and the float `mod` may be
approximate (Step 7). No pixel centre of these pictures lies on such a line: (x + 0.5) × 3 / 240 is (2x + 1) / 160,
never a whole number for a whole x. So no check here sees it; it shows only where a coordinate lands exactly on a line
between copies.
@end

# Run the checks

## Step 13 · Run the checks {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson27.spec --verbose
shadertool.bat --file yours.frag --check shader-specs/lesson27-far.spec --verbose
```

The first set:

@tests
The middle copy starts with the texture's first texel | pixel (85, 85) is texel (0, 0), rgb(16, 16, 96)
The middle copy ends with the texture's last texel | pixel (155, 155) is texel (7, 7), rgb(240, 240, 96)
Just left of the middle, across repeats: the last column comes before the first | pixel (75, 85): column -1 is 7
Just right of the middle, the first column comes again | pixel (165, 85): column 8 is 0
At the far left, a whole copy to the left, the first column again | pixel (5, 85): column -8 is 0, where mirroring would give 7
Just above the middle, down mirrors: the first row again | pixel (85, 75): row -1 is 0, where repeat would give 7
At the top, the last row: the copy above is upside down | pixel (85, 5): row -8 is 7, where clamping and repeat give 0
Just below the middle, the last row again | pixel (85, 165): row 8 is 7
At the bottom, the first row: the copy below ends where the texture starts | pixel (85, 235): row 15 is 0, where clamping and repeat give 7
The far corner has both rules at once | pixel (235, 5): column 15 is 7 and row -8 is 7
Every texel is read by number | `OpImageFetch` in the SPIR-V
Not sampled with texture() | no `OpImageSampleImplicitLod`
Nor with textureLod() | no `OpImageSampleExplicitLod`
Nor gathered with textureGather() | no `OpImageGather`
No % on signed integers | no `OpSMod`, the instruction a `%` on `int` becomes (Step 7)
No signed remainder either | no `OpSRem`, SPIR-V's other signed remainder

The second set, at time 3 on `texels-6x4.png`, reads the four pixels of Step 11's first four questions. Two wraps the
first set cannot tell from the answer, A and B, are right from −8 to 15 and wrong further out (A below −n, B below −n
and from 2n up); the second set catches both:

@terminal renders/make.out 43-53

One thing no check here sees, so it is checked by you: nothing in your shader reads through the sampler. The checks
look for the instructions `texture()`, `textureLod()` and `textureGather()` become; `textureProj()` (Step 12) also reads
through the sampler, and its instruction is not one `shadertool`'s
checks can name.

@box At work
A driver test of samplers is this lesson's task turned round. It draws with every address mode, at coordinates chosen
to land on every rule (inside, just past each edge, whole copies away, negative), and compares with the specification's
formulas computed on the CPU. The coordinates are chosen at texel centres, because a coordinate aimed at an edge can
arrive a hair to either side (Step 1). So a test that aims at an edge can fail on correct hardware. The border colours
are tested too, each of the six built-in values, for integer formats as well as float ones. And the axes are tested
apart, each with a different mode: a GPU that mixes up U and V passes every test that uses the same mode on both.
@end

# Going deeper

@details Unnormalized coordinates
A sampler created with `unnormalizedCoordinates` takes texel positions, 0 to the size, instead of 0 to 1. Vulkan
allows that only for simple sampling. Lesson 26's `ValidateSampler` checks each of its six rules (Step 22 there):

- the same filter both ways;
- mipmapping nearest, and both LODs 0, which together mean no mipmaps;
- U and V clamped to the edge or the border;
- no anisotropy;
- no comparison.

Lesson 26, Step 10 says what mipmapping, the LOD range, anisotropy and comparison are. Such a sampler suits reading a
picture pixel for pixel where filtering is still wanted, which `texelFetch` cannot do.
@end

@details Cube maps ignore the address mode
A cube map is six square images looked up by a direction, not a coordinate. Vulkan's specification says: "Cube images
ignore the wrap modes specified in the sampler." Nearest filtering within a level clamps to the edge of the face;
linear filtering at a face's edge reads the neighbouring face. Lesson 40 samples one.
@end

# Where this shows up next

- [Lesson 28](lesson:28) is filtering: what happens between the texels a coordinate lands between, which Step 2 only
  touched.
- [Lesson 29](lesson:29) is mipmaps: the image shrinks level by level, which is why Step 8's border must be wider when
  an atlas has them.
- [Lesson 33](lesson:33) puts the cut edges of Step 8 to work, where two vertices share a position and differ in
  coordinates.
