# App 131a: a clay city

Lesson 131, traced ambient occlusion. Fifteen buildings, each a box, on open ground under an even, overcast sky, drawn
as clay. How bright a point is depends on how much of the sky above it is open: that is **ambient occlusion**. Each
frame a compute shader sends one ray query from the camera through each pixel to find what it sees, and **one** short
occlusion ray from there, in a cosine-weighted direction turned by a hash of the pixel and the frame. The answer, 1 if
the ray got out and 0 if it met something, is added to the pixel's **running sum**, kept from frame to frame in a
buffer; beside it the shader keeps the pixel's **guides**: which surface it sees, which way that faces, how far it is.
A second shader divides each sum by the frames so far and averages each pixel with its neighbours, but only with those
that see the same face of the same surface: an **edge-aware filter**. It also uses two older lessons:
[126](../../lessons/126-ray-queries-from-a-compute-shader.html) (cosine-weighted directions about a normal, turned by
two directions across it) and [115](../../lessons/115-blas-and-tlas.html) (one bottom level, many instances, each with
its own transform and custom index).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::ClayCity>(argc, argv)`.
- `Source/ClayCity.hpp` and `Source/ClayCity.cpp`: the class `Apps::ClayCity`, derived from `FRG::Framework::App`: its
  options, its Setup and its frames.
- `Source/Shaders/trace.comp`: what each pixel sees, its one occlusion ray, the running sum and the guides.
- `Source/Shaders/filter.comp`: the mean so far, filtered, as clay.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, and stage 3 looks
for `Shaders/trace.comp` by this path.

## The device and the city

- The device: compute; the extensions `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations` and
  `VK_KHR_ray_query`; the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`.
- Two meshes, each in a bottom level of its own, built with `RayTracing::BuildBottomLevel` (Lesson 118): the ground,
  `Common::MakePlane(1, 1)`, and a box, `Common::MakeCube(1)`, the cube of side 1 centred on the origin. For each: its
  vertices (`Common::Vertex3D`, 32 bytes, the position first) and its indices in two `Resources::HostBuffer`s with the
  usages build input, read only, and shader device address; a `TriangleMeshDesc` with a stride of 32 bytes;
  `ValidateTriangles` (a problem ends Setup, `InvalidArgument`); `DescribeTriangles`.
- Sixteen instances in one top level, built with `RayTracing::BuildTopLevel`, each through `MakeInstance` (a refusal
  ends Setup, `InvalidArgument`), its matrix copied column by column, as glm keeps it. First the fifteen buildings, in
  this order: building k (k from 1) is the box scaled to its width (along x, east), height and depth (along z, south,
  towards the camera), then moved to (x, height / 2, z), so that it stands on the ground; its custom index is k. Last
  the ground, scaled by 400, custom index 0: stored last, its place in the top level, 15, is not its custom index.

| k | x | z | width | depth | height |
|---|---|---|---|---|---|
| 1 | -3.6 | -3.6 | 1.6 | 1.6 | 2.2 |
| 2 | -1.2 | -3.6 | 1.6 | 1.2 | 4.0 |
| 3 | 1.2 | -3.6 | 1.4 | 1.6 | 1.4 |
| 4 | 3.6 | -3.6 | 1.6 | 1.6 | 3.0 |
| 5 | -3.6 | -1.2 | 1.2 | 1.6 | 1.0 |
| 6 | 1.2 | -1.2 | 1.6 | 1.6 | 2.6 |
| 7 | 3.6 | -1.2 | 1.0 | 1.0 | 5.0 |
| 8 | -3.6 | 1.2 | 1.6 | 1.6 | 3.4 |
| 9 | -1.2 | 1.2 | 1.6 | 1.0 | 1.2 |
| 10 | 1.2 | 1.2 | 1.8 | 1.8 | 0.6 |
| 11 | 3.6 | 1.2 | 1.6 | 1.4 | 1.8 |
| 12 | -3.6 | 3.6 | 1.4 | 1.4 | 1.6 |
| 13 | -1.2 | 3.6 | 1.6 | 1.6 | 2.0 |
| 14 | 1.2 | 3.6 | 1.6 | 1.6 | 0.8 |
| 15 | 3.6 | 3.6 | 1.6 | 1.6 | 1.2 |

  The lot at (-1.2, -1.2) is left empty, a square. Logged: `the city: 15 buildings of one box, a top level of N bytes`.

