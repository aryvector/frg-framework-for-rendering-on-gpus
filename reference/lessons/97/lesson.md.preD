lesson: 97
title: Bandwidth compared with a G-buffer
emoji: 📦
kind: Shader
time: about three and a half hours: ten minutes of warm-up, fifty of reading with measurements, then ten steps over two apps, each run.

# Warm-up

One fixit from Lesson 96, about ten minutes. A colleague's CPU copy of the sampler's mip level gives levels too fine,
more so the further back a pixel is, up to 3 levels. Before you open a hint, say which of a pixel's two rates of change the sampler takes
its level from.

@fixit 96a

# Before you start

@outcome
Two apps about what a deferred frame stores, on your framework, and `RunApps` checks both. App A draws one tray of
faceted gems through two deferred [[pipelines]] side by side, at four samples a pixel: a G-buffer, whose first pass
writes what each sample's [[surface]] is, 12 bytes, and a visibility buffer, whose first pass writes which triangle, 4.
Above, each lit from what it stored; below, what it stored, and a bar of its bytes. App B draws a hammered copper ball
whose normal is stored four ways at once, from 8 bytes down to 2, lights it from each, and measures the angle each
packing costs. Measured first: on the course's GPU, the fragments each first pass shades, back to front and front to
back, and the triangles a small block of pixels holds; and, on the CPU with Lesson 49's conversions, how far two 8-bit
or two 16-bit numbers turn a normal.

**Time:** about three and a half hours: ten minutes of warm-up, fifty of reading with measurements, then ten steps over
two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two ways to defer {background}

Both [[pipelines]] draw the scene twice. A G-buffer's first pass writes, for each fragment that passes the depth test, what
the [[surface]] is: its colour in an RGBA8 target, 4 bytes, and its normal in an RGBA16F target, 8 bytes. Its second pass
reads those 12 bytes at every pixel and lights it. A visibility buffer's first pass writes only which triangle, an
R32UI [[id]], 4 bytes (Lesson 95); its second pass reads the [[id]], and from it whatever the [[surface]] needs. Counts, not times:
the course's GPU runs on the CPU, and its times would say nothing of a GPU's; what it reports exactly is how many
fragments each first pass shaded, and from those and the formats, the bytes.

With several samples a pixel (Lesson 45) every one of those targets holds a texel for each sample, and the bytes are
multiplied by the sample count: Step 3.

@figure bytes_

## Step 2 · Measured: the rectangles, two orders {background}

Four overlapping rectangles, grey at the back, then red, green, blue; a depth test, `LESS`; the G-buffer's [[pipeline]] in
the left half of a 256 by 128 picture, the visibility buffer's in the right; each first pass inside a statistics query of
fragment shader invocations (Lesson 81) (`renders/measure97.cpp`, run by `renders/make.sh`; everything it printed is in
`renders/make.out`):

@terminal renders/make.out 1-15

Back to front, every fragment passed the depth test as it came, nearer than all before it: 28144 shaded for 13456
pixels covered, through both [[pipelines]] alike. Front to back, the course's GPU shaded 13456, exactly the pixels covered:
a fragment behind one already drawn was rejected before its shader ran. How early another GPU rejects one is its own,
and so is the count: "These values are intended to measure relative statistics on one implementation. Various device
architectures will count these values differently" (the specification, "[[Pipeline]] Statistics Queries").
The two halves agreed everywhere, within 3 in a channel: the G-buffer rounds the colour to 8 bits before it lights it,
the resolve does not.

With the normal stored in RGBA8 UNORM, an unsigned format, every negative component became 0: grey's and blue's normals
became (0, 0, 0), green's (0, 0.3, 0), every one shorter than 0.5, which the lighting pass takes for nothing drawn. Of the
13456 pixels covered, 11632 were black. Red's became (0.5, 0, 0), just long enough, and was lit dimly.

The program is plain Vulkan, with the shaders of this lesson's earlier single app (kept in the maintainer's files, not
in your course). The run shown is of 22 November, measured with validation layer 1.4.357 on lavapipe (llvmpipe, a
software GPU; Vulkan 1.4.318): the last three lines of `renders/make.out` name them. The program's own messenger notes
each error the layer reports and lets the call go on; "the layer: nothing" says it noted none.

## Step 3 · The bytes, and what several samples do to them {background}

The bytes follow from Step 2's counts and the formats. Back to front, 28144 fragments were shaded: the G-buffer's first
pass wrote 28144 × 12 = 337728 bytes, the visibility buffer's 28144 × 4 = 112576. Front to back, 13456 fragments:
161472 bytes against 53824. Each second pass reads every pixel of its half, 128 × 128 = 16384 of them: 196608 bytes
for the G-buffer, 65536 for the [[ids]]. Three times as much, in both passes, in both orders: the same fragments, 12
bytes against 4.

These are the targets' bytes only. Both first passes also test and write one depth target, D32, alike for both
[[pipelines]]; it is left out of both counts. A visibility buffer's second pass also reads what the [[id]] stands for:
Lesson 95's read each pixel's triangle, three indices and three positions; App A's reads one entry of a table, 32
bytes a triangle, which every pixel of the triangle shares. How much of that a GPU's caches hold is the GPU's, and is
not counted here.

Now several samples. A target of 4 samples a pixel holds 4 texels for every pixel, and a first pass writes each sample
a triangle covers. App A's targets are 256 by 256 at 4 samples; what it logs of them (the reference app's run,
`renders/appvariants.out`):

@terminal renders/appvariants.out 8-9

The G-buffer is 48 bytes a pixel, the [[ids]] 16. A hardware resolve (Lesson 45, Step 5) cannot shrink them before
they are read: averaging two normals gives a direction neither [[surface]] has, and the average of two [[ids]] is the
[[id]] of some third triangle. So the second pass reads every sample, lights each, and averages the lit colours: the
whole 3145728 bytes a frame for the G-buffer, 1048576 for the visibility buffer.

A shader reads a multisampled target through a sampler type of its own: `sampler2DMS` (`usampler2DMS` for an integer
format), and `texelFetch(target, texel, sample)`, whose third argument is the sample's number, not a mip level: a
multisampled image has one level, and nothing filters it. This is new in this lesson: Lesson 45's samples were resolved into an image of one sample
before anything read them. Two mistakes, measured with App A (Step 7's runs a18 and a25):

- The 4-sample targets declared `sampler2D` in the shader: the validation layer reports, at the draw, that the
  descriptor "has VkImage ... created with VK_SAMPLE_COUNT_4_BIT, but OpTypeImage has marked it as single-sampled"
  (`VUID-RuntimeSpirv-samples-08725`).
- Targets of 1 sample read through `sampler2DMS`: the layer reports each at the draw, the image "created with VK_SAMPLE_COUNT_1_BIT, but OpTypeImage has
  marked it as multisampled" (`VUID-RuntimeSpirv-samples-08726`).

## Step 4 · Measured: triangles a block {background}

The visibility buffer read back, the distinct triangles in each 8 by 8 block of its half: 1.4 for the rectangles, 33.9
for a grid of 64 by 64 quads, 8192 triangles (the rectangles' in Step 2's first case; the grid's here):

@terminal renders/make.out 16-19

A block of the rectangles holds one triangle, or two at an edge, 4 at most; a block of the grid, 34 on average and 46 at
most.
Counted in this lesson are the targets' bytes. A resolve like Lesson 95's also reads, for each triangle in a block, its
vertices: one or two triangles' (four at most) for a block of the rectangles, 34 for a block of the grid, for 64 pixels. Large
triangles favour the [[ids]]; the smaller they get, the more of the first pass's saving the second pass spends again.

## Step 5 · Packing the normal: two numbers for three {background}

A G-buffer that stays a G-buffer can still shrink. Its largest part here is the normal, 8 bytes: three 16-bit floats
and a fourth nobody reads. A unit normal has only two degrees of freedom (its length is known), so two numbers can
hold it. Which two matters: x and y alone lose the sign of z, and angles are uneven. The **octahedral** encoding takes
the direction to a point of a square, evenly enough and with nothing wasted:

1. **Onto the octahedron.** Divide the normal by |x| + |y| + |z|. The point now lies on the octahedron
   |x| + |y| + |z| = 1, in the same direction.
2. **Seen from above.** Where z is 0 or more, keep x and y: the upper half of the octahedron, seen from above, is the
   diamond |x| + |y| ≤ 1 inside the square from -1 to 1. z is not stored: it is 1 - |x| - |y|.
3. **The lower half, folded out.** Where z is below 0, the four lower triangles are folded outwards, each over its
   outer edge, into the square's four corners: x becomes (1 - |y|) with x's sign, and y becomes (1 - |x|) with y's
   sign. Now |x| + |y| is above 1, which is how the decoding knows.
4. **Back.** z = 1 - |x| - |y|. If it is below 0, the same fold again gives x and y back. Then the point is made unit
   length.

@figure oct

One direction through it, by hand: n = (0.6, 0, -0.8). |x| + |y| + |z| = 1.4, so the point on the octahedron is
(0.429, 0, -0.571). z is below 0: x becomes 1 - |0| = 1, y becomes 1 - |0.429| = 0.571 (y's sign, and 0 counts as
plus). Stored: (1, 0.571). Back: z = 1 - 1 - 0.571 = -0.571, below 0, so x = 1 - 0.571 = 0.429 and y = 1 - 1 = 0;
(0.429, 0, -0.571) made unit length is (0.6, 0, -0.8).

Both numbers run from -1 to 1, and a UNORM target holds 0 to 1 (Lesson 49, Step 3; Step 2 above measured what happens
to a negative number): each is stored times 0.5 plus 0.5, and read back times 2 less 1.

How much does it cost? App B measures it on the CPU: 100000 directions spread over the sphere, each encoded, rounded
as the format stores it with Lesson 49's conversions, decoded, and compared with the direction it started as. The worst
angle of each way, as the reference app logs it (`renders/appvariants.out`):

@terminal renders/appvariants.out 18-21

At the same 4 bytes, two 16-bit octahedral numbers turn a normal by 0.0036 degrees at worst, x, y and z in 8 bits by
0.3777: a hundred times nearer, because every pair of numbers is a direction, where most triples of 8-bit numbers are
not unit vectors at all, and the fourth byte holds nothing. Two 8-bit numbers, 2 bytes, turn it by 0.9269 degrees:
a quarter of the first way's bytes, for under a degree. Whether a degree shows depends on what is lit with it: on
matt paint, never; in a sharp glint, it can: App B's ball is polished for that reason, and its 2-byte panel shows steps across the glint. These are the CPU's numbers
for what each format holds, from Lesson 49's functions; the targets themselves were not read back. Lesson 49, Step 5
compared those functions with what the course's GPU writes: the same for 8-bit UNORM, a step apart for 3 of 2000
16-bit values, and for 16-bit floats the GPU rounded towards zero where the functions round to the nearest, both
allowed. So a GPU's own worst angle for the first way may be a little larger than the bar's.

## Step 6 · Two apps: a tray of gems, a copper ball {background}

@figure panels

**App A, a tray of gems.** Seven faceted gems, 218 triangles, each triangle a facet with one normal and one colour
(the README gives the tray: the checks read its pixels). The tray is drawn twice into targets of half the output's
size, 256 by 256, at 4 samples a pixel: once into a G-buffer of albedo and normal, once into a visibility buffer of
[[ids]]. Each [[pipeline]] then draws a column of the picture. Its upper half is the tray lit: the G-buffer's lighting
pass reads each sample's albedo and normal; the visibility buffer's resolve reads each sample's [[id]] and looks the
triangle's facet up in a table, the same table the G-buffer's first pass wrote from. The two halves agree within a
level: of the 65536 pixels, 56590 are the same in every channel and 8946 one level apart (`renders/halves.py`,
`renders/halves.out`, from the reference app's picture). Its lower half is what was stored, as colours, the normals on the left and the [[ids]] on the right, each
triangle a colour of its own: a gem's flat table is one colour in the normals and a fan of triangles in the [[ids]] (a fan: triangles that all
share one corner and spread out from it, as `BuildGems` cuts each table).
Under it, a bar of the bytes a pixel, cut at every sample: 48 against 16.

**App B, a copper ball.** A ball with rows of hammered dents. The dents are not in the mesh: the README gives each
dent's normal in tangent space, and the first pass turns it into the world with Lesson 33's frame, worked out from
derivatives. That one normal is written to four targets at once, four ways (Step 5), beside an albedo whose alpha
says "something is here". The second pass draws four panels, the ball lit from each target, with a sharp glint, so
that a turned normal shows; under each panel, the bar of the normal's bytes and the bar of its worst angle, which the
app measures on the CPU with Lesson 49's conversions.

## Step 7 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`).
`renders/appvariants.out` holds what each run printed, without the two paragraphs under each failed check (why it
matters, and the hint) and with at most ten of the log's lines of errors and warnings. The lesson is the one each
mistake belongs to: this lesson's (97), or an older one the apps use.

Measured with validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318). Each run's messenger is
FRG's own, which logs what the layer reports and lets the call go on (the tests' messenger would stop the call). So a
run the layer reports still draws its frame, and fails at its end on the count of errors: those are the table's
"stage 4" rows, but for a13 (the app's own refusal) and b27 (a crash).

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 97 | the G-buffer's normal stored in `R8G8B8A8_UNORM` | stage 5, 12 of 18 | six of the left column: lit facets, the edge, the normals, the bar |
| a02 | 97 | `gbuffer.frag`'s two outputs the other way round | stage 5, 12 of 18 | six of the left column |
| a03 | 97 | `vis.frag` writes the triangle's number without the 1 | stage 5, 13 of 18 | five of the right column |
| a04 | 97 | the resolve reads the facet at the [[id]] itself | stage 5, 15 of 18 | three of the right column's lit half |
| a05 | 97 | the lighting pass without its test for nothing drawn | stage 5, 17 of 18 | the left column's velvet: black |
| a06 | 97 | the resolve without its test for 0 | stage 5, 17 of 18 | the right column's velvet: black |
| a07 | 97 | the visibility buffer's bytes counted as 12 a sample | stage 5, 17 of 18 | where its bar stops |
| a08 | 97 | the depth target's 4 bytes counted into the G-buffer's bar | stage 5, 17 of 18 | where its bar stops |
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
| a24 | 26 | the targets' sampler linear | stage 4 | a validation error at the resolve's draw |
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
| b27 | 94 | the five targets' usage without `Sampled` | stage 4, exit code 139 | validation errors at the set's writes, then a crash |

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught: by a check of the picture, at stage 3, or at stage 4. The lower half's patch that b20 and b24 change lies on a
dent's wall, so it reads the frame as well as the fold. Four mistakes pass, each for a reason measured and said where
the code is written: the colour targets' samples not stored (a17: the course's GPU keeps them, Step 11), no barrier on
depth between the two first passes (a22: the layer's synchronization checks report nothing, Step 11), no division by
`det` (b21: the capture is the reference's in every pixel, Step 15), and N's part not taken away from dP/du (b23: the
picture changes, in 17432 of its 262144 pixels, by 33 levels at most, and no check reads the change, Step 15). Lesson
26's rows are the barriers, the layouts and the sampler. They change no pixel on this GPU: the captures of a22, a23,
a24 and b26 are the reference's in every pixel (`renders/captures.sh` runs them again and compares;
`renders/captures.out`). Stage 4 is their check, and it catches all of them but a22.

# Part 2 · Where the code goes

## Step 8 · Two apps, their files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/97a/Source/` (new) | `main.cpp`, `Gems.hpp`, `Gems.cpp`; in `Shaders/`: `gems.vert`, `gbuffer.frag`, `vis.frag`, `fullscreen.vert`, `lighting.frag`, `resolve.frag` | 9 to 13 |
| `Apps/97b/Source/` (new) | `main.cpp`, `Copper.hpp`, `Copper.cpp`; in `Shaders/`: `ball.vert`, `pack.frag`, `screen.vert`, `show.frag` | 14 to 18 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks, and a block
to copy, the tray of gems for App A and the dents' tangent-space normal for App B, which the checks depend on to the
pixel and which this lesson is not about) and `expected.spec` (the checks). Each app is a class of yours in
`namespace Apps`, derived from your framework's `FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21): `Setup`
makes what every frame uses, `ExecuteIteration` records and submits one frame, and `main.cpp` is the one line that runs
it. Each app also uses two older lessons, where it needs them:

