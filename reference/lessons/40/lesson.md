lesson: 40
title: Image-based lighting
emoji: 🌅
kind: Shader
time: about an hour and a quarter: ten minutes of warm-up, forty of reading with measurements, then five questions and one shader of your own.

# Warm-up

One fixit from Lesson 39, about ten minutes. A colleague's highlight is a dim smudge: before you open a hint, say
which number GGX's distribution is written in, the roughness or its square.

@fixit 39a

# Before you start

@outcome
A sphere lit by its surroundings, stored as a
{{cube map|cube-map|cube map,cube maps,cube map's|Six square images, the faces of a cube round the viewer, looked up by a direction rather than a coordinate: the face is the one the direction's component largest in size points at.}},
instead of by one light. The diffuse part comes from everything that arrives over the hemisphere round the normal;
the specular part from the one direction a mirror sends the eye's ray, weighted by Lesson 38's Fresnel. Worked out:
what arrives at a [[surface]] against what the one face along its normal holds, and how many directions the shader
must gather. Measured: the sphere drawn each way. Then you work the model with numbers and write the shader
yourself. It must pass the five checks in `shader-specs/lesson40.spec`, and the one check of each of two test
scenes: `lesson40-low.spec`, the low-poly sphere, and `lesson40-spot.spec`, a spot of light.

**Time:** about an hour and a quarter: ten minutes of warm-up, forty of reading with measurements, then five
questions and one shader of your own, with no lines given.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Light from everywhere {background}

Lesson 09 lit the dark side of a sphere with a constant, the same light from every direction, and its Going deeper
said what replaces it: light gathered from an image of the surroundings. Lessons 35, 38 and 39 then built a BRDF for
one light (Lesson 35, Step 2: a BRDF says, of the light arriving from one direction, how much leaves towards another).
A real room sends light from every direction, a different amount from each: the sky above, the ground below, a warm
wall on one side. This lesson's surroundings are `shader-specs/env_*.png`, six faces of one flat colour each, read as
numbers from 0 to 1:

@terminal renders/make.out 1-7

Each picture on this page, and each colour or value read back from one, was drawn with `shadertool` on the course's
software GPU, Mesa's lavapipe on Windows 11, `llvmpipe (LLVM 21.1.7, 256 bits)` (Lesson 02, Step 5). The outputs it
shows are in `lessons/renders/40/make.out`.

