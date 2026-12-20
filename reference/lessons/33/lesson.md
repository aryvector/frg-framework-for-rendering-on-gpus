lesson: 33
title: Tangent space and normal mapping
emoji: 🧭
kind: Shader
time: about an hour and three quarters: ten minutes of warm-up, forty of reading with measurements, then six questions and one shader of your own.

# Warm-up

One fixit from Lesson 32, about ten minutes. A colleague's object pass gives every object the wrong numbers, and
validation layer 1.4.357 reports nothing: before you open a hint, write down which binding the first dynamic offset goes to.

@fixit 32a

# Before you start

@outcome
What a normal map holds, and why its directions are relative to the [[surface]]. How three vectors, T, B and N, turn
them into the world. How to build those three from the derivatives of the [[surface]]'s position and coordinate
when the mesh has no tangents, and why B needs a sign. Measured on the course's GPU, at five points of a bump: the
plane lit with its own normal, and with the map's normal used as it is. Also with the frame, and with the frame's B
the wrong way round. Then you work the frame with numbers, and write it yourself with no lines given. The seven
checks in `shader-specs/lesson33.spec` pass, and the five of `shader-specs/lesson33-sphere.spec`, on Lesson 09's
low-poly sphere, where the mistakes the plane cannot see show.

**Time:** about an hour and three quarters. Ten minutes of warm-up, forty of reading with measurements, then six
questions and one shader of your own, with no lines given.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A normal for every texel {background}

Three things from earlier lessons come first, because every step of this one uses them.

- A *normal* is the direction straight out of a [[surface]] at one point, of length 1. Lesson 09 lit a sphere with it:
  how much light a point sends back depends on the angle between its normal and the direction to the light (Lesson
  09, Step 2).
- A mesh stores a normal at each vertex, and the rasteriser blends the three corners' values for every pixel of a
  triangle (Lesson 03, Step 4). That *blended normal* changes smoothly across a triangle, so the lighting can show no
  more detail than the triangles have.
- A *texture* is an image a shader reads, one *texel* at a time: `texture(u_tex, uv)` reads it at the coordinate `uv`,
  from 0 to 1 across the image and down it (Lesson 27, Step 1).

A {{normal map|normal-map|normal map,normal maps|A texture whose texels are directions: at each texel, the normal to light that point of the surface with, stored as a colour.}}
gives the lighting more detail than the triangles: each texel holds a direction, the normal to light that point with.
A direction has three numbers from -1 to 1. A texel has three channels, each stored as a whole number from 0 to 255,
which `texture()` reads as 0 to 1 (255 as 1.0, 128 as 0.502). So a normal n is stored as (n + 1) / 2, and read back
as `rgb * 2 - 1`:

@figure decode

This lesson's map, `normalmap.png`, is 64 by 64: a round bump in the middle of a flat square. Its texels along the
middle row and down the middle column, decoded:

@terminal renders/make.out 1-20

Outside the bump every texel is (128, 128, 255), which decodes to (0.004, 0.004, 1.0): straight out, to within one
step of 8 bits (an exact 0 would need 127.5). On the bump the directions lean away from its middle: along the row, x
runs from -0.553 on the left to +0.592 on the right; down the column, y runs the same way, from row 16 to row 48. The
bump is a dome.

Each measurement on this page was made with `shadertool` on the course's software GPU, Mesa's lavapipe on Windows 11,
`llvmpipe (LLVM 21.1.7, 256 bits)` (Lesson 02, Step 5). The outputs it shows are in `lessons/renders/33/make.out`.

