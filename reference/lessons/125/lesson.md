lesson: 125
title: Ray queries from a fragment shader
emoji: 🔦
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 124, about ten minutes. A colleague's offsets give the second arrow a shaft for a head. Before you
open a hint, say how many records an instance of two geometries needs with two ray types.

@fixit 124a

# Before you start

@outcome
Two raster apps of yours, on your framework, whose fragment shaders ask **ray queries**: no ray tracing [[pipeline]],
no binding table, and `RunApps` checks both. App A is a courtyard at night: crates, a pillar and two trellis screens
under one lamp, and every surface's fragment shader asks whether anything lies between it and the lamp. The trellises
are not opaque, so the shader decides, candidate by candidate, which of their triangles block the light, and their
shadows are lattices. The yard's painted lines lie in the paving's own plane and need a depth bias to be seen. App B is
five glossy balls on a floor of polished black and white tiles. The floor's fragment shader asks what it mirrors, mixes
it in by Schlick's Fresnel term, and its tiles have bevelled edges from a normal map. Measured first, on the course's
GPU, with a small program in plain Vulkan: a backdrop that asks whether an arrow shadows it, and the mistakes no one
reports.

**Time:** about four hours. Ten minutes of warm-up, forty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A ray asked from any shader {background}

Lessons 119 to 124 traced rays through a [[pipeline]]: a ray generation shader, hit groups, a binding table. Lesson 115
traced them the other way, with a ray query from a compute shader. Any stage can ask one, a fragment shader too: the
query is a variable, `rayQueryEXT q`, and four calls.

- `rayQueryInitializeEXT(q, scene, flags, 0xFF, origin, tmin, direction, tmax)`: the ray, with `traceRayEXT`'s
  arguments, less the binding table's three (`sbtRecordOffset`, `sbtRecordStride` and `missIndex`) and the payload.
  What the query found is read from `q` itself.
- `rayQueryProceedEXT(q)`: the traversal runs until it meets a triangle it cannot decide alone. An **opaque** triangle
  it decides itself, and commits as a hit if it is the nearest so far. A triangle that is **not opaque** becomes a
  **candidate**: Proceed returns true, and the shader decides. It returns false when the traversal is done.
- `rayQueryConfirmIntersectionEXT(q)`: the shader's "this candidate is a hit". Left unconfirmed, the candidate is not
  one: Lesson 121's `ignoreIntersectionEXT`, by leaving it.
- `rayQueryGetIntersectionTypeEXT(q, true)`: what was committed in the end; `false` asks about the candidate in hand.

@figure loop

## Step 2 · Measured: the frame the three shaders draw {background}

Part 1 measures with a small program of its own, in plain Vulkan, of three shaders. `scene.vert` places the backdrop
and the arrow, with the [[view]]-projection and the model matrix in 128 bytes of push constants. `arrow.frag` keeps a
fragment of the arrow's shaft only where `fract(o.x * 10.0) >= 0.5`, o its point in the arrow's own space: the shaft is
cut into stripes.

The backdrop's shader, `shader.frag`, asks for each of its points whether anything lies between it and a light at
(0.3, 1.6, 2.0). Its ray ends at the light: tmax is the distance to it. The ray is flagged
`gl_RayFlagsTerminateOnFirstHitEXT`, since a shadow only needs to know that one hit happened. For a candidate, the
shader works out where the ray crossed it, in object space, and confirms it by `arrow.frag`'s rule, so the shadow's
stripes are the arrow's.

What the shaders share is fixed by the program and by one another:

- the vertex shader's inputs and outputs;
- the push constants;
- the backdrop shader's binding: the top level, an `accelerationStructureEXT` named `scene`, at set 0, binding 0.

`shader.frag` also needs `#extension GL_EXT_ray_query : require`, as Lesson 115's compute shader did:

```
scene.vert   layout(location = 0) in vec3 inPos;
             layout(push_constant) uniform PC { mat4 viewProj; mat4 model; } pc;
             layout(location = 0) out vec3 worldPos;
             layout(location = 1) out vec3 objectPos;
arrow.frag   layout(location = 0) in vec3 worldPos;
             layout(location = 1) in vec3 objectPos;
             layout(location = 0) out vec4 colour;
shader.frag  layout(location = 0) in vec3 worldPos;
             layout(location = 0) out vec4 colour;
```

The frame: the backdrop, a square 2.6 wide at z -0.6, and Lesson 114's arrow, scaled by 2 and [[moved]] to
(0.3, 0.35, 0), drawn in front of it. A camera from (0, 0, 3); 128 by 128.

In the top level, the arrow is one instance of a bottom level of three geometries: the head, opaque; the shaft, not
opaque; and two **panes**, not opaque either and never drawn. Both panes are out of the camera's [[view]] and there for
the measurements. The near pane, at z 1.0, lies between part of the shaft and the light, so some shadow rays meet two
candidates, where without it none met more than one (Step 4). The far pane, at z 2.5, lies beyond the light, where no
shadow ray should reach.

@figure side

The program is `renders/measure125.cpp`, its shaders in `renders/shaders/`, built and run by `renders/make.py`;
everything it printed is in `renders/make.out`, and the specification's words for each rule the layer named, once each,
in `renders/words.out`. It was built with MSVC 19.51 and run on this machine with the validation layer 1.4.357 on
lavapipe (llvmpipe, LLVM 21.1.7: a software GPU, Vulkan 1.4.318). It has a messenger of its own: it takes the layer's
validation errors, prints each, and returns `VK_FALSE`, so a call the layer reports still goes on to the driver. "layer:
nothing" below means the layer reported no error. Where it reports one (Step 4), the picture is what this driver made
of a call the specification forbids:

@terminal renders/make.out 1-6

@image 125-right.png The frame, twice as large: the arrow, and its shadow on the backdrop, striped where the shaft is cut; one gap filled by the near pane.

1,174 of the backdrop's pixels are in shadow. To count the candidates, the loop was made to count its turns and write
the count as the colour. 308 backdrop pixels were handed a candidate, and 45 of them a second: the shaft's cut stripe,
then the near pane behind it. A ray whose first candidate is confirmed ends there, since it is flagged to stop at the
first hit. So a solid stripe in front of the pane is the only candidate its ray is handed. Those 45 are the near pane's
shadow, the one gap in the shaft's shadow that comes out dark.

## Step 3 · Measured: three mistakes no one reports {background}

@terminal renders/make.out 7-15

@image 125-noconfirm.png,125-opaque.png Left: candidates never confirmed, the shaft and the near pane casting no shadow. Right: the ray flagged opaque, the stripes' gaps filled.

Never confirmed, every candidate was left, and neither the shaft nor the near pane cast a shadow: 185 shadow pixels
lost. The head's stayed: it is opaque, and the traversal committed it without asking. Flagged `gl_RayFlagsOpaqueEXT`
in place of `gl_RayFlagsTerminateOnFirstHitEXT`, the ray treated every triangle as opaque: the loop never had a
candidate, and the shaft's cut stripes shaded the backdrop too, 123 pixels more.

@figure origin

With the origin `vec3(worldPos.xy, 0.0)`, every ray began in the arrow's plane, z 0: 0.6 nearer the light than its
backdrop point. Only the origin changed. The direction and the tmax were still worked out from the backdrop point, so
each ray ran parallel to its true ray, passed beside the light, and ended at z 2.6. A ray that starts in a plane and
leaves it can meet that plane only where it starts, at distance 0, and that is under the ray's `tmin` of 0.001: no ray
met the arrow. The two panes are not in that plane, and such a ray may meet either; the count shows that neither
shadowed a pixel: 0 shadowed. Panes placed elsewhere might shadow some. The layer reported nothing for any of the
three: each is a valid query.

## Step 4 · Measured: one call, a ray past the light, and three more {background}

@terminal renders/make.out 16-21

@image 125-once.png,125-tmax.png Left: rayQueryProceedEXT called once, the near pane's shadow lost. Right: the ray's tmax 100, the far pane's shadow where there should be none.

`rayQueryProceedEXT` called once instead of in a loop decided only the first candidate each ray was handed. Behind a cut
stripe, that was the shaft's on this GPU, left unconfirmed, and the near pane behind it was never asked about: its 45
shadow pixels came out lit. Without the panes, no ray was handed more than one candidate, and one call drew exactly the
loop's frame (cases 8 and 9, below): that is what the near pane is for. With a tmax of 100 the shadow rays went on past
the light and met the far pane: 169 pixels shadowed by something beyond the light.

