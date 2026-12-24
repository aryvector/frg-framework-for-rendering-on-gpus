lesson: 97
title: Bandwidth compared with a G-buffer
emoji: 📦
kind: Shader
time: about three and a half hours: ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 96, about ten minutes. A colleague's CPU copy of the sampler's mip level gives levels too fine,
more so the further back a pixel is, up to 3 levels. Before you open a hint, say which of a pixel's two rates of change
the sampler takes its level from.

@fixit 96a

# Before you start

@outcome
Two apps about what a deferred frame stores, on your framework, and `RunApps` checks both. App A draws one tray of
faceted gems through two deferred [[pipelines]] side by side, at four samples a pixel. A [[G-buffer]]'s first pass
writes what each sample's [[surface]] is, 12 bytes; a [[visibility buffer]]'s writes which triangle, 4. Above, each
lit from what it stored; below, what it stored, and a bar of its bytes. App B draws a hammered copper ball whose normal
is stored four ways at once, from 8 bytes down to 2, lights it from each, and measures the angle each packing costs.
Measured first, on the course's GPU: the fragments each first pass shades, back to front and front to back, and the
triangles a small block of pixels holds. And on the CPU with Lesson 49's conversions: how far two 8-bit or two 16-bit
numbers turn a normal.

**Time:** about three and a half hours. Ten minutes of warm-up, forty of reading with measurements, then ten steps over
two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two ways to defer {background}

A deferred frame lights each pixel once, after the scene is drawn: a first pass stores what the lighting needs, a
second pass reads it back and lights. What is stored, and so how many bytes, is what this lesson compares.

Both [[pipelines]] draw the scene twice. A [[G-buffer]]'s first pass writes, for each fragment that passes the depth
test, what the [[surface]] is: its colour in an RGBA8 target, 4 bytes, and its normal in an RGBA16F target, 8 bytes. Its
second pass reads those 12 bytes at every pixel and lights it. A [[visibility buffer]]'s first pass writes only which
triangle, an R32UI [[id]], 4 bytes (Lesson 95); its second pass reads the [[id]], and from it whatever the [[surface]]
needs. This lesson counts rather than times: the course's GPU runs on the CPU, and its times would say nothing of a
GPU's. What it reports exactly is how many fragments each first pass shaded, and from those and the formats, the bytes.

With several samples a pixel (Lesson 45) every one of those targets holds a texel for each sample, and the bytes are
multiplied by the sample count: Step 3. One pixel at one sample, from the formats' sizes: the [[G-buffer]] writes 4 + 8
= 12 bytes and its second pass reads them back; the [[visibility buffer]] writes 4 and reads 4.

@figure bytes_

## Step 2 · Measured: the rectangles, two orders {background}

Four overlapping rectangles, grey at the back, then red, green, blue, with a depth test, `LESS`. The [[G-buffer]]'s
[[pipeline]] draws the left half of a 256 by 128 picture, the [[visibility buffer]]'s the right. Each first pass
inside a statistics query of fragment shader invocations (Lesson 81). Everything the program printed is in
`renders/make.out`:

@terminal renders/make.out 1-15

Back to front, every fragment passed the depth test as it came, nearer than all before it: 28144 shaded for 13456
pixels covered, through both [[pipelines]] alike. Front to back, the course's GPU shaded 13456, exactly the pixels
covered: a fragment behind one already drawn was rejected before its shader ran. No pixel of the two halves was more
than 3 apart in a channel. The [[G-buffer]] stores the colour in 8 bits before it lights it, the resolve does not: a
cause checked only by reading.

The program's shader gives grey the normal (0, 0, -1), red (0.5, 0, -0.866), green (-0.5, 0.3, -0.812) and blue
(0, -0.6, -0.8). Stored in RGBA8 UNORM, an unsigned format, a negative component is kept as 0 (Lesson 49, Step 3).
The normals of grey and blue become (0, 0, 0), green's (0, 0.3, 0). Each is shorter than 0.5, which the lighting pass
takes for nothing drawn. Of the 13456 pixels covered, 11632 were black. Red's becomes (0.5, 0, 0), just long enough, and
was lit dimly.

@details Deeper: the program, and another GPU's counts
The program is plain Vulkan, with the shaders of this lesson's earlier single app (not in your copy). It ran with
validation layer 1.4.357 on the course's GPU, lavapipe (llvmpipe, LLVM 21.1.7, a software GPU; Vulkan 1.4.318): the
last three lines of `renders/make.out` name them. Its own messenger notes each error the layer
reports and lets the call go on; "the layer: nothing" says it noted none. How early another GPU rejects a hidden
fragment is its own, and so is the count: "These values are intended to measure relative statistics on one
implementation. Various device architectures will count these values differently" (the specification, "[[Pipeline]]
Statistics Queries").
@end

## Step 3 · The bytes, and what several samples do to them {background}

The bytes follow from Step 2's counts and the formats, by arithmetic. Back to front, 28144 fragments were shaded: the
[[G-buffer]]'s first pass wrote 28144 × 12 = 337728 bytes, the [[visibility buffer]]'s 28144 × 4 = 112576. Front to
back, 13456 fragments: 161472 bytes against 53824. Each second pass reads every pixel of its half, 128 × 128 = 16384 of
them: 196608 bytes for the [[G-buffer]], 65536 for the [[ids]]. Three times as much, in both passes, in both orders: the
same fragments, 12 bytes against 4.

These are the targets' bytes only: the depth target, D32, is alike for both [[pipelines]] and left out of both.

@details Deeper: what else a second pass reads
A [[visibility buffer]]'s second pass also reads what the [[id]] stands for. Lesson 95's read each pixel's triangle,
three indices and three positions. App A's reads one entry of a table, 32 bytes a triangle, which every pixel of the
triangle shares. How much of that a GPU's caches hold is the GPU's, and is not counted here.
@end

Now several samples. A target of 4 samples a pixel holds 4 texels for every pixel, and a first pass writes each sample
a triangle covers. App A's targets are 256 by 256 at 4 samples; what it logs of them (the reference app's run,
`renders/appvariants.out`):

@terminal renders/appvariants.out 8-9

The [[G-buffer]] is 48 bytes a pixel, the [[ids]] 16. A hardware resolve (Lesson 45, Step 5) cannot shrink them before
they are read. Averaging two normals gives a direction neither [[surface]] has, and the average of two [[ids]] is the
[[id]] of some third triangle. So the second pass reads every sample, lights each, and averages the lit colours: the
whole 3145728 bytes a frame for the [[G-buffer]], 1048576 for the [[visibility buffer]].

A shader reads a multisampled target through a sampler type of its own, `sampler2DMS` (`usampler2DMS` for an integer
format), and `texelFetch(target, texel, sample)`. Its third argument is the sample's number, not a mip level: a
multisampled image has one level, and nothing filters it. This is new in this lesson: Lesson 45's samples were resolved
into an image of one sample before anything read them.

## Step 4 · Measured: triangles a block {background}

A [[visibility buffer]]'s second pass reads, for each triangle in a block of pixels, what its [[id]] stands for: the
more triangles a block holds, the more it reads. The [[visibility buffer]] read back, the distinct triangles in each 8
by 8 block of its half: 1.4 for the rectangles, 33.9 for a grid of 64 by 64 quads, 8192 triangles. The rectangles are
Step 2's first case; the grid's here:

@terminal renders/make.out 16-19

A block of the rectangles holds 1.4 triangles on average and 4 at most; a block of the grid, 33.9 on average and 46
at most. A resolve like Lesson 95's reads, for each triangle in a block, its vertices: large triangles favour the
[[ids]]; the smaller they get, the more of the first pass's saving the second pass spends again.

## Step 5 · Packing the normal: two numbers for three {background}

A [[G-buffer]] that stays a [[G-buffer]] can still shrink. Its largest part here is the normal, 8 bytes: three 16-bit
floats and a fourth nobody reads. A unit normal has only two degrees of freedom (its length is known), so two numbers
can hold it. Which two matters: x and y alone lose the sign of z, and angles are uneven. The **octahedral** encoding
takes the direction to a point of a square. One direction, (0.6, 0, -0.8), worked through it:

1. **Onto the octahedron.** Divide the normal by |x| + |y| + |z|, here 1.4: (0.429, 0, -0.571). The point lies on the
   octahedron |x| + |y| + |z| = 1, in the same direction.
2. **Seen from above.** Where z is 0 or more, x and y are kept. Seen from above, the upper half of the octahedron is
   the diamond |x| + |y| ≤ 1 inside the square from -1 to 1. z is not stored: it is 1 - |x| - |y|.
3. **The lower half, folded out.** Here z is below 0. The four lower triangles fold outwards, each over its outer edge,
   into the square's four corners. Folded, x becomes (1 - |y|) with x's sign, y becomes (1 - |x|) with y's sign, a sign
   of 0 counting as plus: (1, 0.571). Now |x| + |y| is above 1, which is how the decoding knows.
4. **Back.** z = 1 - |x| - |y| is -0.571, below 0, so the same fold on the two numbers gives (0.429, 0) back; made unit
   length, (0.6, 0, -0.8) again.

@figure oct

Both numbers run from -1 to 1, and a UNORM target holds 0 to 1 (Lesson 49, Step 3). Step 2 above measured what happens to a
negative number. Step 16 takes them into that range, and Step 17 back.

How much does it cost? App B measures it on the CPU: 100000 directions spread over the sphere, each encoded, rounded
as the format stores it with Lesson 49's conversions, decoded, and compared with the direction it started as. The worst
angle of each way, as the reference app logs it (`renders/appvariants.out`):

@terminal renders/appvariants.out 18-21

At the same 4 bytes, two 16-bit octahedral numbers turn a normal by 0.0036 degrees at worst, x, y and z in 8 bits by
0.3777: about a hundred times nearer. Two things differ, and no run here tells their shares apart. Each 16-bit number
has 257 times finer steps. Every pair of numbers is a direction, where most triples of 8-bit numbers are not unit
vectors and the fourth byte holds nothing. Two 8-bit numbers, 2 bytes, turn it by 0.9269 degrees: a quarter of the
16-bit floats' bytes, for under a degree. Whether a degree shows depends on what is lit with it. A sharp glint follows
the normal most closely: App B's ball is polished so that a turned normal shows (Step 19 tries duller ones).

@details Deeper: the CPU's numbers and the GPU's
These are the CPU's numbers for what each format holds, from Lesson 49's functions; the targets themselves were not
read back. Lesson 49, Step 5 compared those functions with what the course's GPU writes. They were the same for 8-bit
UNORM, and a step apart for 1 of 2000 16-bit values. For 16-bit floats the GPU rounded towards zero where the
functions round to the nearest, both allowed. So a GPU's own worst angle for the 16-bit floats may be a little larger
than the bar's.
@end

