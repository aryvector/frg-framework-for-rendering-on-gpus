# App 126a: pebbles in an even sky

Lesson 126, ray queries from a compute shader. Nine round stones on a floor, lit by nothing but an even, overcast sky.
How bright a point is depends only on how much of the sky above it is open: that is **ambient occlusion**. A compute
shader sends one ray query from the camera for each pixel to find what it sees, then sixteen short ray queries from
that point to count how many directions reach the sky. The count goes into an **ambient-occlusion buffer**: an image of
whole numbers with four layers, one written each frame, so that the picture is the mean of the last four frames, 64
rays a pixel. A reduction adds the whole buffer up, and the picture is drawn as clay, with a bar along the bottom as
long as the picture's mean openness. It also uses two older lessons:
[48](../../lessons/48-image-types-in-use.html) (one image of four array layers, a 2D view of each layer made with
`ImageView::Create`, and the image's own view of all four) and [58](../../lessons/58-reductions.html) (a tree in
shared memory, a barrier at every step, invocations past the edge that bring 0, one atomic a group).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Pebbles>(argc, argv)`.
- `Source/Pebbles.hpp` and `Source/Pebbles.cpp`: the class `Apps::Pebbles`, derived from `FRG::Framework::App`: its
  Setup and its frames.
- `Source/Shaders/ao.comp`: what each pixel sees, and how many of its rays get out.
- `Source/Shaders/average.comp`: the reduction.
- `Source/Shaders/clay.comp`: the picture and the bar.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, and stage 3 looks
for `Shaders/ao.comp` by this path.

## The device and the scene

- The device: compute; the extensions `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations` and
  `VK_KHR_ray_query`; the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`.
- Two meshes, each in a bottom level of its own, built with `RayTracing::BuildBottomLevel` (Lesson 118): the floor,
  `Common::MakePlane(1, 1)`, and a stone, `Common::MakeSphere(1, 64, 32)`. For each: its vertices
  (`Common::Vertex3D`, 32 bytes, the position first) and its indices in two `Resources::HostBuffer`s with the usages
  build input, read only, and shader device address; a `TriangleMeshDesc` with a stride of 32 bytes;
  `ValidateTriangles` (a problem ends Setup, `InvalidArgument`); `DescribeTriangles`.
- Ten instances in one top level, built with `RayTracing::BuildTopLevel`, each through `MakeInstance` (a refusal ends
  Setup, `InvalidArgument`): first the floor, scaled by 24 (24 across, at y = 0), custom index 0; then the nine
  stones, in this order, each the sphere scaled by its radius r and moved to (x, r + lift, z), custom index 1:

| x | z | r | lift |
|---|---|---|---|
| -0.95 | 0.05 | 0.60 | 0 |
| 0.40 | -0.45 | 0.45 | 0 |
| 1.10 | 0.40 | 0.32 | 0 |
| 0.30 | 0.70 | 0.24 | 0 |
| -0.25 | 1.05 | 0.17 | 0 |
| 0.62 | 1.15 | 0.13 | 0 |
| 1.45 | -0.95 | 0.40 | 0.10 |
| -1.75 | -1.05 | 0.25 | 0 |
| -0.35 | -1.25 | 0.20 | 0 |

  Every stone rests on the floor but the seventh, held 0.1 above it. Logged: `the scene: 9 stones on a floor, a top
  level of N bytes`.

## The images

- The **ambient-occlusion buffer**: the target's size, `R32_UINT`, 4 array layers, usage storage. A 2D view of each
  layer, made with `ImageView::Create` (type `VK_IMAGE_VIEW_TYPE_2D`, colour, mip 0, one level, layer k, one layer);
  the image's own view sees all four as a 2D array. Moved once, in Setup, from `UNDEFINED` to `GENERAL`, where it
  stays. Logged: `the occlusion buffer: 4 layers of W x H counts`.
