lesson: 132
title: Where the seams show
emoji: 🧵
kind: Shader
time: about five hours: ten minutes of warm-up, fifty of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 131, about ten minutes. A colleague's filter lets the neighbours nearer the camera count for more
than the pixel itself. Before you open a hint, say what sign `depthJ - depthK` has for a neighbour nearer the camera.

@fixit 131a

# Before you start

@outcome
Two apps of yours on your framework, each about a seam where a ray meets the [[surface]] it left, and `RunApps` checks
both. App A is two copies of one low-poly moon, 224 flat triangles shaded with smooth normals so that they look round,
lit by a low sun, each with a pebble hanging just off it. Its fragments ask ray queries for their shadows, traced
against the **flat triangles**, while the shading pretends the moon is round: along the terminator the two disagree.
The left moon starts its shadow rays from Lesson 129's offset origin alone, and its terminator comes out in steps; the
right moon starts them from **Hanika's shift**, the point moved towards the round [[surface]] the vertex normals
describe, and its terminator is smooth, with its triangles' edges drawn over it by a depth bias. App B is a wet salt
flat at sundown, far from its world's origin, with five cairns on it, made by a ray tracing pipeline with two ray
types: its [[reflection]] and shadow rays leave the flat at **grazing angles**, where a fixed tmin lets them meet the flat
again in seams across it. Measured first, with a program in plain Vulkan, on 224 and on 3,968 triangles: three ways of
starting the shadow ray, and flat shading, and what each gets wrong.

**Time:** about five hours: ten minutes of warm-up, fifty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Round shading on flat triangles {background}

A low-poly sphere is made of flat triangles, but it is shaded as if it were round: each vertex carries the normal of
the round sphere at that point, and across a triangle the three are blended, by the point's weights in the triangle,
its barycentrics, into a **smooth normal** that turns gently from one edge to the next instead of jumping at it.
Shading with the smooth normal makes 224 flat triangles look round. The same weights blend the three corners' positions
into the point itself, which lies on the flat triangle.

The measurement program of Steps 3 and 4 (`renders/measure132.cpp`, plain Vulkan) does this in a compute shader that
asks ray queries, `renders/shaders/seams.comp`: for each hit, the primitive index from the query, times three, into
the mesh's index buffer, the three vertices' positions and normals from its own buffers, and the barycentrics,
`rayQueryGetIntersectionBarycentricsEXT`, to blend them. App A draws its moons by rasterising them instead: there the
rasteriser has already blended the position and the normal for each fragment, and the fragment shader reads its
triangle by `gl_PrimitiveID` (Step 12).

The shadow ray cannot pretend. It is traced against the flat triangles, and near the terminator, where the light
grazes the sphere, a triangle can face just away from the light while the smooth normal at a point on it faces just
towards it. The pixel should be dimly lit; the shadow ray from it runs inside the mesh and meets the next triangle.

@figure terminator

## Step 2 · Hanika's shift {background}

Johannes Hanika, "Hacking the Shadow Terminator" (Ray Tracing Gems II, 2021, chapter 4), [[moves]] the shadow ray's origin
off the flat triangle towards the round [[surface]] the vertex normals describe. For each of the triangle's three vertices,
the point is lifted onto that vertex's tangent plane, the plane through the vertex at right angles to its normal, if it
lies below it; the three lifted points are blended by the barycentrics; and the result is offset as in Lesson 129.

@figure shift

The tangent planes lie just outside the round [[surface]], so the shifted point lands a little outside it, about as far
as the facet sagged inside. Measured with the shift's rule written in C++, on the CPU, at each triangle's centre of the
224-triangle sphere (`renders/measure132.cpp`, Step 3's program):

@terminal renders/make.out 4-7

A centre 0.9675 from the sphere's centre, 0.0325 inside it, [[moved]] to 1.0292, 0.0292 outside. The lift follows the sag,
so it is large on a coarse mesh and small on a fine one: on 64 segments by 32 rings, 3,968 triangles, the same
program's centres sit 0.9979 to 0.9989 from the centre and are shifted to 1.0011 to 1.0021 (`renders/make.out`, lines 27 to 29, shown in Step 4).

The measurement shader has one switch, `MODE`, which picks how the shadow ray starts
(`renders/shaders/seams.comp`). `MODE 2` is Hanika's shift. The other ways measured: `MODE 0`, Lesson 129's offset
origin alone; `MODE 1`, shading with the flat normal, so the terminator follows the triangles; `MODE 3`, a fixed
big offset of 0.05 along the smooth normal.

## Step 3 · Measured: three origins and flat shading, on 224 triangles {background}

The big sphere, 16 segments by 8 rings, 224 triangles; the small sphere, radius 0.22, 32 by 16, 960 triangles, 0.03
from it along the light and 0.0086 at the nearest; 128 by 128. To know which shadows are false, each frame is compared
with the same mesh shaded with the smooth normal but with its shadow asked of the exact small sphere, with no ray
against the triangles (`MODE 8`): a pixel in shadow here and lit there is a false shadow; a pixel dark there and lit
here is shadow lost (`renders/measure132.cpp`, run by `renders/make.sh`; everything it printed is in
`renders/make.out`):

@terminal renders/make.out 1-3

The cases are numbered as they ran: 0 is the reference, `MODE 8`; 1 and 5 are Hanika's shift, `MODE 2`; 2 and 6 the
offset origin alone, `MODE 0`; 3 flat shading, `MODE 1`; 4 and 7 the big offset, `MODE 3`.

@terminal renders/make.out 8-25

The pictures below are the 128 by 128 frames drawn twice as large, 256 by 256: pixel (62, 86) is at (124, 172) in them.

@image 132-reference.png,132-offset.png Left: the reference, the shadow asked of the exact small sphere. Right: from the offset origin alone.

From the offset origin alone, 49 pixels the reference lights came out in shadow: the step at the bottom of the
terminator, and (62, 86), dimly lit in the reference, (26, 25, 23), came out (9, 8, 8), the ambient alone. Hanika's
shift left 1, but lost 24 pixels of the real shadow, a thin ring around its edge. The big offset did the same, 1 and 25.
Flat shading's numbers are its facets: the reference is shaded with the smooth normal, and flat shading changes which
pixels face the light at all. In App A, the check "The contact shadow keeps its rim" tells the big offset from the shift: with the big offset the
rim comes out lit (Step 7, run a05).

@image 132-right.png,132-flat.png Left: Hanika's shift. Right: flat shading.

## Step 4 · Measured: the same, on 3,968 triangles {background}

@terminal renders/make.out 26-43

@image 132-big.png On 3,968 triangles, the big offset: the small sphere's shadow smaller.

On 64 segments by 32 rings, the triangles sag less. The offset origin alone still left 28 false shadow pixels. Hanika's
shift left none and lost 4: its lift shrank with the sag: its shifted centres lie 0.0011 to 0.0021 outside the sphere here, against 0.0172 to
0.0303 on 224 triangles. The big offset lost 22, nearly as many as the 25 on the coarse
mesh: 0.05 is 0.05 however fine the mesh. The validation layer, 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan
1.4.318), reported no error in any case; the program's messenger hears validation errors only.

## Step 5 · Rays that leave at a grazing angle {background}

The terminator is one seam where a ray meets the [[surface]] it left. There is a plainer one. A shadow ray or a
[[reflection]] ray starts at a point worked out on a [[surface]], and that point is rounded: it lies off the [[surface]] by
a little, call it h, above it or below it. A fixed tmin, such as 0.001, tells the ray to ignore anything nearer than
that, so that it does not meet the [[surface]] it starts on. Whether that is enough depends on the angle the ray leaves
at. A ray that starts h below a flat [[surface]] and leaves it at an angle a crosses back over it at a distance of
h / sin(a): steeply, that is about h, far inside tmin, and the crossing is ignored; at a grazing angle sin(a)
is small, the crossing lies past tmin, and the ray meets the very [[surface]] it left.

@figure grazing