@terminal renders/make.out 22-37

The shaft built opaque, the framework's default for `TriangleMeshDesc::opaque`, gave the opaque ray's counts, 1297
shadowed and 123 unlike as written (the two frames were not compared with each other). An opaque shaft hands the loop
no candidates. The structure visible to the vertex stage only: the backdrop's shader read a binding its stage cannot
see. The layer reported it under `VUID-VkGraphicsPipelineCreateInfo-layout-07988`, whose words in the specification
are "If a resource variable is declared in a shader and [[layout]] is not VK_NULL_HANDLE, the
corresponding descriptor set in [[layout]] must match the shader stage". The program's messenger let the call go on,
and on this driver every shadow vanished. The `rayQuery` feature not enabled: the layer reported the shader's ray query
capability without its feature (`VUID-VkShaderModuleCreateInfo-pCode-08740`), and on this driver the picture was
unchanged, so only the layer tells of this mistake.

## Step 5 · Two apps: a courtyard at night, and balls on a polished floor {background}

Steps 1 to 4 measured a ray query from a fragment shader in plain Vulkan. Now two apps of yours each ask one, on your
framework. Both are ordinary raster apps: a depth image, graphics pipelines from your `GraphicsPipelineBuilder`
([Lesson 21](lesson:21)), draws with push constants. Each builds its structures with Lesson 118's `BuildBottomLevel`
and `BuildTopLevel`. Each app puts the top level in a set for the **fragment** stage: the rays are asked inside a
fragment shader, and their answer is that fragment's colour.

**App A, a courtyard at night.** A paved yard against a wall, lit by one lamp under a little hood. The yard holds an
orange crate, a small blue one, a red one in front, a pillar, and two green trellis screens, one behind the other.
Every [[surface]]'s fragment shader asks a ray query whether anything lies between its point and the lamp; where
something does, the lamp's light is left out. The trellises cast lattices: their triangles are not opaque, and the
shader confirms one only where the ray crossed a bar (Step 11). The yard's white lines are painted in the paving's
plane and need a depth bias to be seen (Step 12), as the shadow ray needs a tmin not to shadow its own [[surface]]
(Step 11).

@figure twins

**App B, balls on a polished floor.** Five glossy balls on a floor of black and white tiles, under a pale sky. The
floor's fragment shader asks what it mirrors, the nearest ball or the sky (Step 16), and mixes it in by Schlick's
Fresnel term: little seen from above, much at a slant (Step 17). Each tile's edges are bevelled by a normal map
(Step 18).

@image 125-reference-a.png,125-reference-b.png The two finished apps, as `RunApps` captures them: App A, 512 by 512, and App B, 640 by 400.

## Step 6 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the [[reference]] framework and the
validation layer 1.4.357 on the course's GPU. Each mistake is a patch in `renders/variants/`; what each run printed is
in `renders/appvariants.out`, without the Why and Hint paragraphs under a failed check. Each run's messenger is FRG's
own, which logs what the layer reports and lets the call go on. A run named a.. changes App A, b.. App B. A mistake
shows in one of three ways:

- **Stage 3** stops: the shader does not compile, or lacks an instruction the spec looks for.
- **Stage 4** stops: the layer reported something, and the run fails at its end on the count of errors.
- **Stage 5** fails some of the checks of the picture (8 for App A, 7 for App B), and names them.

One run, a01, the candidates never confirmed:

@terminal renders/appvariants.out 21-31

Every check of both apps fails for at least one mistake aimed at it, and every older lesson the apps use has mistakes
that are caught. Four pass every check, each for a reason said where its code is written: a18 (Step 12), and b01, b04
and b07 (Step 16). Two runs, a09 and b07, read what Vulkan does not promise: the candidate after `rayQueryProceedEXT`
has returned false, when there is none in hand; what came back is this GPU's answer. The By-hand answers name the
runs; the table has all of them.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (125), or an older one the apps use (25, 33, 38, 115).
The Step column is the step that writes the code.

| Run | Lesson | Step | The change | Where `RunApps` stops | What it shows |
|---|---|---|---|---|---|
| a01 | 125 | 11 | the candidates never confirmed | stage 3 | "It confirms the candidates that block the lamp" |
| a25 | 125 | 11 | no `rayQueryProceedEXT`: the committed type read straight after `rayQueryInitializeEXT` | stage 3 | both checks: no Proceed, no Confirm |
| a14 | 125 | 11 | `scene.frag` at `#version 450` | stage 3 | "'rayQueryEXT' : undeclared identifier" |
| a02 | 125 | 11 | the shadow ray flagged `gl_RayFlagsOpaqueEXT` as well | stage 5, 7 of 8 | every hole casts a shadow |
| a03 | 125 | 9 | the trellises' bottom level built opaque | stage 5, 7 of 8 | the same |
| a09 | 125 | 11 | after the loop, the candidate's type read in place of the committed one | stage 5, 7 of 8 | the same |
| a04 | 125 | 11 | `rayQueryProceedEXT` called once, not in a loop | stage 5, 7 of 8 | the far trellis's bar behind a hole of the near one: lit |
| a05 | 125 | 11 | the ray's tmax 100, past the lamp | stage 5, 5 of 8 | the paving in the lamp's light dark, a trellis's hole and the painted line too |
| a06 | 125 | 11 | the ray's direction the vector to the lamp, not made of length 1 | stage 5, 5 of 8 | the same |
| a07 | 125 | 11 | the ray's tmin 0 | stage 5, 7 of 8 | shadow acne: the wall, the crates and the pillar speckled |
| a08 | 125 | 11 | the candidate's point found in world space, not the trellis's own | stage 5, 6 of 8 | the trellises' shadows other bars than theirs |
| a12 | 125 | 10 | the trellis drawn with its bars cut and its holes kept | stage 5, 7 of 8 | the trellis on the screen not the one that casts the shadow |
| a13 | 125 | 10 | `objectPosition` written as the world position | stage 5, 7 of 8 | the same |
| a10 | 125 | 10 | the top level's binding for the vertex stage only | stage 4 | `VUID-VkGraphicsPipelineCreateInfo-layout-07988` |
| a11 | 125 | 8 | the `rayQuery` feature not asked for | stage 4 | `VUID-VkShaderModuleCreateInfo-pCode-08740` |
| a15 | 25 | 12 | the paint drawn without depth bias | stage 5, 7 of 8 | the painted lines broken |
| a16 | 25 | 12 | the depth bias the other way, away from the eye: 1 and 1 | stage 5, 7 of 8 | the same |
| a17 | 25 | 12 | the depth bias a constant only: -1 and 0 | stage 5, 7 of 8 | the same |
| a19 | 25 | 12 | no depth bias; the paint tested with `LESS_OR_EQUAL` | stage 5, 7 of 8 | the same |
| a18 | 25 | 12 | the depth bias the slope only: 0 and -1 | passes, 8 of 8 | none |
| a20 | 115 | 9 | the lamp's [[instance]] given the mask 0x01, as every other | stage 5, 4 of 8 | every shadow ray stops at the lamp: the yard dark |
| a21 | 115 | 11 | the shadow ray's cull mask 0xFF | stage 5, 4 of 8 | the same |
| a22 | 115 | 9 | each [[instance]]'s transform given row by row (transposed) | stage 5, 4 of 8 | the shadows of objects that stand elsewhere |
| a23 | 115 | 9 | each [[instance]] placed by its scale and move only, without its turns | stage 5, 4 of 8 | the trellises lie flat, the crates unturned |
| a24 | 115 | 9 | the trellises' [[instances]] given the paving's bottom level | stage 5, 7 of 8 | every hole casts a shadow |
| b20 | 125 | 16 | no `rayQueryProceedEXT`: the committed type read straight after `rayQueryInitializeEXT` | stage 3 | "It asks a ray query what the floor mirrors" |
| b21 | 125 | 16 | the colour read from the [[instance]]'s [[id]], its place in the top level | stage 3 | "It reads the ball's colour from the [[instance]] hit" |
| b02 | 125 | 16 | the ray sent along `reflect(V, n)`, V not turned round | stage 5, 2 of 7 | every [[reflection]] the sky |
| b03 | 125 | 16 | the [[reflection]] ray's tmax 2 | stage 5, 6 of 7 | the green ball's [[reflection]] gone |
| b05 | 125 | 16 | the ball's normal from the world's origin, not its centre | stage 5, 5 of 7 | the mirrored balls wrongly lit |
| b06 | 125 | 16 | the custom index's bytes read as blue, green, red | stage 5, 6 of 7 | the red ball mirrored blue |
| b08 | 125 | 15 | the top level's binding for the vertex stage only | stage 4 | `VUID-VkGraphicsPipelineCreateInfo-layout-07988` |
| b01 | 125 | 16 | the [[reflection]] ray flagged `gl_RayFlagsTerminateOnFirstHitEXT` | passes, 7 of 7 | none |
| b04 | 125 | 16 | `rayQueryProceedEXT` called once, not in a loop | passes, 7 of 7 | none |
| b07 | 125 | 16 | the hit's distance read from the candidate after the loop | passes, 7 of 7 | none |
| b09 | 115 | 14 | the custom index left at 0 | stage 5, 5 of 7 | every ball's [[reflection]] black |
| b10 | 38 | 17 | F the constant F0: no Fresnel | stage 5, 1 of 7 | the far floor as dark as the near |
| b12 | 38 | 17 | Schlick's cosine taken between n and the sun, not n and V | stage 5, 1 of 7 | the same |
| b11 | 38 | 17 | Schlick's term without (1 - F0): F0 plus the whole fifth power | stage 5, 6 of 7 | the far bevel brighter than the horizon: F above 1 |
| b13 | 38 | 17 | the floor's own colour not multiplied by (1 - F) | stage 5, 5 of 7 | a far white tile brighter than it should be |
| b14 | 38 | 18 | Schlick's cosine taken with the floor's flat N, not the mapped n | stage 5, 4 of 7 | each bevel's F the flat floor's |
| b15 | 33 | 18 | B = cross(N, T), never turned round | stage 5, 5 of 7 | the near and far bevels swapped |
| b17 | 33 | 18 | the frame written mat3(B, T, N): u and v the other way round | stage 5, 4 of 7 | the side bevels and the end bevels swapped |
| b16 | 33 | 18 | the map's normal used as the world's, without the frame | stage 5, 1 of 7 | the floor's normal towards +z, the eye, everywhere |
| b18 | 33 | 18 | the floor's flat N, the map never read | stage 5, 4 of 7 | no bevels |
| b19 | 33 | 18 | the map leaning in, towards the tile's middle | stage 5, 4 of 7 | every bevel the wrong way |
@end