## The buffer, the picture, the set

- The **pixels**: one record of 32 bytes for each pixel of the target, in a `Resources::BufferBuilder` buffer, usage
  storage buffer, memory `DeviceLocal`: only the GPU reads and writes it, and it keeps its contents from frame to frame.
  Logged: `the pixels: W x H records of 32 bytes`.
- The **picture**: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source; written by `filter.comp`,
  blitted onto the target pixel for pixel (with `--window` the target is a swapchain image without storage usage).
- One set layout, all for the compute stage: binding 0 the top level, 1 a storage buffer (the pixels, the whole
  buffer), 2 a storage image (the picture). One set of it.
- Two compute pipelines with that layout and 20 bytes of push constants, `width`, `height`, `frame` (three
  `uint32_t`), `radius` (an `int32_t`) and `edges` (a `uint32_t`): `trace.comp` and `filter.comp`, both over
  `DispatchFor` of the target's size for groups of 8 x 8, checked by `ValidateDispatch`. Logged:
  `the picture: W x H, X x Y groups of 8 x 8`.
- Frame f (from 0) pushes `frame = f`, the radius, and `edges` 1 (0 with `--plain`). One command buffer: `trace.comp`;
  a barrier from the compute shader's storage writes to its storage reads; the picture from `UNDEFINED` to `GENERAL`;
  `filter.comp`; the picture to `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the
  blit; the target to its final layout; one `Submit`.

## The shaders

`Source/Shaders/trace.comp` starts with these lines, the contract with the app's set and push constants, and these
constants, which the checks depend on:

```glsl
#version 460
#extension GL_EXT_ray_query : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0) uniform accelerationStructureEXT city;

struct Pixel
{
    vec3  normal;   // which way the surface faces
    float depth;    // the distance along the camera's ray
    float sum;      // open rays so far, one a frame
    uint  id;       // the custom index: 0 the ground, k building k; kSky the sky
    vec2  unused;   // to 32 bytes
};
layout(set = 0, binding = 1, std430) buffer Pixels
{
    Pixel pixel[];
} pixels;

layout(push_constant) uniform Push
{
    uint width;    // the picture's size
    uint height;
    uint frame;    // this frame's number, from 0
} push;

// The camera: a pinhole at kEye looking at kLookAt.
const vec3  kEye     = vec3(5.5, 6.5, 8.5);
const vec3  kLookAt  = vec3(0.0, 0.8, 0.0);
const float kTanHalf = 0.50;   // the tangent of half the angle of view, top to bottom

