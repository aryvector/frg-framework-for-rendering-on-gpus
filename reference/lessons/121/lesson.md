lesson: 121
title: Closest hit and any hit
emoji: ✂️
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then twelve steps over two apps, each run.

# Warm-up

One fixit from Lesson 120, about ten minutes. A colleague's camera puts the sky upside down. Before you open a hint,
say which way launch y runs, and which way world y.

@fixit 120a

# Before you start

@outcome
Two apps of yours whose hit groups decide what a ray meets and what colour it brings back, on your framework, and
`RunApps` checks both. App A is falling leaves: each leaf is a square card that is not opaque, and an any-hit shader
reads the leaf's alpha at every point a ray crosses and cuts the clear texels away, so the ray goes on to the leaves and
the sky behind; a closest-hit shader colours the leaf kept, from a mip chain read at a level worked out by hand. App B
is a golf ball on a green: a sphere of 224 triangles that looks round, because its closest-hit shader fetches the three
corners of the triangle hit and blends their normals by the hit's barycentric weights, with dimples from a normal map
in tangent space and the ball's shadow on the grass. Measured first, on the course's GPU, with a small program in plain
Vulkan: a hit group of two shaders that cuts stripes out of three arrows, and three ways to lose the stripes.

**Time:** about four hours: ten minutes of warm-up, forty of reading with measurements, then twelve steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two shaders in one hit group {background}

Lesson 117 counted the candidates a ray query hands its shader on geometry that is not opaque. A ray tracing pipeline
hands them to an **any-hit** shader instead, in the hit group with the closest hit. For each candidate it can call
`ignoreIntersectionEXT`, and the candidate is not a hit; return, and it is one; or call `terminateRayEXT`, and it is a
hit and the traversal ends. Once traversal ends, the **closest-hit** shader runs for the nearest hit kept.

An any-hit shader is not called once a candidate, nearest first. "The order in which intersections are found along a
ray, and therefore the order in which any-hit shaders are executed, is unspecified", and "This operation may be executed
multiple times for the same intersection candidate unless VK_GEOMETRY_NO_DUPLICATE_ANY_HIT_INVOCATION_BIT_KHR was
specified for the intersected geometry". So what it decides must depend on the candidate alone, never on a count or on
what an earlier call did.

@figure flow

Both read the hit's **barycentric weights**. For a triangle they "are available as a vector of 2 32-bit floating-point
values in the HitAttributeKHR storage class" (the specification, Vulkan-Docs 1.4.357, as every quotation of it on this
page): the weights of vertices 1 and 2 at the point hit;
vertex 0's is one minus both. Part 1 measures with a small program of its own, in plain Vulkan, of four shaders:

- `shader.rahit`, **the any hit**: it ignores the candidate where `fract(bary.x * 4.0) < 0.5`. `bary.x` runs from 0 on
  the edge from vertex 0 to vertex 2 to 1 at vertex 1, so that is eight bands across the triangle, each an eighth of the
  way, and the four where the fraction is below one half are cut.
- `hit.rchit`, **the closest hit**: it colours the point by the three weights, vertex 0's red, 1's green, 2's blue.
- `gen.rgen` and `sky.rmiss`: the camera and the sky of Lesson 120's program ([Lesson 120](lesson:120#step-1), Step 1,
  its `shader.rgen` and `sky.rmiss`), the camera's ray traced with `gl_RayFlagsNoneEXT` in place of
  `gl_RayFlagsOpaqueEXT`.

What the shaders share is fixed by the program's set and by one another: the frame and the scene at their bindings,
the camera ray's payload, and the hit attribute. A triangle's hit attribute is declared `hitAttributeEXT`, two floats:

```
gen.rgen      layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
              layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
              layout(location = 0) rayPayloadEXT vec3 colour;
sky.rmiss     layout(location = 0) rayPayloadInEXT vec3 colour;
hit.rchit     layout(location = 0) rayPayloadInEXT vec3 colour;
              hitAttributeEXT vec2 bary;
shader.rahit  hitAttributeEXT vec2 bary;
```

@figure weights

## Step 2 · Measured: the stripes {background}

Lesson 114's three arrows, built not opaque; Step 1's four shaders; a hit group of the closest hit and the any hit
(`renders/measure121.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`, whose last line
names the validation layer it ran under, 1.4.357; the GPU is lavapipe, llvmpipe, a software GPU, Vulkan 1.4.318):

@terminal renders/make.out 1-5

@image 121-right.png The frame, four times as large: each triangle red, green and blue at its corners, every other band cut to the sky.

123 pixels kept of the arrows' 276: the other 153 were ignored, and the rays went on to the sky behind them.

## Step 3 · Measured: three ways to lose the stripes {background}

@terminal renders/make.out 6-17

@image 121-opaqueray.png The camera's ray traced with gl_RayFlagsOpaqueEXT: no stripes. The geometry left opaque, and terminateRayEXT, gave the same 276 pixels drawn and the same sample colours.

The opaque ray flag makes every geometry opaque to that ray, and opaque geometry is never handed to an any-hit shader:
all 276 pixels drawn. The engine's `TriangleMeshDesc::opaque` is true unless set: the same. `terminateRayEXT` accepts
the candidate and ends the traversal, so every first candidate is the hit: the same 276 again. The validation layer
(1.4.357) reported no error for any of them: the program's own messenger listens for errors only, and lets each call go
on. Each is a valid way to trace, with no any-hit shader to run or one that keeps everything.

## Step 4 · Measured: the weights on the wrong vertices {background}

@terminal renders/make.out 18-21

@image 121-swapped.png The weights given to vertices 0, 1, 2 in the wrong order: every kept pixel recoloured.

`bary.x` and `bary.y` are vertex 1's and 2's; given to 0 and 1, the colours turn round, and exactly the 123 kept pixels
change. Nothing reports it: a weight is a number between 0 and 1 either way.

## Step 5 · Two apps: falling leaves, and a golf ball {background}

Steps 1 to 4 measured a hit group of two shaders with a program in plain Vulkan. Now two apps of yours each build one
on your framework, as Lesson 120's apps did: the structures with Lesson 118's `BuildBottomLevel` and `BuildTopLevel`,
the pipeline with Lesson 119's `RtPipelineBuilder`, the shader binding table laid out by hand (the framework's own
comes in Lesson 123), and a trace into an image of the app's own, blitted onto the target ([Lesson 37](lesson:37#step-16),
Step 16: a swapchain's image has no storage usage). What is new is what the hit shaders do, and for that each needs
more than the two weights: the triangle's corners. A hit shader is told **which** triangle, `gl_PrimitiveID`, and the
weights; it reads the triangle's three indices from the index buffer and their vertices from the vertex buffer itself,
both bound to the set as storage buffers, and blends what it needs by the weights.

@figure fetch