- The **picture**: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source; written by `clay.comp`,
  blitted onto the target pixel for pixel (with `--window` the target is a swapchain image without storage usage).
- The **total**: one `uint32_t` in a `Resources::HostBuffer`, usage storage buffer and transfer destination.

## The set, the pipelines, the frame

- One set layout, all for the compute stage: binding 0 a storage image (one layer, written), 1 the top level, 2 a
  storage image (every layer, read), 3 a storage buffer (the total), 4 a storage image (the picture). Four sets of it:
  set k has layer k's view at binding 0; the other bindings are the same in all four.
- Three compute pipelines with that layout and 8 bytes of push constants, `frame` and `layers` (two `uint32_t`).
  `ao.comp` and `clay.comp` run over `DispatchFor` of the target's size for groups of 8 x 8; `average.comp` for groups
  of 16 x 16, after `SharedMemoryFits` of 1024 bytes. Each count is checked by `ValidateDispatch`. Logged:
  `the picture: W x H, X x Y groups of 8 x 8` and `the average: X x Y groups of 16 x 16`.
- Frame f (from 0) writes layer `f % 4` and uses set `f % 4`; its push constants are `frame = f` and
  `layers = min(f + 1, 4)`. One command buffer: `ao.comp`; the total filled with 0, and a barrier from the clear to
  the compute shader's storage reads and writes; a barrier from the compute shader's storage writes to its reads;
  `average.comp`; the same barrier again; the picture from `UNDEFINED` to `GENERAL`; `clay.comp`; the picture to
  `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit; the target to its final
  layout; one `Submit`.

## The shaders

`Source/Shaders/ao.comp` starts with these lines, the contract with the app's set and push constants, and these
constants, which the checks depend on:

```glsl
#version 460
#extension GL_EXT_ray_query : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, r32ui) uniform writeonly uimage2D layer;   // this frame's layer
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;

layout(push_constant) uniform Push
{
    uint frame;    // this frame's number
    uint layers;   // how many layers hold an answer
} push;

// The camera: a pinhole at kEye looking at kLookAt.
const vec3  kEye     = vec3(0.0, 2.7, 3.3);
const vec3  kLookAt  = vec3(0.0, 0.2, 0.05);
const float kTanHalf = 0.42;   // the tangent of half the angle of view, top to bottom