- App A uses [Lesson 94](lesson:94) (render targets: `ResolveExtent` for their size, `RequiredUsage` and `ValidateUses`
  for their usage) and [Lesson 45](lesson:45) (several samples a pixel: `ChooseSampleCount` for the count every
  attachment's format allows, and what the samples cost).
- App B uses [Lesson 49](lesson:49) (what a format's bits hold: `FloatToUnorm` and `UnormToFloat`,
  `FloatToSmallFloat` and `SmallFloatToFloat`) and [Lesson 33](lesson:33) (tangent space: T, B and N from derivatives,
  B's sign worked out).

`RunApps 97` runs both apps, App A and then App B, each through the five stages; `RunApps 97a` runs only App A. Run
`RunApps.bat 97a` (Linux: `./RunApps.sh 97a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, its device, and the gems {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Gems.hpp` and `Gems.cpp`. The class
`Apps::Gems` makes a device that can draw, builds the tray of gems the README gives, and puts it where a GPU can read
it: the triangles' corners in a vertex buffer, and one `Facet` a triangle, its normal and colour, in a storage buffer.
Each frame, for now, it clears the whole target to the velvet's colour and leaves it in the layout the framework
expects. Its input is the command line, which the framework reads, with one option of the app's own, `--seed`; its
result, a captured frame of one colour. A device or a buffer that cannot be made comes back from `Setup` as an error,
which the framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21). An option is declared in the constructor with `AddOption`
   (`Framework/App.hpp`): its name, a line for `--help`, and the variable it is written into before `Setup`.
2. **A device that can draw.** `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and
   logs the first that fails. The first is `CreateDevice` ([Lesson 37](lesson:37#step-16), Step 16), given a
   `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) that asks for a queue family that can draw. Step 11
   will ask for one feature more.
3. **The gems, given.** `BuildGems` appends, for every triangle, its three corners, already in the world, and one
   `Facet`: the triangle's normal, out of the gem, and the gem's colour. Seven gems, 218 triangles. Every triangle is
   flat and one colour, so one normal and one colour a triangle is all there is to know about the [[surface]].
4. **One draw, so that a triangle has a number.** All 654 corners go into one vertex buffer and will be drawn with one
   draw: then a fragment shader's `gl_PrimitiveID` is the triangle's place in the list, and so its `Facet`'s place.
   That number is what the visibility buffer will store, and what the G-buffer's first pass will look its albedo and
   normal up with.
5. **Two buffers.** `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes a host-visible buffer of a span's
   elements and writes them into it: the corners with vertex-buffer usage, the facets with storage-buffer usage, since
   shaders will read them as a block.
6. **The camera.** One matrix for both first passes: `Common::Perspective` times `Common::LookAt`
   (`Common/Maths.hpp`, shipped with FRG), from in front of the tray. `Perspective` takes a field of [[view]] in radians,
   an aspect, near and far, and returns a projection matrix for Vulkan, +y up on the screen; `LookAt` takes an eye
   and a target and returns the [[view]] matrix of a camera there.
7. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `COLOR_ATTACHMENT_OPTIMAL`; one rendering clears it to the
   velvet and draws nothing yet (Steps 12 and 13 draw into this rendering); then it goes to its `FinalLayout()`, the
   layout the framework captures it from, and the command buffer is submitted once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Gems.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Gems`.
2. `Gems.hpp`: the class `Gems`, final, in the namespace `Apps`, derived from `FRG::Framework::App`: a constructor, the
   two overrides `Setup` and `ExecuteIteration`, and a public struct `Facet` of two `glm::vec4`, `normal` and
   `albedo`. Private: `MakeGems`; the option's variable `seed_`, 97 at first; `corners_` and `facets_`, each an
   optional `Buffer`; `triangles_`; `viewProjection_`, a `glm::mat4`.
3. `Gems.cpp`: copy the README's block (`AppendTriangle`, `AppendGem`, `BuildGems`) into an unnamed namespace, with a
   check at compile time that a `Facet` is 32 bytes; the velvet's colour as a constant `Common::Colour`, red `0.035f`,
   green `0.020f`, blue `0.070f`.
4. The constructor passes the name `"Gems"` and a one-line brief to `App`, and declares the option `"seed"` with
   `AddOption()`.
5. `Setup`: return `RunSteps` of two steps. `"device"`: a `DeviceFeatureSet`, its `GraphicsOperations()`, then
   `CreateDevice` given the set, moved in. `"gems"`: `MakeGems`.
6. `MakeGems`: two vectors, filled by `BuildGems()` with the seed; `triangles_` is the number of facets, logged; the
   matrix is `Common::Perspective()` of 40 degrees in radians, aspect `1.f`, near `1.f`, far `20.f`, times
   `Common::LookAt()` from 6.2 along +z to the origin; `corners_` is `Resources::HostBuffer()` of the corners with
   `VK_BUFFER_USAGE_VERTEX_BUFFER_BIT`, `facets_` the same of the facets with `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`.
7. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission. Move the frame's target from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL` with `TransitionImage`, colour aspect.
8. One `VkRenderingAttachmentInfo` for the target's view: that layout, loaded with `VK_ATTACHMENT_LOAD_OP_CLEAR` to the
   velvet, stored. A small helper that fills one from a view, a layout, a store operation and a clear value will serve
   five attachments by Step 11. `vkCmdBeginRendering()` over the target's whole area, then `vkCmdEndRendering()`.
9. Move the target on to its `FinalLayout()`; end the command buffer; return what the frame's `Submit` returns.

@rules
the class `Apps::Gems`, derived from `FRG::Framework::App`, in `Source/Gems.hpp` and `Source/Gems.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the tray exactly as the README's block gives it, with seed 97 unless `--seed` says otherwise | every check of the picture reads a pixel of this tray: which facet is under it, which way it faces, which gem is in front. Another tray is another picture.
one corner is one `glm::vec3`, 12 bytes, three corners a triangle, in `BuildGems`' order; one `Facet` is two `glm::vec4`, 32 bytes, in the same order | Step 11's pipeline reads the vertex buffer 12 bytes a vertex, and its draw numbers the triangles in this order; the shaders' std430 `Facet` is two `vec4`, 16 bytes each. A `static_assert` on the struct's size says so where it would otherwise fail silently. Checked only by reading it: no run here changed a size.
the target cleared to the velvet, (0.035, 0.020, 0.070), by the rendering that will hold both columns | the two checks "Where no gem is ..." read 9 5 18, the velvet as 8 bits store it, and until Steps 12 and 13 draw the columns the clear is all there is: a half-built app's picture is then defined, not whatever the image held.
the target left in `FinalLayout()` | the framework reads the target from that layout after the frame (`Framework/App.hpp`, `TargetImage::FinalLayout`). Lesson 56 measured the target left in another layout: stage 4 stops.
one `Submit` a frame | a second `Submit` is refused by `Submit` itself, `InvalidArgument`, "Frame::Submit called twice in frame N: a frame submits once"; none is reported by `ExecuteIteration`'s caller, "ExecuteIteration must Submit exactly once; frame N submitted 0 times" (`Framework/App.hpp`, `Frame::Submit`). Checked only by reading it: no run here submitted twice or not at all.

@checks The two checks of the velvet pass already: the whole picture is velvet.

@hint
Lesson 56's App A started the same way; the sample in `Framework/App.hpp`'s comment is the shape. `HostBuffer` takes a
`std::span` of the elements: `std::span<const glm::vec3>(corners)`. `Common::Colour` has `AsClearColor()`, a
`VkClearColorValue`; a `VkClearValue` holds it in its `color`. `glm::radians` turns degrees into radians. The trap:
`DeviceFeatureSet` cannot be copied, so make it, call its setters, then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Gems>(argc, argv)

Gems(): App("Gems", "A tray of gems deferred two ways: ...")
    AddOption("seed", "How the gems are turned", seed_)

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet; features.GraphicsOperations()
              return CreateDevice(move(features)),
    "gems":   return MakeGems() })

MakeGems:
    BuildGems(seed_, corners, facets)
    triangles_ = facets.size(); log "the gems: 7, <triangles_> triangles"
    viewProjection_ = Perspective(radians(40), 1, 1, 20)
                      * LookAt((0, 0, 6.2), (0, 0, 0))
    corners_ = HostBuffer(span of corners, VERTEX_BUFFER, "corners")
    facets_  = HostBuffer(span of facets, STORAGE_BUFFER, "facets")

Cleared(view, layout, store, clear):
    a VkRenderingAttachmentInfo: that view and layout, loadOp CLEAR,
    storeOp store, clearValue clear

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> COLOR_ATTACHMENT)
    colour = Cleared(frame.Target().View(), COLOR_ATTACHMENT, STORE,
                     kVelvet.AsClearColor())
    vkCmdBeginRendering(area frame.Target().Area(), 1 layer, colour)
    vkCmdEndRendering
    TransitionImage(cb, target, COLOR_ATTACHMENT -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen Every stage runs: the app has no shader of its own to check at stage 3, and stage 5 reads a picture that is all velvet. The two checks of the velvet pass; the sixteen others read a gem or a bar.

## Step 10 · The targets: their size, their samples, their uses, their bytes {think}

@job
`Gems.cpp` again: one more step of `Setup`, `"targets"`, and an option, `--samples`. `MakeTargets` makes the four
images both first passes draw into, the G-buffer's albedo and normal, the visibility buffer's [[ids]], and one depth
target, all one size and one sample count, and works out what a pixel of each [[pipeline]] costs in bytes. Inputs: the
output's extent and `--samples`, 4 unless the command line says otherwise. Result: four images, the two counts the
second passes will be pushed, and three log lines. Failures: `--samples` that is not 2, 4, 8, 16, 32 or 64 is
`InvalidArgument`; what `ChooseSampleCount` refuses comes back as it is; a count of 1 is `NotSupported`; a problem
`ValidateUses` finds is `InvalidArgument`; an image that cannot be made comes back as it is.

@idea
1. **The size follows the output.** Each [[pipeline]] gets a column of the picture, half its width, and shows its
   targets texel for pixel, lit above and as stored below: so the targets are half the output's width and half its
   height. `ResolveExtent` ([Lesson 94](lesson:94#step-7), Step 7) takes a `TargetSize`, relative to the output at
   scale 0.5, and the output's extent, and returns the extent: 256 by 256 for 512 by 512.
2. **One sample count for every attachment.** The colour targets and the depth target of a rendering share one count.
   `ChooseSampleCount` ([Lesson 45](lesson:45#step-13), Step 13) takes the GPU, the formats and the count wanted, and
   returns the highest count, at most that, which every format can be drawn with. It asks each format, not the
   device's limits: on the course's GPU the limit for integer colour formats is 1 sample, and `R32_UINT` can be drawn
   with 4 all the same (Lesson 45, Step 4).
3. **One sample is refused.** The second passes read their targets sample by sample, through `sampler2DMS`, and a
   target of one sample is not a multisampled image (Step 3). So a count of 1 ends `Setup` with an error that says
   why, where a picture of nothing would not.
4. **The usage is the list of uses.** Each colour target is drawn into and then read by a shader: `ColourWrite` and
   `Sampled`. The depth target is only tested and written: `DepthWrite`. `ValidateUses` ([Lesson 94](lesson:94#step-8),
   Step 8) returns the problems of such a list, none here; `RequiredUsage` turns it into the image's usage bits. A
   use left out is a bit left out, found far from where the image was made (Lesson 94, Step 3).
5. **The images.** `ImageBuilder` (Lesson 26) with the extent, the format, `SetSamples` and the usage. Four times:
   a lambda that takes the format, the uses, a name and where the image goes keeps them alike.
6. **The bytes.** `Formats::FindFormat` (`Formats/FormatTable.hpp`, given with Lesson 49) returns a format's
   `FormatInfo`, and its `blockBytes` is the bytes of one texel. A sample of the G-buffer is one texel of each of its
   two targets, 4 + 8; a sample of the visibility buffer is one [[id]], 4. A pixel is that times the sample count. The
   depth target is the same for both [[pipelines]] and is not counted (Step 3).

@plan
1. `Gems.hpp`: a public struct `Counts` of two `uint32_t`, `samples` and `bytesPerSample`; `MakeTargets`; the option's
   variable `wanted_`, 4 at first; `extent_`; `samples_`, a `VkSampleCountFlagBits`, one sample at first; four
   optional images, `albedo_`, `normal_`, `ids_`, `depth_`; `gCounts_` and `vCounts_`, each a `Counts`.
2. `Gems.cpp`: the four formats as constants, `VK_FORMAT_R8G8B8A8_UNORM`, `VK_FORMAT_R16G16B16A16_SFLOAT`,
   `VK_FORMAT_R32_UINT` and `VK_FORMAT_D32_SFLOAT`; a check at compile time that `Counts` is 8 bytes; the option
   `"samples"`; `Setup`'s third step, `"targets"`.
3. `MakeTargets`, the size: a `FrameGraph::TargetSize` whose mode is `RelativeToOutput` and whose scale is `0.5f`;
   `extent_` is `FrameGraph::ResolveExtent()` of it and `TargetExtent()`.
4. The count: refuse a `wanted_` that is not a power of two from 2 to 64 (`std::has_single_bit()`), with
   `InvalidArgument`. Then `Rasterizer::ChooseSampleCount()` of the device's `PhysicalHandle()`, an array of the four
   formats, and `wanted_` as a `VkSampleCountFlagBits`, into `samples_`. If that is `VK_SAMPLE_COUNT_1_BIT`, fail with
   `NotSupported`, saying that the second passes need several samples.
5. The uses: one vector of `TargetUse::ColourWrite` and `TargetUse::Sampled`, one of `TargetUse::DepthWrite`; any
   problem `FrameGraph::ValidateUses()` returns for either fails with `InvalidArgument`.
6. The images: `Resources::ImageBuilder` with `extent_`, the format, `SetSamples()` of `samples_`,
   `AddUsage()` of `FrameGraph::RequiredUsage()` of the uses, a name; built into each of the four members.
7. The bytes: `gCounts_` is the sample count and the albedo's `blockBytes` plus the normal's; `vCounts_` the sample
   count and the [[id]] format's `blockBytes`, each from `Formats::FindFormat()`.
8. Log the README's three lines: the targets' size and samples, then for each [[pipeline]] its bytes a sample, a pixel
   and in all.

@rules
== The size
the targets are `ResolveExtent` of a size relative to the output, scale 0.5 | the check "The targets are half the output's size" reads the amber gem at (130, 50). Measured, scale 1: the tray is drawn into 512 by 512 targets, and the left column's draw, its viewport as wide as the targets, covers the whole picture: the G-buffer's tray, lit, at the output's size. No lower half and no bar is drawn (no pixel has the track's colour, where the reference's picture has 3712), (130, 50) is velvet, and 16 of the 18 checks fail (run a20; `renders/captures.out`).
== The samples
the count from `ChooseSampleCount` of the four formats and `--samples` | attachments drawn together share one sample count, and each format has its own counts (Lesson 45, Step 4). Measured, the count taken from the device's limits instead: the integer limit is 1 here, so the count is 1, and `Setup` fails, "these targets can have 1 sample a pixel only, with --samples 4: the second passes need several": stage 4, exit code 1 (run a13).
a count of 1 is refused, `NotSupported` | the second passes' shaders declare multisampled images. Measured, the count taken from the limits and a count of 1 not refused: the targets are made with 1 sample, the layer reports each at the draw that reads it (`VUID-RuntimeSpirv-samples-08726`, Step 3), and stage 4 stops (run a25). The refusal says it once, in `Setup`, in words.
== The uses
the colour targets' usage is `RequiredUsage` of `ColourWrite` and `Sampled`; the depth target's, of `DepthWrite` | Lesson 94, Step 8: one bit for every way the frame uses a target. Measured, `Sampled` left out: the layer reports each write of a target into a set, "references an image which was not created with VK_IMAGE_USAGE_SAMPLED_BIT" (`VUID-VkWriteDescriptorSet-descriptorType-00337`), and each hand-over to `SHADER_READ_ONLY_OPTIMAL` (`VUID-VkImageMemoryBarrier2-oldLayout-01211`): stage 4 stops (run a19). Measured, the depth target made with the colour targets' uses: the layer reports the image where it is made, "returned VK_ERROR_FORMAT_NOT_SUPPORTED" (`D32_SFLOAT` cannot be a colour attachment), then its view, the barrier and both renderings that use it, 5 errors; FRG's messenger lets each call go on, and stage 4 stops (run a21).
== The formats, and the bytes
the normal in `R16G16B16A16_SFLOAT` | a normal's components run from -1 to 1, and Step 2 measured what an unsigned format keeps of the negative ones. Measured here, the normal in `R8G8B8A8_UNORM`: the facet at (34, 163) is 115 159 255 where 16 42 117 is expected, the normals shown below are wrong, and the bar ends at 32 bytes: 6 checks fail (run a01). App B stores a normal in 4 bytes and in 2 without losing its sign.
`bytesPerSample`: the albedo's `blockBytes` plus the normal's, 12, for the G-buffer; the [[id]]'s, 4, for the visibility buffer; `samples` the count the targets were made with | the four checks of the bars read where each bar is drawn and where it stops. Measured: the depth target's 4 bytes counted in, "The G-buffer's bar stops at 48 bytes" fails (run a08); the visibility buffer counted as the G-buffer, "The visibility buffer's bar stops at 16 bytes" fails (run a07); the sample count given as 1, both bars' other checks fail, and with them the two checks of the edge, since the shaders then light one sample (run a15).

@checks No check passes that did not before: the targets exist, and nothing draws into them yet.

@hint
`TargetSize`'s mode and scale are members: `half.mode = FrameGraph::TargetSize::Mode::RelativeToOutput`. A
`VkSampleCountFlagBits` of n samples has the value n for the counts that exist, so `wanted_` converts with a
`static_cast`. `std::array<VkFormat, 4>` converts to the span `ChooseSampleCount` takes. `ValidateUses` returns a
vector of strings: the first is the error's message. `Formats::FindFormat` returns a pointer, null for a format the
table does not have; these four are in it.

@pseudo
MakeTargets:
    half = TargetSize{mode RelativeToOutput, scale 0.5}
    extent_ = ResolveExtent(half, TargetExtent())

    if wanted_ is not a power of two, or below 2, or above 64:
        return Failed(InvalidArgument, "--samples must be 2, 4, 8, ...")
    samples_ = ChooseSampleCount(Device().PhysicalHandle(),
                   {albedo, normal, id, depth formats}, wanted_)
    if samples_ is 1: return Failed(NotSupported,
        "these targets can have 1 sample a pixel only, ...")

    drawnThenRead = {ColourWrite, Sampled}; depthOnly = {DepthWrite}
    for each problem of ValidateUses of either:
        return Failed(InvalidArgument, problem)
    target(format, uses, name, out) = ImageBuilder: extent_, format,
        SetSamples(samples_), AddUsage(RequiredUsage(uses)), name
    albedo_, normal_, ids_ = target(their format, drawnThenRead, ...)
    depth_ = target(kDepthFormat, depthOnly, "depth")

    gCounts_ = {samples_, BytesOf(albedo) + BytesOf(normal)}
    vCounts_ = {samples_, BytesOf(id)}
        where BytesOf(format) = FindFormat(format)->blockBytes
    log "the targets: <w> x <h>, <samples> samples a pixel"
    for the G-buffer and the visibility buffer: log
        "<name>: <b> bytes a sample, <b * samples> a pixel,
         <pixels * b * samples> in all"

@mine

@seen The same picture: nothing draws into the targets yet. The log now says what they cost: `Apps/97a/Output/RunApps/Gems.log` holds a line with the targets' size and samples, then the two lines Step 3 showed.

## Step 11 · The two first passes {think}

@job
Three shaders, new, in `Source/Shaders/`: `gems.vert`, `gbuffer.frag` and `vis.frag`; and `Gems.cpp` again: one
feature more for the device, two more steps of `Setup`, `"facets"` and `"first passes"`, and a frame that draws the
tray twice. The G-buffer's first pass writes, for every sample a triangle covers, the triangle's albedo and normal;
the visibility buffer's writes the triangle's number plus 1. Inputs: Step 9's two buffers and camera, Step 10's four
targets. Result: the three colour targets written and handed over, in the layout a shader reads them in; the picture
does not show them yet. A set or a pipeline that cannot be made comes back as it was.

@idea
1. **Two passes that differ in one thing.** To compare what two [[pipelines]] store, everything else must be the same:
   the same corners, the same camera, the same depth test, the same sample count, one vertex shader. Only the fragment
   shader and its colour targets differ. One small function builds both pipelines from the fragment shader's name.
2. **Which triangle.** `gl_PrimitiveID` in a fragment shader is the number of the triangle being drawn, counted from
   the draw's first (Lesson 95, Step 1). It makes the shader declare the SPIR-V capability `Geometry`, which needs the
   device's `geometryShader` feature, though no geometry shader runs.
3. **The G-buffer's 12 bytes.** `gbuffer.frag` looks the triangle's `Facet` up in the storage buffer and writes its
   albedo to location 0 and its normal to location 1. A location is the index of a colour attachment: the pipeline's
   first colour format and the rendering's first attachment are the albedo's, the second the normal's.
4. **The visibility buffer's 4 bytes.** `vis.frag` writes the number plus 1, so that 0, the value the target is cleared
   to, stays "nothing here" (Lesson 95, Step 3).
5. **The facets' set.** One storage buffer at binding 0, for the fragment stage: a set [[layout]]
   ([Lesson 30](lesson:30#step-11), Step 11), an allocator with room for the three sets the app will have
   ([Lesson 30](lesson:30#step-18), Step 18), the set, and a `DescriptorWriter`
   ([Lesson 31](lesson:31#step-11), Step 11) that writes the buffer into it.
6. **The pipelines.** `GraphicsPipelineBuilder` ([Lesson 21](lesson:21#step-14), Steps 14 to 24): the two shaders;
   one vertex binding of 12 bytes with one attribute of three floats; the depth test `LESS` with depth writes and the
   depth format; the targets' sample count; a push constant range of one matrix for the vertex stage; then the colour
   formats, two for the G-buffer, one for the [[ids]].
7. **The frame.** The figure: the targets to the layouts they are drawn in; the G-buffer's rendering; a barrier on the
   depth target; the visibility buffer's rendering; the hand-over. Each rendering clears its colour targets to 0 and
   the depth to 1.0, sets a viewport and scissor of the targets' size, and draws every corner once. The colour
   targets' samples are stored, every one: the second passes read them. Depth is needed only while a pass runs, and
   is not stored.

@figure frame_a

@plan
1. `Shaders/gems.vert`: GLSL version 450; in, a `vec3` at location 0; a `push_constant` block of one `mat4`;
   `gl_Position` is the matrix times the corner with a w of `1.0`.
2. `Shaders/gbuffer.frag`: version 450; a struct `Facet` of two `vec4`, `normal` and `albedo`; at set 0, binding 0, a
   `readonly` std430 buffer holding an array of them; out, a `vec4` at location 0 and a `vec4` at location 1. `main`:
   the facet at `gl_PrimitiveID`; the first output its albedo's colour with alpha `1.0`, the second its normal with w
   `1.0`.
3. `Shaders/vis.frag`: version 450; out, a `uint` at location 0: `gl_PrimitiveID` as a `uint`, plus `1u`.
4. `Gems.hpp`: `MakeFacetSet`, `MakeFirstPasses` and `RecordFirstPasses`, which takes a command buffer; the members
   `sets_`, `facetLayout_`, `facetSet_`, `gFirst_` and `vFirst_`.
5. `Gems.cpp`, the device: after `GraphicsOperations()`, `Require()` of the member `geometryShader` of
   `VkPhysicalDeviceFeatures`. `Setup`: `"facets"` and `"first passes"` after `"targets"`.
6. `MakeFacetSet`: a `DescriptorAllocatorBuilder` for 3 sets, with 2 `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER` and 1
   `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER` a set; a set [[layout]] of one storage buffer at binding 0 for the fragment
   stage; the set; `DescriptorWriter` writes `facets_`, whole, at binding 0.
7. `MakeFirstPasses`: a lambda that takes a fragment shader's path and returns a `GraphicsPipelineBuilder` with
   `Shaders/gems.vert` and that shader, a vertex binding 0 of 12 bytes, attribute 0 of
   `VK_FORMAT_R32G32B32_SFLOAT`, `SetDepthTest()` with `VK_COMPARE_OP_LESS`, `SetDepthWrite()`, `SetDepthFormat()`,
   `SetSampleCount()` of `samples_`, and a push constant range for the vertex stage of a `glm::mat4`. `gFirst_`: that
   with `Shaders/gbuffer.frag`, the albedo's format and then the normal's as colour attachments, and the facets' set
   [[layout]]. `vFirst_`: that with `Shaders/vis.frag` and the [[id]] format.
8. `RecordFirstPasses`: the three colour targets from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`, the depth target to `VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL` through
   `VK_IMAGE_ASPECT_DEPTH_BIT`.
9. One depth attachment for both renderings: cleared to `1.f`, `VK_ATTACHMENT_STORE_OP_DONT_CARE`. A lambda that
   draws: begin a rendering over the targets' area with the colour attachments it is given and that depth attachment;
   bind the pipeline; viewport and scissor of the targets' size; bind the set if there is one; push the matrix; bind
   `corners_`; `vkCmdDraw()` of three times `triangles_` vertices; end the rendering.
10. The G-buffer: the albedo and the normal, each cleared to 0 and stored, with `gFirst_` and the facets' set. Then a
    barrier on the depth target, from `VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL` to itself. Then the visibility
    buffer: the [[ids]], cleared to 0 and stored, with `vFirst_` and no set.
11. The hand-over: the three colour targets from `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL` to
    `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`.
12. `ExecuteIteration`: call `RecordFirstPasses` right after the command buffer begins.

@rules
== The shaders
the device requires `geometryShader` | a fragment shader that reads `gl_PrimitiveID` declares the capability `Geometry`. Measured, the feature left out: the layer reports both fragment shaders' modules where they are made, "SPIR-V Capability Geometry was declared, but one of the following requirements is required (VkPhysicalDeviceFeatures::geometryShader)" (`VUID-VkShaderModuleCreateInfo-pCode-08740`); FRG's messenger lets them be made, the frame is drawn, and stage 4 stops on the two errors (run a09).
`gbuffer.frag`: the albedo at location 0, the normal at location 1; the pipeline's and the rendering's colour attachments in that order | a location is an attachment's index. Measured, the two outputs the other way round: the normal goes into the 8-bit target and the albedo into the float one, the turquoise table at (215, 174) is 24 26 247, and 6 checks fail (run a02).
`vis.frag` writes `gl_PrimitiveID` plus 1 | the [[id]] target is cleared to 0, and 0 must stay "nothing here". Measured, the number written as it is: the resolve, which takes 1 off, lands one triangle early everywhere, and triangle 0 is lost; 5 checks fail (run a03).
== The pipelines
both first passes: the depth test `LESS`, depth writes on, the depth target's format | the gems are drawn in the README's order, not from the back. Measured, no depth test: where the red gem's edge lies behind the diamond the pixel keeps the triangle drawn last, the red gem's, 41 5 10 for 165 179 194, and both checks "The nearer gem hides the farther" fail (run a10).
both pipelines made with the targets' sample count | a pipeline's sample count must be that of the attachments it draws into. Measured, `SetSampleCount` left out: the layer reports each attachment at the draw, the image "created with an image sample count (VK_SAMPLE_COUNT_4_BIT) which does not match" the pipeline's `VK_SAMPLE_COUNT_1_BIT` (`VUID-vkCmdDraw-multisampledRenderToSingleSampled-07285` for a colour attachment, `-07286` for the depth), and stage 4 stops (run a14).
== The frame
the colour targets' samples stored (`STORE`); the depth not (`DONT_CARE`) | the second passes read every sample of the colour targets after the rendering ends; nothing reads the depth again. Lesson 45, Step 6 did not store its samples, because a resolve had already read them; here nothing resolves. Measured, the colour targets' store operation `DONT_CARE`: all 18 checks pass on the course's GPU, which keeps the samples anyway (run a17). Checked only by reading it: "the contents within the render area are not needed after rendering, and may be discarded" (the specification, `VK_ATTACHMENT_STORE_OP_DONT_CARE`).
a barrier on the depth target between the two first passes | the second pass clears and writes the depth the first wrote: its writes are waited for. Measured, the barrier left out: all 18 checks pass, and the layer, with its synchronization checks on, reports nothing (run a22). Checked only by reading it.
the three colour targets taken to `SHADER_READ_ONLY_OPTIMAL` before the second passes | the sets will name that layout, and an image must be in the layout its descriptor names when it is read. Measured, in the finished app, the hand-over left out: the layer reports each target at the draw that reads it, "Cannot use VkImage ... with specific layout VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL ... that doesn't match the previous known layout VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL" (`VUID-vkCmdDraw-imageLayout-00344`, the rule's name in the 1.4.357 registry), and a hazard for each, "READ_AFTER_WRITE hazard detected": the read does not wait for the attachment's write. Stage 4 stops (run a23).

@checks No check passes that did not before: the tray is in the targets, and Step 12 is the first to show one.

@hint
`Require` takes a pointer to a member, `&VkPhysicalDeviceFeatures::geometryShader`, and chains after
`GraphicsOperations()`. A buffer block of facets in GLSL: `layout(set = 0, binding = 0, std430) readonly buffer Facets
{ Facet facets[]; };`. `WriteBuffer` takes the buffer's handle, an offset, a range (`VK_WHOLE_SIZE`) and the
descriptor's type, which is not its default. `TransitionImage` accepts the same layout twice: it then records only the
wait. A `VkClearValue{}` is all zeros, for a float target and an integer one alike. The trap: `gl_PrimitiveID` is an
`int`, and the output a `uint`.

@pseudo
gems.vert:     gl_Position = camera.viewProjection * vec4(inPosition, 1)
gbuffer.frag:  facet = facets[gl_PrimitiveID]
               outAlbedo = (facet.albedo.rgb, 1)       // location 0
               outNormal = (facet.normal.xyz, 1)       // location 1
vis.frag:      outId = uint(gl_PrimitiveID) + 1u

"device": features.GraphicsOperations().Require(geometryShader)

MakeFacetSet:
    sets_ = allocator: 3 sets; a set 2 COMBINED_IMAGE_SAMPLER,
            1 STORAGE_BUFFER
    facetLayout_ = binding 0, STORAGE_BUFFER, FRAGMENT
    facetSet_ = sets_->Allocate(*facetLayout_)
    DescriptorWriter().WriteBuffer(0, facets_, 0, WHOLE_SIZE,
                                   STORAGE_BUFFER).Update(facetSet_)

MakeFirstPasses:
    first(fragment) = builder: gems.vert, fragment,
        AddVertexBinding(0, 12), AddVertexAttribute(0, 0, R32G32B32, 0),
        SetDepthTest(true, LESS), SetDepthWrite(true),
        SetDepthFormat(D32), SetSampleCount(samples_),
        AddPushConstantRange(VERTEX, 0, sizeof(mat4))
    gFirst_ = first(gbuffer.frag) + albedo format + normal format
              + facetLayout_
    vFirst_ = first(vis.frag) + id format

RecordFirstPasses(cb):
    albedo, normal, ids: UNDEFINED -> COLOR_ATTACHMENT
    depth: UNDEFINED -> DEPTH_ATTACHMENT (depth aspect)
    depthAttachment = Cleared(depth view, DEPTH_ATTACHMENT, DONT_CARE,
                              depth 1.0)
    draw(colours, pipeline, set):
        vkCmdBeginRendering(area extent_, colours, depthAttachment)
        pipeline.Bind; viewport and scissor of extent_
        if set: vkCmdBindDescriptorSets(set)
        vkCmdPushConstants(VERTEX, viewProjection_)
        vkCmdBindVertexBuffers(corners_); vkCmdDraw(3 * triangles_)
        vkCmdEndRendering
    draw({Cleared(albedo, STORE, 0), Cleared(normal, STORE, 0)},
         gFirst_, facetSet_)
    TransitionImage(depth: DEPTH_ATTACHMENT -> DEPTH_ATTACHMENT)
    draw({Cleared(ids, STORE, 0)}, vFirst_, no set)
    albedo, normal, ids: COLOR_ATTACHMENT -> SHADER_READ_ONLY

@mine

@seen The same velvet picture, and the same two checks: the first passes run, the layer has nothing to say about them at stage 4, and nothing shows their targets yet.

## Step 12 · The G-buffer's second pass {think}

@job
`Shaders/fullscreen.vert` and `Shaders/lighting.frag`, new, and `Gems.cpp` again: one more step of `Setup`,
`"lighting"`, and the left column drawn. The lighting pass reads what the G-buffer holds at every pixel, sample by
sample. In the upper half of its column it lights each sample from its albedo and normal and averages the lit colours;
in the lower half it shows sample 0's normal as a colour, with a bar of the G-buffer's bytes a pixel over it. Inputs:
the albedo and normal targets, and the two counts of Step 10. Result: the left column of the picture. A sampler, a set
or a pipeline that cannot be made comes back as it was.

@idea
1. **One triangle over a column.** Three corners, (-1, -1), (3, -1) and (-1, 3), cover a viewport; the vertex shader
   makes them from `gl_VertexIndex`, with no vertex buffer (Lesson 95's full-screen triangle). The viewport and the
   scissor are the column: x from 0, the targets' width, the target's whole height. The triangle is a back face to the
   pipeline builder's default, so the pipeline culls nothing.
2. **Which texel, which half.** A fragment's `gl_FragCoord` is its pixel in the whole target. The targets' size comes
   from `textureSize`; the pixel modulo that size is the texel, in either half and in either column, and a pixel
   whose y is below the targets' height is in the upper half.
3. **Sample by sample.** The targets are multisampled images: `sampler2DMS`, read with `texelFetch` of the texel and
   a sample's number (Step 3). The loop runs over the samples the app pushes.
4. **Nothing drawn.** The normal target was cleared to 0 and every facet's normal is 1 long: a sample whose normal is
   shorter than 0.5 holds nothing, and counts as the velvet.
5. **Light, then average.** Each sample is lit with the README's `Shade`, and the lit colours are averaged. The other
   order, averaging the albedos and the normals and lighting once, is cheaper and wrong: the mean of two normals is
   the normal of a facet that is not there, and light is not a straight line in the normal (the figure).
6. **What is stored, and its bar.** The lower half shows one sample as it is stored: sample 0's normal, taken from
   -1..1 to 0..1 to be a colour. Over it, the bar: 4 pixels a byte, one part a sample, a one-pixel gap where each
   part starts, so the samples can be counted.
7. **The set, the sampler, the pipeline.** A combined image sampler needs a sampler even though `texelFetch` filters
   nothing: nearest, which every format allows (`SamplerBuilder`, Lesson 26: its setters describe a sampler, and `Build`
   returns the sampler or an error). A set of the two targets in
   `SHADER_READ_ONLY_OPTIMAL`. A pipeline with the target's format, no culling, the set's [[layout]] and a push
   constant range of the two counts for the fragment stage: Step 13's pipeline is the same but for its shader and its
   set, so one function makes both.

@figure samples

@plan
1. `Shaders/fullscreen.vert`: version 450; the corner from `gl_VertexIndex`: its x is 0 or 2, its y is 0 or 2;
   `gl_Position` is the corner times 2 less 1, z `0.0`, w `1.0`.
2. `Shaders/lighting.frag`: version 450; at set 0, binding 0 the albedo and binding 1 the normal, each a
   `sampler2DMS`; a `push_constant` block of two `uint`, `samples` and `bytesPerSample`; out, a `vec4` at location 0;
   the README's constants and its `Shade`.
3. `main`: the targets' size from `textureSize()`; the pixel, `gl_FragCoord` as integers; the texel, the pixel modulo
   the size.
4. Upper half: for every sample, `texelFetch()` of the albedo and of the normal at the texel and that sample; add
   the velvet if the normal's length squared is below `0.25`, else `Shade()` of the albedo and the normal made unit
   length; divide the sum by the number of samples.
5. Lower half: sample 0's normal; the velvet if it is that short, else the normal made unit length, times `0.5` plus
   `0.5`. Then, where the texel's y is 224 to 239 and its x is 8 to 247: the bar's colour where the distance along is
   below the bar's length and not at the start of a sample's part, else the track's colour, as the README gives them.
6. The output: the colour with alpha `1.0`.
7. `Gems.hpp`: `MakeSecondPass`, which takes a fragment shader's path and a set [[layout]] and returns a pipeline;
   `MakeLighting`; the members `sampler_`, `lightLayout_`, `lightSet_` and `gLight_`.
8. `MakeSecondPass`: `GraphicsPipelineBuilder` with `Shaders/fullscreen.vert` and the fragment shader,
   `CullMode::None`, `SetColorFormat()` of `TargetFormat()`, the set [[layout]], a push constant range for the fragment
   stage of a `Counts`; built.
9. `MakeLighting`: `SamplerBuilder` with `Filter::Nearest` and `MipmapMode::Nearest`; a set [[layout]] of two
   `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER`, bindings 0 and 1, fragment stage; the set, from `sets_`;
   `DescriptorWriter` writes the albedo's view at 0 and the normal's at 1, with the sampler and
   `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`; `gLight_` from `MakeSecondPass` with `Shaders/lighting.frag`.
   `Setup`: `"lighting"` after `"first passes"`.
10. `ExecuteIteration`, inside the rendering: a lambda that draws a column from its x, a pipeline, a set and a
    `Counts`: a viewport and a scissor from that x, `extent_`'s width wide and `TargetHeight()` high; the pipeline, the
    set, the counts pushed, `vkCmdDraw()` of 3 vertices. Call it with x `0u`, `gLight_`, `lightSet_` and `gCounts_`.

@rules
== Reading the targets
`sampler2DMS`, read with `texelFetch` at the pixel modulo `textureSize`, one sample at a time | the targets have 4 samples a pixel, and a shader's sampler type says whether its image has several. Measured, the two declared `sampler2D`: the layer reports each at the draw, the image "created with VK_SAMPLE_COUNT_4_BIT, but OpTypeImage has marked it as single-sampled" (`VUID-RuntimeSpirv-samples-08725`), and stage 4 stops (run a18).
a nearest sampler | the visibility buffer's set will use this sampler for `R32_UINT`, which cannot be filtered. Measured, the sampler linear: the layer reports the [[id]] target at the draw, "VK_FILTER_LINEAR ... but image view's ... format (VK_FORMAT_R32_UINT) does not contain VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT" (`VUID-vkCmdDraw-magFilter-04553`), and stage 4 stops (run a24).
== The upper half
a sample whose normal's length squared is below 0.25 is the velvet | the check at (2, 2) expects the velvet. Measured, every sample lit: a cleared sample's normal is 0, which has no direction, and GLSL leaves `normalize` of a zero vector undefined; on the course's GPU the pixel came out black, 0 0 0 for 9 5 18, and "Where no gem is, the G-buffer's column is velvet" fails (run a05).
every sample lit, then the lit colours averaged | the check at (193, 183) expects the mean of the two lit colours on either side of an edge, 53 158 164. Measured, the albedos and normals averaged first and lit once: 25 135 144, and that check fails (run a11).
== The lower half, and the bar
sample 0's normal as `normalize(normal) * 0.5 + 0.5`; the bar from `samples` and `bytesPerSample` as the README gives it | the checks "Under the G-buffer's column: its normals" and the two of the G-buffer's bar read these pixels (Step 10's runs a01, a08 and a15 are the bar's mistakes).
== The column
the column's viewport and scissor: x 0, the targets' width, the target's whole height; the pipeline with `CullMode::None` | the shader finds its texel from the pixel, so the column must be where the checks read it; and the triangle's corners run the way the builder's default cull mode removes (Lesson 95, Step 4 measured that default: every checked pixel black). Checked only by reading it: no run here changed either.

@checks The eight checks of the left column that failed until now pass: its two lit facets, its edge, its normals, its two of the bar, the size, and the nearer gem.

@hint
`textureSize` of a `sampler2DMS` takes no level: it has one. `%` works on an `ivec2`. `gl_VertexIndex` gives the corner
without a table: `vec2(float((gl_VertexIndex << 1) & 2), float(gl_VertexIndex & 2))`. `dot(n, n)` is the length
squared. `vkCmdSetViewport` and `vkCmdSetScissor` take the column's own rectangle, not `frame.SetViewportAndScissor`,
which covers the whole target. The trap: a `uint` and an `int` do not mix in GLSL without a conversion, so the loop
counts with `int(counts.samples)` and the bar's arithmetic is all `uint`.

@pseudo
fullscreen.vert:
    corner = ((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2)
    gl_Position = (corner * 2 - 1, 0, 1)

lighting.frag: main:
    size = textureSize(albedoTarget); pixel = ivec2(gl_FragCoord.xy)
    texel = pixel % size
    if pixel.y < size.y:                             // lit
        colour = 0
        for s in 0 .. counts.samples - 1:
            albedo = texelFetch(albedoTarget, texel, s).rgb
            n      = texelFetch(normalTarget, texel, s).xyz
            colour += dot(n, n) < 0.25 ? kVelvet
                                       : Shade(albedo, normalize(n))
        colour /= counts.samples
    else:                                            // as stored
        n = texelFetch(normalTarget, texel, 0).xyz
        colour = dot(n, n) < 0.25 ? kVelvet : normalize(n) * 0.5 + 0.5
        if texel.y in 224 .. 239 and texel.x in 8 .. 247:
            along = texel.x - 8; perSample = 4 * counts.bytesPerSample
            colour = along < perSample * counts.samples
                     and along % perSample != 0 ? kBar : kTrack
    outColour = (colour, 1)

MakeSecondPass(fragment, layout): builder: fullscreen.vert, fragment,
    CullMode::None, SetColorFormat(TargetFormat()), layout,
    AddPushConstantRange(FRAGMENT, 0, sizeof(Counts)); Build

MakeLighting:
    sampler_ = SamplerBuilder: Nearest, mipmap Nearest
    lightLayout_ = bindings 0 and 1, COMBINED_IMAGE_SAMPLER, FRAGMENT
    lightSet_ = sets_->Allocate(*lightLayout_)
    write: 0 albedo_ view, 1 normal_ view, sampler_, SHADER_READ_ONLY
    gLight_ = MakeSecondPass("Shaders/lighting.frag", *lightLayout_)

ExecuteIteration, between vkCmdBeginRendering and vkCmdEndRendering:
    column(x, pipeline, set, counts):
        viewport and scissor: x, 0, extent_.width x TargetHeight()
        pipeline.Bind; vkCmdBindDescriptorSets(set)
        vkCmdPushConstants(FRAGMENT, counts); vkCmdDraw(cb, 3, 1, 0, 0)
    column(0, gLight_, lightSet_, gCounts_)

@mine

@seen The left column is there: the tray lit from the G-buffer above, its normals as colours below, and the amber bar, four parts of 12 bytes. The right column is still velvet, and its eight checks fail.

## Step 13 · The visibility buffer's second pass {think}

@job
`Shaders/resolve.frag`, new, and `Gems.cpp` again: the last step of `Setup`, `"resolve"`, and the right column drawn.
The resolve reads the [[id]] of every sample, finds each triangle's facet in the storage buffer, lights it exactly as
the lighting pass does, and averages; under it, sample 0's [[id]] as a colour of its own, and the bar of the visibility
buffer's bytes. Inputs: the [[id]] target, the facets, the counts. Result: the whole picture, both columns. A set or a
pipeline that cannot be made comes back as it was.

@idea
1. **From a number to a [[surface]].** All the visibility buffer kept of a sample is which triangle. Everything else
   is looked up: the [[id]] less 1 is the triangle's place in the facets, the same buffer `gbuffer.frag` wrote from.
   Here a facet is 32 bytes, read once for every sample; in Lesson 95 it was the triangle's three vertices.
2. **An integer target.** The [[ids]] are `R32_UINT`: the shader declares a `usampler2DMS`, and `texelFetch` returns
   unsigned integers.
3. **Nothing drawn.** An [[id]] of 0 is the value the target was cleared to: the velvet. The test comes before the 1
   is taken off: 0 less 1, unsigned, is 4294967295, a place far outside the buffer.
4. **The same light.** `Shade` and its constants are the lighting pass's, so the two columns' upper halves agree:
   within a level, since the G-buffer rounded the albedo to 8 bits and the normal to 16-bit floats, and the facets
   are 32-bit floats.
5. **An [[id]] is a name.** The lower half shows sample 0's [[id]] through `IdColour`, which scrambles it into a colour:
   neighbouring triangles get unrelated colours, and the picture shows every triangle the G-buffer's normals cannot
   tell apart, the fans of a gem's table among them. One sample's [[id]], never the mean: Lesson 45, Step 5 resolved
   integers with `SAMPLE_ZERO` for the same reason.
6. **The set and the pipeline.** Binding 0 the [[ids]], with Step 12's sampler; binding 1 the facets. The pipeline is
   `MakeSecondPass` of this shader and this set's [[layout]]; the column starts at the targets' width.

@plan
1. `Shaders/resolve.frag`: version 450; the struct `Facet` and the buffer of them as in `gbuffer.frag`, here at
   binding 1; at binding 0 the [[ids]], a `usampler2DMS`; the same `push_constant` block, output, constants and
   `Shade` as `lighting.frag`, with the README's bar colour for this column, and the README's `IdColour`.
2. `main`: the size, the pixel and the texel as in `lighting.frag`.
3. Upper half: for every sample, `texelFetch()` of the [[ids]] at the texel and that sample, its first component; add
   the velvet if it is `0u`, else `Shade()` of the albedo and the normal of the facet at the [[id]] less `1u`; divide
   by the number of samples.
4. Lower half: sample 0's [[id]]; the velvet if it is `0u`, else `IdColour()` of it. Then the bar, as in
   `lighting.frag`.
5. `Gems.hpp`: `MakeResolve`; the members `resolveLayout_`, `resolveSet_` and `vResolve_`.
6. `MakeResolve`: a set [[layout]] of a `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER` at binding 0 and a
   `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER` at binding 1, fragment stage; the set, from `sets_`; `DescriptorWriter` writes
   the [[ids]]' view with the sampler and `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL` at 0, and `facets_`, whole, at 1;
   `vResolve_` from `MakeSecondPass` with `Shaders/resolve.frag`. `Setup`: `"resolve"` last.
7. `ExecuteIteration`: after the first column, the second: x `extent_`'s width, `vResolve_`, `resolveSet_`,
   `vCounts_`.

@rules
the [[ids]] read with `texelFetch` from a `usampler2DMS`, one sample at a time | `R32_UINT` at 4 samples a pixel: an integer sampler type, a multisampled one (Step 12's two measurements, runs a18 and a24, are of these targets).
an [[id]] of 0 is the velvet, tested before the 1 is taken off | the check at (258, 2) expects the velvet. Measured, no test: the shader reads facet 4294967295, far outside the buffer, where what a read returns is not defined; on the course's GPU the pixel came out black, 0 0 0 for 9 5 18, and "Where no gem is, the visibility buffer's column is velvet" fails (run a06).
the facet at the [[id]] less 1 | `vis.frag` added 1. Measured, the facet read at the [[id]] itself: every pixel takes the next triangle's facet (the last triangle's [[id]], 218, reads facet 218, one past the table's end, where what a read returns is not defined, as in run a06); the blue gem's facet at (290, 163) is 3 8 23 for 16 42 117, and 3 checks fail (run a04).
every sample's triangle lit, then the lit colours averaged | the check at (449, 183) expects the same blend as the G-buffer's column, 54 158 164. Measured, sample 0's triangle alone: the table's colour, 91 230 237, and that check fails (run a12): the edge is as jagged as with one sample a pixel, and the other three samples' [[ids]] were stored for nothing.
the lower half shows sample 0's [[id]], through `IdColour` | the checks at (476, 342) and (322, 450) read it. Measured, the samples' [[ids]] averaged: at (322, 450), across the edge between two triangles, the mean is another triangle's number and the pixel is 249 252 96 for 161 5 8: "An [[id]] is never averaged" fails (run a16).
`Shade`, its constants and the velvet exactly as in `lighting.frag` | each lit check of this column expects the left column's colour, within a level. Checked only by reading it: no run here changed the light on one side.

@checks The eight checks of the right column pass, and with them all eighteen.

@hint
`texelFetch(idTarget, texel, s).r` is the [[id]]: an integer sampler returns a `uvec4`. In GLSL `continue` skips to the
next sample after adding the velvet. Shifts and masks on a `uint` take `uint` operands: `(h >> 8) & 255u`.
`WriteBuffer`'s type argument is `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER` again. The trap: the facets are at binding 1
here and at binding 0 in `gbuffer.frag`; each shader's block names its own binding.

@pseudo
resolve.frag: main:
    size, pixel, texel as in lighting.frag
    if pixel.y < size.y:                             // lit
        colour = 0
        for s in 0 .. counts.samples - 1:
            id = texelFetch(idTarget, texel, s).r
            if id == 0: colour += kVelvet; continue
            facet = facets[id - 1]
            colour += Shade(facet.albedo.rgb, facet.normal.xyz)
        colour /= counts.samples
    else:                                            // as stored
        id = texelFetch(idTarget, texel, 0).r
        colour = id == 0 ? kVelvet : IdColour(id)
        the bar, as in lighting.frag, in this column's colour
    outColour = (colour, 1)

MakeResolve:
    resolveLayout_ = 0 COMBINED_IMAGE_SAMPLER, 1 STORAGE_BUFFER, FRAGMENT
    resolveSet_ = sets_->Allocate(*resolveLayout_)
    write: 0 ids_ view, sampler_, SHADER_READ_ONLY;
           1 facets_, 0, WHOLE_SIZE, STORAGE_BUFFER
    vResolve_ = MakeSecondPass("Shaders/resolve.frag", *resolveLayout_)

ExecuteIteration, after the first column:
    column(extent_.width, vResolve_, resolveSet_, vCounts_)

@mine

@seen Both columns are there: the same tray lit twice, each from what its own pipeline stored, and the two upper halves agree within a level (Step 6). Below on the right are the [[ids]] as colours: every triangle has its own, so a gem's flat table, one colour in the normals on the left, is a fan of colours here. The right bar is a third of the left one's length, 16 bytes a pixel against 48. All 18 checks pass.

## Step 14 · App B: the app, the ball, and five targets {think}

@job
The three C++ files of App B, in a first form: `main.cpp`, `Copper.hpp` and `Copper.cpp`. The class `Apps::Copper`
makes a device that can draw, a ball, and the five targets its first pass will draw into: an albedo, and the normal
four ways. Each frame, for now, it clears the target to the night's colour. Its input is the command line, with one
option of the app's own so far, `--dimples`; its result, a captured frame of one colour. `--dimples` below 2 is
`InvalidArgument`; a device, a buffer or an image that cannot be made comes back from `Setup` as it was.

@idea
1. **The same start as App A.** A class in `Apps`, one line of `main`, `RunSteps` with `CreateDevice` first
   (Step 9). This device needs no feature beyond drawing: one draw, and no shader reads `gl_PrimitiveID`.
2. **The ball.** `Common::MakeSphere` (`Common/Shapes.hpp`) returns a `Mesh`: vertices with a position, a normal and a
   uv, and indices. u runs once round the ball, v from pole to pole: the dents will sit in a grid of uv. Every
   vertex's position and normal are turned by one rotation about the line to the camera, so that the rows of dents
   run aslant on the screen: where u grows is then not where the screen's x grows, and Step 15's frame cannot be
   right by accident. Two `HostBuffer`s ([Lesson 15](lesson:15#step-19), Step 19) hold the vertices and the indices.
3. **A camera that sees both halves.** The octahedral fold treats normals with z below 0 differently (Step 5). A
   camera on the z axis would see only one half of them; this one stands mostly along +x, so the ball's left side on
   the screen has normals with z above 0 and its right side below.
4. **Five targets, one size, one use list.** Four panels of the picture: each target is half the output's width and
   half its height, `ResolveExtent` ([Lesson 94](lesson:94#step-7), Step 7) again. Each is drawn into and then read:
   `RequiredUsage` of `ColourWrite` and `Sampled` ([Lesson 94](lesson:94#step-8), Step 8). They differ only in
   format, and the four ways are a table: a name, a format, whether its two numbers are octahedral, and the bits of
   each number. Step 18's measurement reads the same table.
5. **The frame.** As App A's Step 9: the target cleared to the night by a rendering that draws nothing yet.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Copper.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Copper`.
2. `Copper.hpp`: the class `Copper`, final, in `Apps`, derived from `FRG::Framework::App`: a constructor, `Setup`,
   `ExecuteIteration`, and a public struct `Scene` of a `glm::mat4`, `viewProjection`, and a `float`, `dimples`.
   Private: `MakeBall` and `MakeTargets`; the option's variable `dimples_`, 28 at first; `vertices_` and `indices_`,
   each an optional `Buffer`; `indexCount_`; `scene_`; `extent_`; `albedo_`, an optional image; `normals_`, an array
   of four optional images.
3. `Copper.cpp`, in an unnamed namespace: the albedo's format, `VK_FORMAT_R8G8B8A8_UNORM`; the night's colour, red
   `0.020f`, green `0.030f`, blue `0.050f`; a check at compile time that `Scene` is 68 bytes; a struct `Way` of a
   name, a format, a `bool` and a number of bits, and the table of the four ways in the README's order:
   `VK_FORMAT_R16G16B16A16_SFLOAT`, not octahedral, 0 bits (floats); `VK_FORMAT_R8G8B8A8_UNORM`, not octahedral, 8;
   `VK_FORMAT_R8G8_UNORM`, octahedral, 8; `VK_FORMAT_R16G16_UNORM`, octahedral, 16.
4. The constructor: the name `"Copper"`, a brief, the option `"dimples"`. `Setup`: `RunSteps` of `"device"`
   (`GraphicsOperations()`, `CreateDevice`), `"ball"` and `"targets"`.
5. `MakeBall`: refuse `dimples_` below 2. The eye is at 3.6, 1.1, 0.9; the matrix is `Common::Perspective()` of 35
   degrees in radians, aspect `1.f`, near `1.f`, far `10.f`, times `Common::LookAt()` from the eye to the origin; `scene_`
   holds it and the dimples as a float. The ball is `Common::MakeSphere()` of radius `1.f`, 64 slices and 32 stacks;
   turn every vertex's position and normal by the rotation of `0.6f` radians about the eye's direction
   (`glm::rotate()`); `indexCount_`; the two `HostBuffer`s, with vertex-buffer and index-buffer usage.
6. `MakeTargets`: `extent_` as in App A's Step 10, scale `0.5f`; the usage, `FrameGraph::RequiredUsage()` of
   `ColourWrite` and `Sampled`; `ImageBuilder` with the extent, the format, the usage and a name, for the albedo and
   for each way of the table.
7. `ExecuteIteration`: as App A's Step 9, with the night's colour.

@rules
the ball: `MakeSphere(1, 64, 32)`, turned 0.6 radians about the line to the camera; the camera at (3.6, 1.1, 0.9), 35 degrees | every check of the picture reads a pixel or a small region of this ball from this camera: which dent is there, and which way the normal points. The turn is what lets a check tell T from the step across the screen (Step 15).
a normal is turned by the same rotation as its position | a rotation takes a sphere's normals with its points. Checked only by reading it: no run here turned one without the other.
the four ways in the README's order, each target's format the table's | the panels, the bindings and the bars all follow this order. Measured, with the finished app: the third target made `R8G8B8A8_UNORM`, "The third target's bar stops at 2 bytes" fails (run b28); the fourth made `R8G8_UNORM`, "The fourth target's bar: 4 bytes" fails, and the picture does not change enough for any other check to see it (run b06): the bytes are the bar's to show.
each target's usage is `RequiredUsage` of `ColourWrite` and `Sampled` | Lesson 94, Step 8. Measured, `Sampled` left out: the layer reports each of the five writes into the set (`VUID-VkWriteDescriptorSet-descriptorType-00337`), and the app then crashes, exit code 139: stage 4 stops (run b27).
the target cleared to the night, (0.020, 0.030, 0.050), and left in `FinalLayout()` | the check at (2, 2) reads the night, 5 8 13; and Step 9's rule of the layout.

@checks Stage 3 first looks for `Source/Shaders/pack.frag`, which Step 15 writes: no check is read until then.

@hint
`Common::MakeSphere` returns the mesh by value: keep it in a variable that is not `const`, since its vertices are
turned. `glm::rotate(glm::mat4{1.f}, angle, axis)` wants a unit axis: `glm::normalize(eye)`; a `glm::mat3` made from it
turns a `glm::vec3`. `std::span<const Common::Vertex3D>(ball.vertices)` for `HostBuffer`. A `constexpr std::array` of
`Way` keeps the table in one place.

@pseudo
Way { name, format, octahedral, bits }      // bits 0: 16-bit floats
kWays = { {"x, y, z in 16-bit floats", R16G16B16A16_SFLOAT, no, 0},
          {"x, y, z in 8 bits",        R8G8B8A8_UNORM,      no, 8},
          {"octahedral in 8 bits",     R8G8_UNORM,          yes, 8},
          {"octahedral in 16 bits",    R16G16_UNORM,        yes, 16} }

MakeBall:
    if dimples_ < 2: return Failed(InvalidArgument, ...)
    eye = (3.6, 1.1, 0.9)
    scene_.viewProjection = Perspective(radians(35), 1, 1, 10)
                            * LookAt(eye, (0, 0, 0))
    scene_.dimples = dimples_
    ball = MakeSphere(1, 64, 32)
    tilt = mat3(rotate(identity, 0.6, normalize(eye)))
    for each vertex: position = tilt * position; normal = tilt * normal
    indexCount_ = ball.indices.size()
    vertices_ = HostBuffer(ball.vertices, VERTEX_BUFFER)
    indices_  = HostBuffer(ball.indices, INDEX_BUFFER)

MakeTargets:
    extent_ = ResolveExtent(TargetSize{RelativeToOutput, 0.5},
                            TargetExtent())
    usage = RequiredUsage({ColourWrite, Sampled})
    albedo_ = ImageBuilder: extent_, kAlbedoFormat, usage
    for w in 0 .. 3: normals_[w] = the same with kWays[w].format

ExecuteIteration: App A's Step 9, cleared to kNight

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, `Shaders/pack.frag`, which Step 15 writes.

## Step 15 · The first pass: a hammered normal, in the world {think}

@job
`Shaders/ball.vert` and `Shaders/pack.frag`, new, and `Copper.cpp` again: one more step of `Setup`, `"first pass"`,
and a frame that draws the ball into the five targets. In this step `pack.frag` works the normal out and stores it the
plain way: the copper and an alpha of 1 in the albedo, and x, y, z as they are in the float target. The normal is the
dent's: the README's `Hammered` gives it in tangent space, and the shader turns it into the world with a frame it
works out from derivatives. Step 16 adds the three packed ways. Inputs: the ball, the camera, `--dimples`. Result: the
albedo and the first way's target written, and all five handed over; the picture does not show them yet.

@idea
1. **Where the dents are.** `Hammered` takes the uv and returns a normal in tangent space: x where u grows, y where v
   grows, z out of the [[surface]]. A dent is a shallow bowl in each cell of uv; outside the bowls it returns
   (0, 0, 1), "straight out".
2. **A frame, because tangent space is not the world.** The mesh brings no tangents. The frame is
   [Lesson 33](lesson:33#step-10)'s, Step 10: N the interpolated normal made unit length; dP/du and dP/dv from the
   derivatives of the world position and of uv, across (`dFdx`) and down (`dFdy`), solved together and divided by
   `det`; T the part of dP/du square to N; B across N and T, with the sign that points it where v grows.
3. **Why each part matters here.** The ball is turned (Step 14), so u does not grow along the screen's x: T from the
   step across alone is wrong, and a check reads it. B's sign decides whether a dent is lit as a dent or as a bump.
   The division by `det` changes no pixel of this ball (Step 7, run b21); it stays, because the next mesh may mirror
   its uv, and there `det` is below 0 and the division turns dP/du and dP/dv round (Lesson 33, Step 7).
4. **What the vertex shader hands on.** The position in the world, the normal and the uv, each interpolated; the
   corner through the camera. The ball's vertices are already in the world.
5. **One pass, five targets.** A rendering with five colour attachments; the pipeline's colour formats in the same
   order, the albedo first, then the table's four. Each attachment is a location of `pack.frag`. The ball is convex
   and its back faces are culled, so no depth target is needed.
6. **A push block for two stages.** The matrix is the vertex shader's, the number of dents the fragment shader's: one
   block of 68 bytes, one range for both stages.

@plan
1. `Shaders/ball.vert`: version 450; in, the position (location 0), the normal (1), the uv (2); the `push_constant`
   block `Scene` of a `mat4` and a `float`; out, at locations 0, 1 and 2, the world position, the normal and the uv as
   they came; `gl_Position` is the matrix times the position with a w of `1.0`.
2. `Shaders/pack.frag`: version 450; the three inputs; the same push block; out, a `vec4` at location 0, the albedo,
   and a `vec4` at location 1; the README's `Hammered`, copied.
3. `main`, the frame: N, the normal made unit length; the derivatives of the world position and of the uv with
   `dFdx()` and `dFdy()`; `det`; dP/du and dP/dv, each divided by `det`; T, dP/du less N times its part along N, made
   unit length; the handedness, `-1.0` if the cross product of N and T points against dP/dv, else `1.0`; B, that
   cross product times the handedness.
4. The normal: the dent's, `Hammered()` of the uv; its x times T plus its y times B plus its z times N, made unit
   length.
5. The outputs: location 0, the copper, `0.95`, `0.64`, `0.54`, with alpha `1.0`; location 1, the normal with w `1.0`.
6. `Copper.hpp`: `MakeFirstPass` and `RecordFirstPass`, which takes a command buffer; the member `pack_`.
7. `MakeFirstPass`: `GraphicsPipelineBuilder` with the two shaders; one vertex binding of `Vertex3D`'s stride and its
   three attributes (`Common::Vertex3D::Layout()`); the albedo's format as a colour attachment, then each way's, in
   the table's order; a push constant range for the vertex and fragment stages together, of a `Scene`. `Setup`:
   `"first pass"` after `"targets"`.
8. `RecordFirstPass`: each of the five targets from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`, and an attachment for each, cleared to 0, stored; one rendering over
   the targets' area with the five; the pipeline; a viewport and scissor of the targets' size; `scene_` pushed for
   both stages; the vertex buffer and the index buffer bound; `vkCmdDrawIndexed()` of `indexCount_` indices; then the
   five to `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`.
9. `ExecuteIteration`: call `RecordFirstPass` right after the command buffer begins.

@rules
== The frame
both derivatives, `dFdx` and `dFdy`, of the world position and of uv | stage 3's two checks look for `OpDPdx` and `OpDPdy` in `pack.frag`. Measured, `dFdxFine` and `dFdyFine` in their place: they compile to other instructions, and stage 3 stops, both checks failing (run b25).
T from dP/du, the change of position for a unit of u, not from the step across the screen | the check "T points where u grows" reads a dent's wall on the side where u grows. Measured, T from `dFdx` of the position alone: the wall is 0.526 where 0.404 is expected, and all three checks of that dent fail (run b22).
B is `cross(N, T)` times the sign of its dot product with dP/dv | measured, the sign left out: on this ball `cross(N, T)` points against v, each dent is lit as a bump, the wall that faces the light is 0.162 for 0.604, and 4 checks fail (run b20).
the dent's normal turned by the frame: `tn.x T + tn.y B + tn.z N`, made unit length | measured, the tangent-space normal used as a world direction: 8 of the 18 checks fail (run b19). Measured, the dent's normal worked out and not used, the ball lit with N: the dents are gone, and the two walls the checks read are 0.375 and 0.412 for 0.604 and 0.211 (run b24).
dP/du and dP/dv divided by `det`; N's part taken away from dP/du | Lesson 33, Step 10. Measured, the division left out: all 18 checks pass, and the capture is the reference's in every pixel (run b21; `renders/captures.out`): the vectors are made unit length afterwards, and a `det` below 0 would have turned T and B round where it was. Measured, N's part not taken away: all 18 checks pass, though 17432 of the picture's 262144 pixels change, by 33 levels at most (run b23; `renders/captures.out`): no check reads the change. Both checked only by reading them here; Lesson 33's sphere caught both.
== The pass
the pipeline's colour attachments in the order of the rendering's: the albedo, then the four ways | a location is an attachment's index, and the pipeline's format for it must be the attachment's own. Measured, with the finished app, the pipeline naming the two octahedral formats the other way round: the layer reports attachments 3 and 4 at the draw, the "imageView format (VK_FORMAT_R8G8_UNORM) must match the corresponding format in VkPipelineRenderingCreateInfo::pColorAttachmentFormats[3] (VK_FORMAT_R16G16_UNORM)" (`VUID-vkCmdDrawIndexed-dynamicRenderingUnusedAttachments-08910`), and stage 4 stops (run b18).
the push constant range names both stages, and `vkCmdPushConstants` the same two | both shaders declare the block, and a push must name every stage of the range it writes (`VUID-vkCmdPushConstants-offset-01796`). Checked only by reading it.
the five targets taken to `SHADER_READ_ONLY_OPTIMAL` after the pass | Step 17's set names that layout. Measured, with the finished app, the hand-over left out: the layer reports each target at the draw that reads it (`VUID-vkCmdDraw-imageLayout-00344`), and a "READ_AFTER_WRITE hazard detected" for each: stage 4 stops (run b26).

@checks Stage 3's two checks pass: `pack.frag` takes both derivatives. The app then runs, and the picture is the night.

@hint
Lesson 33's answer is this frame, line for line; here the map's normal comes from `Hammered` instead of a texture, so
there is nothing to decode. The handedness as a choice between two constants, `dot(cross(N, T), dpdv) < 0.0 ? -1.0 :
1.0`, never gives 0, where `sign` would at a dot product of exactly 0. `Vertex3D::Layout()` returns the stride and the
attributes, each with its location, format and offset. A stage mask may name two stages:
`VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT`. Three of the five targets are not written until Step 16:
what they hold after this step's pass is not defined, and nothing reads them yet.

@pseudo
ball.vert:  v_world = inPosition; v_normal = inNormal; v_uv = inUv
            gl_Position = scene.viewProjection * vec4(inPosition, 1)

pack.frag: main:
    N     = normalize(v_normal)
    dpdx  = dFdx(v_world); dpdy  = dFdy(v_world)
    duvdx = dFdx(v_uv);    duvdy = dFdy(v_uv)
    det   = duvdx.x * duvdy.y - duvdx.y * duvdy.x
    dpdu  = (dpdx * duvdy.y - dpdy * duvdx.y) / det
    dpdv  = (dpdy * duvdx.x - dpdx * duvdy.x) / det
    T     = normalize(dpdu - N * dot(N, dpdu))
    handedness = dot(cross(N, T), dpdv) < 0 ? -1 : 1
    B     = cross(N, T) * handedness
    tn    = Hammered(v_uv)
    n     = normalize(tn.x * T + tn.y * B + tn.z * N)
    outAlbedo = (0.95, 0.64, 0.54, 1)        // location 0
    outFloats = (n, 1)                       // location 1

MakeFirstPass:
    layout = Vertex3D::Layout()
    pack_ = builder: ball.vert, pack.frag,
        AddVertexBinding(0, layout.stride), each attribute of layout,
        AddColorAttachment(kAlbedoFormat), then each way's format,
        AddPushConstantRange(VERTEX | FRAGMENT, 0, sizeof(Scene))

RecordFirstPass(cb):
    for the albedo and the four normals:
        TransitionImage(UNDEFINED -> COLOR_ATTACHMENT)
        an attachment: its view, CLEAR to 0, STORE
    vkCmdBeginRendering(area extent_, the five attachments)
    pack_->Bind; viewport and scissor of extent_
    vkCmdPushConstants(VERTEX | FRAGMENT, scene_)
    vkCmdBindVertexBuffers(vertices_); vkCmdBindIndexBuffer(indices_)
    vkCmdDrawIndexed(indexCount_); vkCmdEndRendering
    the five: COLOR_ATTACHMENT -> SHADER_READ_ONLY

@mine

@seen Stage 3 passes, and every stage runs. The ball is in the targets and not yet in the picture: only the check of the night passes.

## Step 16 · Three more ways to store it {think}

@job
`pack.frag` again: three more outputs. The normal that Step 15 stores as three floats is also stored as x, y, z in
8 bits each, and octahedral-encoded twice, in two 8-bit numbers and in two 16-bit numbers. Input: the normal, unit
length, in the world. Result: all five targets written by one pass. Nothing can fail at run time: the formats do the
rounding.

@idea
1. **What a UNORM target holds.** A number from 0 to 1, in 8 or 16 bits (Lesson 49, Step 3). A component of a unit
   vector runs from -1 to 1: it is taken to 0..1, times 0.5 plus 0.5, on the way in, and Step 17 takes it back. The
   float target of Step 15 needs no such step: a 16-bit float has a sign.
2. **x, y, z in 8 bits.** The third number is redundant, and the fourth byte of the texel holds nothing. Four bytes.
3. **Octahedral.** Step 5's encoding: the normal divided by |x| + |y| + |z|; x and y kept; and where z is below 0,
   the fold, x to (1 - |y|) with x's sign and y to (1 - |x|) with y's sign. A function, `OctEncode`, since the CPU
   will do the same in Step 18.
4. **The sign of 0.** GLSL's `sign` returns 0 for 0, and a fold multiplied by 0 would collapse x or y. The sign is a
   choice between 1 and -1: 0 counts as plus.
5. **Two targets, one pair of numbers.** The same two numbers, taken to 0..1, go to both octahedral outputs: the
   formats differ, 8 bits and 16, not the shader. What the 8 more bits buy is Step 18's measurement.

@plan
1. `pack.frag`: three more outputs: a `vec4` at location 2, and a `vec2` at each of locations 3 and 4.
2. A function `OctEncode` that takes a `vec3` and returns a `vec2`: divide the vector by the sum of the absolute
   values of its three components; if its z is below `0.0`, its x and y become 1 less the absolute value of the
   other one, times the sign of their own, where the sign is `1.0` for 0 or more and `-1.0` below; return x and y.
3. `main`, after the two outputs of Step 15: location 2, the normal times `0.5` plus `0.5`, with w `1.0`; then the
   octahedral pair, `OctEncode()` of the normal times `0.5` plus `0.5`, to location 3 and to location 4.

@rules
== x, y, z in 8 bits
each component written as `n * 0.5 + 0.5` | `R8G8B8A8_UNORM` holds 0 to 1, and Step 2 measured what it makes of a negative number. Measured here, x, y, z written as they are: what Step 17 reads back and takes to -1..1 points elsewhere, the pixel at (408, 119) is 15 10 8 for 148 99 84, and "A UNORM target holds 0 to 1" fails (run b10).
== Octahedral
the normal divided by |x| + |y| + |z| before x and y are kept | only on the octahedron is z equal to 1 - |x| - |y|, which is how the decoding gets it back. Measured, the division left out: the pixel at (90, 324) is 105 71 60 for 184 124 105, and 5 checks fail (run b04).
where z is below 0: x becomes (1 - |y|) with x's sign, y becomes (1 - |x|) with y's sign | Step 5's fold. Measured, the fold left out: a normal with z below 0 is stored as its mirror image above, and the dent's shadowed wall far round the ball is 0.476 for 0.135; both checks of the lower half fail (run b01). Measured, the fold without the swap, x to 1 - |x| and y to 1 - |y|: the patch low on the ball is 0.043 for 0.284, and "The fold swaps x and y" fails (run b03).
the sign as a choice between 1 and -1, never 0 | a direction whose x or y is exactly 0 keeps the other number. Checked only by reading it: no pixel the checks read has a normal with an x or y of exactly 0.
each of the two numbers written as `e * 0.5 + 0.5`, to location 3 and to location 4 | both targets are UNORM. Measured, the pair written as it is: every number below 0 is stored as 0, the pixel at (90, 324) is 15 10 8, and 5 checks fail (run b12).

@checks No check passes that did not before: the three targets are written, and Step 17 is the first to read one.

@hint
`abs` of a `vec2` works on both components, and `n.yx` is the pair the other way round, so the fold is one line:
`n.xy = (1.0 - abs(n.yx)) * vec2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0)`. Work the encoding once by hand
with Step 5's direction, (0.6, 0, -0.8), before you trust it: (1, 0.571).

@pseudo
OctEncode(n):
    n = n / (|n.x| + |n.y| + |n.z|)
    if n.z < 0:
        n.xy = (1 - |n.yx|) * (n.x >= 0 ? 1 : -1, n.y >= 0 ? 1 : -1)
    return n.xy

main, after outFloats:
    outBytes = (n * 0.5 + 0.5, 1)            // location 2
    oct      = OctEncode(n) * 0.5 + 0.5
    outOct8  = oct                           // location 3
    outOct16 = oct                           // location 4

@mine

@seen The same picture, the night: all five targets now hold the ball, and Step 17 draws them.

## Step 17 · The second pass: four panels {think}

@job
`Shaders/screen.vert` and `Shaders/show.frag`, new, and `Copper.cpp` again: one more step of `Setup`,
`"second pass"`, an option, `--shine`, and a frame that draws the picture. `show.frag` draws four panels: in each, the
ball lit from the normal as one target holds it, decoded that target's way; where the albedo says nothing was drawn,
the night. Inputs: the five targets, `--shine`. Result: the four balls. A sampler, a set or a pipeline that cannot be
made comes back as it was.

@idea
1. **Which panel, which texel.** As App A's Step 12: the pixel modulo the targets' size is the texel; the pixel's x
   and y divided by that size say which panel, 0 to 3, in the table's order.
2. **Something here?** The normal targets cannot say "nothing": a cleared UNORM target decodes to a direction like
   any other. The albedo's alpha does: 1 where the first pass drew, 0 where the clear stayed.
3. **Four ways back.** Panel 0: x, y, z as stored. Panel 1: each times 2 less 1. Panels 2 and 3: the two numbers,
   each times 2 less 1, through `OctDecode`: z is 1 - |x| - |y|, and where that is below 0 the same fold as the
   encoding's gives x and y back. Every way ends by making the vector unit length: rounding has taken it off the
   sphere, or off the octahedron.
4. **A light that shows a turned normal.** `Shade` is given: a matt part, and a sharp glint whose exponent is
   `--shine`. A matt [[surface]] hides a degree; a glint follows the normal, and the 2-byte panel shows it as
   steps.
5. **Single-sampled targets.** These targets have one sample: `sampler2D`, and `texelFetch` with level 0. A nearest
   sampler, a set of five combined image samplers, and a pipeline as App A's second passes, over the whole target.
6. **The push block.** `bytes` and `worst` for the bars of Step 18, four of each, and `shine`: 36 bytes. In this
   step only `shine` is filled.

@plan
1. `Shaders/screen.vert`: App A's `fullscreen.vert`, under this name.
2. `Shaders/show.frag`: version 450; at set 0, bindings 0 to 4, five `sampler2D`: the albedo, then the four ways'
   targets; a `push_constant` block of four `uint`, `bytes`, four `float`, `worst`, and a `float`, `shine`; out, a
   `vec4` at location 0; the night's colour, and the README's three constants and `Shade`.
3. A function `OctDecode` that takes a `vec2` and returns a `vec3`: x and y as given, z 1 less their absolute values;
   if z is below `0.0`, the fold of x and y as in `OctEncode`; made unit length.
4. `main`: the size from `textureSize()` at level 0; the pixel; the texel; the panel, the pixel's x over the width
   plus twice its y over the height. The albedo with `texelFetch()`; if its alpha is at least `0.5`, the normal by
   the panel's own way and the colour `Shade()` of the albedo and the normal; else the night. The output with alpha
   `1.0`.
5. `Copper.hpp`: a public struct `Bars` of an array of four `uint32_t`, an array of four `float` and a `float`;
   `MakeSecondPass`; the option's variable `shine_`, `300.f` at first; the members `sampler_`, `setLayout_`, `sets_`,
   `set_`, `show_` and `bars_`.
6. `Copper.cpp`: a check at compile time that `Bars` is 36 bytes; the option `"shine"`; `Setup`: `"second pass"`
   after `"first pass"`.
7. `MakeSecondPass`: `bars_`' `shine` from the option; a nearest sampler; a set [[layout]] of five
   `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER`, bindings 0 to 4, fragment stage; an allocator of one set; the set;
   `DescriptorWriter` writes the albedo's view at 0 and the four ways' at 1 to 4, with the sampler and
   `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`; `show_`: `GraphicsPipelineBuilder` with the two shaders,
   `CullMode::None`, the target's format, the set's [[layout]], a push constant range for the fragment stage of a
   `Bars`.
8. `ExecuteIteration`, inside the rendering: the pipeline, the frame's viewport and scissor, the set, `bars_` pushed,
   `vkCmdDraw()` of 3 vertices.

@rules
== Reading back
an albedo whose alpha is below 0.5 is the night | the check at (2, 2). Measured, every pixel lit: at (2, 2), in the first panel, the normal is the 0 the float target was cleared to, which has no direction, and GLSL leaves `normalize` of a zero vector undefined; on the course's GPU the pixel came out black, 0 0 0 for 5 8 13 (an albedo of 0 alone would not make it black: the glint is not multiplied by the albedo), and "Where the ball is not, the night" fails (run b07).
panel 1: x, y, z each read back as `t * 2 - 1` | the undoing of what Step 16 did. Measured, read as they are: the glint lands on the pixel at (408, 119), 255 236 194 for 148 99 84, and its check fails (run b11).
`OctDecode`: z = 1 - |x| - |y|, and where it is below 0 the same fold as the encoding's | Step 5. Measured, the fold left out of the decoding: the wall far round the ball is 0.310 for 0.135, and both checks of the lower half that read it fail (run b02).
every way's normal made unit length before it is lit | the rounded numbers are no longer exactly on the sphere, and a point of the octahedron is shorter than 1 everywhere but at its six corners. Measured, `OctDecode` returning the point as it is: the pixel at (90, 324) is 113 76 65 for 184 124 105, darker because a short normal gives a smaller dot product, and 2 checks fail (run b05).
== The panels
the bindings in the table's order, 0 the albedo and 1 to 4 the four ways; panel `x / width + 2 * (y / height)` | each panel's checks read the ball from that panel's own target. Checked only by reading it: two bindings swapped would swap two panels, and no run here did it.
`Shade` and its three constants as the README gives them, with `shine` from the push block | every lit check expects these colours; `--shine` is 300 unless the command line says otherwise.

@checks Ten checks pass now: the night, the three of the dent's walls, the UNORM target's, and the five of the two octahedral panels. The eight that read a bar fail: Step 18 draws them.

@hint
`textureSize(albedoTarget, 0)`: a `sampler2D` has levels, and the query takes one. Integer division does the panel:
`pixel.x / size.x + 2 * (pixel.y / size.y)`. The fold in `OctDecode` is the line from `OctEncode`. `DescriptorWriter`
can be kept in a variable and written in a loop, then `Update` once. The trap: `std::array<uint32_t, 4>` and
`std::array<float, 4>` in the C++ struct lie exactly as `uint bytes[4]` and `float worst[4]` in the block, 16 bytes
each; a `glm::vec4` for one of them would too, but an array of `bool` or of `double` would not.

@pseudo
OctDecode(e):
    n = (e.x, e.y, 1 - |e.x| - |e.y|)
    if n.z < 0:
        n.xy = (1 - |n.yx|) * (n.x >= 0 ? 1 : -1, n.y >= 0 ? 1 : -1)
    return normalize(n)

show.frag: main:
    size = textureSize(albedoTarget, 0); pixel = ivec2(gl_FragCoord.xy)
    texel = pixel % size
    way = pixel.x / size.x + 2 * (pixel.y / size.y)
    colour = kNight
    albedo = texelFetch(albedoTarget, texel, 0)
    if albedo.a >= 0.5:
        way 0: n = normalize(texelFetch(floatsTarget, texel, 0).xyz)
        way 1: n = normalize(texelFetch(bytesTarget, ...).xyz * 2 - 1)
        way 2: n = OctDecode(texelFetch(oct8Target, ...).xy * 2 - 1)
        way 3: n = OctDecode(texelFetch(oct16Target, ...).xy * 2 - 1)
        colour = Shade(albedo.rgb, n)
    outColour = (colour, 1)

MakeSecondPass:
    bars_.shine = shine_
    sampler_ = SamplerBuilder: Nearest, mipmap Nearest
    setLayout_ = bindings 0 .. 4, COMBINED_IMAGE_SAMPLER, FRAGMENT
    sets_ = allocator: 1 set, 5 COMBINED_IMAGE_SAMPLER; set_ from it
    write: 0 albedo_ view; 1 + w normals_[w] view; sampler_,
           SHADER_READ_ONLY
    show_ = builder: screen.vert, show.frag, CullMode::None,
        SetColorFormat(TargetFormat()), setLayout_,
        AddPushConstantRange(FRAGMENT, 0, sizeof(Bars))

ExecuteIteration, between vkCmdBeginRendering and vkCmdEndRendering:
    show_->Bind; frame.SetViewportAndScissor(cb)
    vkCmdBindDescriptorSets(set_); vkCmdPushConstants(FRAGMENT, bars_)
    vkCmdDraw(cb, 3, 1, 0, 0)

@mine

@seen Four copper balls, each lit from its own target. Look into the brightest glint at full size: in the bottom left panel, octahedral in 8 bits, it is crossed by steps that the top left one, in floats, does not have. The bars are not drawn yet, and their eight checks fail.

## Step 18 · The measurement, and the bars {think}

@job
`Copper.cpp` again: the last step of `Setup`, `"measure"`, with an option, `--directions`; and `show.frag` again: the
two bars under each panel. `Measure` works out, on the CPU, how far each way turns a normal at worst: it takes many
directions, puts each through the way's encoding, the format's rounding and the decoding, and keeps the largest angle
between what went in and what came out. Inputs: the table of the four ways, `--directions`. Result: `bars_`' `bytes`
and `worst`, a log line for each way, and the bars in the picture. `--directions` of 0 is `InvalidArgument`.

@idea
1. **The same journey, on the CPU.** A direction n goes through exactly what a pixel's normal goes through: encoded
   as `pack.frag` does, rounded as the format stores it, decoded as `show.frag` does (the figure). The encoding and
   the decoding are written again in C++, in doubles, so that the only loss measured is the format's.
2. **The format's rounding is Lesson 49's.** A UNORM of 8 or 16 bits: `FloatToUnorm` gives the stored number for a
   float from 0 to 1, rounded to the nearest, and `UnormToFloat` what a shader reads back
   ([Lesson 49](lesson:49#step-9), Step 9). A 16-bit float: `FloatToSmallFloat` and `SmallFloatToFloat` with 5 bits
   of exponent, 10 of mantissa and a sign ([Lesson 49](lesson:49#step-10), Step 10). The step to 0..1 and back is
   the shaders', and is done here too.
3. **Directions spread evenly.** A spiral from one pole to the other, the golden angle between one direction and the
   next, covers the sphere with no pole favoured: the README gives the formula.
4. **A small angle, measured so that it survives.** The angle between two unit vectors is usually written as the
   arc cosine of their dot product. Near 0 that fails: the cosine of 0.0036 degrees is 1 less 2 parts in a thousand
   million, and a `float` holds 1 to 6 parts in a hundred million. The cross product's length is the angle's sine,
   which is as large as the angle itself: `atan2` of the cross product's length and the dot product, in doubles, is
   right at every angle.
5. **The bytes.** `FindFormat` of each way's format, and its `blockBytes`, as in App A.
6. **Two bars.** In each panel, a bar of the bytes, 16 pixels a byte, and under it a bar of the worst angle, 200
   pixels a degree: the picture shows the price and what it buys, side by side for the four ways.

@figure measure

@plan
1. `Copper.cpp`, in the unnamed namespace, in doubles: `OctEncode` and `OctDecode`, as the two shaders have them, on
   `glm::dvec3` and `glm::dvec2`.
2. `ThroughUnorm`, of a number from -1 to 1 and a number of bits: take it to 0..1, `Formats::FloatToUnorm()` of it as
   a `float` with those bits, `Formats::UnormToFloat()` of the result, and take that back to -1..1.
3. `ThroughHalf`, of a number: `Formats::FloatToSmallFloat()` of it as a `float` with 5 exponent bits, 10 mantissa
   bits and a sign, then `Formats::SmallFloatToFloat()` of the result with the same three.
4. `Stored`, of a direction and a `Way`: for an octahedral way, encode, each of the two numbers through
   `ThroughUnorm` with the way's bits, decode. For 0 bits, each component through `ThroughHalf`, then unit length.
   Otherwise each component through `ThroughUnorm`, then unit length.
5. `AngleBetween`, of two unit vectors, in degrees: `std::atan2()` of the length of their cross product and their
   dot product.
6. `Copper.hpp`: `Measure`; the option's variable `directions_`, 100000 at first. The option `"directions"`;
   `Setup`: `"measure"` last.
7. `Measure`: refuse 0 directions. For each direction of the README's spiral and each way, keep the larger of the
   way's worst so far and `AngleBetween()` of the direction and `Stored()` of it. Then for each way: `bars_`'
   `bytes` from `Formats::FindFormat()`'s `blockBytes`, its `worst` as a `float`, and the README's log line, the
   angle with four decimals.
8. `show.frag`: the two bar colours and the track's colour as constants; after the ball is lit, where the texel's x
   is 8 to 247: at y 228 to 235 the bytes bar, its colour where the distance along is below 16 times the way's
   `bytes`; at y 240 to 247 the angle bar, its colour where the distance along is below 200 times the way's `worst`;
   the track elsewhere in both.

@rules
== The measurement
the CPU's `OctEncode` and `OctDecode` are the shaders', fold and all | the bar must say what the picture's targets lose. Measured, the fold left out of the CPU's encoding: every direction of the lower half comes back as its mirror image, the two octahedral ways' worst angles are 179.4488 and 179.4869 degrees, and "Octahedral in 8 bits: the bar stops at 0.93 degrees" fails, the bar across the whole track (run b08).
`ThroughUnorm`: taken to 0..1, `FloatToUnorm` and `UnormToFloat` with the way's bits, taken back | Lesson 49, Step 9: a UNORM holds 0 to 1, and stores the nearest of its 2^bits values, which lie 2^bits - 1 equal steps apart. Measured, the 8-bit x, y, z rounded to 16 bits: a worst angle of 0.0015 degrees for 0.3777, and "x, y, z in 8 bits: the worst angle is 0.38 degrees" fails (run b13). Measured, the fraction cut off where the format rounds: 0.7585 and 1.8540 degrees, twice the true ones, and both checks of where a bar stops fail (run b14). Measured, the number given to `FloatToUnorm` as it is, from -1 to 1: every negative number is held at 0, the worst angles are 89.8871 and 179.2313 degrees, and both checks of where a bar stops fail (run b15).
`ThroughHalf`: 5 bits of exponent, 10 of mantissa, a sign | Lesson 49, Step 10: the three numbers that make a small float a 16-bit one. Measured, converted as if it had no sign: every negative component comes back 0, the worst angle is 89.9999 degrees, and "16-bit floats: the bar stops at 0.02 degrees" fails (run b16).
the angle from `atan2` of the cross product's length and the dot product, in doubles | measured, the angle from `acos` of the dot product in floats: the 16-bit octahedral way's worst angle comes out 0.0000 for 0.0036, its bar's one pixel is gone, and "Octahedral in 16 bits: an angle too small for acos" fails; the 16-bit floats' comes out 0.0198 for 0.0215 (run b09).
== The bars
`bytes` is the format's `blockBytes` | the three checks of the bytes bars. Measured, components counted in place of bytes: 4, 4, 2, 2 for 8, 4, 2, 4, and the checks of the first and fourth targets' bars fail (run b17).
the bars where the README puts them: 16 pixels a byte, 200 pixels a degree, from x = 8, on the texel's rows 228 to 235 and 240 to 247 | the eight checks of the bars read single pixels of them.

@checks The eight checks of the bars pass, and with them all eighteen.

@hint
`glm::dvec3` and `glm::dvec2` are GLM's vectors of doubles; `glm::cross`, `glm::dot`, `glm::length`, `glm::normalize`
and `glm::degrees` work on them. `FloatToUnorm` and `FloatToSmallFloat` take a `float`: convert at the call, and keep
everything else in doubles. `std::format("{:.4f}", angle)` writes four decimals. In the shader, `bars.bytes[way]` and
`bars.worst[way]` index the push block's arrays with the panel's number. The trap: the spiral's z runs from just
below 1 to just above -1, and `1 - z * z` is never negative for these directions; with other formulas, guard the
square root.

@pseudo
ThroughUnorm(value, bits):
    stored = FloatToUnorm(float(value * 0.5 + 0.5), bits)
    return UnormToFloat(stored, bits) * 2 - 1
ThroughHalf(value):
    stored = FloatToSmallFloat(float(value), 5, 10, signed)
    return SmallFloatToFloat(stored, 5, 10, signed)
Stored(n, way):
    octahedral: e = OctEncode(n)
        return OctDecode(ThroughUnorm(e.x, bits), ThroughUnorm(e.y, bits))
    bits == 0:  return normalize(ThroughHalf of n.x, n.y, n.z)
    else:       return normalize(ThroughUnorm(.., bits) of n.x, n.y, n.z)
AngleBetween(a, b) = degrees(atan2(length(cross(a, b)), dot(a, b)))

Measure:
    if directions_ < 1: return Failed(InvalidArgument, ...)
    golden = pi * (3 - sqrt(5)); worst = {0, 0, 0, 0}
    for i in 0 .. directions_ - 1:
        z = 1 - (2 i + 1) / directions_; r = sqrt(1 - z * z)
        n = (r cos(golden i), r sin(golden i), z)
        for w in 0 .. 3:
            worst[w] = max(worst[w], AngleBetween(n, Stored(n, kWays[w])))
    for w in 0 .. 3:
        bars_.bytes[w] = FindFormat(kWays[w].format)->blockBytes
        bars_.worst[w] = worst[w]
        log "<name>: <bytes> bytes, worst <angle, 4 decimals> degrees
             of <directions_> directions"

show.frag, after the ball is lit:
    if texel.x in 8 .. 247:
        along = texel.x - 8
        if texel.y in 228 .. 235:
            colour = along < 16 * bars.bytes[way] ? kBytes : kTrack
        if texel.y in 240 .. 247:
            colour = along < 200 * bars.worst[way] ? kWorst : kTrack

@mine

@seen Each panel now carries its two bars: the upper one is the bytes of the normal's target, the lower one the worst angle that packing costs. Compare the two panels on the right, 4 bytes each: x, y, z in 8 bits above has an angle bar of 76 pixels, octahedral in 16 bits below a bar of one pixel (0.3777 degrees against 0.0036). All 18 checks pass.

# Run it

## Step 19 · Run it {quick}

```
REM Linux: ./RunApps.sh 97
RunApps.bat 97
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and
the course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or
on a hardware GPU, and no window was opened: this machine has no display. The nearest it comes: both finished apps ran
on the window path with `--headless_surface`, a surface, a swapchain and its images as the targets, presented each
frame, and passed every check of their [[specs]], with nothing from the validation layer (1.4.357; each run's
"Instance created" line says "validation on"):

@terminal renders/window.out 1-12

Three things here are the course's GPU's own, and another GPU may differ. App A's edge checks read pixels whose four
samples straddle an edge. Vulkan fixes where the samples sit inside a pixel only on a GPU that reports
`standardSampleLocations` (the course's does); on any other they sit where that GPU puts them, and those two checks
allow 8 levels. App A needs `R32_UINT` at 4 samples, which the course's GPU offers though its limit for integer formats
is 1: a GPU that offers only 1 ends `Setup` with the error Step 10 writes. One case Step 10 does not cover:
`ChooseSampleCount` asks for the counts each format can be drawn with, and App A's targets are also read by a shader.
An image's counts are those that every one of its uses allows (Lesson 45, Step 4), so a GPU that draws `R32_UINT` at
4 samples but samples integer formats at 1 only (its `sampledImageIntegerSampleCounts`; the course's GPU offers 1 and
4) cannot have these targets at 4 samples, and `Setup` does not end with Step 10's words there. No such GPU was run
here. And App B's angle bars are the CPU's, the same everywhere, but its panels are the GPU's rounding (Step 5). The
last lines of `renders/window.out` are what the course's GPU reports of these limits.

Then play. App A: `--seed 5` turns the gems another way; look at the lower right panel, the [[ids]], for the fans of
the tables. App B: `--shine` is the glint's sharpness: try 2000 and 20, and compare the four glints at full size;
`--dimples 12` makes larger dents. `--directions 100` finds smaller worst angles than 100000 directions do, 0.7115
degrees for the third way where 100000 find 0.9269 (the lines under `97b --directions 100` in `renders/window.out`): the worst direction
is rare, and a short search misses it.

@box At work
A G-buffer is sized by its widest reader: every byte it holds is written for each sample a triangle covers and read
again for each sample lit. Engines pack it hard for that reason: the normal octahedral in two numbers, roughness and
metalness in the bytes that frees, depth instead of a position. A visibility buffer goes the other way, 4 bytes and a
lookup, and pays when triangles are small: Step 4's grid put 34 triangles in a block of 64 pixels. Which is cheaper is
a measurement on the scenes the product draws, with the GPU's own counters, not a fashion.
@end

# Where this shows up next

- [Lesson 98](lesson:98) is multi-pass orchestration.