**App A, falling leaves.** Nineteen square cards, each two triangles with a leaf painted on its texture, clear around
the leaf, falling at many angles against the sky, from one just in front of the camera to three far up in the sky. The
cards' bottom level is built not opaque, and the hit group holds an any-hit shader beside the closest hit. For every
triangle a ray crosses, the any hit finds the texture coordinate at the point crossed and reads the leaf's alpha there:
below one half, it ignores the candidate, and the ray goes on through the clear corner of the card to whatever is
behind. Without it, every card is a pane of pale grey glass with a leaf printed on it. The leaf is 128 by 128 texels
with a mip chain of 8 levels, made on the CPU, each level the mean of four texels of the one before (the chain of
[Lesson 29](lesson:29#step-1), Step 1, which made it there with blits), and sampled with a linear filter
([Lesson 28](lesson:28#step-3), Step 3). A ray tracing shader has no neighbouring pixels to take derivatives from, so
the level is worked out by hand from the distance of the point crossed ([Lesson 29](lesson:29#step-7), Step 7):
magnified on the leaf in front, level -0.74; seven texels a pixel on a leaf 12 away, level 2.78
(`renders/levels.out`).

@figure level

**App B, a golf ball on the green.** A sphere of 224 triangles, 16 around and 8 from pole to pole, on a mown green,
the sun to the left, above and behind the camera. Its closest-hit shader fetches the three corners of the triangle hit
and blends their normals by the weights, so the light turns smoothly from one triangle to the next, and turns the
normal into the world with the instance's transform: the ball is tipped and turned, its own space is not the world's.
The dimples are a normal map worked out from the texture coordinate, and a normal map's normal is in **tangent
space**: the shader builds the triangle's frame T, B, N from how its position and its coordinate change along its two
edges ([Lesson 33](lesson:33#step-5), Steps 5 and 6) and turns the map's normal into the world. The green asks a shadow
ray whether the sun is seen, with a miss shader of its own at miss index 1, as Lesson 120's App A did.

@image 121-reference-a.png,121-reference-b.png The two finished apps, as `RunApps` captures them: App A, 640 by 360, and App B, 640 by 480.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every
check's verdict and the layer's first lines are in `renders/appvariants.out`). The validation layer is 1.4.357, on
lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318), heard through the framework's own messenger, which lets each call
go on. So where a run below "stopped at stage 4" on a message of the layer's, the layer reported, the app ran on to its
end, and `RunApps` failed the run on the count of errors. And "the layer said nothing" means it reported no error. A
run named a.. changes App A, b.. App B:

| Run | Lesson | The change | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 121 | terminateRayEXT in place of ignoreIntersectionEXT | stage 3 | both of its checks: no ignore, and a terminate |
| a02 | 121 | ignoreIntersectionEXT written as a call, with brackets | stage 3 | "syntax error, unexpected LEFT_PAREN, expecting SEMICOLON" |
| a03 | 121 | the card's bottom level left opaque, the engine's default | stage 5, 4 of 6 | every card a pale pane: the two clear-corner checks |
| a04 | 121 | the camera's ray traced with gl_RayFlagsOpaqueEXT | stage 5, 4 of 6 | the same panes |
| a05 | 121 | the hit group of the closest hit alone | stage 5, 4 of 6 | the same panes |
| a06 | 121 | the hit group given the any hit first and the closest hit second | stage 4, exit code 1 | the builder's own sentence: "its closest hit, stage 3, is an any-hit stage" |
| a07 | 121 | the candidate ignored where the alpha is 0.5 or more | stage 5, 2 of 6 | the leaves cut out of their panes |
| a08 | 121 | the weights given to corners 0, 1, 2 as bary.x, bary.y and the rest, in both hit shaders | stage 5, 1 of 6 | every card cut and coloured in the wrong places |
| a09 | 121 | the weights on the wrong corners in the closest hit only | stage 5, 2 of 6 | the leaves cut rightly, coloured wrongly |
| a10 | 121 | the vertex read as a std430 struct of vec3, vec3, vec2: 12 floats a vertex, the uv at 8 and 9 | stage 5, 2 of 6 | the leaves broken up |
| a11 | 121 | the card's two buffers without storage-buffer usage | stage 4 | "but descriptorType is VK_DESCRIPTOR_TYPE_STORAGE_BUFFER" |
| a12 | 121 | the set's bindings 2 to 4 for the closest-hit stage only | stage 4 | "but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR" |
| a24 | 121 | each card turned about the vertical first, then about its own normal | passes, 6 of 6 | none |
| a13 | 28 | the sampler's filter nearest | stage 5, 4 of 6 | the leaf in front blocky, and a leaf's middle |
| a14 | 31 | the leaf's descriptor written with the layout GENERAL; the image is in SHADER_READ_ONLY_OPTIMAL | stage 4 | "to be in layout VK_IMAGE_LAYOUT_GENERAL--instead, current layout is VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL" |
| a15 | 26 | the leaf left in TRANSFER_DST_OPTIMAL after its copy | stage 4 | "current layout is VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL" |
| a16 | 26 | the leaf's image without sampled usage | stage 4 | the layout "is not compatible with" the image's usage, and the image has no view |
| a17 | 29 | both hit shaders read level 0 always | stage 5, 5 of 6 | the far leaf shimmering: its region's spread |
| a18 | 29 | the level the texels a pixel itself, without log2, in both hit shaders | stage 3 | "The level is worked out by hand" |
| a19 | 29 | the level from the distance and the texels per unit, without the pixel's angle, in both hit shaders | stage 5, 3 of 6 | the far leaves, and some nearer, gone |
| a20 | 29 | only level 0 copied: the image has 8 levels, and 7 are never written | stage 5, 3 of 6 | the far leaves, and some nearer, gone |
| a21 | 29 | the image made with one level, and only level 0 copied | stage 5, 5 of 6 | the far leaf shimmering |
| a22 | 29 | the sampler takes the nearest level, not a blend of two | passes, 6 of 6 | none |
| a23 | 29 | the any hit reads the alpha at level 0; the closest hit at the level worked out | passes, 6 of 6 | none |
| b04 | 121 | gl_InstanceID in place of gl_PrimitiveID | stage 3 | "The closest hit finds the triangle it hit" |
| b01 | 121 | the triangle's own normal, the cross product of its edges, in place of the corners' blended | stage 5, 4 of 8 | every triangle a flat face |
| b02 | 121 | the weights given to corners 0, 1, 2 as bary.x, bary.y and the rest | stage 5, 3 of 8 | the light broken up along the triangles |
| b03 | 121 | the normal and the edges left in the ball's own space | stage 5, 3 of 8 | the ball lit from the wrong side |
| b05 | 121 | the vertex read as a std430 struct of vec3, vec3, vec2: 12 floats a vertex | stage 5, 2 of 8 | the ball's light and dimples scrambled |
| b06 | 121 | the blended normal not made of length 1 | passes, 8 of 8 | none |
| b07 | 121 | the ball's two buffers without storage-buffer usage | stage 4 | "but descriptorType is VK_DESCRIPTOR_TYPE_STORAGE_BUFFER" |
| b22 | 121 | the ball turned about y first, then about x | stage 5, 4 of 8 | the ball's light and dimples elsewhere |
| b24 | 121 | the custom indices the other way round: 1 for the ball, 0 for the green | stage 5, 0 of 8 | the ball coloured as grass, the green as the ball |
| b25 | 121 | the set's bindings 2 and 3, the ball's buffers, for the ray generation stage only | stage 4 | "but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_RAYGEN_BIT_KHR" |
| b08 | 33 | B = cross(N, T), never turned round | stage 5, 5 of 8 | the dimples' upper and lower walls swapped: bumps |
| b09 | 33 | B = -cross(N, T), never tested | passes, 8 of 8 | none |
| b10 | 33 | the map's normal used as the world's, without the frame | stage 5, 3 of 8 | the dimples lit as if every point faced the camera |
| b11 | 33 | T from dP/dv and the handedness from dP/du: u and v the other way round | stage 5, 7 of 8 | the low dimple's wall in the sun |
| b12 | 33 | T = dP/du made of length 1, not made square to N | passes, 8 of 8 | none |
| b13 | 33 | the map's y the other way: the dimple's normal tilted along -B | stage 5, 5 of 8 | the dimples' upper and lower walls swapped: bumps |
| b23 | 33 | B = dP/dv made of length 1, with no cross product | stage 3 | "The tangent frame's B is square to N and T" |
| b14 | 120 | the shadow ray sent to miss index 0, the sky's | stage 5, 7 of 8 | the green in the sun darker |
| b15 | 120 | sunSeen not set to 0 before the shadow ray | stage 5, 7 of 8 | the ball's shadow gone |
| b16 | 120 | the shadow miss shader leaves its payload alone | stage 5, 7 of 8 | the green in the sun in shadow |
| b17 | 120 | the shadow ray without gl_RayFlagsSkipClosestHitShaderEXT | stage 5, 7 of 8 | the ball's shadow paler |
| b18 | 120 | recursion depth 1, the camera's ray only | passes, 8 of 8 | none |
| b19 | 120 | the shadow miss's group added before the sky's, the table as it is | stage 5, 7 of 8 | the green in the sun darker |
| b20 | 120 | the top level's binding for the ray generation stage only | stage 4 | "but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_RAYGEN_BIT_KHR" |
| b21 | 120 | the miss region's size one record, not two | passes, 8 of 8 | none |

The lessons are those each mistake belongs to: this lesson's (121), and the older ones the apps use.

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught: by a check of the picture, at stage 3, or at stage 4. Eight mistakes pass, each for a reason measured and said
where the code is written: the cards turned in the other order (a24: they stand where they stood, only their slant
changes, Step 9); the sampler's nearest level (a22) and the any hit at level 0 (a23), Steps 10 and 11; the blend
not made of length 1 (b06) and T not made square to N (b12), Steps 16 and 17; B taken as minus `cross(N, T)` without
the test (b09: on this ball that sign is right wherever a check can see it, Step 17); and recursion depth 1 and the miss
region one record long (b18, b21: this GPU traced deeper and read further than it was told, Step 19, as Lesson 120
found).

@image 121-a03-card-left-opaque.png,121-a17-level-0-always.png Left: App A with the card left opaque (run a03), every card a pane. Right: both hit shaders at level 0 (run a17); the far leaves show their veins and chequer pixel by pixel, where the chain gives an even green.

@image 121-b01-flat-normal.png,121-b08-no-handedness.png Left: App B with the triangle's flat normal (run b01), every face showing. Right: B never turned round (run b08); the dimples' upper and lower walls swap, and they look like bumps.

Some of the runs that fail show this GPU's answers to what Vulkan leaves undefined, and another GPU may answer
otherwise: levels of an image never written (a20), a payload of the wrong type (b14, b17, b19) and a payload never set
(b15).

# Part 2 · Where the code goes

## Step 7 · Two apps, seven files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/121a/Source/` (new) | `main.cpp`, `Leaves.hpp`, `Leaves.cpp`, `Shaders/camera.rgen`, `Shaders/sky.rmiss`, `Shaders/leaf.rahit`, `Shaders/leaf.rchit` | 8 to 13 |
| `Apps/121b/Source/` (new) | `main.cpp`, `Ball.hpp`, `Ball.cpp`, `Shaders/camera.rgen`, `Shaders/sky.rmiss`, `Shaders/shadow.rmiss`, `Shaders/surface.rchit` | 14 to 19 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its checks; App A's also gives
`PaintLeaf`, the leaf's level 0) and `expected.spec` (the checks). Both READMEs give their shaders' declarations and
constants: the sets, bindings, payload locations and types are the contract between the shaders and the app, and
between one shader and the next, and the checks read colours made from those constants.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Neither app needs a `Cleanup`: everything it makes is an object
of the framework's, which gives back what it holds when the app is destroyed. Each app also uses two older lessons,
where it needs them:

- App A uses [Lesson 28](lesson:28) (the leaf read with linear filtering) and [Lesson 29](lesson:29) (the mip chain,
  each level the mean of four texels of the one before, every level copied; and the level worked out by hand, log2 of
  the texels a pixel covers). A texture a shader samples also owes two things to lessons older still:
  [Lesson 26](lesson:26) (the image's sampled usage, and its layout `SHADER_READ_ONLY_OPTIMAL` once the copy is done)
  and [Lesson 31](lesson:31) (the combined image sampler written into the set with the layout the image is in).
- App B uses [Lesson 33](lesson:33) (the tangent frame from the triangle's edges, T made square to N, B by the frame's
  handedness, the map's normal turned into the world) and [Lesson 120](lesson:120) (the closest hit that sends a shadow
  ray, its miss shader at miss index 1, the second record of the miss region, and recursion depth 2).

`RunApps 121` runs both apps, App A and then App B, each through the five stages; `RunApps 121a` runs only App A. Run
`RunApps.bat 121a` (Linux: `./RunApps.sh 121a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device that can trace rays {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Leaves.hpp` and `Leaves.cpp`. The class
`Apps::Leaves` makes the device Lesson 120's apps made, one that can build acceleration structures and run a ray
tracing pipeline, and each frame clears the whole target to the sky's colour at the horizon and leaves it in the layout
the framework expects. A GPU without one of the three extensions or the three features is not chosen, and a device
that cannot be made comes back from `Setup` as an error, which the framework logs before it ends the run with code 1.

@idea
1. **The same start as Lesson 120's.** The class and one line of `main`; a `DeviceFeatureSet` with
   `ComputeOperations()`, three extensions and three features, moved into `CreateDevice`
   ([Lesson 120](lesson:120#step-8), Step 8, says why each is there); a frame of one command buffer that clears the
   target and leaves it in `FinalLayout()`.
2. **A stand-in for the picture.** Until the rays draw (Step 13), the target is cleared to `kHorizon`, the sky's
   colour at the horizon, so a run has a picture to capture from the start.

@plan
1. `main.cpp`: `main` returns what `FRG::Framework::Run` (in `Framework/Run.hpp`) gives for `Apps::Leaves`.
2. `Leaves.hpp`: the class `Leaves`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`.
3. `Leaves.cpp`: the constructor passes the name `"Leaves"` and a one-line brief to `App`. In an unnamed namespace,
   `kHorizon`, a `VkClearColorValue` of `0.70f`, `0.78f`, `0.86f` and `1.f`.
4. `Setup`: return `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`; `ComputeOperations()`;
   `RequireExtension()` of `VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME`,
   `VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME` and `VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME`; `Require()` of
   `accelerationStructure`, `rayTracingPipeline` and `bufferDeviceAddress`; return `CreateDevice()` given that set,
   moved in.
5. `ExecuteIteration`: begin the frame's command buffer for one submission; the target from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with `TransitionImage()`;
   `vkCmdClearColorImage()` to `kHorizon`; the target to its `FinalLayout()`; end; return what `Submit()` returns.

@rules
the class `Apps::Leaves`, derived from `FRG::Framework::App`, in `Source/Leaves.hpp` and `Source/Leaves.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the three extensions and the three features of Lesson 120's apps | the same reasons as there ([Lesson 120](lesson:120#step-8), Step 8): without `rayTracingPipeline`, the layer (1.4.357, through the framework's messenger, which lets the call go on) reported each of the four ray tracing shaders' modules and then the pipeline, and the run failed at stage 4 on the count, 5 errors (its run a26).
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, and left in `FinalLayout()`; one `Submit` a frame | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework captures the target from its final layout. Once a frame, the header's rule (`Framework/App.hpp`): a second `Submit` is refused by `Submit` itself, `InvalidArgument`, "Frame::Submit called twice in frame N: a frame submits once", and none is reported by `ExecuteIteration`'s caller: checked only by reading it.

@checks Stage 3 first looks for `Source/Shaders/leaf.rahit`, which Step 11 writes: no check is read until then.

@hint
Your Lesson 120 App A's Step 8, with the class's name and the clear colour changed. The trap: a `DeviceFeatureSet`
cannot be copied, so make it, call its setters, then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Leaves>(argc, argv)

Leaves(): App("Leaves", "Falling leaves: ...")

Setup: return RunSteps("Setup", {
    "device": features.ComputeOperations()
                  .RequireExtension(acceleration structure, deferred
                                    host operations, ray tracing pipeline)
                  .Require(accelerationStructure, rayTracingPipeline,
                           bufferDeviceAddress)
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    TransitionImage(target, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(target, kHorizon, the whole image)
    TransitionImage(target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 11 writes.

## Step 9 · The cards: one bottom level, not opaque, nineteen leaves {think}

@job
`Leaves.hpp` and `Leaves.cpp` again: one more step of `Setup`, `"scene"`, which builds what the rays will meet. One
bottom level, the card, a square of two triangles, built **not opaque**; its vertex and index buffers kept, since the
hit shaders will read them; and one top level of the README's nineteen leaves, each the card scaled, stood up to face
the camera, turned and [[moved]]. Logged: `19 leaves: a top level of N bytes`. A buffer, a build or a record that fails
comes back from `Setup` as its error.

@idea
1. **One card, used nineteen times.** Every leaf is the same square: `Common::MakePlane(1, 1)`, 1 across in the xz
   plane, its texture coordinates 0 to 1 across it, four vertices and six indices. One bottom level holds it, and the
   top level names it nineteen times, each [[instance]] with its own transform ([Lesson 115](lesson:115), one mesh
   many times).
2. **Not opaque.** A triangle of opaque geometry is a hit the moment a ray crosses it: no any-hit shader ever sees it
   (Step 3). `TriangleMeshDesc`'s `opaque` is true unless set ([Lesson 114](lesson:114#step-8), Step 8), and
   `DescribeTriangles` gives an opaque mesh `VK_GEOMETRY_OPAQUE_BIT_KHR`. Set false, every triangle a ray crosses is a
   candidate, handed to the hit group's any hit.
3. **Buffers the shaders read too.** The build reads the card's vertices and indices by their device addresses; the
   hit shaders will read them through the set, as storage buffers (Step 13). So both buffers get a third usage,
   storage buffer, and both are members: a descriptor must name a buffer that still exists when a trace reads it.
4. **Each transform, read from the right.** The card is scaled by `kCard`, 0.5; turned 90 degrees about x, which
   takes its normal from +y to +z, to face the camera; turned by `spin` about its own normal, z; turned by `tilt`
   about y; and [[moved]] to its place. With glm, the product is written in the other order: the move first.

@plan
1. `Leaves.hpp`: a private `BuildScene()`;
   the members `vertices_` and `indices_`, each a `std::optional` of `FRG::Resources::Buffer`, and `card_` and `scene_`,
   each a `std::optional` of `FRG::RayTracing::AccelerationStructure`.
2. `Leaves.cpp`: in the unnamed namespace, `kCard`, `0.5f`; a struct `LeafDesc` of five floats, `x`, `y`, `z`, `spin`
   and `tilt`; and `kLeaves`, the README's nineteen rows, in its order. `Setup`: a second step, `"scene"`, which returns
   `BuildScene()`.
3. `BuildScene`: the mesh, `Common::MakePlane()` of `1.f` and `1u`. Two `HostBuffer()`s, of its vertices and of its
   indices, each with `VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR`,
   `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT` and `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, moved into `vertices_` and
   `indices_`; each one's `DeviceAddress()`; any failure returned.
4. A `TriangleMeshDesc` of the two addresses, the counts and the stride `sizeof()` of `Common::Vertex3D`, with
   `opaque` set to `false`; its `DescribeTriangles()`; `BuildBottomLevel()` of that one geometry, named `"card"`,
   moved into `card_`.
5. For each row of `kLeaves`: the transform, a translate to its `x`, `y` and `z`, times a turn of `tilt` degrees about
   the y axis, times a turn of `spin` degrees about the z axis, times a turn of `90.f` degrees about the x axis, times a
   scale by `kCard` (`glm::rotate()` takes radians: `glm::radians()` of each angle); an `AsInstanceDesc` of its 16
   floats and the card's `Address()`; `MakeInstance()`; if it refuses,
   return `Failed()` with `ErrorCode::InvalidArgument`; otherwise push the record.
6. `BuildTopLevel()` of the records, named `"leaves"`, moved into `scene_`; log the line with the number of leaves and
   the top level's `Size()`.

@rules
the card's `opaque` false | opaque geometry is never handed to an any-hit shader. Left at the engine's default, every card came out a pale pane with a leaf printed on it, and "Through the near card's clear corner, the sky" and "Through another card's clear corner, the leaf behind it" failed: 4 of 6 (run a03).
the two buffers with storage-buffer usage, as well as the build's two | Measured without storage-buffer usage: the layer reported each of the two writes, "but descriptorType is VK_DESCRIPTOR_TYPE_STORAGE_BUFFER" (`VUID-VkWriteDescriptorSet-descriptorType-00331`), and stage 4 stopped (run a11).
both buffers members, kept | the set names them (Step 13), and a descriptor must name a buffer that still exists when a trace reads it: checked only by reading it.
each transform: the scale, the turn about x, the spin, the tilt, then the move | the README's order. Measured with the tilt before the spin: every check passed (run a24). Each card stands where it stood and only its slant changes, and the six checks did not see it: checked only by reading it.

@checks Still stage 3: `Shaders/leaf.rahit` is Step 11's.

@hint
Lesson 120's App A built two bottom levels from meshes in `HostBuffer`s: here one, whose buffers stay. `std::span` of
one object is `std::span(&geometry, 1u)`; `std::copy_n` of `glm::value_ptr` of the matrix fills the `AsInstanceDesc`'s
transform. The trap: `TriangleMeshDesc`'s `opaque` is true until you set it, and the layer says nothing of a card left opaque (run a03).
Where things are: the two builds and `MakeInstance` come with `RayTracing/AsBuild.hpp`, `MakePlane` with
`Common/Shapes.hpp`, glm with `Common/Maths.hpp`. The line logged needs `Core/Log.hpp`; its `LogCategory()`, the
app's name, comes with `App`.

@pseudo
mesh = MakePlane(1, 1)
usage = BUILD_INPUT_READ_ONLY | DEVICE_ADDRESS | STORAGE_BUFFER
vertices_ = HostBuffer(mesh.vertices, usage, "card vertices")
indices_  = HostBuffer(mesh.indices, usage, "card indices")
desc = TriangleMeshDesc{vertex address, vertex count,
                        stride sizeof(Vertex3D), index address,
                        index count}; desc.opaque = false
card_ = BuildBottomLevel(..., {DescribeTriangles(desc)}, "card")

for l in kLeaves:
    place = translate(l.x, l.y, l.z) * rotate(radians(l.tilt), y)
            * rotate(radians(l.spin), z) * rotate(radians(90), x)
            * scale(kCard)
    record = MakeInstance({place's 16 floats, blas card_->Address()})
    none: Failed(InvalidArgument, ...); else records.push(record)
scene_ = BuildTopLevel(..., records, "leaves")
log size(kLeaves) " leaves: a top level of " scene_->Size() " bytes"

@mine

@seen Still stage 3. The scene is built when the app first runs, at Step 11.

## Step 10 · The leaf and its mip chain {think}

@job
`Leaves.hpp` and `Leaves.cpp` again: one more step of `Setup`, `"leaf"`. The leaf's texture, 128 by 128 texels, with
all 8 levels of its mip chain made on the CPU, copied into an image of the app's own and left where a shader can sample
it; and the sampler that reads it. Logged: `the leaf: 8 levels from 128 x 128, 87380 bytes`. A failure of the image,
the staging buffer or the copy comes back from `Setup` as its error.

@idea
1. **Level 0 is given.** The README's `PaintLeaf` gives each texel of level 0, in light, 0 to 1: the leaf green, its
   veins pale, and a fine chequer of light and dark texels inside it, 12 per cent either way; around it, clear texels of
   alpha 0, a pale grey. The chequer is what the mip chain must average away.
2. **Each level the mean of four.** [Lesson 29](lesson:29#step-1)'s Step 1: level k's texel (x, y) is the mean of the
   four texels (2x, 2y) to (2x + 1, 2y + 1) of level k - 1, so every level is half as wide, down to 1 by 1: 128, 64, 32,
   16, 8, 4, 2 and 1, eight levels. The mean is taken in `float` from the level before, alpha too, and each texel stored
   as four bytes only at the end.
3. **All eight levels in one copy.** The levels' bytes go one after another into one staging buffer, level 0 first:
   21,845 texels, 87,380 bytes. One `VkBufferImageCopy` a level, `MakeBufferImageCopy` given the level and its
   offset, and one `vkCmdCopyBufferToImage` of the eight, inside `ImmediateSubmit` ([Lesson 15](lesson:15#step-16),
   Step 16): the image to `TRANSFER_DST_OPTIMAL` first, then to `SHADER_READ_ONLY_OPTIMAL`, the layout a sampled image
   is read in ([Lesson 26](lesson:26#step-14), Step 14's `TransitionImage`). `ImmediateSubmit` waits, so the staging
   buffer may go when it returns.
4. **A sampler that blends.** Linear filtering, which mixes the four nearest texels of a level
   ([Lesson 28](lesson:28#step-3), Step 3), and linear between two levels; clamped at the edges. The card is clear all
   round but for the stalk's four texels at the bottom edge, and repeating would blend those into the top edge, by the
   leaf's tip.

@plan
1. `Leaves.hpp`: a private `MakeLeaf()`; the members `leaf_`,
   a `std::optional` of `FRG::Resources::Image`, and `sampler_`, of `FRG::Resources::Sampler`.
2. `Leaves.cpp`: in the unnamed namespace, the
   README's given part: `kSide`, `kLevels`, the struct `Texel` and `PaintLeaf()`. `Setup`: a third step, `"leaf"`,
   which returns `MakeLeaf()`.
3. `MakeLeaf`: a vector of `kSide` times `kSide` texels, each `PaintLeaf()` of its x and y.
4. An `ImageBuilder` of `kSide` by `kSide`, `VK_FORMAT_R8G8B8A8_UNORM`, `SetMipLevels()` of `kLevels`, usage
   `VK_IMAGE_USAGE_SAMPLED_BIT` and `VK_IMAGE_USAGE_TRANSFER_DST_BIT`, named `"leaf"`.
5. For each level from 0, its size halving each time: push `MakeBufferImageCopy()` of the builder's `Desc()`, the
   level, layer `0u`, `1u` layer and the bytes so far as the offset; append each texel as four bytes, red in the lowest,
   each channel clamped to 0 to 1, times 255 and rounded with `std::lround()`. Unless the size is 1, the next level:
   half the size, each texel the mean of its four.
6. `Build()` the image; a `HostBuffer()` of the bytes, `VK_BUFFER_USAGE_TRANSFER_SRC_BIT`, named `"staging"`.
7. `ImmediateSubmit()`: the image from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`;
   `vkCmdCopyBufferToImage()` of all the regions; the image to `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`. A failure
   returned; then the image moved into `leaf_`, and the line logged.
8. A `SamplerBuilder`: `SetFilter()` of `Resources::Filter::Linear`, `SetMipmapMode()` of
   `Resources::MipmapMode::Linear`, `SetAddressMode()` of `Resources::AddressMode::ClampToEdge`, named `"leaf"`,
   built and moved into `sampler_`.

@rules
== The chain
every level the mean of four texels of the one before, all 8 made and copied | "A far leaf is there" and "A far leaf, read from a coarse level" read the leaf 12 away, at level 2.78. Measured with only level 0 copied, the image still of 8 levels: the 7 never written read here as if dark and clear, judging by the colours that came out (no run read those levels back; memory never written has no defined contents, and another GPU may give anything). The far leaf, read at 2.78, was cut away and its region came out sky, mean brightness 0.8647; a nearer leaf, the one "A leaf's middle" reads, at level 0.33 (`renders/levels.out`), between levels 0 and 1, came out darker, rgb(88, 135, 46) for rgb(113, 163, 61): 3 of 6 (run a20). 
the image `SetMipLevels()` of 8, its view every level | an image of one level has nothing coarser to read: textureLod clamps the level to what the view holds. Measured with an image of one level, only level 0 copied: every leaf read from level 0, and the far leaf shimmered, its region's spread 0.0800, where the chain gives 0.0218 (`renders/regions.out`): 5 of 6 (run a21).
== The image, read by a shader
usage sampled, as well as transfer destination | Measured without it: the layer reported the copy's second barrier, "newLayout (VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) is not compatible with VkImage ...[leaf] usage flags VK_IMAGE_USAGE_2_TRANSFER_DST_BIT_KHR"; an image made only for copies has no view (`Resources/Image.hpp`), so the set was written "imageView is VK_NULL_HANDLE", and the trace read a descriptor of no view; stage 4 stopped (run a16).
the image in `SHADER_READ_ONLY_OPTIMAL` after the copies | Measured with that barrier left out, at the submit the layer reported "current layout is VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL", once for each of the 8 levels: 8 errors, and stage 4 stopped (run a15). Left out of `ImmediateSubmit`, the barrier has no other place: the frames never move the leaf.
== The sampler
linear filtering | "The near leaf, magnified smoothly" reads the leaf in front at level -0.74, a texel covering 1.7 pixels: linear filtering blends the chequer's neighbours. With the filter nearest: the region's spread 0.0220, three times the reference's 0.0073 (`renders/regions.out`), and "A leaf's middle" moved too: 4 of 6 (run a13).
linear between levels | Measured with the sampler taking the nearest level in place of a blend of two: every check passed (run a22). Checked only by reading it.

@checks Still stage 3.

@hint
Lesson 105's App B made a mip chain of grass the same way: `MakeBufferImageCopy(builder.Desc(), level, 0, 1, offset)`
before the level's bytes are appended, so the offset is where they will start. A level of size s has s times s texels;
the next has half of that across, and its texel (x, y) reads texels (2x, 2y), (2x + 1, 2y), (2x, 2y + 1) and
(2x + 1, 2y + 1) of the level before. The trap: `vkCmdCopyBufferToImage` takes the number of regions; give it all 8.
Where things are: `MakeBufferImageCopy` in `Resources/ImageView.hpp`, `SamplerBuilder` in `Resources/Sampler.hpp`;
`std::lround` rounds to the nearest whole number.

@pseudo
level = PaintLeaf of every (x, y), kSide x kSide
builder = ImageBuilder(kSide x kSide, R8G8B8A8_UNORM, kLevels levels,
                       SAMPLED | TRANSFER_DST, "leaf")
for k in 0 to kLevels - 1, size = kSide, halved each time:
    regions.push(MakeBufferImageCopy(builder.Desc(), k, 0, 1,
                                     bytes so far))
    bytes.append(each texel: r | g << 8 | b << 16 | a << 24,
                 each round(clamp(c, 0, 1) * 255))
    if size == 1: stop
    next(x, y) = mean of level(2x, 2y), (2x+1, 2y), (2x, 2y+1),
                 (2x+1, 2y+1), channel by channel
image = builder.Build(); staging = HostBuffer(bytes, TRANSFER_SRC)
ImmediateSubmit(cb: TransitionImage(UNDEFINED -> TRANSFER_DST)
                    vkCmdCopyBufferToImage(staging, image, all regions)
                    TransitionImage(TRANSFER_DST -> SHADER_READ_ONLY))
leaf_ = image; log "the leaf: 8 levels from 128 x 128, N bytes"
sampler_ = SamplerBuilder(Linear, mipmaps Linear, ClampToEdge)

@mine

@seen Still stage 3. The leaf is first made when the app first runs, at Step 11.

## Step 11 · The any hit: the clear texels cut away {think}

@job
`Shaders/leaf.rahit`, new: the any-hit shader. It runs for a candidate, a triangle of a card that a ray crosses, and
decides whether it is a hit. It finds the texture coordinate at the point crossed from the triangle's three corners and
the hit's weights, works out the level of the leaf's mip chain one pixel needs at that distance, and reads the leaf's
alpha there: below 0.5, it ignores the intersection, so the ray goes on behind; otherwise it does nothing, and the
candidate is a hit. Its declarations and constants are the README's. `RunApps` checks it from now on, and runs the app.

@idea
1. **Yes or no, from the candidate alone.** The traversal hands the any hit each candidate in no fixed order, perhaps
   more than once (Step 1). The leaf's alpha at the point crossed is the same every time, so the decision is too.
   `ignoreIntersectionEXT` is the only call that cuts: returning keeps the candidate and the traversal goes on, and
   `terminateRayEXT` keeps it and ends the traversal at once, so the candidate found first, not the nearest, would win
   (the figure).
2. **Which triangle, then its corners.** The shader is told `gl_PrimitiveID`, the triangle's number in the card's
   geometry, 0 or 1, and `bary`. Corner k's index is `indices[3 gl_PrimitiveID + k]`; each vertex is a
   `Common::Vertex3D`, 8 floats, and its texture coordinate is the seventh and eighth. The coordinate at the point
   crossed is the three corners' blended by the weights, corner 0's being what is left (Step 5's figure).
3. **The level by hand.** In a fragment shader the level comes from how fast the coordinate changes from one pixel to
   the next ([Lesson 29](lesson:29#step-2), Step 2), and `texture()` works it out from derivatives. A ray tracing shader
   has no neighbouring pixels, so `textureLod` is given the level ([Lesson 29](lesson:29#step-7), Step 7). One pixel
   covers an angle of 2 `kTanHalf` over the picture's height, 0.00222 radians; at the distance of the point crossed,
   `gl_HitTEXT`, that is `gl_HitTEXT` times the angle across, and a card has 256 texels a unit (128 across 0.5). The
   level is log2 of the texels one pixel covers: one level each time they double. The cards face the camera nearly
   enough for their slant to be left out.
4. **Ignored is not gone.** An ignored candidate is as if the triangle were not there for this ray: the traversal goes
   on to the triangles behind, the other cards and, if none is kept, the miss shader.

@figure flow

@plan
1. `leaf.rahit`: GLSL version 460 and the extension `GL_EXT_ray_tracing`, required; the README's declarations, the
   leaf at binding 2, the vertices and the indices at bindings 3 and 4, the hit attribute `bary`; `kTanHalf` and
   `kTexelsPerUnit`.
2. A function `CornerUv()`, given a corner, 0 to 2: `at`, the index at 3 times `gl_PrimitiveID`, as a `uint`, plus the
   corner, times `8u`; return the floats at `at` plus `6u` and plus `7u` as a `vec2`.
3. `main`: `uv`, `CornerUv()` of `0u` times one less `bary.x` less `bary.y`, plus that of `1u` times `bary.x`, plus that
   of `2u` times `bary.y`.
4. `pixel`, `2.0` times `kTanHalf` over the launch height, `gl_LaunchSizeEXT.y` as a float; `level`, the `log2()` of
   `gl_HitTEXT` times `pixel` times `kTexelsPerUnit`.
5. If the alpha of `textureLod()` of the leaf at `uv` and `level` is below `0.5`, `ignoreIntersectionEXT`.

@rules
== The decision
`ignoreIntersectionEXT` where the alpha is below 0.5, and nothing otherwise | stage 3's "The any hit ignores the clear texels" looks for `OpIgnoreIntersectionKHR`, which this statement compiles to. The other way round, ignored where the alpha is 0.5 or more: every card came out a pane with a leaf-shaped hole, and 4 checks failed, 2 of 6 (run a07).
never `terminateRayEXT` | stage 3's "And never ends the ray" fails on `OpTerminateRayKHR`. In place of the ignore, the shader failed both of those checks and stage 3 stopped (run a01).
`ignoreIntersectionEXT` written as a statement, without brackets | written as a call, the compiler stopped: "syntax error, unexpected LEFT_PAREN, expecting SEMICOLON" (the compiler run by hand, `renders/glsl.out`), at stage 3 (run a02).
`#version 460` with `GL_EXT_ray_tracing` | the compiler refuses a ray tracing shader below 460 ([Lesson 120](lesson:120#step-10), Step 10, its run a28).
== The coordinate
corner k at `indices[3 gl_PrimitiveID + k]`, the uv at floats 6 and 7 of 8 | a `Common::Vertex3D` is 32 bytes, three floats of position, three of normal, two of uv, read as a plain array of floats. Read as a `std430` struct of a `vec3`, a `vec3` and a `vec2`, whose second `vec3` starts at 16 bytes, not 12 ([Lesson 88](lesson:88#step-2), Step 2), and whose size rounds up to 48: 12 floats a vertex, the uv at 8 and 9. The leaves came out broken, 2 of 6 (run a10).
the weights: corner 0 one less `bary.x` less `bary.y`, corner 1 `bary.x`, corner 2 `bary.y` | Step 4's rule, measured again here. Given to corners 0, 1 and 2 as `bary.x`, `bary.y` and the rest, in both hit shaders: every card was cut and coloured in the wrong places, 1 of 6 (run a08).
== The level
`log2()` of `gl_HitTEXT` times the pixel's angle times `kTexelsPerUnit` | stage 3's "The level is worked out by hand" looks for `GLSL.Log2`: without the log2, the level the texels themselves, stage 3 stopped there (run a18). Without the pixel's angle, the level from the distance and the texels per unit alone, 8.8 levels too coarse: the leaves were read from their smallest levels, whose mean alpha is below one half, and the leaves the checks read were cut away, 3 of 6 (run a19).
the level in the any hit as in the closest hit | Measured with the any hit at level 0 and the closest hit at the level worked out: every check passed (run a23): checked only by reading it. Read both at the same level, so that what the any hit keeps is what the closest hit colours.

@checks Two of these pass on a picture of one colour, the cleared target: "The near leaf, magnified smoothly" and "A far leaf, read from a coarse level: no shimmer". They mean something from Step 13, when the rays draw.

@hint
`ignoreIntersectionEXT` is a statement, like `return`, not a function. `gl_PrimitiveID` is an `int`: make it a `uint`
before it meets the `uint` indices. `textureLod(leaf, uv, level)` returns a `vec4`; its `.a` is the alpha. The trap:
`bary.x` is corner 1's weight, not corner 0's.

@pseudo
vec2 CornerUv(uint corner):
    at = indices[3u * uint(gl_PrimitiveID) + corner] * 8u
    return vec2(vertices[at + 6u], vertices[at + 7u])

main:
    uv = CornerUv(0) * (1 - bary.x - bary.y) + CornerUv(1) * bary.x
         + CornerUv(2) * bary.y
    pixel = 2 * kTanHalf / float(gl_LaunchSizeEXT.y)
    level = log2(gl_HitTEXT * pixel * kTexelsPerUnit)
    if textureLod(leaf, uv, level).a < 0.5: ignoreIntersectionEXT

@mine

@seen Stage 3 passes: the any hit ignores, never terminates, and works its level out with log2. The app runs for the
first time, and still clears the target to the horizon's colour, so every check of the picture reads that one colour.
Two of them pass on it: a picture of one colour has no spread at all, so both regions read as even as the reference's.
"A far leaf is there" is what keeps a blank picture from passing them.

## Step 12 · The camera, the sky and the closest hit {think}

@job
Three shaders, new, in `Source/Shaders/`: `camera.rgen`, Lesson 120's camera, from the origin, with the flag and the
greatest distance changed; `sky.rmiss`, miss index 0, the sky; and `leaf.rchit`, the closest-hit shader, which colours the nearest leaf the any hit kept with the
leaf's own colour at the point hit, at the level the any hit worked out. Their declarations and constants are the
README's. Nothing loads them until Step 13 builds the pipeline.

@idea
1. **The camera, without the opaque flag.** One ray through the centre of each pixel, y turned over, as Lesson 120's
   camera ([Lesson 120](lesson:120#step-10), Step 10), from the origin, and every channel stored through the sRGB curve
   ([Lesson 120](lesson:120#step-12), Step 12). The one change that matters: the trace's flags are
   `gl_RayFlagsNoneEXT`. A ray's flags can overrule the geometry's: `gl_RayFlagsOpaqueEXT` makes every triangle opaque to that ray, and an opaque triangle
   never reaches an any-hit shader (Step 3).
2. **The sky.** Where a ray meets nothing, or only clear texels, the miss shader colours it: from `kHorizon` to
   `kZenith` by how high the ray points.
3. **The closest hit runs once, for the nearest hit kept.** By the time it runs, the any hit has ignored every clear
   candidate, so the point hit is on a leaf. It finds the same coordinate and the same level as the any hit, by the same
   two pieces of arithmetic, and reads the leaf's colour there: the leaf near the camera at level -0.74, magnified, the
   leaf 12 away at 2.78, between levels 2 and 3, where the chequer is averaged away and the veins nearly so.

@plan
1. `camera.rgen`: Lesson 120 App A's camera, with `kEye` at the origin and the trace's flags `gl_RayFlagsNoneEXT`,
   greatest distance `100.0`; the README's two bindings, its payload and its constants; the store through `Encode()`.
2. `sky.rmiss`: the same version and extension; the incoming payload `colour` at location 0; `kHorizon` and
   `kZenith`. Its `main`: `up`, `2.0` times the y of the normalised `gl_WorldRayDirectionEXT`, plus `0.4`, clamped to
   `0.0` and `1.0`; `colour`, the `mix()` of `kHorizon` and `kZenith` by `up`.
3. `leaf.rchit`: the same version and extension; the README's declarations, the incoming payload `colour` at location 0
   among them, and its two constants; `CornerUv()` as the any hit's.
4. Its `main`: `uv` and `level` as the any hit's; `colour`, the `rgb` of `textureLod()` of the leaf at `uv` and `level`.

@rules
the camera's trace with `gl_RayFlagsNoneEXT` | with `gl_RayFlagsOpaqueEXT`, every card came out a pane: 4 of 6, the two clear-corner checks failing (run a04), as Step 3 measured.
`leaf.rchit`'s coordinate and level as the any hit's | The weights on the wrong corners in the closest hit only: the leaves were cut in the right places and coloured from the wrong texels, pale grey where those were clear, 2 of 6 (run a09). Both at level 0 always: the far leaf shimmered, its region's spread 0.0800, almost four times the reference's 0.0218 (`renders/regions.out`), 5 of 6 (run a17).
the colour the leaf's, at the point hit | "A leaf's middle, from its own texel" reads a leaf's texel there.

@checks

@hint
Copy your Lesson 120 App A camera: three things change, the eye, the flag and the greatest distance. The closest hit's
`CornerUv` and its two lines of level are the any hit's, word for word: each shader of the README stands on its own,
so they are written twice. The incoming payload is a variable the shader writes, not a value it returns.

@pseudo
camera.rgen: Lesson 120's, kEye = (0, 0, 0),
    traceRayEXT(scene, gl_RayFlagsNoneEXT, 0xFF, 0, 1, 0, kEye, 0.001,
                direction, 100.0, 0)

sky.rmiss:
    up = clamp(normalize(world ray direction).y * 2.0 + 0.4, 0.0, 1.0)
    colour = mix(kHorizon, kZenith, up)

leaf.rchit:
    uv and level: as leaf.rahit's
    colour = textureLod(leaf, uv, level).rgb

@mine

@seen Nothing has changed: the pipeline that loads the three is Step 13's.

## Step 13 · The set, the pipeline, the binding table and the trace {think}

@job
`Leaves.hpp` and `Leaves.cpp` again: four more steps of `Setup`, and a frame that traces. `"picture"` makes the image
the rays write; `"set"` its set, now of five bindings, three of them for the two hit shaders; `"pipeline"` the ray
tracing pipeline of four stages and three groups, the third **a hit group of two shaders**; `"binding table"` the
table of three records. Each frame then traces one ray for each pixel and blits the picture onto the target. Logged:
`the binding table: 96 bytes, the miss record at 32, the hit record at 64`, with this GPU's numbers.

@idea
1. **The picture, the trace and the blit: Lesson 120's.** An image of the target's size, `R8G8B8A8_UNORM`, with
   storage usage, written in `GENERAL`, then blitted onto the target ([Lesson 120](lesson:120#step-11), Step 11).
2. **The set: what each shader names.** Binding 0 the picture and binding 1 the top level, for the ray generation
   stage; binding 2 the leaf, a combined image sampler in `SHADER_READ_ONLY_OPTIMAL`, and bindings 3 and 4 the card's
   vertices and indices, storage buffers: these three for the any-hit and the closest-hit stages, since both read
   them. A binding is visible only to the stages its [[layout]] names.
3. **One hit group, two shaders.** `AddTriangleHitGroup` takes the closest hit first and the any hit second
   ([Lesson 119](lesson:119#step-9), Step 9). Both stages are part of one group, one record of the table: the record
   the ray finds is the hit group, and the any hit and the closest hit come with it.
4. **One record a region.** Three groups, three regions, each one record long: ray generation, miss and hit. Each
   region a whole number of base alignments, 32 bytes here, so each starts on one when the first does; the table
   [[moved]] up to the first multiple of 32 in its buffer, as Lesson 120's.
5. **Recursion depth 1.** Only the camera traces; no hit shader traces again.

@plan
1. `Leaves.hpp`: four private functions,
   `MakePicture()`, `MakeSet()`, `MakePipeline()` and `MakeTable()`; the members `picture_`, `setLayout_`, `sets_`,
   `set_`, `pipeline_`, `table_`, and four `VkStridedDeviceAddressRegionKHR`, all zero.
2. `Leaves.cpp`: in the unnamed namespace, the group
   numbers `kRaygenGroup`, `0u`, `kSkyGroup`, `1u`, `kHitGroup`, `2u`, and `kGroups`, `3u`. `Setup`: the steps
   `"picture"`, `"set"`, `"pipeline"` and `"binding table"`, in that order, after the leaf's.
3. `MakePicture`: Lesson 120 App A's.
4. `MakeSet`: `hits`, `VK_SHADER_STAGE_ANY_HIT_BIT_KHR` and `VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR`. A [[layout]] of binding
   `0`, `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, and `1`, `VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR`, each for
   `VK_SHADER_STAGE_RAYGEN_BIT_KHR`; `2`, `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER`, and `3` and `4`,
   `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`, each for `hits`.
5. An allocator of one set holding one storage image, one acceleration structure, one combined image sampler and two
   storage buffers; the set; `WriteImage()` of the picture in `VK_IMAGE_LAYOUT_GENERAL`,
   `WriteAccelerationStructure()` of the top level, `WriteImage()` of the leaf's view and the sampler in
   `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`, `WriteBuffer()` of each of the two buffers, whole, as
   `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`; `Update()`.
6. `MakePipeline`: an `RtPipelineBuilder`; `AddShader()` of `ShaderPath()` of `Shaders/camera.rgen`,
   `Shaders/sky.rmiss`, `Shaders/leaf.rchit` and `Shaders/leaf.rahit`; `AddGeneralGroup()` of the camera, then of the
   sky; `AddTriangleHitGroup()` of the closest hit and the any hit, in that order; `SetMaxRecursionDepth()` of `1u`,
   `AddDescriptorSetLayout()`, `Build()`, moved into `pipeline_`.
7. `MakeTable`: the device's `VkPhysicalDeviceRayTracingPipelinePropertiesKHR`; `stride`, the handle size rounded up to
   the handle alignment with `AlignUp()`; `region`, the stride rounded up to the base alignment; the miss record at
   `region`, the hit record at twice it, `3u` regions in all. The [[handles]] of the `kGroups` groups; the buffer, `region`
   times three plus the base alignment, as Lesson 120's; each group's handle copied to its record; `Flush()`.
8. The regions: ray generation, `start`, `region`, `region`; miss, `start` plus `region`, `stride`, `stride`; hit,
   `start` plus twice `region`, `stride`, `stride`. Log the line.
9. `ExecuteIteration`, in place of the clear: Lesson 120 App A's frame, the trace and the blit.

@rules
== The hit group
`AddTriangleHitGroup()` of the closest hit, then the any hit | Without the any hit, the group of the closest hit alone: every card came out a pane, 4 of 6 (run a05). The other way round, the any hit first: `Build` refused, "group 2: its closest hit, stage 3, is an any-hit stage" and "group 2: its any hit, stage 2, is a closest-hit stage", and `Setup` failed at its pipeline step, exit code 1 (run a06).
the set's bindings 2 to 4 for the any-hit and the closest-hit stages | For the closest-hit stage only: the layer reported, for each of the three, "uses descriptor [Set 0, Binding 4, variable "Indices"] (VK_DESCRIPTOR_TYPE_STORAGE_BUFFER) but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR" (`VUID-VkRayTracingPipelineCreateInfoKHR-layout-07988`), and stage 4 stopped (run a12).
the leaf's descriptor in `SHADER_READ_ONLY_OPTIMAL`, the layout the image is in | Written as `GENERAL`: at the submit the layer reported, once for each of the 8 levels, "expects VkImage ...[leaf] ... to be in layout VK_IMAGE_LAYOUT_GENERAL--instead, current layout is VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL" (it named the rule `VUID-vkCmdDraw-None-09600`; 1.4.357 has the same rule for this command as `VUID-vkCmdTraceRaysKHR-None-09600`): 8 errors, and stage 4 stopped (run a14).
recursion depth 1 | no shader here traces from inside a trace: checked only by reading it.
== The table
one record a region, each region the stride rounded up to the base alignment, the table at a multiple of it | `VUID-vkCmdTraceRaysKHR-pRayGenShaderBindingTable-03682`, `-pMissShaderBindingTable-03685`, `-pHitShaderBindingTable-03689`; the ray generation region's size its stride, `VUID-vkCmdTraceRaysKHR-size-04023` ([Lesson 120](lesson:120#step-11), Step 11). The camera's miss index 0 and record offset 0 both find the first, and only, record of their region.

@checks

@hint
Lesson 120 App A's Step 11, with five bindings in place of two; one miss record, as there. A combined image
sampler is written with `WriteImage` given the view, the sampler and the layout; a storage buffer with `WriteBuffer`
given the buffer, `0u`, `VK_WHOLE_SIZE` and its type. The trap: `AddTriangleHitGroup(cut, colour)` compiles, and makes
the any hit the closest hit; `Build` refuses it (run a06). Where things are: `DescriptorSetLayoutBuilder`,
`DescriptorAllocatorBuilder` and `DescriptorWriter` in `Descriptors/DescriptorSetLayout.hpp`, `Pipeline` in
`Pipelines/Pipeline.hpp`, `RtPipelineBuilder` in `RayTracing/RtPipelineBuilder.hpp`.

@pseudo
MakeSet:
    hits = ANY_HIT | CLOSEST_HIT
    layout: 0 STORAGE_IMAGE RAYGEN; 1 ACCELERATION_STRUCTURE RAYGEN;
            2 COMBINED_IMAGE_SAMPLER hits; 3, 4 STORAGE_BUFFER hits
    allocator: 1 set; 1 each, 2 storage buffers; set_ = Allocate
    WriteImage(0, picture, GENERAL, STORAGE_IMAGE)
    WriteAccelerationStructure(1, scene_)
    WriteImage(2, leaf view, sampler, SHADER_READ_ONLY_OPTIMAL)
    WriteBuffer(3, vertices_, 0, WHOLE, STORAGE_BUFFER); (4, indices_)

MakePipeline:
    camera, sky, colour, cut = AddShader(camera.rgen, sky.rmiss,
                                         leaf.rchit, leaf.rahit)
    AddGeneralGroup(camera); AddGeneralGroup(sky)
    AddTriangleHitGroup(colour, cut)
    SetMaxRecursionDepth(1).AddDescriptorSetLayout(...).Build()

MakeTable:
    stride = AlignUp(handle size, handle alignment)
    region = AlignUp(stride, base)
    table: 3 * region + base bytes; start = AlignUp(address, base)
    copy group k's handle to start + k * region, for k = 0, 1, 2
    raygen {start, region, region}
    miss {start + region, stride, stride}
    hit {start + 2 * region, stride, stride}

@mine

@seen

## Step 14 · App B: the app, and a device that can trace rays {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Ball.hpp` and `Ball.cpp`. The class
`Apps::Ball` makes App A's device, and each frame clears the target to the sky's colour at the horizon,
`0.62f`, `0.72f`, `0.84f`, as App A's did at Step 8.

@idea
1. **App A's start, renamed.** The same class shape, the same `"device"` step, the same frame of one clear. Only the
   names and the colour differ.

@plan
1. `main.cpp`, `Ball.hpp` and `Ball.cpp` as App A's at Step 8, with `Leaves` renamed `Ball`, the name `"Ball"`, and
   `kHorizon` of `0.62f`, `0.72f`, `0.84f` and `1.f`.

@rules
the class `Apps::Ball`, in `Source/Ball.hpp` and `Source/Ball.cpp`; `main.cpp` only runs it | the README asks for these names; `RunApps` builds every `.cpp` of `Source/`.
the device and the frame of App A's Step 8 | the same reasons as there.

@checks Stage 3 first looks for `Source/Shaders/surface.rchit`, which Step 16 writes.

@hint
Copy App A's three files as they stood after Step 8, and rename.

@pseudo
main(argc, argv): return Run<Apps::Ball>(argc, argv)
Ball(): App("Ball", "A golf ball on the green: ...")
Setup: the "device" step of App A
ExecuteIteration: App A's at Step 8, clear to kHorizon

@mine

@seen The framework and the app build. Stage 3 needs `Shaders/surface.rchit`, Step 16's.

## Step 15 · The ball and the green {think}

@job
`Ball.hpp` and `Ball.cpp` again: the `"scene"` step of `Setup`. Two bottom levels, the ball, `Common::MakeSphere(1,
16, 8)`, and the green, `Common::MakePlane(1, 1)`; the ball's vertex and index buffers kept, since its closest-hit
shader will read them; one top level of two [[instances]], the ball tipped, turned and stood on the green with custom
index 0, the green 200 across with custom index 1. Logged: `the ball, 224 triangles, on the green: a top level of N
bytes`.

@idea
1. **Few triangles, on purpose.** 16 slices around and 8 stacks from pole to pole: 16 times 8 squares of two triangles each, less the
   16 at each pole that would have no area: 256 less 32, 224 triangles. Each triangle is flat; only its corners lie on the sphere, and
   each corner carries the sphere's own normal there. The closest-hit shader will blend those (Step 16).
2. **One function for both meshes.** As Lesson 120's App A: a lambda given a mesh, a name, two buffers to fill and the
   structure, the buffers with the build's two usages and storage buffer. The ball's buffers are members; the green's
   are local and go when `BuildScene` returns, since no shader reads them.
3. **The ball's own space is not the world's.** Its transform turns it 30 degrees about x, then 20 about y, then [[moves]]
   it to (0, 1, -4.5), so it stands on the green. A normal from its vertex buffer is in the ball's space; the closest
   hit must turn it into the world (Step 16).
4. **Which [[surface]], by custom index.** One closest-hit shader colours both: 0 the ball, 1 the green, read as
   `gl_InstanceCustomIndexEXT` ([Lesson 120](lesson:120#step-10), Step 10, did the same for its materials).

@plan
1. `Ball.hpp`: a private `BuildScene()`;
   the members `ballVertices_` and `ballIndices_`, each a `std::optional` of `FRG::Resources::Buffer`, and `ball_`,
   `green_` and `scene_`, each a `std::optional` of `FRG::RayTracing::AccelerationStructure`.
2. `Ball.cpp`: in the unnamed namespace, `kBall`, `0u`, and `kGreen`, `1u`. `Setup`: the step `"scene"`.
3. `BuildScene`: a lambda, `bottom`, given a mesh, a name, two optional buffers and the structure to fill: the two
   `HostBuffer()`s with `VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR`,
   `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT` and `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, moved into the two buffers;
   their addresses; a `TriangleMeshDesc`, left opaque; `BuildBottomLevel()`, moved into the structure.
4. Call it for `Common::MakeSphere()` of `1.f`, `16u` and `8u`, into `ballVertices_`, `ballIndices_` and `ball_`;
   then for `Common::MakePlane()` of `1.f` and `1u`, into two local optional buffers and `green_`.
5. A lambda `add`, as Lesson 120 App A's, given a transform, a custom index and a structure. The ball: a translate to
   `0.f`, `1.f`, `-4.5f`, times a turn of `20.f` degrees about y, times a turn of `30.f` degrees about x
   (`glm::rotate()` takes radians: `glm::radians()` of each angle); `kBall`. The green: a scale by `200.f`; `kGreen`.
6. `BuildTopLevel()`, named `"green"`, moved into `scene_`; log the line with the sphere's index count over 3 and the
   top level's `Size()`.

@rules
the ball's two buffers with storage-buffer usage, and kept as members | Measured without storage-buffer usage: the layer reported both writes, "but descriptorType is VK_DESCRIPTOR_TYPE_STORAGE_BUFFER" (`VUID-VkWriteDescriptorSet-descriptorType-00331`), and stage 4 stopped (run b07). A buffer a descriptor names must still exist when a trace reads it: checked only by reading it.
the ball's transform: the turn about x, then about y, then the move | the checks read the ball's light where these turns put its dimples and its normals. Measured with the two turns the other way round, about y first: four checks failed, 4 of 8 (run b22).
the custom indices 0 for the ball and 1 for the green | the closest-hit shader picks the [[surface]] by them. Measured the other way round, in the finished app: the ball came out grass, rgb(96, 150, 70), the green near white, rgb(250, 249, 241), and every check of the picture failed, 0 of 8 (run b24).

@checks Still stage 3.

@hint
Lesson 120's App A had the same two lambdas; here `bottom` also takes the two buffers to fill, so that the ball's can be
members and the green's locals. `std::optional<Resources::Buffer> greenVertices, greenIndices;` are the locals.
The headers are App A's at Step 9; `MakeSphere` is beside `MakePlane` in `Common/Shapes.hpp`.

@pseudo
bottom(mesh, name, vertices, indices, out):
    usage = BUILD_INPUT_READ_ONLY | DEVICE_ADDRESS | STORAGE_BUFFER
    vertices = HostBuffer(mesh.vertices, usage)
    indices = HostBuffer(mesh.indices, usage)
    desc = TriangleMeshDesc{addresses, counts, stride sizeof(Vertex3D)}
    return BuildBottomLevel(..., {DescribeTriangles(desc)}, name)
               .MoveInto(out)
sphere = MakeSphere(1, 16, 8)
bottom(sphere, "ball", ballVertices_, ballIndices_, ball_)
bottom(MakePlane(1, 1), "green", greenVertices, greenIndices, green_)
add(translate(0, 1, -4.5) * rotate(radians(20), y)
    * rotate(radians(30), x), kBall, ball_)
add(scale(200), kGreen, green_)
scene_ = BuildTopLevel(..., records, "green")
log "the ball, " sphere.indices.size() / 3 " triangles, ..."

@mine

@seen Still stage 3.

## Step 16 · The camera, the sky, and normals from barycentrics {think}

@job
Three shaders, new, in `Source/Shaders/`: `camera.rgen`, App A's camera from 1.2 above the green, the opaque flag
back, since nothing here needs an any hit; `sky.rmiss`, the sky; and `surface.rchit`, the closest-hit shader. For the
green it gives the grass's colour, mown in stripes, lit by the sky and the sun everywhere for now (the shadows are Step
19's). For the ball it fetches the three corners of the triangle hit, blends their normals by the hit's weights, turns
the normal into the world, and lights the ball by it. Nothing loads them until Step 18; `RunApps` checks
`surface.rchit`'s methods from now on.

@idea
1. **Which triangle, then its corners.** As App A's any hit (Step 11): corner k is vertex `indices[3 gl_PrimitiveID +
   k]`, and its 8 floats are its position, its normal and its uv. A small struct, `Corner`, and a function, `Fetch`,
   read one corner whole.
2. **The weights, again.** `w` = (1 - `bary.x` - `bary.y`, `bary.x`, `bary.y`), corners 0, 1 and 2. The normal at the
   point hit is the corners' normals blended by `w`, then made of length 1: a blend of unit vectors is a little
   shorter than 1 between them.
3. **Why it looks round.** Each corner's normal is the sphere's at that corner. Blended, the normal turns smoothly
   across a triangle and arrives at the next triangle's edge as that triangle's own blend: the light has no edge to show.
   The triangle's flat normal, the cross product of its edges, is one direction for the whole face, and every face shows.
   Only the outline stays the triangles' own: the blended normal changes the light, not where a ray meets the ball.
4. **Into the world.** The normal is in the ball's own space. `gl_ObjectToWorldEXT` is the instance's transform, four
   columns of three; its first three columns, a `mat3`, turn a direction from the ball's space into the world's. For a
   turn and a move with no scale, that turns a normal rightly too (a scale that is not the same in every direction would
   need another matrix for normals: the inverse of this one, transposed).
5. **The green.** Its normal is straight up, so its sunlight is the sun's height, `kSunDirection.y`. The stripes:
   whole numbers of `kStripeWide` along x, odd and even.

@plan
1. `camera.rgen`: App A's, `kEye` at `0.0`, `1.2`, `0.0`, the flags `gl_RayFlagsOpaqueEXT`, greatest distance
   `1000.0`.
2. `sky.rmiss`: `up`, the `sqrt()` of `2.5` times the y of the normalised direction, clamped to `0.0` and `1.0`;
   `colour`, the `mix()` of the README's `kHorizon` and `kZenith` by `up`.
3. `surface.rchit`: version 460 and `GL_EXT_ray_tracing`; the README's vertices and indices at bindings 2 and 3, the
   incoming payload `colour`, the hit attribute, and its constants but the dimples' three (`scene` and `sunSeen` come
   in Step 19).
4. The struct `Corner` of a `vec3` `position`, a `vec3` `normal` and a `vec2` `uv`; `Fetch()`, given a corner: `at`,
   the index at 3 times `gl_PrimitiveID` plus the corner, times `8u`; the `Corner` of the floats from `at` to `at`
   plus `7u`, in that order.
5. `main`: `point`, the ray's origin plus its direction times `gl_HitTEXT`. If `gl_InstanceCustomIndexEXT` is
   `kGreen`: `grass`, `kGrass` at the `floor()` of `point.x` over `kStripeWide`, as an `int`, bitwise-and `1`; `colour`, `grass`
   times `kSkyLight` plus `kSunLight` times `kSunDirection.y`; return.
6. The ball: `c0`, `c1` and `c2`, `Fetch()` of `0u`, `1u` and `2u`; `w`; `n`, the `normalize()` of the three normals
   times their weights, summed.
7. `toWorld`, the `mat3` of `gl_ObjectToWorldEXT`; `N`, the `normalize()` of `toWorld` times `n`; `colour`,
   `kBallColour` times `kSkyLight` plus `kSunLight` times the `max()` of the `dot()` of `N` and `kSunDirection`, and
   `0.0`.

@rules
== The corners
corner k at `indices[3 gl_PrimitiveID + k]` | stage 3's "The closest hit finds the triangle it hit" looks for the built-in `PrimitiveId`. With `gl_InstanceID` in its place, the instance's number, 0 for the ball, stage 3 stopped there (run b04).
each vertex 8 floats: position 0 to 2, normal 3 to 5, uv 6 and 7 | `Common::Vertex3D` is 32 bytes, read as a plain array of floats. Read as a `std430` struct, 12 floats a vertex, the normal from 4 and the uv from 8 (Step 11's rule): six of the eight checks failed, 2 of 8 (run b05).
== The normal
the corners' normals blended by the weights | "Between the dimples, the ball is round, not cut into faces" reads the middle of a triangle. With the triangle's own normal, the `cross()` of its edges, in place of the blend: every triangle showed as a flat face, this pixel rgb(142, 148, 155) for rgb(182, 185, 185), and the two walls of the dimple [[moved]] with it: 4 of 8 (run b01).
the weights: corner 0 one less both, corner 1 `bary.x`, corner 2 `bary.y` | "Each corner's normal has its own weight". Given to corners 0, 1 and 2 as `bary.x`, `bary.y` and the rest: this pixel rgb(127, 135, 144) for rgb(196, 198, 196), and the light and the dimples broke up along the triangles, 3 of 8 (run b02).
the blend made of length 1 | Measured with neither the blend nor N made of length 1: every check passed (run b06). The shading normal is made of length 1 at the end, and a blend of unit normals this close together is within a few per cent of 1: checked only by reading it.
turned into the world with `mat3(gl_ObjectToWorldEXT)` | "The normal is turned into the world". Left in the ball's own space, the `mat3` the identity: the ball was lit as if it were not turned, this pixel rgb(242, 240, 233) for rgb(191, 193, 192), 3 of 8 (run b03). The ball's two turns are what make it show: turned the other way round, about y first and then about x, four checks failed, 4 of 8 (run b22).

@checks Stage 3 stops at its second check, "The tangent frame's B is square to N and T": the cross product is Step 17's. `RunApps` checks a shader's methods before it runs the app.

@hint
A GLSL struct is made like a function call: `Corner(position, normal, uv)`. `gl_ObjectToWorldEXT` is a `mat4x3`;
`mat3(gl_ObjectToWorldEXT)` keeps its first three columns. `kGrass[...]` wants an `int` index: `& 1` keeps the
lowest bit, which also gives 0 or 1 for a negative stripe number.

@pseudo
Corner Fetch(uint k):
    at = indices[3u * uint(gl_PrimitiveID) + k] * 8u
    return Corner(vec3(v[at], v[at+1], v[at+2]),
                  vec3(v[at+3], v[at+4], v[at+5]), vec2(v[at+6], v[at+7]))

main:
    point = origin + direction * gl_HitTEXT
    if custom index == kGreen:
        grass = kGrass[int(floor(point.x / kStripeWide)) & 1]
        colour = grass * (kSkyLight + kSunLight * kSunDirection.y)
        return
    c0, c1, c2 = Fetch(0), Fetch(1), Fetch(2)
    w = (1 - bary.x - bary.y, bary.x, bary.y)
    n = normalize(c0.normal * w.x + c1.normal * w.y + c2.normal * w.z)
    N = normalize(mat3(gl_ObjectToWorldEXT) * n)
    colour = kBallColour * (kSkyLight + kSunLight * max(dot(N, sun), 0))

@mine

@seen

## Step 17 · Dimples: a frame from the triangle's edges {think}

@job
`surface.rchit` again: the dimples. A normal map worked out from the texture coordinate gives, at each point of the
ball, a normal in tangent space: x along T, the way u grows; y along B, the way v grows; z out of the [[surface]]. The
shader builds the triangle's frame from its edges, turns the map's normal into the world with it, and lights the ball
by that normal in place of N.

@idea
1. **The coordinate, blended.** The uv at the point hit is the corners' uvs blended by `w`, as App A's.
2. **The dimples' map.** The ball's uv is cut into 24 cells around and 12 from pole to pole. In a cell, `d` runs from
   -0.5 to 0.5 each way from its centre; within 0.38 of the centre is a dimple, a shallow cup, whose normal tilts towards
   the centre: (-`d` times 1.5, 1), made of length 1. Elsewhere the map's normal is (0, 0, 1): no tilt.
3. **The frame from the triangle's edges.** [Lesson 33](lesson:33#step-5)'s Step 5 found dP/du and dP/dv from how the
   position and the coordinate change from one pixel to the next. A ray tracing shader has no next pixel, but it has
   something better: the triangle's own two edges, `e1` = p1 - p0 and `e2` = p2 - p0, and their changes of coordinate,
   `d1` = uv1 - uv0 and `d2` = uv2 - uv0. Each edge is dP/du times its change of u plus dP/dv times its change of v: two
   equations in two unknowns, solved by Cramer's rule (each unknown a ratio of two determinants) with `det` = `d1.x d2.y - d2.x d1.y` (the figure).
4. **Square to N, and the way v grows.** T is dP/du less its part along N, made of length 1 (Gram–Schmidt, Lesson 33,
   Step 5). B is `cross(N, T)` or its opposite: the one that points the way v grows, dP/dv ([Lesson 33](lesson:33#step-6),
   Step 6, the handedness). Measured on this ball: with the test left out, B is `cross(N, T)` everywhere, and the
   dimples' checks fail (run b08); with B taken as minus `cross(N, T)` everywhere and no test, every check passes (run
   b09). So here the test turns B round wherever a check can see it: the minus sign is right on this mesh by luck, and
   would be wrong on a mesh of the other handedness, which is why the sign is worked out, never assumed.
5. **Into the world, then the shading normal.** dP/du and dP/dv are directions in the ball's space: `toWorld` turns
   them, as it turns n. The shading normal is T times the map's x, plus B times its y, plus N times its z, made of
   length 1.
6. **A seam you can see.** T comes from the flat triangle, so it changes where one triangle meets the next: a dimple
   that crosses an edge shows a faint crease there ([Lesson 33](lesson:33#step-8), Step 8, is about seams). A model
   would store a tangent in each vertex and blend it like the normal; this one has none to store.

@figure frame

@plan
1. `surface.rchit`: the constants `kDimples`, `kDimpleRadius` and `kDimpleSlope`; a function `DimpleNormal()`, given a
   uv: `d`, the `fract()` of uv times `kDimples`, less `0.5`; if the `length()` of `d` is at least `kDimpleRadius`,
   return (0, 0, 1); otherwise the `normalize()` of minus `d` times `kDimpleSlope`, and `1.0`.
2. `main`, after `n`: `uv`, the corners' uvs times their weights, summed; `e1` and `e2`, `d1` and `d2`; `det`; `dPdu`,
   `e1` times `d2.y` less `e2` times `d1.y`, over `det`; `dPdv`, `e2` times `d1.x` less `e1` times `d2.x`, over `det`.
3. After `N`: `U` and `V`, `toWorld` times `dPdu` and times `dPdv`; `T`, the `normalize()` of `U` less `N` times the
   `dot()` of `N` and `U`; `B`, the `cross()` of `N` and `T`, negated if its `dot()` with `V` is below `0.0`.
4. `m`, `DimpleNormal()` of `uv`; `shading`, the `normalize()` of `T` times `m.x` plus `B` times `m.y` plus `N` times
   `m.z`; `colour` as before, with `shading` in place of `N`.

@rules
`B` = `cross(N, T)`, turned round where it points against dP/dv | stage 3's "The tangent frame's B is square to N and T" looks for `GLSL.Cross`. With B taken as dP/dv made of length 1, and no cross product: stage 3 stopped on that check, 1 of 2 (run b23). With the test left out, B always `cross(N, T)`: the dimples' three checks failed, the upper wall rgb(213, 213, 209) for rgb(152, 157, 162), 5 of 8 (run b08). With B always minus `cross(N, T)` and no test, every check passed (run b09): on this ball the sign happens to be the minus one wherever a check can see it. 
the shading normal through the frame: T times x, B times y, N times z | With the map's normal used as if it were the world's: the ball was lit as if every point faced the camera, +z, tilted only by its dimple, and five checks failed, 3 of 8 (run b10).
T from dP/du, the handedness from dP/dv | With u and v the other way round, T from dP/dv and the handedness from dP/du: the tilt inside each dimple was mirrored across the cell's diagonal, and "A dimple low on the ball" came out rgb(152, 157, 162) for rgb(113, 123, 134), 7 of 8 (run b11).
T made square to N | Measured with T = dP/du made of length 1 and not square to N: every check passed (run b12). dP/du lies in the triangle's own plane, and the blended normal is never far from the triangle's own: the part Gram–Schmidt takes away is small here. Checked only by reading it.
the map's y along +B | With the map's y the other way, the dimple's normal tilted along -B: the same picture as B the wrong way, the dimples' three checks failing, 5 of 8 (run b13).

@checks

@hint
`fract`, `length`, `cross` and `dot` are GLSL's. `vec3(-d * kDimpleSlope, 1.0)` builds the map's normal from a `vec2`
and a float. The trap: the frame's B must follow v as the mesh lays it out, and this mesh's v runs from the top pole
down; work the sign out, never assume it.

@pseudo
vec3 DimpleNormal(vec2 uv):
    d = fract(uv * kDimples) - 0.5
    if length(d) >= kDimpleRadius: return (0, 0, 1)
    return normalize(vec3(-d * kDimpleSlope, 1.0))

main, the ball:
    uv = c0.uv * w.x + c1.uv * w.y + c2.uv * w.z
    e1 = c1.position - c0.position; e2 = c2.position - c0.position
    d1 = c1.uv - c0.uv; d2 = c2.uv - c0.uv
    det = d1.x * d2.y - d2.x * d1.y
    dPdu = (e1 * d2.y - e2 * d1.y) / det
    dPdv = (e2 * d1.x - e1 * d2.x) / det
    N = normalize(toWorld * n); U = toWorld * dPdu; V = toWorld * dPdv
    T = normalize(U - N * dot(N, U))
    B = cross(N, T); if dot(B, V) < 0: B = -B
    shading = normalize(T * m.x + B * m.y + N * m.z), m = DimpleNormal(uv)
    colour = kBallColour * (kSkyLight + kSunLight * max(dot(shading,
                                                        sun), 0))

@mine

@seen Stage 3 passes, both its checks. The app runs, and still clears the target to the horizon's colour: none of
the picture's eight checks passes yet. Step 18 traces.

## Step 18 · The set, the pipeline, the binding table and the trace {quick}

@job
`Ball.hpp` and `Ball.cpp` again: App A's four steps, `"picture"`, `"set"`, `"pipeline"` and `"binding table"`, and its
frame that traces and blits, for App B's shaders. The set has four bindings: the picture and the top level for the ray
generation stage, the ball's vertices and indices for the closest-hit stage. The pipeline has three stages and three
groups, the hit group of the closest hit alone; recursion depth 1. Logged (`renders/step18.out`):
`the binding table: 96 bytes, the miss record at 32, the hit record at 64`.

@idea
1. **App A's, with less in the hit group.** The ball and the green are opaque: no any hit. The closest hit alone reads
   the two buffers, so bindings 2 and 3 are for its stage only.
2. **The table laid out for a count of miss records.** `kMissRecords`, 1 now: the hit region starts at the first
   multiple of the base alignment after the miss region's records. Step 19 makes it 2, and nothing else in the table
   changes.

@plan
1. `Ball.hpp` and `Ball.cpp`: App A's four functions and members, and its frame, with: the set's [[layout]]
   of binding `0`, the picture, and `1`, the top level, for `VK_SHADER_STAGE_RAYGEN_BIT_KHR`; `2` and `3`, storage
   buffers, for `VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR`; the allocator's two storage buffers and no sampler; the writes
   of the picture, the top level and the ball's two buffers.
2. The groups `kRaygenGroup`, `0u`, `kSkyGroup`, `1u`, `kHitGroup`, `2u`; `kGroups`, `3u`, and `kMissRecords`, `1u`.
   `MakePipeline`: `camera.rgen`, `sky.rmiss`, `surface.rchit`; two general groups, then `AddTriangleHitGroup()` of
   the [[surface]] alone; depth `1u`.
3. `MakeTable`: `raygenSize`, the stride rounded up to the base alignment; `missAt`, `raygenSize`; `hitAt`, `missAt`
   plus `kMissRecords` strides, rounded up to the base alignment; the miss region `kMissRecords` strides long.

@rules
the ball's buffers for the closest-hit stage | the only stage that reads them. Measured in the finished app with bindings 2 and 3 for the ray generation stage only: the layer reported each, "uses descriptor [Set 0, Binding 2, variable "Vertices"] (VK_DESCRIPTOR_TYPE_STORAGE_BUFFER) but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_RAYGEN_BIT_KHR" (`VUID-VkRayTracingPipelineCreateInfoKHR-layout-07988`), 2 errors, and stage 4 stopped (run b25).
the table: Lesson 120 App A's, for `kMissRecords` records | as App A's Step 13, and [Lesson 120](lesson:120#step-13), Step 13.

@checks

@hint
Copy App A's Step 13, its headers too, and take the sampler out. Lesson 120 App A's `MakeTable` already lays the miss region out for a
count of records.

@pseudo
MakeSet: 0 STORAGE_IMAGE RAYGEN; 1 ACCELERATION_STRUCTURE RAYGEN;
         2, 3 STORAGE_BUFFER CLOSEST_HIT
MakePipeline: camera, sky, surface; AddGeneralGroup(camera), (sky);
              AddTriangleHitGroup(surface); SetMaxRecursionDepth(1)
MakeTable: raygenSize = AlignUp(stride, base); missAt = raygenSize
           hitAt = AlignUp(missAt + kMissRecords * stride, base)
           miss {start + missAt, stride, kMissRecords * stride}
ExecuteIteration: App A's

@mine

@seen The rays draw: the ball, round, with its dimples, on the striped green. Nothing asks yet whether the sun is seen,
so the green is lit everywhere and the ball casts no shadow: only "The ball's shadow on the green" fails.

## Step 19 · Shadows: a second miss shader, and a second record {think}

@job
`shadow.rmiss`, new, miss index 1: a shadow ray that meets nothing sets its payload to 1, the sun is seen.
`surface.rchit` again: for the green, a shadow ray from the point hit towards the sun, and the sun's light only where it
is seen. `Ball.cpp` again: the fourth stage and group, a miss region of two records, the top level for the closest-hit
stage too, and recursion depth 2. Logged: `the binding table: 128 bytes, 2 miss records at 32, the hit record at 96`.

@idea
1. **Lesson 120's shadow ray.** [Lesson 120](lesson:120#step-13)'s Step 13: a ray that only asks whether anything is in
   the way, ended at the first hit and with no closest hit; `sunSeen` set to 0 before it, and only its miss shader,
   the second record of the miss region, miss index 1, sets it to 1.
2. **Only the green asks.** Nothing stands between the ball and the sun, and the ball's dark side is dark by its normal
   already: the green alone traces, and the ball's shadow falls on it.
3. **Two levels deep, and the scene for the closest hit.** The camera's ray is level 1, the shadow ray traced from its
   closest-hit shader level 2. The closest hit now reads the top level, so binding 1 is for its stage too.

@plan
1. `shadow.rmiss`: version 460 with `GL_EXT_ray_tracing`; the incoming payload `sunSeen`, a `float` at location 1;
   `main` sets it to `1.0`.
2. `surface.rchit`: `scene` at set 0, binding 1; the outgoing payload `sunSeen`, a `float` at location 1. For the
   green: `sunSeen` to `0.0`; `traceRayEXT()` with the scene, the flags `gl_RayFlagsOpaqueEXT`,
   `gl_RayFlagsTerminateOnFirstHitEXT` and `gl_RayFlagsSkipClosestHitShaderEXT`, cull mask `0xFF`, record offset `0`,
   record stride `1`, miss index `1`, `point`, `0.001`, `kSunDirection`, `1000.0` and payload location `1`; the sun's
   term times `sunSeen`.
3. `Ball.cpp`: `kShadowGroup`, `2u`, `kHitGroup` now `3u`, `kGroups` `4u`, `kMissRecords` `2u`; binding 1 for
   `VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR` as well; `Shaders/shadow.rmiss` added after the sky's, its general group
   after the sky's; depth `2u`; the shadow group's handle copied to `missAt` plus one stride; the log line of
   Lesson 120 App A's Step 13.

@rules
== The shadow ray
miss index 1, and its payload at location 1 | Sent to miss index 0, the sky's shader ran for the shadow ray and wrote a `vec3` where the ray carries one `float`: the green in the sun came out rgb(44, 81, 37) for rgb(81, 133, 59), 7 of 8 (run b14); this GPU's answer to a payload of another type, as [Lesson 120](lesson:120#step-4), Step 4, measured.
`sunSeen` set to `0.0` before the trace, and `shadow.rmiss` setting it to `1.0` | Not set before the trace: `sunSeen` held whatever it held, here as much as the sun's, and the ball's shadow came out rgb(96, 150, 70), the green in the sun, 7 of 8 (run b15). An unset payload has no defined value: another GPU may give another colour. With the shadow miss writing nothing: the green in the sun came out in shadow, rgb(36, 71, 33), 7 of 8 (run b16).
the flag `gl_RayFlagsSkipClosestHitShaderEXT` | Without it, the closest-hit shader ran for each shadow ray that met the ball and wrote its colour into the shadow ray's one float: the shadow came out rgb(57, 97, 46) for rgb(45, 81, 40), 7 of 8, and the layer said nothing (run b17).
== The pipeline and the table
the sky's group before the shadow's, the table's order | With the shadow's group added before the sky's, the table as it is: the shadow rays ran the sky's miss shader, and the green in the sun came out rgb(44, 81, 37), 7 of 8 (run b19). No check reads the sky here.
binding 1 for the closest-hit stage | For the ray generation stage only: the layer reported "uses descriptor [Set 0, Binding 1, variable "scene"] (VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR) but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_RAYGEN_BIT_KHR" (`VUID-VkRayTracingPipelineCreateInfoKHR-layout-07988`), and stage 4 stopped (run b20).
recursion depth 2 | the closest-hit shader traces from inside the camera's trace. Measured with 1: every check passed and the layer said nothing (run b18), as Lesson 120 found (its run a16): this GPU traced deeper than the pipeline was told. Checked only by reading it.
the miss region two records long | Measured with the miss region one record long: every check passed and the layer said nothing (run b21), as Lesson 120 found (its run a23). The size is what the trace is told it may read: checked only by reading it.

@checks

@hint
Lesson 120 App A's Step 13, for the green only. The three flags combine with `|`. The trap: the shadow ray's payload
is the closest hit's own outgoing payload at location 1; its incoming one, at location 0, is the camera ray's.

@pseudo
shadow.rmiss: layout(location = 1) rayPayloadInEXT float sunSeen
              main: sunSeen = 1.0

surface.rchit, the green:
    sunSeen = 0.0
    traceRayEXT(scene, Opaque | TerminateOnFirstHit | SkipClosestHit,
                0xFF, 0, 1, 1, point, 0.001, kSunDirection, 1000.0, 1)
    colour = grass * (kSkyLight + kSunLight * kSunDirection.y * sunSeen)

Ball.cpp: kShadowGroup = 2, kHitGroup = 3, kGroups = 4, kMissRecords = 2
    binding 1: RAYGEN | CLOSEST_HIT
    groups: camera, sky, shadow, then the hit group; depth 2
    MakeTable: copy kShadowGroup's handle to start + missAt + stride

@mine

@seen

# Run it

## Step 20 · Run it {quick}

```
REM Linux: ./RunApps.sh 121
RunApps.bat 121
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and
the course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or
on a hardware GPU, and no window was opened: this machine has no display. The nearest it comes: both finished apps ran
with `--headless_surface`, the framework's surface with no screen behind it (Lesson 37, Step 14). The framework logged
its target as a headless surface, and both apps passed every check of their specs, with no error from the validation
layer (1.4.357). The file shows no more than that: no line of it names the swapchain or a present.

@terminal renders/window.out

The earlier app of this lesson, one program in plain files, was run on Windows with an AMD Radeon RX 9070 XT on 10
November, and passed: so this page's earlier edition recorded, and no output of that run is kept. These two apps have
not been run there: on another GPU the [[handle]] size and the two alignments may be
other numbers, and the binding table is laid out from the device's own, so its offsets change with them; the order in
which an any-hit shader sees the candidates may differ, which this app's any hit, deciding from each candidate alone,
does not depend on.

Then play. App A: the leaf in front is the first row of `kLeaves`; [[moved]] nearer, it is read at a lower level still and
magnified more, and the sampler's linear filter is what keeps its chequer soft. App B: `Common::MakeSphere(1, 16, 8)`
is a ball of few triangles on purpose; with the flat normal of Step 16's rules in place of the blend, you see every
one of them.

@box At work
Any-hit shaders are how a ray tracer sees alpha-tested foliage, [[fences]] and hair: each candidate's texture alpha
read, and the hit ignored where it is clear. They cost a shader call a candidate, so everything that is truly solid is
built opaque, and shadow rays that only need to know a light is blocked end at the first hit. Closest-hit shaders are
where a ray tracer shades: they fetch the triangle's vertices by `gl_PrimitiveID` from buffers the scene keeps for
them, blend normals, texture coordinates and tangents by the weights, and store a tangent in each vertex, so that the
frame, unlike this lesson's, has no crease at a triangle's edge.
@end

# Where this shows up next

- [Lesson 122](lesson:122) is intersection shaders.
- [Lesson 123](lesson:123) puts the binding table both apps lay out by hand into the framework.
