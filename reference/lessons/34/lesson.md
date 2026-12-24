lesson: 34
title: Parallax and height mapping
emoji: 🧱
kind: Shader
time: about an hour and three quarters: ten minutes of warm-up, fifty of reading with measurements, then six questions and one shader of your own.

# Warm-up

One fixit from Lesson 33, about ten minutes. A colleague's badge and its mirror image sit side by side on one plate.
The mirror image is lit from the wrong side. Before you open a hint, work out the sign of `det` on each half.

@fixit 33a

# Before you start

@outcome
Why a normal map leaves a [[surface]] flat at a glancing [[view]], and how a height map gives it relief without a single
extra triangle. The direction to the camera is turned into tangent space, the texture coordinate moved along it, and
the ray from the eye followed down into the bricks until it meets one. Measured on the course's GPU, on a cube of
bricks: one step against a march of 512, how many steps are enough, and what the two ways round of Lesson 33's matrix
do. Then you work the march with numbers and write it yourself, with no lines given. It must pass the ten checks in
`shader-specs/lesson34.spec`, the two of `shader-specs/lesson34-plane.spec`, on the plane, and the one of
`shader-specs/lesson34-nomips.spec`, on one texture level.

**Time:** about an hour and three quarters: ten minutes of warm-up, fifty of reading with measurements, then six
questions and one shader of your own, with no lines given.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What a normal map leaves flat {background}