@details Deeper: how the measurements were made
Four of the maintainer's scripts (not in your copy) ran `shadertool` for this page: `measure40.py`, whose output is
`make.out`; `turn/variants.py`, behind the mistakes listed with Step 11's answer; `turn/spot/pictures.py`, which draws
Step 11's two pictures of the spot; and `commands.py`, which types Step 12's commands as printed, whose output is
`commands.out`. `turn/questions.py` works Step 10's answers, and `turn/spot/make_spot.py` made the spot's six faces.
The faces' colours and the sums of Steps 3 and 4, but for Step 4's last line, are arithmetic, not drawn:
`measure40.py` works them out from the faces' files. Each script that runs `shadertool` records that every run had
the validation layer (Lesson 10, Step 5: the layer that checks every call against Vulkan's rules). A render with
`--strict` exits with an error on any validation error; a run with `--check` counts a validation error as one more
failing check, so its total would not read "of 5" or "of 1". Every render but Step 6's frame times was made with
`--strict` and exited without an error, every total reads "of 5" or "of 1", and neither the frame times nor Step 12's
commands reported a validation error. `make.out`'s sections "the validation layer of the runs above" and "the GPU
(shadertool --info)" name the layer, 1.4.357, and the GPU.
@end

The sphere lit by these surroundings, with this lesson's model (left), and with the diffuse taken from the one face
each point's normal points at, plus the same mirror (right):

@image 40-right.png,40-face-along-n.png The sphere in its surroundings: left, the lesson's model, the diffuse blending smoothly round it and the faces' edges showing only faintly, in the mirror: a rounded square in the middle, where the face behind you ends, and curves outside it; right, the diffuse from the face along N, each part of the sphere one face's colour with hard edges where the normal crosses from one face to the next, and the same mirror over it.

## Step 2 · A cube map is looked up by a direction {background}

The six faces are one cube map, a `samplerCube` at set 0, binding 0, where Lesson 27's `sampler2D` was.
`texture(u_env, d)` takes a direction, not a coordinate: the hardware picks the face from the component of d largest
in size, and its sign, and the place on that face from the other two. The direction need not be of length 1. Lesson
27's Going deeper said that a cube map ignores the sampler's address mode; this is the lesson that samples one.

@figure cube

The camera sits on the +Z side, at (0, 1.2, 3.5), a little above the sphere and looking at its centre, towards −Z: +Z
is behind you and −Z beyond the sphere. Because the camera looks down a little, the sphere's equator, where N.y is 0,
is drawn below the middle of the picture.

## Step 3 · What arrives at a surface {background}

Lesson 35, Step 2: Lambert's BRDF is the albedo / π, the albedo being the share of the arriving light the [[surface]]
sends back. The light a [[surface]] sends back is the BRDF times the light arriving. With one light, what arrives
is one number times the cosine to the light. With light from every direction, what arrives is the sum over the
hemisphere above the [[surface]]: from each direction, its light times its cosine to N. That sum is the
{{irradiance|irradiance|irradiance|The light arriving at a surface, per unit of its area: from every direction above it, the light from that direction times its cosine to the normal, added up.}}
E. Lambert's part is then albedo / π times E. The cosine over the hemisphere adds up to π
([Maths day M5](maths:5), Part three), so E / π is the cosine-weighted average of the light over the hemisphere.

@figure hemisphere

So the diffuse is the albedo times that average, not the albedo times the one face along N. The two, for a [[surface]]
facing each way, are below. The average is summed as Lesson 35 summed its hemisphere, but over the whole sphere of
directions. That sphere is cut into 1,000 rings by 2,000 slices,
each weighted by its solid angle (the area it covers on a sphere of radius 1). Only the directions above the
[[surface]] count:

@terminal renders/make.out 8-16

They differ everywhere. Facing +X, the warm face: 0.902 of red along N, 0.657 over the hemisphere, because the
hemisphere round +X also takes in the sky, the ground and the grey faces, all with less red. Facing down, −Y: 0.118
along N, 0.262 over the hemisphere, more than twice as much, because the four side faces still reach a [[surface]]
facing the ground, at a slant. Only in surroundings of one colour are the two always the same.

## Step 4 · Gathering it with a few directions {background}

A shader cannot sum over a million directions per pixel. It takes a few, chosen so that their plain average is the
cosine-weighted one. The way this lesson uses: points spread evenly over a disc, the disc laid under the hemisphere
round N, each point lifted straight up onto it. Evenly over the disc means as many per unit of area: a point's
distance from the middle is sqrt(u), with u even from 0 to 1, because a ring's area grows with its radius. Lifted, a
patch of the disc becomes a patch of the hemisphere larger by 1 / cos, so the points thin out towards the horizon
exactly as the cosine does:

@figure disc

The average of k rings by k slices against the exact sum, at the seven normals of Step 3. Counted in levels of the
sphere's final colour (albedo times kEnvironment times the average, times 255):

@terminal renders/make.out 17-24

One direction, the middle of the one ring, 45 degrees from N, is 75 levels off. 16 directions are worse than 4 here:
with faces of one flat colour, a few directions' error depends on where they fall against the faces' edges. At 4 by 4
and a normal along an axis, the outer ring's four directions fall exactly on an edge between two faces, so which face
each reads, and that line's number, depends on how the last bit of a sum rounds. From 64
the error falls steadily. This lesson takes 16 by 16, 256 directions, 3.2 levels off at most at those normals. Over
the whole sphere, on the GPU, against 32 by 32:

@terminal renders/make.out 35-35

## Step 5 · The mirror, and F of N · V {background}

The specular part, for a smooth [[surface]], is a mirror: what reaches the eye from a point is the light from one
direction, the eye's ray bounced off at the same angle to N. GLSL's `reflect(I, N)` bounces a direction I that arrives
at the [[surface]]; the eye's ray arrives as −V, and where it goes after the bounce is R, the mirror's direction.

@figure mirror

How much the mirror sends back is Lesson 38's Fresnel term, F: Schlick's `F = F0 + (1 − F0) × (1 − cos θ)⁵` (Lesson
38, Step 2). It is the share of the light a [[surface]] sends back at the angle θ: F0 square on (4 per cent here), and
nearly all of it at a glancing angle. Lesson 38, Step 3 said why its cosine is N · V here. The light that reaches the
eye comes from V mirrored about N. So the part of the [[surface]] facing H faces N, H is N, and H · V is N · V. The
light F sends back is not let in, so the diffuse is times (1 − F), as in Lesson 38, Step 4. Here the diffuse uses the
one F of N · V for every direction it gathers, which is the usual approximation.

The test for this is called the white furnace: a [[surface]] lit equally from every direction by white light, as
inside a furnace, must send back exactly what arrives. (Lesson 134, Step 3 uses a furnace to check a path tracer.)
Here: every face white and the albedo 1, at half brightness so that nothing clips:

@terminal renders/make.out 53-55

The model sends back exactly what arrives at every pixel of the sphere, 127 or 128 against 127.5: (1 − F) + F = 1.
Without the (1 − F) it sends back more, up to twice as much at the rim, where F is near 1.

## Step 6 · What real renderers do instead {background}

256 lookups for every pixel is what makes this lesson's sum easy to see, and slow. One frame of 256 by 256, on the
course's software GPU, which is the CPU. With `shadertool --bench`, each frame timed on the CPU's clock from the
submit to the wait's end, and the median of frames 2 to 20 taken; five runs of each shader, in turn:

@terminal renders/make.out 49-52

In each of these runs the 256 lookups took more than fifteen times as long as the one. The times vary from run to run,
and a real GPU was not measured here.
Renderers do the sum once, before drawing: the average round every direction N is stored as a second, small cube map,
an irradiance map, and the shader reads it once, along N. The map is remade only when the environment changes. A
rough [[surface]]'s specular part is done the same way, with blurrier copies of the environment in a cube map's mip
levels. (Lesson 29: level 0 is the image at full size, and each level after it half the width and height of the one
before; here used for roughness rather than distance.) Going deeper says more. `shadertool` binds one cube map, so
this lesson gathers in the shader.

## Step 7 · The checks, measured {background}

The checks draw the sphere 256 by 256 at time 0 in these surroundings, and read three pixels. The fourth and fifth
checks look in the compiled shader (the SPIR-V of Lesson 17: the instructions a shader is compiled to) for a
`reflect` and for a `textureLod`. Step 11 adds two test scenes. At each pixel, the lesson's model and how far each
wrong one is from it, in its channel furthest off:

@terminal renders/make.out 25-29

- "face N": the diffuse from the face along N;
- "N both": that, with N for the mirror too;
- "R diff": the diffuse from the one face R points at;
- "no cos": the directions spread evenly over the hemisphere rather than the disc, so not weighted by the cosine;
- "no 1-F": the whole diffuse;
- "F0": the mirror times F0 instead of F;
- "one col": the diffuse from one colour, the average of the six faces. That is the average over every direction,
  each face a sixth of them, Lesson 09's constant at its best.

Every wrong model is 15 or more off at one pixel at least. Which way each is off, + too bright:

@terminal renders/make.out 30-34

And what the three pixels face (F, N and R), each drawn as a colour and read back in 8 bits:

@terminal renders/make.out 45-48

At (182, 112) N leans right, at the warm face, and the face along N alone is 57 too bright. At (128, 70), the top, N
points at the sky but R points mostly at the far face, −Z, so "N both", the face along N and N for the mirror, is
49 too bright. At (176, 146) N points mostly at the grey face behind you and R at the warm face, so the diffuse from
the face R points at is 83 too bright. Another GPU may round a channel differently, which the tolerance of 8 is meant
to allow for; no other GPU has been tried here. Run through the checks:

@terminal renders/make.out 36-44

"no cos" passes three of five: of the three pixels it is within the 8 only at the third; its other two passes are the
`reflect` and `textureLod` checks. The other models that read the cube map once along a direction (the face along N,
N for both, R for the diffuse) also fail the `textureLod` check, since they use `texture()`.

# Part 2 · Where the code goes

## Step 8 · The task {background}

**Light the sphere from the cube map: the diffuse, times (1 − F), from the average of the environment over 16 by 16
directions round N spread as the cosine weights them; the mirror, times F of N · V, from the environment along the
eye's ray bounced about N; both times `kEnvironment`.** Part 3 puts the model together, has you work it with numbers,
and then leaves the shader to you. The checks are Step 7's; two test scenes, each a spec of its own, follow in
Step 11. Start a file of your own with the declarations and the constants this lesson's measurements used:

```
#version 450

layout(location = 0) in vec2 v_uv;       // the surface coordinate: where on the map
layout(location = 1) in vec3 v_normal;   // the normal, world space, blended
layout(location = 2) in vec3 v_world;    // the surface point, world space

layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC
{
    mat4  u_mvp;
    vec4  u_camera;   // the camera position, world space, in .xyz
    vec4  u_light;    // the light position, world space, in .xyz
    vec2  u_resolution;
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;

layout(set = 0, binding = 0) uniform samplerCube u_env;   // the surroundings: six faces, looked up by a direction

const vec3  kAlbedo    = vec3(0.5, 0.28, 0.22);   // the diffuse reflectance: how much of the light the colour sends back
const float kF0        = 0.04;                    // the Fresnel reflectance square on: 4 per cent, for most non-metals
const float kEnvironment = 2.0;                   // how bright the surroundings are: the cube map's values times this
const int   kRings     = 16;                      // the directions the diffuse gathers: kRings by kRings
const float kPi        = 3.14159265;
```

`u_env` is new: `shadertool` binds the six faces there when the spec, or its `--cubemap` option, names them.
`kEnvironment` plays the part of Lesson 38's `kLight`: it says how bright the surroundings are. `kRings` is the 16 of
Step 4. `u_light` stays in the block, unused: there is no light this time.

# Part 3 · Work it out

From here this lesson gives no lines. It gives the model whole, asks you to work it with numbers first, then asks for
the shader, and the checks say whether it gathers and mirrors as the model says. A hint and the answer wait behind
each question and the task.

## Step 9 · The model, whole {background}

Steps 3 to 5 each gave one piece. Put together, what one pixel of the sphere sends to the eye is:

```
T, B     =  two directions at right angles to N and to each other
d(i, j)  =  r cos φ × T  +  r sin φ × B  +  √(1 − u) × N,
            with u = (i + ½) / kRings,  φ = 2π (j + ½) / kRings,  r = √u,  for i and j from 0 to kRings − 1
E / π    ≈  the plain average of env(d) over the kRings × kRings directions d
R        =  the eye's ray, −V, bounced about N
F        =  F0 + (1 − F0) × (1 − max(0, N · V))⁵
colour   =  ((1 − F) × albedo × E / π  +  F × env(R)) × kEnvironment
```

| Symbol | What it is | In this lesson |
|---|---|---|
| `N`, `V` | the normal, and towards the eye, each unit length | as in Lesson 38 |
| `env(d)` | the cube map looked up along d (Step 2) | `u_env`, six flat faces |
| `T`, `B` | the disc's two directions, at right angles to N (Step 4) | from a cross product with N |
| `u`, `φ`, `r` | where on the disc: a ring, a slice, the distance from the middle | `kRings` 16 of each |
| `d` | one of the directions gathered: a point on the disc, lifted onto the hemisphere round N | 256 of them |
| `E / π` | what arrives, the irradiance, over π: the cosine-weighted average (Step 3) | the average of the 256 |
| `R` | the mirror's direction: where the eye's ray goes after the [[surface]] (Step 5) | from GLSL's `reflect` |
| `F`, `F0` | Lesson 38's Schlick term, of `N · V`, and its value square on | `kF0`, 0.04 |
| `albedo`, `kEnvironment` | the diffuse colour, and how bright the surroundings are | (0.5, 0.28, 0.22), 2 |

What each part does to the picture:

- **A direction, not a coordinate.** `texture` on a `samplerCube` takes a direction (Step 2), of any length: d needs no
  `normalize`.
- **`albedo × E / π`, with no π of its own.** Lambert's albedo / π times the irradiance E, and E is π times the
  average: the two π cancel (Step 3).
- **Gathered round N, not the one face along N.** The face along N is Lesson 09's constant made direction-dependent:
  Step 3 measured it as wrong, and Step 7's "face N" is how wrong on the sphere.
- **T and B.** The disc of Step 4 lies at right angles to N. "Up" crossed with N gives a direction at right angles
  to it, but when N is straight up or straight down the cross product is zero; then "right" is taken instead. B is N
  crossed with T.
- **`+ ½`.** The middle of each ring and each slice, so that the points are spread evenly and none sits on an edge.
- **`r = √u`.** As many points per unit of the disc's area (Step 4). Spread evenly over the hemisphere instead, it is
  Step 7's "no cos".
- **`√(1 − u)` along N.** Lifted straight up: the point at distance r from the middle sits at height `√(1 − r²)`, on
  the hemisphere.
- **Read at level 0.** `texture` picks a mip level from how fast d changes between neighbouring pixels (Lesson 29),
  which says nothing about this sum; `textureLod` at level 0 reads the full-size faces. `shadertool`'s cube map has
  only level 0, so here `texture` draws the same picture; with a mip chain, as in Step 6's renderers, it would not.
- **The plain average.** The disc has made it cosine-weighted already: it is E / π, with nothing else to divide by.
- **R from −V**, the eye's ray (Step 5). With V in its place the mirror looks the opposite way.
- **F of `N · V`.** For a mirror H is N (Lesson 38, Step 3). With F0 on the mirror instead, it is Step 7's "F0".
- **`max(0, N · V)`.** A cosine below 0 would make `1 − cos` above 1, and F above 1. Lesson 38, Step 9 said which
  cosine needs the guard: one that can go below 0, as `N · V` can with a blended normal.
- **`(1 − F)` on the diffuse.** What the mirror sends back is not let in (Step 5). Without it, it is Step 7's "no 1-F".
- **Both parts times `kEnvironment`**: it says how bright the surroundings are, for the mirror as for the diffuse.

## Step 10 · Work it with numbers {think}

Each answer is a number. Type it and press Check; the page keeps nothing. Work each one on paper or with a calculator
before you look at a hint.

@question 0.96 0.01
**Where the mirror looks.** The eye straight ahead, `V = (0, 0, 1)`, and a normal tilted up, `N = (0, 0.6, 0.8)`.
GLSL's `reflect(I, N)` is `I − 2 (N · I) N`. With the eye's ray as I, what is the y component of R?
@hint
Which direction does Step 5 give `reflect` as I? Then `N · I` first.
@worked
`I = −V = (0, 0, −1)`, `N · I = −0.8`, and `R = (0, 0, −1) + 1.6 × (0, 0.6, 0.8) = (0, 0.96, 0.28)`: y is 0.96. The
mirror looks up, at the sky, as a [[surface]] tilted towards the sky should, and far more steeply than N, 0.6. With V
as I, `reflect(V, N)` gives `(0, −0.96, −0.28)`: down and away, into the ground's face. Measured on the sphere, that
mistake leaves the third pixel 23 too dark, (138, 77, 62).
@end

@question 0.607 0.005
**F at the rim.** Near the rim of the sphere the eye sees the [[surface]] almost edge on: `N · V = 0.1`. What is F?
@hint
`1 − 0.1`, to the fifth power, times 0.96, plus 0.04.
@worked
`0.9⁵ = 0.5905`; `× 0.96 = 0.5669`; `+ 0.04 = 0.607`. At the rim the mirror sends back six tenths of what it shows,
which is why the rim shows the surroundings and the faces' edges (Step 1's picture). F0 alone would leave it at 0.04;
the fifth power alone gives 0.590; F0 added to the whole power, 0.630.
@end