## Step 6 · Two apps: a tray of gems, a copper ball {background}

@figure panels

**App A, a tray of gems.** Seven faceted gems, 218 triangles, each triangle a facet with one normal and one colour (the
README gives the tray: the checks read its pixels). The tray is drawn twice into targets of half the output's size, 256
by 256, at 4 samples a pixel: once into a [[G-buffer]] of albedo and normal, once into a [[visibility buffer]] of
[[ids]]. Each [[pipeline]] then draws a column of the picture. Its upper half is the tray lit. The [[G-buffer]]'s
lighting pass reads each sample's albedo and normal. The [[visibility buffer]]'s resolve reads each sample's [[id]] and
looks the triangle's facet up in a table, the same table the [[G-buffer]]'s first pass wrote from. The two halves agree
within a level (`renders/halves.out`). Its lower half is what was stored, as colours: the normals on the left, the
[[ids]] on the right, each triangle a colour of its own. A gem's flat table is one colour in the normals and a fan of
triangles in the [[ids]]. In a fan, triangles all share one corner and spread out from it, as `BuildGems` cuts each
table. Under it, a bar of the bytes a pixel, cut at every sample: 48 against 16.

**App B, a copper ball.** A ball with rows of hammered dents. The dents are not in the mesh: the README gives each
dent's normal in tangent space, and the first pass turns it into the world with Lesson 33's frame, worked out from
derivatives. That one normal is written to four targets at once, four ways (Step 5), beside an albedo whose alpha
says "something is here". The second pass draws four panels, the ball lit from each target, with a sharp glint so
that a turned normal shows. Under each panel are two bars: the normal's bytes, and its worst angle, which the app
measures on the CPU with Lesson 49's conversions.

