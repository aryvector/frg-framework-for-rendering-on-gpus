lesson: 132
title: Where the seams show
emoji: 🧵
kind: Shader
shape: 4
time: about five hours: ten minutes of warm-up, fifty of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 131, about ten minutes. A colleague's filter lets the neighbours nearer the camera count for more
than the pixel itself. Before you open a hint, say what sign `depthJ - depthK` has for a neighbour nearer the camera.

@fixit 131a

# Before you start

@outcome
Two apps of yours on your framework, App A (two moons) and App B (a salt flat), each about a seam where a ray meets
the [[surface]] it left. `RunApps` checks both; Step 6 says what each draws. First, a program in plain Vulkan measures
three ways of starting a shadow ray.

**Time:** about five hours. Ten minutes of warm-up, fifty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Round shading on flat triangles {background}

A low-poly sphere is made of flat triangles, but it is shaded as if it were round. Each vertex carries the normal of
the round sphere at that point.

A point in a triangle has a weight for each corner, its **barycentrics**: a corner's weight is 1 at that corner and 0
on the far edge, and the three add up to 1. At the triangle's centre each is 1/3 (Step 13 works one out). The three
corners' positions, blended by these weights, give the point itself, which lies on the flat triangle.

The three corners' normals, blended by the same weights, give the **smooth normal**: it turns gently from one edge to
the next instead of jumping at it. Shading with it makes 224 flat triangles look round.

The shadow ray is traced against the flat triangles, not the round sphere. Near the **terminator**, where the light
grazes the sphere, a triangle can face just away from the light while the smooth normal at a point on it faces just
towards it. The pixel should be dimly lit; the shadow ray from it runs inside the mesh and meets the next triangle.

@figure terminator

## Step 2 · Hanika's shift {background}

Johannes Hanika, "Hacking the Shadow Terminator" (Ray Tracing Gems II, 2021, chapter 4), [[moves]] the shadow ray's
origin off the flat triangle towards the round [[surface]] the vertex normals describe.

Each vertex has a **tangent plane**: the plane through the vertex at right angles to its normal, touching the round
sphere there.

The shift first lifts the point onto each corner's tangent plane that it lies below. It then blends the three lifted
points by the barycentrics, as the corners were blended. Step 13 gives the maths. The result is offset as in Lesson
129.

@figure shift

The tangent planes lie just outside the round [[surface]], so the shifted point lands a little outside it, about as far
as the facet sagged inside. Measured on the CPU, in C++, at each triangle's centre of the
224-triangle sphere (Step 3's program):

@terminal renders/make.out 4-7

The lift follows the sag, so it is large on a coarse mesh and small on a fine one (Step 4).

## Step 3 · Measured: three origins and flat shading, on 224 triangles {background}

The program, in plain Vulkan, draws one sphere in a compute shader that asks ray queries. The shader holds the code
of Steps 13 and 18, so it and its program are not in your copy. The big sphere has 16 segments by 8 rings, 224
triangles. A small sphere, radius 0.22, 32 by 16, 960 triangles, hangs just off it on the light's side (App A's pebble,
Step 10, sits a little differently). Each frame is 128 by 128. The shader has one switch, `MODE`, which picks how the
shadow ray starts; the output names each case in words.

@details Deeper: the shader's MODE switch
| `MODE` | The shadow ray starts from |
|---|---|
| 0 | Lesson 129's offset origin of the point on the triangle, alone |
| 1 | the same, but the pixel shaded with the flat normal: the terminator follows the triangles |
| 2 | Hanika's shift, then the offset |
| 3 | the point [[moved]] 0.05 along the smooth normal: a fixed big offset |
| 8 | no ray against the triangles: the shadow asked of the exact small sphere. The reference |
@end

A pixel in shadow in a case and lit in the reference is a **false shadow**; a pixel dark in the reference and lit in
the case is **shadow lost**. Everything the program printed is in `renders/make.out`:

@terminal renders/make.out 1-3

@terminal renders/make.out 8-25

The pictures below are the 128 by 128 frames drawn twice as large, 256 by 256: pixel (62, 86) is at (124, 172) in them.

@image 132-reference.png,132-offset.png Left: the reference, the shadow asked of the exact small sphere. Right: from the offset origin alone.

The offset origin's 49 false shadow pixels are the step at the bottom of the terminator: (62, 86) is one, dimly lit in
the reference and the ambient light alone here. Hanika's shift and the big offset both clear the step, but lose a
little of the real shadow. Flat shading's numbers are its facets: the reference is shaded with the smooth normal, and
flat shading changes which pixels face the light.

@image 132-right.png,132-flat.png Left: Hanika's shift. Right: flat shading.

## Step 4 · Measured: the same, on 3,968 triangles {background}

@terminal renders/make.out 26-43

@image 132-big.png On 3,968 triangles, the big offset: the small sphere's shadow smaller.

On 64 segments by 32 rings the triangles sag less, so Hanika's shift lifts less and loses less of the real shadow. The
offset origin alone still steps. The big offset loses nearly as much as on the coarse mesh: 0.05 is 0.05 however fine
the mesh. `llvmpipe` is lavapipe, the course's software GPU.

## Step 5 · Rays that leave at a grazing angle {background}

The terminator is one seam where a ray meets the [[surface]] it left. There is a plainer one.

A shadow ray or a [[reflection]] ray starts at a point worked out on a [[surface]], and that point is rounded: it lies
off the [[surface]] by a little, above it or below it. Call that distance h.

A fixed **tmin**, such as 0.001, tells the ray to ignore anything nearer than that, so that it does not meet the
[[surface]] it starts on.

Whether tmin is enough depends on the angle a the ray leaves at. A ray that starts h below a flat [[surface]] crosses
back over it at a distance of h / sin(a). Steeply, sin(a) is near 1, the distance is about h, far inside tmin, and the
crossing is ignored. At a **grazing** angle sin(a) is small, the crossing lies past tmin, and the ray meets the
[[surface]] it left.

@figure grazing

