# App 126b: a lamp over hills

Lesson 126, ray queries from a compute shader. A map, seen from straight above, of five hills and a lamp hung among
them. Where the lamp's light reaches, the ground is coloured by its height and lit by how squarely it faces the lamp;
where a hill stands between the ground and the lamp, it is in shadow. A compute shader makes the map, one invocation a
texel, with nothing but ray queries: three straight down find the ground under the texel and its slope, and one towards
the lamp says whether the lamp is in sight. The lit texels are counted on the GPU, and a bar over the map's first rows
shows their share. It also uses two older lessons: [62](../../lessons/62-subgroups-as-a-technique.html) (the device
asked what its subgroups can do; each subgroup's count in one `subgroupAdd`, and one lane, `subgroupElect`, adding it
with one atomic) and [56](../../lessons/56-the-dispatch-model.html) (a map whose sides are not multiples of the group,
group counts rounded up, and invocations past the edge that return before they draw or count anything).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Beacon>(argc, argv)`.
- `Source/Beacon.hpp` and `Source/Beacon.cpp`: the class `Apps::Beacon`, derived from `FRG::Framework::App`: its
  options, its Setup, its frames and its Cleanup.
- `Source/Shaders/visibility.comp`: the map, and the count.
- `Source/Shaders/bar.comp`: the bar.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, and stage 3 looks
for `Shaders/visibility.comp` by this path.

## The device and the subgroups

- The device: compute; the extensions `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations` and
  `VK_KHR_ray_query`; the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`.