@details Deeper: how the measurements were made
Seven of the maintainer's scripts (not in your copy) made the numbers on this page: `measure33.py`, whose output is
`make.out`; `across.py`, whose output is `across.out` (Step 10); `turn/length.py` (Step 10); `turn/questions.py`, which
works Step 11's answers; `turn/variants.py`, behind the mistakes of Steps 11 and 12; `turn/levels.py` (Step 13); and
`commands.py`, which types Step 13's commands as printed, whose output is `commands.out`. Each script that runs
`shadertool` records that every run had the validation layer (Lesson 10, Step 5: the layer that checks every call
against Vulkan's rules). A render with `--strict` exits with an error on any validation error; a run with `--check`
counts a validation error as one more failing check, so its total would not read "of 7" or "of 5". Every render
exited without an error, every total reads "of 7" or "of 5", and Step 13's commands reported no validation error.
`make.out`'s sections "the validation layer of the renders above" and "the GPU (shadertool --info)" name the layer,
1.4.357, and the GPU.
@end

Which way do the rows run in the shader's coordinates? `texture()` at the centres of two texels, against the file:

@terminal renders/make.out 21-23

The same colours exactly, so nothing converts the numbers between the file and the shader. `shadertool` makes its
textures `VK_FORMAT_R8G8B8A8_UNORM`, a format that reads each stored byte c as c / 255 (Lesson 49 has formats in
full). An sRGB format would not: it stores colours on a curve meant for the eye, and converts each byte through that
curve as it is read (Lesson 46), which would bend every direction. A normal map is read through a UNORM format. And
v = 0 is the first row of the file: v grows down the image, and so does the map's y.

@details Deeper: what glTF says
glTF, a common file format for 3D models, says so of its normal maps: "The normal texture MUST be encoded with the
linear transfer function." (glTF 2.0 specification; the passage is kept in `lessons/renders/33/quotes.excerpt.txt`.)
@end

## Step 2 · The plane, and five points on it {background}

The lesson draws `shadertool`'s plane: four vertices at y = 0, x and z from -1 to 1, every normal (0, 1, 0), and the
coordinate uv = ((x + 1) / 2, (z + 1) / 2). So u grows along +x, to the right, and v along +z, towards the camera. The
camera is Lesson 09's, at (0, 1.2, 3.5), the light at (3, 4, 2), and the map covers the plane once. Five points of the
map, and the pixels of a 256 by 256 picture they land on (found by drawing uv as a colour and reading it back):

@terminal renders/make.out 24-29

The light is Lesson 09's Lambert (its Step 2). L is the direction from the point to the light, made of length 1, and
the diffuse term is `max(dot(n, L), 0.0)`: the cosine of the angle between the normal n and L, and 0 for a point that
faces away. This lesson adds a constant 0.08 to it, the ambient light of Lesson 09, Step 1, which keeps the side facing
away from black, and multiplies by an orange, (0.9, 0.5, 0.3). Lit with the plane's own normal:

@image 33-flat.png The plane lit with its own normal: one flat orange, a little brighter towards the light on the right.

The numbers that follow are the red channel at the five pixels: the plane's orange is mostly red, so red [[moves]] the
most.

## Step 3 · The map's normal used as it is {background}

The first thing to try is the map's normal as the normal: decoded as in Step 1, made unit length, in place of the
plane's. The red at the five points, for four ways of lighting the plane (this step reads the first two
columns; Steps 4 and 6 the other two):

@terminal renders/make.out 30-38

@image 33-raw.png The map's normal used as a world direction: the whole plane darker, the bump dark on its far and left sides, its near and right rim brightest.