@question 30 0.5
**How far from N.** A point on the disc with `u = 0.25`, lifted straight up onto the hemisphere. How many degrees
from N is the direction it gives?
@hint
`r = √u` across, `√(1 − u)` up. The angle from N has r as its sine.
@worked
`r = √0.25 = 0.5` and the height is `√0.75 = 0.866`: `sin θ = 0.5`, θ = 30 degrees. A quarter of the rings lie
within 30 degrees of N, where the cosine is largest. With `r = u` and the height left at `√(1 − u)`, the direction
is 0.25 across and 0.866 up, `atan(0.25 / 0.866) = 16.1` degrees from N. So every ring crowds
towards N, and the first pixel is 9 too bright in red, (207, 121, 84). Spread evenly over the hemisphere, height
`1 − u = 0.75`, `acos 0.75 = 41.4` degrees: too few near N, Step 7's "no cos".
@end

@question 0.8 0.005
**A direction at right angles.** Up is `(0, 1, 0)`. How long is the cross product of up with `N = (0, 0.6, 0.8)`?
@hint
The length of a cross product of two unit vectors is the sine of the angle between them.
@worked
The cosine of the angle between them is `N · up = 0.6`, so the sine is `√(1 − 0.36) = 0.8`: the cross product is
`(0.8, 0, 0)`, at right angles to both, but 0.8 long. So T is normalised after the cross product; B, N crossed with
the unit T, is unit length already, the two being at right angles. With N straight up the sine is 0 and the cross
product is `(0, 0, 0)`: no direction at all, the case Step 9's "T and B" provides for.
@end