h grows with the size of the coordinates, because floats are further apart the larger they are
([Lesson 129](lesson:129#step-1), Step 1). App B's salt flat lies at a height of 3,000. 3,000 is between 2^11 and
2^12, and a float keeps 23 bits after its leading one, so at that height a float's steps are 2^(11 - 23) = 2^-12 =
0.000244 apart, and a point rounded there lies off the flat by up to half of that. A tmin of 0.001 clears 0.000122 only
when sin(a) is above 0.122: steeper than 7 degrees. The camera stands 1.6 above the flat, so the flat is seen at
angles of less than 7 degrees beyond about 13 away, and its [[reflection]] rays leave it at the same angles; the sun is 10
degrees above the tilted flat.

Measured with App B itself (Step 6), its `--ray_start` option choosing where those rays start: `offset` is Lesson
129's `OffsetRayOrigin` with tmin 0, `tmin` is the hit point with tmin 0.001. The two pictures compared pixel by pixel,
in bands of rows from the top; the flat starts at row 98, just under the horizon (`renders/grazing.sh`,
`renders/grazing.out`, the reference framework, layer 1.4.357):

@terminal renders/grazing.out

@image 132-reference-b.png,132-b01-tmin-start.png App B, the flat at a height of 3,000. Left: every ray that leaves a [[surface]] from `OffsetRayOrigin`, tmin 0. Right: from the hit point, tmin 0.001 (run b01 of Step 7): dark seams across the flat.

With the fixed tmin, 22,233 pixels changed, all but 7 of them below the horizon, on the flat and the cairns, and most densely just under the horizon, in
rows 98 to 109, where the [[reflection]] rays graze it: 3,726 of those 6,144 pixels. The seams are dark because a
[[reflection]] ray that meets the flat again brings back the flat's own dull colour instead of the bright sky. The same app
with the flat at a height of 0 changed 170 pixels, 160 of them in those first rows: near the origin the steps are so
small that only the most grazing rays fail. And with the flat at 3,000 but level, only 16 pixels changed in rows 98 to
109. (A level flat's horizon is higher, at row 85, `renders/geometry.out`: in that run its most grazing rows, 86 to
97, fall in the first band, rows 0 to 97, which changed 10 pixels.) The reason: a level flat at 3,000 lies at a height
that is itself a float, and a hit point's height rounds onto it (worked out, not measured). Nearer the camera that run changed 1,245 pixels in rows 130 to 255; what they are was not taken
apart here (the two ways of starting differ in more than the seams: the offset lifts every start by about 0.06 at this
height). A real flat is never quite level: App B's is tilted by 2 degrees, and its points round off it. The offset
origin cleared it at every angle: it [[moves]] each coordinate by 256 times the normal's part along it, in that
coordinate's own float's steps. On the tilted flat that is 255 steps up and 8 in z, at 3,000 a lift of about 0.06, far more than
rounding can put the point below the flat (`renders/geometry.py`, `renders/geometry.out`).

## Step 6 · Two apps: two moons, and a salt flat {background}

Steps 1 to 5 measured the two seams. Now two apps of yours meet them, on your framework.

**App A, two moons at dusk.** Two moons of Step 3's size and tessellation, made by `Common::MakeSphere(1, 16, 8)`, 224 triangles,
side by side, lit by a low sun from the right, each with a pebble, `Common::MakeSphere(0.22, 32, 16)`, hanging off its
lit side: 0.03 off it along the sun's direction, and 0.010 from its triangles at the nearest. The moons are **rasterised**, as a renderer that only adds ray-traced shadows draws them,
seen through an orthographic camera so that both are seen from the same direction. Every fragment that faces the sun
asks a ray query whether anything is in its way, as [Lesson 125](lesson:125)'s fragment shaders did. The left moon
starts its shadow rays from the offset origin alone, and shows the steps of Step 3; the right moon starts them from
Hanika's shift, and its terminator is smooth. Over the right moon its triangles' edges are drawn as lines, so you can
see it is made of the same flat triangles: those lines lie in their triangles' own planes, and win the depth test only
by a **depth bias** ([Lesson 25](lesson:25)). Every shadow ray starts from `OffsetRayOrigin` with tmin 0
([Lesson 129](lesson:129)).

**App B, a salt flat at sundown.** The flat of Step 5, at a height of 3,000, tilted 2 degrees away from the camera,
with five cairns of two stones standing on it. A ray tracing pipeline: camera rays colour what they hit; the flat
sends a [[reflection]] ray, and mirrors the sky as much as **Fresnel** says ([Lesson 38](lesson:38)): a little near the
camera, nearly all of it far away, where the [[reflection]] rays graze it. The flat and the stones send shadow rays to the
sun. So there are **two ray types**, a colour ray and a shadow ray, and every geometry needs a hit record for each:
the flat, one geometry, a block of two records; a cairn, two geometries, its stone and its painted cap, a block of four,
which all five cairns share ([Lesson 124](lesson:124)). Each colour ray's record carries the material after its handle.
Every ray that leaves a [[surface]] starts from `OffsetRayOrigin` with tmin 0; `--ray_start tmin` shows Step 5's seams.

@figure records

@image 132-reference-a.png,132-reference-b.png The two finished apps, as `RunApps` captures them, each 512 by 256: App A and App B.

## Step 7 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every
line `RunApps` printed is in `renders/appvariants.out`, but the "Why this matters" and "Hint" paragraphs under a failed
check; the validation layer is 1.4.357). A run named a.. changes App A,
b.. App B; the last column counts the pixels that differ from the finished app's picture:

| Run | Lesson | The change | Where `RunApps` stops | What it shows | Pixels changed |
|---|---|---|---|---|---|
| a01 | 132 | the left moon's shadow rays from Hanika's shift too | stage 5, 7 of 8 | the left moon's steps gone: (105, 86) lit, (22, 21, 20) | 846 |
| a02 | 132 | the right moon's from the offset origin alone: no shift | stage 5, 7 of 8 | the right moon steps as the left does: (343, 86) in shadow | 669 |
| a03 | 132 | the shift with `max` for `min` | stage 5, 7 of 8 | the same 669 pixels as a02 | 669 |
| a04 | 132 | the corners' weights wA and wB swapped in the blend | stage 5, 7 of 8 | the contact shadow's rim lit at (407, 132) | 135 |
| a05 | 132 | the right moon's rays from a fixed 0.05 along the smooth normal | stage 5, 7 of 8 | the rim lit at (407, 132), (142, 134, 125) | 60 |
| a06 | 132 | the shadow ray asked, its answer not used | stage 5, 5 of 8 | no shadow anywhere: three checks fail | 3,317 |
| a07 | 132 | no shadow ray at all | stage 3 | "It lets the shadow ray's traversal run" | |
| a08 | 132 | the shift written as p plus the weighted lifts | passes, 8 of 8 | nothing | 0 |
| a09 | 129 | the shadow ray from the point itself, tmin 0 | stage 5, 7 of 8 | acne over the left moon: region mean 0.1314 | 8,208 |
| a10 | 129 | the offset along the flat normal turned inwards | stage 5, 7 of 8 | the left moon dark: region mean 0.0327 | 13,906 |
| a11 | 129 | the offset along the smooth normal | passes, 8 of 8 | nothing | 0 |
| a12 | 129 | the flat normal not turned to the smooth one's side | passes, 8 of 8 | nothing | 0 |
| a13 | 25 | the seams without depth bias | stage 5, 7 of 8 | the seams in dashes: region mean 0.0406 | 1,916 |
| a14 | 25 | the bias's constant factor only, (-1, 0) | stage 5, 7 of 8 | the same 1,916 pixels as a13 | 1,916 |
| a15 | 25 | the bias's slope factor only, (0, -1) | passes, 8 of 8 | nothing | 0 |
| a16 | 25 | the bias away from the eye, (1, 1) | stage 5, 7 of 8 | the seams almost all gone: region mean 0.0331 | 3,772 |
| a17 | 25 | no bias, the seams' test `LESS_OR_EQUAL` | stage 5, 7 of 8 | the same 1,916 pixels as a13 | 1,916 |
| a18 | 25 | the seams writing depth | passes, 8 of 8 | nothing | 0 |
| a19 | 23 | `fillModeNonSolid` not asked for | stage 4 | `Setup` fails: "polygon mode LINE needs the fillModeNonSolid feature" | |
| a20 | 132 | `geometryShader` not asked for | stage 4 | `VUID-VkShaderModuleCreateInfo-pCode-08740`, "SPIR-V Capability Geometry was declared"; the frame still drawn, the run failed at its end on the error count | 0 |
| a21 | 132 | the mesh buffers without storage buffer usage | stage 4 | `VUID-VkWriteDescriptorSet-descriptorType-00331`, twice; the frame still drawn, the run failed at its end on the error count | 0 |
| a22 | 132 | a vertex read as 6 floats, not 8 | stage 5, 7 of 8 | dark patches on the right moon: region mean 0.2067 | 3,837 |
| a23 | 132 | the corners read without the moon's place | stage 5, 7 of 8 | a dark wedge on the right moon: region mean 0.3131 | 7,591 |
| a24 | 132 | both [[instances]] left at the origin | stage 5, 5 of 8 | the pebbles cast no shadow: three checks fail | 5,067 |
| a25 | 132 | the pebble's indices not counted on from the moon's | stage 5, 7 of 8 | light under the pebble: region mean 0.6002 | 346 |
| a26 | 132 | shaded with the flat normal | stage 5, 7 of 8 | facets everywhere; (343, 86) in shadow | 26,656 |
| a27 | 129 | no `OffsetRayOrigin` written: from the point, tmin 0 | stage 5, 7 of 8 | the same acne as a09 | 8,208 |
| b01 | 132 | every ray that leaves from the hit point, tmin 0.001 | stage 5, 6 of 10 | seams across the flat: far spread 0.1381 | 22,233 |
| b02 | 132 | from the hit point, tmin 0 | stage 3 | "Those rays start by float steps" | |
| b03 | 129 | the offset along the normal turned inwards | stage 5, 6 of 10 | the flat dark: region mean 0.1503 | 76,005 |
| b04 | 132 | the shadow rays from the hit point, tmin 0.001 | stage 5, 9 of 10 | bands of shadow: spread 0.0374 | 13,841 |
| b05 | 132 | the offset origin, and tmin 0.001 as well | passes, 10 of 10 | nothing | 0 |
| b06 | 132 | the flat's normal (0, 1, 0), not turned | stage 5, 9 of 10 | the sun's glow [[moved]]: (60, 200) is (98, 81, 78) | 75,434 |
| b07 | 38 | a mirror share of 0.04 everywhere | stage 5, 6 of 10 | the far flat dull: region mean 0.2707 | 75,839 |
| b08 | 38 | a mirror share of 1 everywhere | stage 5, 6 of 10 | the near flat a mirror: region mean 0.3934 | 75,839 |
| b09 | 38 | Schlick with a power of 1 | stage 5, 6 of 10 | the near flat bright: region mean 0.3033 | 75,839 |
| b10 | 38 | the two colours mixed the other way | stage 5, 6 of 10 | near bright 0.3628, far dull 0.3079 | 75,599 |
| b11 | 38 | the cosine with the ray's own direction | stage 5, 6 of 10 | as b08: a share of 1 everywhere | 75,839 |
| b12 | 124 | every trace with sbtRecordStride 1 | stage 5, 8 of 10 | every cap black, (0, 0, 0) | 2,784 |
| b13 | 124 | the shadow rays with sbtRecordOffset 0 | stage 5, 9 of 10 | the shadow too light: (66, 57, 60) | 9,494 |
| b14 | 124 | every instance's record offset 0 | stage 5, 7 of 10 | the stone shaded as the flat, the cap as the stone | 10,851 |
| b15 | 124 | the materials in records 0, 1 and 2 | stage 5, 7 of 10 | the stone painted, the caps black | 10,851 |
| b16 | 124 | every cairn a block of its own | stage 5, 9 of 10 | the farther caps black | 3,392 |
| b17 | 124 | the shadow rays with miss index 0, the sky's | passes, 10 of 10 | the sunlight tinted by the sky's colour | 62,180 |
| b18 | 129 | no `OffsetRayOrigin` written: from the hit point, tmin 0.001 | stage 3 | "Those rays start by float steps" | |
| b19 | 132 | the flat sends no rays: no shadow, no mirror | stage 3 | both of its checks: no `OpTraceRayKHR`, no `OpBitcast` | |

Where a row says "the same" as another run, the two captures were compared pixel by pixel: they are identical, every
pixel (`renders/samepixels.sh`, the same layer and framework):

@terminal renders/samepixels.out 9-12

In App A, the right moon from the offset origin alone, as the left one is (run a02); and the seams without depth bias
(run a13):

@image 132-a02-right-moon-unshifted.png,132-a13-no-depth-bias.png Left: App A with no shift on the right moon (run a02): both terminators step. Right: the seams without depth bias (run a13): only scraps of them win the depth test.

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught: Lesson 25 by the seams' check, Lesson 23 at stage 4, Lesson 129 by App A's acne check and App B's stage 3 and its lit
flat, Lesson 124 by four checks of App B's cairns and its shadow, Lesson 38 by its two Fresnel checks and more.

Seven mistakes pass, each for a reason measured and said where the code is written: the shift written another way
(a08: the same point, Step 13); the offset along the smooth normal, and the flat normal not turned (a11, a12: no pixel
changed, Step 12); the bias's slope factor alone, and the seams writing depth (a15, a18: no pixel changed, Step 14);
the offset origin with tmin 0.001 as well (b05: no pixel changed, Step 18); and the shadow rays' miss index 0
(b17: 62,180 pixels a little tinted, Step 18).
# Part 2 · Where the code goes

## Step 8 · Two apps, six files and nine {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/132a/Source/` (new) | `main.cpp`, `Moons.hpp`, `Moons.cpp`, `Shaders/scene.vert`, `Shaders/scene.frag`, `Shaders/seam.frag` | 9 to 14 |
| `Apps/132b/Source/` (new) | `main.cpp`, `Saltflat.hpp`, `Saltflat.cpp`, `Shaders/camera.rgen`, `Shaders/sky.rmiss`, `Shaders/sun.rmiss`, `Shaders/floor.rchit`, `Shaders/stone.rchit`, `Shaders/shadow.rchit` | 15 to 19 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). Both READMEs give their shaders' declarations and constants: the bindings, push
constants and payloads are the contract between the shaders and the app, and the constants are the numbers the checks
read the pictures by.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Each app also uses two older lessons, where it needs them:

- App A uses [Lesson 25](lesson:25) (its seams drawn in their triangles' own planes, with a depth bias towards the eye
  whose slope factor does the work) and [Lesson 129](lesson:129) (every shadow ray from `OffsetRayOrigin`, [[moved]] off
  its triangle by float steps, with tmin 0).
- App B uses [Lesson 124](lesson:124) (two ray types, the hit records planned by `PlanHitRecords`, five cairns sharing
  one block, `HitGroupsFor` for the table, and `RecordFor` to find where each material goes) and
  [Lesson 38](lesson:38) (Schlick's Fresnel, how much of the flat is mirror).

`RunApps 132` runs both apps, App A and then App B, each through the five stages; `RunApps 132a` runs only App A. Run
`RunApps.bat 132a` (Linux: `./RunApps.sh 132a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, and a device that can trace and draw lines {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Moons.hpp` and `Moons.cpp`. The class
`Apps::Moons` makes a device that can build acceleration structures, ask ray queries from a fragment shader and draw
polygons as lines, and each frame clears the whole target to the dusk's colour and leaves it in the layout the
framework expects. Its result: a captured frame of one colour. A GPU without one of the extensions or features is not
chosen, and a device that cannot be made comes back from `Setup` as an error, which the framework logs before it ends
the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **Graphics, and ray queries.** The moons are drawn by a graphics pipeline, so the device needs a queue that draws:
   `GraphicsOperations()`. The shadows are ray queries from the fragment shader, as Lesson 125's App A asked them
   ([Lesson 125](lesson:125#step-8), Step 8): `VK_KHR_acceleration_structure`, `VK_KHR_ray_query`, and
   `VK_KHR_deferred_host_operations`, which the first requires; the features `accelerationStructure`, `rayQuery`, and
   Vulkan 1.2's `bufferDeviceAddress`, since every input of a build is named by an address.
3. **Two features of Vulkan 1.0.** The fragment shader will find its triangle by `gl_PrimitiveID` (Step 12), and a
   fragment shader that reads it declares SPIR-V's `Geometry` capability, which needs the `geometryShader` feature even
   with no geometry shader in sight. The seams are polygons drawn as lines (Step 14), which needs `fillModeNonSolid`
   ([Lesson 23](lesson:23#step-6), Step 6). Both are asked for now, with the rest of the device.
4. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage` fills it with
   the dusk, (0.07, 0.08, 0.13); it goes on to its `FinalLayout()`. One command buffer, begun, recorded, ended and given
   to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Moons.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Moons`.
2. `Moons.hpp`: the class `Moons`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides `Setup` and `ExecuteIteration`.
3. `Moons.cpp`: the constructor passes the name `"Moons"` and a one-line brief to `App`.
4. In an unnamed namespace, a constant `kDusk`, a `VkClearColorValue` of `0.07f`, `0.08f`, `0.13f` and `1.f`.
5. `Setup`: return `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`; `GraphicsOperations()`;
   `RequireExtension()` of `VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME`,
   `VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME` and `VK_KHR_RAY_QUERY_EXTENSION_NAME`; `Require()` of
   `accelerationStructure`, `rayQuery`, `bufferDeviceAddress` of `VkPhysicalDeviceVulkan12Features`, and `geometryShader`
   and `fillModeNonSolid` of `VkPhysicalDeviceFeatures`; return `CreateDevice()` given that set, moved in.
6. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
7. Move the target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with
   `TransitionImage()`, colour aspect; clear it with `vkCmdClearColorImage()` to `kDusk`, over its one level and one
   layer.
8. Move it on to the target's `FinalLayout()`; end the command buffer; return what the frame's `Submit()` returns.

@rules
the class `Apps::Moons`, derived from `FRG::Framework::App`, in `Source/Moons.hpp` and `Source/Moons.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
`geometryShader` asked for | `scene.frag` reads `gl_PrimitiveID`, which declares the capability Geometry. Measured without it (`renders/appvariants.out`, run a20, layer 1.4.357): the layer reports `vkCreateShaderModule()`, "SPIR-V Capability Geometry was declared, but one of the following requirements is required (VkPhysicalDeviceFeatures::geometryShader)" (`VUID-VkShaderModuleCreateInfo-pCode-08740`); the module of `scene.frag`, the only shader that reads `gl_PrimitiveID`. The framework's messenger lets the call go on, so the module is made and the frame drawn, the same picture as the finished app's; the run then fails at its end, "The validation layer reported 1 error(s)", exit code 1, and stage 4 fails.
`fillModeNonSolid` asked for | `VUID-VkPipelineRasterizationStateCreateInfo-polygonMode-01507`: polygon mode `LINE` needs it. Measured without it: your builder refuses the seam pipeline, "polygon mode LINE needs the fillModeNonSolid feature", and `Setup` fails at step 6 of 6, "pipelines" (run a19).
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()`, and one `Submit` a frame | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework starts every frame with the target in `UNDEFINED` and reads it from `FinalLayout()` after the frame.

@checks Stage 3 first looks for `Source/Shaders/scene.frag`, which Step 11 writes: no check is read until then.

@hint
Lesson 125's App A made the same device but for the two features of Vulkan 1.0; the sample in `Framework/App.hpp`'s
comment is the shape of the class. `Require` takes a pointer to a member, `&VkPhysicalDeviceFeatures::geometryShader`,
and every setter of the set returns the set, so the calls chain. The trap: a `DeviceFeatureSet` cannot be copied, so
make it, call its setters, then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Moons>(argc, argv)

Moons(): App("Moons", "Two low-poly moons at dusk: ...")

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.GraphicsOperations()
                  .RequireExtension(acceleration structure)
                  .RequireExtension(deferred host operations)
                  .RequireExtension(ray query)
                  .Require(accelerationStructure)
                  .Require(rayQuery)
                  .Require(bufferDeviceAddress, of Vulkan 1.2)
                  .Require(geometryShader)    -- gl_PrimitiveID
                  .Require(fillModeNonSolid)  -- lines
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST, kDusk, the whole image)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 stops: `Shaders/scene.frag` is not there yet, and Step 11 writes it.

## Step 10 · One mesh, and two moons in one top level {think}

@job
`Moons.cpp` again, two steps of `Setup`. `"mesh"`: the moon and its pebble, one mesh of 1,184 triangles, in a vertex
buffer and an index buffer that the build, the draws and the fragment shader all read. `"scene"`: one bottom level of
that mesh, and a top level of two [[instances]] of it, the left moon and the right. Logged: `1184 triangles a moon, two
moons: a top level of 376 bytes`. A mesh with any other number of triangles, a message of `ValidateTriangles`, or a
build that fails ends `Setup` with an error.

@idea
1. **Two spheres, one list.** `Common::MakeSphere(1, 16, 8)` is Step 3's moon: 17 columns of 9 vertices, 153, each
   with the round sphere's normal, and 224 triangles, none at the poles, where they would have no area.
   `Common::MakeSphere(0.22, 32, 16)` is the pebble: 561 vertices, 960 triangles. Its vertices are [[moved]] to
   `normalize(0.55, 0.25, 0.8) + 0.25 kSun`: a point on the moon's lit side, then 0.25 along the sun's direction, so
   its [[surface]] is 0.03 off the moon along the sun, and 0.010 from the moon's triangles at its nearest
   (`renders/geometry.out`). Its indices count from its own first vertex, so in the one list each gets
   153 added: the moon's vertices come first.
2. **A count that catches a mistake early.** 224 + 960 = 1,184 triangles, three indices each. Anything else means the
   lists were put together wrongly, and it is cheaper to stop here than to wonder at a picture.
3. **One pair of buffers, four readers.** The build reads them by device address (build input, read only, and shader
   device address usage, [Lesson 115](lesson:115#step-10), Step 10); the draws as a vertex buffer and an index buffer;
   and the fragment shader as two storage buffers, to find a fragment's triangle (Step 12): storage buffer usage.
4. **One bottom level, two [[instances]].** The two moons are the same mesh, so one bottom level of one
   `TriangleMeshDesc`, vertex stride 32 (`Common::Vertex3D`), with `BuildBottomLevel`
   ([Lesson 118](lesson:118#step-10), Step 10). Each moon is an instance of it ([Lesson 114](lesson:114#step-9), Step
   9) [[moved]] to its place, (-1.3, 0, 0) and (1.3, 0, 0): the rays must meet each moon where it is drawn.

@plan
1. In the unnamed namespace: `kOffsetAlone` 0 and `kShifted` 1; `kSun`, the normalised direction of `1.f`, `0.35f`,
   `0.3f`; `kMoons`, an array of two pairs of a place and a start: (-1.3, 0, 0) with `kOffsetAlone`, (1.3, 0, 0) with
   `kShifted`.
2. In the class: the members `vertices_` and `indices_` (optional buffers), `vertexCount_`, `indexCount_`, and
   `moon_` and `scene_` (optional acceleration structures); two private functions `MakeMesh` and `BuildScene`, each a
   step of `Setup`, `"mesh"` and `"scene"`.
3. `MakeMesh`: the moon from `MakeSphere()` of `1.f`, `16u`, `8u`; the pebble from `MakeSphere()` of `0.22f`, `32u`,
   `16u`; each pebble vertex [[moved]] as the idea says and appended; each pebble index plus the moon's vertex count
   appended.
4. Keep the counts; if the index count over three is not 1184, return `Failed()` with `ErrorCode::InvalidArgument` and
   a sentence.
5. Two `HostBuffer()`s, the vertices and the indices, each with build input read only, shader device address and
   storage buffer usage, and vertex buffer or index buffer usage; return the error of either that fails.
6. `BuildScene`: both buffers' `DeviceAddress()`; a `TriangleMeshDesc` of the vertices' address, the vertex count, a
   stride of `sizeof()` a `Common::Vertex3D`, the indices' address and the index count; every message of
   `ValidateTriangles()` returned as a `Failed()`.
7. `BuildBottomLevel()` of `DescribeTriangles()` of it, named `"moon"`, into `moon_`.
8. For each of `kMoons`: an `AsInstanceDesc` whose transform is the move to its place, 16 floats column by column, its
   bottom level the moon's address; `MakeInstance()`; refused, a `Failed()`. `BuildTopLevel()` of the two, named
   `"moons"`, into `scene_`; log the line of the job.

@rules
the moon first, then the pebble, every pebble index plus 153 | the shader reads a triangle's corners by the vertex numbers in the index buffer (Step 12), one numbering for the whole list. Measured with the pebble's indices left as they were: its triangles are made of the wrong vertices, and light shows through under the pebble, region mean 0.60 where 0 to 0.08 is allowed (run a25).
1,184 triangles, or `Setup` fails | the checks read this mesh; a wrong count is a wrong list, found before anything is drawn. Checked only by reading it: no variant broke the count.
storage buffer usage on both buffers | the fragment shader reads them as storage buffers (Step 11's set): measured without it (run a21, layer 1.4.357), the layer reports `VUID-VkWriteDescriptorSet-descriptorType-00331` for each buffer when the set is written. The framework's messenger lets the call go on: the frame is drawn, the same picture as the finished app's, and the run fails at its end, "The validation layer reported 2 error(s)", exit code 1: stage 4 fails.
the vertex stride 32 | `Common::Vertex3D` is eight floats: position, normal and texture coordinates (`Common/Vertices.hpp`). Checked only by reading it: no variant changed the build's stride.
each instance [[moved]] to its moon's place | the moons are drawn there (Step 11); the rays must meet them there. Measured with both [[instances]] left at the origin: the shadows are those of the moons as they would lie at the origin, not as they are drawn, and three checks fail (run a24).

@checks Still stage 3.

@hint
`Common::Mesh` holds `vertices` and `indices`; a `Common::Vertex3D`'s `position` is a `glm::vec3`, so `+=` [[moves]] it.
`glm::translate(glm::mat4(1.f), place)` is the move, and `glm::value_ptr` gives its 16 floats in glm's order, column
by column, which `std::copy_n` puts into the transform. The trap: the pebble's indices count from 0, but in the one
list its first vertex is the 154th.

@pseudo
kOffsetAlone = 0; kShifted = 1
kSun = normalize((1, 0.35, 0.3))
kMoons = [((-1.3, 0, 0), kOffsetAlone), ((1.3, 0, 0), kShifted)]

MakeMesh:
    mesh = MakeSphere(1, 16, 8); pebble = MakeSphere(0.22, 32, 16)
    at = normalize((0.55, 0.25, 0.8)) + 0.25 * kSun
    first = mesh.vertices.size()
    for v in pebble.vertices: v.position += at; append to mesh
    for i in pebble.indices: append first + i
    keep both counts; if indices / 3 != 1184: Failed(...)
    vertices_ = HostBuffer(vertices, build input | address
                           | storage | vertex buffer)
    indices_  = HostBuffer(indices, build input | address
                           | storage | index buffer)

BuildScene:
    desc = TriangleMeshDesc: vertex address, count, stride 32,
                             index address, count
    each ValidateTriangles(desc) message: Failed(message)
    moon_ = BuildBottomLevel(..., [DescribeTriangles(desc)], "moon")
    for (place, start) in kMoons:
        instance: transform = translate(place), blas = moon_ address
        records += MakeInstance(instance), or Failed
    scene_ = BuildTopLevel(..., records, "moons")
    log "1184 triangles a moon, two moons: a top level of N bytes"

@mine

@seen Still stage 3. The new steps of `Setup` first run at Step 12, the first step whose app runs; their line, `1184 triangles a moon, two moons: a top level of 376 bytes`, is then in `Apps/132a/Output/RunApps/Moons.log`.

## Step 11 · The camera, the set, and the moons drawn round {think}

@job
The moons drawn. `Moons.cpp`: three more steps of `Setup`, `"camera"`, `"set"` and `"pipelines"`, and a frame that
draws both moons with a depth test. `Shaders/scene.vert` and `Shaders/scene.frag`, new: the vertex [[moved]] to its moon's
place and on to the screen; the fragment shaded with the smooth normal, a sun from the right and a little ambient. No
shadow yet: Step 12 adds the shadow ray.

@idea
1. **One [[view]] for both moons.** With a perspective camera the left moon is seen a little from its right and the right
   moon a little from its left, and the same sun shades them differently; the comparison would be lost. An
   orthographic camera sees everything along one direction: `Common::Orthographic` of a box 2.8 tall and 2.8 times the
   aspect wide, from (0, 1.5, 9) towards the origin. Its [[view]]-projection goes in a uniform buffer for the vertex stage,
   as Lesson 125's App A did ([Lesson 125](lesson:125#step-10), Step 10), with a depth image of the app's own.
2. **The set: what the shaders read.** Binding 0, the top level, for the fragment stage; binding 1, the camera, for the
   vertex stage; bindings 2 and 3, the vertices and the indices as storage buffers, for the fragment stage. All four
   now, though the fragment shader reads only the camera's work until Step 12: the set is the contract the README
   gives.
3. **One pipeline, two draws.** The same mesh is drawn twice, once for each moon, and the push constants say where:
   `Draw`, a `vec4` place and a `uint` start, 20 bytes for both stages. The vertex shader adds the place; a move turns
   no normal, so the normal passes through as it is. Back faces are culled and depth is tested and written: the
   pebble must hide the moon behind it.
4. **The rasteriser blends.** The vertex shader hands on the world position and the normal; across each triangle the
   rasteriser blends both by the fragment's barycentrics. The position is a point on the flat triangle; the normal is
   the smooth normal of Step 1, shorter than 1 inside a triangle, so the fragment shader makes it of length 1. Lit is
   its dot product with the sun's direction, no lower than 0, and the colour `kAlbedo (lit + kAmbient)`.

@plan
1. In the unnamed namespace: `kDepthFormat`, `VK_FORMAT_D32_SFLOAT`; `kEye` (0, 1.5, 9) and `kLookAt` the origin.
2. In the class: the struct `Draw`, public, a `glm::vec4` `place` and a `uint32_t` `start`; the members `camera_`,
   `depth_`, `setLayout_`, `sets_`, `set_` and `solid_`; three private functions, each a step of `Setup`, `"camera"`,
   `"set"` and `"pipelines"`.
3. `MakeCamera`: the aspect, the target's width over its height; `Orthographic()` of minus and plus `1.4f` times the
   aspect, `-1.4f`, `1.4f`, near `1.f`, far `20.f`, times `LookAt()` from `kEye` to `kLookAt`; a `HostBuffer()` of it
   with uniform buffer usage; then a depth image, the target's size, `kDepthFormat`, depth attachment usage.
4. `MakeSet`: a [[layout]] of the four bindings of the idea; an allocator of one set: one acceleration structure, one
   uniform buffer and two storage buffers; allocate; write the top level, the camera, and the two buffers, each whole.
5. `MakePipelines`: a `GraphicsPipelineBuilder` of `scene.vert` and `scene.frag`; one vertex binding of 32 bytes,
   position at location 0 and normal at location 1, both `VK_FORMAT_R32G32B32_SFLOAT`; `CullMode::Back`; the target's
   colour format; `kDepthFormat`, test `VK_COMPARE_OP_LESS`, write on; the set's [[layout]]; push constants of `sizeof()`
   a `Draw` for the vertex and fragment stages; `Build()` into `solid_`.
6. `ExecuteIteration`, in place of the clear: the target to `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL` and the depth
   image to `VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL`; rendering begun, the target cleared to `kDusk`, depth to 1;
   `SetViewportAndScissor()`.
7. Bind the vertex and index buffers, `solid_` and the set; for each of `kMoons`, push its `Draw` and draw all the
   indices; end rendering; the target to its `FinalLayout()`.
8. `scene.vert` and `scene.frag`: the declarations and constants the README gives; the vertex shader and the shading
   of the idea.

@rules
== The camera and the draws
orthographic, the box and the eye the README gives | both moons must be seen from the same direction, or the same sun shades them differently and the checks compare nothing. The checks read the pictures these numbers give. Checked only by reading it: no variant changed the camera.
both moons from one mesh, two draws, each with its `Draw` | the fragment shader learns its moon's place and start from the push constants (Steps 12 and 13). Checked only by reading it: no variant drew the moons otherwise.
back faces culled, depth tested `LESS` and written | the pebble hides the moon behind it, and the seams' depth test (Step 14) needs the moons' depth. Checked only by reading it: no variant changed the moons' culling or depth test.
== The shaders
`worldPosition` is the vertex's position plus `place.xyz`; `worldNormal` the normal as it is | a move turns no normal. The corners the fragment shader reads (Step 12) must be [[moved]] the same way: measured without the place, a dark wedge across the right moon's lit side, region mean 0.31 where 0.40 to 0.50 is allowed (run a23).
the smooth normal made of length 1, `lit = max(dot(ns, kSun), 0)`, the colour `kAlbedo (lit + kAmbient)` | the checks read these colours; a blend of unit vectors is shorter than 1 inside a triangle. Measured with the flat normal shading the moon instead: the facets show, 26,656 pixels change, and (343, 86) falls into shadow (run a26).

@checks Stage 3 now finds `Shaders/scene.frag`, and stops: it has no ray query yet. Its one check fails until Step 12.

@hint
`Common::Orthographic` and `Common::LookAt` are in `Common/Maths.hpp`. `vkCmdBeginRendering` takes the colour and
depth attachments as Lesson 125's App A gave them. In GLSL, the push constant block is
`layout(push_constant) uniform Draw { vec4 place; uint start; } draw;`, as the README writes it. The trap: the draws
reuse the same index buffer, all of it, with no offset: both moons are the whole mesh, placed by the push constants.

@pseudo
MakeCamera:
    aspect = width / height
    vp = Orthographic(-1.4 aspect, 1.4 aspect, -1.4, 1.4, 1, 20)
         * LookAt(kEye, kLookAt)
    camera_ = HostBuffer(vp, uniform buffer)
    depth_ = image: target's size, D32_SFLOAT, depth attachment

MakeSet: layout 0 TLAS (fragment), 1 uniform (vertex),
         2, 3 storage (fragment); allocate; write all four

MakePipelines: solid_ = scene.vert + scene.frag, Vertex3D's position
    and normal, cull back, depth LESS + write, push sizeof(Draw)

ExecuteIteration: target -> COLOR_ATTACHMENT, depth -> DEPTH_ATTACHMENT
    begin rendering: clear to kDusk, depth 1; viewport and scissor
    bind vertices, indices, solid_, the set
    for (place, start) in kMoons:
        push Draw{vec4(place, 0), start}; draw indexCount_ indices
    end rendering; target -> FinalLayout()

scene.vert: worldPosition = inPosition + draw.place.xyz
            worldNormal = inNormal
            gl_Position = viewProjection * vec4(worldPosition, 1)
scene.frag: ns = normalize(worldNormal); lit = max(dot(ns, kSun), 0)
            outColour = vec4(kAlbedo * (lit + kAmbient), 1)

@mine

@seen Stage 3 finds the shader and stops on its one check: nothing asks a ray query yet, so the app does not run. The first picture is Step 12's.

## Step 12 · The shadow ray, from the offset origin {think}

@job
`Shaders/scene.frag` again: where a fragment faces the sun, it asks a ray query whether anything lies between it and
the sun, and keeps only the ambient if something does. The ray starts from Lesson 129's `OffsetRayOrigin` of the
fragment's point, along its triangle's flat normal, with tmin 0, and for now both moons start it so. The triangle comes
from the mesh's own buffers.

@idea
1. **Which triangle.** `gl_PrimitiveID` is the number of the triangle being drawn, counted from the start of the draw.
   Both draws start at index 0, so it is the triangle's number in the index buffer, and its corners' vertex numbers
   are the three indices at 3 times it. A corner's position is the first three of its eight floats, plus the moon's
   place; its normal the next three.
2. **The flat normal.** The cross product of B - A and C - A is at right angles to the triangle. Which way it points
   depends on the corners' order, so it is turned to the side the smooth normal is on: outwards. The offset [[moves]] the
   start off the triangle the point is on, and that is the triangle's own normal's job, not the smooth one's.
3. **Off the triangle, by float steps.** `OffsetRayOrigin` is Lesson 129's ([Lesson 129](lesson:129#step-8), Step 8),
   written in GLSL: each coordinate [[moved]] by `int(256 n)` steps of its float's bit pattern (`floatBitsToInt`, an add,
   `intBitsToFloat`), away from zero when n points away from zero; a coordinate under 1/32 in size by n / 65536
   instead. From there the ray leaves with tmin 0.
4. **A yes-or-no question.** The ray towards the sun only needs to know whether anything is there: opaque, terminate on
   the first hit, `rayQueryProceedEXT` until it returns false, and a committed triangle means shadow. The sun is far,
   so tmax 100 runs past everything.

@figure terminator

@plan
1. `scene.frag`: the extension `GL_EXT_ray_query`, `require`; the top level at binding 0 and the two storage buffers at
   bindings 2 and 3, as the README gives them.
2. Two functions before `main`: `Position` and `Normal` of a vertex number, from `vertexData`, the position plus the
   draw's place.
3. `OffsetRayOrigin`, Lesson 129's, in GLSL.
4. `Blocked` of a start: a `rayQueryEXT`; `rayQueryInitializeEXT()` with the top level, `gl_RayFlagsOpaqueEXT` and
   `gl_RayFlagsTerminateOnFirstHitEXT`, `0xFF`, the start, `0.0`, `kSun` and `100.0`; `rayQueryProceedEXT()` until it
   returns false; return whether the committed type is a triangle.
5. In `main`, where lit is above 0: the triangle from `gl_PrimitiveID`; its three corners A, B and C.
6. The face, the cross product of B - A and C - A; the flat normal, the face turned to the smooth normal's side and made
   of length 1.
7. The start, for now the fragment's point; if `Blocked()` of `OffsetRayOrigin()` of the start along the flat normal,
   lit is 0.

@rules
the triangle from `gl_PrimitiveID`, its corners from the index buffer, a vertex 8 floats | `Common::Vertex3D` is eight floats. Measured with a vertex read as six: the corners are the wrong vertices, and dark patches fall across the right moon's lit side, region mean 0.21 where 0.40 to 0.50 is allowed (run a22).
each corner's position plus the moon's place | the fragment's point is in the world, where the moon is drawn. Measured without the place: the shift of the right moon is worked out from a triangle 1.3 away, and a dark wedge crosses its lit side, region mean 0.31 (run a23).
the offset along the flat normal, turned outwards | measured along it turned inwards: every start lies inside the moon, and the left moon's lit side goes dark, region mean 0.03 where 0.50 to 0.64 is allowed (run a10). Along the smooth normal instead, no pixel changed (run a11); with the flat normal not turned at all, none changed either (run a12): every triangle of `MakeSphere` is wound so that its cross product points outwards already (worked out from its code in `Common/Shapes.hpp`: all 224 of the moon's and all 960 of the pebble's). Turn it, for a mesh wound the other way.
`OffsetRayOrigin`, tmin 0 | Lesson 129. Measured with the ray from the point itself, tmin 0: the left moon's lit side speckled with acne, region mean 0.13 where 0.50 to 0.64 is allowed (run a09), and the very same picture with no `OffsetRayOrigin` written at all (run a27, `renders/samepixels.out`). The right moon hides it: its shifted start already lies outside the triangle.
opaque, terminate on the first hit, `rayQueryProceedEXT` in a loop | stage 3 looks for `OpRayQueryProceedKHR`: measured with no shadow ray at all, stage 3 stops there (run a07). A ray asked whose answer is not used: three checks fail, the pebble casts no shadow (run a06). The opaque and terminate-on-first-hit flags are checked only by reading it: no variant left them out.

@checks

@hint
`floatBitsToInt` and `intBitsToFloat` work on whole vectors; a ternary per coordinate picks the sign. `cross`,
`normalize` and `dot` are GLSL's. `rayQueryGetIntersectionTypeEXT(q, true)` is the committed type; compare it with
`gl_RayQueryCommittedIntersectionTriangleEXT`. The trap: `gl_PrimitiveID` counts triangles, and the index buffer holds
three numbers for each.

@pseudo
vertex v: Position = floats 8v..8v+2 + draw.place.xyz
          Normal   = floats 8v+3..8v+5
OffsetRayOrigin(p, n): Lesson 129's, in GLSL
Blocked(o): rayQueryInitializeEXT(q, scene,
                Opaque | TerminateOnFirstHit, 0xFF, o, 0.0, kSun, 100.0)
            while rayQueryProceedEXT(q): nothing
            return the committed type is a triangle

in main, after lit, before the colour:
    if lit > 0:
        t = gl_PrimitiveID
        A, B, C = Position(index[3t]), (index[3t+1]), (index[3t+2])
        p = worldPosition
        face = cross(B - A, C - A)
        ng = normalize(dot(face, ns) < 0 ? -face : face)
        origin = p
        if Blocked(OffsetRayOrigin(origin, ng)): lit = 0

@mine

@seen Both moons as the left one should be: from the offset origin alone both terminators step, and each pebble's shadow lies on its moon. Six of eight checks pass. The two that fail are the right moon's: (343, 86) is in false shadow, (9, 8, 8), and its seams, Step 14's, are not drawn yet.

## Step 13 · Hanika's shift, on the right moon {think}

@job
`Shaders/scene.frag` again: for the right moon, `start` 1, the shadow ray starts from Hanika's shift of the
fragment's point instead of the point itself: lifted towards the round [[surface]] the vertex normals describe, to
just past it, then offset as before. The left moon keeps the offset origin alone, so the two moons show the seams and
the fix side by side.

@idea
1. **The point's weights.** The rasteriser blended the position and the normal by the fragment's barycentrics, but on
   this GPU a fragment shader cannot read them (`VK_KHR_fragment_shader_barycentric` is not among lavapipe's
   extensions), so they are worked out again from the point. A corner's weight is the share of the triangle's area
   that the point's triangle with the other two corners takes: for A, the triangle p, B, C. Each area is a cross
   product; its dot product with the face's cross product, over the face's own, gives the share with its sign, and the
   three add up to 1.
2. **One lift for each corner.** Step 2: from corner A to the point, `tA = p - A`. If it points below A's tangent plane,
   its part along A's normal is negative, and taking that part away lifts the point onto the plane; if it points
   above, it is left alone. `min` of that part and 0 does both.
3. **Blended, then offset.** The three lifted points, `A + tA` and the others, blended by the same three weights, are
   the shifted start: just outside the round [[surface]], about as far as the facet sagged inside. Then
   `OffsetRayOrigin` along the flat normal, as Step 12.

@figure shift

@plan
1. In `scene.frag`, the constants `kOffsetAlone` 0 and `kShifted` 1.
2. In `main`, where Step 12 set the start to the point: if the draw's `start` is `kShifted`, work out the start again.
3. The three corners' normals with `Normal()`.
4. `wA`, the dot product of the cross product of C - B and p - B with the face, over the face's dot product with
   itself; `wB` the same with A - C and p - C; `wC` what they leave of 1.
5. For each corner, its vector to the point, less `min()` of its dot product with the corner's normal and `0.0` times
   that normal.
6. The start: the three lifted corners, each the corner plus its vector, blended by the weights.

@rules
only the right moon, `start` 1 | the checks read both moons: measured with the left moon shifted too, its false shadow is gone, "The left moon shows its seams" fails (run a01); with the right moon unshifted, its terminator steps, "The right moon, at the same place, is dimly lit" fails (run a02).
`min`, not `max` | measured with `max`: a point above a corner's plane is pulled down onto it too, and the right moon steps as if unshifted, the same 669 pixels, the same colours, as with no shift (run a03, `renders/samepixels.out`).
each corner's weight with its own corner | measured with wA and wB swapped in the blend: the start lands elsewhere, and the contact shadow's rim comes out lit (run a04).
the shift, not a fixed offset | Steps 3 and 4: a big offset of 0.05 along the smooth normal loses real shadow. Measured in App A for the right moon: the rim of the pebble's contact shadow comes out lit, "The contact shadow keeps its rim" fails (run a05).
any sum that gives the same point | measured with the shift written as p plus the weighted lifts: no pixel changed (run a08).

@checks

@hint
`cross(C - B, p - B)` is twice the area of the triangle p, B, C as a vector; the face is twice the whole. `min(x, 0.0)`
is GLSL's. The trap: each vector starts at its own corner, `p - A`, `p - B`, `p - C`, and each lifted point is that
corner plus its vector, not the point plus it.

@pseudo
const uint kOffsetAlone = 0, kShifted = 1

in main, after origin = p:
    if draw.start == kShifted:
        nA, nB, nC = Normal of the three corners
        wA = dot(cross(C - B, p - B), face) / dot(face, face)
        wB = dot(cross(A - C, p - C), face) / dot(face, face)
        wC = 1 - wA - wB
        tA = p - A; tA -= min(dot(tA, nA), 0) * nA
        the same for tB, nB and tC, nC
        origin = wA (A + tA) + wB (B + tB) + wC (C + tC)

@mine

@seen The right moon's terminator is smooth, and its pebble's shadow keeps its rim. Seven of eight: only the seams, Step 14's, fail.

## Step 14 · The seams, with depth bias {think}

@job
The right moon's edges drawn over it as lines. `Shaders/seam.frag`, new: one colour. `Moons.cpp`: a second pipeline,
`seam`, of the same vertex shader and `seam.frag`, its polygons drawn as lines, with a depth bias towards the eye; an
option `--seams`, `lines` by default or `none`; and, after the moons, the right moon's own 224 triangles drawn again
with it.

@idea
1. **Lines in their triangles' planes.** In polygon mode `Line` a triangle is set up, clipped and culled as if filled,
   and only its edges are drawn ([Lesson 23](lesson:23#step-6), Step 6): culled back faces draw no edges, and the edges
   of the front faces lie exactly where the moon's own triangles are.
2. **Two [[surfaces]] in one plane.** So each edge's depths are its triangle's to within rounding, and the depth test
   decides between them at random: Lesson 25's two [[surfaces]] in one plane ([Lesson 25](lesson:25#step-6), Step 6).
   Worse, a line's depth is worked out along the line, a triangle's across the triangle, so they differ by about the
   triangle's depth slope times a fraction of a pixel.
3. **A bias with a slope.** Depth bias adds `m x slopeFactor + r x constantFactor` to the depth of every fragment of a
   triangle, in any polygon mode ([Lesson 25](lesson:25#step-7), Step 7; the Vulkan specification, Depth Bias: "Depth bias is applied to
   triangle topology primitives received by the rasterizer regardless of polygon mode"). On a `D32_SFLOAT` depth image
   r is one step of the float, too small to matter; the slope term m, how fast depth changes across a pixel
   ([Lesson 25](lesson:25#step-8), Step 8), is what lets every line win. Both factors -1: towards the eye.
4. **Only the moon's edges.** The moon's triangles are the first 224 in the index buffer, so a draw of 672 indices from
   the start draws them and not the pebble's 960, whose edges would make it a solid blot.
5. **Seen, not counted.** The seams write no depth: nothing after them needs it.

@plan
1. `seam.frag`: version 460; one output at location 0; the colour (0.62, 0.45, 0.22), alpha 1.
2. In the class: `seams_`, a `bool`, true; `seam_`, an optional pipeline.
3. The constructor: `AddChoiceOption()` of `"seams"`, a one-line help, a choice table of `lines` true and `none` false,
   `seams_`, and the default `"lines"`.
4. `MakePipelines`: for each of two pipelines, the moons' and the seams', the builder of Step 11, with
   `seam.frag` for the second; the second writes no depth, takes `PolygonMode::Line` with `SetPolygonMode()`, and
   `SetDepthBias()` of `-1.f` and `-1.f`; each built into its member.
5. `ExecuteIteration`, after the moons' draws: if `seams_`, bind `seam_` and the set, push the right moon's `Draw`, and
   draw 672 indices from the first.

@rules
polygon mode `Line`, back faces culled, depth test `LESS`, no depth write | the edges of the moon's front triangles, hidden where the pebble covers them. Measured with depth written: no pixel changed (run a18). The culling is checked only by reading it: no variant changed it.
`SetDepthBias(-1, -1)` | measured without depth bias: 1,916 pixels changed, the seams broken into dashes, region mean 0.041 where 0.052 to 0.08 is allowed (run a13); with the constant factor alone, `(-1, 0)`, exactly the same 1,916 pixels, the same colours (run a14, `renders/samepixels.out`): on `D32_SFLOAT` the constant is one step of the float; with the slope factor alone, `(0, -1)`, no pixel changed (run a15); away from the eye, `(1, 1)`, the seams were almost all gone, region mean 0.0331 against 0.0327 with no seams drawn at all (run a16); with no bias and the test `LESS_OR_EQUAL`, the same 1,916 as no bias (run a17).
only the right moon, 672 indices from the first | the README's picture: the left moon shows its steps unhidden; the pebble's 960 triangles would be a blot of lines. Checked only by reading it: no variant drew more.

@checks

@hint
`SetPolygonMode(Pipelines::PolygonMode::Line)` and `SetDepthBias(constantFactor, slopeFactor)` are setters of the
builder (Lessons 23 and 25). A loop over `{false, true}` builds both pipelines from one chain, the differences in an
`if`. `ChoiceTable<bool>{{"lines", true}, {"none", false}}` is the option's table. The trap: a bias of +1 pushes the
lines away from the eye, behind the moon, and they vanish.

@pseudo
seam.frag: outColour = (0.62, 0.45, 0.22, 1)

Moons(): AddChoiceOption("seams", help,
                         {lines: true, none: false}, seams_, "lines")

MakePipelines: for seam in (false, true):
    builder: as Step 11, seam.frag for the seams
             depth write = not seam
    if seam: SetPolygonMode(Line); SetDepthBias(-1, -1)
    build into seam ? seam_ : solid_

ExecuteIteration, after the moons:
    if seams_:
        bind seam_ and the set
        push Draw{vec4(right moon's place, 0), kShifted}
        draw 224 * 3 indices from the first

@mine

@seen All five stages pass, 8 of 8: the right moon's seams are drawn over it, and the left moon still shows its steps.

## Step 15 · App B: the app, and a device that can trace rays {think}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Saltflat.hpp` and `Saltflat.cpp`. The class
`Apps::Saltflat` makes a device with a ray tracing pipeline, and each frame clears the whole target to the evening
sky's blue and leaves it in the layout the framework expects. Its result: a captured frame of one colour. A GPU
without one of the extensions or features is not chosen, and a device that cannot be made comes back from `Setup` as
an error, which the framework logs before it ends the run with code 1.

@idea
1. **The same shape as App A.** A class, one line of `main`, a `Setup` of steps and a frame of one command buffer
   (Step 9).
2. **A ray tracing pipeline.** App B traces with `traceRayEXT` from shaders of their own stages, so the device needs
   `VK_KHR_ray_tracing_pipeline` and its feature `rayTracingPipeline`, beside `VK_KHR_acceleration_structure`,
   `VK_KHR_deferred_host_operations`, `accelerationStructure` and `bufferDeviceAddress`, as Lesson 120's App A asked
   ([Lesson 120](lesson:120#step-8), Step 8). Its queue must also compute: `ComputeOperations()`, for the trace,
   whose pool "must support compute operations" (`VUID-vkCmdTraceRaysKHR-commandBuffer-cmdpool`). Graphics stays on,
   as it is by default: no draws, but the frame blits the picture onto the target (Step 17), and a blit's pool "must
   support graphics operations" (`VUID-vkCmdBlitImage-commandBuffer-cmdpool`). No ray query.
3. **A colour until the rays draw.** The target cleared to (0.16, 0.26, 0.52), the sky's colour high up, as Step 9's
   frame did with the dusk.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Saltflat.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Saltflat`.
2. `Saltflat.hpp`: the class `Saltflat`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides.
3. `Saltflat.cpp`: the constructor passes the name `"Saltflat"` and a one-line brief to `App`; a constant `kDusk` of
   `0.16f`, `0.26f`, `0.52f` and `1.f`.
4. `Setup`: `RunSteps()` of one step, `"device"`: `ComputeOperations()`, graphics left on as it is by default; the extensions
   `VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME`, `VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME` and
   `VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME`; the features `accelerationStructure`, `rayTracingPipeline` of
   `VkPhysicalDeviceRayTracingPipelineFeaturesKHR` and `bufferDeviceAddress`; `CreateDevice()` given the set, moved in.
5. `ExecuteIteration`: as Step 9's, clearing to `kDusk`.

@rules
the class `Apps::Saltflat`, in `Source/Saltflat.hpp` and `Source/Saltflat.cpp`; `main.cpp` only runs it | the README asks for these names, and `RunApps` builds every `.cpp` of `Source/`.
the ray tracing pipeline's extension and feature | Step 17 builds a ray tracing pipeline: `vkCreateRayTracingPipelinesKHR` is the extension's, and "The rayTracingPipeline feature must be enabled" (`VUID-vkCreateRayTracingPipelinesKHR-rayTracingPipeline-03586`). Checked only by reading it here: no variant left it out.
the clear as Step 9's | `VUID-vkCmdClearColorImage-imageLayout-01394`, and the framework's layouts (Step 9).

@checks Stage 3 first looks for `Source/Shaders/floor.rchit`, which Step 17 writes: no check is read until then.

@hint
Step 9's `Setup` and `ExecuteIteration`, with the pipeline's extension and feature for the ray query's, and
`ComputeOperations()` in place of `GraphicsOperations()`: graphics, for the blit, is on by default anyway.

@pseudo
main(argc, argv): return Run<Apps::Saltflat>(argc, argv)

Saltflat(): App("Saltflat", "A wet salt flat at sundown: ...")

Setup: return RunSteps("Setup", {
    "device": features.ComputeOperations()
                  .RequireExtension(acceleration structure)
                  .RequireExtension(deferred host operations)
                  .RequireExtension(ray tracing pipeline)
                  .Require(accelerationStructure)
                  .Require(rayTracingPipeline)
                  .Require(bufferDeviceAddress, of Vulkan 1.2)
              return CreateDevice(move(features)) })

ExecuteIteration: as Step 9's, cleared to kDusk

@mine

@seen The framework and the app build. Stage 3 stops: `Shaders/floor.rchit` is not there yet, and Step 17 writes it.

## Step 16 · The flat, the cairns, and their hit records {think}

@job
`Saltflat.cpp` again, one step of `Setup`, `"scene"`: three meshes, two bottom levels (the flat; a cairn of two
geometries), the hit-record plan for two ray types, and one top level of six [[instances]], each told where its records
start. Logged: `the hit records: the flat at 0, the cairns' cap at 4, 6 in all`. A message of `ValidateTriangles` or
of `ValidateHitPlan`, or a build that fails, ends `Setup` with an error.

@idea
1. **Three meshes.** The flat is `Common::MakePlane(1)`, a square 1 across facing up, stretched to 4,000 across by its
   instance. A cairn's stone is `Common::MakeSphere(0.6, 48, 24)` lifted by 0.6, so it stands on y = 0; its cap is
   `Common::MakeSphere(0.35, 32, 16)` lifted by 1.55, resting on the stone. Each in a vertex and an index buffer the
   builds read by address.
2. **A cairn of two geometries.** One bottom level built from two `TriangleMeshDesc`s, the stone first: the stone is
   geometry 0 and the cap geometry 1. The geometry index is a term of the record formula
   ([Lesson 124](lesson:124#step-1), Step 1), so the cap can run another record than the stone.
3. **Two ray types.** The colour ray, type 0, asks what a ray sees; the shadow ray, type 1, only whether it is blocked.
   Every geometry needs a record for each: a block of geometries times 2 records for each instance, geometry g's ray
   type r at g x 2 + r inside it, and every trace passes sbtRecordStride 2 and sbtRecordOffset its type.
4. **The plan.** One `InstanceHitRequest` for each instance, in instance order: the flat, 1 geometry, its own block;
   each cairn, 2 geometries, share key 1. `PlanHitRecords` ([Lesson 124](lesson:124#step-8), Step 8) puts the flat's
   block at 0 and the cairns' one block at 2: 6 records. `ValidateHitPlan` ([Lesson 124](lesson:124#step-9), Step 9)
   says what is wrong with a plan, and `HitGroupsFor` ([Lesson 124](lesson:124#step-10), Step 10) lists the group of
   every record for the table: a shadow ray's record the shadow group, a colour ray's the floor group for the flat and
   the stone group for a cairn. The group numbers are the order Step 17 adds the groups in.
5. **The [[instances]].** The flat's own space: a move to (0, 3000, 0) times a turn of -2 degrees about x, so it falls
   gently away from the camera. The flat is that times the stretch; each cairn that times a move to its place on the
   flat. Each instance's `sbtOffset` is the plan's offset for it.

@figure records

@plan
1. In the unnamed namespace: `kHeight` `3000.f`, `kTilt` `-2.f`; `kColourRay` 0, `kShadowRay` 1, `kRayTypes` 2; the six
   group numbers, `kRaygenGroup` 0 to `kShadowGroup` 5, and `kGroups` 6; the struct `Material`, two `glm::vec4`s,
   `colour` and `centre`, and the README's three materials; `kCairns`, the five places.
2. In the class: the struct `Mesh` (two optional buffers and two counts); `Upload`, `Describe` and `BuildScene`; the
   members `floor_`, `stone_`, `cap_`, `flat_`, `cairn_`, `scene_`, `plan_` and `hitGroups_`.
3. `Upload` of a name, a lift, a radius and a sphere's slices and stacks: `MakePlane()` of `1.f`, `1u` for radius 0,
   else `MakeSphere()`; every vertex lifted; two `HostBuffer()`s, build input read only and shader device address usage.
4. `Describe` of a mesh into a `BlasGeometry`: a `TriangleMeshDesc`, stride 32; every `ValidateTriangles()` message
   returned as a `Failed()`; `DescribeTriangles()`.
5. `BuildScene`: the three uploads; the flat's geometry and the cairn's two, stone first; `BuildBottomLevel()` of the
   flat, `"flat"`, and of the two, `"cairn"`.
6. The requests, the plan with `PlanHitRecords()` of the requests and `kRayTypes`, kept in `plan_`; every
   `ValidateHitPlan()` message a `Failed()`; `hitGroups_` from `HitGroupsFor()` with a function of the instance, the
   geometry and the ray type that picks the group as the idea says.
7. For each instance: the place of the idea; an `AsInstanceDesc` with its 16 floats, its `sbtOffset` from the plan,
   and its bottom level; `MakeInstance()`, refused a `Failed()`. `BuildTopLevel()`, `"saltflat"`; the log line, with
   `RecordFor()` of instance 0's geometry 0 and instance 1's geometry 1, colour rays, and the plan's record count.

@rules
the stone geometry 0, the cap geometry 1, two ray types | the records' formula reads them so. Measured with every trace's sbtRecordStride 1: the cap's colour ray reads record 3, the stone's shadow record, and every cap comes out black, (0, 0, 0) (run b12).
each instance's `sbtOffset` from the plan | measured with every instance left at 0: the cairns' records are counted from record 0, the flat's: the stone shaded as the flat and the cap as the stone, "The nearest cairn's stone is stone" fails (run b14).
the five cairns one shared block | the materials are written once, into the block of the plan's instance 1 (Step 17). Measured with a block for each cairn: the farther cairns read records that hold no material, and come out black (run b16).
every message of `ValidateHitPlan` ends `Setup` | a plan that breaks a rule runs records nothing reports (Lesson 124, Steps 3 to 5). Checked only by reading it: the plan here has none.
the flat tilted by 2 degrees | Step 5: level, its hit points round onto it, and the seams of a fixed tmin all but vanish from the far flat.

@checks Still stage 3.

@hint
`RayTracing::kUniqueBlock` is the share key of an instance with a block of its own. `HitGroupsFor` takes a function of
`(uint32_t instance, uint32_t geometry, uint32_t rayType)`: a lambda. `glm::rotate(glm::mat4(1.f),
glm::radians(kTilt), glm::vec3{1.f, 0.f, 0.f})` is the turn. The trap: the cairn's two geometries go to
`BuildBottomLevel` in one span, in the order the records count them.

@pseudo
Upload(name, lift, radius, slices, stacks, out):
    mesh = radius == 0 ? MakePlane(1, 1) : MakeSphere(radius, ...)
    each vertex: position.y += lift
    out.vertices, out.indices = HostBuffer(..., build input | address)

Describe(mesh, out): desc stride 32; ValidateTriangles -> Failed
                     out = DescribeTriangles(desc)

BuildScene:
    Upload floor (lift 0, radius 0), stone (0.6, 0.6, 48, 24),
           cap (1.55, 0.35, 32, 16)
    flat_ = BuildBottomLevel([floor], "flat")
    cairn_ = BuildBottomLevel([stone, cap], "cairn")
    requests = [{1, kUniqueBlock}] + 5 x [{2, 1}]
    plan_ = PlanHitRecords(requests, kRayTypes)
    each ValidateHitPlan(plan_, requests) message: Failed
    hitGroups_ = HitGroupsFor(plan_, requests, (i, g, r) ->
        r == kShadowRay ? kShadowGroup
                        : i == 0 ? kFloorGroup : kStoneGroup)
    flat = translate(0, kHeight, 0) * rotate(kTilt, x)
    instance 0: flat * scale(4000, 1, 4000), blas flat_
    instance k: flat * translate(x, 0, z of cairn k), blas cairn_
    each: sbtOffset = plan_.instanceOffsets[i]; MakeInstance
    scene_ = BuildTopLevel(records, "saltflat"); the log line

@mine

@seen Still stage 3. The scene is first built at Step 18, the first step whose app runs; its line, `the hit records: the flat at 0, the cairns' cap at 4, 6 in all`, is then in `Apps/132b/Output/RunApps/Saltflat.log`.

## Step 17 · The pipeline, the binding table and the trace {think}

@job
The flat and the cairns drawn by rays. `Saltflat.cpp`: the steps `"picture"`, `"set"`, `"pipeline"` and
`"binding table"`, and a frame that traces one ray a pixel and blits the picture onto the target. Six shaders, new:
`camera.rgen`, `sky.rmiss`, `sun.rmiss`, `floor.rchit`, `stone.rchit` and `shadow.rchit`; for now the two closest hit
shaders colour a [[surface]] by the sun and the sky with no shadow and no mirror. Logged: `the binding table: 576
bytes, 6 hit records of 64 bytes`.

@idea
1. **A picture of its own.** The rays write a storage image, `R8G8B8A8_UNORM`, in `GENERAL`, and the frame blits it
   onto the target: with `--window` the target is a swapchain image, made without storage usage
   ([Lesson 37](lesson:37#step-16), Step 16).
2. **Six shaders, six groups.** Ray generation; two miss shaders, the sky for a colour ray that meets nothing (miss 0)
   and the sun for a shadow ray that meets nothing (miss 1); three triangle hit groups, the floor, the stone and the
   shadow. The groups are numbered in the order they are added ([Lesson 119](lesson:119#step-9), Step 9), the numbers
   Step 16 named. Recursion depth 3: a camera ray, a [[reflection]] ray from the flat, a shadow ray from what it meets.
3. **The table.** `QuerySbtLimits` ([Lesson 123](lesson:123#step-8), Step 8) and `PlanSbt` (Step 9) with 2 miss records, the
   plan's 6 hit records and 32 bytes of record data; `ValidateSbt`; `FillSbt` ([Lesson 123](lesson:123#step-11), Step
   11) with the [[handles]], raygen group 0, miss groups 1 and 2, and `hitGroups_`. A handle is 32 bytes here, so a hit
   record with its data is 64.
4. **Materials in the records.** After its handle, each colour ray's record holds a `Material`: a colour, and the
   centre of the stone it belongs to, in the cairn's own space. `RecordFor` ([Lesson 124](lesson:124#step-8), Step 8)
   says which record: instance 0's geometry 0 for the flat, instance 1's geometries 0 and 1 for the stone and the cap.
   The other cairns share instance 1's block, so one write serves all five. A closest hit shader reads its record as
   `shaderRecordEXT`.
5. **Every ray carries one payload.** `Ray`, a colour and a depth. The camera's ray is depth 0. A [[surface]]'s
   colour, `Lit`, is its record's colour times the sun's light on it plus the sky's.

@plan
1. In the class: `MakePicture`, `MakeSet`, `MakePipeline`, `MakeTable`; the members `picture_`, `setLayout_`, `sets_`,
   `set_`, `pipeline_`, `table_` and the four regions.
2. `MakePicture`: an image of the target's size, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer source usage.
3. `MakeSet`: binding 0, the picture, a storage image, for the ray generation stage; binding 1, the top level, for the
   ray generation and closest hit stages; one set, written.
4. `MakePipeline`: an `RtPipelineBuilder`; `AddShader()` of the six; `AddGeneralGroup()` for the ray generation and the
   two miss shaders, `AddTriangleHitGroup()` for the three closest hits, in the order of the idea;
   `SetMaxRecursionDepth()` of `3u`; the set's [[layout]]; `Build()`.
5. `MakeTable`: the limits, the [[layout]], the [[handles]] with `vkGetRayTracingShaderGroupHandlesKHR()`; a host-visible buffer
   of the [[layout]]'s size plus the base alignment, binding table and device address usage; its start rounded up with
   `AlignUp()`; every `ValidateSbt()` message a `Failed()`; `FillSbt()`, refused a `Failed()`.
6. The three materials copied into their records, each at the hit region's offset plus the record times its stride
   plus the handle's size; `Flush()`; the four regions from `StridedRegion()`; the log line.
7. `ExecuteIteration`, in place of the clear: the picture to `GENERAL`; bind the pipeline and the set;
   `vkCmdTraceRaysKHR()` with the four regions, the target's width and height, depth 1; the picture to
   `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`, the target to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; blit, nearest; the
   target to its `FinalLayout()`.
8. The six shaders, as the README gives them, with `Lit` for now the sun's light without a shadow ray.

@rules
== The table
the materials where `RecordFor` says, after the handle | measured written to records 0, 1 and 2, as for one ray type: the stone reads the cap's colour and the caps none, three checks fail (run b15).
the hit groups from `HitGroupsFor`, groups numbered as added | the records name groups by number: a group added out of order runs another shader. Checked only by reading it: no variant reordered the groups.
`ValidateSbt` and `FillSbt` refusals end `Setup` | a table that breaks `vkCmdTraceRaysKHR`'s rules is caught before a trace reads it (Lesson 123, Step 10). Checked only by reading it here.
== The shaders
`camera.rgen`: sbtRecordOffset 0, sbtRecordStride 2, miss 0 | a colour ray; stride 2, the plan's ray types (run b12 for a stride of 1).
`stone.rchit`: the normal from the point in the cairn's own space less the record's centre, turned by the instance | the cairn is only [[moved]] and turned, so its own space's directions turn with `mat3(gl_ObjectToWorldEXT)`; the centre is the record's, so one shader serves both stones. Checked only by reading it: no variant changed this normal.
`floor.rchit`: the normal, the square's up turned by the instance | the flat is tilted 2 degrees; its stretch is along x and z only, so its up stays at right angles to it. Measured with up as (0, 1, 0): every ray leaves the flat at the wrong angle, 75,434 pixels change, and the sun's glow in the flat [[moves]], (60, 200) is (98, 81, 78) where (119, 98, 87) is expected (run b06).

@checks Stage 3 now finds `Shaders/floor.rchit`, and stops: it traces nothing yet, and starts nothing by float steps. Its two checks fail until Step 18.

@hint
The [[handles]] come back in group order, `limits.handleSize` bytes each. The table's mapped data starts at the buffer's
address, and the table at that rounded up: add the difference. In GLSL, `layout(shaderRecordEXT, std430) buffer
Material { vec4 colour; vec4 centre; } material;` reads the record. The trap: `vkCmdTraceRaysKHR` and `vkGetRayTracingShaderGroupHandlesKHR` are
functions of the extension: call them through `Functions()`.

@pseudo
MakePipeline: rt.AddShader for camera, sky, sun, floor, stone, shadow
    groups: general(camera), general(sky), general(sun),
            hit(floor), hit(stone), hit(shadow)
    SetMaxRecursionDepth(3); the set's layout; Build

MakeTable:
    limits = QuerySbtLimits(physical device)
    layout = PlanSbt(limits, 2, plan_.recordCount, 0, sizeof(Material))
    handles = vkGetRayTracingShaderGroupHandlesKHR(6 groups)
    table_ = buffer(totalSize + baseAlignment, SBT | address, host)
    start = AlignUp(address, baseAlignment)
    ValidateSbt(layout, limits, start) -> Failed
    FillSbt(table, layout, limits, handles, 0, [1, 2], hitGroups_, [])
    for (record, material) in (RecordFor(plan_, 0, 0, 0), floor),
            (RecordFor(plan_, 1, 0, 0), stone), (RecordFor(..1, 1, 0), cap):
        copy material to hit.offset + record * hit.stride + handleSize
    Flush; regions = StridedRegion(...); the log line

ExecuteIteration: picture -> GENERAL; bind pipeline, set
    vkCmdTraceRaysKHR(regions, width, height, 1)
    picture -> TRANSFER_SRC; target -> TRANSFER_DST; blit, nearest
    target -> FinalLayout()

@mine

@seen Stage 3 finds `floor.rchit` and stops on both its checks: the flat sends no ray yet, and starts none by float steps, so the app does not run. The first picture is Step 18's.

## Step 18 · Shadow rays, and where they start {think}

@job
`floor.rchit` and `stone.rchit` again: where a [[surface]] faces the sun, a shadow ray asks whether the sun reaches it,
and the sun's light counts only if it does. Every ray that leaves a [[surface]] starts from `OffsetRayOrigin` with
tmin 0, or, with the option `--ray_start tmin`, from the hit point itself with tmin 0.001. `Saltflat.cpp`: the option,
and a push constant that hands it to the closest hit shaders.

@idea
1. **One function for every ray that leaves.** `Trace` of a point, its normal, a direction and a ray type: it decides
   the start, sends the ray with the payload at location 1, one deeper than the ray that hit here, and returns the
   colour it brings back. Shadow rays bring back white from the sun's miss shader and black from the shadow hit group.
2. **sbtRecordOffset and the miss index are the ray type; the stride is 2.** A shadow ray must run the shadow records
   and the sun's miss: record offset 1, miss 1. Traced with offset 0, it runs the colour records, which bring back a
   colour, not black, and shadows come out light.
3. **Where it starts.** Step 5: from `OffsetRayOrigin` along the normal ([Lesson 129](lesson:129#step-8), Step 8), tmin
   0, the ray clears the flat at any angle; from the hit point with tmin 0.001, it does not at a grazing angle. The
   option lets you see both; the push constant, 4 bytes for the closest hit stage, carries it.
4. **Two [[surfaces]] deep is enough.** A shadow ray is sent only by a ray of depth below 2: the camera's ray and the
   flat's [[reflection]] ray. The recursion depth of 3 holds that.

@figure grazing

@plan
1. `Saltflat.cpp`: the member `rayStart_`, 0; the constructor's `AddChoiceOption()` of `"ray_start"`, a help line, the
   table `offset` 0 and `tmin` 1, `rayStart_`, default `"offset"`.
2. `MakePipeline`: a push constant range of 4 bytes for the closest hit stage. `ExecuteIteration`:
   `vkCmdPushConstants()` of `rayStart_` before the trace.
3. In both closest hit shaders: the outgoing payload `next` at location 1; the top level at binding 1; the push
   constant block; `kStart`, `kColourRay`, `kShadowRay` and `kRayTypes`.
4. `OffsetRayOrigin`, Lesson 129's, in GLSL, as App A's.
5. `Trace`: the start and tmin by the option; the flags, opaque, and for a shadow ray also terminate on the first hit;
   `next` given colour 0 and the depth one more; `traceRayEXT()` with the top level, the flags, `0xFF`, the ray type,
   `kRayTypes`, the ray type, the start, tmin, the direction, `10000.0` and payload `1`; return `next`'s colour.
6. `Lit`: the sun's light times the facing times `Trace()` towards the sun, a shadow ray, where it faces the sun and the
   ray's depth is below 2.

@rules
sbtRecordOffset the ray type, sbtRecordStride `kRayTypes`, miss index the ray type | Lesson 124. Measured with the shadow rays' sbtRecordOffset 0: they run the colour records and bring back a colour, the nearest cairn's shadow comes out (66, 57, 60) where (50, 47, 53) is expected (run b13). With the shadow rays' miss index 0, the sky's: a shadow ray that reaches the sun brings back the sky's colour towards the sun instead of white; 62,180 pixels changed, and every check passed (run b17). Checked only by reading it: miss 1 for a shadow ray.
`OffsetRayOrigin` along the normal, tmin 0, by default | Step 5. Measured from the hit point with tmin 0.001 (`--ray_start tmin` made the default): four checks fail, the far flat's seams among them, spread 0.14 where at most 0.06 is allowed (run b01). With `OffsetRayOrigin` no longer called, from the hit point with tmin 0 (run b02) or 0.001 (run b18): stage 3 stops, "Those rays start by float steps" finds no `OpBitcast`. With the flat sending no rays at all, both of stage 3's checks fail (run b19).
the offset along the normal, not against it | measured against it: every start lies under the flat, which goes dark, "The flat is lit at all" fails (run b03).
the shadow rays offset too, not only the [[reflection]] rays | measured with the shadow rays from the hit point with tmin 0.001: bands of shadow across the flat in the sun, "The flat in the sun is evenly lit" fails (run b04).
tmin 0 from the offset origin | measured with the offset origin and tmin 0.001 as well: no pixel changed (run b05). The offset does the work; tmin 0 is Lesson 129's rule.

@checks

@hint
App A's `OffsetRayOrigin` copies over as it is, into both closest hit shaders. `gl_RayFlagsTerminateOnFirstHitEXT` is
enough for a shadow ray: its closest hit shader runs on whatever it met first, and says black. The trap: `traceRayEXT`'s
last argument is the location of the payload it carries, 1 here, not the incoming one's 0.

@pseudo
Saltflat(): AddChoiceOption("ray_start", help,
                            {offset: 0, tmin: 1}, rayStart_, "offset")
MakePipeline: + push constant range, closest hit, 4 bytes
ExecuteIteration: vkCmdPushConstants(rayStart_) before the trace

both closest hit shaders:
Trace(p, n, d, rayType):
    origin = rayStart == 0 ? OffsetRayOrigin(p, n) : p
    tmin = rayStart == 0 ? 0 : kStart
    flags = Opaque, and TerminateOnFirstHit for a shadow ray
    next.colour = 0; next.depth = ray.depth + 1
    traceRayEXT(scene, flags, 0xFF, rayType, kRayTypes, rayType,
                origin, tmin, d, 10000.0, 1)
    return next.colour
Lit(p, n): facing = dot(n, kSun)
    sun = facing > 0 and ray.depth < 2
          ? kSunLight * facing * Trace(p, n, kSun, kShadowRay) : 0
    return material.colour.rgb * (sun + kSkyLight)

@mine

@seen The flat in the low sun, the cairns' long shadows across it, and no mirror yet: a dull grey to the horizon. Six of ten checks pass. Four fail, each on what the mirror will bring: the flat lit at all, region mean 0.2575 where 0.30 to 0.42 is allowed; the far flat, 0.2566 where 0.45 to 0.66; the sun's glow in the flat, (69, 64, 64); and the nearest cairn's shadow, (35, 37, 43).

## Step 19 · The flat's mirror, by Fresnel {think}

@job
`floor.rchit` again: the flat also sends a [[reflection]] ray, a colour ray along the mirror direction, and its colour is
the lit salt and that [[reflection]] mixed by Schlick's Fresnel: a little mirror where the camera looks steeply down, nearly
all mirror where it grazes.

@idea
1. **The mirror direction.** v points back towards the eye; `reflect(-v, n)` is the ray turned about the normal. It is
   a colour ray, type 0, from `Trace`, so it starts from `OffsetRayOrigin` as the shadow rays do: at a grazing angle,
   exactly where a fixed tmin fails (Step 5).
2. **How much is mirror.** Schlick's approximation ([Lesson 38](lesson:38#step-2), Step 2):
   F = 0.04 + 0.96 (1 - cos)^5, cos the dot product of the normal and v. 0.04 is Lesson 38's F0; water's is 0.020, and
   0.04 is kept so that the numbers are Lesson 38's. Straight down, 4 per cent; grazing, nearly 1.
3. **Mixed, not added.** What is [[reflected]] is not also scattered: `mix(diffuse, mirror, F)` takes F of the mirror and
   1 - F of the lit salt ([Lesson 38](lesson:38#step-4), Step 4).
4. **One bounce.** Only a ray of depth 0, the camera's, sends a [[reflection]]: a [[reflection]]'s [[reflection]] would only meet
   the sky or the flat again. A deeper ray takes the lit colour as its mirror.

@plan
1. In `main` of `floor.rchit`, in place of the colour `Lit()` alone: v, the ray's direction turned round; the cosine,
   the dot product of the normal and v, no lower than `0.0`.
2. The Fresnel share, `0.04` plus `0.96` times one less the cosine to the power `5.0`.
3. The diffuse colour, `Lit()`; the mirror, `Trace()` along `reflect()` of minus v about the normal, a colour ray, for
   a ray of depth 0, else the diffuse colour.
4. The colour: `mix()` of the diffuse and the mirror by the share.

@rules
Schlick with F0 0.04 and a power of 5 | Lesson 38. Measured with a share of 0.04 everywhere: the far flat dull, region mean 0.27 where 0.45 to 0.66 is allowed (run b07); with 1 everywhere, or a power of 1: the near flat a bright mirror (runs b08, b09).
cos from v, back towards the eye | measured with the ray's own direction: its dot product with the normal is negative, the share is 1 everywhere (run b11).
`mix(diffuse, mirror, F)` | measured the other way round: both Fresnel checks fail (run b10).

@checks

@hint
`reflect(I, n)` is GLSL's, I the incoming direction, here `gl_WorldRayDirectionEXT`, which is -v. `pow(x, 5.0)`. The
trap: the cosine is of the angle to the direction back to the eye; the ray's own direction points the other way.

@pseudo
main of floor.rchit:
    p, n as before; v = -gl_WorldRayDirectionEXT
    cosine = max(dot(n, v), 0)
    fresnel = 0.04 + 0.96 * pow(1 - cosine, 5)
    diffuse = Lit(p, n)
    mirror = ray.depth == 0 ? Trace(p, n, reflect(-v, n), kColourRay)
                            : diffuse
    ray.colour = mix(diffuse, mirror, fresnel)

@mine

@seen All five stages pass, 10 of 10: the flat mirrors the evening sky, more and more of it towards the horizon, with the cairns standing in their [[reflections]].

# Run it

## Step 20 · Run it {quick}

```
REM Linux: ./RunApps.sh 132
RunApps.bat 132
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and the
course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or on a
hardware GPU, and no window was opened: this machine has no display. The nearest it comes: both finished apps ran on
the window path with `--headless_surface`, a surface, a swapchain and its images as the targets, presented each frame,
and passed every check of their specs, with nothing from the validation layer (`renders/window.sh`):

@terminal renders/window.out

The learner reported that the earlier app of this lesson, one program in plain files, ran on Windows with an AMD
Radeon RX 9070 XT on 10 November and passed; no output of that run is kept here, and these two apps have not been run
there. App A's seams are lines, and a GPU's lines may cover a pixel or two differently: its check reads the mean of a
square of the moon, not single pixels, for that reason, but it has only been measured here. App A's single-pixel
checks sit on the terminator and on the rim of the contact shadow, (105, 86), (343, 86) and (407, 132): how far each
is from changing on another GPU has not been measured; they have been measured on lavapipe only.

Then play. App A: `--seams none` shows the right moon as smooth as it shades; compare its terminator with the left
one's. App B: `--ray_start tmin` draws Step 5's seams across the flat.

@box At work
Every ray-traced renderer with smooth-shaded meshes meets the shadow terminator, and every renderer with a large world
meets rays that find their own [[surface]]. The usual answers are the ones measured here: an origin [[moved]] towards the
shaded [[surface]] (Hanika's shift, or a cheaper cousin), a finer mesh where it shows, an offset that grows with the
coordinates rather than a fixed tmin, and coordinates kept small by taking them relative to the camera ([Lesson 129](lesson:129#step-5), Step 5, not
measured here). And a check, at
the mesh resolutions and world sizes the game really uses, of what each costs in real contact shadows.
@end

# Where this shows up next

- [Lesson 133](lesson:133) is the performance of tracing.
