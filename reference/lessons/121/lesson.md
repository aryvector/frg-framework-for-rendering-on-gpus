lesson: 121
title: Closest hit and any hit
emoji: ✂️
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then twelve steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 120, about ten minutes. A colleague's camera puts the sky upside down. Before you open a hint,
say which way launch y runs, and which way world y.

@fixit 120a

# Before you start

@outcome
Two apps of yours whose hit groups decide what a ray meets and what colour it brings back, on your framework, and
`RunApps` checks both. App A is falling leaves, each a square card that is not opaque. An any-hit shader reads
the leaf's alpha at every point a ray crosses and cuts the clear texels away, so the ray goes on to the leaves and the
sky behind. A closest-hit shader colours the leaf kept, from a mip chain read at a level worked out by hand. App B is
a golf ball on a green, a sphere of 224 triangles. It looks round because its closest-hit shader fetches the three
corners of the triangle hit and blends their normals by the hit's barycentric weights. Dimples come from a normal map
in tangent space; the ball's shadow falls on the grass. Measured first, on the course's GPU, with a small program
in plain Vulkan: a hit group of two shaders that cuts stripes out of three arrows, and three ways to lose the stripes.

**Time:** about four hours. Ten minutes of warm-up, forty of reading with measurements, then twelve steps over two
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

Both read the hit's **barycentric weights**: three numbers, one a vertex, that add up to 1 and say how much of each
vertex a point takes. A value at the point is each vertex's value times its weight, summed. For a triangle the weights
of vertices 1 and 2 "are available as a vector of 2 32-bit floating-point values in the HitAttributeKHR storage class"
(the specification, Vulkan-Docs 1.4.357, as every quotation of it on this page). Vertex 0's is one minus both. At the
hit attribute (0.25, 0.5), vertex 1 weighs 0.25, vertex 2 0.5, and vertex 0 1 - 0.25 - 0.5 = 0.25 (Step 11 traces
this point). At a vertex its own weight is 1, and at the triangle's middle each weighs a third.
Part 1 measures with a small program of its own, in plain Vulkan, of four shaders:

- `shader.rahit`, **the any hit**: it ignores the candidate where `fract(bary.x * 4.0) < 0.5`. `bary.x` runs from 0 on
  the edge from vertex 0 to vertex 2 to 1 at vertex 1. So there are eight bands across the triangle, each an eighth of
  the way, and the four where the fraction is below one half are cut.
- `hit.rchit`, **the closest hit**: it colours the point red, green and blue by the weights of vertices 0, 1 and 2.
- `gen.rgen` and `sky.rmiss`: the camera and the sky of Lesson 120's program ([Lesson 120](lesson:120#step-1), Step 1,
  its `shader.rgen` and `sky.rmiss`), the camera's ray traced with `gl_RayFlagsNoneEXT` in place of
  `gl_RayFlagsOpaqueEXT`.

What the shaders share is fixed by the program's set and by one another: the frame and the scene at their bindings,
the camera ray's payload, and the hit attribute. A triangle's hit attribute is declared `hitAttributeEXT`, two floats:

```
shader        what            where              declared as
gen.rgen      the frame       set 0, binding 0   uniform writeonly image2D frame, format rgba8
              the scene       set 0, binding 1   uniform accelerationStructureEXT scene
              the payload     location 0         rayPayloadEXT vec3 colour
sky.rmiss     the payload     location 0         rayPayloadInEXT vec3 colour
hit.rchit     the payload     location 0         rayPayloadInEXT vec3 colour
              the attribute   (none)             hitAttributeEXT vec2 bary
shader.rahit  the attribute   (none)             hitAttributeEXT vec2 bary
```

@figure weights

## Step 2 · Measured: the stripes {background}

Lesson 114's three arrows, built not opaque; Step 1's four shaders; a hit group of the closest hit and the any hit
(`renders/measure121.cpp`). Everything it printed is in `renders/make.out`, whose last line names the validation layer
it ran under, 1.4.357. The GPU is lavapipe, a software GPU, which the apps' runs name as llvmpipe
(`renders/window.out`):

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

`bary.x` and `bary.y` weigh vertices 1 and 2. Given to 0 and 1, the colours turn round, and exactly the 123 kept
pixels change. Nothing reports it: a weight is a number between 0 and 1 either way.

## Step 5 · Two apps: falling leaves, and a golf ball {background}

Steps 1 to 4 measured a hit group of two shaders in plain Vulkan. Now two apps of yours each build one on your
framework, as Lesson 120's apps did:

- the structures with Lesson 118's `BuildBottomLevel` and `BuildTopLevel`;
- the pipeline with Lesson 119's `RtPipelineBuilder`;
- the shader binding table laid out by hand (the framework's own comes in Lesson 123);
- a trace into an image of the app's own, blitted onto the target.

In a window the target is a swapchain's image, made with colour-attachment and transfer usage, not storage
([Lesson 37](lesson:37#step-16), Step 16, its "Also required"). What is new is what the hit shaders do, and for that
each needs more than the two weights: the triangle's corners. A hit shader is told **which** triangle,
`gl_PrimitiveID`, and the weights. It reads the triangle's three indices from the index buffer and their vertices from
the vertex buffer itself, both bound to the set as storage buffers, and blends what it needs by the weights.

@figure fetch

**App A, falling leaves.** Nineteen square cards, each two triangles with a leaf painted on its texture, clear around
the leaf. They fall at many angles against the sky, from one just in front of the camera to three far up.
The cards' bottom level is built not opaque, and the hit group holds an any-hit shader beside the closest hit. For
every triangle a ray crosses, the any hit finds the texture coordinate at the point crossed and reads the leaf's alpha
there. Below one half, it ignores the candidate, and the ray goes on through the card's clear corner to whatever is
behind. Without it, every card is a pane of pale grey glass with a leaf printed on it. The leaf is 128 by 128
texels with a mip chain of 8 levels, made on the CPU. Each level is the mean of four texels of the one before (the
chain of [Lesson 29](lesson:29#step-1), Step 1, which made it there with blits). The leaf is sampled with a linear
filter ([Lesson 28](lesson:28#step-3), Step 3). A ray tracing shader has no neighbouring pixels to take derivatives
from, so the level is worked out by hand from the distance of the point crossed ([Lesson 29](lesson:29#step-7),
Step 7). The level on the leaf in front, magnified, is -0.74; on a leaf 12 away, seven texels a pixel, 2.78
(`renders/levels.out`).

@figure level

**App B, a golf ball on the green.** A sphere of 224 triangles, 16 around and 8 from pole to pole, on a mown green,
the sun to the left, above and behind the camera. Its closest-hit shader fetches the three corners of the triangle hit
and blends their normals by the weights, so the light turns smoothly from one triangle to the next. The shader turns
the normal into the world with the instance's transform: the ball is tipped and turned, its own space is not the
world's.
The dimples are a normal map worked out from the texture coordinate, and a normal map's normal is in **tangent
space**. The shader builds the triangle's frame T, B, N from how its position and its coordinate change along its two
edges ([Lesson 33](lesson:33#step-5), Steps 5 and 6), and turns the map's normal into the world. The green asks
a shadow ray whether the sun is seen, with its own miss shader at miss index 1, as Lesson 120's App A did.

@image 121-reference-a.png,121-reference-b.png The two finished apps, as `RunApps` captures them: App A, 640 by 360, and App B, 640 by 480.

## Step 6 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's [[reference]]
framework and the validation layer 1.4.357 on the course's GPU. Each mistake is a patch in `renders/variants/`; what
each run printed is in `renders/appvariants.out`. Each run's messenger is the framework's own, which logs what the
layer reports and lets the call go on (the tests' messenger would stop the call). So a mistake shows in one of three
ways:

- **Stage 3** stops: a shader the spec checks is missing an instruction it looks for, or has one it forbids, or does
  not compile.
- **Stage 4** stops: the layer reported something, the app ran on to its end, and the run fails on the count of
  errors; or the app refused to run in `Setup`.
- **Stage 5** fails some of the checks of the picture (6 for App A, 8 for App B), and names them.

One run, a03, the card's bottom level left opaque:

@terminal renders/appvariants.out 47-66

@image 121-a03-card-left-opaque.png,121-a17-level-0-always.png Left: App A with the card left opaque (run a03), every card a pane. Right: both hit shaders at level 0 (run a17); the far leaves show their veins and chequer pixel by pixel, where the chain gives an even green.

@image 121-b01-flat-normal.png,121-b08-no-handedness.png Left: App B with the triangle's flat normal (run b01), every face showing. Right: B never turned round (run b08); the dimples' upper and lower walls swap, and they look like bumps.

Eight mistakes pass every check, each for a reason said where its code is written. The By-hand answers name the runs;
the table has all of them.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (121), or an older one the apps use. A run named a..
changes App A, b.. App B.

| Run | Lesson | The change | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 121 | terminateRayEXT in place of ignoreIntersectionEXT | stage 3 | both of its checks: no ignore, and a terminate |
| a02 | 121 | ignoreIntersectionEXT written as a call, with brackets | stage 3 | "syntax error, unexpected LEFT_PAREN, expecting SEMICOLON" |
| a03 | 121 | the card's bottom level left opaque, the engine's default | stage 5, 4 of 6 | every card a pale pane: the two clear-corner checks |
| a04 | 121 | the camera's ray traced with gl_RayFlagsOpaqueEXT | stage 5, 4 of 6 | the same panes |
| a05 | 121 | the hit group of the closest hit alone | stage 5, 4 of 6 | the same panes |
| a06 | 121 | the hit group given the any hit first and the closest hit second | stage 4, exit code 1 | the builder's own sentence: "group 2: its closest hit, stage 3, is an any-hit stage" |
| a07 | 121 | the candidate ignored where the alpha is 0.5 or more | stage 5, 2 of 6 | the leaves cut out of their panes |
| a08 | 121 | the weights given to corners 0, 1, 2 as bary.x, bary.y and the rest, in both hit shaders | stage 5, 1 of 6 | every card cut and coloured in the wrong places |
| a09 | 121 | the weights on the wrong corners in the closest hit only | stage 5, 2 of 6 | the leaves cut rightly, coloured wrongly |
| a10 | 121 | the vertex read as a std430 struct of vec3, vec3, vec2: 12 floats a vertex, the uv at 8 and 9 | stage 5, 2 of 6 | the leaves broken up |
| a11 | 121 | the card's two buffers without storage-buffer usage | stage 4 | "but descriptorType is VK_DESCRIPTOR_TYPE_STORAGE_BUFFER" |
| a12 | 121 | the set's bindings 2 to 4 for the closest-hit stage only | stage 4 | "but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR" |
| a24 | 121 | each card turned about the vertical first, then about its own normal | passes, 6 of 6 | none: Step 9 |
| a13 | 28 | the sampler's filter nearest | stage 5, 4 of 6 | the leaf in front blocky, and a leaf's middle |
| a14 | 31 | the leaf's descriptor written with the layout GENERAL; the image is in SHADER_READ_ONLY_OPTIMAL | stage 4 | "to be in layout VK_IMAGE_LAYOUT_GENERAL--instead, current layout is VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL" |
| a15 | 26 | the leaf left in TRANSFER_DST_OPTIMAL after its copy | stage 4 | "current layout is VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL" |
| a16 | 26 | the leaf's image without sampled usage | stage 4 | the layout "is not compatible with" the image's usage, and the image has no view |
| a17 | 29 | both hit shaders read level 0 always | stage 5, 5 of 6 | the far leaf shimmering: its region's spread |
| a18 | 29 | the level the texels a pixel itself, without log2, in both hit shaders | stage 3 | "The level is worked out by hand" |
| a19 | 29 | the level from the distance and the texels per unit, without the pixel's angle, in both hit shaders | stage 5, 3 of 6 | the far leaves, and some nearer, gone |
| a20 | 29 | only level 0 copied: the image has 8 levels, and 7 are never written | stage 5, 3 of 6 | the far leaves, and some nearer, gone |
| a21 | 29 | the image made with one level, and only level 0 copied | stage 5, 5 of 6 | the far leaf shimmering |
| a22 | 29 | the sampler takes the nearest level, not a blend of two | passes, 6 of 6 | none: Step 10 |
| a23 | 29 | the any hit reads the alpha at level 0; the closest hit at the level worked out | passes, 6 of 6 | none: Step 11 |
| b04 | 121 | gl_InstanceID in place of gl_PrimitiveID | stage 3 | "The closest hit finds the triangle it hit" |
| b01 | 121 | the triangle's own normal, the cross product of its edges, in place of the corners' blended | stage 5, 4 of 8 | every triangle a flat face |
| b02 | 121 | the weights given to corners 0, 1, 2 as bary.x, bary.y and the rest | stage 5, 3 of 8 | the light broken up along the triangles |
| b03 | 121 | the normal and the edges left in the ball's own space | stage 5, 3 of 8 | the ball lit from the wrong side |
| b05 | 121 | the vertex read as a std430 struct of vec3, vec3, vec2: 12 floats a vertex | stage 5, 2 of 8 | the ball's light and dimples scrambled |
| b06 | 121 | the blended normal not made of length 1 | passes, 8 of 8 | none: Step 16 |
| b07 | 121 | the ball's two buffers without storage-buffer usage | stage 4 | "but descriptorType is VK_DESCRIPTOR_TYPE_STORAGE_BUFFER" |
| b22 | 121 | the ball turned about y first, then about x | stage 5, 4 of 8 | the ball's light and dimples elsewhere |
| b24 | 121 | the custom indices the other way round: 1 for the ball, 0 for the green | stage 5, 0 of 8 | the ball coloured as grass, the green as the ball |
| b25 | 121 | the set's bindings 2 and 3, the ball's buffers, for the ray generation stage only | stage 4 | "but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_RAYGEN_BIT_KHR" |
| b08 | 33 | B = cross(N, T), never turned round | stage 5, 5 of 8 | the dimples' upper and lower walls swapped: bumps |
| b09 | 33 | B = -cross(N, T), never tested | passes, 8 of 8 | none: Step 17 |
| b10 | 33 | the map's normal used as the world's, without the frame | stage 5, 3 of 8 | the dimples lit as if every point faced the camera |
| b11 | 33 | T from dP/dv and the handedness from dP/du: u and v the other way round | stage 5, 7 of 8 | the low dimple's wall in the sun |
| b12 | 33 | T = dP/du made of length 1, not made square to N | passes, 8 of 8 | none: Step 17 |
| b13 | 33 | the map's y the other way: the dimple's normal tilted along -B | stage 5, 5 of 8 | the dimples' upper and lower walls swapped: bumps |
| b23 | 33 | B = dP/dv made of length 1, with no cross product | stage 3 | "The tangent frame's B is square to N and T" |
| b14 | 120 | the shadow ray sent to miss index 0, the sky's | stage 5, 7 of 8 | the green in the sun darker |
| b15 | 120 | sunSeen not set to 0 before the shadow ray | stage 5, 7 of 8 | the ball's shadow gone |
| b16 | 120 | the shadow miss shader leaves its payload alone | stage 5, 7 of 8 | the green in the sun in shadow |
| b17 | 120 | the shadow ray without gl_RayFlagsSkipClosestHitShaderEXT | stage 5, 7 of 8 | the ball's shadow paler |
| b18 | 120 | recursion depth 1, the camera's ray only | passes, 8 of 8 | none: Step 19 |
| b19 | 120 | the shadow miss's group added before the sky's, the table as it is | stage 5, 7 of 8 | the green in the sun darker |
| b20 | 120 | the top level's binding for the ray generation stage only | stage 4 | "but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_RAYGEN_BIT_KHR" |
| b21 | 120 | the miss region's size one record, not two | passes, 8 of 8 | none: Step 19 |

Every check of both apps fails for at least one mistake aimed at it. Every older lesson has mistakes that are caught,
by a check of the picture, at stage 3, or at stage 4. Some of the runs that fail show this GPU's answers to what
Vulkan leaves undefined:

- levels of an image never written (a20);
- a payload of the wrong type (b14, b17, b19);
- a payload never set (b15).

Another GPU may answer otherwise.
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, seven files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/121a/Source/` (new) | `main.cpp`, `Leaves.hpp`, `Leaves.cpp`, `Shaders/camera.rgen`, `Shaders/sky.rmiss`, `Shaders/leaf.rahit`, `Shaders/leaf.rchit` | 8 to 13 |
| `Apps/121b/Source/` (new) | `main.cpp`, `Ball.hpp`, `Ball.cpp`, `Shaders/camera.rgen`, `Shaders/sky.rmiss`, `Shaders/shadow.rmiss`, `Shaders/surface.rchit` | 14 to 19 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its checks; App A's also gives
`PaintLeaf`, the leaf's level 0), and `expected.spec` (the checks). Both READMEs give their shaders' declarations and
constants. The sets, bindings, payload locations and types are the contract between the shaders and the app, and
between one shader and the next. The checks read colours made from those constants.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Neither app needs a `Cleanup`: everything it makes is an object
of the framework's, which gives back what it holds when the app is destroyed. `App`'s own `Cleanup` returns success
([Lesson 37](lesson:37#step-7), Step 7); the run destroys the app before it counts the validation errors
([Lesson 37](lesson:37#step-21), Step 21). Each app also uses two older lessons, where it needs them:

- App A [Lesson 28](lesson:28) and [Lesson 29](lesson:29), with what a sampled texture owes to [Lesson 26](lesson:26)
  and [Lesson 31](lesson:31);
- App B [Lesson 33](lesson:33) and [Lesson 120](lesson:120).

`RunApps.bat 121` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 121a` runs only App A. Run `RunApps.bat 121a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device that can trace rays {quick sim=8}

App A's first form runs. Its device can build acceleration structures and run a ray tracing pipeline. Until the rays
draw (Step 13), its frame clears the whole target to the sky's colour at the horizon:

```
VkClearColorValue kHorizon{{0.70f, 0.78f, 0.86f, 1.f}};    // red, green, blue, alpha: light, 0 to 1
VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
```

**The contract.** `Setup` runs one step, `"device"`: Lesson 120's device, three extensions and three features, made
with `CreateDevice`. Each frame clears `all` of the target to `kHorizon`, leaves it in `FinalLayout()`, and submits
once.

The device is the one Lesson 120's apps made ([Lesson 120](lesson:120#step-8), Step 8, says why each part is there):

- a `DeviceFeatureSet` with `ComputeOperations()`;
- the extensions `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations` and `VK_KHR_ray_tracing_pipeline`;
- the features `accelerationStructure`, `rayTracingPipeline` and Vulkan 1.2's `bufferDeviceAddress`.

A GPU without one of them is not chosen. A device that cannot be made comes back from `Setup` as an error, which the
framework logs before it ends the run with code 1 ([Lesson 37](lesson:37#step-21), Step 21). This GPU has all of them,
so no run here shows either: checked only by reading. The target is in `UNDEFINED` at the start of every frame. It is
transitioned ([Lesson 26](lesson:26#step-14), Step 14) to `TRANSFER_DST_OPTIMAL`, the layout a clear writes in, and
after the clear to `FinalLayout()`, the layout the framework captures it from.

**Also required.** The class `Apps::Leaves`, final, in `Source/Leaves.hpp` and `Source/Leaves.cpp`, `main.cpp` only
running it (the README's names). One `Submit` a frame (`Framework/App.hpp` refuses a second). No run here left a
transition out, so they are checked only by reading.

**Write** `main.cpp`, `Leaves.hpp` and `Leaves.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 11 writes.

## Step 9 · The cards: one bottom level, not opaque, nineteen leaves {think sim=9}

`Setup` gains a step `"scene"`, which builds what the rays will meet: one bottom level, the card, and one top level of
the README's nineteen leaves. Every leaf is the same card, `Common::MakePlane(1, 1)`: a square 1 across in the xz
plane, facing +y, its texture coordinates 0 to 1 across it, four vertices and six indices. Each leaf's transform is
five matrices; here is one corner of the near leaf, `kLeaves[0]`, taken through them one at a time:

```
const glm::mat4 one{1.f};
glm::vec4 p{0.5f, 0.f, 0.5f, 1.f};                                         // MakePlane's corner of uv (1, 1)
p = glm::scale(one, glm::vec3{0.5f}) * p;                                 // (0.25, 0, 0.25): scaled by 0.5
p = glm::rotate(one, glm::radians(90.f), glm::vec3{1.f, 0.f, 0.f}) * p;   // (0.25, -0.25, 0): stood up
p = glm::rotate(one, glm::radians(30.f), glm::vec3{0.f, 0.f, 1.f}) * p;   // (0.342, -0.092, 0): spin 30 about z
p = glm::rotate(one, glm::radians(10.f), glm::vec3{0.f, 1.f, 0.f}) * p;   // (0.336, -0.092, -0.059): tilt 10 about y
p = glm::translate(one, glm::vec3{-0.36f, -0.14f, -0.95f}) * p;           // (-0.024, -0.232, -1.009): moved
```

The turn of 90 degrees about x stands the card up: its normal, +y, becomes +z, towards the camera, which looks along -z
from the origin. One matrix does all five when they are multiplied in the other order, the move first:
`translate * rotate(tilt) * rotate(spin) * rotate(90) * scale`. A matrix product acts on a point from the right.

**The contract.** `"scene"` keeps the card's vertex and index buffers as members and builds one bottom level of them
with `opaque` false. It builds one top level of nineteen [[instances]] of it, one a row of `kLeaves`, each with
its transform.
It logs `19 leaves: a top level of N bytes`, and returns the first failure of a buffer, a build or a record.

Two choices the build needs, and why:

- **Not opaque.** `TriangleMeshDesc`'s `opaque` is true unless set ([Lesson 114](lesson:114#step-8), Step 8), and
  `DescribeTriangles` gives an opaque mesh `VK_GEOMETRY_OPAQUE_BIT_KHR`. A triangle of opaque geometry is a hit the
  moment a ray crosses it, and no any-hit shader sees it (Step 3).
- **Three usages, and kept.** The build reads the two buffers by their device addresses, so each has the build's two
  usages, build input read only and shader device address. The hit shaders will read them too, through the set, as
  storage buffers (Step 13): a third usage, and members, because a descriptor must name a buffer that still exists
  when a trace reads it.

`MakeInstance` refusing a record is returned as `Failed()` with `ErrorCode::InvalidArgument`.

@byhand
Q: The card's normal, (0, 1, 0) as a direction (w = 0), through the whole product?
A: (0.087, 0, 0.492): towards the camera, and 0.5 long, because the scale acts on directions too.
Q: The tilt applied before the spin?
A: The centre stays at (-0.36, -0.14, -0.95); only the slant changes, the normal to (0.075, 0.043, 0.492). Every check passed (run a24): no check sees it, so the README's order is checked only by reading.
Q: `opaque` left at its default?
A: Every card comes out a pale grey pane with a leaf printed on it. "Through the near card's clear corner, the sky" and "Through another card's clear corner, the leaf behind it" fail, 4 of 6 (run a03). The layer reports nothing.
Q: The two buffers without storage-buffer usage?
A: Stage 4 stops: the layer reports each of the two descriptor writes, its message ending "but descriptorType is VK_DESCRIPTOR_TYPE_STORAGE_BUFFER." (`VUID-VkWriteDescriptorSet-descriptorType-00331`, run a11).

**Also required.** Both buffers members, not locals of `BuildScene`: checked only by reading.

**Write** the step `"scene"`, a private `BuildScene()`, and the members `vertices_`, `indices_`, `card_` and `scene_`.

@details Need a reminder? std::span of one object
A `std::span` is a [[view]] of objects that lie one after another, without copying them: a pointer and a count.
A span of count 1 views one object as a list of one.
@end

@nudge
Read the product from the right. Which matrix acts on the card first, and which last?

@nudge
`TriangleMeshDesc` has one member that decides whether an any-hit shader ever runs. What is it until you set it?

@mine

@seen Still stage 3. The scene is built when the app first runs, at Step 11.

## Step 10 · The leaf and its mip chain {think sim=10}

`Setup` gains a step `"leaf"`: the leaf's texture and the sampler that reads it. The texture, 128 by 128 texels,
all 8 levels of its mip chain made on the CPU, is copied into an image of the app's own and left where a shader
samples it. Level 0 is the README's `PaintLeaf`:

- the leaf green, its veins pale, and a fine chequer inside it, each texel 0.88 or 1.12 of the leaf's colour;
- around the leaf, clear texels, alpha 0, a pale grey.

Each next level is the mean of four texels of the one before ([Lesson 29](lesson:29#step-1), Step 1), and that
averages the chequer away:

```
Texel a = PaintLeaf(40u, 60u), b = PaintLeaf(41u, 60u);  // a.g 0.311, b.g 0.396: dark and light, 0.88 and 1.12
Texel c = PaintLeaf(40u, 61u), d = PaintLeaf(41u, 61u);  // c.g 0.397, d.g 0.312: the chequer, the row below
float g = (a.g + b.g + c.g + d.g) / 4.f;                 // 0.354: level 1's texel (20, 30), the chequer gone
long stored = std::lround(std::clamp(g, 0.f, 1.f) * 255.f);  // 90: its green byte
uint32_t bytes = (128u * 128u + 64u * 64u + 32u * 32u + 16u * 16u + 8u * 8u + 4u * 4u + 2u * 2u + 1u) * 4u;  // 87380
```

**The contract.** `"leaf"` makes the image (128 by 128, `R8G8B8A8_UNORM`, 8 levels, sampled and transfer-destination
usage), fills every level from one staging buffer in one `ImmediateSubmit`, leaves it in `SHADER_READ_ONLY_OPTIMAL`,
and logs `the leaf: 8 levels from 128 x 128, 87380 bytes`. It makes a sampler, linear within a level and between two
levels, clamped to the edge; a failure of the image, the staging buffer or the copy is returned.

The levels are worked in `float`, alpha too, each from the level before, down to 1 by 1. Each texel is stored only at
the end, as four bytes, red in the lowest, each channel clamped to 0 to 1, times 255 and rounded, as the trace's
green.
The bytes of all 8 levels go one after another into the staging buffer, level 0 first, with one `VkBufferImageCopy` a
level at the level's offset (`MakeBufferImageCopy` in `Resources/ImageView.hpp`). `ImmediateSubmit`
([Lesson 15](lesson:15#step-16), Step 16) records the image's move to `TRANSFER_DST_OPTIMAL`, one
`vkCmdCopyBufferToImage` of the eight regions, and its move to `SHADER_READ_ONLY_OPTIMAL`, the layout a sampled image
is read in ([Lesson 26](lesson:26#step-14), Step 14). It waits, so the staging buffer may go when it returns. Linear
filtering mixes the four nearest texels of a level ([Lesson 28](lesson:28#step-3), Step 3). The card is clear all round
but for the stalk's four texels at the bottom edge: repeating would blend those into the top edge, by the leaf's tip,
so the sampler clamps. No run here used a repeating sampler: checked only by reading.

@byhand
Q: Where in the staging buffer does level 3 start?
A: At byte 86016: levels 0, 1 and 2 hold 16384 + 4096 + 1024 texels, four bytes each.
Q: Only level 0 copied, the image still of 8 levels?
A: 3 of 6 (run a20). The far leaf, read at level 2.78, is cut away and its region comes out sky, mean brightness 0.8647. "A leaf's middle", read at level 0.33 (`renders/levels.out`), comes out rgb(88, 135, 46) for rgb(113, 163, 61). Levels never written have no defined contents: here they read as if dark and clear, judging by the colours that came out, and another GPU may give anything.
Q: An image of one level, only level 0 copied?
A: `textureLod` clamps the level to the levels the view holds. Every leaf is read from level 0, and the far leaf shimmers, its region's spread 0.0800 where the chain gives 0.0218 (`renders/regions.out`): 5 of 6 (run a21).
Q: The image without sampled usage?
A: Stage 4 stops (run a16). The layer reports the copy's second barrier, "newLayout (VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) is not compatible with" the image's usage, only `VK_IMAGE_USAGE_2_TRANSFER_DST_BIT_KHR`. An image made only for copies has no view (`Resources/Image.hpp`), so the set is written with none, and the trace reads a descriptor of no view.
Q: The barrier to `SHADER_READ_ONLY_OPTIMAL` left out?
A: At the submit the layer reports each of the 8 levels, "current layout is VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL": 8 errors, and stage 4 stops (run a15). The frames never move the leaf, so `ImmediateSubmit` is its only place.
Q: The sampler's filter nearest?
A: The near leaf, read at level -0.74 (a texel covering 1.7 pixels), shows its chequer as hard blocks. Its region's spread is 0.0220, three times the reference's 0.0073 (`renders/regions.out`), and "A leaf's middle" [[moves]] too: 4 of 6 (run a13).
Q: The sampler taking the nearest level, not a blend of two?
A: Every check passes (run a22): checked only by reading.

**Write** the step `"leaf"`, a private `MakeLeaf()`, the members `leaf_` and `sampler_`, and the README's given part
(`kSide`, `kLevels`, `Texel` and `PaintLeaf`) in the unnamed namespace.

@details Need a reminder? std::lround and std::clamp
`std::lround(x)` rounds to the nearest whole number, a half away from zero, and returns a `long`. `std::clamp(x, lo,
hi)` gives `lo` below the range, `hi` above it, and `x` inside it.
@end

@nudge
A level's copy names the offset where its bytes start in the staging buffer. Do you know it before or after you append
them?

@nudge
`vkCmdCopyBufferToImage` takes a count of regions. How many does the chain need?

@mine

@seen Still stage 3. The leaf is first made when the app first runs, at Step 11.

## Step 11 · The any hit: the clear texels cut away {think sim=11}

`Shaders/leaf.rahit`, new: the any-hit shader, this lesson's own. It runs for a candidate, a triangle of a card that a
ray crosses, and decides whether that candidate is a hit. `RunApps` checks it from now on (stage 3) and runs the app.

**The maths, whole.** The decision: where the leaf's alpha at the point crossed is below 0.5, the candidate is ignored
(`ignoreIntersectionEXT`); otherwise the shader returns, and the candidate is a hit. The traversal hands the any hit
each candidate in no fixed order, perhaps more than once (Step 1);
the alpha at a point is the same every time, so the decision is too.
`terminateRayEXT` would keep the candidate and end the traversal at once, so the candidate found first, not the
nearest, would win. An ignored candidate is as if the triangle were not there for this ray: the traversal goes on to
the triangles behind, the other cards and, if none is kept, the miss shader.

@figure flow

The point crossed: the shader is told `gl_PrimitiveID`, the triangle's number in the card's geometry, 0 or 1, and
`bary`. Corner k of the triangle is vertex `indices[3 gl_PrimitiveID + k]`. Each vertex is a `Common::Vertex3D`, 8
floats (position 3, normal 3, uv 2), which the shader reads as one array of floats, so a vertex's uv is floats
`8 index + 6` and `8 index + 7`. The coordinate at the point is the three corners' uvs blended by the weights:
`uv0 (1 - bary.x - bary.y) + uv1 bary.x + uv2 bary.y` (Step 5's figure).

The level: a fragment shader's `texture()` works the level out from how fast the coordinate changes from one pixel to
the next, which needs neighbouring pixels ([Lesson 29](lesson:29#step-8), Step 8). A ray tracing shader has none, so
`textureLod` is given the level ([Lesson 29](lesson:29#step-7), Step 7). One pixel covers an angle of
`2 kTanHalf / height` near the picture's centre. At the distance of the point crossed, `gl_HitTEXT`, that is
`gl_HitTEXT` times the angle across. A card has 256 texels a unit (128 across 0.5). The level is the log2 of the
texels one pixel covers: one level each time they double. The cards face the camera nearly enough for their slant to
be left out.

The card's second triangle, at the hit attribute (0.25, 0.5), and the near leaf's level, worked on the CPU:

```
Common::Mesh card = Common::MakePlane(1.f, 1u);    // uv (0, 0), (1, 0), (0, 1), (1, 1); indices 0 2 1, 1 2 3
uint32_t primitive = 1u;                           // gl_PrimitiveID: the card's second triangle
glm::vec2 bary{0.25f, 0.5f};                       // the hit attribute: corner 1's weight, corner 2's
uint32_t v0 = card.indices[3u * primitive + 0u];   // 1: corner 0 is vertex 1
uint32_t v1 = card.indices[3u * primitive + 1u];   // 2
uint32_t v2 = card.indices[3u * primitive + 2u];   // 3
const float* floats = &card.vertices[0].position.x;  // the buffer as the shader reads it: 8 floats a vertex
glm::vec2 uv0{floats[8u * v0 + 6u], floats[8u * v0 + 7u]};  // (1, 0): floats 14 and 15
glm::vec2 uv1{floats[8u * v1 + 6u], floats[8u * v1 + 7u]};  // (0, 1): floats 22 and 23
glm::vec2 uv2{floats[8u * v2 + 6u], floats[8u * v2 + 7u]};  // (1, 1): floats 30 and 31
glm::vec2 uv = uv0 * (1.f - bary.x - bary.y) + uv1 * bary.x + uv2 * bary.y;  // (0.75, 0.75): weights 0.25, 0.25, 0.5
float pixel = 2.f * 0.40f / 360.f;                 // 0.00222: the angle one pixel covers, 360 rows
float level = std::log2(1.053f * pixel * 256.f);   // -0.74: the near leaf, 1.053 away, 0.599 texels a pixel
```

A level below 0 means the leaf is magnified: one texel covers 1.7 pixels.

@question 0.25 0
**Another point.** The card's first triangle, at the hit attribute (0.5, 0.25). The coordinate's u?
@hint
The first triangle's corners are vertices 0, 2 and 1. Which weight goes with which corner?
@worked
Corner 0 is vertex 0, uv (0, 0), weight 1 - 0.5 - 0.25 = 0.25. Corner 1 is vertex 2, uv (0, 1), weight 0.5. Corner 2
is vertex 1, uv (1, 0), weight 0.25. u = 0.25 × 1 = 0.25, and v = 0.5 × 1 = 0.5.
@end

@question 22 0
**The float.** Which float of the vertex buffer holds the u of that triangle's corner 1?
@hint
Corner 1 of triangle 0 is `indices[1]`.
@worked
`indices[1]` is vertex 2: float 8 × 2 + 6 = 22.
@end

@question 2.78 0.01
**The far leaf.** A point crossed 12.109 away, at 360 rows. Its level?
@hint
The trace's `level` line, with 12.109 for 1.053.
@worked
12.109 × 0.00222 × 256 = 6.89 texels a pixel, and log2 6.89 = 2.78: between levels 2 and 3, where the chequer is
averaged away and the veins nearly so.
@end

@question -1.74 0.01
**A taller picture.** The near leaf again, 1.053 away, with the app run at 720 rows. Its level?
@hint
What happens to the angle one pixel covers?
@worked
It halves, so the texels a pixel halve: one level lower, -0.74 - 1 = -1.74.
@end

@question 8.81 0.01
**Without the angle.** The far leaf's level worked out as `log2(gl_HitTEXT * kTexelsPerUnit)`, the pixel's angle left
out. How many levels too coarse?
@hint
log2 of a product is the sum of the [[logs]].
@worked
log2(12.109 × 256) = 11.60, against 2.78: 8.81 levels, the log2 of the angle left out. Read from the smallest levels,
whose mean alpha is below one half, the leaves are cut away (run a19, 3 of 6).
@end

**Write** `leaf.rahit`:

- version 460 with the extension `GL_EXT_ray_tracing` required;
- the README's declarations for it (the leaf at binding 2, the vertices and the indices at bindings 3 and 4, the hit
  attribute `bary`);
- its two constants, `kTanHalf` and `kTexelsPerUnit`.

Its edge cases:

- `bary.x` is corner 1's weight, not corner 0's;
- `gl_PrimitiveID` is an `int`, the indices `uint`;
- an alpha of exactly 0.5 is kept, only below it ignored;
- a level below 0 is given to `textureLod` as it is;
- `ignoreIntersectionEXT` is a statement, like `return`, not a function;
- and never `terminateRayEXT`.

@byhand
Q: The trace's point, (0.75, 0.75): does the any hit keep it?
A: No. It lies in texel (96, 96), a clear one, alpha 0, so the candidate is ignored and the ray goes on behind the card. The @question's point, the first triangle at hit attribute (0.5, 0.25), has the coordinate (0.25, 0.5): texel (32, 64), on the leaf, alpha 1, so it is kept.
Q: Ignored where the alpha is 0.5 or more?
A: Every card comes out a pane with a leaf-shaped hole: 2 of 6 (run a07).
Q: `terminateRayEXT` in place of the ignore?
A: Stage 3 fails both of its checks of that, "The any hit ignores the clear texels" and "And never ends the ray": 1 of 3 (run a01).
Q: `ignoreIntersectionEXT` written as a call, with brackets?
A: The compiler stops: "syntax error, unexpected LEFT_PAREN, expecting SEMICOLON" (glslangValidator, `renders/glsl.out`), at stage 3 (run a02).
Q: The vertex read as a `std430` struct of a `vec3`, a `vec3` and a `vec2`?
A: The second `vec3` starts at 16 bytes, not 12 ([Lesson 88](lesson:88#step-2), Step 2), and the struct's size rounds up to 48: 12 floats a vertex, the uv at 8 and 9. The leaves come out broken, 2 of 6 (run a10).
Q: The weights given to corners 0, 1 and 2 as `bary.x`, `bary.y` and the rest, in both hit shaders?
A: Every card is cut and coloured in the wrong places, 1 of 6 (run a08): Step 4's mistake, measured again here.
Q: The level the texels a pixel itself, without the log2?
A: Stage 3 stops at "The level is worked out by hand: the power of two of texels a pixel" (run a18).
Q: The any hit at level 0, the closest hit at the level worked out?
A: Every check passes (run a23). Read both at one level, so that what the any hit keeps is what the closest hit colours: checked only by reading.

@nudge
The shader is told which triangle, not its corners. Where are the corners' numbers, and where their coordinates?

@nudge
How many texels does one pixel cover when the level comes out 0?

@nudge
To keep a candidate, what does the shader do?

@mine

@seen Stage 3 passes: the any hit ignores, never terminates, and works its level out with log2. The app runs for the first time and still clears the target, so every check of the picture reads rgb(178, 199, 219), the horizon's 0.70, 0.78 and 0.86 as bytes. Two of them pass on it: a picture of one colour has no spread at all, so both regions read as even as the reference's. "A far leaf is there" is what keeps a blank picture from passing them.

## Step 12 · The camera, the sky and the closest hit {think sim=12}

Three shaders, new, in `Source/Shaders/`. `camera.rgen` is Lesson 120 App A's camera ([Lesson 120](lesson:120#step-10),
Step 10): one ray through the centre of each pixel, y turned over, and every channel stored through the sRGB curve
([Lesson 120](lesson:120#step-12), Step 12). `sky.rmiss` colours a ray that meets nothing, or only clear texels, from
`kHorizon` to `kZenith` by how high it points. `leaf.rchit` colours the nearest leaf the any hit kept. The sky seen
through the near card's clear corner, at the pixel the first check reads, as the camera and the sky work it out:

```
glm::vec2 screen = glm::vec2(35.5f / 640.f, 230.5f / 360.f) * 2.f - 1.f;  // (-0.889, 0.281): pixel (35, 230)
glm::vec3 direction = glm::normalize(glm::vec3(screen.x * (640.f / 360.f) * 0.40f, -screen.y * 0.40f, -1.f));
float up = std::clamp(direction.y * 2.f + 0.4f, 0.f, 1.f);                // 0.211: a little below the horizon
glm::vec3 sky = glm::mix(glm::vec3(0.70f, 0.78f, 0.86f), glm::vec3(0.16f, 0.34f, 0.72f), up);  // (0.586, 0.687, 0.830)
glm::vec3 stored{Encode(sky.r), Encode(sky.g), Encode(sky.b)};           // bytes 201, 216, 235: the check's colour
```

(`direction` is (-0.532, -0.094, -0.841); `Encode` is the camera's sRGB curve.)

**The contract.** `camera.rgen` is Lesson 120's from `kEye` at the origin, its trace's flags `gl_RayFlagsNoneEXT` and
its greatest distance 100. `sky.rmiss` writes `mix(kHorizon, kZenith, up)`; `leaf.rchit` writes the `rgb` of the leaf
read with `textureLod` at the any hit's coordinate and level.

The one change in the camera that matters is the flag: a ray's flags can overrule the geometry's, and
`gl_RayFlagsOpaqueEXT` makes every triangle opaque to that ray, so none reaches the any hit (Step 3). By the time the
closest hit runs, the any hit has ignored every clear candidate, so the point hit is on a leaf. The near leaf is read
at level -0.74, magnified, the one 12 away at 2.78.

@byhand
Q: The camera's ray traced with `gl_RayFlagsOpaqueEXT`?
A: Every card comes out a pane: 4 of 6, the two clear-corner checks failing (run a04), as Step 3 measured.
Q: The weights on the wrong corners in the closest hit only?
A: The leaves are cut in the right places and coloured from the wrong texels, pale grey where those are clear: 2 of 6 (run a09).
Q: Both hit shaders at level 0 always?
A: The far leaf shimmers, its region's spread 0.0800, almost four times the reference's 0.0218 (`renders/regions.out`): 5 of 6 (run a17).

**Also required.** The README's declarations and constants for each of the three. Each shader stands on its own, so
`leaf.rchit` repeats the any hit's coordinate and level. Its incoming payload `colour` is a variable it writes, not a
value it returns.

**Write** `camera.rgen`, `sky.rmiss` and `leaf.rchit`.

@nudge
Your Lesson 120 camera: which three things change here?

@mine

@seen Nothing changes yet: the pipeline that loads the three is Step 13's.

## Step 13 · The set, the pipeline, the binding table and the trace {think sim=13}

`Setup` gains four steps, `"picture"`, `"set"`, `"pipeline"` and `"binding table"`, and each frame traces one ray a
pixel and blits the picture onto the target. The table has three records, one a region: ray generation, miss and hit.
Laid out from this GPU's numbers (Lesson 119's `renders/make.out` printed them):

```
VkDeviceSize handleSize = 32u, handleAlignment = 16u, base = 32u;          // this GPU's
VkDeviceSize stride = RayTracing::AlignUp(handleSize, handleAlignment);    // 32: one record
VkDeviceSize region = RayTracing::AlignUp(stride, base);                   // 32: a region of one record
VkDeviceSize missAt = region, hitAt = 2u * region, bytes = 3u * region;    // 32, 64, 96: the log line's
```

(`RayTracing::AlignUp`, [Lesson 114](lesson:114#step-10), Step 10, rounds a value up to a multiple of the alignment.)

**The contract.** `"picture"`, the trace and the blit are Lesson 120 App A's ([Lesson 120](lesson:120#step-11),
Step 11). The set has five bindings; the pipeline four stages and three groups, the third **a hit group of two
shaders**, recursion depth 1; the table is as traced, and logs `the binding table: 96 bytes, the miss record at 32, the
hit record at 64`.

| Binding | What | Type | Stages |
|---|---|---|---|
| 0 | the picture, in `GENERAL` | storage image | ray generation |
| 1 | the top level | acceleration structure | ray generation |
| 2 | the leaf and its sampler, in `SHADER_READ_ONLY_OPTIMAL` | combined image sampler | any hit, closest hit |
| 3, 4 | the card's vertices, its indices | storage buffer | any hit, closest hit |

A binding is visible only to the stages its [[layout]] names, and both hit shaders read 2 to 4. The groups, in the
order added: 0 a general group of `camera.rgen`, 1 a general group of `sky.rmiss`, 2 a triangle hit group.
`AddTriangleHitGroup` takes the closest hit first and the any hit second ([Lesson 119](lesson:119#step-9), Step 9): one
group, one record of the table, and the any hit and the closest hit come with it. Each region starts on a multiple of
the base alignment, so the table is placed at the first multiple of 32 in its buffer, as Lesson 120's was.

@byhand
Q: A GPU whose base alignment is 64, the handle as here?
A: Each region is 64: the miss record at 64, the hit record at 128, 192 bytes. The table follows the device's own numbers.
Q: The hit group of the closest hit alone?
A: Every card comes out a pane, 4 of 6 (run a05).
Q: The any hit given first, the closest hit second?
A: `Build` refuses, "group 2: its closest hit, stage 3, is an any-hit stage" and "group 2: its any hit, stage 2, is a closest-hit stage". `Setup` fails at its pipeline step, exit code 1 (run a06).
Q: Bindings 2 to 4 for the closest-hit stage only?
A: Stage 4 stops: the layer reports the any-hit stage's use of each of the three, as "uses descriptor [Set 0, Binding 4, variable "Indices"] (VK_DESCRIPTOR_TYPE_STORAGE_BUFFER) but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR" (`VUID-VkRayTracingPipelineCreateInfoKHR-layout-07988`, run a12).
Q: The leaf's descriptor written with the layout `GENERAL`?
A: At the submit the layer reports each of the 8 levels, "to be in layout VK_IMAGE_LAYOUT_GENERAL--instead, current layout is VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL": 8 errors, and stage 4 stops (run a14). It names the rule {os|`VUID-vkCmdDraw-None-09600`; registry 1.4.357 has the same rule for this command as `VUID-vkCmdTraceRaysKHR-None-09600`|`VUID-vkCmdTraceRaysKHR-None-09600`}.

**Also required.** Recursion depth 1: no shader here traces from inside a trace; checked only by reading. Each
region's start a multiple of the base alignment, and the ray generation region's size its stride
(`VUID-vkCmdTraceRaysKHR-pRayGenShaderBindingTable-03682`, `VUID-vkCmdTraceRaysKHR-size-04023`;
[Lesson 120](lesson:120#step-11), Step 11).

**Write** the four steps, their functions `MakePicture()`, `MakeSet()`, `MakePipeline()` and `MakeTable()`, their
members, the group numbers, and the frame's trace and blit in place of the clear.

@nudge
`AddTriangleHitGroup(a, b)`: which of `a` and `b` is the closest hit?

@nudge
Which stages read bindings 2 to 4, and which bindings does the ray generation stage need?

@mine

@seen

## Step 14 · App B: the app, and a device that can trace rays {quick sim=14}

App B's first form is App A's three files as they stood after Step 8, the class renamed `Ball`, and the clear to App
B's horizon:

```
VkClearColorValue kHorizon{{0.62f, 0.72f, 0.84f, 1.f}};   // App B's horizon: the capture's bytes 158, 184, 214
```

**The contract.** `Setup` runs App A's `"device"`. Each frame clears the whole target to `kHorizon`, leaves it in
`FinalLayout()`, and submits once.

**Also required.** The class `Apps::Ball`, final, in `Source/Ball.hpp` and `Source/Ball.cpp`, `main.cpp` only running
it.

**Write** `main.cpp`, `Ball.hpp` and `Ball.cpp`.

@mine

@seen The framework and the app build. Stage 3 needs `Shaders/surface.rchit`, Step 16's.

## Step 15 · The ball and the green {think sim=15}

`Setup` gains a step `"scene"`: two bottom levels, the ball and the green, and one top level of the two. The ball is
`Common::MakeSphere(1, 16, 8)`, few triangles on purpose; its own space is not the world's, because its transform tips
it and turns it:

```
Common::Mesh sphere = Common::MakeSphere(1.f, 16u, 8u);  // 153 vertices: 9 rings of 17
size_t triangles = sphere.indices.size() / 3u;           // 224: 16 x 8 squares of two, less 16 at each pole
const glm::mat4 one{1.f};
glm::vec4 pole{0.f, 1.f, 0.f, 0.f};                                          // the ball's own up, its top pole
pole = glm::rotate(one, glm::radians(30.f), glm::vec3{1.f, 0.f, 0.f}) * pole;  // (0, 0.866, 0.5): tipped
pole = glm::rotate(one, glm::radians(20.f), glm::vec3{0.f, 1.f, 0.f}) * pole;  // (0.171, 0.866, 0.470): turned
```

Each ring is 17 vertices because the seam's are there twice, at u 0 and u 1. Each triangle is flat: only its corners
lie on the sphere, and each corner carries the sphere's own normal there, which the closest hit will blend (Step 16).

**The contract.** `"scene"` builds the ball's bottom level from buffers kept as members, and the green's,
`Common::MakePlane(1, 1)`, from buffers that may go when `BuildScene` returns, both left opaque. One top level holds
two [[instances]]: the ball, [[moved]] to (0, 1, -4.5) after the two turns, custom index 0; the green, scaled by
200, custom index 1. It logs `the ball, 224 triangles, on the green: a top level of N bytes`.

One closest-hit shader colours both [[surfaces]] and tells them apart by `gl_InstanceCustomIndexEXT`, as Lesson 120's
materials were ([Lesson 120](lesson:120#step-10), Step 10). Only the ball's buffers are read by a shader, so only they
are members; all four have the three usages of App A's card (Step 9).

@byhand
Q: The two turns the other way round, about y first, then about x?
A: The pole goes to (0, 0.866, 0.5): the light and the dimples fall elsewhere, and four checks fail, 4 of 8 (run b22).
Q: The custom indices the other way round?
A: The ball comes out grass, rgb(96, 150, 70), the green near white, rgb(250, 249, 241): 0 of 8 (run b24).
Q: The ball's two buffers without storage-buffer usage?
A: Stage 4 stops: the layer reports both writes, "but descriptorType is VK_DESCRIPTOR_TYPE_STORAGE_BUFFER." (`VUID-VkWriteDescriptorSet-descriptorType-00331`, run b07).

**Also required.** The ball's buffers kept as members: a buffer a descriptor names must still exist when a trace reads
it; checked only by reading.

**Write** the step `"scene"`, a private `BuildScene()`, the members `ballVertices_`, `ballIndices_`, `ball_`, `green_`
and `scene_`, and the custom indices `kBall` and `kGreen`.

@details Need a reminder? A lambda that fills what it is given
A lambda written inside a function, `[&](...) { ... }`, can use that function's variables (`&`: by [[reference]]).
Given a reference to an `std::optional`, it can fill the caller's own: one lambda can then build both meshes, each
into its
own buffers.
@end

@nudge
The ball's buffers must outlive `BuildScene`; the green's need not. Where does each pair live?

@nudge
Read the ball's transform from the right: which turn acts first?

@mine

@seen Still stage 3.

## Step 16 · The camera, the sky, and normals from barycentrics {think sim=16}

Three shaders, new, in `Source/Shaders/`:

- `camera.rgen`, App A's camera from 1.2 above the green, traced with `gl_RayFlagsOpaqueEXT` as in Lesson 120, since
  nothing here needs an any hit, and greatest distance 1000;
- `sky.rmiss`, the sky;
- and `surface.rchit`, the closest hit of the ball and the green, this lesson's own.

`RunApps` checks `surface.rchit` from now on.

The camera and the sky are plumbing, App A's with App B's numbers: the README's horizon and zenith, and a sky that
turns blue faster above the horizon. One pixel near the top of the picture, as the camera and the sky work it out:

```
glm::vec2 screen = glm::vec2(320.5f / 640.f, 40.5f / 480.f) * 2.f - 1.f;   // (0.002, -0.831): pixel (320, 40)
glm::vec3 direction = glm::normalize(glm::vec3(screen.x * (640.f / 480.f) * 0.40f, -screen.y * 0.40f, -1.f));
float up = std::sqrt(std::clamp(direction.y * 2.5f, 0.f, 1.f));           // 0.888: high in the sky
glm::vec3 sky = glm::mix(glm::vec3(0.62f, 0.72f, 0.84f), glm::vec3(0.12f, 0.28f, 0.66f), up);  // (0.176, 0.329, 0.680)
glm::vec3 stored{Encode(sky.r), Encode(sky.g), Encode(sky.b)};             // bytes 116, 155, 215
```

(`Encode` is the camera's sRGB curve, as in Step 12. The finished app's capture holds rgb(116, 155, 215) at that pixel:
`renders/skypixel.out`.)

**The maths, whole.** The ball's corners, as App A's any hit found them (Step 11): corner k is vertex
`indices[3 gl_PrimitiveID + k]`, and its 8 floats are its position, its normal and its uv. The weights:
`w = (1 - bary.x - bary.y, bary.x, bary.y)` for corners 0, 1 and 2. The normal at the point hit is the corners'
normals blended by `w`, then made of length 1: a blend of unit vectors is a little shorter than 1 between them.

Why it looks round: each corner's normal is the sphere's at that corner. Blended, the normal turns smoothly across a
triangle and arrives at its edge as the next triangle's own blend there, so the light has no edge to show. The
triangle's flat normal, the cross product of its edges, is one direction for the whole face, and every face shows. Only
the outline stays the triangles' own: the blended normal changes the light, not where a ray meets the ball.

Into the world: `gl_ObjectToWorldEXT` is the instance's transform, four columns of three; its first three columns, a
`mat3`, turn a direction from the ball's space into the world's. For a turn and a move with no scale, that turns a
normal rightly too. A scale that is not the same along every [[axis]] would need another matrix for normals: the
inverse of this one, transposed. The light: `kBallColour (kSkyLight + kSunLight max(N . kSunDirection, 0))`.

The green: its normal is straight up, so its sunlight is the sun's height, `kSunDirection.y`; its stripes are whole
numbers of `kStripeWide` along x, odd and even, `kGrass[int(floor(point.x / kStripeWide)) & 1]`.

One triangle near the top of the ball, at its middle, worked on the CPU:

```
Common::Mesh sphere = Common::MakeSphere(1.f, 16u, 8u);
const glm::mat4 one{1.f};
uint32_t primitive = 40u;                                     // a triangle near the top of the ball
const Common::Vertex3D& c0 = sphere.vertices[sphere.indices[3u * primitive + 0u]];  // normal (-0.383, 0.924, 0)
const Common::Vertex3D& c1 = sphere.vertices[sphere.indices[3u * primitive + 1u]];  // (-0.707, 0.707, 0)
const Common::Vertex3D& c2 = sphere.vertices[sphere.indices[3u * primitive + 2u]];  // (-0.354, 0.924, 0.146)
glm::vec3 w{1.f / 3.f, 1.f / 3.f, 1.f / 3.f};                 // the middle of the triangle
glm::vec3 blend = c0.normal * w.x + c1.normal * w.y + c2.normal * w.z;  // (-0.481, 0.852, 0.049): 0.979 long
glm::vec3 n = glm::normalize(blend);                          // (-0.491, 0.870, 0.050)
glm::vec3 flat = glm::normalize(glm::cross(c1.position - c0.position, c2.position - c0.position));  // (-0.552, 0.826, 0.110)
glm::mat3 toWorld{glm::rotate(one, glm::radians(20.f), glm::vec3{0.f, 1.f, 0.f}) *
                  glm::rotate(one, glm::radians(30.f), glm::vec3{1.f, 0.f, 0.f})};  // Step 15's two turns
glm::vec3 N = glm::normalize(toWorld * n);                    // (-0.298, 0.728, 0.617): into the world
```

(`toWorld` is the first three columns of Step 15's transform, the part `mat3(gl_ObjectToWorldEXT)` keeps: the move
drops out. `flat` is 5.5 degrees from `n`: at the middle, the face is turned from the sphere by that much.)

@question 0.981 0.001
**Halfway along an edge.** The same triangle at the hit attribute (0.5, 0): halfway from corner 0 to corner 1. The
blend's length, before it is made of length 1?
@hint
The weights are (0.5, 0.5, 0): the mean of `c0.normal` and `c1.normal`.
@worked
The two normals are 22.5 degrees apart; their mean is cos 11.25° = 0.981 long. The middle of the triangle, three
normals apart, is shorter still: 0.979.
@end

@question 0.707 0.001
**At a corner.** The hit attribute (1, 0). The blended normal's y?
@hint
Which corner has all the weight?
@worked
Corner 1's: w = (0, 1, 0), and the blend is its normal, (-0.707, 0.707, 0), with y 0.707. At a corner the blend is that
corner's normal, whichever triangle the ray hit.
@end

@question 0.972 0.001
**The sun.** `N . kSunDirection` at the trace's point, with `kSunDirection` (-0.5025, 0.7035, 0.5025)?
@hint
-0.298 × -0.5025 + 0.728 × 0.7035 + 0.617 × 0.5025.
@worked
0.150 + 0.512 + 0.310 = 0.972: the point faces the sun almost squarely.
@end

@question 0.884 0.001
**Left in the ball's own space.** The same dot product with `n` in place of `N`?
@hint
-0.491 × -0.5025 + 0.870 × 0.7035 + 0.050 × 0.5025.
@worked
0.247 + 0.612 + 0.025 = 0.884: darker than it should be here, and elsewhere lighter. Left in the ball's space, the
ball is lit as if it were not turned (run b03, 3 of 8).
@end

**Write** `camera.rgen` (App A's, `kEye` at (0, 1.2, 0), the flags `gl_RayFlagsOpaqueEXT`, greatest distance 1000),
`sky.rmiss` (the README's colours, `up` as traced above), and `surface.rchit` as the README declares it. Leave out
`scene`, `sunSeen` and the dimples' three constants (Steps 17 and 19). Its edge cases:

- `bary.x` is corner 1's weight;
- the blend made of length 1 before it is turned, and `N` after;
- the green's stripe number may be negative, and `& 1` still gives 0 or 1;
- the green returns before the ball's corners are read, because the index buffer bound is the ball's.

@byhand
Q: The triangle's flat normal, the `cross()` of its edges, in place of the blend?
A: Every triangle shows as a flat face. "Between the dimples, the ball is round, not cut into faces" reads rgb(142, 148, 155) for rgb(182, 185, 185), and the dimples' walls move with it: 4 of 8 (run b01).
Q: The weights given to corners 0, 1 and 2 as `bary.x`, `bary.y` and the rest?
A: "Each corner's normal has its own weight" reads rgb(127, 135, 144) for rgb(196, 198, 196), and the light and the dimples break up along the triangles: 3 of 8 (run b02).
Q: `gl_InstanceID` in place of `gl_PrimitiveID`?
A: Stage 3 stops at "The closest hit finds the triangle it hit", which looks for the built-in `PrimitiveId` (run b04). `gl_InstanceID` is the instance's number, 0 for the ball.
Q: The vertex read as a `std430` struct?
A: 12 floats a vertex, the normal from 4 and the uv from 8 (Step 11's answer): six of the eight checks fail, 2 of 8 (run b05).
Q: Neither the blend nor `N` made of length 1?
A: Every check passes (run b06): the corners' normals are this close together, and the blend is within a few per cent of 1 (0.979 at a middle). Checked only by reading.

@nudge
Which of the three weights is `bary.x`?

@nudge
`gl_ObjectToWorldEXT` is a `mat4x3`. Which part of it turns a direction?

@mine

@seen Stage 3 stops at its second check, "The tangent frame's B is square to N and T": the cross product is Step 17's. `RunApps` checks a shader's instructions before it runs the app.

## Step 17 · Dimples: a frame from the triangle's edges {think sim=17}

`surface.rchit` again: the dimples. A normal map worked out from the texture coordinate gives a normal in tangent space
at each point of the ball:

- x along T, the way u grows;
- y along B, the way v grows;
- z out of the [[surface]].

The shader builds the triangle's frame from its edges, turns the map's normal into the world with it, and lights the
ball by that normal in place of N.

**The maths, whole.** The coordinate at the point hit is the corners' uvs blended by `w`, as App A's. The map: the
ball's uv is cut into 24 cells around and 12 from pole to pole; in a cell, `d = fract(uv kDimples) - 0.5` runs from
-0.5 to 0.5 each way from its centre. Within `kDimpleRadius`, 0.38, of the centre is a dimple, a shallow cup, whose
normal tilts towards the centre, `normalize(-d kDimpleSlope, 1)` with `kDimpleSlope` 1.5; elsewhere the map's normal
is (0, 0, 1).

The frame: [Lesson 33](lesson:33#step-5), Step 5, found dP/du and dP/dv from how the position and the coordinate change
from one pixel to the next. A ray tracing shader has no next pixel, but it has the triangle's own two edges,
`e1 = p1 - p0` and `e2 = p2 - p0`, and their changes of coordinate, `d1 = uv1 - uv0` and `d2 = uv2 - uv0`. Each edge is
dP/du times its change of u plus dP/dv times its change of v: two equations in two unknowns, solved by Cramer's rule
(each unknown a ratio of two determinants), with `det = d1.x d2.y - d2.x d1.y`.

@figure frame

T is dP/du less its part along N, made of length 1 (Gram–Schmidt, Lesson 33, Step 5). B is `cross(N, T)` or its
opposite, the one that points the way v grows, dP/dv ([Lesson 33](lesson:33#step-6), Step 6, the handedness). dP/du
and dP/dv are directions in the ball's space: `toWorld` turns them, as it turns n, before T and B are made. The shading
normal is `normalize(T m.x + B m.y + N m.z)` for the map's normal m, and lights the ball as N did.

Step 16's triangle, its frame worked on the CPU in the ball's own space (a turn changes no angle, so the signs are the
same in the world):

```
glm::vec3 e1 = c1.position - c0.position, e2 = c2.position - c0.position;  // (-0.324, -0.217, 0), (0.029, 0, 0.146)
glm::vec2 d1 = c1.uv - c0.uv, d2 = c2.uv - c0.uv;                          // (0, 0.125), (0.0625, 0)
float det = d1.x * d2.y - d2.x * d1.y;                                     // -0.0078
glm::vec3 dPdu = (e1 * d2.y - e2 * d1.y) / det;                            // (0.466, 0, 2.343): round the ball
glm::vec3 dPdv = (e2 * d1.x - e1 * d2.x) / det;                            // (-2.595, -1.734, 0): down the ball
glm::vec3 T = glm::normalize(dPdu - n * glm::dot(n, dPdu));                // (0.172, 0.041, 0.984)
glm::vec3 B = glm::cross(n, T);                                            // (0.854, 0.492, -0.170): up the ball
float side = glm::dot(B, dPdv);                                            // -3.07: against dP/dv, so B = -B
```

`MakeSphere`'s v runs from the top pole down, so dP/dv points down the ball and `cross(N, T)` up it: here the test
turns B round.

@question -0.287 0.001
**Inside a dimple.** At `d` = (0.2, 0), the map's normal: its x?
@hint
`normalize(-0.2 × 1.5, 0, 1)`.
@worked
(-0.3, 0, 1) is 1.044 long: m = (-0.287, 0, 0.958). The normal tilts towards the cell's centre, to -x.
@end

@question 1 0
**At the rim.** At `d` = (0.38, 0), exactly the radius: the z of the map's normal?
@hint
"Within" the radius is strictly less than it.
@worked
`length(d)` is 0.38, not less than `kDimpleRadius`, so m = (0, 0, 1): z is 1.
@end

@question 0.1 0.001
**Which cell.** At uv (0.52, 0.3), `d`'s y?
@hint
0.3 × 12 = 3.6.
@worked
fract(3.6) - 0.5 = 0.1; and x: fract(12.48) - 0.5 = -0.02. `d` is 0.102 long: inside a dimple.
@end

@question 3.07 0.01
**The other way.** A mesh whose v ran from the bottom pole up, the same triangle otherwise. `side`?
@hint
Only dP/dv changes.
@worked
dP/dv points up the ball, the way `cross(N, T)` does: 3.07, and B is kept as it is. The test makes the frame right on
either mesh; a fixed sign is right on only one.
@end

**Write** in `surface.rchit` the dimples' three constants, a function `DimpleNormal(uv)`, the coordinate, the frame and
the shading normal, lit in place of N. Its edge cases:

- `d` exactly at the radius is outside;
- B turned round where `dot(B, V)` is below 0;
- T made square to N before B is made;
- dP/du and dP/dv turned into the world before T and B.

@byhand
Q: B taken as dP/dv made of length 1, no cross product?
A: Stage 3 stops at "The tangent frame's B is square to N and T", which looks for `GLSL.Cross`: 1 of 2 (run b23).
Q: B always `cross(N, T)`, the test left out?
A: The dimples' three checks fail: the upper wall rgb(213, 213, 209) for rgb(152, 157, 162), 5 of 8 (run b08). The walls swap, and the dimples look like bumps.
Q: B always minus `cross(N, T)`, no test?
A: Every check passes (run b09): on this ball the minus sign is right wherever a check can see. It would be wrong on a mesh of the other handedness, which is why the sign is worked out, never assumed.
Q: The map's normal used as if it were the world's, without the frame?
A: The ball is lit as if every point faced the camera, +z, tilted only by its dimple: five checks fail, 3 of 8 (run b10).
Q: u and v the other way round: T from dP/dv, the handedness from dP/du?
A: The tilt inside each dimple is mirrored across the cell's diagonal: "A dimple low on the ball" reads rgb(152, 157, 162) for rgb(113, 123, 134), 7 of 8 (run b11).
Q: T = dP/du made of length 1, not made square to N?
A: Every check passes (run b12): dP/du lies in the triangle's own plane, and the blended normal is never far from the triangle's own, so the part Gram–Schmidt takes away is small here. Checked only by reading.
Q: The map's y the other way, the dimple's normal tilted along -B?
A: The same picture as B the wrong way: 5 of 8 (run b13).

@details Deeper: a frame from each flat triangle
T comes from the flat triangle, so the next triangle's T is another, and a dimple that crosses a triangle's edge may
show a faint crease there ([Lesson 33](lesson:33#step-8), Step 8, is about seams). No check reads a dimple on an edge,
and no picture here was examined for one: checked only by reading. A model would store a tangent in each vertex and
blend it like the normal.
@end

@nudge
The two edges give two equations. What are the two unknowns, and which number divides both?

@nudge
Where must B point, and which vector says which way v grows?

@mine

@seen Stage 3 passes, both its checks. The app runs and still clears the target to the horizon's colour, rgb(158, 184, 214): none of the picture's eight checks passes yet. Step 18 traces.

## Step 18 · The set, the pipeline, the binding table and the trace {quick sim=18}

App A's four steps and frame (Step 13), for App B's shaders. The table is laid out for a count of miss records,
`kMissRecords`, 1 now; Step 19 makes it 2:

```
VkDeviceSize stride = 32u, base = 32u;                                          // this GPU's, as in Step 13
uint32_t kMissRecords = 1u;                                                     // the sky's record only
VkDeviceSize raygenSize = RayTracing::AlignUp(stride, base);                    // 32
VkDeviceSize missAt = raygenSize;                                               // 32
VkDeviceSize hitAt = RayTracing::AlignUp(missAt + kMissRecords * stride, base); // 64
VkDeviceSize bytes = hitAt + stride;                                            // 96: the log line
```

**The contract.** The set has four bindings: 0 the picture and 1 the top level for the ray generation stage, 2 and 3
the ball's vertices and indices, storage buffers, for the closest-hit stage. The pipeline has `camera.rgen`,
`sky.rmiss` and `surface.rchit`, two general groups and a hit group of the closest hit alone, recursion depth 1. The
table is as traced, the miss region `kMissRecords` strides long, and logs `the binding table: 96 bytes, the miss record
at 32, the hit record at 64` (`renders/step18.out`).

**Also required.** Bindings 2 and 3 for the closest-hit stage, the only one that reads them. For the ray generation
stage only, stage 4 stops on 2 errors, "uses descriptor [Set 0, Binding 2, variable "Vertices"]
(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER) but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_RAYGEN_BIT_KHR"
and the same for binding 3 (`VUID-VkRayTracingPipelineCreateInfoKHR-layout-07988`, run b25).

**Write** the four steps, their functions and members, the group numbers and `kMissRecords`, and the frame's trace and
blit in place of the clear.

@mine

@seen The rays draw: the ball, round, with its dimples, on the striped green. Nothing asks yet whether the sun is seen, so the green is lit everywhere and the ball casts no shadow: only "The ball's shadow on the green" fails.

## Step 19 · Shadows: a second miss shader, and a second record {think sim=19}

The green asks whether the sun is seen, with Lesson 120's shadow ray ([Lesson 120](lesson:120#step-13), Step 13):

- a ray that only asks whether anything is in the way, ended at its first hit and with no closest hit;
- its payload `sunSeen` set to 0 before it;
- only its own miss shader, at miss index 1, the second record of the miss region, sets it to 1.

Only the green asks: nothing stands between the ball and the sun, and the ball's dark side is dark by its
normal already. The point under the ball's shadow, and the table with a second miss record:

```
glm::vec3 kSkyLight{0.20f, 0.24f, 0.30f}, kSunLight{1.00f, 0.94f, 0.82f};    // the README's light
glm::vec3 grass{0.13f, 0.34f, 0.07f};                                        // kGrass[1], the stripe the shadow falls on
glm::vec3 shade = grass * (kSkyLight + kSunLight * 0.7035f * 0.f);           // sunSeen 0: stored 45, 81, 40
glm::vec3 lit = grass * (kSkyLight + kSunLight * 0.7035f * 1.f);             // sunSeen 1: stored 96, 150, 70
VkDeviceSize hitAt = RayTracing::AlignUp(32u + 2u * 32u, 32u);               // 96: two miss records from 32
```

The shadow's 45, 81, 40 is what "The ball's shadow on the green" expects; 0.7035 is the sun's height,
`kSunDirection.y`.

**The contract.** `shadow.rmiss`, new, sets its incoming payload `sunSeen`, a `float` at location 1, to 1.
`surface.rchit`, for the green only, sets its outgoing `sunSeen` to 0, traces one shadow ray from the point hit towards
`kSunDirection`, and multiplies the sun's light by `sunSeen`. `Ball.cpp` adds the stage and its general group after the
sky's, a miss region of two records, binding 1 for the closest-hit stage too, and recursion depth 2, and logs
`the binding table: 128 bytes, 2 miss records at 32, the hit record at 96`.

The shadow ray's trace: the scene; the flags `gl_RayFlagsOpaqueEXT`, `gl_RayFlagsTerminateOnFirstHitEXT` and
`gl_RayFlagsSkipClosestHitShaderEXT`; cull mask 0xFF, record offset 0, record stride 1, miss index 1; from the point,
0.001 to 1000; payload location 1. The camera's ray is level 1, the shadow ray traced from its closest hit level 2.
The groups: 0 the camera, 1 the sky, 2 the shadow, 3 the hit group; the shadow group's handle at `missAt` plus one
stride.

@byhand
Q: The shadow ray sent to miss index 0, the sky's?
A: The sky's shader runs for it and writes a `vec3` where the ray carries one `float`. The green in the sun comes out rgb(44, 81, 37) for rgb(81, 133, 59), 7 of 8 (run b14). That is this GPU's answer to a payload of another type, as [Lesson 120](lesson:120#step-4), Step 4, measured.
Q: `sunSeen` not set to 0 before the trace?
A: It holds whatever it held, here as much as the sun's: the ball's shadow comes out rgb(96, 150, 70), the trace's `lit`, 7 of 8 (run b15). An unset payload has no defined value: another GPU may give another colour.
Q: The shadow miss writing nothing?
A: The green in the sun comes out in shadow, rgb(36, 71, 33), 7 of 8 (run b16): `kGrass[0]` times the sky's light alone.
Q: Without `gl_RayFlagsSkipClosestHitShaderEXT`?
A: The closest-hit shader runs for each shadow ray that meets the ball and writes its colour into the shadow ray's one float. The shadow comes out rgb(57, 97, 46) for rgb(45, 81, 40), 7 of 8, and the layer says nothing (run b17).
Q: The shadow's group added before the sky's, the table as it is?
A: The shadow rays run the sky's miss shader: the green in the sun comes out rgb(44, 81, 37), 7 of 8 (run b19). No check reads the sky here.
Q: Binding 1 for the ray generation stage only?
A: Stage 4 stops: "uses descriptor [Set 0, Binding 1, variable "scene"] (VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR) but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_RAYGEN_BIT_KHR" (`VUID-VkRayTracingPipelineCreateInfoKHR-layout-07988`, run b20).
Q: Recursion depth 1? The miss region one record long?
A: Every check passes and the layer says nothing, both times (runs b18 and b21), as Lesson 120 found (its runs a16 and a23): this GPU traced deeper and read further than it was told. Both are checked only by reading.

**Write** `shadow.rmiss` and the green's shadow ray in `surface.rchit` (`scene` at binding 1, the outgoing `sunSeen` at
location 1). In `Ball.cpp`: the shadow's stage, group and record, binding 1's stages, the depth and the log line.

@nudge
The closest hit has two payloads now. Which is its incoming one, and which the shadow ray's?

@nudge
Which value of `sunSeen` must the shadow ray start with, so that only a miss can light the green?

@mine

@seen

# Run it

## Step 20 · Run it {quick}

```
RunApps.bat 121
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's reference framework in place of yours. In a window, `RunApps.bat 121a window` and `RunApps.bat 121b window`.
Both finished apps ran so here, each capture checked against its spec, and each run printed `validation errors: 0`
(`renders/window.out`). The framework's messenger, as in Step 6, logs and counts what the layer reports, the layer
1.4.357 that `renders/make.out`'s last line names:

@terminal renders/window.out

On another GPU the handle size and the two alignments may be other numbers, and the binding table, laid out from the
device's own, [[moves]] with them. The order in which an any-hit shader sees the candidates may differ; this app's
any hit, deciding from each candidate alone, does not depend on it. No run here could show either.

Then play. App A: the leaf in front is the first row of `kLeaves`. Once [[moved]] nearer, it is read at a lower
level still and magnified more, and the sampler's linear filter is what keeps its chequer soft. App B:
`Common::MakeSphere(1, 16, 8)` is a ball of few triangles on purpose; with the flat normal of Step 16's By hand in
place of the blend, you see every one of them.

@box At work
Any-hit shaders are how a ray tracer sees alpha-tested foliage, [[fences]] and hair: each candidate's texture alpha
read, and the hit ignored where it is clear. They cost a shader call a candidate, so everything that is truly solid is
built opaque, and shadow rays that only need to know a light is blocked end at the first hit. Closest-hit shaders are
where a ray tracer shades. They fetch the triangle's vertices by `gl_PrimitiveID` from buffers the scene keeps for
them and blend normals, texture coordinates and tangents by the weights. They store a tangent in each vertex, so that
the frame is blended like the normal, not taken from each flat triangle.
@end

# Where this shows up next

- [Lesson 122](lesson:122) is intersection shaders.
- [Lesson 123](lesson:123) puts the binding table both apps lay out by hand into the framework.