@question 204.9 1
**The white furnace, without the 1 − F.** Every face white, 1, the albedo 1, `kEnvironment` 0.5, at the rim where F
is 0.607. On a scale of 0 to 255, what does the model send back if the diffuse is not times `1 − F`?
@hint
The average over any directions of a white environment is 1, and so is the mirror's look-up. Then the whole diffuse,
plus F of the mirror.
@worked
`(1 × 1 × 1 + 0.607 × 1) × 0.5 = 1.607 × 0.5 = 0.8035`, and `× 255 = 204.9`: 61 per cent more than arrives, at the
rim, where F is largest. With the `1 − F` it is `((1 − 0.607) + 0.607) × 0.5 × 255 = 127.5`, exactly what arrives,
whatever F is, because `(1 − F) + F = 1`, as Step 5 measured. With the mirror left out instead, the diffuse alone is
127.5 too, but only because every face is white.
@end

## Step 11 · Your shader {think}

@practice
**Light the sphere with Step 9's model.** Start a file with the declarations and the constants of Step 8: they are
given, and are not the answer. Then write `main` yourself. The rules:

- `N` and `V` each unit length, `V` from the point on the [[surface]] towards the camera;
- R is the eye's ray bounced about N, with GLSL's `reflect`;
- F is Schlick's term of `N · V`, with F0 `kF0`, the cosine kept from going below 0;
- the diffuse's light is the plain average of the cube map over `kRings` by `kRings` directions round N. Build them
  as Step 9 does: two directions T and B at right angles to N from a cross product, the middle of each ring and each
  slice, `r = √u`, lifted straight up. Read each with `textureLod` at level 0;