- The subgroups: `VkPhysicalDeviceSubgroupProperties`, chained behind `VkPhysicalDeviceProperties2`. A GPU whose
  compute shaders have no subgroup operations, or whose operations do not include both basic and arithmetic, is refused:
  Setup ends with `NotSupported`. Logged: `subgroups: N lanes` (8 on the course's GPU).

## The terrain

The ground's height at (x, z), in floats, with `Bump(x, z, cx, cz, h, w) = h exp(-((x - cx)² + (z - cz)²) / w)`:

```cpp
Bump(x, z, -1.4f, -0.5f, 0.75f, 0.30f) + Bump(x, z, 1.5f, 0.8f, 0.95f, 0.40f) +
Bump(x, z, 0.3f, -1.5f, 0.60f, 0.20f) + Bump(x, z, -2.3f, 1.2f, 0.85f, 0.50f) +
Bump(x, z, 2.4f, -1.3f, 0.50f, 0.25f) + 0.08f * std::sin(2.3f * x + 0.5f) * std::cos(1.9f * z - 0.3f)
```

- A grid of 161 x 161 points over x and z from -4 to 4: point (i, j), i and j from 0 to 160, is at
  `x = -4 + 8 i / 160`, `z = -4 + 8 j / 160`, at that height; stored row by row (j outer), three floats each, 12 bytes.
- Each of the 160 x 160 squares is two triangles: with `a = j 161 + i`, `b = a + 1`, `c = a + 161`, `d = c + 1`, the
  indices `a, c, b` and `b, c, d`.
- Both in `Resources::HostBuffer`s with the usages build input, read only, and shader device address; a
  `TriangleMeshDesc` with a stride of 12; `ValidateTriangles` (a problem ends Setup, `InvalidArgument`);
  `DescribeTriangles`; `RayTracing::BuildBottomLevel` (Lesson 118). One instance of it, the identity transform, through
  `MakeInstance`, in a top level by `RayTracing::BuildTopLevel`. Logged:
  `the terrain: 51200 triangles, a bottom level of N bytes`.

## The map, the count, the frame

- The **map**: an image of the app's own, the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source,
  blitted onto the target pixel for pixel. The **count**: one `uint32_t` in a `Resources::HostBuffer`, usage storage
  buffer and transfer destination.
- The set, for the compute stage: binding 0 the map (a storage image in `GENERAL`), 1 the top level, 2 the count (a
  storage buffer).
- Two compute pipelines with that set's layout and 16 bytes of push constants: the lamp's (x, height, z) as three
  floats, then the side of one texel in the world, `t = 7 / width` (the map is 7 wide, x from -3.5 to 3.5).
  `visibility.comp` runs over `DispatchFor` of the target's size for groups of 8 x 8; `bar.comp` over `DispatchFor` of
  the width by 8 rows. Each count is checked by `ValidateDispatch`. Logged:
  `the map: W x H, X x Y groups of 8 x 8; the bar: X x Y`.
- One command buffer a frame: the count filled with 0; a barrier from the clear to the compute shader's storage reads
  and writes; the map from `UNDEFINED` to `GENERAL`; `visibility.comp`; a barrier from the compute shader's storage
  writes to its storage reads and writes; `bar.comp`; the host-read barrier (`RecordHostReadBarrier`) of the compute
  shader's storage writes; the map to `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`;
  the blit; the target to its final layout; one `Submit`.
- `Cleanup`: the last frame is over (the framework waited for it). If the count exists: `Invalidate`, read it, and log
  `lit: N of M texels`, with M the width times the height.

## The shaders

`Source/Shaders/visibility.comp` starts with these lines, the contract with the app, and these constants:

```glsl
#version 460
#extension GL_EXT_ray_query : require
#extension GL_KHR_shader_subgroup_arithmetic : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D map;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(set = 0, binding = 2, std430) buffer Lit
{
    uint texels;   // the lit texels of the whole map
} lit;

layout(push_constant) uniform Push
{
    vec3  lamp;    // the lamp, in the world
    float texel;   // the side of one texel, in the world
} push;

const float kMapHalf = 3.5;     // the map covers x from -3.5 to 3.5
const float kAbove   = 10.0;    // the downward rays start this high, above every hill
const float kTmin    = 0.001;   // a ray towards the lamp starts past the ground it leaves
const vec3  kLow     = vec3(0.42, 0.62, 0.30);   // the ground's colour at height 0
const vec3  kMid     = vec3(0.82, 0.71, 0.46);   // at 0.5
const vec3  kHigh    = vec3(0.97, 0.95, 0.92);   // at 1 and above
const vec3  kShadow  = vec3(0.26, 0.31, 0.46);   // what an unlit texel keeps of its colour
```

One invocation for each texel (x, y); one outside the map's size returns at once, before it draws or counts.

- The ground under a point (x, z): a ray query from (x, `kAbove`, z) straight down, (0, -1, 0), least distance 0,
  greatest `2 kAbove`, flags `gl_RayFlagsOpaqueEXT`, cull mask 0xFF, walked to the end; the height is `kAbove` less
  the committed distance; there is ground if it committed a triangle.
- The texel's point: `(-kMapHalf, -t height / 2) + ((x, y) + 0.5) t`, with t the push constants' `texel`. Its height
  h, and the heights hx at one texel on in x and hz at one texel on in z, each from the ground under it. If any of the
  three finds no ground, the texel is black, (0, 0, 0), and not lit.
- The ground point `p = (x, h, z)`; its normal `normalize(cross((0, hz - h, t), (t, hx - h, 0)))`.
- The lamp: from p towards the lamp, `reach` the distance and `towards` the direction normalised. A ray query from p,
  least distance `kTmin`, greatest `reach`, flags `gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT`, cull
  mask 0xFF, walked to the end. The texel is lit if it commits nothing.
- The colour: the tint is `mix(kLow, kMid, max(h, 0) / 0.5)` below 0.5, else `mix(kMid, kHigh, min((h - 0.5) / 0.5,
  1))`. Lit: `tint (0.45 + 0.55 max(dot(normal, towards), 0))`; not lit: `tint kShadow`. Then, where `floor(8 h)`
  differs from `floor(8 hx)` or from `floor(8 hz)`, a contour line: times 0.72. Then the lamp seen from above: where
  the distance from (x, z) to the lamp's (x, z) is below 0.045, (1, 0.86, 0.30); from 0.07 to 0.095 (both open),
  white. Alpha 1.
- The count: every lane (that has not returned) gives 1 if lit, else 0, to `subgroupAdd`; inside an `if` of
  `subgroupElect()`, that sum is added to `lit.texels` with `atomicAdd`.

`Source/Shaders/bar.comp`: GLSL 450, local size 8 x 8; binding 0 the map as above, binding 2 the count as above,
`readonly`. One invocation for each pixel of the first 8 rows; one outside them, or outside the width, returns. The
share is `texels / (width x height)`; the pixel is (1, 0.86, 0.30) where `x + 0.5 < share x width`, else
(0.08, 0.09, 0.14). Alpha 1.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--lamp_x X` | the lamp's x, in the world | -0.1 |
| `--lamp_z Z` | the lamp's z, in the world | 0.15 |
| `--lamp_height H` | the lamp's height above y = 0 | 0.75 |

Try `--lamp_height 1.5`: higher than every hill, the lamp leaves few shadows. Try `--lamp_x 2 --lamp_z -0.3`: it hangs
between two hills on the right. The checks run with the defaults, at 420 x 252 and 2 frames
(`--width 420 --height 252 --frames 2`, the spec's `args` line).

## The checks (`expected.spec`)

Stage 3, `Shaders/visibility.comp`: **Every ray query is walked through the scene**, **Each subgroup adds up its lit
texels in one operation**, **One lane of each subgroup adds its subgroup's count**, and **The counts are added to the
total atomically**.

Stage 5, the map at 420 x 252 with the default options:

- The lamp is drawn where it is
- Flat ground next to the lamp is lit
- Behind a hill, the lamp is hidden
- A hillside facing the lamp sees it, past nothing
- The bar reaches the share of lit texels: filled before it
- The bar reaches the share of lit texels: empty after it
- The last columns are traced
- The last rows are traced

Stage 4 catches a missing barrier between the clear and the count. A GPU whose subgroup operations are compared with
`==` against the two it needs, instead of with `Contains`, is refused: Setup ends.

Three things no check can see, each measured to pass all five stages on the course's GPU: the ray towards the lamp
without `gl_RayFlagsTerminateOnFirstHitEXT` (the same answer, a longer walk); the downward query's distance read
without the test for a hit (the map lies inside the terrain, so there is always ground); and the texel's point taken at
its corner, not its centre (half a texel moves no pixel a check reads by more than its tolerance). Write them as above,
and check them by reading.

## Running it

```
RunApps.bat 126b
```
