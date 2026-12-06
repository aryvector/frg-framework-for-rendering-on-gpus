# App 136a: darts for pi, rays for a ball's shade

Lesson 136, Monte Carlo estimation. Two estimates side by side, each the share of random throws that land, each
averaged over 16 frames. On the left, **darts**: every pixel throws 4 darts a frame at a unit square, and the share
that lands inside the quarter circle is pi / 4. On the right, **a ball's shade**: a ball floats over a floor, and every
pixel the camera sees there sends 4 rays a frame over the hemisphere above its point, cosine-weighted, as
[Lesson 131](../../lessons/131-traced-ambient-occlusion.html) did; the share that meets nothing is how open the point
is. Each pixel's estimate is its own: a pixel's random numbers come from a hash of its index mixed with the frame's
seed, and the frame's seed comes from the CPU's generator, `Common::CpuRandom`, a new one every frame. Each pixel keeps
its running mean in a float image, by hand, so 16 frames of 4 throws are 64 throws: the grain falls to a quarter of one
frame's, 1 / sqrt(16). An orange quarter circle is drawn over the darts, so you can see where they count.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Converge>(argc, argv)`.
- `Source/Converge.hpp` and `Source/Converge.cpp`: the class `Apps::Converge`, derived from `FRG::Framework::App`: its
  options, its Setup (the device, the scene, the images, the pipeline) and its frame.
- `Source/Shaders/converge.comp`: both estimates.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, and stage 3 looks
for `Shaders/converge.comp` by this path.

## The device and the scene

- The device: compute; the extensions `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations` and
  `VK_KHR_ray_query`; the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`.
- Two meshes, each in a bottom level of its own (`RayTracing::BuildBottomLevel`, Lesson 118): **the floor**,
  `Common::MakePlane(1000, 100)`, 1000 wide in 100 squares a side, so that the triangles near the ball have small
  coordinates (Lesson 129: floats are further apart the larger they are); **the ball**, `Common::MakeSphere(1, 64, 32)`.
  Each: vertices and indices in two `Resources::HostBuffer`s with the usages build input, read only, and shader device
  address; a `TriangleMeshDesc` with a stride of 32 bytes; `ValidateTriangles` (a problem ends Setup,
  `InvalidArgument`); `DescribeTriangles`.
- Two instances in one top level (`RayTracing::BuildTopLevel`), each through `MakeInstance` (a refusal ends Setup,
  `InvalidArgument`): the floor where it is, custom index 0; the ball moved up by 2, custom index 1. Logged:
  `the scene: a floor of 1000 and a ball of radius 1 at height 2, a top level of N bytes`.

## The images, the pipeline and the frame

- The **picture**: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source; written by
  `converge.comp`, blitted onto the target pixel for pixel (with `--window` the target is a swapchain image without
  storage usage).
- The **average**: the target's size, `R32G32B32A32_SFLOAT`, usage storage: each pixel's running mean in its red
  channel, kept from frame to frame.
- One set layout for the compute stage: binding 0 a storage image (the picture), binding 1 a storage image (the
  average), binding 2 the top level. One set.
- The groups: `Pipelines::DispatchFor` (Lesson 55) of the target's size in groups of 8 x 8, checked by
  `ValidateDispatch` (a problem ends Setup, `NotSupported`). Logged: `X x Y groups of 8 x 8; N darts and rays a pixel
  a frame`.
- One compute pipeline from `Shaders/converge.comp` with that layout and 12 bytes of push constants
  (`Converge::Push`): `uint32_t frame` (the frame's index), `uint32_t frameSeed`, `uint32_t samples`.
- The generator: a `Common::CpuRandom` made in Setup from `--seed` (not in the constructor: the options are read after
  it). Every frame pushes its `Next()` as `frameSeed`.
- The frame: frame 0 moves the average from `UNDEFINED` to `GENERAL`; every later frame records a memory barrier from
  the compute shader's storage writes to its storage reads and writes (the frame before wrote it). Then the picture
  from `UNDEFINED` to `GENERAL`; the pipeline, the set, the push constants, the dispatch; the picture to
  `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit; the target to its final
  layout; one `Submit`.

## The shader

`Source/Shaders/converge.comp` starts with these lines, the contract with the app's set and push constants, and these
constants, which the checks depend on:

```glsl
#version 460
#extension GL_EXT_ray_query : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1, rgba32f) uniform image2D average;
layout(set = 0, binding = 2) uniform accelerationStructureEXT scene;

layout(push_constant) uniform Push
{
    uint frame;       // how many frames the average already holds
    uint frameSeed;   // this frame's seed, from the CPU's generator
    uint samples;     // darts, and occlusion rays, a pixel a frame
} push;

const float kPi = 3.14159265358979;

// The camera of the right half: a square view from kEye towards kLookAt.
const vec3  kEye     = vec3(0.0, 1.6, 6.5);
const vec3  kLookAt  = vec3(0.0, 1.0, 0.0);
const float kTanHalf = 0.5;    // the tangent of half the angle of view

const uint  kFloor = 0u;                       // the custom indices; the ball's is 1
const vec3  kBallCentre = vec3(0.0, 2.0, 0.0); // its radius is 1
const vec3  kSky  = vec3(0.62, 0.74, 0.90);    // what a camera ray that meets nothing shows
const vec3  kArc  = vec3(1.00, 0.55, 0.10);    // the quarter circle drawn over the darts
```

One invocation for each pixel (x, y); one outside the image's size returns. The left half, x below half the width, is
the darts; the right half is the ball.

- **The random numbers**: the pixel's state is `Hash(y * width + x) ^ push.frameSeed`, in `uint` arithmetic, with
  `Hash` the "lowbias32" mix (`x ^= x >> 16; x *= 0x7feb352d; x ^= x >> 15; x *= 0x846ca68b; x ^= x >> 16`); each
  number is the state hashed again (the state passed `inout`), its top 24 bits over 2^24: from 0 to just under 1.
- **The darts** (left half): `samples` darts, each two numbers x then y; inside when `x * x + y * y < 1`. The estimate
  is the darts inside over `samples`. Where the pixel's centre, measured from the panel's bottom left corner in
  panel widths (`(x + 0.5, height - y - 0.5) / (half, height)`), is within 0.75 / height of distance 1 from that
  corner, the pixel is drawn `kArc`, over its estimate (the estimate is still kept).
- **The camera's ray** (right half): with `forward = normalize(kLookAt - kEye)`,
  `right = normalize(cross(forward, (0, 1, 0)))`, `up = cross(right, forward)`, and
  `screen = ((x - half + 0.5, y + 0.5) / (half, height)) * 2 - 1`, the direction is
  `normalize(forward + screen.x kTanHalf right - screen.y kTanHalf up)`. A ray query from `kEye`, least distance 0,
  greatest 1000, `gl_RayFlagsOpaqueEXT`, cull mask `0xFF`, walked with `rayQueryProceedEXT` to the end. Nothing
  committed: the pixel is `kSky`, and nothing is averaged.
- **The openness**: the hit point p; the normal `(0, 1, 0)` on the floor (custom index `kFloor`), else
  `normalize(p - kBallCentre)`. The origin is Lesson 129's `OffsetRayOrigin(p, n)`, ported to GLSL (Lesson 132's
  apps have the port). `samples` rays from it, cosine-weighted about n (Duff and others' basis, as Lesson 135's App A:
  r, then φ = 2π times the next number, `(cos φ sqrt(r), sin φ sqrt(r), sqrt(1 - r))`), each a query with least
  distance 0, greatest 1000, opaque, mask `0xFF`. The estimate is the rays that commit nothing over `samples`.
- **The running mean**: on frame 0, the mean is the estimate; on frame k > 0, the mean is the average's red before
  plus (the estimate minus it) over k + 1. Store `(mean, 0, 0, 1)` in the average and `(mean, mean, mean, 1)` in the
  picture (or `kArc` where the arc is).

## Options

| Option | Meaning | Default |
|---|---|---|
| `--samples N` | darts, and occlusion rays, a pixel a frame | 4 |
| `--seed N` | the seed of the CPU's generator, which gives each frame its own seed | 136 |

The checks run at 512 x 256 for 16 frames (`--width 512 --height 256 --frames 16`, the spec's `args` line). Try
`--frames 1`: one frame's grain, four times the spread. Try `--frames 256`: the darts settle on 200 of 255.

## The checks (`expected.spec`)

Stage 3, `Shaders/converge.comp`: **Every ray query is walked through the scene**.

Stage 5, the picture:

- The darts land inside the quarter circle pi / 4 of the time
- Every pixel throws its own darts
- Sixteen frames are averaged, each with new darts
- The floor under the ball is three quarters open
- The ball's front, at its middle, is half open
- The open floor near the camera does not shade itself

Some mistakes pass every check, and are wrong all the same: a running mean that weighs frame k by 1 / k (frame 0 is
dropped, and the grain is that of 15 frames, too close to 16's to tell), no barrier before a later frame reads the
average, and the average moved from `UNDEFINED` every frame. On this GPU the last two showed nothing,
and validation layer 1.4.357, through FRG's messenger, reported nothing (Lesson 136, Step 7 has the runs).

## Running it

```
RunApps.bat 136a
```