- the colour is `(1 − F)` times the albedo times that average, plus F times the cube map along R, all times
  `kEnvironment`; alpha 1.

Step 1's left-hand picture is the sphere this model draws, and Step 7 measured what `lesson40.spec` checks. Two more
scenes test what these surroundings cannot show:

- **the low-poly sphere**, `lesson40-low.spec`, pixel (81, 159), low on the left: between the vertices of 6 rings
  and 12 sectors the blended normal is up to 6.5 per cent short (Lesson 09, Step 4). `reflect` and F both take N as
  unit length. Without the `normalize`, the pixel is 66 off.
- **a spot of light**, `lesson40-spot.spec`: every face black but the one behind the camera, +Z, and on it a white disc,
  the texels less than 7 degrees from +Z (`shader-specs/spot7deg_*.png`). N points within a few degrees of +Z over
  the patch from (121, 144) to (133, 156). There the gathering must miss the disc: with each ring taken at its middle
  the nearest directions are 10.2 degrees from N. Taken at its start, ring 0 lies on N itself, inside the disc, and
  the patch's mean is 0.0361, about 9.2 levels; the check allows 0.0200, about 5.

@image 40-spot.png,40-spot-no-half.png The sphere in the spot scene, brightened eight times so that it shows (its brightest channel is 25 of 255): left, the answer, the patch facing the spot dark, and the small bright spot above it the mirror catching the disc; right, the rings taken at their starts, the patch lit by ring 0.