const uint  kFloor   = 0u;     // the floor's custom index; the stones' is 1
const uint  kSamples = 16u;    // occlusion rays a pixel
const float kTmin    = 0.001;  // an occlusion ray starts past the surface it leaves
const float kRadius  = 0.5;    // occlusion is of what is near
```

One invocation for each pixel (x, y); one outside the image's size returns.

- The camera's ray: `forward = normalize(kLookAt - kEye)`, `right = normalize(cross(forward, (0, 1, 0)))`,
  `up = cross(right, forward)`; `screen = ((x + 0.5) / width * 2 - 1, (y + 0.5) / height * 2 - 1)`;
  `direction = normalize(forward + screen.x (width / height) kTanHalf right - screen.y kTanHalf up)`. From `kEye`,
  least distance 0.001, greatest 100, flags `gl_RayFlagsOpaqueEXT`, cull mask 0xFF, walked to the end.
- No committed triangle: the pixel's count is 16. Otherwise, with t the committed distance, the hit point is
  `kEye + t direction`; the normal is (0, 1, 0) where the committed custom index is 0, else the hit point less the
  stone's centre (the fourth column of the committed object-to-world matrix), normalised.
- Two directions across the normal (Duff and others' basis): `s = 1` if `normal.z >= 0`, else -1;
  `a = -1 / (s + normal.z)`; `b = normal.x normal.y a`; `tangent = (1 + s normal.x² a, s b, -s normal.x)`;
  `other = (b, s + normal.y² a, -normal.y)`.
- The pixel's and frame's rotation: two numbers, `Hash(x 1973 + y 9277 + f 26699)` and
  `Hash(x 26699 + y 3181 + f 1973)`, each times 2.3283064365386963e-10 (1 / 2^32), in `uint` arithmetic, with
  `Hash` the "lowbias32" mix: `x ^= x >> 16; x *= 0x7feb352d; x ^= x >> 15; x *= 0x846ca68b; x ^= x >> 16`.
- Ray i of 16: `u = fract(((i + 0.5) / 16, bitfieldReverse(i) / 2^32) + rotation)`; `r = sqrt(u.x)`,
  `phi = 2π u.y`; the direction `r cos(phi) tangent + r sin(phi) other + sqrt(1 - u.x) normal`. From the hit point,
  least distance `kTmin`, greatest `kRadius`, flags `gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT`,
  cull mask 0xFF, walked to the end. It is open if it commits nothing.
- The pixel's count, 0 to 16, is the number of open rays, stored in this frame's layer.

`Source/Shaders/average.comp`: GLSL 450, local size 16 x 16; binding 2, `r32ui` `readonly uimage2DArray`; binding 3,
a std430 buffer of one `uint`, `open`; the push constants as above. One invocation a pixel: its value is the sum of its
counts in layers 0 to `layers - 1`, or 0 if it is outside the image. A `shared uint` array of 256, a `barrier()` after
it is written, and a tree of strides 128, 64 down to 1 with a `barrier()` at the end of every step; invocation 0 adds
entry 0 to `open` with `atomicAdd`.

`Source/Shaders/clay.comp`: GLSL 450, local size 8 x 8; bindings 2 and 3 as `average.comp`'s (the buffer `readonly`);
binding 4, the picture, `rgba8` `writeonly image2D`; the same push constants. For each pixel inside the image:

- The bottom 10 rows are the bar: `mean = open / (width x height x 16 x layers)`; the pixel is (0.96, 0.62, 0.16) where
  `x + 0.5 < mean x width`, else the track, (0.10, 0.10, 0.12).
- Any other pixel: its counts in layers 0 to `layers - 1` added up, over `16 x layers`, mixes (0.16, 0.13, 0.12), where
  no ray gets out, towards (0.95, 0.91, 0.85), where all do.
- Alpha 1.

## Options

None of its own. Try `--frames 1`: the grain of 16 rays a pixel, one layer. The checks run at 400 x 250 and 4
frames (`--width 400 --height 250 --frames 4`, the spec's `args` line): the capture is frame 3, the mean of all four
layers.

## The checks (`expected.spec`)

Stage 3, `Shaders/ao.comp`: **Every ray query is walked through the scene**, and **The floor is told from a stone by
the custom index**.

Stage 5, the picture:

- Open floor, far from every stone, is clay with every ray out
- Floor beyond the radius is one even colour
- The floor under the floating stone is dark
- A stone's face is lit by its own normal
- The camera sees the closest surface
- Each pixel turns its directions by its own rotation
- Four frames' layers are averaged: the grain of 64 rays
- The bar reaches the mean openness: filled before it
- The bar reaches the mean openness: empty after it

Stage 4 catches what the picture cannot show: a view of the wrong type or format for its binding, the buffer left out
of `GENERAL`, a missing barrier between the clear, the trace and the reduction, a device without `rayQuery`. A view of
a layer the image does not have stops Setup: `ImageView::Create` refuses it.

Five things no check here can see, each measured to pass all five stages on the course's GPU: the occlusion rays
without `gl_RayFlagsTerminateOnFirstHitEXT` (the same count, a longer walk); the camera's committed intersection read
without the test for a hit (the floor fills the view); the second number of each ray from a hash instead of
`bitfieldReverse` (more grain, 0.0371 against 0.0252, inside the check's 0.0385); no barrier between the reduction and
the picture; no `barrier()` between writing the values into shared memory and the tree. Write them as above, and check
them by reading.

## Running it

```
RunApps.bat 126a
```