Outside the bump the plane goes from 204 to 111. There the map holds (0, 0, 1), and used as a world direction, (0, 0,
1) is +z: towards the camera, not up out of the plane. The map's (0, 0, 1) does not mean +z; it means "straight out of
the [[surface]]", whichever way the [[surface]] faces. Its x means "the way u grows along the [[surface]]", and its y "the way v
grows". Those three directions of one point of a [[surface]] are its
{{tangent space|tangent-space|tangent space|The three directions of one point of a surface: T where u grows and B where v grows, both along the surface, and N out of it. A normal map's directions are given in them.}}.
It is what lets one map serve a floor, a wall and a curved pillar alike: a map of world directions would fit one
[[surface]], facing one way.

## Step 4 · Three vectors, one rotation {background}

The tangent space of a point is three vectors: T, the way u grows; B, the way v grows; N, out of the [[surface]]. Each
is of length 1, and each is *square to* the other two: at right angles to it, as the edges of a box are. Put as the
columns of a matrix, they turn the map's direction into the world's:

@figure frame

A `mat3` is a matrix of three columns, each a `vec3` (Lesson 17, Step 6). `mat3(T, B, N)` takes its arguments as those
columns. A matrix times a vector takes each column as many times as the vector's number for it says: `mat3(T, B,
N) * tn` is `tn.x` times T, plus `tn.y` times B, plus `tn.z` times N. For a flat texel, (0, 0, 1), that is N itself:
the [[surface]] lit as if there were no map. On this plane T is (1, 0, 0), because u grows along +x; B is (0, 0, 1),
because v grows along +z; and N is (0, 1, 0).

That is the third column of Step 3's output, "tbn". Outside the bump, 204, the same as the plane's own normal. The
right of the bump, whose normal leans to +x, towards the light at x = 3: 232, brighter. The left: 102. The far side,
leaning to -z, away from the light at z = 2: 112. The near side: 204, brighter than the plane's 193.

@image 33-tbn.png The map's normal turned by the frame: the plane as before outside the bump, and the bump lit as a dome, bright on the right and the near side, dark on the left and the far side.

Three vectors of length 1, square to one another, turn a direction without stretching it. The result is still made
unit length once more: the map's numbers are 8 bits each, and (0.592, 0.020, 0.804) from Step 1 is 0.999 long, not 1.

## Step 5 · The frame from derivatives {background}

`shadertool`'s vertices carry a position, a normal and a coordinate: no tangent. N is the normal, blended. T and B
come from derivatives. Lesson 07, Step 4: fragment shaders run in quads, two by two pixels at the same instruction, so
a pixel can read how different a value is at its neighbour. For a value `a`, `dFdx(a)` is how much `a` changes from
one pixel to the next across the screen, and `dFdy(a)` to the next one down. So if `a` is 0.30 at one pixel and 0.34
at the next one across, `dFdx(a)` is 0.04.

Call the point on the [[surface]] P: `v_world`, a `vec3` (Lesson 09, Step 5). From one pixel to the next one across, P [[moves]] by
`dFdx(v_world)`, written dP/dx, and the coordinate by `dFdx(v_uv)`: du/dx and dv/dx. To the next one down, by dP/dy,
du/dy and dv/dy. What the frame needs is different: dP/du, how far P [[moves]] when u grows by 1 and v stays, and
dP/dv, the same for v. Near one point the [[surface]] is flat enough that every step of P is a step along u plus a
step along v. So each of the two screen steps gives one equation, and two equations give the two unknowns:

@figure solve

With numbers, made up so that a pixel across changes v as well as u, as it does on the plane once the camera has
turned: one pixel across, P [[moves]] by dP/dx = (12, 0, 2) thousandths and uv by du/dx = 6 and dv/dx = 1; one pixel
down, by dP/dy = (1, 0, 16) and du/dy = 0.5, dv/dy = 8. The rule is the plane's own, u = (x + 1) / 2 and v = (z + 1) /
2, so each uv step is half the x or z step. Step 11 solves these for dP/du and dP/dv.

The solution divides by one number, *det* = du/dx × dv/dy − dv/dx × du/dy. On this plane, where a pixel across
changes u and not v, it is du/dx × dv/dy, and positive. Its sign says which way uv turns on the screen; Step 7 shows
what it does.

dP/du is the way u grows: T, before it is made of length 1 and square to N. On a curved mesh, N is
blended from the vertices and dP/du comes from the flat triangle, so the two need not be exactly square. `dot(a, b)`
multiplies two vectors part by part and adds (Lesson 04, Step 5); with N of length 1, `dot(N, a)` is how far a vector
`a` reaches along N. Taking that part away, dP/du − N (N · dP/du), leaves the part in the [[surface]]. That is one step of
what is called *Gram–Schmidt*: with N = (0, 1, 0) and dP/du = (2, 0.2, 0), N · dP/du is 0.2, and (2, 0.2, 0) − 0.2 N = (2, 0, 0). Then it is
normalized. On this plane, T drawn as a colour (`T * 0.5 + 0.5`), and B as Step 6 makes it:

@terminal renders/make.out 39-41

One colour each over the whole plane: T = (1, 0, 0) and B = (0, 0, 1) at every pixel. The plane's own frame of Step 4,
worked out from nothing but how the position and coordinate change across the screen.

## Step 6 · Which way B points {background}

B is the direction across T in the [[surface]], and there are two of those, one the opposite of the other. The
*cross product* finds one. `cross(a, b)` is a vector square to both a and b, worked part by part as
(a.y b.z − a.z b.y, a.z b.x − a.x b.z, a.x b.y − a.y b.x). When a and b are of length 1 and square to each other, it is
of length 1 too; and `cross(b, a)` is its opposite. With N and T, `cross(N, T)` is across T and in the [[surface]],
and the other choice is `cross(T, N)`:

@figure hand

On this plane `cross(N, T)` is `cross((0, 1, 0), (1, 0, 0))` = (1 × 0 − 0 × 0, 0 × 1 − 0 × 0, 0 × 0 − 1 × 1) =
(0, 0, -1): the far edge. v grows towards the near one. The fourth column of Step 3's output, "cross", is the frame with
`B = cross(N, T)`: the left and the right, 98 and 227, within a few steps of the frame's 102 and 232, because T is
right. But the far side is 210 and the near side 142, where the frame gives 112 and 204: the two are swapped, and the
bump is lit as if the light were behind it.

@image 33-cross.png The frame with B the wrong way round: left and right as before, but the far side of the bump bright and the near side dark.

Which of the two B must take is the frame's
{{handedness|handedness|handedness|Which of the two directions across T a frame's B takes: +1 when cross(N, T) points the way v grows, -1 when it points the other way.}}:
+1 when `cross(N, T)` points the way v grows, -1 when it points the other way. dP/dv from Step 5 is the way v grows,
so the sign is that of the dot product (N × T) · dP/dv. It depends on how the coordinates were laid out, not on the
[[surface]], so it is worked out, never assumed. `shadertool`'s own meshes differ in it: the sign of `det` and the
handedness at every pixel of the plane and of the sphere,

@terminal renders/make.out 71-73

-1 at every pixel of the plane, +1 at every pixel of the sphere (whose `det` is negative everywhere, with nothing
mirrored: its v runs down the screen as the plane's does, but its u grows to the left). A sign assumed right for one is
wrong for the other.

@details Deeper: where a model file keeps the handedness
glTF stores it in each vertex. Its tangents are "XYZW vertex tangents where the XYZ portion is normalized, and the W
component is a sign value (-1 or +1) indicating the handedness of the tangent basis", and "The bitangent vectors are
computed by taking the cross product of the XYZ components of the normal and tangent vectors and multiplying that cross
product by the W component of the tangent." (glTF 2.0 specification, kept in `lessons/renders/33/quotes.excerpt.txt`;
its bitangent is this lesson's B.) By that rule, this plane's vertices would carry a W of -1.
@end

## Step 7 · Mirrored coordinates {background}

A model that is the same on its left and its right often uses one half of a texture for both halves of itself: on one
of them u runs the other way. The plane with u' = 1 - u, which runs from right to left, at the same five points. With
the frame of Steps 5 and 6, and with the same frame worked out without the division by `det`:

@terminal renders/make.out 42-48

@image 33-mirror.png,33-mirror-nodet.png Mirrored coordinates. Left, with the division by det: the bump lit as before. Right, without it: the bump lit from the wrong side, dark on the right and the near side.

`det`'s sign says which way uv turns on the screen: positive on this plane, where u grows to the right and v down
the screen. Negative on its mirror image, where u' shrinks to the right. With the division, the bump is lit as before,
to within 1: dP/du comes out as -x, which is where u' grows, and the map's x, read from the other end, turns the right
way. Without it, as a frame that only normalizes might be written, dP/du keeps pointing +x, and dP/dv turns round
too, to −z; the handedness follows dP/dv, so B comes out the wrong way as well:

@figure mirror

Both of the map's x and y are then turned against their meaning: left and right swap (226 and 121), and so do far and
near (213 and 145). Normalizing takes away the size of `det`, never its sign.

This lesson's checks draw the plane unmirrored, where `det` is positive and the handedness -1, so they cannot see
every mistake. Run on the final frame and on frames wrong in one way each:

@terminal renders/make.out 59-70

Of the frames, four pass all seven: without the division, with the sign assumed (`cross(T, N)`, right for this plane
only), with `B = cross(N, T)` and the map's y negated to make up for it, and without Gram–Schmidt (on a flat plane dP/du is
square to N already). ("flat" and "raw" are the first two columns of Step 3: they take no derivatives, so they fail
the two checks on the compiled shader as well.) The sphere, where `det` and the handedness have the other signs
(Step 6), shows three of them, of which "tn.y flip" draws the same sphere as the sign assumed:

@terminal renders/make.out 74-79

@image 33-sphere-tbn.png,33-sphere-nodet.png,33-sphere-assumed.png The sphere lit with normalmap.png at time 0: first the final frame; second, without the division by det, most of the sphere dark; third, with the sign assumed, the lit and dark sides of the bump's edge swapped.

A missing Gram–Schmidt changes no pixel by more than 2 even there: the sphere is fine enough for dP/du to be almost
square to N. On Lesson 09's low-poly sphere, 6 rings and 12 sectors, the blended N and the flat triangles part more:

@terminal renders/make.out 80-81

354 pixels off by more than the checks' tolerance of 6, by up to 10, where the fine sphere's largest difference was 2:
small, but past what a check allows, so keep it. That is why the sphere's checks draw this low-poly sphere, whose
`det` and handedness have the fine sphere's signs at every pixel (Step 13 has the count): there all four mistakes
show.

## Step 8 · Seams {background}

Lesson 27, Step 8: an artist cuts a model's [[surface]] along chosen edges to lay it flat in the image. So where the
coordinates are cut, one position needs two vertices, one with each side's coordinate. `shadertool`'s sphere has 97
vertices in each ring for 96 sectors: the first and the last of a ring are at the same position, on the +x side, one
with u = 0 and one with u = 1. At time 3.927 the camera, at (3.5, 1.2, 0), faces that cut. Along row 128, u, and T
drawn as a colour:

@terminal renders/make.out 49-58

@image 33-sphere-seam-T.png T from derivatives over the sphere facing its seam, drawn as a colour: a smooth blend from blue on the left to pink on the right, with no line where u jumps.

u jumps from 0 to 1 between columns 127 and 128. T does not: its red goes from 126 to 129, a step of 3, where the steps
beside it are 1 and 2. Derivatives are never taken across two triangles. Lesson 07, Step 5: a quad on a triangle's
edge is still run as four pixels, and those outside the triangle are helpers, whose values are blended from that
triangle's own corners. So every pixel's T comes from a triangle whose coordinates run evenly, and on each side of
this cut they run the same way.

So what differs across a cut is where the map is read, and, on a mirror cut (Step 7), the frame too. T points one way
on one side and the other way on the other. The frame from derivatives works itself out for each triangle, on either
side.

# Part 2 · Where the code goes

## Step 9 · The task {background}

**Light the plane with `normalmap.png`'s normals, turned into the world by a frame you work out from `dFdx` and
`dFdy`.** Part 3 puts the frame together, has you work it with numbers, and then leaves the shader to you. The checks
draw the plane 256 by 256 at time 0, with `normalmap.png`. They read the colour at the five pixels of Step 2, within 6
in each channel; the colours they expect are the frame's, Step 3's "tbn" column. A second spec,
`lesson33-sphere.spec`, draws Lesson 09's low-poly sphere, where the mistakes the plane cannot see show (Step 7).
Step 12 lists every case the two test, and Step 13 runs them.

# Part 3 · Work it out

From here this lesson gives no lines. It gives the frame whole, asks you to work it with numbers first, then asks for
the shader, and the checks say whether it does what the maths says. A hint and the answer wait behind each question
and the task.

## Step 10 · The frame, whole {background}

Steps 1 to 7 each gave one piece. Put together, for one pixel:

```
det    = du/dx × dv/dy  −  dv/dx × du/dy
dP/du  = (dP/dx × dv/dy  −  dP/dy × dv/dx) / det
dP/dv  = (dP/dy × du/dx  −  dP/dx × du/dy) / det
T      = dP/du − N (N · dP/du), made unit length
B      = (N × T) × the sign of (N × T) · dP/dv
tn     = the map's colour × 2 − 1
n      = tn.x T + tn.y B + tn.z N, made unit length
colour = Light(n)
```

`×` between two numbers, or a vector and a number, is a product; `N × T` between two vectors is the cross product,
`cross(N, T)`; `·` is the dot product. Every symbol:

| Symbol | What it is | From | On this plane |
|---|---|---|---|
| `N` | out of the [[surface]], unit length | the blended normal, normalised (Lesson 09) | (0, 1, 0) |
| `dP/dx`, `dP/dy` | how far the [[surface]] point [[moves]] to the next pixel across, and to the next one down | the derivatives of `v_world` (Lesson 07, Step 4) | small, and different at every pixel |
| `du/dx`, `dv/dx`, `du/dy`, `dv/dy` | how far the coordinate [[moves]], across and down | the derivatives of `v_uv` | half of dP/dx's and dP/dy's x and z, because u = (x + 1) / 2 and v = (z + 1) / 2 |
| `det` | which way, and how much, uv turns against the screen | Step 5 | positive |
| `dP/du`, `dP/dv` | how the point [[moves]] per unit of u, and per unit of v: the way each grows along the [[surface]] | Step 5's two equations, solved | worked out in Step 11 |
| `T` | where u grows, unit length and square to N | Step 5 | (1, 0, 0) |
| `B` | where v grows, unit length | Step 6 | (0, 0, 1) |
| `tn` | the map's normal, in tangent space | the texel, decoded (Step 1) | about (0, 0, 1) outside the bump |
| `n` | the normal to light with, in the world | Step 4 | N outside the bump |

@figure whole

What each part guards against, where Steps 1 to 7 did not already say it:

- **`N`, normalised**: the blended normal is shorter than 1 between vertices (Lesson 09, Step 4). On this plane every
  vertex has the same normal, but a shader is not written for one mesh.
- **Both derivatives, across and down** (Step 5): on this plane at time 0, as the checks draw it, a pixel across
  changes u alone. But with the camera turned, at time 1, it changes v too, by up to 0.0043 (measured,
  `lessons/renders/33/across.out`). That is why the plane's checks cannot see T taken from the step across alone, and
  the sphere's can.
- **Only the sign of (N × T) · dP/dv**, so B stays of length 1. The dot product itself is the length of dP/dv times a
  cosine, and dP/dv is not of length 1 (Step 11 works out how long it is on this plane).
- **Made unit length at the end**: besides the 8 bits of Step 4, the filter shortens the map's normal. Between two
  texels that point different ways, `texture()` blends them (Lesson 28), and a blend of two directions is shorter than
  either, as Lesson 09's blended normal was. Measured on the plane, the map's normal as `texture()` returns it is as
  short as 0.896, on the bump's rim, where a steep texel meets a flat one.

## Step 11 · Work it with numbers {think}

Each answer is a number. Type it and press Check; the page keeps nothing. Work each one on paper or with a calculator
before you look at a hint.

@question -0.412 0.005
**One texel, decoded.** `normalmap.png`'s texel in column 20 of the middle row holds rgb (75, 130, 244). What is the x
of the direction it stores?
@hint
`texture()` reads 75 as 75 / 255. Then Step 1's decoding: times 2, minus 1.
@worked
`75 / 255 = 0.294`, and `0.294 × 2 − 1 = −0.412`. Negative: the direction leans towards shrinking u. Column 20 is left
of the middle, column 32, so this is the bump's left slope leaning left, out of the dome, as Step 1's row says.
Undecoded, 0.294 would lean right, as every direction would: towards (1, 1, 1). Step 12's answer lists what the checks
measure for each mistake.
@end

@question 47.5 0.05
**det, from a pixel's steps.** Take Step 5's steps, in thousandths: one pixel across, the point [[moves]] by (12, 0, 2)
and uv by (6, 1); one pixel down, by (1, 0, 16) and (0.5, 8). What is `det`, in millionths?
@hint
`det = du/dx × dv/dy − dv/dx × du/dy`. Across, du/dx is 6 and dv/dx is 1; down, du/dy is 0.5 and dv/dy is 8.
@worked
`6 × 8 − 1 × 0.5 = 48 − 0.5 = 47.5`. Positive: u grows to the right on the screen and v down it, as Step 7 said of this
plane. The two products are subtracted, not added (48.5). Taken the other way round, −47.5, the sign would turn T
and B round where nothing is mirrored.
@end

@question 2 0.02
**dP/du, solved.** With the same steps, what is the x component of `dP/du`?
@hint
`dP/du = (dP/dx × dv/dy − dP/dy × dv/dx) / det`. For x: dP/dx's x is 12, dP/dy's is 1.
@worked
`(12 × 8 − 1 × 1) / 47.5 = 95 / 47.5 = 2`, and its z is `(2 × 8 − 16 × 1) / 47.5 = 0`: `dP/du = (2, 0, 0)`, straight
along x, 2 long because the plane is 2 units wide and u covers 1 over it (u = (x + 1) / 2). Not divided by `det` it
would be 95; made unit length it would be 1, which is T, not dP/du. The step across alone, `(12, 0, 2) / 6`, is
(2, 0, 0.333): tilted towards z, because with these steps one pixel across [[moves]] v as well as u. The second
equation takes v's part out.
@end

@question -2 0.05
**Which way `N × T` points.** On the plane, `N = (0, 1, 0)` and `T = (1, 0, 0)`. Solve `dP/dv` from the same steps,
then: what is `(N × T) · dP/dv`?
@hint
`dP/dv = (dP/dy × du/dx − dP/dx × du/dy) / det`. And `N × T` part by part, as Step 6 worked it.
@worked
`dP/dv = ((1, 0, 16) × 6 − (12, 0, 2) × 0.5) / 47.5 = (0, 0, 95) / 47.5 = (0, 0, 2)`, and `N × T = (0, 0, −1)`: the
far edge. Their dot product is −2: negative, so `N × T` points against the way v grows, the handedness is −1, and
B = −(0, 0, −1) = (0, 0, 1). Without the handedness, B = `N × T` swaps the far and near sides, as Step 6 measured.
Multiplied by −2 itself instead of its sign, B would be 2 long.
@end

@question -2 0.02
**The mirror image.** The same pixel on the plane mirrored, u' = 1 − u: the point's steps are the same, and uv [[moves]]
by (−6, 1) across and (−0.5, 8) down. What is the x component of `dP/du'`?
@hint
`det` first, with the new du/dx and du/dy. The numerator for x does not change: it uses only v's steps.
@worked
`det = −6 × 8 − 1 × (−0.5) = −47.5`, and the x numerator is `12 × 8 − 1 × 1 = 95` as before, so `dP/du' = −2`: −x, the
way u' grows. Without the division it stays +95, which normalises to +1: T points where u' shrinks, the frame of
Step 7's figure without det. On the plane the checks draw, `det` is positive, and that mistake passes; on
`shadertool`'s spheres, where `det` is negative at every pixel (Step 6, Step 13), it fails.
@end

@question -0.552 0.005
**The far side, turned.** The map's texel in column 32, row 16, on the bump's far side, decodes to
(0.020, −0.553, 0.835). Turned by this plane's frame, T = (1, 0, 0), B = (0, 0, 1), N = (0, 1, 0), and made unit length:
what is the z of `n`?
@hint
`n = tn.x T + tn.y B + tn.z N`: each of T, B and N has one 1 in it, so each of `tn`'s three numbers lands in one of
n's. Then divide by the length.
@worked
`n = 0.020 (1, 0, 0) − 0.553 (0, 0, 1) + 0.835 (0, 1, 0) = (0.020, 0.835, −0.553)`, 1.002 long, so made unit length its
z is −0.552. The normal leans to −z, away from the light at z = 2, and the far side, which leans the same way and
which the check reads at pixel (127, 120), is dark. With B the wrong way round it is +0.552 and that side is lit (Step
6). Used as a world direction without the frame, the map's z, 0.835, would be the z: towards the camera, the "raw"
column of Step 3. (Not made unit length, the z is −0.553. The page takes that too: it is 0.001 away, less than this
question can tell apart. Step 10 says where the length matters.)
@end

## Step 12 · Your shader {think}

@practice
**Light the plane with the map's normal, turned into the world by Step 10's frame.** The mesh brings no tangents: T and
B come from the derivatives of `v_world` and `v_uv`, and B's sign is worked out, never assumed. Start a file with the
declarations and the light this lesson's measurements used:

```
#version 450

layout(location = 0) in vec2 v_uv;       // the surface coordinate: where on the map
layout(location = 1) in vec3 v_normal;   // the normal, world space, blended
layout(location = 2) in vec3 v_world;    // the surface point, world space

layout(location = 0) out vec4 out_color;

layout(set = 0, binding = 0) uniform sampler2D u_tex;   // normalmap.png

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

// The lesson's light: Lambert from the light's position (Lesson 09), in the plane's orange, with a little ambient.
vec4 Light(vec3 n)
{
    vec3 L = normalize(pc.u_light.xyz - v_world);
    float diffuse = max(dot(n, L), 0.0);
    return vec4(vec3(0.9, 0.5, 0.3) * (0.08 + diffuse), 1.0);
}
```

The inputs and the push block are Lesson 09's (its Step 5), and `u_tex` is the texture `shadertool` binds, as in
Lesson 27. Then write `main` yourself: its colour is `Light` of the turned normal. Run both specs with Step 13's two
commands.

The checks test the cases where a frame goes wrong, each at one pixel or in the compiled shader:

- **outside the bump**, where the map is flat: its (0, 0, 1) must come out as N, the plane as if there were no map;
- **the left and the right of the bump**: T must point where u grows;
- **the far and the near side**: B must point where v grows, which on the plane is against `N × T`;
- **the low-poly sphere**, where `det` is negative and the handedness +1: a division left out, or a sign that suits
  the plane only, shows there and not on the plane;
- **the bump's rim on that sphere**, where the map's normal comes out short (Step 10): the `normalize` at the end;
- **a strip of that sphere** where the blended N and the flat triangle part: N's part taken away from dP/du;
- **the compiled shader**: both derivatives are taken, with the plain `dFdx` and `dFdy` (`dFdxFine` and `dFdxCoarse`
  compile to other instructions, and the checks would not find the one they look for: measured, 5 of 7).

**Done when** all seven of `lesson33.spec` pass, and all five of `lesson33-sphere.spec`.
@hint
Work down Step 10's figure, a line each: N; the four derivatives; `det`; dP/du and dP/dv, each divided by it. Then T,
the part of dP/du square to N, made unit length, and B, across T, with the sign of Step 6. Then the map's normal,
decoded, turned by T, B and N, made unit length, and lit. To see where you stand, light with N alone first: the check
outside the bump passes, and the bump is not there. If the far and near sides come out swapped, B points the wrong
way. If the plane passes and the sphere does not, look at `det`, at where B's sign comes from, and at the two lines
that make something unit length. Each check's hint names the piece to look at.
@answer
```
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
    vec3 tn = texture(u_tex, v_uv).xyz * 2.0 - 1.0;
    vec3 n = normalize(mat3(T, B, N) * tn);            // the map's normal, turned into the world
    out_color = Light(n);
}
```

Each line is a row of Step 10. The `? :` picks between two constants: glslang compiles it to a select, `OpSelect`, not
a branch (Lesson 12, Step 5; counted in `make.out`'s last section, the answer disassembled). The handedness could
as well be `sign(...)`, except where the dot product is exactly 0, where `sign` gives 0 and B would vanish.

The mistakes the checks were measured against, each made in this answer alone (the maintainer's `turn/variants.py`
and `turn/variants.out`, not in your copy):

- **`B = cross(N, T)`, without the handedness**: five of seven on the plane, the far and near sides swapped as Step 6
  measured them. The sphere passes all five: its handedness is +1.
- **B's sign assumed, `cross(T, N)`**: all seven on the plane, which it suits; none of five on the sphere, pixel
  (115, 94) 129 in red where the frame gives 237.
- **The sign made up by the map**, `cross(N, T)` with the map's y negated: the same, all seven and none of five; on
  the sphere it draws the same picture as the sign assumed.
- **No division by `det`**: all seven on the plane, one of five on the sphere, where pixels (115, 94) and (132, 109)
  are 18 in red, only the ambient light.
- **T from the step across alone**, `dP/dx` in place of `dP/du`: all seven on the plane, whose u happens to grow
  across the screen. One of five on the sphere, whose u grows to the left: (115, 94) is 80 in red.
- **The handedness as a length**, B times the dot product itself: the far side 52 in red; five of seven, and two of
  five on the sphere.
- **The matrix transposed**, its rows and columns swapped, `transpose(mat3(T, B, N)) * tn`: all seven on the plane,
  where swapping them changes nothing (its columns +x, +z and +y). Three of five on the sphere, (115, 94) 220 in red.
- **No Gram–Schmidt**, `T = normalize(dpdu)`: all seven on the plane, four of five on the sphere. The strip check
  fails: its mean brightness is 0.422 where the frame gives 0.441, every pixel of it 7 to 9 levels darker in red. On
  the fine sphere no pixel changes by more than 2.
- **No `normalize` at the end**: all seven on the plane, where it changes 241 pixels by more than 6, by up to 23, all
  on the bump's rim: about 21 to 24 texels from its middle, where the bump ends at about 22; four of five on the
  sphere, the rim's pixel (152, 113) 224 in red where the frame gives 242. Darker, because a short normal gives a
  smaller dot product.
- **The map not decoded**: two of seven, only the two on the compiled shader. Outside the bump, (178, 128), is 248 in
  red where the frame gives 204; one of five on the sphere.
- **The map's normal used as a world direction**, `normalize(tn)`: two of seven, Step 3's "raw" column; none of five
  on the sphere.
- **Lit with N, the map read but not used**: three of seven, the plane as Step 2 lit it; one of five on the sphere.
@end

# Run the checks

## Step 13 · Run the checks {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson33.spec --verbose
```

@tests
The side of the bump that faces the light is brighter | pixel (152, 128): 232 in red
The side that faces away is darker | pixel (103, 128): 102
The far side of the bump is darker | pixel (127, 120): 112
The near side is brighter | pixel (127, 136): 204
Outside the bump the [[surface]] is unchanged | pixel (178, 128): 204
The frame comes from the change across | `OpDPdx`
And from the change down | `OpDPdy`

Then the sphere. A spec draws one mesh, so the low-poly sphere of Step 7 has a spec of its own,
`shader-specs/lesson33-sphere.spec`:

```
shadertool.bat --file yours.frag --check shader-specs/lesson33-sphere.spec --verbose
```

Its five checks are the sphere's cases of Step 12: four read a pixel of the bump, and the fifth the mean brightness of
a strip of 4 by 18 pixels. On the final frame and on the wrong ones of Step 7, with a frame that leaves out the last
`normalize` beside them:

@terminal renders/make.out 82-97

@details Deeper: how wide the strip's range is, and why
The strip's range, 0.432 to 0.470, reaches 0.009 below the 0.441 measured here: about 2.2 levels of mean brightness,
each about 1.6 levels of red in this strip. A missing Gram–Schmidt darkens it by about 5 such levels, to 0.422.
Measured, the answer's mean stays 0.441 with the mip level the map is read from (Lesson 29: level 0 is the map at full
size, and each level after it half the width and height of the one before) [[moved]] by −1 to +1, read from level 0
alone, and with coarse or fine derivatives (Lesson 07, Step 4). The range is wide above, where the mistakes already
fail other checks. It was measured on the course's GPU only.
@end

To see your sphere as the checks do, and the fine sphere beside it:

```
shadertool.bat --file yours.frag --geometry sphere-low --texture shader-specs/normalmap.png --headless --out low.png --size 256 256
shadertool.bat --file yours.frag --geometry sphere --texture shader-specs/normalmap.png --headless --out sphere.png --size 256 256
```

`sphere.png` should look like the first sphere of Step 7, not the second (no division by `det`) or the third (a sign
assumed).

Only `lesson33.spec` records its result on the course's progress page. `lesson33-sphere.spec` prints a heading that
also starts "Lesson 33", and records nothing, so a pass on the sphere never hides a failure on the plane.

@box At work
A normal map is made by a tool, against a frame of that tool's choosing, and it looks right only when it is read with
the same frame. That is why file formats name one: glTF says that "When tangents are not specified and the material
has a normal texture, the tangent vectors are calculated using the default MikkTSpace algorithms with the vertex
positions, normals (specified or generated as mentioned above), and texture coordinates associated with the normal
texture". MikkTSpace is a published algorithm that works out a mesh's tangents from its positions, normals and
coordinates. This lesson's frame from derivatives is another construction. On a flat plane the two should agree,
because both come down to the direction of dP/du and the side dP/dv is on. On a curved mesh with a map made for
MikkTSpace, read it with MikkTSpace's tangents. MikkTSpace was not run here: neither the agreement on a plane nor how
far apart the two are on a curved mesh was measured.
@end

# Going deeper

@details A map whose y runs the other way
`normalmap.png`'s y grows with v, down the image (Step 1). A map made by another tool may store y the other way,
towards shrinking v. Read with this lesson's frame, such a map swaps the far and near sides of every bump, as the
wrong sign of Step 6 did, and the cure is `tn.y = -tn.y` after decoding. Which way a map's y runs belongs to the tool
that made it: check one texel whose direction you know, as Step 1 did with this map.
@end

@details Tangents in the vertices
A mesh that carries a tangent in each vertex hands the shader T and the handedness, already worked out, and the shader
only blends them and computes B. That costs four numbers a vertex, and a tool that makes them. Blended from the
vertices, T turns smoothly across a curved mesh. From derivatives, dP/du is the same over the whole of each triangle:
on a flat triangle the position is a linear function of the coordinate. So T can change in steps from one triangle to
the next. The frame from derivatives costs a few instructions a pixel and nothing in the mesh, and works on any mesh
with coordinates, mirrored ones included (Step 7). A mesh that carries its tangents must give the two sides of a mirror
cut (Step 8) different vertices, with opposite W (Step 6's glTF rule), even where the coordinates alone would not need
it.
@end

# Where this shows up next

- [Lesson 34](lesson:34) uses the same frame the other way round, to turn the direction to the camera into tangent
  space and shift where the map is read.