Run the three specs with Step 12's commands. **Done when** all five checks of `lesson40.spec` pass, and the one check
of each of the two scenes.
@hint
Write it in this order: N and V, R, F, then T and B, then the two loops that add up the 256 look-ups, then the
average, then the colour. Work out one direction by hand first: with `i` and `j` both 0, is `u` above 0, and is d on
the hemisphere above the [[surface]]? If the first pixel is far too bright, the diffuse is not gathering; if the top
is too bright, look at what the mirror looks along.
@answer
```
void main()
{
    vec3 N = normalize(v_normal);                               // the blended normal, unit length again
    vec3 V = normalize(pc.u_camera.xyz - v_world);              // towards the eye
    vec3 R = reflect(-V, N);                                    // where the eye's ray goes after the mirror
    float F = kF0 + (1.0 - kF0) * pow(1.0 - max(dot(N, V), 0.0), 5.0);   // Schlick, of dot(N, V): H is N for a mirror
    vec3 T = normalize(cross(abs(N.y) < 0.999 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0), N));   // at right angles to N
    vec3 B = cross(N, T);                                       // at right angles to both
    vec3 sum = vec3(0.0);                                       // nothing gathered yet
    for (int i = 0; i < kRings; ++i)
    {
        for (int j = 0; j < kRings; ++j)
        {
            float u   = (float(i) + 0.5) / float(kRings);       // the middle of ring i, from 0 to 1
            float phi = 2.0 * kPi * (float(j) + 0.5) / float(kRings);   // the middle of slice j, round the circle
            float r   = sqrt(u);                                // uniform on a disc: as many points per unit of area
            vec3 d = T * (r * cos(phi)) + B * (r * sin(phi)) + N * sqrt(1.0 - u);   // lifted onto the hemisphere
            sum += textureLod(u_env, d, 0.0).rgb;               // what arrives from d, level 0
        }
    }
    vec3 arriving = sum / float(kRings * kRings);               // what arrives round N, divided by pi
    vec3 f = (1.0 - F) * kAlbedo * arriving + F * texture(u_env, R).rgb;  // the diffuse, and the surroundings in the mirror
    out_color = vec4(f * kEnvironment, 1.0);                    // as bright as the surroundings are
}
```