@details Deeper: four of the mistakes, as RunApps captured them
@image 125-a07-tmin-zero.png,125-a15-no-depth-bias.png Left: App A with the shadow ray's tmin 0 (run a07): the wall, the crates and the pillar speckled with shadow acne. Right: the paint without its depth bias (run a15): the lines broken where the paving wins.

@image 125-b10-fresnel-constant.png,125-b15-no-handedness.png Left: App B with F the constant F0 (run b10): the far floor as dark as the near. Right: B never turned round (run b15): each tile's near and far bevels swapped.
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, five and six files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/125a/Source/` (new) | `main.cpp`, `Courtyard.hpp`, `Courtyard.cpp`, `Shaders/scene.vert`, `Shaders/scene.frag` | 8 to 12 |
| `Apps/125b/Source/` (new) | `main.cpp`, `Atrium.hpp`, `Atrium.cpp`, `Shaders/scene.vert`, `Shaders/ball.frag`, `Shaders/floor.frag` | 13 to 18 |

You get each app's `README.md` (the whole assignment: what it draws, its numbers, its checks; App A's table of the
yard's objects and lines, App B's of the balls) and `expected.spec` (the checks). Both READMEs give their shaders'
declarations and constants. The bindings, the push block and the locations are the contract between the shaders and
the app, and between one shader and the next. The checks read colours made from those constants.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Neither app needs a `Cleanup`: everything it makes is an object
of the framework's, the acceleration structures too ([Lesson 118](lesson:118#step-10), Step 10), which gives back what
it holds when the app is destroyed. Each app also uses two older lessons, where it needs them:

- App A [Lesson 25](lesson:25) (the painted lines' depth bias) and [Lesson 115](lesson:115) (one top level of many
  [[instances]], and the lamp's mask);
- App B [Lesson 38](lesson:38) (Schlick's Fresnel term) and [Lesson 33](lesson:33) (the tiles' normal map in tangent
  space).

`RunApps.bat 125` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 125a` runs only App A. Run `RunApps.bat 125a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a device that can ask ray queries {quick sim=8}

App A's first form runs. It makes a device that can build acceleration structures and ask ray queries from any shader.
Each frame clears the target to the night's colour, `0x0B0E1A`, so a run has a picture to capture from the start:

```
Common::Colour night = Common::Colour::FromHex(0x0B0E1A);   // r 0.043, g 0.055, b 0.102: each byte over 255
VkClearColorValue clear = night.AsClearColor();              // clear.float32: 0.043, 0.055, 0.102, 1
```

**The contract.** `Setup` runs one step, `"device"`: a device whose queue family draws, with Lesson 115's three
extensions and three features, or the error. Each frame clears the whole target to `kNight`, leaves it in
`FinalLayout()`, and submits once.

What the device needs is [Lesson 115](lesson:115#step-8)'s, Step 8: the extensions `VK_KHR_acceleration_structure`,
`VK_KHR_deferred_host_operations` (the first requires it) and `VK_KHR_ray_query`, and the features
`accelerationStructure`, `rayQuery` and `bufferDeviceAddress`. An extension adds calls and types; a feature is a switch
inside one, off until the device is made with it on. `VK_KHR_ray_query` gives `rayQueryEXT` to shaders of every stage,
so the device needs nothing more for a fragment shader to ask. The one change from Lesson 115: the shader that asks is a
fragment shader, so the device is asked for `GraphicsOperations()`, not `ComputeOperations()`
([Lesson 06](lesson:6#step-16), Step 16). The device needs no ray tracing [[pipeline]] extension.

@byhand
Q: The device made without the `rayQuery` feature?
A: Stage 4 stops (run a11): the layer reports at `vkCreateShaderModule` "SPIR-V Capability RayQueryKHR was declared, but one of the following requirements is required (VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery)", `VUID-VkShaderModuleCreateInfo-pCode-08740`. Part 1's program measured the same mistake (Step 4, case 10): this driver's picture was unchanged, so only the layer tells. No run here leaves out the other two extensions or two features: checked only by reading.

**Also required.** The class `Apps::Courtyard`, final, in `Source/Courtyard.hpp` and `Source/Courtyard.cpp`, its
constructor naming the app `"Courtyard"`; `main.cpp` only running it. The target is in `UNDEFINED` at the start of
every frame: transitioned ([Lesson 26](lesson:26#step-14), Step 14) to `TRANSFER_DST_OPTIMAL` for the clear, and to
`FinalLayout()` after it. One `Submit` a frame (`Framework/App.hpp` refuses a second).

**Write** `main.cpp`, `Courtyard.hpp` and `Courtyard.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 10 writes.

## Step 9 · The yard: three bottom levels, ten instances {think sim=9}

Every object of the README's table goes into one top level, placed where it is drawn, so that a shadow ray meets the
yard on the screen. Here is the near trellis's row placed, and its record (`lattice` stands for the address of the
trellises' bottom level, its `Address()`):

```
glm::mat4 place = glm::translate(glm::mat4(1.f), glm::vec3{1.4f, 0.8f, -0.4f})              // the near trellis: move,
                  * glm::rotate(glm::mat4(1.f), glm::radians(-60.f), glm::vec3{0.f, 1.f, 0.f})   // turn -60 about y,
                  * glm::rotate(glm::mat4(1.f), glm::radians(90.f), glm::vec3{1.f, 0.f, 0.f})    // stand 90 about x,
                  * glm::scale(glm::mat4(1.f), glm::vec3{1.4f, 1.f, 1.6f});                      // scale
glm::vec3 facing = glm::vec3(place * glm::vec4(0.f, 1.f, 0.f, 0.f));   // (-0.866, 0, 0.5): the square's +y, stood and turned
glm::vec3 top = glm::vec3(place * glm::vec4(0.f, 0.f, -0.5f, 1.f));    // (1.4, 1.6, -0.4): the square's edge at z -0.5, on top
RayTracing::AsInstanceDesc inst;
std::copy_n(glm::value_ptr(place), 16, inst.transform.begin());       // column by column, as glm keeps it
inst.blas = lattice;                                                   // the trellises' bottom level
inst.mask = 0x01;                                                      // a shadow ray, cull mask 0x01, may hit it
auto record = RayTracing::MakeInstance(inst);                          // record->transform.matrix[0][3]: 1.4, the move's x
```