A normal map changes how the light falls on each pixel (Lesson 33). It does not change which point of the [[surface]] a
pixel shows. Bricks that stand out of a wall, seen from the side, hide the mortar behind them and show their own sides.
Drawn with any normal map, every pixel still shows the texel at the flat [[surface]]'s point. On `shadertool`'s
cube, with this lesson's map of bricks drawn by height, without relief, and with relief worked out the way this lesson
ends up doing it (Step 7's march, in 512 steps):

@image 34-none.png,34-march512.png Left: the bricks drawn flat, every brick and every line of mortar exactly where the texture puts it. Right: the same bricks with relief: each brick raised, its sides showing, the mortar behind it partly hidden.

The right-hand cube is still the same six squares. The pixels each picture covers:

@terminal renders/make.out 82-83

The same pixels: the outline, where the cube meets the black, has not [[moved]]. Only which texel each pixel shows has
changed.

Each measurement on this page was made with `shadertool` on the course's software GPU, Mesa's lavapipe on Windows 11,
`llvmpipe (LLVM 21.1.7, 256 bits)` (Lesson 02, Step 5). The outputs it shows are in `lessons/renders/34/make.out`.

@details Deeper: how the measurements were made
Six of the maintainer's scripts (not in your copy) made the numbers on this page: `measure34.py`, whose output is
`make.out`; `turn/extra.py`, the numbers `make.out` does not hold; `turn/questions.py`, which works Step 11's answers;
`turn/variants.py`, behind the mistakes in Step 12's answer; `turn/levels.py`, which [[moves]] the texture level (Step 9);
and `commands.py`, which types Step 13's commands as printed, whose output is `commands.out`. Each script that runs
`shadertool` records that every run had the validation layer (Lesson 10, Step 5: the layer that checks every call
against Vulkan's rules). A render with `--strict` exits with an error on any validation error; a run with `--check`
counts a validation error as one more failing check, so its total would not read "of 10", "of 2" or "of 1". Every
render exited without an error, every total reads "of 10", "of 2" or "of 1", and Step 13's commands reported no
validation error. `make.out`'s sections "the validation layer of the runs above" and "the GPU (shadertool --info)"
name the layer, 1.4.357, and the GPU. The 512-step march that the page compares with holds Step 6's clamp at 0.001,
not 0.05.
@end

## Step 2 · A height for every texel {background}

A {{height map|height-map|height map,height maps|A texture whose texels are heights: how far each point of the surface stands out of the flat surface, 0 to 1.}}
holds how far each point stands out of the flat [[surface]]. This lesson's, `height.png`, is 64 by 64 with two values:

@terminal renders/make.out 1-3

Bricks of 13 by 13 texels at height 1 (255), with mortar 3 texels wide at height 0, read by `texture()` as 0 to 1.
How high a height of 1 is, the map does not say: `kScale` does, in the units of the texture coordinate. With
`kScale` 0.04, a brick stands 0.04 of the texture high, about 2.6 texels (0.04 times 64).

The eye's ray, followed back from where it meets the flat [[surface]], is higher the further back it goes. Seen from the
side:

@figure side

The point the eye really sees is where the ray first meets the raised [[surface]]. The direction to move in is along
the [[surface]], towards the eye; how far, per unit of height, is the direction to the camera's part along the [[surface]]
divided by its part out of it. That needs the direction in the [[surface]]'s own terms: tangent space, which Step 3
recalls.

## Step 3 · The cube, and its frame {background}

Lesson 33 built, at every pixel, the three directions of tangent space: T, along the [[surface]] where the coordinate's
u grows; B, along it where v grows; and N, out of it. It found T and B from derivatives, how the point and its
coordinate change from one pixel to the next, so the mesh needs no tangents. B is `cross(N, T)` times the handedness,
+1 or −1, so that B points the way v grows (Lesson 33, Steps 5 and 6). This lesson reuses that frame as it is.

The checks draw `shadertool`'s cube at time 1.9635, where the camera is at (2.47, 1.2, 2.47). The front face (+z) is
on the left, the side face (+x) on the right, and a thin strip of the top. Each face has its own coordinate, 0 to 1
over the face. The pixels of each face, and Lesson 33's frame from derivatives on each:

@terminal renders/make.out 4-7

@terminal renders/make.out 13-22

One direction each per face: on the front T is +x and B +y; on the side T is -z and B +y; on the top T is +z and B
+x. On all three, B is cross(N, T) as it stands: cross(+z, +x) = +y on the front, cross(+x, -z) = +y on the side,
cross(+y, +z) = +x on the top. So the handedness is +1 on every face this [[view]] shows, and this cube cannot show a
frame that leaves it out: a second spec, on the plane, does (Step 9). The faces' coordinates run three different ways,
and the frame from derivatives finds each.

## Step 4 · Into tangent space {background}

Lesson 33 turned the map's normal out of tangent space with `mat3(T, B, N) * tn`. `mat3(T, B, N)` is the matrix
whose three columns are T, B and N (Lesson 17, Step 6: a `mat3` is three `vec3` columns). So times (x, y, z) it gives
x T + y B + z N: a direction given in tangent space, put into the world. The direction to the camera, V, goes the
other way: into tangent space, as three numbers saying how much of V lies along T, along B and along N. Each is a dot
product, the sum of the products of the two vectors' parts (Lesson 04, Step 5). For a vector of length 1 such as T,
that is how far V reaches along it. The three, (V · T, V · B, V · N), are called Vt here:

@figure turn

At the middle pixel of each face, Vt, and how far the three dot products are from `mat3(T, B, N) * V` on each face:

@terminal renders/make.out 23-30

On the front face the two ways agree everywhere: T, B and N are +x, +y and +z there, so the matrix is the identity,
the matrix that leaves every vector as it is. The three dot products are the matrix's *transpose* times V: the same
matrix with its rows and columns swapped, so that T, B and N are its rows. The identity is its own transpose. On the
side face the length of the difference is up to 2, the most two unit vectors can differ by. There T, B and N are -z,
+y and +x, so the dot products give (-V.z, V.y, V.x), and `mat3(T, B, N) * V` gives (V.z, V.y, -V.x). Its z, the
part of V out of the [[surface]], comes out negative. The shift of Step 5 divides by that part, held at 0.05 or more by
Step 6, and is then twenty times Vt.xy, in the wrong direction across. A shader tried only on the front face could not
tell the two apart, and could not tell either from V left in the world as it is (`Vt = V`). The march you will meet
in Step 7, with V turned by `mat3(T, B, N)`:

@image 34-march32-mat3.png The march with V turned by mat3(T, B, N): the front face as it should be, the side face smeared into streaks.

Vt.z is how much of V points out of the [[surface]]: near 1 when the camera looks straight at it, near 0 when it looks
along it. Vt.xy is how much points along it, in the directions u and v grow.

## Step 5 · One step {background}

[[Moving]] back up the ray by a height h [[moves]] along the [[surface]] by Vt.xy / Vt.z times h, in the units h is in. Times
`kScale`, it is in the units of the texture coordinate. So the shift for a height of 1 is

```
along = Vt.xy / max(Vt.z, 0.05) × kScale
```

(the `max` is Step 6's), and the texel the ray is over at height h is `v_uv + along * h`. At the front face's middle
pixel, with Vt about (0.74, 0.36, 0.57), `along` is about (0.052, 0.025): 3.3 texels along u and 1.6 along v for a
brick's full height. The simplest relief takes h from where the pixel is, `texture(u_tex, v_uv).r`, and reads the texel
at `v_uv + along * h` instead, one step:

@figure one

@image 34-one-step.png One step: the bricks' edges broken up, mortar showing in thin lines where a brick should be, and bricks where the mortar should be.

Against the relief of Step 1's right-hand picture, the march of 512 steps, the mean difference in red over each face,
and the number of pixels more than 40 off:

@terminal renders/make.out 31-35

One step is barely closer than no relief at all: {os|39.2|39.3} against 41.7 on the front face. The height under the pixel is
taken for the height everywhere along the ray, and on this map heights jump from 0 to 1 in one texel. In the mortar a
pixel reads h = 0 and does not move, though the ray meets the next brick first. On a brick, near its edge towards the
eye, the full shift can carry it past the brick into the mortar: the thin lines of mortar in the picture.
One step is a fair guess where heights change slowly. For walls like these the ray has to be followed.

## Step 6 · Seen from the side {background}

Vt.z goes to 0 as the camera looks along the [[surface]], and Vt.xy / Vt.z grows without end. On each face of the cube:

@terminal renders/make.out 8-12

On the front and side faces Vt.z is about 0.34 or more. On the top it is only about 0.04 to 0.09. The camera, 1.2
high, looks along the top face, at height 1, from 0.2 above it, and the shift is up to about 23 times
Vt.xy. Each value is read back as a colour, red / 255, so to about 0.002 either way. (The last
line is for a V not of length 1, which Step 10 comes back to.) The `max(Vt.z, 0.05)` holds the division at 1 / 0.05,
20, at most. Here it acts on part of the top only, and changes the picture little (Step 5's output, "one, no clamp";
and, for the march you will meet in Step 7, "32, no clamp"). It is there for the face seen edge-on, where Vt.z reaches
0 and the shift would be infinite. The price is that the relief there is less than it should be, where a [[surface]]
seen side on would show the most.

## Step 7 · Following the ray: the march {background}

Followed down from height 1, the ray is first over the texel at `v_uv + along`, and reaches the flat [[surface]] over
`v_uv`. The march splits that height into `kSteps` equal steps. It tests the ray at heights 1, 1 - 1/kSteps,
1 - 2/kSteps, and so on down to 0. It stops at the first height where the texel under it is at or above the ray:
there the ray has gone into the bricks.

@figure march

At height 0 every texel is at or above the ray, so the march always stops. Against the march of 512 steps, marches
of fewer:

@terminal renders/make.out 31-32

@terminal renders/make.out 36-50

@image 34-march4.png,34-march32.png Left: 4 steps, bricks with stepped, broken sides. Right: 32 steps, the sides even, close to the 512.

Four steps leave {os|1,458|1,471} pixels of the front face more than 40 off; 16 leave {os|29|28}; 32 leave {os|9|8}. Each step costs a sample:
32 steps is up to 33 samples a pixel where no relief takes 1. The march turned the wrong way, `v_uv - along * height`,
is worse than no relief on the front and side faces. The bricks come out sunk into the wall, as a map of depths would
be:

@image 34-march32-sign.png The march with the shift turned the wrong way: every brick sunk into the wall, its sides on the wrong edges.

The table's other rows are marches wrong in one way each; the answer of Step 12 lists what each does.

## Step 8 · Samples in a loop {background}

Derivatives come from quads: a GPU runs the fragment shader for 2 by 2 neighbouring pixels together, and `dFdx`
subtracts one pixel's value from its neighbour's (Lesson 07, Step 4). So a derivative needs the neighbour to be at the
same point of the shader. The march samples inside a loop that the pixels of one quad may leave at different steps:
one may meet a brick at step 3, its neighbour at step 9.

Vulkan's name for code that every pixel of the triangle runs along the same path is *uniform control flow*, and this
loop is not that. `texture()` works its level of detail, which mip level it reads, out from derivatives of its
coordinate (Lesson 29). In such a loop those derivatives are undefined (Lesson 07, Step 6 gave the rule, without
the name). `textureGrad` takes the derivatives from the shader instead, as two more arguments: the coordinate's
derivatives across and down, taken once before the loop, where every pixel runs them. The level is then chosen for the
pixel's own point, as `texture(u_tex, v_uv)` would choose it, for every sample of the march.

On the course's GPU, `texture()` inside the loop gives exactly the colour `textureGrad` gives at the five pixels and on
the wall that Step 9's checks read. That is what undefined happened to give here, and it is no promise for another GPU:
the checks look at the compiled shader for it instead (Step 9).

# Part 2 · Where the code goes

## Step 9 · The task {background}

**Draw the cube of bricks with relief: turn V into tangent space, and march the ray in 32 steps.** Part 3 puts the
march together, has you work it with numbers, and then leaves the shader to you. The checks draw the cube 256 by 256
at time 1.9635 with `height.png`. Five read a pixel each: at each of them the 32-step march gives exactly the colour of
the 512-step march, in red, green and blue, and each is read within 6. A sixth reads the mean of 4 by 4 pixels on a
brick's side wall, where the number of steps decides whether the ray meets the wall. The pixels, the wall, and what the
wrong shaders give there:

@terminal renders/make.out 53-61

Three checks read the compiled shader, the SPIR-V: the list of instructions a shader becomes for Vulkan (Lesson 17,
Step 2). They look for a derivative (`OpDPdx`), a sample given its own derivatives (`OpImageSampleExplicitLod`, what
`textureGrad` becomes), and no `texture()` left (`OpImageSampleImplicitLod`); `make.out`'s last section counts each in
the answer. A tenth reads the spread of a patch far off on the top face. The texture is *minified* there, one pixel
covering many texels (Lesson 28, Step 7), and the bricks blur into a soft grain. A sample read at a level written in,
not the one the derivatives choose, reads it sharp. Ten checks in `shader-specs/lesson34.spec`.

A second spec, `shader-specs/lesson34-plane.spec`, draws the plane at time 0, where the handedness is −1 (Lesson 33,
Step 6), and reads two pixels there. The clamp acts on the top face, seen almost edge-on, and that face is read from
high, blurred mip levels. Which one depends on how the GPU works out the level of detail. And [[moving]] it by a
quarter of a level [[moves]] the face's colours further than the clamp does (by up to 52 of 255; the answer's list
in Step 12 gives the clamp's own). A third spec, `shader-specs/lesson34-nomips.spec`, draws the cube with one level
only, so the level cannot matter, and reads the mean of a patch of the top face, where the clamp must not act. Run on
the march and on shaders wrong in one way each, all three specs:

@terminal renders/make.out 62-81

Too few steps fail the check on a brick's side wall, but not every count above 12 passes it:

@terminal renders/make.out 86-88

At 18 steps, as at 12 and fewer, the wall's mean falls outside the range: 0.262, against 0.237 with 32 steps. Where
the tests fall against the wall decides it.

@details Deeper: why these pixels, and how far another GPU may move them
Each of the five pixels lies inside a brick's top or a patch of mortar, where the texture is magnified or nearly so,
one texel covering a pixel or more (Lesson 28, Step 7). The level of detail a GPU works out may differ from this one's,
and Vulkan lets it. Each scale factor may lie between the larger of the coordinate's two changes and √2 times their
sum (Lesson 29, Step 3). The range runs from about half a level below the exact length to a whole level above it.
Each check was
run again with the march's texture level [[moved]] by −1, −0.5, −0.25, +0.25, +0.5 and +1, and with the coordinate
shifted by about a hundredth of a texel. The answer passes every time, and the five pixels move
by at most 5 of 255 in red, inside the 6. Four of the mistakes were run at the same levels: 9 steps, V turned by
`mat3(T, B, N)`, `textureLod` at level 0, and the clamp at 0.3. Each fails at every level, on the check that is there
for it. With the derivatives taken coarse or fine, the answer's pixels, wall and patch do not change either. These
runs are the maintainer's `turn/levels.py` and `turn/extra.py`, on the course's GPU only.
@end

# Part 3 · Work it out

From here this lesson gives no lines. It gives the march whole, asks you to work it with numbers first, then asks for
the shader, and the checks say whether it does what the maths says. A hint and the answer wait behind each question
and the task.

## Step 10 · The march, whole {background}

Steps 4 to 8 each gave one piece. Put together, for one pixel, after Lesson 33's frame T, B, N:

```
V       = camera − point, made unit length
Vt      = (V · T, V · B, V · N)
along   = Vt.xy / max(Vt.z, 0.05) × kScale
height  = 1 − i / kSteps,                     for i = 0, 1, … kSteps
seen    = the height map at  uv + along × height
stop at the first i where  seen ≥ height
colour  = Shade(seen)
```

Every symbol:

| Symbol | What it is | In this lesson |
|---|---|---|
| `T`, `B`, `N` | Lesson 33's frame: where u grows, where v grows, out of the [[surface]] | from derivatives, B with its handedness (Step 3) |
| `V` | towards the camera, unit length | the camera at (2.47, 1.2, 2.47) for the checks |
| Vt | V in tangent space: how much of it lies along T, along B and along N | Step 4, at each face's middle pixel |
| `Vt.z` | the part of V out of the [[surface]]: the cosine of the angle from the normal | Step 6, on each face |
| `along` | how far the ray is along the [[surface]] at height 1, in uv | Step 5, at the front face's middle |
| `kScale` | how high a height of 1 is, in uv | 0.04 |
| `kSteps` | how many steps the march takes from height 1 to 0 | 32 |
| `height` | the ray's height at step i | 1 at i = 0, 0 at i = kSteps |
| `seen` | the height map under the ray at that step, read with the coordinate's derivatives taken before the loop: what is drawn when the march stops | 1 on a brick's top, 0 in the mortar |

@figure vt

@figure whole

Each part, and what it does to the picture:

- **"there minus here"**: the camera's position minus the point, as in Lesson 09: V points towards the eye, and so does
  Vt.xy, the way the ray goes back up.
- **V made unit length**: the shift divides Vt.xy by Vt.z, which only V's direction decides. But Vt.z is also compared
  with the clamp's 0.05, and that is a cosine only for a V of length 1. Not made unit length, V is as long as the way
  to the camera, and its Vt.z on the top face is the camera's height above that face, 0.2 everywhere (Step 6's last
  line): never below 0.05, so the clamp never acts, and the march is the march without the clamp (below).
- **Three dot products**: into tangent space is the transpose of Lesson 33's matrix (Step 4).
- **`max(Vt.z, 0.05)`**: a [[surface]] seen edge-on would divide by 0 (Step 6).
- **`× kScale`**: the shift per unit of height, in the texture's units; every height after this is a multiple of it.
- **`uv + along × height`**: Step 2's figure, back up the ray is towards the eye, the way Vt.xy points. Minus [[sinks]] the
  bricks into the wall (Step 7).
- **From height 1 down**: Step 7, the ray meets the first brick it goes into, coming from the eye. Tested from the
  bottom up, the first test, at height 0, would always stop it.
- **i from 0 to kSteps, both included**: heights 1 down to 0, 33 tests, the last at 0 (Step 7), so the march stops
  with a texel it tested. Stopping at `kSteps − 1` leaves the last test at 1/kSteps.
- **32 steps**: enough for the front face (Step 7) and for the brick's side wall (Step 9).
- **`≥`, not `>`**: a brick's top is at height exactly 1, and so is the ray's first test. With `>` the march does not
  stop there, but one step later, a little nearer the pixel's own point.
- **Derivatives taken before the loop**: Step 8.
- **`seen` is what is drawn**: the texel where the ray stopped. It is 1 on a brick's top, 0 in the mortar, and on its
  sides the heights between, from the texture's linear filtering and its mip chain.

V not of length 1, against the march without the clamp, both in 32 steps:

@terminal renders/make.out 84-84

On the front and side faces Vt.z is above 0.05 either way, and dividing Vt.xy by Vt.z leaves only V's direction:
there its length changes nothing.

## Step 11 · Work it with numbers {think}

Each answer is a number. Type it and press Check; the page keeps nothing. Work each one on paper or with a calculator
before you look at a hint.

@question -0.64 0.01
**Into tangent space, on the side face.** On the side face T = (0, 0, −1), B = (0, 1, 0) and N = (1, 0, 0). Say V is
(0.6, 0.48, 0.64), of length 1. What is Vt.x?
@hint
Vt.x is how much of V lies along T: their dot product.
@worked
`V · T = 0.6 × 0 + 0.48 × 0 + 0.64 × (−1) = −0.64`: V leans against the way u grows on this face, as Step 4's output
does at the face's middle pixel. `mat3(T, B, N) * V` gives (0.64, 0.48, −0.6) instead: x the wrong way, and its z, the
part out of the [[surface]], negative (Step 4). Left in the world, `Vt = V`, Vt.x is 0.6.
@end

@question -4.41 0.05
**How far, for a brick's full height.** At the side face's middle pixel Step 4 measured Vt as (−0.81, 0.36, 0.47).
With kScale 0.04, how far along u is the ray at height 1 from the pixel's own point, in texels of the 64-texel map?
Keep the sign.
@hint
`along.x = Vt.x / max(Vt.z, 0.05) × kScale` is in uv; a texel is 1/64 of uv.
@worked
`−0.81 / 0.47 = −1.72`, `× 0.04 = −0.0689`, `× 64 = −4.41` texels: towards shrinking u, which on this face is +z,
towards the camera. The march tests the texels from 4.41 texels along down to the pixel's own. Without the division
by Vt.z it would be −2.07, and the shift would not grow as the [[surface]] tips away; Step 12's answer lists what that
shader fails.
@end

@question 14.3 0.1
**Where the clamp does not act.** On the top face's patch that lesson34-nomips.spec reads, Vt.z is between 0.051 and
0.077. Take 0.07: the shift there is how many times Vt.xy, before kScale?
@hint
The shift divides by `max(Vt.z, 0.05)`. Which of the two is larger here?
@worked
`max(0.07, 0.05) = 0.07`, and `1 / 0.07 = 14.3`: the clamp does not act, and the bricks keep their full shift. Held at
the clamp it would be 20; with the clamp at 0.3 the shift is held to 3.3 times over all of the top face, which is the
mistake that patch is there for. The clamp acts only on the face's far edge, where Vt.z is below 0.05.
@end

@question 17 0.5
**How many tests.** With kSteps 16, how many times at most does the march read the height map in its loop?
@hint
The heights are 1 − i / 16 for i from 0 to 16. Count both ends.
@worked
17: heights 1, 15/16, … 1/16 and 0. With `i < kSteps` the last, at height 0, is never tested: 16, and a pixel that no
test stops shows the texel at height 1/16 instead.
@end

@question 13 0.2
**The test that stops.** Take the shift for height 1 as 3.32 texels along u, straight towards the eye. A pixel is on a
brick whose edge is 2 texels away in that direction; past the edge are 3 texels of mortar, then the next brick. Treat
every texel as exactly 0 or 1. With kSteps 32, at which i does the march stop?
@hint
At step i the ray is at height `1 − i / 32` and `3.32 × (1 − i / 32)` texels along. It stops at the first test where
the texel under it is at or above its height: over this brick, that is any height.
@worked
At i = 0 the ray is 3.32 texels along, over the mortar (2 to 5): 0 is below 1, go on. It is over the mortar until
`3.32 × (1 − i / 32)` is below 2, which needs i above 12.72: at i = 13 the ray is at height 0.594 and 1.97 texels
along, over the brick, and stops. The pixel shows the brick, at its side wall: it sees the brick's side, as Step 1's
relief does. With 4 steps the tests are at 1, 0.75 and 0.5, and it stops at the third.
@end

@question 0.83 0.02
**One step, on a brick's blurred edge.** At the front face's middle the shift for height 1 is 3.32 texels along u. One
step, Step 5's way, reads the height under the pixel and shifts by the shift times it. At a pixel whose filtered
height reads 0.25, between a brick and the mortar, how many texels does it shift?
@hint
The shift for height 1, times the height under the pixel.
@worked
`3.32 × 0.25 = 0.83` texels, where the ray, followed from the eye, may meet a brick anywhere up to 3.32 texels along.
Step 5 says why that is barely better than no relief.
@end

## Step 12 · Your shader {think}

@practice
**Draw the cube of bricks with Step 10's march.** Start a file with the declarations, `Shade` and `kScale` this
lesson's measurements used:

```
#version 450

layout(location = 0) in vec2 v_uv;       // the surface coordinate: where on the map
layout(location = 1) in vec3 v_normal;   // the normal, world space, blended
layout(location = 2) in vec3 v_world;    // the surface point, world space

layout(location = 0) out vec4 out_color;

layout(set = 0, binding = 0) uniform sampler2D u_tex;   // height.png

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

// The lesson's colour: the height seen, from dark (mortar, 0) to the brick's colour (1).
vec4 Shade(float h)
{
    return vec4(vec3(0.7, 0.45, 0.35) * (0.25 + 0.75 * h), 1.0);
}

const float kScale = 0.04;   // the height of a texel of height 1, in units of the coordinate
```

The inputs and the push block are Lesson 09's (its Step 5), and `u_tex` is the texture `shadertool` binds, as in
Lesson 27. Then write the rest yourself: the number of steps, 32, and `main`. `main` starts with your frame from
Lesson 33, Step 12, as it is: N, T and B with its handedness. Then come V, Vt and the march. The colour is `Shade` of
the height the march stopped at. Run the three specs with Step 13's commands.

The checks test the cases where the march goes wrong, each at one pixel, a patch, or in the compiled shader:

- **a brick where the flat [[surface]] is mortar**, and mortar the bricks leave visible: the march, the right way up
  the ray;
- **the side face**, where T is −z: V turned into tangent space by the three dot products;
- **a brick's side wall**: enough steps not to jump over it;
- **the plane**, where the handedness is −1: Lesson 33's whole frame;
- **the far top face**: samples filtered from the level the derivatives choose;
- **the top face, on one texture level**: a clamp that holds the shift back only where Vt.z is below 0.05;
- **the compiled shader**: derivatives given to every sample, and a derivative taken with the plain `dFdx`.
  `dFdxFine` and `dFdxCoarse` compile to other instructions, and the check would not find the one it looks for
  (measured, 9 of 10).

Five pieces of Step 10 no check can see, measured in the answer: the clamp itself, V made unit length, `≥` rather
than `>`, i up to kSteps itself, and the derivatives taken before the loop. Keep all five: they are checked only by
reading your code.

**Done when** all ten of `lesson34.spec` pass, both of `lesson34-plane.spec`, and the one of `lesson34-nomips.spec`.
@hint
Work down Step 10's lines. After the frame, V, made unit length; Vt, three dot products; `along`, with the clamp;
the coordinate's derivatives, before the loop. Then the loop, from height 1 down, reading the map with those
derivatives and stopping at the first texel at or above the ray. To see where you stand, draw `Shade` of the height
under the pixel first: four of the cube's checks pass, the bricks flat. If the side face smears, look at Vt; if the
bricks sink, at the sign of the shift; if the plane fails and the cube passes, at the frame.
@answer
```
const int kSteps = 32;       // how many heights the ray is tested at, from 1 down to 0

void main()
{
    vec3 N = normalize(v_normal);
    vec3 dpdx = dFdx(v_world), dpdy = dFdy(v_world);   // how the point moves to the next pixel across, and down
    vec2 duvdx = dFdx(v_uv), duvdy = dFdy(v_uv);       // and how the coordinate moves
    float det = duvdx.x * duvdy.y - duvdx.y * duvdy.x; // how uv turns against the screen
    vec3 dpdu = (dpdx * duvdy.y - dpdy * duvdx.y) / det;   // the world's change per unit of u
    vec3 dpdv = (dpdy * duvdx.x - dpdx * duvdy.x) / det;   // and per unit of v
    vec3 T = normalize(dpdu - N * dot(N, dpdu));       // along the surface, square to N
    float handedness = dot(cross(N, T), dpdv) < 0.0 ? -1.0 : 1.0;   // does cross(N, T) point the way v grows?
    vec3 B = cross(N, T) * handedness;                 // it does now
    vec3 V = normalize(pc.u_camera.xyz - v_world);      // from the surface towards the camera
    vec3 Vt = vec3(dot(V, T), dot(V, B), dot(V, N));    // the same direction in tangent space
    vec2 along = Vt.xy / max(Vt.z, 0.05) * kScale;      // from here to where the ray is at height 1, in uv
    vec2 gx = dFdx(v_uv), gy = dFdy(v_uv);              // taken before the loop, for its samples
    float seen = 0.0;
    for (int i = 0; i <= kSteps; ++i)
    {
        float height = 1.0 - float(i) / float(kSteps); // the ray's height at this step
        seen = textureGrad(u_tex, v_uv + along * height, gx, gy).r;
        if (seen >= height)                            // the first texel at or above the ray
            break;
    }
    out_color = Shade(seen);
}
```

The mistakes the checks were measured against, each made in this answer alone (the maintainer's `turn/variants.out`
and `turn/extra.out`, not in your copy):

- **9 steps, or 4**: nine of ten; the brick's side wall comes out 0.319 or 0.362 where the march gives 0.237. 16 and
  64 steps pass all three specs.
- **No clamp**, or **V not of length 1**: passes all three. The two draw the same picture (Step 10), and change 30
  pixels of the cube by more than 6, by at most 21, all in the top face's first two rows. With mips, a quarter of a
  level moves that face's colours further (Step 9); with one texture level, the clamp changes none of them by more
  than 2. No check here can see it.
- **The clamp at 0.3**: the one-level patch has the mean 0.454, where the march gives 0.498.
- **No division by Vt.z**: eight of ten, one of the plane's two, and not the one-level patch.
- **`>` in place of `>=`**: passes all three. 91 pixels of the cube change by more than 6, by up to 133, all on bricks'
  edges, where the answer's own neighbours differ by 70 or more. With `>` the march takes one more step, and only near
  a brick's edge does that step land anywhere else. Against the 512-step march, {os|48|47} pixels of the front face are more
  than 40 off, against the answer's {os|9|8} (Step 7's table, "32, > not >=").
- **`i < kSteps`**: passes all three. 60 pixels of the cube change by more than 6, by at most 16, all where the
  answer's neighbours differ by 30 or more.
- **The march from the bottom up**, `height = i / kSteps`: six of ten, one of the plane's two, and not the one-level
  patch. The first test, at height 0, always stops it, and the bricks lie flat.
- **The shift turned the wrong way**, `v_uv - along * height`: seven of ten, none of the plane's. The bricks come out
  sunk.
- **Vt = V, left in the world**: seven of ten; it fails three of the side face's checks, among them pixel (206, 76),
  mortar where a brick is, and the plane's frame and the one-level patch.
- **V turned by `mat3(T, B, N)`**: six of ten: it fails the four side-face checks, and the one-level patch; the
  plane passes, where that matrix is its own transpose.
- **`texture()` in the loop**: eight of ten, the two of the compiled shader.
- **`textureLod` at level 0 in the loop**: nine of ten. Every sample has a level, so the checks of the compiled shader
  pass. But the far top face is read from the sharpest level: every pixel of its patch is a brick's top, and the
  spread there is 0, where the march gives 0.053.
- **The derivatives taken in the loop**: passes all three, and changes no pixel on the course's GPU. It is still
  wrong (Step 8).
- **B without the handedness**: all ten on the cube, where the handedness is +1; on the plane, pixel (66, 143) is
  104 in red where the march gives 178.
- **The front face's frame, written in**, T = +x and B = +y: nine of ten, not the one-level patch, and on the plane
  pixel (78, 128) is mortar, 49 in red, where it is a brick.
- **One step**, Step 5's: four of ten, one of the plane's two, and not the one-level patch: as many as no relief.
@end

# Run the checks

## Step 13 · Run the checks {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson34.spec --verbose
```

@tests
A brick seen where the flat [[surface]] is mortar | pixel (119, 160): 178 in red
Mortar the bricks leave visible | pixel (125, 205): 45
The side face's bricks, raised the right way | pixel (163, 76): 178; with V turned by `mat3(T, B, N)`, 91
The side face's mortar, where V is turned the right way | pixel (205, 99): 45
Enough steps to find a brick's side | the mean of 4 by 4 pixels on a brick's side wall between 0.215 and 0.258; 0.237 here, 0.319 with 9 steps
The side face's bricks, where V must be in tangent space | pixel (206, 76): 178
On the top face, far off, the bricks are filtered from the level the derivatives choose | the spread of a patch of 12 by 12 pixels between 0.015 and 0.150; 0.053 here, 0 with `textureLod` at level 0
A derivative is taken, as the frame needs | `OpDPdx`; the march's own `dFdx` meets it too
The samples in the loop are given their derivatives | `OpImageSampleExplicitLod`
No texture() left to choose its own level | no `OpImageSampleImplicitLod`

Then the plane, where the handedness is −1, and the cube on one texture level:

```
shadertool.bat --file yours.frag --check shader-specs/lesson34-plane.spec --verbose
shadertool.bat --file yours.frag --check shader-specs/lesson34-nomips.spec --verbose
```

The plane's two checks: "On the plane, the bricks are raised along v the right way", pixel (66, 143), 178 in red; and
"On the plane, the frame is the plane's own, not the cube's front face's", pixel (78, 128), 178. The one level's
check: "On the top face, the clamp does not hold the relief back", the mean of a patch of 36 by 7 pixels between 0.480
and 0.520: 0.498 here.

Only `lesson34.spec` records its result on the course's progress page. The other two print a heading that also starts
"Lesson 34", and record nothing.

@box At work
Relief from a height map is where two correct GPUs can draw different pictures. On a brick's side, the height of the
texel where the march stops comes from the filter blending a brick and the mortar. It also comes from the mip level
the GPU chooses, which Vulkan lets differ (Step 9's Deeper box). A pixel on a brick's edge can then come out brick on
one GPU and mortar on another. So a test of it reads pixels inside flat patches, where the level [[moves]] the colour
by less than the tolerance, as five of these checks do. It reads a patch's mean where the steps decide, as the wall
check does. Where it must test a [[surface]] seen almost edge-on, which is read from blurred levels, it draws it from
one level only, as `lesson34-nomips.spec` does.
@end

# Going deeper

@details Closer than one step
The march stops at most one step after the ray has gone into the bricks, so where it stops is up to 1/kSteps of the
height off. Two common refinements keep the step count and work harder on that last step. One draws a line between
the heights of the last two tests and finds where it meets the ray. The other makes a few more tests between them,
halving the gap each time. Both
cost a few samples more, only where the ray has met something.
@end

@details What relief cannot do
The march moves which texel a pixel shows, never which pixels the cube covers (Step 1). A brick at the very edge of a
face cannot stand out past it. That is why relief from a height map suits [[surfaces]] whose outline is not seen, a
floor, a wall seen across a room, the ground, and why real geometry is used where an outline shows.
@end

# Where this shows up next

- [Lesson 35](lesson:35) returns to the light: what Blinn–Phong, the light of Lesson 09, gets wrong about light, and
  why.