Why it is written so. One line for each row of Step 9's formula, in this order: the directions, the mirror and its F,
the disc's frame, then the two loops over rings and slices, and the average. The loops add up `kRings × kRings`
look-ups. The `?:` picks the direction T is made from; nothing else is a choice per pixel. The mirror reads with `texture`,
which draws the same here (Step 9, "Read at level 0").

The mistakes the checks were measured against (the maintainer's `turn/variants.py` and `turn/variants.out`, not in
your copy), each made in this answer alone. The rest is left as it is, so a mistake that no longer uses the loop
still has its `textureLod`. Each count is lesson40.spec's five, then the low-poly sphere's one and the
spot's one.

- **the face along N** for the diffuse: 2 of 5, 0 of 1, 0 of 1; Step 7's "face N". **The face along R**: 2 of 5, 0 of
  1, 1 of 1; Step 7's "R diff".
- **N for the mirror too**: 3 of 5, 0 of 1, 0 of 1, the top (156, 126, 135), 27 too bright. **Gathered round R**
  instead of N: 3 of 5, 1 of 1, 1 of 1, the third pixel (167, 89, 58), its blue 11 too dark.
- **spread evenly over the hemisphere**, not over the disc: 3 of 5; Step 7's "no cos". **`r = u`**: 4 of 5 and the
  spot's check fails, the rings crowding towards N (Step 10's third question). **Height `1 − u`**, not lifted onto the
  hemisphere: 4 of 5, (188, 116, 86) at the first pixel. **The slices only half way round**: 3 of 5.
