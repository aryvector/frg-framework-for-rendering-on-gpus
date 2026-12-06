# App 135a: a ball in a furnace

Lesson 135, the rendering equation. One ball, painted in four bands, path traced twice side by side by ray queries
from a compute shader. On the left it sits in a **furnace**: a closed room whose every surface gives off the same
light and whose walls reflect all the light they receive. In there every path brings back the same light, whatever it
meets, as long as what it meets reflects all of it: so the ball's white bands **vanish**, and only its grey band, which
reflects half, shows. That is the furnace test of [Lesson 134](../../lessons/134-path-tracer-scaffolding.html): a scene
whose answer is known exactly, so a wrong weight in the rendering equation shows as a band that does not vanish. On
the right the same ball hangs in a sky, and every band shows. Each band chooses its bounce directions its own way:
cosine-weighted, uniform over the hemisphere, or under a clear coat that reflects Schlick's share and passes on the
rest, as [Lesson 38](../../lessons/38-energy-conservation-and-fresnel.html) taught. Twelve rows under the furnace are
painted with Lesson 134's `FurnaceRadiance`, the CPU's answer: where the GPU's paths are right, there is no line between
them.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Furnace>(argc, argv)`.
- `Source/Furnace.hpp` and `Source/Furnace.cpp`: the class `Apps::Furnace`, derived from `FRG::Framework::App`: its
  options, its Setup (the device, the scene, the picture, the pipeline) and its frame.
- `Source/Shaders/furnace.comp`: the path tracer.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, and stage 3 looks
for `Shaders/furnace.comp` by this path.

## The device and the scene

- The device: compute; the extensions `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations` and
  `VK_KHR_ray_query`; the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`.
- One mesh, `Common::MakeSphere(1, 64, 32)`, in one bottom level built with `RayTracing::BuildBottomLevel` (Lesson 118):
  its vertices (`Common::Vertex3D`, 32 bytes, the position first) and indices in two `Resources::HostBuffer`s with the
  usages build input, read only, and shader device address; a `TriangleMeshDesc` with a stride of 32 bytes;
  `ValidateTriangles` (a problem ends Setup, `InvalidArgument`); `DescribeTriangles`.
- Two instances of it in one top level (`RayTracing::BuildTopLevel`), each through `MakeInstance` (a refusal ends
  Setup, `InvalidArgument`): first **the room**, the sphere scaled by 100, custom index 0, mask `0x01`; then **the
  ball**, the sphere as it is at the centre, custom index 1, mask `0x02`. Logged:
  `the scene: a room of radius 100 round a ball of radius 1, a top level of N bytes`.

## The picture, the plan and the frame

- The **picture**: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source; written by `furnace.comp`,
  blitted onto the target pixel for pixel (with `--window` the target is a swapchain image without storage usage).
- One set layout for the compute stage: binding 0 a storage image (the picture), binding 1 the top level. One set.
- One compute pipeline from `Shaders/furnace.comp` with that layout and 24 bytes of push constants (`Furnace::Push`):
  `float furnace[4]`, then `uint32_t maxBounces`, then `uint32_t samples`.
- The plan: `PathTracing::PlanPathTracer` (Lesson 134) of the target's size, the samples, the bounces and groups of
  8 x 8; its groups checked by `ValidateDispatch` (a problem ends Setup, `NotSupported`) and dispatched. Logged:
  `the plan: X x Y groups of 8 x 8, at most N rays a frame`.
- The push constants: `furnace` is `PathTracing::FurnaceRadiance` of the emission (0.11, 0.13, 0.15), an albedo of
  (1, 1, 1) and the bounces, then 1; `maxBounces` and `samples` from the options. Logged:
  `the furnace's answer: R G B`.
- The frame: the picture from `UNDEFINED` to `GENERAL`; the pipeline, the set, the push constants, the dispatch; the
  picture to `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit; the target to
  its final layout; one `Submit`.

## The shader

`Source/Shaders/furnace.comp` starts with these lines, the contract with the app's set and push constants, and these
constants, which the checks depend on:

```glsl
#version 460
#extension GL_EXT_ray_query : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;

layout(push_constant) uniform Push
{
    vec4 furnace;      // FurnaceRadiance, worked out on the CPU: rgb, and 1
    uint maxBounces;   // bounces after the camera's ray
    uint samples;      // paths a pixel
} push;

const float kPi = 3.14159265358979;

// The camera: each half is its own square view of the ball, from kEye towards kLookAt.
const vec3  kEye     = vec3(0.0, 0.3, 3.2);
const vec3  kLookAt  = vec3(0.0, 0.0, 0.0);
const float kTanHalf = 0.5;    // the tangent of half the angle of view