**The contract.** Two more steps of `Setup`. `"meshes"`: the cube, `Common::MakeCube(1)`, and the square,
`Common::MakePlane(1)`, each in a vertex buffer and an index buffer that both the builds and the draws read, and both
buffers' device addresses kept. `"scene"`: three bottom levels, `box` (the cube, opaque), `slab` (the square, opaque)
and `lattice` (the square, **not opaque**). Then one top level of the README's ten rows in order. Each row's
transform is its model matrix; its mask 0x02 for the lamp and 0x01 for every other; its bottom level by the row: a
trellis `lattice`, a cube `box`, a square `slab`. Logged `10 objects: a top level of N bytes`. A failure comes back
from `Setup` as its error.

Three things this step decides, one at a time.

**Opaque is a geometry's flag.** `TriangleMeshDesc`'s `opaque` is true unless set ([Lesson 114](lesson:114#step-8),
Step 8), and `DescribeTriangles` gives an opaque mesh `VK_GEOMETRY_OPAQUE_BIT_KHR`. A bottom level of one geometry is
therefore opaque or not as a whole. The trellises must hand their triangles to the shader as candidates; the paving and
the wall need not.

**One matrix, two uses.** A row's model matrix, read from the right: the scale by `size`, the turn of `stand` degrees
about x (90 stands a square up, its normal from +y to +z). Then the turn of `turn` degrees about y, the move to `at`.
It is the [[instance]]'s transform here and the draw's push constant in Step 10. `AsInstanceDesc::transform` takes the
16 floats column by column, as glm keeps them; `MakeInstance` packs them into the record's three rows, the move in each
row's last number ([Lesson 114](lesson:114)).

**The lamp out of the shadow rays' way.** The lamp's cube sits around the very point each shadow ray aims at. A ray hits
an [[instance]] only if its cull mask and the [[instance]]'s mask share a bit: "Cull Mask & [[instance]].mask != 0", in
the specification's words (Vulkan-Docs 1.4.357; [Lesson 115](lesson:115#step-1), Step 1). The shadow rays' cull mask is
0x01 (Step 11): the lamp's 0x02 shares no bit with it.

The builds are Lesson 118's `BuildBottomLevel` and `BuildTopLevel`, called as
[Lesson 118](lesson:118#step-10), Step 10 calls them. A buffer's data goes up with `HostBuffer`
([Lesson 15](lesson:15#step-19), Step 19), its address comes from `DeviceAddress()` (Lesson 15, Step 18). The build
reads a mesh by its addresses, and the draw binds the same buffers, so each has build-input, device-address and vertex
or index usage.

@byhand
Q: The trellises' bottom level built opaque? The trellises given `slab`, the paving's?
A: The traversal commits each trellis triangle itself, holes and all, and never hands it to the shader: every hole casts a shadow. "Light through a trellis's hole" fails, 7 of 8 (runs a03 and a24).
Q: Each transform given row by row, the matrix transposed?
A: The move lands in the bottom row, which the record does not keep: each object stands at the origin, turned another way. 4 of 8: the orange crate's shadow, two of the trellises' and the painted line fail (run a22).
Q: The lamp given the mask 0x01, as every other?
A: Every shadow ray stops on the lamp's own cube: the whole yard falls dark, 4 of 8 (run a20).
Q: Each object placed by its scale and move only, without its two turns?
A: The trellises lie flat and the crates stand unturned, so the shadows are of other shapes: 4 of 8 (run a23).

**Also required.** The meshes' buffers kept for the draws (Step 10 binds them); your `BindAsVertexBuffer` and
`BindAsIndexBuffer` assert the usage ([Lesson 21](lesson:21#step-26), Step 26). No run here leaves a usage out: checked
by that assert once Step 10 draws.

**Write** the steps `"meshes"` and `"scene"`, and the README's table of objects.

@details Need a reminder? std::span of one
`std::span(&x, 1u)` is a [[view]] of one element: the address of `x` and a count of 1. A function that takes a span of
geometries takes a single one so, with no vector made for it.
@end

@nudge
Three bottom levels, but only two meshes. Which flag tells the second build of the square from the first?

@nudge
A row's kind and its shape choose its bottom level. Which of the two must you ask first?

@mine

@seen Still stage 3: `Shaders/scene.frag` is Step 10's. The yard is built when the app first runs, at Step 11.

## Step 10 · The camera, the pipelines and the draws {think sim=10}

Everything that draws, and the two shaders, without the shadows yet. Two numbers decide where the camera goes, and one
point shows how a trellis cuts its holes:

```
size_t push = sizeof(Courtyard::Draw);           // 84: model 64, colour 16, kind 4
size_t withCamera = push + sizeof(glm::mat4);    // 148: past the 128 bytes your builder allows
glm::vec2 cell = glm::fract((glm::vec2{0.1f, 0.1f} + 0.5f) * 6.f);   // (0.6, 0.6): the trellis's point x 0.1, z 0.1
bool onBar = cell.x < 0.3f || cell.y < 0.3f;     // false: a hole, discarded when drawn
```

**The contract.** Three more steps of `Setup`. `"camera"`: the README's [[view]]-projection in a uniform buffer, and a
depth image of the target's size, `D32_SFLOAT`. `"set"`: binding 0 the top level, for the **fragment** stage; binding 1
the camera, for the vertex stage. `"pipelines"`: two graphics pipelines of `scene.vert` and `scene.frag`, `solid` and
`paint`, alike for now. Each frame draws the ten objects with `solid`, then the five painted lines with `paint`, each
with its `Draw`. The shaders as the README gives them, with nothing shadowed yet.

Why a uniform buffer for the camera: each draw pushes its own model matrix, colour and kind, 84 bytes. The
[[view]]-projection is 64 more, and 148 is past the 128 bytes of push constants that Vulkan 1.0 to 1.3 promise and your
builder allows ([Lesson 21](lesson:21#step-5), Step 5). The camera is the same for every draw, so it lives in a buffer.

Why two pipelines of the same shaders: Step 12 gives the paint a depth bias, which is pipeline state.

The two shaders are plumbing. `scene.vert` places each vertex by the model matrix and the camera, and hands on three
things: the world position, the normal, and `objectPosition`, the vertex as it came in, in the trellis's own space. The
shadow rays will judge it in that space (Step 11). `scene.frag` gives the lamp its colour; lights everything else by
the lamp, `colour × (kAmbient + lambert × fall)` as the README gives it; and for a trellis first discards the holes, by
the README's rule on `objectPosition`.

The pieces are Lesson 111's and Lesson 115's apps':

- the camera from `Common::Perspective` and `Common::LookAt`;
- a depth image from `ImageBuilder` ([Lesson 26](lesson:26#step-19), Step 19);
- dynamic rendering;
- a set from `DescriptorSetLayoutBuilder` ([Lesson 30](lesson:30#step-14), Step 14) and `DescriptorAllocatorBuilder`
  (Lesson 30, Step 18), written by `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Step 11);
- your `GraphicsPipelineBuilder`.

@byhand
Q: The top level's binding given to the vertex stage only?
A: Stage 4 stops (run a10). The layer reports at `vkCreateGraphicsPipelines` "vkCreateGraphicsPipelines(): pCreateInfos[0].pStages[1] shader [VK_SHADER_STAGE_FRAGMENT_BIT] uses descriptor [Set 0, Binding 0, variable "scene"] (VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR) but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_VERTEX_BIT.", `VUID-VkGraphicsPipelineCreateInfo-layout-07988`, once for each pipeline.
Q: The point x 0, z 0 of a trellis's square: bar or hole? And x 0.2, z 0.1?
A: Both bars. The centre: (0.5 × 6) is 3, fract 0, below 0.3. x 0.2: (0.7 × 6) is 4.2, fract 0.2, below 0.3, whatever z is.
Q: The trellis cut by `OnBar` of the world position, not `objectPosition`?
A: The holes on the screen are not the holes the shadow rays see: "The trellis drawn with its bars, and its holes cut out" fails, 7 of 8 (run a13). Bars and holes swapped in the drawing fails the same check (run a12).
Q: The camera's matrix pushed with each draw, 148 bytes?
A: Your builder's `Validate` refuses a range past 128. Not run here: this GPU allows 256, as [Lesson 21](lesson:21#step-5) measured in Step 5, so only the builder would stop it.

**Also required.** The objects first, in the README's order, then the paint, depth test `LESS` with depth write: the
paint lies on the paving, drawn after it. No run changes the order: checked only by reading it.

**Write** the steps `"camera"`, `"set"` and `"pipelines"`, the struct `Draw` (public: the model matrix, the colour,
the kind), the frame, `Shaders/scene.vert` and `Shaders/scene.frag`.

@nudge
The two pipelines differ in nothing yet. What could build both from one chain of setters?

@nudge
`fract` of a cell coordinate says where in its cell a point is. Which two of its numbers decide a bar?

@mine

@seen Stage 3 checks `Shaders/scene.frag` and stops: it asks no ray query yet, so neither of its two checks passes. Step 11 writes the query.

## Step 11 · The shadow query {think sim=11}

`scene.frag` again: a function `Shadowed` of a point. It asks one ray query whether anything in the top level lies
between the point and the lamp. It decides each trellis triangle the traversal hands it, and says whether a triangle
was committed. Its result is the yard with every hard shadow: the crates', the pillar's, the hood's, and the trellises'
lattices.

**The maths, whole.** The ray starts at the fragment's world position and aims at the lamp. `toLight` is the lamp less
the point, the **reach** its length, the direction `toLight` over the reach (length 1). The ray's tmax is the reach, so
nothing beyond the lamp counts. Its tmin is `kStart`, 0.001: the start is the [[surface]]'s point as the rasteriser
interpolated it, rounded a hair in front or a hair behind. From behind, the ray would meet its own [[surface]] at a
distance of almost nothing, and the point would shadow itself, **shadow acne**. The flag
`gl_RayFlagsTerminateOnFirstHitEXT`, as in
Part 1's program (Step 2). The cull mask 0x01 (Step 9).

The loop runs as Step 1's figure draws it. A trellis triangle comes to it as a candidate, and the shader asks where the
ray crossed it. The query gives the candidate's ray in the trellis's own space:
`rayQueryGetIntersectionObjectRayOriginEXT(q, false)`, `...ObjectRayDirectionEXT(q, false)`, and the distance
`rayQueryGetIntersectionTEXT(q, false)`. Origin plus direction times distance is the point crossed, in the square's
coordinates, where the README's bar rule is written. The distance is the same in both spaces; the object-space
direction is the world direction undone by the trellis's matrix, and need not be of length 1. Confirmed on a bar, left
in a hole. After the loop, the point is shadowed when the committed intersection's type, asked with `true`, is
`gl_RayQueryCommittedIntersectionTriangleEXT`.

One point of the paving, behind both trellises, and its ray through the far trellis (`kLight` is the README's lamp,
(-1.4, 2.8, -0.9); `farPlace` is the far trellis's model matrix, Step 9's):

```
glm::vec3 from{2.6f, 0.f, -0.33f};                  // a point of the paving, behind both trellises
glm::vec3 toLight = kLight - from;                  // (-4, 2.8, -0.57)
float reach = glm::length(toLight);                 // 4.916: the ray's tmax, the distance to the lamp
glm::vec3 direction = toLight / reach;              // (-0.814, 0.570, -0.116): length 1
glm::mat4 worldToObject = glm::inverse(farPlace);   // the far trellis's place, undone
glm::vec3 o = glm::vec3(worldToObject * glm::vec4(from, 1.f));       // (0.473, -0.507, 0.5): the object-space origin
glm::vec3 d = glm::vec3(worldToObject * glm::vec4(direction, 0.f));  // (-0.362, 0.647, -0.356): not of length 1
float t = -o.y / d.y;                               // 0.784: where y is 0, the square's plane
glm::vec3 p = o + d * t;                            // (0.189, 0, 0.221): the point crossed, in the square's space
glm::vec2 cell = glm::fract((glm::vec2{p.x, p.z} + 0.5f) * 6.f);   // (0.134, 0.326): x below 0.3, a bar: confirm it
```

The same ray crosses the near trellis farther along, at t 1.553, in a hole: cell (0.455, 0.683), both above 0.3, left
unconfirmed. The two candidates come in the traversal's own order; the loop decides each, so the point is shadowed
either way.

@question 3.257 0.001
**Another point.** A point at the paving's centre, (0, 0, 0). What is its shadow ray's tmax?
@hint
The distance to the lamp, (-1.4, 2.8, -0.9).
@worked
The length of (-1.4, 2.8, -0.9): the square root of 1.96 + 7.84 + 0.81 = 10.61, 3.257.
@end

@question 1 0
**Count them.** The ray of the trace meets two trellis candidates. How many does the loop confirm?
@hint
One crossing is on a bar, one in a hole.
@worked
One: the far trellis's, cell x 0.134. The near trellis's cell is (0.455, 0.683), a hole. One confirmed hit is enough:
the point is shadowed.
@end

@question 24.165 0.003
**A direction left long.** The same ray with the direction `toLight` itself, not divided by the reach, and tmax still
the reach. How far, in the world, does the ray now reach?
@hint
tmax counts steps of the direction's length.
@worked
4.916 steps of 4.916 each: the reach squared, the sum of `toLight`'s squares, 16 + 7.84 + 0.3249 = 24.165, far past
the lamp. Squaring the rounded 4.916 gives 24.167, near enough.
@end

**Write** `Shadowed` and its use in `scene.frag`: the README's `#extension GL_EXT_ray_query : require` after the
version, the top level at binding 0, and `kStart`. Its edge cases:

- the direction made of length 1 and tmax the reach;
- the loop runs until `rayQueryProceedEXT` returns false;
- only a candidate of type `gl_RayQueryCandidateIntersectionTriangleEXT` is asked about;
- its point found in object space;
- confirmed only on a bar;
- the answer the committed type, asked with `true`.

In `main`, lit is `lambert × fall` where `lambert` is above 0 and the point is not shadowed, else 0: a point that faces
away from the lamp is unlit anyway, and asks nothing.

@details Deeper: why the loop, and what one call loses
One call of `rayQueryProceedEXT` decides only the first candidate. In the trace's ray, if the near trellis's hole
comes first, it is left, and the far bar behind it is never asked about: the point comes out lit. Which comes first is
the GPU's own order; on this one, a bar of the far trellis behind a hole of the near one was lost (run a04). On another
GPU one call may lose other bars and fail another check. The loop decides each candidate by itself, so its picture does
not depend on that order.
@end

@byhand
Q: `rayQueryConfirmIntersectionEXT` never called? `rayQueryProceedEXT` never called?
A: Stage 3 stops: it looks for `OpRayQueryConfirmIntersectionKHR` and `OpRayQueryProceedKHR`, which the two calls compile to (runs a01 and a25).
Q: `scene.frag` at `#version 450`, the extension still required?
A: Stage 3 stops: glslang says "'rayQueryEXT' : undeclared identifier" (run a14).
Q: tmin 0?
A: Speckled shadow on the wall, the crates and the pillar: "The wall is evenly lit: no shadow acne" fails, 7 of 8 (run a07).
Q: tmax 100? The direction not made of length 1?
A: The rays go on past the lamp, and the paving in the lamp's light comes out dark: 5 of 8 (runs a05 and a06). By where it stands, what they meet there is the lamp's hood; that is reasoned, not measured: the runs show only the pixels that failed.
Q: The ray flagged `gl_RayFlagsOpaqueEXT` as well? After the loop, the candidate's type (`false`) read in place of the committed one?
A: Every hole casts a shadow: "Light through a trellis's hole" fails, 7 of 8 (runs a02 and a09). Opaque turns every candidate into a hit; after the loop there is no candidate in hand, and what came back is this GPU's answer.
Q: `rayQueryProceedEXT` called once, not in a loop?
A: "Behind both trellises, a bar of the far one" fails, 7 of 8 (run a04): the Deeper box above says why.
Q: The candidate's point found from the world-space origin and direction?
A: The bars the rays meet are not the bars on the screen: 6 of 8 (run a08).
Q: Cull mask 0xFF?
A: Every ray stops at the lamp's cube: 4 of 8 (run a21).

@nudge
The query hands you the candidate's ray in the trellis's own space. Which three of its values make the point crossed?

@nudge
After the loop, which of the two intersections, the candidate or the committed one, holds the answer?

@mine

@seen Stages 3 and 4 pass, and the picture shows every shadow. One check fails: "The painted line is whole". The lines are drawn in the paving's plane with no bias, and the paving wins much of the depth test.

## Step 12 · The paint: a depth bias {quick sim=12}

The painted lines lie in the paving's plane, y 0, but are other triangles. Each fragment's depth is interpolated from
its own triangle's corners and rounded, and which of the two comes out nearer is chance ([Lesson 25](lesson:25#step-6),
Step 6). A depth bias adds to each fragment's depth the slope factor times the triangle's depth slope, plus the constant
factor times r, the depth image's step at that depth ([Lesson 25](lesson:25#step-7), Steps 7 and 8). Negative is
towards the eye, in this app's depth of 0 near and 1 far.

**The contract.** The paint's pipeline only gets `SetDepthBias(-1.f, -1.f)`: a constant factor of -1 and a slope
factor of -1 ([Lesson 21](lesson:21#step-17), Step 17). The solid pipeline has none.

Each bias measured, with the paint drawn after the paving and the depth test `LESS`:

| The paint's pipeline | "The painted line is whole" | Run |
|---|---|---|
| no bias | fails, 7 of 8 | a15 |
| 1 and 1, away from the eye | fails | a16 |
| -1 and 0, the constant only | fails | a17 |
| no bias, depth test `LESS_OR_EQUAL` | fails | a19 |
| 0 and -1, the slope only | passes, 8 of 8 | a18 |
| -1 and -1 | passes, 8 of 8 | the answer |

The paving is seen at a slant, so its depth changes fast from pixel to pixel. A rounding of a fraction of a pixel in
where a triangle is sampled is a large step in depth: the slope is what wins here. Lesson 25 reasoned that a constant
may not be enough at a slant; this app measures it. The constant factor is checked only by reading it.

**Write** the depth bias, for the paint's pipeline only.

@mine

@seen All five stages pass: 8 of 8 checks of the picture.

## Step 13 · App B: the app, and the same device {quick sim=13}

App B's first form is App A's at Step 8, renamed, with the same device and a frame that clears the target to the sky's
colour at the horizon, which `floor.frag` will name `kHorizon`:

```
Common::Colour horizon = Common::Colour::FromHex(0xB8C8DC);   // r 0.722, g 0.784, b 0.863: floor.frag's kHorizon
```

**The contract.** As App A's Step 8, with the class `Apps::Atrium`, the name `"Atrium"`, and `kHorizon`, `0xB8C8DC`,
in place of `kNight`.

**Also required.** `Source/Atrium.hpp` and `Source/Atrium.cpp`; `main.cpp` only running the app.

**Write** `main.cpp`, `Atrium.hpp` and `Atrium.cpp`.

@mine

@seen The framework and the app build. Stage 3 needs `Shaders/floor.frag`, Step 15's.

## Step 14 · Five balls, one bottom level, a colour each {think sim=14}

Only what a ray can meet is built. The floor is flat: a ray that leaves it upwards never meets it again, so it is drawn
and never built, and its buffers have no build usage. The ball is drawn, and built as one bottom level of
`Common::MakeSphere(1, 48, 24)` and five [[instances]], each with the ball's colour in its custom index (`sphere` is
the `Address()` of the ball's bottom level):

```
glm::mat4 place = glm::translate(glm::mat4(1.f), glm::vec3{-1.5f, 0.6f, -0.8f})   // the red ball: to (x, radius, z),
                  * glm::scale(glm::mat4(1.f), glm::vec3{0.6f});                  // after a scale by its radius
RayTracing::AsInstanceDesc ball;
std::copy_n(glm::value_ptr(place), 16, ball.transform.begin());
ball.blas = sphere;                                              // the ball's bottom level
ball.customIndex = 0xD2402Eu;                                    // the red ball's colour: 24 bits
auto record = RayTracing::MakeInstance(ball);                    // record->instanceCustomIndex: 0xD2402E
ball.customIndex = 0x1000000u;                                   // 2 to the 24th: one bit too many
auto refused = RayTracing::MakeInstance(ball);                   // empty: MakeInstance refuses it
```

**The contract.** `"meshes"`: the ball in a vertex and an index buffer with build-input and device-address usage as
well as vertex or index usage; the floor's square, `Common::MakePlane(1)`, with vertex and index usage only.
`"scene"`: one bottom level of the ball, opaque, named `"ball"`. One top level of the README's five balls in order,
each transform a scale by its radius then a move to (x, radius, z), each custom index the ball's colour 0xRRGGBB.
Logged `5 balls: a top level of N bytes`.

The floor's shader must know which ball its ray met, to colour the [[reflection]]. The query tells it which
[[instance]] was committed. An [[instance]]'s custom index is "a 24-bit application-specified index value"
(Vulkan-Docs 1.4.357; [Lesson 115](lesson:115#step-1), Step 1). A colour of three bytes is exactly 24 bits, and every
colour of the table fits.

@byhand
Q: The custom index left at 0?
A: Every ball's [[reflection]] comes out black: "The red ball, mirrored in a black tile" and "The green ball, far behind, mirrored too" fail, 5 of 7 (run b09).
Q: A colour of 0x1000000, one bit past 24?
A: `MakeInstance` refuses it, as the trace shows: the record is empty, and `Setup` returns the error. No run gives a ball such a colour: what `Setup` returns is checked only by reading.

**Also required.** The [[instances]]' transforms the matrices the balls are drawn with (Step 15): the floor's shader
reads each ball's centre from them (Step 16). No run changes them: checked only by reading it.

**Write** the steps `"meshes"` and `"scene"`, and the README's table of balls.

@nudge
App A's `Upload` gave every buffer the same usages. What must differ between the ball's buffers and the floor's?

@nudge
Which field of `AsInstanceDesc` carries a number the shader can read back for the [[instance]] hit?

@mine

@seen Still stage 3. The balls are built when the app first runs, at Step 16.

## Step 15 · The camera, the pipelines, the draws, and a plain floor {think sim=15}

Everything that draws, and the three shaders, the floor without its [[reflections]] yet. The floor's shader will need
the direction to the eye (Step 16), so the camera's buffer holds the eye as well:

```
size_t camera = sizeof(Atrium::Camera);           // 80: the view-projection, 64, then the eye, 16
size_t eyeAt = offsetof(Atrium::Camera, eye);     // 64: where std140 puts a vec4 after a mat4
glm::vec2 tile = glm::vec2{0.51f, 0.52f} * 30.f;  // (15.3, 15.6): a point just past the floor's middle
bool dark = (int(std::floor(tile.x)) + int(std::floor(tile.y))) % 2 == 0;   // 15 + 15 = 30, even: a black tile
```

**The contract.** `"camera"`: a `Camera` of the README's [[view]]-projection and the eye with w 1, in a uniform buffer,
and App A's depth image. `"set"`: App A's, binding 1 for the vertex **and** the fragment stages. `"pipelines"`: two,
built by one function of the fragment shader's path, App A's chain of setters with a third attribute, location 2, the
uv, `R32G32_SFLOAT`, and no depth bias, first `floor.frag`'s, then `ball.frag`'s. Each frame: cleared to `kHorizon`; the
floor, a scale by (30, 1, 30), white; then the five balls, each placed as its [[instance]] is, in its colour.

The shaders are plumbing:

- `scene.vert` is App A's with the uv handed on at location 2 in place of the object's position;
- `ball.frag` is `Shade` of the push colour, as the README gives it;
- `floor.frag`, for now, is the tile's colour lit by the sun, `Lit`.

The tiles come from the coordinate. The floor's uv runs 0 to 1 across its 30 units, so `uv × kTiles`, 30, counts
tiles, one a unit. A tile is black where the sum of the two whole parts is even.

@byhand
Q: The top level's binding for the vertex stage only?
A: Stage 4 stops, before any check of the picture (run b08): the layer reports App A's message for `floor.frag`, `VUID-VkGraphicsPipelineCreateInfo-layout-07988`.
Q: uv (0.52, 0.52)? (0.52, 0.55)?
A: Tiles 15.6, 15.6: 15 + 15, even, black. 15.6, 16.5: 15 + 16, odd, white.

**Also required.** The C++ `Camera` matches the shaders' block byte for byte: a `mat4` at 0, a `vec4` at 64, std140.
Checked only by reading it.

**Write** the steps `"camera"`, `"set"` and `"pipelines"`, the structs `Camera` and `Draw` (public), the frame,
`Shaders/scene.vert`, `Shaders/ball.frag` and `Shaders/floor.frag`.

@nudge
Two pipelines that differ only in a fragment shader. What does the function that builds one need to be told?

@nudge
Which stages read binding 1 now, and why the second?

@mine

@seen Stage 3 checks `Shaders/floor.frag` and stops: it asks no ray query yet. Step 16 writes it.

## Step 16 · The reflection query {think sim=16}

`floor.frag` again: a function `Mirrored` of a point and a direction. It asks one ray query through the balls' top
level and brings back what the ray meets first: the ball, lit as `ball.frag` lights it, or the sky. For now it is mixed
in at a fixed share, F0, 0.04: the share a polished floor mirrors seen square on. Step 17 makes it depend on the angle.

@figure mirror

**The maths, whole.** V is the direction from the point to the eye. The ray that reaches the eye from this point would
arrive along -V; turned about the normal, `reflect(-V, N)`, it leaves the point towards what the floor mirrors. A
[[reflection]] needs what is nearest, not merely whether something is there: no `gl_RayFlagsTerminateOnFirstHitEXT`,
flags `gl_RayFlagsNoneEXT`, cull mask 0xFF, tmin `kStart`, tmax 100, past everything. The balls are opaque, so the
traversal decides every triangle itself and `rayQueryProceedEXT` hands nothing over; the loop is still how a query is
run, and it ends at once.

After the loop, the committed intersection. If it is a triangle:

- the point hit is the start plus r times the committed `rayQueryGetIntersectionTEXT(q, true)`;
- `rayQueryGetIntersectionObjectToWorldEXT(q, true)` is the [[instance]]'s transform, a `mat4x3` of four columns, the
  fourth its move, the ball's centre;
- the normal at the hit runs from the centre to the point;
- `rayQueryGetIntersectionInstanceCustomIndexEXT(q, true)` is the colour, red the highest byte.

The ball is lit by `Shade` as `ball.frag` lights it, seen from the floor, towards `-r`. If nothing was met: `Sky(r)`,
the sky the README gives, `kHorizon` at the horizon and towards `kZenith` as the direction climbs.

A point of the floor that mirrors the red ball. The hit is worked out for the round ball; the GPU meets the 48 by 24
triangles, which lie inside it, a hair farther. `kEye` is the README's eye, (0, 1.5, 5.2):

```
glm::vec3 from{-1.07f, 0.f, 0.91f};                // a point of the floor in front of the red ball
glm::vec3 V = glm::normalize(kEye - from);         // (0.229, 0.321, 0.919): towards the eye
glm::vec3 N{0.f, 1.f, 0.f};                        // the flat floor's normal
glm::vec3 r = glm::reflect(-V, N);                 // (-0.229, 0.321, -0.919): the eye's ray, turned about N
glm::vec3 centre{-1.5f, 0.6f, -0.8f};              // the red ball's: the fourth column of its object-to-world matrix
glm::vec3 toCentre = from - centre;
float b = glm::dot(toCentre, r), c = glm::dot(toCentre, toCentre) - 0.6f * 0.6f;
float t = -b - std::sqrt(b * b - c);               // 1.263: the round ball's nearest hit along r
glm::vec3 hit = from + r * t;                      // (-1.359, 0.406, -0.250)
glm::vec3 normal = glm::normalize(hit - centre);   // (0.234, -0.324, 0.917): the ball's underside, seen from the floor
uint32_t colour = 0xD2402Eu;                       // the committed instance's custom index
glm::vec3 albedo = glm::vec3((colour >> 16) & 0xFFu, (colour >> 8) & 0xFFu, colour & 0xFFu) / 255.f;   // (0.824, 0.251, 0.180)
```

@question 0.706 0.001
**Another ball.** The green ball's custom index is 0x48B45A. What is its green channel, from 0 to 1?
@hint
The middle byte, over 255.
@worked
0xB4 is 180; 180 / 255 = 0.706.
@end

@question 1.263 0.002
**How far.** In the trace, what does the committed `rayQueryGetIntersectionTEXT` give, near enough?
@hint
r is of length 1, so t is a length in the world.
@worked
1.263 for the round ball: the distance from the floor's point to the red ball's underside along r. The triangles give
a little more.
@end

@question -0.321 0.001
**The wrong way.** `reflect(V, N)` in place of `reflect(-V, N)`, at the trace's point. What is the ray's y?
@hint
Reflecting about the flat floor's normal flips y.
@worked
V's y is 0.321; reflect keeps x and z and flips y: -0.321. The ray goes into the floor and meets nothing.
@end

**Write** `Mirrored` and its use: the README's extension, the top level at binding 0, the camera's block, `kHorizon`,
`kZenith`, `kF0` and `kStart`, `Sky` and `Shade` as the README gives them. Its edge cases:

- the loop until Proceed returns false;
- the committed type tested before anything else is read;
- the distance, the transform and the custom index all of the committed intersection (`true`);
- nothing met is the sky of r.

In `main`, V the eye less the point, made of length 1, and the colour `Lit(tile colour, N) × (1 - kF0)` plus
`Mirrored(worldPosition, reflect(-V, N)) × kF0`.

@byhand
Q: `rayQueryProceedEXT` never called? The colour read from `rayQueryGetIntersectionInstanceIdEXT`, the [[instance]]'s place in the top level?
A: Stage 3 stops: it looks for `OpRayQueryProceedKHR` and for `OpRayQueryGetIntersectionInstanceCustomIndexKHR` (runs b20 and b21).
Q: The ray along `reflect(V, N)`?
A: 2 of 7 (run b02). On the flat tiles the rays go into the floor and meet nothing, so every [[reflection]] there is the sky below the horizon. On a far bevel the wrong ray points up instead (its y is +0.66 at the check's pixel, `renders/bevel.out`) and brings back the sky high above.
Q: tmax 2?
A: "The green ball, far behind, mirrored too" fails, 6 of 7 (run b03): the ray ends before the ball.
Q: The ball's normal from the world's origin, not its centre? The colour's bytes read blue, green, red?
A: The mirrored balls lit from the wrong side, 5 of 7 (run b05). The red ball mirrored blue, 6 of 7 (run b06).
Q: Proceed called once? The ray flagged `gl_RayFlagsTerminateOnFirstHitEXT`? The distance read from the candidate after the loop?
A: All three pass every check here (runs b04, b01, b07). The balls are opaque, so the traversal finishes in its first call. On this GPU the first hit found was the nearest wherever a check looks. After the loop there is no candidate, so what came back for b07 is this GPU's answer. Each is checked only by reading.

@nudge
The query has run. What must you know about the committed intersection before you ask it for a distance or an index?

@nudge
The object-to-world matrix has four columns. Which one is where the ball stands?

@mine

@seen All five stages run, 1 of 7 checks of the picture: the balls are mirrored in the black tiles, faintly, at the same 4 per cent near and far. Every check that reads how much the floor mirrors waits for Step 17, and the far and side bevels for Step 18. The one check that passes is "A tile's near bevel faces the eye, dark": with so little mirrored, the flat black tile is dark at its pixel. It will fail at Step 17, when Schlick's term makes the flat floor mirror more there, and pass for good at Step 18.

## Step 17 · How much the floor mirrors: Schlick's term {think sim=17}

`floor.frag` again: the fixed share F0 becomes Schlick's Fresnel term. So the floor mirrors little where it is seen
from above and much at a slant, and its own colour is taken down by the same share.

**The maths, whole.** `F = F0 + (1 - F0)(1 - cos θ)^5` ([Lesson 38](lesson:38#step-2), Step 2): F0, 0.04, square on,
rising steeply past 60 degrees towards 1 at a glancing angle. For a mirror, the light that reaches the eye comes along
V mirrored about the normal. So the angle is between the normal and V: cos θ is N · V ([Lesson 38](lesson:38#step-3),
Step 3), kept from going below 0. What the floor mirrors it does not scatter: its own colour times (1 - F), plus the
[[reflection]] times F ([Lesson 38](lesson:38#step-4), Step 4). At Step 16's point:

```
float cosine = 0.321f;                                            // N · V at Step 16's point: seen at a slant
float F = 0.04f + (1.f - 0.04f) * std::pow(1.f - cosine, 5.f);   // 0.179: more than four times F0
```

@question 0.355 0.001
**Steeper.** N · V of 0.2. What is F?
@hint
1 - 0.2 is 0.8; its fifth power is 0.328.
@worked
0.04 + 0.96 × 0.32768 = 0.355.
@end

@question 1 0
**Past the edge.** N · V of -0.19, a surface leaning away from the eye's line of sight. What is F?
@hint
The cosine is kept from going below 0.
@worked
max(-0.19, 0) is 0, and F at a cosine of 0 is 0.04 + 0.96 × 1 = 1: all mirror.
@end

**Write** F, and the colour `Lit(tile colour, N) × (1 - F)` plus `Mirrored(...) × F`. Its edge cases: the cosine
between N and V, never the sun; kept at 0 or above; F0 plus (1 - F0) times the fifth power, so F never passes 1.

@byhand
Q: F the constant F0? The cosine taken between N and the sun?
A: "A far black tile mirrors the sky" and five more fail, 1 of 7 (runs b10 and b12): the far floor stays as dark as the near.
Q: F0 plus the whole fifth power, without (1 - F0)?
A: At a glancing angle F is 1.04, above 1: "A tile's far bevel mirrors the horizon" fails, 6 of 7 (run b11).
Q: The floor's own colour not multiplied by (1 - F)?
A: A far white tile comes out brighter than it should: rgb(193, 197, 200) where rgb(159, 163, 168) is expected, 5 of 7 (run b13).

@nudge
Which two vectors' dot product is the cosine, and what keeps it from going below 0?

@mine

@seen All five stages run. Seen at a slant, the far tiles mirror the sky and the balls strongly, the near ones barely. The three bevel checks fail now, the near bevel's among them: it passed at Step 16, when the flat floor was still dark there.

## Step 18 · Bevelled tiles: a normal map in tangent space {think sim=18}

`floor.frag` again: each tile's edges are bevelled. A normal map, worked out from the tile coordinate, gives a normal in
tangent space. A frame from the derivatives turns it into the world. Then the turned normal n takes N's place in the
[[reflection]], in Schlick's term and in the floor's own light.

**The maths, whole.** In tangent space, x runs along u, y along v and z out of the floor. With f the `fract` of the
tile coordinate:

- where f.x is below `kBevel`, 0.08, the normal leans by -`kSlope`, -0.6, in x; above 1 - `kBevel`, by +`kSlope`;
  else 0;
- y the same from f.y;
- z 1;
- the three made of length 1.

Each bevel leans out, towards the tile's edge.

The frame ([Lesson 33](lesson:33#step-5), Step 5): from one pixel to the next the point [[moves]] by `dFdx` and `dFdy`
of the world position, and the coordinate by `dFdx` and `dFdy` of uv. That gives two equations for dP/du and dP/dv,
solved with their determinant. T is dP/du with its part along N taken away, made of length 1. B is `cross(N, T)` or
its opposite, the one that points the way v grows ([Lesson 33](lesson:33#step-6), Step 6). On this floor u grows along
+x and v along +z, towards the eye, and `cross(N, T)` points to -z: B is turned round. Then n is `mat3(T, B, N)` times
the map's normal, made of length 1. N is the floor's normal, (0, 1, 0). One bevel, near the tile's +v edge:

```
glm::vec2 f{0.5f, 0.95f};                                         // fract(tile): halfway along u, near the +v edge
glm::vec2 lean{0.f, 0.6f};                                        // f.y above 1 - kBevel: y leans by +kSlope
glm::vec3 mapped = glm::normalize(glm::vec3(lean, 1.f));          // (0, 0.514, 0.857): the map's normal
glm::vec3 T{1.f, 0.f, 0.f};                                       // u grows along +x on this floor
glm::vec3 B = glm::cross(N, T);                                   // (0, 0, -1): but v grows along +z
B = -B;                                                           // (0, 0, 1): turned round
glm::vec3 n = glm::mat3(T, B, N) * mapped;                        // (0, 0.857, 0.514): towards +z, the eye
```

A far bevel leans away from the eye, and past the eye's line of sight: measured at the check's pixel, (265, 273), n · V
is -0.19 (`renders/bevel.out`). The cosine is kept at 0, so F is 1: the bevel is all mirror, and its ray points below
the horizon (its y is -0.66 there), where `Sky` gives `kHorizon`. That is the horizon the check reads.

@question -0.514 0.001
**A side bevel.** f (0.03, 0.5). What is the x of n?
@hint
f.x is below 0.08: the map leans by -0.6 in x, and T is +x.
@worked
normalize(-0.6, 0, 1) is (-0.514, 0, 0.857); T times -0.514 plus N times 0.857: n is (-0.514, 0.857, 0).
@end

@question -0.197 0.001
**The far bevel at Step 16's point.** f.y 0.03, so n is (0, 0.857, -0.514), and V is (0.229, 0.321, 0.919).
What is n · V?
@hint
Only y and z count.
@worked
0.857 × 0.321 - 0.514 × 0.919 = 0.275 - 0.472 = -0.197: below 0, so F is 1.
@end

**Write** `TileNormal` and the frame in `main`, with `kBevel` and `kSlope` as the README gives them. Its edge cases:

- each bevel leaning out;
- B turned round where it does not point the way dP/dv does;
- the columns in the order T, B, N;
- n, not N, in the reflected direction, in F's cosine and in `Lit`.

@byhand
Q: B never turned round?
A: The near and far bevels swap: "A tile's far bevel mirrors the horizon" and "A tile's near bevel faces the eye, dark" fail, 5 of 7 (run b15). In the trace, the near bevel's n would lean to -z, away from the eye, as the far one's should.
Q: The frame written `mat3(B, T, N)`? The map's normal used as the world's, without the frame?
A: The side bevels and the end bevels swap, 4 of 7 (run b17). The floor's normal points towards +z, the eye, everywhere: 1 of 7 (run b16).
Q: Each bevel leaning in? No map, N alone?
A: 4 of 7 each (runs b19 and b18).
Q: N, not n, in Schlick's cosine?
A: Each bevel's F is the flat floor's: 4 of 7 (run b14).

@nudge
v grows towards the eye on this floor. Which way must B point, and which way does `cross(N, T)` point?

@nudge
The map's normal has three numbers. Which column of the frame does each one multiply?

@mine

@seen All five stages pass: 7 of 7 checks of the picture.

# Run it

## Step 19 · Run it {quick}

```
RunApps.bat 125
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's [[reference]] framework in place of yours. In a window, `RunApps.bat 125a window` and `RunApps.bat 125b
window`; both finished apps ran so here, on the course's GPU, each capture checked against its spec, with nothing from
the validation layer (`renders/window.out`):

@terminal renders/window.out

Neither app was run here on a hardware GPU. On another GPU, the order in which the traversal hands a ray its candidates
may differ: App A's loop decides each candidate by itself, so its picture does not depend on that order. Where two
triangles fight in depth, another GPU's rounding may pick other winners; the paint's bias is there so that it does not
depend on them, but it has been run only here.

Then change things. App A: [[move]] the lamp (`kLight` in both the app and the shader) and watch the trellises'
lattices swing across the paving; take the bias off the paint and see which lines break. App B: lower the eye towards
the floor, and the floor turns into a mirror as Schlick's term climbs.

@box At work
Ray queries are how a rasterising renderer adds traced effects without a ray tracing [[pipeline]]:

- a shadow query per light in the lighting pass;
- a [[reflection]] ray from a glossy floor;
- a few short ambient occlusion rays per pixel;
- a visibility test for a game's logic.

They need the same acceleration structures, built and kept up to date. What they save is the [[pipeline]] and its
binding table. Their cost is the traversal, paid in the shader that asks, by every fragment that asks, including those
a later draw will cover.
@end

# Where this shows up next

- [Lesson 126](lesson:126) is ray queries from a compute shader.
- [Lesson 132](lesson:132) comes back to where a shadow ray should start, on curved [[surfaces]] made of flat triangles.