- **divided by `kRings` only**: 2 of 5, white. **Divided by π too**: 2 of 5, (99, 66, 46) at the first pixel.
- **the whole diffuse**, no `1 − F`: 2 of 5; Step 7's "no 1-F". **The mirror times F0**: 2 of 5; Step 7's "F0".
  **The cosine for `1 − cos`** in Schlick's term: 3 of 5.
- **`reflect(V, N)`**: 3 of 5. The first and third pixels fail; the top passes, because there this R points mostly
  at the face behind you, and the far face, where the right R points, has the same colour. **`reflect(N, -V)`**, the
  two swapped: 4 of 5, only the top fails, with the same colour there as N for the mirror. **V the wrong way round**:
  2 of 5.
- **the mirror times the albedo**: 2 of 5, (171, 90, 65) at the first pixel.
- **no `+ 0.5` on the rings**: 5 of 5 and 1 of 1; only the spot fails (Step 11). In this lesson's surroundings it
  [[moves]] no pixel by more than 6 levels. A correct shader that builds T from another direction than up, or starts
  the slices at 0, [[moves]] pixels by up to 7: only the spot tells them apart.
- **N not normalised**: 5 of 5 and the spot's 1 of 1; the low-poly sphere's check fails (Step 11). On the fine sphere
  the blended normal is short by at most 0.0012 (Lesson 09, Step 4), and the picture changes by at most 5 levels.
- **`texture` in place of `textureLod`** for the gathering: the same picture (Step 9, "Read at level 0"); only the
  `textureLod` check fails, 4 of 5.

Measured as correct, and passing all seven: `textureLod` for the mirror too, T built from +Z or from +X, the
slices started at 0, and the answer with its colour stored rounded down or up (the spot's mean then at most 0.0071).
So does the answer with its sample [[moved]] by a quarter or a sixteenth of a pixel, as another GPU might place it,
each input read, to first order, as itself plus its change per pixel, `dFdxFine` and `dFdyFine`, times the offset:
the three pixels within 3 of the specs' colours, the low-poly pixel within 1, and the spot's mean at most 0.0060.
@end

# Run the checks

## Step 12 · Run the checks {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson40.spec --verbose
```

@tests
The diffuse gathers the whole hemisphere | pixel (182, 112): 198 119 87
The top mirrors what R points at | pixel (128, 70): 139 105 108
The diffuse looks round N, the mirror along R | pixel (176, 146): 161 93 69
The mirror uses reflect | `GLSL.Reflect`
The gathering reads a chosen level | the compiled shader samples at an explicit level, as `textureLod` compiles to

Then the two scenes of Step 11, each a spec with one check:

```
shadertool.bat --file yours.frag --check shader-specs/lesson40-low.spec --verbose
shadertool.bat --file yours.frag --check shader-specs/lesson40-spot.spec --verbose
```

@box At work
Real-time renderers light almost every object this way, and keep Step 5's white furnace as a test: a sphere that
shows up against a white background is making or losing light.
@end

# Going deeper

@details Rough surfaces: prefiltered mips and the split sum
For a rough [[surface]] the specular part is not one direction but Lesson 39's lobe of them, and it changes with the view.
Karis's "Real Shading in Unreal Engine 4" (2013) splits the sum in two:

- the environment averaged over the lobe round R, stored at one roughness per mip level of a cube map;
- a small table, read by roughness and N · V, of what Lesson 39's D, G and F send back.

For that table G is the Schlick form with k = a / 2, without the remapping Lesson 39 used for a light. Karis says
that remapping makes an environment "much too dark" at glancing angles (Lesson 39, Step 5). The product of the two
is an approximation, close for most surroundings; this course does not measure it.
@end

# Where this shows up next

- [Lesson 46](lesson:46) is about gamma: the faces' numbers are read here as they are stored, and that lesson says
  what a PNG's numbers mean.
- [Lesson 120](lesson:120) colours what a traced ray misses by the ray's direction, as this lesson's mirror reads the
  surroundings along R. There the sky is worked out from the direction, not read from a cube map.