## Step 7 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the reference framework and
validation layer 1.4.357 on the course's GPU. Each mistake is a patch in `renders/variants/`; what each run printed is
in `renders/appvariants.out`. Each run's messenger is FRG's own, which logs what the layer reports and lets the call go
on (the tests' messenger would stop the call). So a mistake shows in one of three ways:

- **Stage 3** stops: a shader the spec checks is missing an instruction it looks for.
- **Stage 4** stops: the layer reported something, the frame was drawn anyway, and the run fails at its end on the
  count of errors; or the app refused to run, or crashed. A crash shows as an exit code: -1073741819 is 0xC0000005,
  an access violation.
- **Stage 5** fails some of the 18 checks of the picture, and names them.

{os|Four|Five} mistakes pass all 18 checks, each for a reason said where the code is written: two backed by a capture (b21,
b23), two checked only by reading (a17, a22){os||, and one the Windows recording's layer reports and this one does not (a24)}. The build steps' By hand answers name each run (a01, b20); the table has
all of them.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (97), or an older one the apps use.
`renders/appvariants.out` holds what each run printed, without the two paragraphs under each failed check (why it
matters, and the hint) and with at most ten of the log's lines of errors and warnings.

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 97 | the [[G-buffer]]'s normal stored in `R8G8B8A8_UNORM` | stage 5, 12 of 18 | six of the left column: lit facets, the edge, the normals, the bar |
| a02 | 97 | `gbuffer.frag`'s two outputs the other way round | stage 5, 12 of 18 | six of the left column |
| a03 | 97 | `vis.frag` writes the triangle's number without the 1 | stage 5, 13 of 18 | five of the right column |
| a04 | 97 | the resolve reads the facet at the [[id]] itself | stage 5, 15 of 18 | three of the right column's lit half |
| a05 | 97 | the lighting pass without its test for nothing drawn | stage 5, 17 of 18 | the left column's velvet: black |
| a06 | 97 | the resolve without its test for 0 | stage 5, 17 of 18 | the right column's velvet: black |
| a07 | 97 | the [[visibility buffer]]'s bytes counted as 12 a sample | stage 5, 17 of 18 | where its bar stops |
| a08 | 97 | the depth target's 4 bytes counted into the [[G-buffer]]'s bar | stage 5, 17 of 18 | where its bar stops |
| a09 | 97 | the device without `geometryShader` | stage 4 | a validation error at both fragment shaders' modules |
| a10 | 97 | the first passes without a depth test | stage 5, 16 of 18 | the nearer gem, in both columns |
| a11 | 45 | the samples' albedo and normal averaged, then lit once | stage 5, 17 of 18 | the left column's edge |
| a12 | 45 | the resolve lights sample 0's triangle alone | stage 5, 17 of 18 | the right column's edge |
| a13 | 45 | the sample count from the device's limits | stage 4, exit code 1 | the app's own refusal: 1 sample |
| a25 | 45 | that, and a count of 1 not refused | stage 4 | a validation error at each draw that reads a target |
| a14 | 45 | the first passes' pipelines without their sample count | stage 4 | validation errors at the draws |
| a15 | 45 | the sample count pushed to the shaders as 1 | stage 5, 14 of 18 | both edges, and both bars |
| a16 | 45 | the [[id]] shown below is the mean of the samples' [[ids]] | stage 5, 17 of 18 | "An [[id]] is never averaged" |
| a17 | 45 | the colour targets' samples not stored | passes, 18 of 18 | none |
| a18 | 45 | `lighting.frag`'s targets declared `sampler2D` | stage 4 | a validation error at the draw |
| a19 | 94 | the colour targets' uses without `Sampled` | stage 4 | validation errors at the sets' writes and the hand-over |
| a20 | 94 | the targets the output's whole size, scale 1 | stage 5, 2 of 18 | all but the two of the velvet |
| a21 | 94 | the depth target made with the colour targets' uses | stage 4 | validation errors, from the image on |
| a22 | 26 | no barrier on depth between the two first passes | passes, 18 of 18 | none |
| a23 | 26 | no hand-over: the targets read in `COLOR_ATTACHMENT_OPTIMAL` | stage 4 | validation errors and hazards at the draws |
| a24 | 26 | the targets' sampler linear | {os|stage 4|passes, 18 of 18} | {os|a validation error at the resolve's draw|none} |
| b01 | 97 | `OctEncode` without the fold | stage 5, 16 of 18 | the lower half, in both octahedral panels |
| b02 | 97 | `OctDecode` without the fold | stage 5, 16 of 18 | the same two |
| b03 | 97 | the fold without the swap of x and y | stage 5, 17 of 18 | "The fold swaps x and y" |
| b04 | 97 | no division by the sum of the three sizes | stage 5, 13 of 18 | all five of the octahedral panels |
| b05 | 97 | `OctDecode`'s result not made unit length | stage 5, 16 of 18 | the octahedral panels' two pixels |
| b06 | 97 | the fourth target `R8G8_UNORM` too | stage 5, 17 of 18 | the fourth target's bytes bar |
| b28 | 97 | the third target `R8G8B8A8_UNORM` | stage 5, 17 of 18 | where the third target's bytes bar stops |
| b07 | 97 | `show.frag` without its test of the albedo's alpha | stage 5, 17 of 18 | the night: black |
| b08 | 97 | the CPU's `OctEncode` without the fold | stage 5, 17 of 18 | where the third panel's angle bar stops |
| b09 | 97 | the angle from `acos` of the dot product, in floats | stage 5, 17 of 18 | the fourth panel's angle bar: gone |
| b10 | 49 | x, y, z written to the UNORM target as they are | stage 5, 17 of 18 | the second panel's pixel |
| b11 | 49 | x, y, z read from the UNORM target as they are | stage 5, 17 of 18 | the second panel's pixel |
| b12 | 49 | the octahedral pair written to its UNORM targets as it is | stage 5, 13 of 18 | all five of the octahedral panels |
| b13 | 49 | the measurement rounds the 8-bit x, y, z to 16 bits | stage 5, 17 of 18 | the second panel's angle bar |
| b14 | 49 | the measurement cuts the fraction off | stage 5, 16 of 18 | where two angle bars stop |
| b15 | 49 | the measurement gives `FloatToUnorm` a number from -1 to 1 | stage 5, 16 of 18 | where two angle bars stop |
| b16 | 49 | the 16-bit float converted as if it had no sign | stage 5, 17 of 18 | where the first panel's angle bar stops |
| b17 | 49 | the bytes bar counts components, not bytes | stage 5, 16 of 18 | the first and the fourth bytes bars |
| b18 | 49 | the pipeline names the two octahedral formats the other way round | stage 4 | validation errors at the draw |
| b19 | 33 | the dent's normal used as a world direction | stage 5, 10 of 18 | eight: the dent's walls, and every panel's pixel |
| b20 | 33 | B is `cross(N, T)`, its sign not worked out | stage 5, 14 of 18 | the dent's two walls along v, and the lower half's patch |
| b21 | 33 | dP/du and dP/dv not divided by `det` | passes, 18 of 18 | none |
| b22 | 33 | T from the step across the screen | stage 5, 15 of 18 | the three of the dent's walls |
| b23 | 33 | N's part not taken away from dP/du | passes, 18 of 18 | none |
| b24 | 33 | the dent's normal not used: lit with N | stage 5, 14 of 18 | the dent's two walls along v, and the lower half's patch |
| b25 | 33 | `dFdxFine` and `dFdyFine` | stage 3, 0 of 2 | both of `pack.frag`'s checks |
| b26 | 26 | no hand-over | stage 4 | validation errors and hazards at the draw |
| b27 | 94 | the five targets' usage without `Sampled` | stage 4, exit code -1073741819 | validation errors at the set's writes, then a crash |

Every check of both apps fails for at least one mistake aimed at it. Every older lesson has mistakes that are
caught: by a check of the picture, at stage 3, or at stage 4. The lower half's patch that b20 and b24 change lies on a
dent's wall, so it reads the frame as well as the fold. Lesson 26's rows are the barriers, the layouts and the
sampler. They change no pixel on this GPU: compared channel by channel, the captures of a22, a23, a24 and b26 are
identical to the reference's (`renders/captures.out`). Stage 4 is their check, and it catches all of them but {os|a22|a22 and a24}.
@end

# Part 2 · Where the code goes

## Step 8 · Two apps, their files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/97a/Source/` (new) | `main.cpp`, `Gems.hpp`, `Gems.cpp`; in `Shaders/`: `gems.vert`, `gbuffer.frag`, `vis.frag`, `fullscreen.vert`, `lighting.frag`, `resolve.frag` | 9 to 13 |
| `Apps/97b/Source/` (new) | `main.cpp`, `Copper.hpp`, `Copper.cpp`; in `Shaders/`: `ball.vert`, `pack.frag`, `screen.vert`, `show.frag` | 14 to 18 |

Given: each app's `README.md` and `expected.spec` (the checks). The README is the whole assignment: what it draws, its
numbers, its options, its checks, and a block to copy. The block is the tray of gems for App A and the dents'
tangent-space normal for App B. The checks depend on it to the pixel; this lesson is not about it. Each app is a class
of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to
21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits one frame, and `main.cpp` is the one
line that runs it. Each app also uses two older lessons, where needed:

- App A uses [Lesson 94](lesson:94) for render targets: `ResolveExtent` for their size, `RequiredUsage` and
  `ValidateUses` for their usage. It uses [Lesson 45](lesson:45) for several samples a pixel: `ChooseSampleCount` for
  the count every attachment's format allows, and what the samples cost.
- App B uses [Lesson 49](lesson:49) for what a format's bits hold: `FloatToUnorm` and `UnormToFloat`,
  `FloatToSmallFloat` and `SmallFloatToFloat`. It uses [Lesson 33](lesson:33) for tangent space: T, B and N from
  derivatives, B's sign worked out.

`RunApps.bat 97` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 97a` runs only App A. Run `RunApps.bat 97a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, its device, and the gems {think sim=9}

App A's first form runs: it makes a device, builds the README's tray and puts it where a shader can read it, and each
frame clears the target to the velvet. The tray and the velvet, by numbers:

```
std::vector<glm::vec3> tray;
std::vector<Gems::Facet> faces;
BuildGems(97, tray, faces);                          // faces: 218, one a triangle; tray: 654 corners, three a triangle
size_t facetBytes = sizeof(Gems::Facet);            // 32: two glm::vec4, as the shaders' std430 Facet reads it
VkClearColorValue velvet = kVelvet.AsClearColor();  // 0.035, 0.020, 0.070, 1
long red = std::lround(velvet.float32[0] * 255.f);  // 9: the target keeps a byte; green 5, blue 18
```

**The contract.** `Setup` runs `"device"`, a device that can draw, then `"gems"`: the tray built with `--seed` (97),
its corners in a vertex buffer and its facets in a storage buffer. Each frame clears the whole target to the velvet,
leaves it in `FinalLayout()`, and submits once.

`RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and stops at the first that fails. A
`DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) with `GraphicsOperations()` asks for a queue family that
can draw; `CreateDevice` ([Lesson 37](lesson:37#step-16), Step 16) makes the device from it. An option of the app's own
is declared in the constructor with `AddOption` (`Framework/App.hpp`): its name, a line for `--help`, and the variable
the framework writes before `Setup`.

All 654 corners go into one vertex buffer and are drawn with one draw: a fragment shader's `gl_PrimitiveID` is then the
triangle's place in the list, and so its `Facet`'s place. `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes
a host-visible buffer of a span's elements and writes them into it: the corners with
`VK_BUFFER_USAGE_VERTEX_BUFFER_BIT`, the facets with `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, since shaders will read them
as a block. The camera is one matrix for both first passes, kept for Step 11: `Common::Perspective` of 40 degrees in
radians, aspect 1, near 1, far 20, times `Common::LookAt` from (0, 0, 6.2) to the origin (`Common/Maths.hpp`).

The target is in `UNDEFINED` at the start of every frame. `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14)
moves it to `COLOR_ATTACHMENT_OPTIMAL`; one rendering clears it to the velvet (a `VkRenderingAttachmentInfo` with
`VK_ATTACHMENT_LOAD_OP_CLEAR`) and draws nothing yet: Steps 12 and 13 draw inside it. Then the target goes to
`FinalLayout()`, the layout the framework captures it from.

@byhand
Q: `--seed 5`. How many triangles?
A: 218 still: the seed turns each gem, it does not change its sides. A gem of n sides has 4 × n - 2 triangles: 38 for the diamond's 10, 30 for each of the six with 8.
Q: How many bytes do the two buffers hold?
A: 654 corners of 12 bytes, 7848; 218 facets of 32, 6976.
Q: Why must the whole tray be one draw?
A: `gl_PrimitiveID` counts from each draw's first triangle. Drawn one gem at a time, every gem's triangles would number from 0, and the facets of the first gem would be read for all seven. Not run here: the README asks for one draw.

**Also required.** The class `Apps::Gems` in `Source/Gems.hpp` and `Source/Gems.cpp`, its public struct `Facet` of two
`glm::vec4`, `normal` and `albedo`, and a `static_assert` that it is 32 bytes; `main.cpp` only runs it (the README's
names). One `Submit` a frame (`Framework/App.hpp` refuses a second). All checked only by reading: no run here changed
them.

**Write** `main.cpp`, `Gems.hpp` and `Gems.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@nudge
The README's block names `Gems::Facet`. Where must that struct be declared for the block to compile in `Gems.cpp`?

@nudge
The rendering clears the target and ends. Which two layouts does the target pass through in the frame, and why the
second?

@mine

@seen Every stage runs: the app has no shader of its own to check at stage 3, and stage 5 reads a picture that is all velvet. The two checks of the velvet pass; the sixteen others read a gem or a bar.

## Step 10 · The targets: their size, their samples, their uses, their bytes {think sim=10}

One more step of `Setup`, `"targets"`, and an option, `--samples`. The four images both first passes draw into: the
[[G-buffer]]'s albedo and normal, the [[visibility buffer]]'s [[ids]], and one depth target, all one size and one sample
count. And what a pixel of each [[pipeline]] costs. By numbers, for the default output of 512 by 512:

```
FrameGraph::TargetSize relative{FrameGraph::TargetSize::Mode::RelativeToOutput};
relative.scale = 0.5f;                                                // half the output, on each axis
VkExtent2D extent = FrameGraph::ResolveExtent(relative, {512, 512});  // 256 x 256
uint32_t albedo = Formats::FindFormat(VK_FORMAT_R8G8B8A8_UNORM)->blockBytes;       // 4
uint32_t normal = Formats::FindFormat(VK_FORMAT_R16G16B16A16_SFLOAT)->blockBytes;  // 8
uint32_t id = Formats::FindFormat(VK_FORMAT_R32_UINT)->blockBytes;                 // 4
Gems::Counts g{4, albedo + normal};                                   // 12 bytes a sample, 4 samples: 48 a pixel
Gems::Counts v{4, id};                                                // 4 bytes a sample: 16 a pixel
uint32_t all = g.samples * g.bytesPerSample * extent.width * extent.height;  // 3145728: the G-buffer, in all
```

**The contract.** `"targets"` makes the four images, `ResolveExtent` of half the output. Each has the count
`ChooseSampleCount` gives for the four formats and `--samples` (4), and the usage of its uses. It keeps `gCounts_` and
`vCounts_`, the two `Counts` the second passes will be pushed, and logs the README's three lines.

| `--samples`, or the GPU | `Setup` |
|---|---|
| 4, on the course's GPU | 4 samples a pixel: "the targets: 256 x 256, 4 samples a pixel" |
| 3, 1 or 128 | fails, `InvalidArgument`: "--samples must be 2, 4, 8, 16, 32 or 64, got 3" |
| a GPU whose formats allow 1 sample only | fails, `NotSupported`: "these targets can have 1 sample a pixel only, with --samples 4: the second passes need several" |
| a problem `ValidateUses` finds | fails, `InvalidArgument`, with its message |

The first two rows are the reference app run with `--samples` 4, 3, 1 and 128 (`renders/options.out`); the third row's
words are run a13's, below.

The size: each [[pipeline]] gets a column of the picture, half its width, and shows its targets texel for pixel, lit
above and as stored below. `ResolveExtent` ([Lesson 94](lesson:94#step-7), Step 7) takes a `TargetSize` relative to
the output, here at scale 0.5, and the output's extent.

The count: the colour targets and the depth target of a rendering share one sample count. `ChooseSampleCount`
([Lesson 45](lesson:45#step-13), Step 13) takes the GPU (`Device().PhysicalHandle()`), the formats and the count
wanted, and returns the highest count, at most that, which every format can be drawn with. It asks each format, not the
device's limits: on the course's GPU the limit for integer colour formats is 1 sample, and `R32_UINT` can be drawn
with 4 all the same (Lesson 45, Step 4). A count of 1 is refused: the second passes read their targets sample by
sample, through `sampler2DMS`, and a target of one sample is not a multisampled image (Step 3).

The usage: each colour target is drawn into and then read by a shader, `ColourWrite` and `Sampled`; the depth target
is only tested and written, `DepthWrite`. `ValidateUses` ([Lesson 94](lesson:94#step-8), Step 8) returns the problems of
such a list, none here; `RequiredUsage` turns it into the image's usage bits. `ImageBuilder`
([Lesson 26](lesson:26#step-19), Step 19) makes each image: `SetExtent`, `SetFormat`, `SetSamples`, `AddUsage`, a name.

The bytes: `Formats::FindFormat` (`Formats/FormatTable.hpp`, given with Lesson 49) returns a format's `FormatInfo`, and
its `blockBytes` is the bytes of one texel.

@byhand
Q: An output of 600 by 400?
A: Targets of 300 by 200.
Q: The depth target's 4 bytes counted into the [[G-buffer]]?
A: 16 bytes a sample, 64 a pixel: "The [[G-buffer]]'s bar stops at 48 bytes" fails, 17 of 18 (run a08).
Q: The [[visibility buffer]]'s bytes counted as the [[G-buffer]]'s, 12 a sample?
A: "The [[visibility buffer]]'s bar stops at 16 bytes" fails, 17 of 18 (run a07).
Q: The count taken from the device's limits instead of from `ChooseSampleCount`?
A: The integer limit is 1 here, so the count is 1, and `Setup` fails with the words of the table's third row: stage 4, exit code 1 (run a13).
Q: That, and a count of 1 not refused?
A: The targets are made with 1 sample. The layer reports each at the draw that reads it, the image "created with VK_SAMPLE_COUNT_1_BIT, but OpTypeImage has marked it as multisampled" (`VUID-RuntimeSpirv-samples-08726`): stage 4 stops (run a25).
Q: `Sampled` left out of the colour targets' uses?
A: The layer reports each write of a target into a set, "references an image which was not created with VK_IMAGE_USAGE_SAMPLED_BIT" (`VUID-VkWriteDescriptorSet-descriptorType-00337`), and each hand-over to `SHADER_READ_ONLY_OPTIMAL` (`VUID-VkImageMemoryBarrier2-oldLayout-01211`): stage 4 stops (run a19).
Q: The depth target made with the colour targets' uses?
A: The layer reports the image where it is made, "returned VK_ERROR_FORMAT_NOT_SUPPORTED" (`D32_SFLOAT` cannot be a colour attachment), then its view, the barrier and both renderings that use it, 5 errors. FRG's messenger lets each call go on, and stage 4 stops (run a21).
Q: The normal in `R8G8B8A8_UNORM`?
A: The facet at (34, 163) is 115 159 255 where 16 42 117 is expected, the normals shown below are wrong, and the bar ends at 32 bytes: 6 checks fail (run a01). App B stores a normal in 4 bytes and in 2 without losing its sign.
Q: The targets at scale 1, the output's whole size?
A: The left column's draw, its viewport as wide as the targets, covers the whole picture: the [[G-buffer]]'s tray, lit, at the output's size. No lower half and no bar is drawn, (130, 50) is velvet, and 16 of the 18 checks fail (run a20; `renders/captures.out` counts no pixel of the track's colour, where the reference has 3712).
Q: The count pushed to the shaders as 1?
A: The shaders then light one sample and draw one sample's part of each bar. The two checks of the edge and both bars' "counts N bytes a sample, four times" fail, while both "stops at" checks pass: 14 of 18 (run a15).

**Also required.** `Gems::Counts`, two `uint32_t`, `samples` and `bytesPerSample`, 8 bytes (a `static_assert`: the
shaders' push block); the option `--samples`, 4 at first; the README's three log lines, word for word.

**Write** the step `"targets"`, its option, and the members it fills.

@details Need a reminder? std::has_single_bit, and a lambda
`std::has_single_bit(n)` (`<bit>`) is true when n is a power of two: 1, 2, 4, 8. A lambda, `[&](VkFormat f) { ... }`, is
a small function written where it is used; `[&]` lets it use the enclosing function's variables.
@end

@nudge
`ChooseSampleCount` returns one count. What must it be given so that the count suits all four targets?

@nudge
A `VkSampleCountFlagBits` of n samples has the value n for the counts that exist. What does that make of turning
`--samples` into one?

@mine

@seen The same picture: nothing draws into the targets yet. The log now says what they cost: `Apps/97a/Output/RunApps/Gems.log` holds the line "the targets: 256 x 256, 4 samples a pixel" (the reference app's, in `renders/options.out`), then the two lines Step 3 showed. No check passes that did not before.

## Step 11 · The two first passes {think sim=11}

Three shaders, new, in `Source/Shaders/`, `gems.vert`, `gbuffer.frag` and `vis.frag`, and in `Gems.cpp` one feature
more for the device, two more steps of `Setup`, `"facets"` and `"first passes"`, and a frame that draws the tray twice.
Which triangle, by numbers:

```
uint32_t primitive = 0;                       // gl_PrimitiveID of the draw's first triangle
uint32_t written = primitive + 1;             // 1: what vis.frag writes; 0 stays "nothing here"
uint32_t last = 217 + 1;                      // 218: the last triangle's id
size_t offset = 217 * sizeof(Gems::Facet);    // 6944: where gbuffer.frag reads the last triangle's facet
uint32_t vertices = 3 * 218;                  // 654: one vkCmdDraw of every corner
```

**The contract.** Each frame draws the tray into the [[G-buffer]], albedo at location 0 and normal at 1, and into the
[[ids]], `gl_PrimitiveID` plus 1, both depth-tested `LESS`; then the colour targets go to `SHADER_READ_ONLY_OPTIMAL`.

| Shader | Reads | Writes |
|---|---|---|
| `gems.vert` | the corner at location 0, a `vec3`; a push block of one `mat4`, the camera | `gl_Position`: the matrix times the corner, w 1 |
| `gbuffer.frag` | `facets[gl_PrimitiveID]`: set 0, binding 0, a `readonly` std430 buffer of `Facet` | location 0, the albedo's colour, alpha 1; location 1, the normal, w 1 |
| `vis.frag` | `gl_PrimitiveID` | location 0, a `uint`: the number plus 1 |

`gl_PrimitiveID` in a fragment shader is the number of the triangle being drawn, counted from the draw's first
([Lesson 95](lesson:95#step-1), Step 1). It makes the shader declare the SPIR-V capability `Geometry`, which needs the
device's `geometryShader` feature, though no geometry shader runs (Lesson 95, Step 4): `Require` of
`&VkPhysicalDeviceFeatures::geometryShader` after `GraphicsOperations()`. A location is the index of a colour
attachment: the pipeline's first colour format and the rendering's first attachment are the albedo's, the second the
normal's. 0, the value the [[id]] target is cleared to, stays "nothing here" (Lesson 95, Step 3).

`"facets"` puts `facets_`, whole, in a set at binding 0 for the fragment stage. It takes a set [[layout]]
([Lesson 30](lesson:30#step-11), Step 11), a set from an allocator ([Lesson 30](lesson:30#step-18), Step 18) and a
`DescriptorWriter` ([Lesson 31](lesson:31#step-11), Step 11). `"first passes"` builds the two pipelines with
`GraphicsPipelineBuilder` ([Lesson 21](lesson:21#step-14), Steps 14 to 24). They differ only in the fragment shader and
the colour formats, so that what they store is all that differs, and one small function builds both. What each needs
follows from the table above and from Step 10's targets.

@figure frame_a

The frame is as the figure orders it. Between the two renderings the depth target, which both share, gets a barrier
from `DEPTH_ATTACHMENT_OPTIMAL` to itself. A move to the same layout is valid ([Lesson 26](lesson:26#step-13), Step 13).
That `TransitionImage` then records only the wait is checked only by reading. Each rendering clears its colour
targets to 0, which stays "nothing here", and its depth to 1. The colour targets' samples are stored (`STORE`): the
second passes read them. Depth is needed only while a pass runs (`DONT_CARE`).

@byhand
Q: The device made without `geometryShader`?
A: The layer reports both fragment shaders' modules where they are made, "SPIR-V Capability Geometry was declared, but one of the following requirements is required (VkPhysicalDeviceFeatures::geometryShader)" (`VUID-VkShaderModuleCreateInfo-pCode-08740`). FRG's messenger lets them be made, the frame is drawn, and stage 4 stops on the two errors (run a09).
Q: `gbuffer.frag`'s two outputs the other way round?
A: The normal goes into the 8-bit target and the albedo into the float one: the turquoise table at (215, 174) is 24 26 247, and 6 checks fail (run a02).
Q: `vis.frag` writes the number without the 1?
A: The resolve, which takes 1 off, lands one triangle early everywhere, and triangle 0 is lost: 5 checks fail (run a03).
Q: No depth test?
A: The gems are drawn in the README's order, not from the back. Where the red gem's edge lies behind the diamond, the pixel keeps the triangle drawn last, the red gem's: 41 5 10 for 165 179 194. Both checks "The nearer gem hides the farther" fail (run a10).
Q: `SetSampleCount` left out of both pipelines?
A: The layer reports each attachment at the draw, the image "created with an image sample count (VK_SAMPLE_COUNT_4_BIT) which does not match" the pipeline's `VK_SAMPLE_COUNT_1_BIT` (`VUID-vkCmdDraw-multisampledRenderToSingleSampled-07285` for a colour attachment, `-07286` for the depth). Stage 4 stops (run a14).
Q: The colour targets' store operation `DONT_CARE`?
A: All 18 checks pass on the course's GPU, which keeps the samples anyway (run a17). Checked only by reading: "the contents within the render area are not needed after rendering, and may be discarded" (the specification, `VK_ATTACHMENT_STORE_OP_DONT_CARE`).
Q: No barrier on the depth target between the two passes?
A: All 18 checks pass, and the layer, with its synchronization checks on, reports nothing (run a22). The second pass clears and writes the depth the first wrote, so its writes must wait for the first's: checked only by reading.
Q: No hand-over: the targets read in `COLOR_ATTACHMENT_OPTIMAL`?
A: Once Step 12 reads them, the layer reports each target at the draw that reads it: the layout its set names "doesn't match the previous known layout VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL." (`VUID-vkCmdDraw-imageLayout-00344`), and a hazard for each, "READ_AFTER_WRITE hazard detected": stage 4 stops (run a23).

**Also required.** GLSL version 450 in all three; `gbuffer.frag`'s `Facet` of two `vec4`, `normal` then `albedo`, as
`Gems::Facet`. Checked by the picture: Step 12 is the first to show the targets.

**Write** the three shaders, the feature, the steps `"facets"` and `"first passes"`, and the first passes in the frame.

@nudge
`gl_PrimitiveID` is an `int`, and `vis.frag`'s output a `uint`. What must happen between them?

@nudge
Which of the four targets does the [[visibility buffer]]'s pass share with the [[G-buffer]]'s, and what must the second
pass wait for?

@nudge
The allocator is made here, and Steps 12 and 13 take their sets from it. What must it have room for?

@nudge
The table says what the shaders read. What must the pipelines know of Step 10's targets that Lesson 21's never set?

@mine

@seen The same velvet picture, and the same two checks: the first passes run, the layer has nothing to say about them at stage 4, and nothing shows their targets yet.

## Step 12 · The G-buffer's second pass {think sim=12}

Two new shaders, `Shaders/fullscreen.vert` and `Shaders/lighting.frag`, and in `Gems.cpp` one more step of `Setup`,
`"lighting"`, and the left column drawn. The lighting pass reads what the [[G-buffer]] holds at every pixel, sample by
sample: above, it lights each sample and averages; below, it shows what is stored, and the bar of its bytes.

**The maths, whole.** One triangle covers a column: `fullscreen.vert` makes the corners (-1, -1), (3, -1) and (-1, 3)
from `gl_VertexIndex`, with no vertex buffer (Lesson 95's full-screen triangle). The viewport is the column: x from 0,
the targets' width, the target's whole height. A fragment's `gl_FragCoord` is its pixel in the whole target. The pixel
modulo the targets' size, `textureSize`, is the texel, in either half and either column. A pixel whose y is below the
targets' height is in the upper half.

Upper half: for each of the samples the app pushes, `texelFetch(target, texel, s)` of the albedo and of the normal
(Step 3). A cleared sample's normal is 0 and every facet's is 1 long, so a normal whose length squared is below 0.25
is nothing drawn: the velvet. Any other sample is lit with the README's `Shade`, its normal made unit length. The lit
colours are then averaged. The other order, averaging the albedos and the normals and lighting once, is cheaper and
wrong (Step 3).

@figure samples

Lower half: sample 0's normal as a colour, the velvet if it is that short, else made unit length, times 0.5 plus 0.5.
Over it, where the texel's y is 224 to 239 and its x is 8 to 247, the bar. With `along` = x - 8 and `perSample` = 4 ×
`bytesPerSample` (4 pixels a byte):

- the bar's colour where `along` is below `perSample` × `samples` and `along` modulo `perSample` is not 0, a one-pixel
  gap where each sample's part starts;
- else the track.

One pixel, an edge and the bar, worked on the CPU with the README's `Shade`:

```
glm::ivec2 size{256, 256};                                       // textureSize of a target
glm::ivec2 pixel{300, 400};                                      // a pixel of the right column's lower half
glm::ivec2 texel = pixel % size;                                 // (44, 144): the same texel in either column
bool upper = pixel.y < size.y;                                   // false: the lower half shows what is stored
glm::vec3 lit = Shade({0.85f, 0.92f, 1.00f}, {0.f, 0.f, 1.f});   // 0.697, 0.751, 0.810: the diamond facing you
glm::vec3 edge = (lit + lit + kVelvetRgb + kVelvetRgb) / 4.f;    // 0.366, 0.385, 0.440: two samples on it, two not
bool bar = OnBar(52, 4, 12);                                     // true: texel x 52 is in sample 0's part
bool gap = OnBar(56, 4, 12);                                     // false: x 56 starts sample 1's part
```

(`kVelvetRgb` is the velvet's three channels, and `OnBar(x, samples, bytesPerSample)` the bar's test above.)

@question 44 0
**Another pixel.** Which texel x does pixel (300, 100) read?
@hint
The pixel's x modulo the targets' width.
@worked
300 - 256 = 44: the right column reads the same texels as the left one, 256 pixels further on.
@end

@question 199 0
**The bar's end.** At 4 samples of 12 bytes, what is the x of the [[G-buffer]] bar's last coloured pixel?
@hint
`perSample` × `samples` pixels, from x = 8.
@worked
48 × 4 = 192 pixels, `along` 0 to 191: x 8 to 199. x 200 is the track.
@end

@question 4 0
**The gaps.** How many pixels inside the bar's 192 are the track's colour?
@hint
One where each sample's part starts.
@worked
4: `along` 0, 48, 96 and 144, at x 8, 56, 104 and 152.
@end

@question 0.366 0.001
**An edge.** Two samples see the diamond lit to red 0.697, the other two nothing drawn, the velvet's red 0.035. What red
does the pixel get?
@hint
Every sample is lit, then the four are averaged.
@worked
(0.697 + 0.697 + 0.035 + 0.035) / 4 = 0.366.
@end

**Write** `fullscreen.vert`, plumbing: the full-screen triangle above. And `lighting.frag` as the README declares it
(its two `sampler2DMS` targets, its push block of `samples` and `bytesPerSample`, the velvet, the constants and
`Shade`). Its edge cases:

- a sample whose normal's length squared is below 0.25 adds the velvet;
- every sample is lit, then the sum divided by the count;
- the lower half shows sample 0 alone;
- the bar's gap at the start of each sample's part.

In `Gems.cpp`, `"lighting"`:

- a nearest sampler (`SamplerBuilder`, [Lesson 26](lesson:26#step-10)), which a combined image sampler needs even
  though `texelFetch` filters nothing;
- the set of the albedo and the normal, from Step 11's allocator;
- and a pipeline with `CullMode::None`, since the triangle's corners run the way the builder's default culls.

Step 13's pipeline differs only in its shader and set: one function makes both. In the frame, inside the target's
rendering, the left column's draw, with `gCounts_`.

@byhand
Q: The two targets declared `sampler2D`?
A: The layer reports each at the draw, the image "created with VK_SAMPLE_COUNT_4_BIT, but OpTypeImage has marked it as single-sampled" (`VUID-RuntimeSpirv-samples-08725`), and stage 4 stops (run a18).
Q: The sampler linear?
A: Step 13's set uses this sampler for `R32_UINT`, which cannot be filtered. {os|The layer|Layer 1.4.370 says nothing, and all 18 checks pass (run a24). Layer 1.4.357, on Windows,} reports the [[id]] target at the draw, its sampler "set to use VK_FILTER_LINEAR", where the view's format, `VK_FORMAT_R32_UINT`, lacks `VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT` (`VUID-vkCmdDraw-magFilter-04553`){os|. Stage 4 stops (run a24).|, and stage 4 stops there. The rule holds with either layer.}
Q: Every sample lit, the test for nothing drawn left out?
A: A cleared sample's normal is 0, which has no direction, and GLSL leaves `normalize` of a zero vector undefined. On the course's GPU the pixel at (2, 2) came out black, 0 0 0 for 9 5 18, and "Where no gem is, the [[G-buffer]]'s column is velvet" fails (run a05).
Q: The albedos and normals averaged first, then lit once?
A: The pixel at (193, 183), across an edge, is 25 135 144 where the mean of the two lit colours, 53 158 164, is expected, and that check fails (run a11).
Q: The column's viewport left as the whole target, or the pipeline with the builder's default cull mode?
A: Checked only by reading: no run here changed either. Lesson 95, Step 4 measured the default cull mode on its full-screen triangle: every checked pixel black.

@nudge
The loop counts samples with an `int`, and `counts.samples` is a `uint`. What does GLSL want between them?

@nudge
In the lower half, which comes last: the normal's colour, or the bar?

@nudge
The column is half the target's width. What must be set before its draw, and how many vertices does it draw?

@mine

@seen The left column is there: the tray lit from the G-buffer above, its normals as colours below, and the amber bar, four parts of 12 bytes. Eight checks that failed until now pass: its two lit facets, its edge, its normals, its two of the bar, the size, and the nearer gem. The right column is still velvet, and its eight checks fail.

## Step 13 · The visibility buffer's second pass {think sim=13}

A new shader, `Shaders/resolve.frag`, and in `Gems.cpp` the last step of `Setup`, `"resolve"`, and the right column
drawn. The resolve reads the [[id]] of every sample, finds each triangle's facet in the storage buffer, lights it as
the lighting pass does, and averages. Below, sample 0's [[id]] as a colour of its own, and the bar.

**The maths, whole.** All the [[visibility buffer]] kept of a sample is which triangle. Everything else is looked up:
the [[id]] less 1 is the triangle's place in the facets, the same buffer `gbuffer.frag` wrote from. A facet is 32 bytes,
read once for every sample; in Lesson 95 it was the triangle's three vertices. The [[ids]] are `R32_UINT`, so the shader
declares a `usampler2DMS`, and `texelFetch` returns unsigned integers: the [[id]] is the first, `.r`.

An [[id]] of 0 is the value the target was cleared to: the velvet. The test comes before the 1 is taken off: 0 less 1,
unsigned, is 4294967295, a place far outside the buffer. `Shade` and its constants are the lighting pass's, so the two
columns' upper halves agree within a level (Step 6). That level is the [[G-buffer]]'s rounding, the albedo to 8 bits
and the normal to 16-bit floats where the facets are 32-bit floats: checked only by reading.

The lower half shows sample 0's [[id]] through the README's `IdColour`, which multiplies it by 2654435761 and takes
three bytes of the product. Neighbouring triangles get unrelated colours, and the picture shows every triangle the
[[G-buffer]]'s normals cannot tell apart, the fans of a gem's table among them. One sample's [[id]], never the mean:
[Lesson 45](lesson:45#step-5), Step 5 resolved integers with `SAMPLE_ZERO` for the same reason. The bar is the
lighting pass's, in this column's colour. By numbers:

```
uint32_t id = 0u;                        // a sample where no triangle was drawn
bool nothing = id == 0u;                 // true: the velvet, and no facet is read
uint32_t wrapped = id - 1u;              // 4294967295: the facet the 1 taken off first would name
uint32_t drawn = 5u;                     // a sample of triangle 4
uint32_t facet = drawn - 1u;             // 4: the facet gbuffer.frag wrote from
glm::vec3 first = IdColour(1u);          // (121, 55, 158) / 255: triangle 0's colour below
glm::vec3 next = IdColour(2u);           // (243, 110, 60) / 255: triangle 1's, nothing like it
```

@question 4294967295 0
**Too early.** A sample of nothing, its 1 taken off before the test: which facet would it read?
@hint
0 less 1 in a 32-bit unsigned integer.
@worked
2^32 - 1 = 4294967295: far past the 218 facets, where what a read returns is not defined.
@end

@question 109 0
**A colour.** What is the red byte of `IdColour(3u)`?
@hint
3 × 2654435761, kept to 32 bits; red is bits 8 to 15.
@worked
7963307283 less 4294967296 is 3668339987, 0xDAA66D13: bits 8 to 15 are 0x6D, 109.
@end

@question 71 0
**This column's bar.** At 4 samples of 4 bytes, what is the x of the bar's last coloured pixel?
@hint
`perSample` is 16 here.
@worked
16 × 4 = 64 pixels, `along` 0 to 63: x 8 to 71. A third of the [[G-buffer]]'s bar, 192 pixels.
@end

@question 218 0
**The last triangle.** What [[id]] does the tray's last triangle, number 217, leave in the target?
@hint
`vis.frag` adds 1.
@worked
218. The resolve reads facet 217, the last of the 218.
@end

**Write** `resolve.frag` as the README declares it (the [[ids]] as a `usampler2DMS`, the facets as `gbuffer.frag`'s
buffer, the lighting pass's push block, velvet, constants and `Shade`, this column's bar colour and `IdColour`). Its
edge cases:

- an [[id]] of 0 adds the velvet, tested before the 1 is taken off;
- the facet is at the [[id]] less 1;
- every sample's triangle is lit, then the sum divided by the count;
- the lower half shows sample 0's [[id]] alone.

In `Gems.cpp`, `"resolve"`: its set, the [[ids]] with Step 12's sampler and `facets_`, and its pipeline from Step 12's
function; in the frame, the right column after the left, with `vCounts_`.

@byhand
Q: No test for 0?
A: The shader reads facet 4294967295, far outside the buffer, where what a read returns is not defined. On the course's GPU the pixel at (258, 2) came out black, 0 0 0 for 9 5 18, and "Where no gem is, the [[visibility buffer]]'s column is velvet" fails (run a06).
Q: The facet read at the [[id]] itself?
A: Every pixel takes the next triangle's facet; the last triangle's [[id]], 218, reads facet 218, one past the table's end. The blue gem's facet at (290, 163) is 3 8 23 for 16 42 117, and 3 checks fail (run a04).
Q: Sample 0's triangle alone lit?
A: The pixel at (449, 183), across an edge, is the table's colour, 91 230 237, where the blend 54 158 164 is expected, and that check fails (run a12). The edge is as jagged as with one sample a pixel, and the other three samples' [[ids]] were stored for nothing.
Q: The lower half shows the mean of the samples' [[ids]]?
A: At (322, 450), across the edge between two triangles, the mean is another triangle's number and the pixel is 249 252 96 for 161 5 8: "An [[id]] is never averaged" fails (run a16).
Q: `Shade` changed on one side only?
A: Checked only by reading: no run here changed it. Each lit check of this column expects the left column's colour, within a level.

@nudge
`texelFetch` of a `usampler2DMS` returns a `uvec4`. Which of its four is the [[id]]?

@nudge
The facets are at binding 0 in `gbuffer.frag`. Which binding does this shader's block name?

@mine

@seen Both columns are there: the same tray lit twice, each from what its own pipeline stored, and the two upper halves agree within a level (Step 6). Below on the right are the [[ids]] as colours: every triangle has its own, so a gem's flat table, one colour in the normals on the left, is a fan of colours here. The right bar is a third of the left one's length, 16 bytes a pixel against 48. All 18 checks pass.

## Step 14 · App B: the app, the ball, and five targets {think sim=14}

App B's first form: a device that can draw, a ball, and the five targets its first pass will draw into, an albedo and
the normal four ways. Each frame, for now, clears the target to the night. By numbers:

```
Common::Mesh ball = Common::MakeSphere(1.f, 64, 32);   // vertices: 33 rows of 65; indices: no triangle at a pole
size_t scene = sizeof(Copper::Scene);                  // 68: a mat4, 64 bytes, then the float
uint32_t floats = Formats::FindFormat(kWays[0].format)->blockBytes;  // 8: x, y, z in 16-bit floats
uint32_t bytes = Formats::FindFormat(kWays[1].format)->blockBytes;   // 4: x, y, z in 8 bits, and a byte unused
uint32_t oct8 = Formats::FindFormat(kWays[2].format)->blockBytes;    // 2: two 8-bit numbers
uint32_t oct16 = Formats::FindFormat(kWays[3].format)->blockBytes;   // 4: two 16-bit numbers
```

**The contract.** `Setup` runs `"device"`, `"ball"` and `"targets"`:

- the ball turned and in a vertex and an index buffer;
- the camera's matrix and `--dimples` (28) in `scene_`;
- and five targets of half the output's size, each drawn into and then read.

Each frame clears the target to the night, (0.020, 0.030, 0.050), leaves it in `FinalLayout()`, and submits once.
`--dimples` below 2 fails, `InvalidArgument` (`renders/options.out`).

`kWays` is the README's table of the four ways, one `Way` each: a name, a format, whether its two numbers are
octahedral, and the bits of each number (0 for 16-bit floats). The panels, the bindings, the bars and Step 18's
measurement all read it in this order:

| `kWays` | Name | Format | Octahedral | Bits |
|---|---|---|---|---|
| 0 | x, y, z in 16-bit floats | `VK_FORMAT_R16G16B16A16_SFLOAT` | no | 0 |
| 1 | x, y, z in 8 bits | `VK_FORMAT_R8G8B8A8_UNORM` | no | 8 |
| 2 | octahedral in 8 bits | `VK_FORMAT_R8G8_UNORM` | yes | 8 |
| 3 | octahedral in 16 bits | `VK_FORMAT_R16G16_UNORM` | yes | 16 |

The device, the class and `main.cpp` start as App A's (Step 9); this device needs no feature beyond drawing.
`Common::MakeSphere` (`Common/Shapes.hpp`) returns a `Mesh`: vertices with a position, a normal and a uv, and indices.
In uv, u runs once round the ball, v from pole to pole, and the dents will sit in a grid of uv. Every vertex's position
and normal are turned by `glm::rotate` of 0.6 radians about the line from the origin to the camera, so that the rows of
dents run aslant on the screen. Where u grows is then not where the screen's x grows, and Step 15's frame cannot be
right by accident. The camera, `Common::Perspective` of 35 degrees, aspect 1, near 1, far 10, times `Common::LookAt`
from (3.6, 1.1, 0.9) to the origin, stands mostly along +x. On the screen, the ball's left side has normals with z above
0, its right side below, and the octahedral fold (Step 5) treats the two differently. The targets: `ResolveExtent` of
half the output, as App A's, one sample, usage `RequiredUsage` of `ColourWrite` and `Sampled`.

@byhand
Q: How many triangles does the ball have?
A: 11904 indices, 3968 triangles: 64 × 31 from the squares' upper triangles and as many lower ones, none at a pole.
Q: The third target made `R8G8B8A8_UNORM`?
A: With the finished app, "The third target's bar stops at 2 bytes" fails, 17 of 18 (run b28).
Q: The fourth target made `R8G8_UNORM`?
A: "The fourth target's bar: 4 bytes" fails, and the picture does not change enough for any other check to see it, 17 of 18 (run b06): the bytes are the bar's to show.
Q: `Sampled` left out of the targets' usage?
A: The layer reports each of the five writes into the set (`VUID-VkWriteDescriptorSet-descriptorType-00337`), and the app then crashes, exit code -1073741819: stage 4 stops (run b27).

**Also required.** `Copper::Scene`, a `glm::mat4` `viewProjection` then a `float` `dimples`, 68 bytes (a
`static_assert`: the shaders' push block). A normal turned by the same rotation as its position (a rotation takes a
sphere's normals with its points: checked only by reading).

**Write** `main.cpp`, `Copper.hpp` and `Copper.cpp`, up to the targets.

@details Need a reminder? glm::rotate, and a mat3 from a mat4
`glm::rotate(glm::mat4{1.f}, angle, axis)` returns the matrix that turns by `angle` radians about `axis`, which must be
unit length. Its upper left three by three is the turn alone: `glm::mat3{m}` takes it, and turns a `glm::vec3` with
`*`.
@end

@nudge
`MakeSphere` returns the mesh by value. Can you turn its vertices if you keep it `const`?

@nudge
Which axis leaves the line from the ball to the camera where it was?

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, `Shaders/pack.frag`, which Step 15 writes: no check is read until then.

## Step 15 · The first pass: a hammered normal, in the world {think sim=15}

Two new shaders, `Shaders/ball.vert` and `Shaders/pack.frag`, and in `Copper.cpp` one more step of `Setup`, `"first
pass"`, and a frame that draws the ball into the five targets. `pack.frag` works the normal out and stores it the
plain way: the copper and an alpha of 1 in the albedo, x, y, z as they are in the float target. Step 16 adds the three
packed ways.

The normal is a dent's. The README's `Hammered` takes the uv and returns a normal in tangent space: x where u grows, y
where v grows, z out of the [[surface]]. A dent is a shallow bowl in each cell of uv, and outside the bowls it returns
(0, 0, 1). Tangent space is not the world, and the mesh brings no tangents: the frame is
[Lesson 33](lesson:33#step-10)'s, Step 10. N is the interpolated normal made unit length. dP/du and dP/dv come from the
derivatives of the world position and of uv, across (`dFdx`) and down (`dFdy`), solved together and divided by `det`.
T is the part of dP/du square to N; B is `cross(N, T)`, with the sign that points it where v grows. One pixel, worked on
the CPU with numbers chosen so that u and v run aslant on the screen, as on the turned ball:

```
glm::vec3 dpdx{0.f, -0.00314f, -0.01256f}, dpdy{0.f, -0.00628f, 0.00628f};  // the world position's change
glm::vec2 duvdx{0.002f, 0.001f}, duvdy{-0.001f, 0.002f};                    // uv's change: aslant on the screen
float det = duvdx.x * duvdy.y - duvdx.y * duvdy.x;                         // 0.000005
glm::vec3 dpdu = (dpdx * duvdy.y - dpdy * duvdx.y) / det;                  // (0, 0, -6.28): a unit of u, in the world
glm::vec3 dpdv = (dpdy * duvdx.x - dpdx * duvdy.x) / det;                  // (0, -3.14, 0): a unit of v
glm::vec3 N{1.f, 0.f, 0.f};                                                // the interpolated normal, unit length
glm::vec3 T = glm::normalize(dpdu - N * glm::dot(N, dpdu));                // (0, 0, -1)
float handedness = glm::dot(glm::cross(N, T), dpdv) < 0.f ? -1.f : 1.f;   // -1: cross(N, T) is (0, 1, 0), v goes down
glm::vec3 B = glm::cross(N, T) * handedness;                               // (0, -1, 0): where v grows
glm::vec3 tn = Hammered({0.025f, 7.5f / 14.f}, 28.f);                      // (-0.508, 0, 0.862): a dent's wall
glm::vec3 n = glm::normalize(tn.x * T + tn.y * B + tn.z * N);              // (0.862, 0, 0.508): in the world
```

(`Hammered` here is the README's, with the push block's `dimples` as its second argument.)

**The contract.** `pack.frag` writes the copper (0.95, 0.64, 0.54), alpha 1, at location 0 and the dent's normal in
the world, w 1, at location 1. Each frame draws the ball into the five targets and hands them to the second pass.

`ball.vert` is plumbing: it hands the world position, the normal and the uv on to `pack.frag` (the ball's vertices are
already in the world) and places the vertex with the matrix. Both shaders declare the push block `Scene`.

`"first pass"`: a pipeline of the two shaders, `Common::Vertex3D::Layout()` for its vertex input, and five colour
formats, the albedo's and then the ways' in `kWays`' order. In the frame the five targets are cleared to 0 and stored,
and the ball is drawn once with `vkCmdDrawIndexed`. The ball is convex and its back faces are culled, so no depth
target is needed.

@byhand
Q: T from the step across the screen alone, `normalize(dpdx)`, in the trace?
A: (0, -0.243, -0.970): 14 degrees off (0, 0, -1). On the ball, the check "T points where u grows" reads a dent's wall at 0.526 where 0.404 is expected, and all three checks of that dent fail (run b22).
Q: B's sign left out, `cross(N, T)` as it is?
A: On this ball `cross(N, T)` points against v: each dent is lit as a bump, the wall that faces the light is 0.162 for 0.604, and 4 checks fail (run b20).
Q: The tangent-space normal used as a world direction?
A: 8 of the 18 checks fail (run b19).
Q: The dent's normal worked out and not used, the ball lit with N?
A: The dents are gone: the two walls the checks read are 0.375 and 0.412 for 0.604 and 0.211 (run b24).
Q: `dFdxFine` and `dFdyFine` in place of `dFdx` and `dFdy`?
A: They compile to other instructions, and stage 3's two checks, which look for `OpDPdx` and `OpDPdy`, fail (run b25).
Q: dP/du and dP/dv not divided by `det`?
A: All 18 checks pass, and the capture is identical to the reference's (run b21; `renders/captures.out`): the vectors are made unit length afterwards. A mesh with mirrored uv has a `det` below 0 there, and the division turns T and B round (Lesson 33, Step 7). Checked only by reading here.
Q: N's part not taken away from dP/du?
A: All 18 checks pass, though 17432 of the picture's 262144 pixels change, by 33 levels at most (run b23; `renders/captures.out`): no check reads the change. Checked only by reading here.
Q: The pipeline names the two octahedral formats the other way round?
A: With the finished app the layer reports attachments 3 and 4 at the draw, the "imageView format (VK_FORMAT_R8G8_UNORM) must match the corresponding format in VkPipelineRenderingCreateInfo::pColorAttachmentFormats[3] (VK_FORMAT_R16G16_UNORM)" (`VUID-vkCmdDrawIndexed-dynamicRenderingUnusedAttachments-08910`), and stage 4 stops (run b18).
Q: No hand-over?
A: With the finished app the layer reports each target at the draw that reads it (`VUID-vkCmdDraw-imageLayout-00344`), and a "READ_AFTER_WRITE hazard detected" for each: stage 4 stops (run b26).

**Also required.** The push range and `vkCmdPushConstants` name both stages (a push must name every stage of the
range it writes, `VUID-vkCmdPushConstants-offset-01796`: checked only by reading). Three of the five targets are not
written until Step 16: what they hold after this step's pass is not defined, and nothing reads them yet.

**Write** `ball.vert`, `pack.frag` with its first two outputs, and the step `"first pass"` with its part of the frame.

@nudge
B's sign as a choice between two constants, or as GLSL's `sign`: which can give 0, and when?

@nudge
Which of `dFdx(v_world)` and `dpdu` is the change for a unit of u?

@mine

@seen Stage 3 passes: `pack.frag` takes both derivatives. Every stage runs. The ball is in the targets and not yet in the picture: only the check of the night passes.

## Step 16 · Three more ways to store it {think sim=16}

`pack.frag` again: three more outputs. The normal Step 15 stores as three floats is also stored as x, y, z in 8 bits
each, and octahedral-encoded twice, in two 8-bit numbers and in two 16-bit numbers. Nothing can fail at run time: the
formats do the rounding.

**The maths, whole.** A UNORM target holds a number from 0 to 1, in 8 or 16 bits (Lesson 49, Step 3). A component of a
unit vector runs from -1 to 1: it goes in times 0.5 plus 0.5, and Step 17 takes it back. The float target needs no such
step: a 16-bit float has a sign. The third number of x, y, z in 8 bits is redundant, and the fourth byte holds
nothing: four bytes.

Octahedral: Step 5's encoding, with one trap. The fold's sign is a choice between 1 and -1, with 0 counted as plus:
GLSL's `sign` returns 0 for 0, and a fold multiplied by 0 would lose x or y. The same two numbers, taken to 0..1, go to
both octahedral outputs: the formats differ, 8 bits and 16, not the shader. What the 8 more bits buy is Step 18's
measurement. Step 5's direction, as Step 18 will encode it on the CPU, and what each target keeps of it:

```
glm::dvec3 n{0.6, 0.0, -0.8};                               // a unit normal of the lower half: z below 0
glm::dvec2 e = OctEncode(n);                                // (1, 0.571): on the octahedron (0.429, 0, -0.571), folded
glm::dvec2 stored = e * 0.5 + 0.5;                          // (1, 0.786): taken to 0..1 for a UNORM target
uint32_t x8 = Formats::FloatToUnorm(float(stored.x), 8);    // 255
uint32_t y8 = Formats::FloatToUnorm(float(stored.y), 8);    // 200: what the 8-bit target keeps of 0.786
uint32_t y16 = Formats::FloatToUnorm(float(stored.y), 16);  // 51492 of 65535: the 16-bit target, 257 times finer
```

@question 128 0
**Straight up.** (0, 0, 1) encodes to (0, 0). What byte does the 8-bit target keep for its first number?
@hint
0 taken to 0..1, then times 255, rounded to the nearest, a half up (Lesson 49, Step 9).
@worked
0 × 0.5 + 0.5 = 0.5; 0.5 × 255 = 127.5, rounded up: 128.
@end

@question -1 0
**Another of the lower half.** What is the second number of (0, -0.6, -0.8)?
@hint
After the division, (0, -0.429, -0.571); then the fold, with y's own sign.
@worked
y becomes (1 - |x|) with y's sign: (1 - 0) × -1 = -1. The first is (1 - 0.429) × +1 = 0.571, x's sign being that of 0.
@end

@question 0.279 0.001
**The upper half.** What is the first number of (0.48, 0.6, 0.64)?
@hint
z is above 0: no fold, only the division.
@worked
0.48 + 0.6 + 0.64 = 1.72; 0.48 / 1.72 = 0.279 (and 0.6 / 1.72 = 0.349).
@end

@question 1 0
**Straight down.** What is the first number of (0, 0, -1)?
@hint
Both x and y are 0, and 0 counts as plus.
@worked
(1 - 0) × 1 = 1, and the second is 1 too: the square's corner. With GLSL's `sign`, 0 × 1: (0, 0), which decodes as
straight up.
@end

**Write** in `pack.frag` the outputs at locations 2, 3 and 4, as the README declares them: a `vec4` and two `vec2`, and
a function `OctEncode` from a `vec3` to a `vec2`. Its edge cases:

- the division comes first;
- the fold only where z is below 0, each number from the other's size;
- a sign of 0 counts as plus;
- each number written times 0.5 plus 0.5, to both octahedral outputs;
- and x, y, z to location 2 times 0.5 plus 0.5, with w 1.

@byhand
Q: x, y, z written to location 2 as they are?
A: What Step 17 reads back and takes to -1..1 points elsewhere: the pixel at (408, 119) is 15 10 8 for 148 99 84, and "A UNORM target holds 0 to 1" fails (run b10).
Q: No division by |x| + |y| + |z|?
A: Only on the octahedron is z equal to 1 - |x| - |y|, which is how the decoding gets it back. The pixel at (90, 324) is 105 71 60 for 184 124 105, and 5 checks fail (run b04).
Q: The fold left out?
A: A normal with z below 0 is stored as its mirror image above: (0.6, 0, -0.8) as (0.429, 0), as (0.6, 0, 0.8) is. The dent's shadowed wall far round the ball is 0.476 for 0.135; both checks of the lower half fail (run b01).
Q: The fold without the swap, x to 1 - |x| and y to 1 - |y|?
A: The patch low on the ball is 0.043 for 0.284, and "The fold swaps x and y" fails (run b03).
Q: The pair written without times 0.5 plus 0.5?
A: Every number below 0 is stored as 0: the pixel at (90, 324) is 15 10 8, and 5 checks fail (run b12).
Q: GLSL's `sign` in the fold?
A: Checked only by reading: no pixel the checks read has a normal with an x or y of exactly 0. The last question shows what it does to (0, 0, -1).

@nudge
`n.yx` is the pair the other way round. How does that make the fold one line?

@nudge
Work (0.6, 0, -0.8) through your function by hand: do you get (1, 0.571)?

@mine

@seen The same picture, the night: all five targets now hold the ball, and Step 17 draws them. No check passes that did not before.

## Step 17 · The second pass: four panels {think sim=17}

Two new shaders, `Shaders/screen.vert` and `Shaders/show.frag`, and in `Copper.cpp` one more step of `Setup`, `"second
pass"`, an option, `--shine`, and a frame that draws the picture. Four panels, in each the ball lit from the
normal as one target holds it, decoded that target's way.

**The maths, whole.** Which panel and which texel, as App A's Step 12. The pixel modulo the targets' size is the texel.
The pixel's x divided by the width, plus twice its y divided by the height, is the panel, 0 to 3, in `kWays`' order.
The three UNORM normal targets cannot say "nothing": a cleared one decodes to a direction like any other, and the
float one's 0 has no direction. The albedo's alpha does: 1 where the first pass drew, 0 where the clear stayed.

Four ways back. Panel 0: x, y, z as stored. Panel 1: each times 2 less 1. Panels 2 and 3: the two numbers, each times 2
less 1, through `OctDecode`, Step 5's last item. Every way ends by making the vector unit length: rounding has taken it
off the sphere, and a point of the octahedron is shorter than 1 everywhere but at its six corners. Then the README's
`Shade`: a matt part, and a sharp glint whose exponent is `--shine`. The 8-bit pair of Step 16, read back:

```
glm::dvec2 read = glm::dvec2(255.0, 200.0) / 255.0 * 2.0 - 1.0;   // (1, 0.569): the 8-bit pair, back to -1..1
glm::dvec3 n = OctDecode(read);                                   // (0.604, 0, -0.797): z below 0, folded back
int way = 300 / 256 + 2 * (400 / 256);                            // 3: pixel (300, 400), the bottom right panel
```

(0.604, 0, -0.797) is not quite (0.6, 0, -0.8): 200 of 255 is 0.784, not 0.786. Step 18 measures that angle.

@question 0.25 0.001
**Upper half.** Decoding (0.5, 0.25): what is z before the vector is made unit length?
@hint
1 - |x| - |y|.
@worked
1 - 0.5 - 0.25 = 0.25, above 0: no fold. Made unit length, (0.816, 0.408, 0.408).
@end

@question -1 0
**A corner.** Decoding (1, 1): what is z?
@hint
z is below 0, so the fold gives x and y back from each other's sizes.
@worked
1 - 1 - 1 = -1. The fold: x = (1 - |1|) × 1 = 0, y = 0. (0, 0, -1), straight down, as Step 16 encoded it.
@end

@question 1 0
**A panel.** Which panel holds pixel (300, 100)?
@hint
x / 256 + 2 × (y / 256), in whole numbers.
@worked
1 + 2 × 0 = 1: the top right, x, y, z in 8 bits.
@end

@question 0.0039 0.0001
**The middle byte.** The 8-bit target holds 128. What number does the shader get back after times 2 less 1?
@hint
128 / 255 first.
@worked
128 / 255 = 0.50196; × 2 - 1 = 0.0039. Not 0: 0.5 lies between two of 8 bits' 256 values.
@end

**Write** `screen.vert`, App A's `fullscreen.vert` under this name. And `show.frag` as the README declares it: five
`sampler2D` (the albedo, then the four ways' targets), the push block `Bars`, the night, the constants and `Shade`. And
a function `OctDecode` from a `vec2` to a `vec3`. Its edge cases:

- an albedo whose alpha is below 0.5 is the night;
- panel 1's numbers times 2 less 1;
- panels 2 and 3 through `OctDecode`, the fold only where z is below 0;
- every normal made unit length before it is lit.

In `Copper.cpp`, `"second pass"`:

- `bars_.shine` from `--shine` (300);
- the set of the five targets with a nearest sampler, from an allocator of its own;
- a pipeline as Step 12's, its push range a `Bars` (36 bytes, a `static_assert`);
- in the frame, inside the rendering, the full-screen triangle's draw.

@byhand
Q: Every pixel lit, the alpha's test left out?
A: At (2, 2), in the first panel, the normal is the 0 the float target was cleared to, which has no direction, and GLSL leaves `normalize` of a zero vector undefined. On the course's GPU the pixel came out black, 0 0 0 for 5 8 13, and "Where the ball is not, the night" fails (run b07).
Q: Panel 1's numbers read as they are?
A: The glint lands on the pixel at (408, 119), 255 236 194 for 148 99 84, and its check fails (run b11).
Q: The fold left out of the decoding?
A: The wall far round the ball is 0.310 for 0.135, and both checks of the lower half that read it fail (run b02).
Q: `OctDecode` returns the point as it is, not unit length?
A: (0.5, 0.25) would be lit as (0.5, 0.25, 0.25), 0.612 long. On the ball the pixel at (90, 324) is 113 76 65 for 184 124 105, darker because a short normal gives a smaller dot product, and 2 checks fail (run b05).
Q: Two bindings swapped?
A: Two panels would swap. Checked only by reading: no run here did it.

@details Need a reminder? An array in a push block
`uint bytes[4]` in GLSL and `std::array<uint32_t, 4>` in C++ both lie as four 4-byte numbers, 16 bytes, and so do
`float worst[4]` and `std::array<float, 4>`. An array of `bool` or of `double` would not: their sizes differ between
the two languages.
@end

@nudge
`textureSize` of a `sampler2D` asks for a level. Which one?

@nudge
The fold in `OctDecode` reads x and y as they came in, not after z is known. Why does that matter?

@mine

@seen Four copper balls, each lit from its own target. Look into the brightest glint at full size: in the bottom left panel, octahedral in 8 bits, it is crossed by steps that the top left one, in floats, does not have. Ten checks pass now: the night, the three of the dent's walls, the UNORM target's, and the five of the two octahedral panels. The eight that read a bar fail: Step 18 draws them.

## Step 18 · The measurement, and the bars {think sim=18}

The last step of `Setup`, `"measure"`, with an option, `--directions`; and in `show.frag` the two bars under each
panel. `Measure` works out on the CPU how far each way turns a normal at worst. It takes many directions, puts each
through the way's encoding, the format's rounding and the decoding, and keeps the largest angle between what went in
and what came out. By numbers, with Lesson 49's conversions:

```
double back = ThroughUnorm(0.3, 8);                                  // 0.302: 0.65 kept as 166 of 255
double half = ThroughHalf(0.1);                                      // 0.0999756: the nearest 16-bit float
double right = AngleBetween({1.0, 0.0, 0.0}, {0.0, 1.0, 0.0});       // 90 degrees
glm::dvec3 n{0.6, 0.0, -0.8};
double cost = AngleBetween(n, Stored(n, kWays[2]));                  // 0.315 degrees: octahedral in 8 bits
```

**The contract.** `"measure"` tries `--directions` (100000) directions of the README's spiral against each way of
`kWays`. It keeps each way's worst angle in degrees and its format's bytes in `bars_`, and logs a line for each, the
angle with four decimals. `--directions` of 0 fails, `InvalidArgument` (`renders/options.out`).

| Function | Takes | Returns |
|---|---|---|
| `ThroughUnorm` | a number from -1 to 1, and bits | it taken to 0..1, `Formats::FloatToUnorm` and `UnormToFloat` with those bits, taken back |
| `ThroughHalf` | a number | `Formats::FloatToSmallFloat` and `SmallFloatToFloat` with 5 bits of exponent, 10 of mantissa and a sign |
| `Stored` | a direction and a `Way` | octahedral: encoded, each number through `ThroughUnorm`, decoded; 0 bits: each component through `ThroughHalf`; else each through `ThroughUnorm`; then unit length |
| `AngleBetween` | two unit vectors | degrees, `std::atan2` of the length of their cross product and their dot product |

A direction goes through exactly what a pixel's normal goes through: encoded as `pack.frag` does, rounded as the
format stores it, decoded as `show.frag` does (the figure). The encoding and the decoding are written again in C++, in
doubles (`OctEncode` on a `glm::dvec3`, `OctDecode` on a `glm::dvec2`), so that the only loss measured is the
format's. `FloatToUnorm` gives the stored number for a float from 0 to 1, rounded to the nearest, and `UnormToFloat`
what a shader reads back ([Lesson 49](lesson:49#step-9), Step 9). `FloatToSmallFloat` and `SmallFloatToFloat` do the
same for a small float of the bits they are given ([Lesson 49](lesson:49#step-10), Step 10). The directions are the
README's spiral from one pole to the other, the golden angle between one and the next, which covers the sphere with no
pole favoured.

@figure measure

The angle is not the arc cosine of the dot product: near 0 that fails. The cosine of 0.0036 degrees is 1 less 2 parts
in a thousand million, and a `float` just below 1 is 1 less 6 parts in a hundred million. The cross product's length
is the angle's sine, which is as large as the angle itself: `atan2` of it and the dot product, in doubles, is right at
every angle.

Then the bars, in `show.frag`, where the texel's x is 8 to 247, with `along` = x - 8:

- at y 228 to 235 the bytes bar, its colour where `along` is below 16 × the way's `bytes` (16 pixels a byte);
- at y 240 to 247 the angle bar, its colour where `along` is below 200 × the way's `worst` (200 pixels a degree);
- the track elsewhere in both.

The README gives the three colours.

@byhand
Q: With the defaults the app logs 0.0215, 0.3777, 0.9269 and 0.0036 degrees (Step 5). How long is the angle bar of x, y, z in 8 bits, and of octahedral in 16 bits?
A: 200 × 0.3777 = 75.5: `along` 0 to 75, 76 pixels. 200 × 0.0036 = 0.72: `along` 0 alone, one pixel.
Q: 100 directions in place of 100000?
A: 0.7115 degrees for the third way, where 100000 find 0.9269: the worst direction is rare, and a short search misses it (the reference app's run, `renders/window.out`, under `97b --directions 100`).
Q: The fold left out of the CPU's encoding?
A: Every direction of the lower half comes back as its mirror image. The two octahedral ways' worst angles are 179.4488 and 179.4869 degrees, and "Octahedral in 8 bits: the bar stops at 0.93 degrees" fails, the bar across the whole track (run b08).
Q: The 8-bit x, y, z rounded to 16 bits?
A: A worst angle of 0.0015 degrees for 0.3777, and "x, y, z in 8 bits: the worst angle is 0.38 degrees" fails (run b13).
Q: The fraction cut off where the format rounds?
A: 0.7585 and 1.8540 degrees, twice the true ones, and both checks of where a bar stops fail (run b14).
Q: The number given to `FloatToUnorm` as it is, from -1 to 1?
A: Every negative number is held at 0: the worst angles are 89.8871 and 179.2313 degrees, and both checks of where a bar stops fail (run b15).
Q: The 16-bit float converted as if it had no sign?
A: Every negative component comes back 0: the worst angle is 89.9999 degrees, and "16-bit floats: the bar stops at 0.02 degrees" fails (run b16).
Q: The angle from `acos` of the dot product, in floats?
A: The 16-bit octahedral way's worst angle comes out 0.0000 for 0.0036, its bar's one pixel is gone, and "Octahedral in 16 bits: an angle too small for acos" fails. The 16-bit floats' comes out 0.0198 for 0.0215 (run b09).
Q: Components counted in place of bytes?
A: 4, 4, 2, 2 for 8, 4, 2, 4: the checks of the first and fourth targets' bars fail (run b17).

**Also required.** The option `--directions` with `AddOption`; the log line's words as the README gives them,
`std::format("{:.4f}", angle)` for the four decimals; `bars_.worst` as a `float`.

**Write** the step `"measure"` and its functions in `Copper.cpp`, and the bars in `show.frag`.

@details Need a reminder? glm's vectors of doubles
`glm::dvec3` and `glm::dvec2` are GLM's vectors of `double`; `glm::cross`, `glm::dot`, `glm::length`,
`glm::normalize` and `glm::degrees` work on them as on the float ones. Where a function takes a `float`, convert at the
call with `static_cast<float>`, which says the lost digits are meant.
@end

@nudge
`ThroughUnorm` is given a number from -1 to 1. What must happen to it before `FloatToUnorm`, and after `UnormToFloat`?

@nudge
In the shader, `bars.bytes[way]` and `bars.worst[way]`: where does `way` come from?

@mine

@seen Each panel now carries its two bars: the upper one is the bytes of the normal's target, the lower one the worst angle that packing costs. Compare the two panels on the right, 4 bytes each: x, y, z in 8 bits above has an angle bar of 76 pixels, octahedral in 16 bits below a bar of one pixel (0.3777 degrees against 0.0036). The eight checks of the bars pass, and with them all eighteen.

# Run it

## Step 19 · Run it {quick}

```
RunApps.bat 97
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's reference framework in place of yours. In a window, `RunApps.bat 97a window` and `RunApps.bat 97b window`;
both finished apps ran so here, each capture checked against its spec, with nothing from the validation layer
(1.4.357; each run's "Instance created" line says "validation on"; `renders/window.out`):

@terminal renders/window.out 1-12

Then play. App A: `--seed 5` turns the gems another way; look at the lower right panel, the [[ids]], for the fans of
the tables. App B: `--shine` is the glint's sharpness. Try 2000 and 20, and compare the four glints at full size.
`--dimples 12` makes larger dents; `--directions 100` finds smaller worst angles (Step 18).

@details Deeper: what another GPU may do differently
Three things here hold for the course's GPU only, and no other GPU was run. App A's edge checks read pixels whose four
samples straddle an edge. Vulkan fixes where the samples sit inside a pixel only on a GPU that reports
`standardSampleLocations` (the course's does). On any other they sit where that GPU puts them, and those two checks
allow 8 levels. App A needs `R32_UINT` at 4 samples, which the course's GPU offers though its limit for integer
formats is 1: a GPU that offers only 1 ends `Setup` with the error Step 10 writes. And `ChooseSampleCount` asks for the
counts each format can be drawn with, while App A's targets are also read by a shader. An image's counts are those
that every one of its uses allows (Lesson 45, Step 4). So a GPU that draws `R32_UINT` at 4 samples but samples integer
formats at 1 only (its `sampledImageIntegerSampleCounts`; the course's GPU offers {os|1 and 4|1, 4 and 8}) cannot have these targets
at 4 samples. There, `Setup` does not end with Step 10's words. App B's angle bars are the CPU's, the same
everywhere, but its panels are the GPU's rounding (Step 5). The last lines of `renders/window.out` are what the
course's GPU reports of these limits:

@terminal renders/window.out 19-28
@end

@box At work
A [[G-buffer]] is sized by its widest reader: every byte it holds is written for each sample a triangle covers and read
again for each sample lit. Engines pack it hard for that reason: the normal octahedral in two numbers, roughness and
metalness in the bytes that frees, depth instead of a position. A [[visibility buffer]] goes the other way, 4 bytes and
a lookup, and pays when triangles are small: Step 4's grid put 34 triangles in a block of 64 pixels. Which is cheaper is
a measurement on the scenes the product draws, with the GPU's own counters.
@end

# Where this shows up next

- [Lesson 98](lesson:98) is multi-pass orchestration.