h grows with the size of the coordinates, because floats are further apart the larger they are
([Lesson 129](lesson:129#step-1), Step 1). App B's salt flat lies at a height of 3,000. 3,000 is between 2^11 and
2^12, and a float keeps 23 bits after its leading one, so at that height a float's steps are 2^(11 - 23) = 2^-12 =
0.000244 apart. A point rounded there lies off the flat by up to half of that, 0.000122. A tmin of 0.001 clears 0.000122
only when sin(a) is above 0.122: steeper than 7 degrees. The camera stands 1.6 above the flat, so its rays meet the flat
at less than 7 degrees beyond about 13 away, and the [[reflection]] rays leave it at the same angles.

Measured with App B itself (Step 6), its `--ray_start` option choosing where those rays start: `offset` is Lesson 129's
`OffsetRayOrigin` with tmin 0, `tmin` is the hit point with tmin 0.001. The two pictures compared pixel by pixel, in
bands of rows from the top; the flat starts at row 98, just under the horizon (`renders/grazing.out`, the [[reference]]
framework, layer 1.4.357):

@terminal renders/grazing.out

@image 132-reference-b.png,132-b01-tmin-start.png App B, the flat at a height of 3,000. Left: every ray that leaves a [[surface]] from `OffsetRayOrigin`, tmin 0. Right: from the hit point, tmin 0.001 (run b01 of Step 7): dark seams across the flat.

With the fixed tmin the pixels changed most densely in rows 98 to 109, just under the horizon, where the [[reflection]]
rays graze the flat. Why the seams are dark was not measured: the likely cause is a [[reflection]] ray that meets the
flat again and brings back the flat's own dull colour instead of the bright sky. The offset origin cleared the flat at
every angle: it [[moves]] each coordinate by float steps of the coordinate's own size (Step 18 works out how far).

@details Deeper: the level flat
With the flat at 3,000 but level, only 16 pixels changed in rows 98 to 109. A level flat's horizon is higher, at row 85
(`renders/geometry.out`), so its most grazing rows, 86 to 97, fall in the first band, rows 0 to 97, which changed 10
pixels. The reason, worked out and not measured: a level flat at 3,000 lies at a height that is itself a float, and a
hit point's height rounds onto it. Nearer the camera that run changed 1,245 pixels in rows 130 to 255. What they are
was not taken apart here. The two ways of starting differ in more than the seams: the offset lifts every start by
about 0.06. A real flat is never quite level: App B's is tilted by 2 degrees, and its points round off it.
@end

## Step 6 · Two apps: two moons, and a salt flat {background}

**App A, two moons at dusk.** Two moons of Step 3's size and tessellation, side by side, lit by a low sun from the
right, each with a pebble of the small sphere's size hanging off its lit side. The moons are **rasterised**, through an
orthographic camera so that both are seen from the same direction. Every fragment that faces the sun asks a ray query
whether anything is in its way, as [Lesson 125](lesson:125)'s fragment shaders did. The left moon starts its shadow
rays from the offset origin alone, and shows the steps of Step 3; the right moon starts them from Hanika's shift, and
its terminator is smooth. Over the right moon its triangles' edges are drawn as lines, so you can see it is made of the
same flat triangles. Those lines lie in their triangles' own planes, and win the depth test only by a **depth bias**
([Lesson 25](lesson:25#step-7), Step 7).

**App B, a salt flat at sundown.** The flat of Step 5, at a height of 3,000, tilted 2 degrees away from the camera, with
five cairns of two stones standing on it. A ray tracing pipeline: camera rays colour what they hit; the flat sends a
[[reflection]] ray, and mirrors the sky as much as **Fresnel** says ([Lesson 38](lesson:38)). The flat and the stones
send shadow rays to the sun. So there are **two ray types**, a colour ray and a shadow ray, and every geometry needs a
hit record for each ([Lesson 124](lesson:124)).

@image 132-reference-a.png,132-reference-b.png The two finished apps, as `RunApps` captures them, each 512 by 256: App A and App B.

## Step 7 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's [[reference]]
framework and the validation layer 1.4.357 on the course's GPU. Each mistake is a patch in `renders/variants/`, each
run's output in `renders/appvariants.out`. The framework's messenger logs what the layer reports and lets the call go
on, so a mistake shows in one of three ways:

- **Stage 3** stops: a shader the spec checks is missing an instruction it looks for.
- **Stage 4** stops: the layer reported something, or `Setup` failed. When the layer reported, the app ran on to its
  end, and the run fails on the count of errors.
- **Stage 5** fails some of the checks of the picture (8 for App A, 10 for App B), and names them.

One run, a01, the left moon's shadow rays from Hanika's shift too:

@terminal renders/appvariants.out 22-36

Two of them, as `RunApps` captured them:

@image 132-a02-right-moon-unshifted.png,132-a13-no-depth-bias.png Left: App A with no shift on the right moon (run a02): both terminators step. Right: the seams without depth bias (run a13): only scraps of them win the depth test.

Where two App A runs changed the same number of pixels, their captures were compared pixel by pixel
(`renders/samepixels.out`, the same layer and framework): each pair is identical, every pixel.

@terminal renders/samepixels.out 8-11

Seven mistakes pass every check. Each is a By-hand answer where its code is written, and the table has every run.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (132), or an older one the apps use (25 and 23 in App A,
129 in both, 124 and 38 in App B). A run named a.. changes App A, b.. App B; the last column counts the pixels that
differ from the finished app's picture.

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
| a09 | 129 | the shadow ray from the point itself, tmin 0 | stage 5, 7 of 8 | acne over the left moon: region mean {os|0.1314|0.2762} | {os|8,208|7,268} |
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
| a20 | 132 | `geometryShader` not asked for | stage 4 | `VUID-VkShaderModuleCreateInfo-pCode-08740`; the frame still drawn, the run failed at its end on the error count | 0 |
| a21 | 132 | the mesh buffers without storage buffer usage | stage 4 | `VUID-VkWriteDescriptorSet-descriptorType-00331`, twice; the frame still drawn, the run failed on the error count | 0 |
| a22 | 132 | a vertex read as 6 floats, not 8 | stage 5, 7 of 8 | dark patches on the right moon: region mean 0.2067 | 3,837 |
| a23 | 132 | the corners read without the moon's place | stage 5, 7 of 8 | a dark wedge on the right moon: region mean 0.3131 | 7,591 |
| a24 | 132 | both [[instances]] left at the origin | stage 5, 5 of 8 | the pebbles cast no shadow: three checks fail | 5,067 |
| a25 | 132 | the pebble's indices not counted on from the moon's | stage 5, 7 of 8 | light under the pebble: region mean 0.6002 | 346 |
| a26 | 132 | shaded with the flat normal | stage 5, 7 of 8 | facets everywhere; (343, 86) in shadow | 26,656 |
| a27 | 129 | no `OffsetRayOrigin` written: from the point, tmin 0 | stage 5, 7 of 8 | the same acne as a09 | {os|8,208|7,268} |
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
| b11 | 38 | the cosine with the ray's own direction | stage 5, 6 of 10 | every check as b08: region mean 0.3934 | 75,839 |
| b12 | 124 | every trace with sbtRecordStride 1 | stage 5, 8 of 10 | every cap black, (0, 0, 0) | 2,784 |
| b13 | 124 | the shadow rays with sbtRecordOffset 0 | stage 5, 9 of 10 | the shadow too light: (66, 57, 60) | 9,494 |
| b14 | 124 | every instance's record offset 0 | stage 5, 7 of 10 | the stone shaded as the flat, the cap as the stone | 10,851 |
| b15 | 124 | the materials in records 0, 1 and 2 | stage 5, 7 of 10 | the stone painted, the caps black | 10,851 |
| b16 | 124 | every cairn a block of its own | stage 5, 9 of 10 | the farther caps black | 3,392 |
| b17 | 124 | the shadow rays with miss index 0, the sky's | passes, 10 of 10 | the sunlight tinted by the sky's colour | 62,180 |
| b18 | 129 | no `OffsetRayOrigin` written: from the hit point, tmin 0.001 | stage 3 | "Those rays start by float steps" | |
| b19 | 132 | the flat sends no rays: no shadow, no mirror | stage 3 | both of its checks: no `OpTraceRayKHR`, no `OpBitcast` | |

Every check of both apps fails for at least one mistake aimed at it. Every older lesson has mistakes that are caught:

- Lesson 25 by the seams' check
- Lesson 23 at stage 4
- Lesson 129 by App A's acne check and App B's stage 3 and its lit flat
- Lesson 124 by four checks of App B's cairns and its shadow
- Lesson 38 by its two Fresnel checks and more.
@end

# Part 2 · Where the code goes

## Step 8 · Two apps, six files and nine {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/132a/Source/` (new) | `main.cpp`, `Moons.hpp`, `Moons.cpp`, `Shaders/scene.vert`, `Shaders/scene.frag`, `Shaders/seam.frag` | 9 to 14 |
| `Apps/132b/Source/` (new) | `main.cpp`, `Saltflat.hpp`, `Saltflat.cpp`, `Shaders/camera.rgen`, `Shaders/sky.rmiss`, `Shaders/sun.rmiss`, `Shaders/floor.rchit`, `Shaders/stone.rchit`, `Shaders/shadow.rchit` | 15 to 19 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its options, its checks, every call,
and its shaders' bindings, push constants, payloads and constants), and `expected.spec` (the checks). Each build step
below gives a short contract; a closed Deeper box in the step says why each call is there.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it.

`RunApps.bat 132` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 132a` runs only App A. Run `RunApps.bat 132a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, and a device that can trace and draw lines {quick sim=9}

App A's first form runs, with its device and a frame that clears the whole target to the dusk's colour until the
moons are drawn (Step 11):

```
VkClearColorValue kDusk{{0.07f, 0.08f, 0.13f, 1.f}};    // the sky behind the moons: bytes 18, 20, 33
VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
```

**The contract.** `Setup` runs one step, `"device"`: Lesson 125's device, three extensions and three features, plus
`geometryShader` and `fillModeNonSolid`, made with `CreateDevice`. Each frame clears `all` of the target to `kDusk`,
leaves it in `FinalLayout()`, and submits once.

@details Deeper: the device, feature by feature, and the frame's layouts
The device is the one Lesson 125's App A made ([Lesson 125](lesson:125#step-8), Step 8). Its `DeviceFeatureSet` has
`GraphicsOperations()`, a queue family that draws. Its extensions are `VK_KHR_acceleration_structure`,
`VK_KHR_ray_query` and `VK_KHR_deferred_host_operations`, which the first requires. Its features are
`accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`, since a build reads its inputs by address.
Two features of Vulkan 1.0 are new here. `geometryShader`: the fragment shader will find its triangle by
`gl_PrimitiveID` (Step 12), and a fragment shader that reads it declares SPIR-V's `Geometry` capability, which needs
that feature even with no geometry shader in sight. `fillModeNonSolid`: the seams are polygons drawn as lines (Step 14;
[Lesson 23](lesson:23#step-6), Step 6). A GPU without one of them is not chosen. A device that cannot be made comes
back from `Setup` as an error. The framework logs it before it ends the run with code 1
([Lesson 37](lesson:37#step-21), Step 21).

The target is in `UNDEFINED` at the start of every frame. It is transitioned ([Lesson 26](lesson:26#step-14), Step 14)
to `TRANSFER_DST_OPTIMAL`, the layout a clear writes in ("imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR,
VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL", `VUID-vkCmdClearColorImage-imageLayout-01394`). After
the clear it goes to `FinalLayout()`, the layout the framework captures it from.
@end

@byhand
Q: `geometryShader` not asked for?
A: The layer reports `vkCreateShaderModule()` for the fragment shader that reads `gl_PrimitiveID`, "SPIR-V Capability Geometry was declared, but one of the following requirements is required (VkPhysicalDeviceFeatures::geometryShader)", under `VUID-VkShaderModuleCreateInfo-pCode-08740`. The framework's messenger lets the call go on, so the frame is drawn, the same picture as the finished app's. The run then fails at its end on the count of errors, and stage 4 fails (run a20).
Q: `fillModeNonSolid` not asked for?
A: Your builder refuses the seam pipeline, "polygon mode LINE needs the fillModeNonSolid feature", and `Setup` fails at its step `"pipelines"`: stage 4 (run a19).

**Also required.** The class `Apps::Moons`, final, in `Source/Moons.hpp` and `Source/Moons.cpp`, `main.cpp` only
running it (the README's names; `RunApps` builds every `.cpp` of `Source/`). One `Submit` a frame. No run here left a
transition out, so they are checked only by reading.

**Write** `main.cpp`, `Moons.hpp` and `Moons.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 stops: `Shaders/scene.frag` is not there yet, and Step 11 writes it.

## Step 10 · One mesh, and two moons in one top level {think sim=10}

`Setup` gains two steps: `"mesh"`, the moon and its pebble in one list that the build, the draws and the fragment
shader all read, and `"scene"`, two moons in one top level. The pebble's indices count from its own first vertex:

```
glm::vec3 kSun = glm::normalize(glm::vec3{1.f, 0.35f, 0.3f});   // (0.908, 0.318, 0.272): towards the sun
Common::Mesh moon = Common::MakeSphere(1.f, 16u, 8u);            // 153 vertices, 672 indices: 224 triangles
Common::Mesh pebble = Common::MakeSphere(0.22f, 32u, 16u);       // 561 vertices, 2880 indices: 960 triangles
glm::vec3 at = glm::normalize(glm::vec3{0.55f, 0.25f, 0.8f}) + 0.25f * kSun;  // (0.776, 0.329, 0.866): the pebble's centre
uint32_t first = static_cast<uint32_t>(moon.vertices.size());   // 153: the pebble's vertex 0 in the one list
uint32_t corner = first + pebble.indices[0];                     // 154: the pebble's first index, 1, counted on
```

@details Deeper: where the pebble sits, and the moon's vertices
`at` is a point on the moon, 1 from its centre, then 0.25 along the sun's direction. The pebble's [[surface]] is 0.03
off the moon along the sun, and 0.010 from the moon's triangles at its nearest (`renders/geometry.out`).
`MakeSphere(1, 16, 8)` is Step 3's moon: 17 columns of 9 vertices, each with the round sphere's normal, and no triangles
at the poles, where they would have no area.
@end

**The contract.** `"mesh"` builds the one list, the moon's vertices and indices first (the seams, Step 14, draw the
first 672 indices as the moon's). The pebble's vertices follow, [[moved]] by `at`, and its indices plus the moon's
vertex count. It returns `InvalidArgument` unless the list holds 224 + 960 = 1,184 triangles. It puts the vertices and
the indices in two `HostBuffer`s. `"scene"` builds one bottom level of the whole list and a top level of two
[[instances]] of it, [[moved]] to (-1.3, 0, 0) and (1.3, 0, 0), and logs
`1184 triangles a moon, two moons: a top level of N bytes`.

@details Deeper: the build and the buffers' four usages, as Lesson 125 did it
The bottom level is built as Lesson 125's App A built its yard ([Lesson 125](lesson:125#step-9), Step 9):

- a `TriangleMeshDesc` of the two buffers' addresses, the counts and a stride of 32 bytes, `sizeof(Common::Vertex3D)`
  (position, normal and texture coordinates, eight floats)
- every message of `ValidateTriangles` returned as an error
- `DescribeTriangles`
- `BuildBottomLevel` ([Lesson 118](lesson:118#step-10), Step 10).

Each instance's transform is 16 floats column by column, as `glm::mat4` keeps them, made into a record by
`MakeInstance` ([Lesson 114](lesson:114#step-9), Step 9); a record it refuses is an `InvalidArgument`. The buffers
have four readers, so four usages besides their kind (vertex buffer, index buffer). The build reads them by address
(build input read only, shader device address, [Lesson 115](lesson:115#step-10), Step 10). The draws bind them, and
`scene.frag` reads them as storage buffers to find a fragment's triangle (Step 12).
@end

@byhand
Q: The pebble's indices appended as `MakeSphere` gave them, not counted on?
A: Its triangles are made of the moon's vertices 0 to 152 and its own first ones. Light shows through under the pebble: region mean 0.6002 where 0 to 0.08 is allowed, "Under the pebble, its shadow is whole" fails (run a25).
Q: Both [[instances]] left at the origin, untransformed?
A: The draws still place the moons (Step 11), but the rays meet them both at the origin: the pebbles' shadows are not where they are drawn, and three checks fail, 5 of 8 (run a24).
Q: The two buffers made without storage buffer usage?
A: When the set is written (Step 11) the layer reports `VUID-VkWriteDescriptorSet-descriptorType-00331` for each buffer. The framework's messenger lets the call go on, so the frame is drawn, the same picture as the finished app's. The run fails at its end, "The validation layer reported 2 error(s)", at stage 4 (run a21).
Q: How many triangles does the check count if the pebble were `MakeSphere(0.22, 16, 8)`?
A: 224 + 224 = 448, not 1,184: `Setup` fails at `"mesh"`. No run here broke the count, so the check is checked only by reading.

**Write** the steps `"mesh"` and `"scene"`, two private functions `MakeMesh()` and `BuildScene()`, and the members for
the two buffers, their two counts and the two structures. Put `kSun` and the two moons' places in the unnamed
namespace.

@details Need a reminder? glm::value_ptr and std::copy_n
`glm::value_ptr(m)` gives a pointer to the first of a matrix's 16 floats, in the order glm keeps them.
`std::copy_n(from, n, to)` copies `n` elements from `from` onward to `to`, as a loop of `n` assignments would.
@end

@nudge
The pebble's first vertex is vertex 0 of its own list. Which vertex is it in the one list?

@nudge
The draws place each moon by its push constants (Step 11). Where must the rays meet the same moon?

@mine

@seen Still stage 3. The new steps first run at Step 12, the first step whose app runs; their line, `1184 triangles a moon, two moons: a top level of 376 bytes`, is then in `Apps/132a/Output/RunApps/Moons.log`.

## Step 11 · The camera, the set, and the moons drawn round {think sim=11}

`Setup` gains three steps, `"camera"`, `"set"` and `"pipelines"`, and the frame draws both moons with a depth test,
by two new shaders, `Shaders/scene.vert` and `Shaders/scene.frag`. No shadow yet. The camera is orthographic, so that
both moons are seen from the same direction (Step 6). At the checks' size, 512 by 256:

```
glm::mat4 vp = Common::Orthographic(-1.4f * 2.f, 1.4f * 2.f, -1.4f, 1.4f, 1.f, 20.f)
             * Common::LookAt({0.f, 1.5f, 9.f}, {0.f, 0.f, 0.f});   // a box 5.6 wide and 2.8 tall, from (0, 1.5, 9)
glm::vec4 centre = vp * glm::vec4{1.3f, 0.f, 0.f, 1.f};             // (0.464, 0, 0.428): the right moon's centre
float column = (centre.x + 1.f) * 0.5f * 512.f;                     // 374.9: the pixel column it lands in
glm::vec3 ns{0.f, 0.f, 1.f};                                         // a smooth normal facing the camera
float lit = std::max(glm::dot(ns, kSun), 0.f);                       // 0.272
glm::vec3 colour = glm::vec3{0.85f, 0.8f, 0.75f} * (lit + 0.04f);    // (0.266, 0.250, 0.234): bytes 68, 64, 60
```

2 is the aspect, 512 over 256. `centre.z` is the depth the test compares. (0.85, 0.8, 0.75) is `kAlbedo` and 0.04
`kAmbient` of the README.

**The contract.** `"camera"` puts `vp` in a `HostBuffer` with uniform buffer usage and makes a depth image of the
target's size, `VK_FORMAT_D32_SFLOAT`, depth attachment usage. `"set"` makes the set the README gives, one of it, all
four bindings written. `"pipelines"` makes the moons' pipeline of `scene.vert` and `scene.frag`. Each frame draws the
whole mesh twice, once a moon, each with its `Draw`.

@details Deeper: the set, the pipeline and the frame, call by call
The set is the contract between the app and the shaders. Binding 0, the top level, is for the fragment stage; binding
1, the camera, for the vertex stage. Bindings 2 and 3, the vertices and the indices as storage buffers, are for the
fragment stage. All four now, though only the camera is read until Step 12. The pipeline is built with
`GraphicsPipelineBuilder` as Lesson 125's App A built its own ([Lesson 125](lesson:125#step-10), Step 10):

- one vertex binding of 32 bytes, position at location 0 and normal at location 1, both `VK_FORMAT_R32G32B32_SFLOAT`
- back faces culled
- the target's colour format
- the depth format, test `LESS`, write on
- the set's [[layout]]
- push constants of `sizeof(Draw)` for the vertex and fragment stages.

`Draw` is the README's push constant block in C++, a `glm::vec4` place and a `uint32_t` start: 16 + 4 = 20 bytes.
Each frame:

- the target to `COLOR_ATTACHMENT_OPTIMAL` and the depth image to `DEPTH_ATTACHMENT_OPTIMAL`
- rendering begun, the target cleared to `kDusk` and depth to 1
- the viewport and scissor
- the buffers, the pipeline and the set bound
- for each moon its `Draw` pushed and all the indices drawn
- rendering ended
- the target to `FinalLayout()`.
@end

The shaders: `scene.vert` adds `place.xyz` to the position, passes the normal on as it is (a move turns no normal),
and puts the point on the screen with the camera's `vp`. The rasteriser blends both outputs across the triangle by
the fragment's barycentrics. `scene.frag` makes the smooth normal of length 1 and shades as the trace does.

@byhand
Q: The left moon's centre: which pixel column?
A: x is -1.3 / 2.8 = -0.464 in the box, so (1 - 0.464) / 2 × 512 = 137.1.
Q: A fragment whose smooth normal faces away from the sun: its colour's bytes?
A: lit is 0, so `kAlbedo` × 0.04: (9, 8, 8). That is the colour App A's checks expect of a pixel in shadow.
Q: Triangle 80's three normals, blended at its centre, have length 0.968. What is `lit` if `scene.frag` does not make it of length 1?
A: 0.968 times the true value: 0.440 where it should be 0.455, a dimmer moon. A blend of unit vectors is shorter than 1 inside a triangle. No run here left it out: checked only by reading.

**Also required.** Back faces culled, depth tested `LESS` and written: the pebble hides the moon behind it, and the
seams' depth test (Step 14) needs the moons' depth. No run changed them: checked only by reading.

**Write** the steps `"camera"`, `"set"` and `"pipelines"`, the struct `Draw` in the class, the frame's draws,
`scene.vert` and `scene.frag`.

@nudge
Both moons are the same mesh. What does the second draw change, and what does it leave alone?

@nudge
What does the vertex shader do to the normal when it [[moves]] the position, and why?

@mine

@seen Stage 3 finds the shader and stops on its one check: nothing asks a ray query yet, so the app does not run. The first picture is Step 12's.

## Step 12 · The shadow ray, from the offset origin {think sim=12}

`Shaders/scene.frag` again: where a fragment faces the sun, it asks a ray query whether anything lies between it and
the sun, and keeps only the ambient light if something does. For now both moons start the ray the same way.

**The maths, whole.** The triangle: `gl_PrimitiveID` is the number of the triangle being drawn, counted from the start
of the draw. Both draws start at index 0, so it is the triangle's number t in the index buffer, and its corners' vertex
numbers are `index[3t]`, `index[3t + 1]` and `index[3t + 2]`. Vertex v is floats 8v to 8v + 7 of `vertexData`: its
position the first three, plus the draw's `place`, and its normal the next three.

The flat normal: the cross product of B - A and C - A is at right angles to the triangle. Which way it points depends on
the corners' order, so if its dot product with the smooth normal is below 0 it is turned round; then it is made of
length 1. The offset [[moves]] the start off the triangle the point is on: the job of the triangle's own normal.

The start: `OffsetRayOrigin` is Lesson 129's ([Lesson 129](lesson:129#step-8), Step 8), written in GLSL. Each
coordinate is [[moved]] by `int(256 n)` steps of its float's bit pattern: `floatBitsToInt`, an add, `intBitsToFloat`.
The steps are added for a coordinate of 0 or more and taken away for a negative one, so the coordinate [[moves]] the way
n points. A coordinate under 1/32 in size is moved by n / 65536 instead.

The question ([Lesson 125](lesson:125#step-1), Step 1): opaque, ending on the first hit, from tmin 0 to tmax 100, past
everything. `rayQueryProceedEXT` runs until it returns false, and a committed triangle means shadow.

Triangle 80 of the right moon, the first of ring 3, worked on the CPU. `moon.vertices[v]` holds what the shader reads
as floats 8v to 8v + 7:

```
Common::Mesh moon = Common::MakeSphere(1.f, 16u, 8u);
uint32_t t = 80u;                                                      // gl_PrimitiveID
uint32_t i0 = moon.indices[3 * t], i1 = moon.indices[3 * t + 1], i2 = moon.indices[3 * t + 2];  // 51, 68, 52
glm::vec3 place{1.3f, 0.f, 0.f};                                       // the right moon's Draw
glm::vec3 A = moon.vertices[i0].position + place;                      // (1.3, 0.383, 0.924)
glm::vec3 B = moon.vertices[i1].position + place;                      // (1.3, 0, 1)
glm::vec3 C = moon.vertices[i2].position + place;                      // (1.654, 0.383, 0.854)
glm::vec3 face = glm::cross(B - A, C - A);                             // (0.027, 0.027, 0.135): outwards already
glm::vec3 ng = glm::normalize(face);                                   // (0.191, 0.191, 0.963)
glm::vec3 p = (A + B + C) / 3.f;                                       // (1.418, 0.255, 0.926): the triangle's centre
RayTracing::Vec3 start = RayTracing::OffsetRayOrigin({p.x, p.y, p.z}, {ng.x, ng.y, ng.z});  // x, y, z 49, 49, 246 steps out
```

@question 416 0
**The corner's floats.** Which float of `vertexData` holds the x of triangle 80's corner C?
@hint
C is vertex `index[3t + 2]`; a vertex is 8 floats.
@worked
C is vertex 52, so its x is float 8 × 52 = 416.
@end

@question 0.963 0.001
**The flat normal.** The z of `ng`?
@hint
The face's dot product with the smooth normal at the centre is above 0. What does that decide?
@worked
The face points outwards already, so `ng` is the face made of length 1: (0.027, 0.027, 0.135) over 0.1406, z 0.963.
@end

@question 246 0
**The steps.** How many float steps does `OffsetRayOrigin` move the start's z?
@hint
`int(256 n)`, with n the z of `ng`.
@worked
256 × 0.963 = 246.4, and `int` drops the fraction: 246 steps.
@end

**Write** the shadow ray in `scene.frag`: the extension `GL_EXT_ray_query` and the three new bindings as the README
gives them, then `main`'s new part. Its edge cases:

- no ray where `lit` is 0
- the triangle's number times three
- each corner [[moved]] by the draw's place
- the face turned when its dot product with the smooth normal is below 0
- tmin 0
- the committed type compared with `gl_RayQueryCommittedIntersectionTriangleEXT`.

@byhand
Q: A vertex read as 6 floats, not 8?
A: The corners are the wrong vertices, and dark patches fall across the right moon's lit side: region mean 0.2067 where 0.40 to 0.50 is allowed (run a22).
Q: The corners read without the moon's place?
A: The triangle lies 1.3 away from the point, and a dark wedge crosses the right moon's lit side, region mean 0.3131 (run a23).
Q: The offset along the flat normal turned inwards?
A: Every start lies inside the moon, and the left moon's lit side goes dark, region mean 0.0327 where 0.50 to 0.64 is allowed (run a10).
Q: The offset along the smooth normal instead, or the face never turned?
A: No pixel changed either way (runs a11, a12). Every triangle of `MakeSphere` is wound so that its cross product points outwards already: worked out from its code in `Common/Shapes.hpp`, all 224 of the moon's and all 960 of the pebble's. Turn it anyway, for a mesh wound the other way.
Q: The ray from the point itself with tmin 0, no `OffsetRayOrigin`?
A: The left moon's lit side is speckled with acne, region mean {os|0.1314|0.2762} where 0.50 to 0.64 is allowed (run a09; with no `OffsetRayOrigin` written at all, run a27, the very same picture). From Step 13 the right moon hides it: its shifted start already lies outside the triangle.
Q: The ray asked, but its answer not used; or no ray asked at all?
A: Asked and not used: the pebble casts no shadow, three checks fail (run a06). Never asked: stage 3 stops, "It lets the shadow ray's traversal run" finds no `OpRayQueryProceedKHR` (run a07).
Q: The moon shaded with the flat normal in place of the smooth one?
A: The facets show everywhere, 26,656 pixels change, and (343, 86) falls into shadow (run a26).

@nudge
`gl_PrimitiveID` counts triangles. What does the index buffer count?

@nudge
Which of the two normals says which way is off the triangle, and which one says how bright the pixel is?

@mine

@seen Both moons as the left one should be: from the offset origin alone both terminators step, and each pebble's shadow lies on its moon. The two checks that fail are the right moon's: (343, 86) is in false shadow, (9, 8, 8), and its seams, Step 14's, are not drawn yet.

## Step 13 · Hanika's shift, on the right moon {think sim=13}

`Shaders/scene.frag` again: for the right moon, `start` 1, the shadow ray starts from Hanika's shift of the fragment's
point instead of the point itself, then is offset as before. The left moon keeps the offset origin alone (Step 6).

**The maths, whole.** The point's weights: the rasteriser blended the position by the fragment's barycentrics. But a
fragment shader reads them only with `VK_KHR_fragment_shader_barycentric`, which App A's device does not ask for
(Step 9). So they are worked out again from the point. A corner's weight is the share of the triangle's area that the
triangle of the point and the other two corners takes: for A, the triangle p, B, C. Each area is a cross product.
Its dot product with the face, over the face's dot product with itself, gives the share with its sign:

- wA = dot(cross(C - B, p - B), face) / dot(face, face)
- wB the same with A - C and p - C
- wC = 1 - wA - wB.

One lift for each corner (Step 2 and its figure): from corner A to the point, `tA = p - A`. Its part along A's normal is
`dot(tA, nA)`. If that is below 0, the point lies below A's tangent plane, and taking that part away lifts it onto the
plane; if it is 0 or more, the point is left alone. `min(dot(tA, nA), 0)` does both. The three lifted points,
`A + tA`, `B + tB` and `C + tC`, blended by the same three weights, are the shifted start. Then `OffsetRayOrigin` along
the flat normal, as in Step 12.

Triangle 80 again, at its centre, with the corners and `face` of Step 12's trace:

```
glm::vec3 nA = moon.vertices[i0].normal;                            // (0, 0.383, 0.924): the round sphere's normal at A
float wA = glm::dot(glm::cross(C - B, p - B), face) / glm::dot(face, face);  // 0.333: p is the centre
float wB = glm::dot(glm::cross(A - C, p - C), face) / glm::dot(face, face);  // 0.333
float wC = 1.f - wA - wB;                                            // 0.333
glm::vec3 tA = p - A;                                                // dot(tA, nA) is -0.047: below A's plane
tA -= std::min(glm::dot(tA, nA), 0.f) * nA;                          // lifted onto it
glm::vec3 shifted = wA * (A + tA) + wB * (B + tB) + wC * (C + tC);   // 1.029 from the moon's centre; p is 0.968 from it
```

`tB` and `tC` are made the same way from B, C and their normals `nB` and `nC`. The trace's 0.968 and 1.029 are Step 2's
0.9675 and 1.0292.

@question 0.333 0.001
**A weight.** wA at the triangle's centre?
@hint
The triangle p, B, C at the centre: what share of the whole triangle is it?
@worked
Each of the three small triangles the centre makes is a third of the whole: 0.333.
@end

@question -0.074 0.001
**Below or above.** `dot(tB, nB)` at the centre: B is (1.3, 0, 1), its normal (0, 0, 1).
@hint
`tB = p - B`; only its z counts against (0, 0, 1).
@worked
0.926 - 1 = -0.074: below B's tangent plane, so B lifts the point.
@end

@question 0.968 0.001
**With max for min.** How far from the moon's centre is the start then?
@hint
All three dot products are below 0. What does `max(d, 0)` give for each?
@worked
0 each time: nothing is lifted, and the start is p itself, 0.968 from the centre, as with no shift.
@end

**Write** Hanika's shift in `scene.frag`, for `start` equal to `kShifted`: the three normals with the corners, the three
weights, the three lifts, the blend. Its edge cases: each vector starts at its own corner, and each lifted point is that
corner plus its vector; `min`, not `max`; the left moon, `start` 0, keeps the point itself.

@byhand
Q: The left moon shifted too?
A: Its false shadow is gone: (105, 86) comes out lit, (22, 21, 20), and "The left moon shows its seams" fails, 7 of 8 (run a01, Step 7's run).
Q: The right moon not shifted?
A: Its terminator steps as the left one's does: (343, 86) in shadow, "The right moon, at the same place, is dimly lit" fails (run a02, pictured in Step 7).
Q: `max` for `min`, as the third question?
A: The same 669 pixels change as with no shift at all, the same colours (run a03 against a02, `renders/samepixels.out`).
Q: wA and wB swapped in the blend?
A: The start lands elsewhere in the triangle, and the rim of the pebble's contact shadow comes out lit at (407, 132): "The contact shadow keeps its rim" fails (run a04).
Q: A fixed 0.05 along the smooth normal in place of the shift?
A: As in Step 3, the big offset lifts every start past the thin gap under the pebble: the rim is lit, (142, 134, 125), "The contact shadow keeps its rim" fails (run a05).
Q: The shift written as p plus each weight times what its corner's lift added, `tA - (p - A)` and the others?
A: The same point, since the weights add up to 1: no pixel changed (run a08).

@nudge
The weights add up to 1. Why does that make `wA (A + tA) + wB (B + tB) + wC (C + tC)` equal p when nothing is lifted?

@nudge
A point above a corner's tangent plane: what should that corner do to it?

@mine

@seen The right moon's terminator is smooth, and its pebble's shadow keeps its rim. Only the seams, Step 14's, fail.

## Step 14 · The seams, with depth bias {think sim=14}

The right moon's edges are drawn over it as lines. `Shaders/seam.frag` is new, one colour. `Moons.cpp` gains a second
pipeline, `seam`, an option `--seams`, and, after the moons, the right moon's own 224 triangles drawn again with it.

In polygon mode `Line` a triangle is set up, clipped and culled as if filled, and only its edges are drawn
([Lesson 23](lesson:23#step-6), Step 6): Lesson 25's two [[surfaces]] in one plane. The depth test decides between
them by rounding ([Lesson 25](lesson:25#step-6), Step 6). Depth bias adds m × slopeFactor + r × constantFactor to every
fragment's depth, in any polygon mode ([Lesson 25](lesson:25#step-7), Step 7). Here m is how fast the triangle's depth
changes across a pixel ([Lesson 25](lesson:25#step-8), Step 8), and r the smallest step the depth format keeps apart.
Triangle 80 of the right moon (Step 12), put on the screen by Step 11's `vp`, has a depth slope m of 0.000114 a pixel
and a largest depth of 0.38:

```
uint32_t seamIndices = 224u * 3u;                                     // 672: the moon's own triangles, first in the list
float r = Rasterizer::MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, 0.38f);  // 2.98e-8: 2^-25 at depth 0.38
float bias = Rasterizer::DepthBias(m, r, -1.f, -1.f, 0.f);            // -0.000114: towards the eye, all of it the slope's
```

Towards the eye is minus: the test is `LESS`, and a smaller depth wins.

**The contract.** `"pipelines"` makes a second pipeline, `seam`: Step 11's, but with `seam.frag`, no depth write,
`PolygonMode::Line` and `SetDepthBias(-1.f, -1.f)`. With `--seams lines` (the default; `none` draws no seams) the
frame binds it after the moons, pushes the right moon's `Draw`, and draws the first 672 indices.

`seam.frag` writes the colour (0.62, 0.45, 0.22), alpha 1. `--seams` is declared in the constructor with
`AddChoiceOption` ([Lesson 37](lesson:37#step-17), Step 17).

@byhand
Q: The seams with no depth bias?
A: 1,916 pixels change: only scraps of the lines win, region mean 0.0406 where 0.052 to 0.08 is allowed, "The right moon's seams are drawn whole" fails (run a13, pictured in Step 7).
Q: The constant factor alone, `SetDepthBias(-1, 0)`?
A: r alone, 2.98e-8, a 3,800th of the slope's part: the same 1,916 pixels as no bias, the same colours (run a14, `renders/samepixels.out`).
Q: The slope factor alone, `SetDepthBias(0, -1)`?
A: No pixel changed (run a15): the slope's part does all the work.
Q: `SetDepthBias(1, 1)`?
A: The lines are pushed behind the moon: the seams almost all gone, region mean 0.0331 against 0.0327 with none drawn at all (run a16).
Q: No bias, and the seams' test `LESS_OR_EQUAL`?
A: The same 1,916 pixels as no bias (run a17): the line's depth is worked out along the line, the triangle's across it, so they are not equal.
Q: The seams writing depth?
A: No pixel changed (run a18).

**Also required.** Back faces culled for the seams too: the moon's far side draws no edges. No run changed it:
checked only by reading.

**Write** the option, `seam.frag`, the second pipeline and the seams' draw.

@nudge
Which of the two terms of the bias can grow with how steeply the triangle is seen?

@nudge
The moon and the pebble share one index buffer. Which part of it is the moon's?

@mine

@seen All five stages pass, 8 of 8: the right moon's seams are drawn over it, and the left moon still shows its steps.

## Step 15 · App B: the app, and a device that can trace rays {quick sim=15}

App B's first form runs, with its device and a frame that clears the whole target to the evening sky's blue until the
rays draw (Step 18):

```
VkClearColorValue kDusk{{0.16f, 0.26f, 0.52f, 1.f}};    // the sky high up: bytes 41, 66, 133
```

**The contract.** `Setup` runs one step, `"device"`: Lesson 120's device, three extensions and three features, its
queue one that computes, made with `CreateDevice`. Each frame clears the target to `kDusk` as Step 9's frame does, and
submits once.

@details Deeper: the device, and why its queue computes
The device is the one Lesson 120's App A made ([Lesson 120](lesson:120#step-8), Step 8): the extensions
`VK_KHR_ray_tracing_pipeline`, `VK_KHR_acceleration_structure` and `VK_KHR_deferred_host_operations`; the features
`rayTracingPipeline`, `accelerationStructure` and `bufferDeviceAddress`. App B traces with `traceRayEXT` from shaders
of their own stages; no ray query. Its queue must compute, `ComputeOperations()`: the pool of a command buffer that
traces "must support VK_QUEUE_COMPUTE_BIT operations" (`VUID-vkCmdTraceRaysKHR-commandBuffer-cmdpool`). Lesson 120
left it out and every stage passed (its run a27): the course's GPU has one family, which computes anyway. Graphics
stays on, as it is by default: no draws, but the frame blits the picture onto the target (Step 17), and the pool of a
command buffer that blits "must support VK_QUEUE_GRAPHICS_BIT operations"
(`VUID-vkCmdBlitImage-commandBuffer-cmdpool`).
@end

**Also required.** The class `Apps::Saltflat`, final, in `Source/Saltflat.hpp` and `Source/Saltflat.cpp`, `main.cpp`
only running it. No run here left the pipeline's extension or feature out: checked only by reading.

**Write** `main.cpp`, `Saltflat.hpp` and `Saltflat.cpp`.

@mine

@seen The framework and the app build. Stage 3 stops: `Shaders/floor.rchit` is not there yet, and Step 17 writes it.

## Step 16 · The flat, the cairns, and their hit records {think sim=16}

`Setup` gains a step `"scene"`: the flat and five cairns, six [[instances]] in one top level, each told where its hit
records start. The colour ray is type 0 and the shadow ray type 1 (Step 6): every trace passes sbtRecordStride 2 and
sbtRecordOffset its type.

A cairn is one bottom level of two geometries, so that its cap can run another record than its stone: the geometry
index is a term of the record formula ([Lesson 124](lesson:124#step-1), Step 1). Lesson 124's functions plan the
records ([Lesson 124](lesson:124#step-8), Step 8), here for the flat and the first two of the five cairns:

```
RayTracing::InstanceHitRequest flatRequest{1u, RayTracing::kUniqueBlock};  // the flat: 1 geometry, its own block
RayTracing::InstanceHitRequest cairnRequest{2u, 1u};                    // a cairn: 2 geometries, share key 1
RayTracing::HitRecordPlan plan = RayTracing::PlanHitRecords({flatRequest, cairnRequest, cairnRequest}, 2u);  // offsets 0, 2, 2; 6 records
uint32_t cap = RayTracing::RecordFor(plan, 1u, 1u, 0u);                // 4: offset 2, plus geometry 1 × 2, plus ray type 0
glm::mat4 flat = glm::translate(glm::mat4(1.f), {0.f, 3000.f, 0.f})
               * glm::rotate(glm::mat4(1.f), glm::radians(-2.f), glm::vec3{1.f, 0.f, 0.f});  // the flat's own space
glm::vec4 foot = flat * glm::vec4{-2.2f, 0.f, -7.f, 1.f};              // (-2.2, 2999.756, -6.996): cairn 1 on the flat
```

**The contract.** `"scene"` builds the bottom levels `flat` (one geometry) and `cairn` (the stone, then the cap). It
plans the records as the trace does for all five cairns, and keeps the plan and the hit groups of `HitGroupsFor` as
members. It builds a top level of six [[instances]]:

- the flat, `flat` times a stretch of (4000, 1, 4000)
- then the five cairns, `flat` times a move to their places, each with its `sbtOffset` from the plan.

It logs
`the hit records: the flat at 0, the cairns' cap at 4, 6 in all`; a message of `ValidateTriangles` or
`ValidateHitPlan`, or a record `MakeInstance` refuses, is an `InvalidArgument`.

@details Deeper: the three meshes, and the plan's two functions
The three meshes:

- the flat, `Common::MakePlane(1)`, a square 1 across facing up
- a stone, `Common::MakeSphere(0.6, 48, 24)` lifted by 0.6, so that it stands on y = 0
- a cap, `Common::MakeSphere(0.35, 32, 16)` lifted by 1.55, resting on the stone.

Each in two `HostBuffer`s with the usages build input read only and shader device address, described and built as in
Step 10. `ValidateHitPlan` ([Lesson 124](lesson:124#step-9), Step 9) says what is wrong with a plan. `HitGroupsFor`
([Lesson 124](lesson:124#step-10), Step 10) lists the group of every record, from a function of the instance, the
geometry and the ray type. A shadow ray's record gets the shadow group, a colour ray's the floor group for the flat and
the stone group for a cairn. The group numbers are the order Step 17 adds the groups in,
the README's: ray generation 0, the sky 1, the sun 2, the floor 3, the stone 4, the shadow 5.
@end

@figure records

@byhand
Q: Which record runs when a shadow ray meets the stone of cairn 3, instance 3?
A: 3: the block at 2, plus geometry 0 × 2, plus ray type 1.
Q: Every trace with sbtRecordStride 1?
A: The cap's colour ray reads record 2 + 1 × 1 + 0 = 3, the stone's shadow record, whose group says black: every cap comes out (0, 0, 0) (run b12).
Q: Every instance's `sbtOffset` left at 0?
A: The cairns' records are counted from the flat's: the stone is shaded as the flat and the cap as the stone, "The nearest cairn's stone is stone" fails (run b14).
Q: A block for each cairn, not one shared?
A: The plan has 22 records, and the materials are written only into instance 1's (Step 17): the farther cairns read records that hold none, and their caps come out black (run b16).

**Also required.** The flat tilted: a level flat all but hides the seams of a fixed tmin (Step 5's Deeper box). This
plan gives `ValidateHitPlan` no message, so that check is checked only by reading.

**Write** the step `"scene"`, the struct `Mesh`, the functions `Upload`, `Describe` and `BuildScene`, and the members.
In the unnamed namespace, put `kHeight`, `kTilt`, the ray types, the group numbers, the README's three materials as a
struct `Material` of two `glm::vec4`s, `colour` and `centre`, and the five cairns.

@details Need a reminder? A lambda
`[](uint32_t a, uint32_t b) { return a + b; }` is a function with no name, written where it is passed. The `[]` says
it uses none of the surrounding function's locals; it may still use constants of the namespace.
@end

@nudge
Read the record formula for a cairn's cap: which three numbers add up to 4?

@nudge
The five cairns share one block. Whose block is it, in the plan's instance order?

@mine

@seen Still stage 3. The scene is first built at Step 18, the first step whose app runs; its line, `the hit records: the flat at 0, the cairns' cap at 4, 6 in all`, is then in `Apps/132b/Output/RunApps/Saltflat.log`.

## Step 17 · The pipeline, the binding table and the trace {think sim=17}

`Setup` gains four steps, `"picture"`, `"set"`, `"pipeline"` and `"binding table"`, and the frame traces one ray a
pixel and blits the picture onto the target. Six shaders are new: `camera.rgen`, `sky.rmiss`, `sun.rmiss`,
`floor.rchit`, `stone.rchit` and `shadow.rchit`. For now the two closest hit shaders colour a [[surface]] by the sun and
the sky, with no shadow and no mirror. The table, on the limits of the course's GPU, as
[Lesson 123](lesson:123#step-8), Step 8 read them:

```
RayTracing::SbtLimits limits{32u, 16u, 32u, 16384u};                 // handle 32, its alignment 16, base 32, stride at most 16384
RayTracing::SbtLayout layout = RayTracing::PlanSbt(limits, 2u, 6u, 0u, 32u);  // records of 64: hit at 192; 576 bytes
VkDeviceSize capData = layout.hit.offset + 4u * layout.hit.stride + limits.handleSize;  // 480: the cap's material
```

32 is the bytes of a `Material`, two `vec4`s, after each handle; record 4 is the cap's (Step 16).

**The contract.** `"picture"` makes an image of the target's size, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer
source usage. `"set"` makes the README's two bindings. `"pipeline"` builds the six shaders in six groups, in the
README's order, recursion depth 3. `"binding table"` plans, fills and checks the table, writes the three materials,
and logs `the binding table: 576 bytes, 6 hit records of 64 bytes`.

@details Deeper: the pipeline, the table and the frame, call by call
The rays write a picture of the app's own, in `GENERAL`, because the target may have no storage usage: with
`--window` it is a swapchain image, made without it ([Lesson 37](lesson:37#step-16), Step 16).

The pipeline is `RtPipelineBuilder`'s ([Lesson 119](lesson:119#step-9), Step 9): `AddGeneralGroup` for the ray
generation and the two miss shaders, `AddTriangleHitGroup` for the three closest hits; the groups are numbered in the
order they are added. Recursion depth 3: a camera ray, a [[reflection]] ray from the flat, a shadow ray from what that
meets. The table is Lesson 123's:

- `QuerySbtLimits` ([Lesson 123](lesson:123#step-8), Step 8)
- `PlanSbt` with 2 miss records, the plan's 6 hit records and 32 bytes of record data
- a host-visible buffer of the [[layout]]'s size plus the base alignment with binding table and device address usage,
  its start rounded up with `AlignUp`
- every message of `ValidateSbt` an `InvalidArgument`
- `FillSbt` ([Lesson 123](lesson:123#step-11), Step 11) with the group [[handles]]
  (`vkGetRayTracingShaderGroupHandlesKHR`, through `Functions()`), raygen group 0, miss groups 1 and 2, and the hit
  groups of Step 16.

Then each colour ray's material goes into the record `RecordFor` gives: instance 0's geometry 0 for the flat,
instance 1's geometries 0 and 1 for the stone and the cap. The other cairns share instance 1's block, so one write
serves all five. `Flush`; the four regions from `StridedRegion`.

The frame:

- the picture to `GENERAL`
- the pipeline and the set bound
- `vkCmdTraceRaysKHR` with the four regions, the target's width and height, depth 1
- the picture to `TRANSFER_SRC_OPTIMAL`, the target to `TRANSFER_DST_OPTIMAL`
- a blit, nearest
- the target to `FinalLayout()`.
@end

The shaders are written as the README gives them. Every ray carries one payload, `Ray`, a colour and a depth; the
camera's ray is depth 0. `camera.rgen` is Lesson 120's pinhole ([Lesson 120](lesson:120#step-10), Step 10), its trace
sbtRecordOffset 0, sbtRecordStride 2, miss 0. A closest hit shader reads its record's `Material` as `shaderRecordEXT`.
`Lit`, a [[surface]]'s colour, is the record's colour times the sun's light on it plus the sky's. The flat's normal is
the square's up turned by its instance; a stone's is the point in the cairn's own space less the record's centre,
turned the same way, so one shader serves both stones.

@byhand
Q: The materials written into records 0, 1 and 2, as for one ray type?
A: Record 1 is the flat's shadow record and record 2 the stone's colour record: the stone reads the cap's colour, the caps none, and three checks fail (run b15).
Q: The flat's normal left as the square's up, (0, 1, 0), not turned?
A: Every ray leaves the flat at a slightly wrong angle: 75,434 pixels change, and the sun's glow in the flat [[moves]], (60, 200) is (98, 81, 78) where (119, 98, 87) is expected (run b06).
Q: How many bytes from the table's start is the stone's colour?
A: The stone is record 2: 192 + 2 × 64 + 32 = 352.

**Also required.** The groups added in the README's order: the records name groups by number, so a group added out of
order runs another shader. No run reordered them: checked only by reading.

**Write** the four steps, the frame's trace and blit, and the six shaders.

@nudge
A record is a handle and then your data. Where in record 4 does the cap's colour start?

@nudge
Which of the six groups can a shadow ray reach, and which a colour ray?

@mine

@seen Stage 3 finds `floor.rchit` and stops on both its checks: the flat sends no ray yet, and starts none by float steps, so the app does not run. The first picture is Step 18's.

## Step 18 · Shadow rays, and where they start {think sim=18}

`floor.rchit` and `stone.rchit` again: where a [[surface]] faces the sun, a shadow ray asks whether the sun reaches it,
and the sun's light counts only if it does. Every ray that leaves a [[surface]] starts from `OffsetRayOrigin` with
tmin 0, or, with the option `--ray_start tmin`, from the hit point itself with tmin 0.001.

**The maths, whole.** One function for every ray that leaves: `Trace` of a point, its normal, a direction and a ray
type. It decides the start, sends the ray with the payload at location 1, one deeper than the ray that hit here, and
returns the colour it brings back. A shadow ray brings back white from the sun's miss shader and black from the shadow
hit group, so `Lit` multiplies the sun's light by it.

Its miss index is its ray type too, as its sbtRecordOffset is (Step 16): a shadow ray runs the shadow records and the
sun's miss, 1 and 1.

Where a ray starts is Step 5's. A shadow ray is also opaque and ends on its first
hit.

A shadow ray is sent only by a ray of depth below 2, the camera's or the flat's [[reflection]] ray: the recursion depth
of 3 (Step 17) holds that.

The foot of cairn 1, `foot` of Step 16, as a point on the flat, with the flat's normal:

```
glm::vec3 n = glm::mat3(flat) * glm::vec3{0.f, 1.f, 0.f};                  // (0, 0.9994, -0.0349): the flat's normal
RayTracing::Vec3 start = RayTracing::OffsetRayOrigin({foot.x, foot.y, foot.z}, {n.x, n.y, n.z});  // y 255 steps up
float lift = start[1] - foot.y;                                             // 0.0623: 255 steps of 2^-12
uint32_t shadow = RayTracing::RecordFor(plan, 1u, 0u, 1u);                  // 3: the stone's shadow record
```

@question 255 0
**The steps.** How many float steps does the start's y move?
@hint
`int(256 n)`, with n the y of the flat's normal.
@worked
256 × 0.9994 = 255.8, and `int` drops the fraction: 255.
@end

@question 0.0623 0.0005
**The lift.** How far up is that, at a height of 3,000?
@hint
Step 5: one step there is 2^-12.
@worked
255 × 0.000244 = 0.0623. Half a step, 0.000122, is the most rounding can put the point below the flat.
@end

@question 5 0
**The record.** A shadow ray meets the cap of cairn 4, instance 4. Which record runs?
@hint
The block, plus the geometry times the stride, plus the ray type.
@worked
2 + 1 × 2 + 1 = 5: the cap's shadow record, the shadow group.
@end

**Write** in `Saltflat.cpp` the option `--ray_start` (`offset` 0, `tmin` 1, default `offset`), a push constant range of
4 bytes, `rayStart`, for the closest hit stage, and the push before the trace. In both closest hit shaders, write
`next`, the top level, the push constant block, the constants the README gives, `OffsetRayOrigin` (as App A's),
`Trace`, and `Lit` with its shadow ray. Its edge cases:

- a shadow ray only where the [[surface]] faces the sun and the ray's depth is below 2
- the start and tmin by `rayStart`
- terminate on the first hit for a shadow ray only
- `next`'s colour set to 0 before the trace
- `traceRayEXT`'s last argument the location of the payload it carries, 1, not the incoming one's 0.

@byhand
Q: The shadow rays with sbtRecordOffset 0?
A: They run the colour records and bring back a colour, not black: the nearest cairn's shadow comes out (66, 57, 60) where (50, 47, 53) is expected (run b13).
Q: The shadow rays with miss index 0, the sky's?
A: A shadow ray that reaches the sun brings back the sky's colour towards the sun instead of white: 62,180 pixels change, a little tinted, and every check passes (run b17). Checked only by reading.
Q: `--ray_start tmin` made the default?
A: Four checks fail, the far flat's seams among them, spread 0.1381 where at most 0.06 is allowed (run b01, pictured in Step 5).
Q: The hit point with tmin 0, or 0.001, and no `OffsetRayOrigin` written?
A: Stage 3 stops: "Those rays start by float steps" finds no `OpBitcast` (runs b02, b18). With the flat sending no rays at all, both of stage 3's checks fail (run b19).
Q: The offset along the normal turned round?
A: Every start lies under the flat, which goes dark: "The flat is lit at all" fails, region mean 0.1503 (run b03).
Q: Only the shadow rays from the hit point with tmin 0.001?
A: Bands of shadow across the flat in the sun: "The flat in the sun is evenly lit" fails, spread 0.0374 (run b04).
Q: The offset origin, and tmin 0.001 as well?
A: No pixel changed (run b05): the offset does the work. Tmin 0 is Lesson 129's rule.

@nudge
A shadow ray must run the shadow records and the sun's miss. Which two arguments of `traceRayEXT` say so?

@nudge
How deep is a shadow ray sent from the flat's [[reflection]] ray, and may it send another?

@mine

@seen The flat in the low sun, the cairns' long shadows across it, and no mirror yet: a dull grey to the horizon. Four checks fail, each on what the mirror will bring: the flat lit at all, region mean 0.2575 where 0.30 to 0.42 is allowed; the far flat, 0.2566 where 0.45 to 0.66; the sun's glow in the flat, (69, 64, 64); and the nearest cairn's shadow, (35, 37, 43).

## Step 19 · The flat's mirror, by Fresnel {think sim=19}

`floor.rchit` again: the flat also sends a [[reflection]] ray, a colour ray along the mirror direction. Its colour is
the lit salt and that [[reflection]] mixed by Schlick's Fresnel: a little mirror where the camera looks steeply down,
nearly all mirror where it grazes.

**The maths, whole.** v points back towards the eye: `v = -gl_WorldRayDirectionEXT`. The cosine is `max(dot(n, v), 0)`.
How much is mirror, by Schlick's approximation ([Lesson 38](lesson:38#step-2), Step 2):
F = 0.04 + 0.96 (1 - cos)^5. 0.04 is Lesson 38's F0. What is [[reflected]] is not also scattered:
`mix(diffuse, mirror, F)` takes F of the mirror and 1 - F of the lit salt ([Lesson 38](lesson:38#step-4), Step 4).
The mirror is `Trace` along `reflect(-v, n)`, a colour ray, so it starts from `OffsetRayOrigin` as the shadow rays
do: at a grazing angle, exactly where a fixed tmin fails (Step 5). Only a ray of depth 0, the camera's, sends a
[[reflection]]; a deeper ray takes the lit colour as its mirror.

Two pixels' camera rays, worked on the CPU. `nearRay` and `farRay` are the directions `camera.rgen` gives pixels
(200, 240) and (420, 110) at 512 by 256, each meeting the flat; n is the flat's normal of Step 18:

```
float cosNear = std::max(glm::dot(n, -nearRay), 0.f);        // 0.380: 22 degrees above the flat
float cosFar = std::max(glm::dot(n, -farRay), 0.f);          // 0.032: 1.8 degrees, grazing
float fNear = 0.04f + 0.96f * std::pow(1.f - cosNear, 5.f);  // 0.128: mostly the salt's own colour
float fFar = 0.04f + 0.96f * std::pow(1.f - cosFar, 5.f);    // 0.858: mostly the sky
```

Pixel (200, 240) lies in the region "Near the camera the flat is mostly its own colour" reads, (420, 110) in the one
"Far away the flat is mostly a mirror of the sky" reads.

@question 0.07 0.001
**Halfway.** F where the cosine is 0.5?
@hint
(1 - 0.5)^5 is 1/32.
@worked
0.04 + 0.96 / 32 = 0.04 + 0.03 = 0.07.
@end

@question 1 0
**The wrong way round.** F if the cosine is taken with the ray's own direction, `gl_WorldRayDirectionEXT`?
@hint
The ray comes down onto the flat. What sign has its dot product with the normal, and what does `max` make of it?
@worked
Below 0, so `max` gives 0, and F = 0.04 + 0.96 = 1: a mirror everywhere.
@end

@question 0.872 0.001
**The mix.** At the near pixel, how much of the colour is the lit salt's?
@hint
`mix(diffuse, mirror, F)` takes 1 - F of the first.
@worked
1 - 0.128 = 0.872.
@end

**Write** the mirror in `floor.rchit`'s `main`. Its edge cases:

- the cosine no lower than 0
- the [[reflection]] ray only for a ray of depth 0, the diffuse colour for a deeper one
- `reflect` of minus v, the incoming direction
- the mix with the diffuse colour first.

@byhand
Q: A share of 0.04 everywhere?
A: The far flat dull: region mean 0.2707 where 0.45 to 0.66 is allowed (run b07).
Q: A share of 1 everywhere, or Schlick with a power of 1?
A: The near flat a bright mirror: region mean 0.3934 and 0.3033 where 0.15 to 0.22 is allowed (runs b08, b09).
Q: The cosine with the ray's own direction, as the second question?
A: The same checks fail as with a share of 1 everywhere, with the same values, region mean 0.3934 among them. The same 75,839 pixels change (run b11 against b08; the two captures were not compared).
Q: `mix(mirror, diffuse, F)`?
A: Both Fresnel checks fail: near bright 0.3628, far dull 0.3079 (run b10).

@nudge
Which way does v point, and which way does the ray that arrived travel?

@nudge
A [[reflection]] ray that meets the flat again: what depth is it, and what should it send?

@mine

@seen All five stages pass, 10 of 10: the flat mirrors the evening sky, more and more of it towards the horizon, with the cairns standing in their [[reflections]].

# Run it

## Step 20 · Run it {quick}

```
RunApps.bat 132
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's [[reference]] framework in place of yours. In a window, `RunApps.bat 132a window` and
`RunApps.bat 132b window`; both finished apps ran so here, each capture checked against its spec (`renders/window.out`):

@terminal renders/window.out

Every run here was on the course's GPU, lavapipe. A GPU's lines may cover a pixel or two differently, so the seams'
check reads the mean of a square of the moon. How far App A's single-pixel checks on the terminator and the contact
shadow's rim, (105, 86), (343, 86) and (407, 132), are from changing on another GPU was not measured.

Then play. App A: `--seams none` shows the right moon as smooth as it shades; compare its terminator with the left
one's. App B: `--ray_start tmin` draws Step 5's seams across the flat.

@box At work
The two seams come from a renderer's choices, not from these apps. Coarse smooth-shaded meshes step the terminator
(Steps 3 and 4). Large coordinates with a fixed tmin give rays that find their own [[surface]] (Step 5). The
answers measured here are Hanika's shift and an offset that grows with the coordinates. Keeping coordinates small,
relative to the camera ([Lesson 129](lesson:129#step-5), Step 5), was not measured here.
@end

# Where this shows up next

- [Lesson 133](lesson:133) is the performance of tracing.