const uint  kSky     = 0xFFFFu;
const float kTmin    = 0.001;  // an occlusion ray starts past the surface it leaves
const float kRadius  = 1.0;    // occlusion is of what is near
```

One invocation for each pixel (x, y); one outside `width` by `height` returns. Its record is number
`k = y × width + x`.

- The camera's ray: `forward = normalize(kLookAt - kEye)`, `right = normalize(cross(forward, (0, 1, 0)))`,
  `up = cross(right, forward)`; `screen = ((x + 0.5) / width × 2 - 1, (y + 0.5) / height × 2 - 1)`;
  `direction = normalize(forward + screen.x (width / height) kTanHalf right - screen.y kTanHalf up)`. From `kEye`,
  least distance 0.001, greatest 100, flags `gl_RayFlagsOpaqueEXT`, cull mask 0xFF, walked to the end.
- No committed triangle: the record's `id` is `kSky`, and nothing else is written. Otherwise, with t the committed
  distance: the hit point is `kEye + t direction`; `id` is the committed custom index.
- The normal: (0, 1, 0) for the ground (`id` 0). For a building, the hit point in the box's own space, the committed
  object-space origin plus t times the committed object-space direction: the face hit is the axis on which it is
  farthest from the centre, and the normal is that axis with that coordinate's sign. The buildings are scaled and
  moved, never turned, so that is the normal in the world too.
- Two directions across the normal (Duff and others' basis): `s = 1` if `normal.z >= 0`, else -1;
  `a = -1 / (s + normal.z)`; `b = normal.x normal.y a`; `tangent = (1 + s normal.x² a, s b, -s normal.x)`;
  `other = (b, s + normal.y² a, -normal.y)`.
- The one direction: `u = (Hash(x 1973 + y 9277 + f 26699), Hash(x 26699 + y 3181 + f 1973))` times
  2.3283064365386963e-10 (1 / 2^32), in `uint` arithmetic, f the frame, with `Hash` the "lowbias32" mix:
  `x ^= x >> 16; x *= 0x7feb352d; x ^= x >> 15; x *= 0x846ca68b; x ^= x >> 16`. `r = sqrt(u.x)`, `phi = 2π u.y`;
  `d = r cos(phi) tangent + r sin(phi) other + sqrt(1 - u.x) normal`. From the hit point, least distance `kTmin`,
  greatest `kRadius`, flags `gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT`, cull mask 0xFF, walked to the
  end. `open` is 1 if it commits nothing, else 0. Any other hash of x, y and f will do (the checks were measured with
  two others); the same direction at every pixel, or every frame, will not.
- The running sum: `sum` = (0 on frame 0, else the record's `sum`) + `open`. Then `normal`, `depth` = t and `id` are
  written.

`Source/Shaders/filter.comp`: GLSL 450, local size 8 x 8; binding 1, the same `Pixel` records, `readonly`; binding 2,
the picture, `rgba8` `writeonly image2D`; all five push constants. For each pixel inside `width` by `height`, with
`kShade` (0.16, 0.13, 0.12), `kClay` (0.95, 0.91, 0.85) and `kSun` (0.48, 0.80, 0.36):

- `id` of `kSky`: the sky, `mix((0.45, 0.58, 0.78), (0.85, 0.87, 0.90), y / height)`, and nothing more.
- Otherwise every neighbour (x + dx, y + dy), dx and dy from `-radius` to `radius`, inside the picture: its weight
  `exp(-(dx² + dy²) / (2 sigma²))`, `sigma` = `max(radius × 0.5, 0.5)`; 0 if the neighbour is sky; with `edges` not
  0, also 0 if its `id` is not the pixel's, or the dot product of its normal and the pixel's is under 0.9. Two sums:
  the weights times the neighbours' `sum`, and the weights.
- `open` = the first over the second (the second kept from 0 by at least 1e-6), over `frame + 1`; the colour
  `mix(kShade, kClay, open)` times `0.72 + 0.28 max(dot(normal, kSun), 0)`, alpha 1.

## Options

| Option | What it does | Default |
|---|---|---|
| `--radius N` | the filter's radius in pixels, 0 to 8; 0 draws each pixel's mean as it is; anything else ends Setup with `InvalidArgument` | 3 |
| `--plain` | the plain Gaussian filter: `edges` 0, no guides | off |

Try `--frames 1`: one ray a pixel, filtered; `--radius 0 --frames 1`: the raw grain of one ray; `--plain`: the walls'
shade creeping onto the roofs. The checks run at 480 x 320 and 16 frames (`--width 480 --height 320 --frames 16`, the
spec's `args` line): the capture is frame 15, sixteen rays a pixel.

## The checks (`expected.spec`)

Stage 3, `Shaders/trace.comp`: **Every ray query is walked through the scene**, and **The surface is told by the
custom index**.

Stage 5, the picture:

- Open ground, far from every building, is clay with every ray out
- The ground beside a building darkens with the cosine's share of the sky
- A wall facing a tall neighbour is as dark as its cosine says
- A roof's edge keeps the roof's colour
- Where two buildings meet in the picture, neither takes the other's shade
- Sixteen frames' rays, filtered: the grain is gone
- The tower stands at (3.6, -1.2), 5 high

Stage 4 catches what the picture cannot show: a missing barrier between `trace.comp` and `filter.comp` ("READ_AFTER_WRITE
hazard detected").

Four things no check here can see, each measured to pass all five stages on the course's GPU: the sum not started from 0
on frame 0 (the buffer happened to hold zeros); a sky neighbour not left out (with the edge flag its `id` already
leaves it out); a `sigma` of the radius, not half of it; the occlusion ray without `gl_RayFlagsTerminateOnFirstHitEXT`.
Write them as above, and check them by reading.

## Running it

```
RunApps.bat 131a
```