const uint  kRoom = 0u;        // the custom indices; the ball's is 1
const uint  kFurnaceMask = 0x03u, kSkyMask = 0x02u;   // the furnace sees the room and the ball, the sky half the ball
const vec3  kEmission = vec3(0.11, 0.13, 0.15);       // what every surface of the furnace gives off
const float kGrey = 0.5;       // the grey band's albedo; every other surface's is 1
const float kF0 = 0.04;        // the coat's reflectance straight on
const float kLift = 0.001;     // a bounce ray starts this far off its surface, along the normal
const int   kSwatchRows = 12;  // the strip under the furnace, painted with push.furnace
```

One invocation for each pixel (x, y); one outside the image's size returns. The left half, x below half the width, is
the furnace; the right half is the sky.

- **The strip**: in the furnace half, the last 12 rows are `push.furnace`, alpha 1. Nothing is traced there.
- **The camera's ray**: each half its own square view. With `forward = normalize(kLookAt - kEye)`,
  `right = normalize(cross(forward, (0, 1, 0)))`, `up = cross(right, forward)`, and
  `screen = ((x mod half + 0.5, y + 0.5) / (half, height)) * 2 - 1`, the direction is
  `normalize(forward + screen.x (half / height) kTanHalf right - screen.y kTanHalf up)`.
- **The random numbers**: a state for each pixel, `Hash(x * 9781 ^ y * 6271 ^ 0x9E3779B9)` in `uint` arithmetic, with
  `Hash` the "lowbias32" mix (`x ^= x >> 16; x *= 0x7feb352d; x ^= x >> 15; x *= 0x846ca68b; x ^= x >> 16`); each
  number the state hashed again, its top 24 bits over 2^24.
- **A path** (`samples` of them a pixel, averaged): Lesson 134's loop, from the eye along the camera's ray, the
  throughput 1, for `bounce` from 0 up to and including `maxBounces`:
  1. A ray query from the origin, least distance 0, greatest 1000, flags `gl_RayFlagsOpaqueEXT`, cull mask
     `kFurnaceMask` in the furnace half and `kSkyMask` in the sky half, walked to the end.
  2. Nothing committed: in the sky half add the throughput times `Sky(direction)`; in the furnace nothing (it is
     closed); the path ends.
  3. Otherwise the hit point p (origin + t direction); the normal: the room's points in, `-normalize(p)`, the ball's
     out, `normalize(p)`. In the furnace add the throughput times `kEmission`. After the last bounce the path ends.
  4. One sample of the rendering equation's integral: a direction w with its probability density `pdf`, and the BRDF
     `f`; the throughput is multiplied by `f x cos(theta) / pdf`, cos(theta) being `dot(w, n)`; the next ray starts at
     `p + kLift n` along w.
- **What each surface reflects**, by the normal's y on the ball:
  - the room, and the ball where y > 0.5: white, cosine-weighted directions, `f = 1 / pi`, `pdf = cos(theta) / pi`;
  - 0 < y <= 0.5: white under a clear coat. `F = Schlick(max(dot(n, -direction), 0))`, with
    `Schlick(c) = kF0 + (1 - kF0)(1 - c)^5`. With probability F (a random number below F) the mirror: the next ray
    goes along `reflect(direction, n)`, and the throughput is multiplied by F over the probability of choosing it,
    F / F. Otherwise the white beneath: cosine-weighted, `f = (1 - F) / pi`, `pdf = (1 - F) cos(theta) / pi`;
  - -0.5 < y <= 0: grey, cosine-weighted, `f = kGrey / pi`, `pdf = cos(theta) / pi`;
  - y <= -0.5: white, directions uniform over the hemisphere, `f = 1 / pi`, `pdf = 1 / (2 pi)`.
- **The directions**, about the normal through Duff and others' basis (`s = 1` if `n.z >= 0`, else -1;
  `a = -1 / (s + n.z)`; `b = n.x n.y a`; `tangent = (1 + s n.x² a, s b, -s n.x)`; `other = (b, s + n.y² a, -n.y)`;
  a local direction (lx, ly, lz) is `lx tangent + ly other + lz n`): cosine-weighted, r and then φ = 2π times the
  next number, `(cos φ sqrt(r), sin φ sqrt(r), sqrt(1 - r))`; uniform, c and then φ, with `s = sqrt(max(0, 1 - c²))`,
  `(cos φ s, sin φ s, c)`.
- **The sky**: `Sky(w)` is `mix(horizon, zenith, sqrt(w.y))` for w.y >= 0, else `mix(horizon, ground, min(1, -4 w.y))`,
  with zenith (0.30, 0.52, 0.95), horizon (1.00, 0.80, 0.58), ground (0.16, 0.13, 0.11).
- The pixel: the sum over the paths, over `samples`; alpha 1.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--samples N` | paths a pixel | 64 |
| `--max_bounces N` | bounces after the camera's ray | 4 |

The checks run at 500 x 250 with the defaults (`--width 500 --height 250`, the spec's `args` line): 500 is not a
multiple of 8, so the groups must be rounded up. Try `--samples 4`: the grain of the uniform band and of the sky half
grows, and the furnace's white stays flat, since there every path brings back the same.

## The checks (`expected.spec`)

Stage 3, `Shaders/furnace.comp`: **Every ray query is walked through the scene**.

Stage 5, the picture:

- The furnace's walls bring back their light times the bounces plus one
- No seam between the furnace and FurnaceRadiance
- The white band vanishes in the furnace
- Cosine-weighted directions leave no grain on white
- The coated band conserves energy: it vanishes too
- The grey band reflects half: E plus half of four E
- Uniform directions: right on average
- Uniform directions: grainy
- The last row and column are traced

The furnace cannot tell one coat from another: a coat of any F0 conserves energy, and its band vanishes just the same
(measured: F0 0.5 passed all five stages). Nor can any check here see the sky half's bands, but the last row: they are
for the eye.

## Running it

```
RunApps.bat 135a
```
