# App 131b: bent normals in a courtyard

Lesson 131, traced ambient occlusion. Four stone balls on a cobbled floor, under an even sky with a low lamp to one
side. Each pixel sends sixteen short occlusion rays about its normal and counts those that get out, its **openness**;
it also adds up the directions of those that got out. That sum points along the **bent normal**: the way the open sky
lies from that point, which leans away from whatever hides the rest. The cobbles are a **normal map**: on the floor,
the normal the rays stand on, and the lamp lights, is the map's, turned into the world by the floor's tangent frame. A
second shader takes, for each tile of 32 x 32 pixels, the mean of its pixels' sums, a tree in shared memory, and the
picture draws each tile's mean bent normal as a needle, with a dot of its colour at the tile's centre: an average of
some 16,000 rays, steady without any filter. It also uses two older lessons:
[33](../../lessons/33-tangent-space.html) (a normal map decoded from its colour, turned by T, B and N) and
[58](../../lessons/58-reductions.html) (a tree in shared memory, a barrier at every step, invocations past the edge
that bring 0).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Courtyard>(argc, argv)`.
- `Source/Courtyard.hpp` and `Source/Courtyard.cpp`: the class `Apps::Courtyard`, derived from
  `FRG::Framework::App`: its option, its Setup and its frames.
- `Source/Shaders/ao.comp`: what each pixel sees, its mapped normal, its sixteen rays, its openness and its bent sum.
- `Source/Shaders/tiles.comp`: the tree: each tile's mean bent normal and openness.
- `Source/Shaders/picture.comp`: the picture, the needles and the dots.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, and stage 3 looks
for `Shaders/ao.comp` by this path.

## The device and the scene

- The device: as App A's: compute; `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations`,
  `VK_KHR_ray_query`; `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`.
- Two meshes, each in a bottom level of its own, built as in App A: the floor, `Common::MakePlane(1, 1)`, and a ball,
  `Common::MakeSphere(1, 64, 32)`.
- Five instances in one top level: first the floor, scaled by 200, custom index 0; then the four balls, in this order,
  each the sphere scaled by its radius r and moved to (x, r, z), so that it rests on the floor, custom index 1:

| x | z | r |
|---|---|---|
| -1.7 | -0.6 | 0.75 |
| 0.7 | -1.2 | 0.55 |
| 1.6 | 0.5 | 0.38 |
| -0.3 | 0.9 | 0.25 |

  Logged: `the scene: 4 balls on a floor, a top level of N bytes`.

## The normal map

- 64 x 64 texels, `VK_FORMAT_R8G8B8A8_UNORM`, usage sampled and transfer destination, one cobble. Texel (x, y): with
  `dx = (x + 0.5) / 64 - 0.5`, `dy = (y + 0.5) / 64 - 0.5` and `r` the length of (dx, dy): if `r < 0.42`, the cobble's
  side leans by `lean = 0.75 r / 0.42`, and the normal is `(dx / r lean, dy / r lean, sqrt(1 - lean²))` (r kept from 0
  by at least 1e-6); otherwise the mortar, `(0, 0, 1)`. Each of its three numbers n is stored as
  `round((n + 1) / 2 × 255)`; alpha 255. x of the map is the way u grows, y the way v grows (down the rows), z out of
  the floor.
- Copied in from a `Resources::HostBuffer` (usage transfer source) with `MakeBufferImageCopy` and
  `vkCmdCopyBufferToImage`, in `TRANSFER_DST_OPTIMAL`, then moved to `SHADER_READ_ONLY_OPTIMAL`, all in one
  `ImmediateSubmit`. Logged: `the normal map: 64 x 64 texels, one cobble`.
- A sampler: linear, repeat on every axis. The floor's (u, v) is its (x, z) over 0.5: one cobble every 0.5 by 0.5.

## The buffers, the picture, the set

- The **pixels**: 32 bytes for each pixel of the target; the **tiles**: 16 bytes for each tile of 32 x 32 pixels, the
  counts rounded up, `ceil(width / 32) × ceil(height / 32)`. Both `Resources::BufferBuilder` buffers, usage storage
  buffer, memory `DeviceLocal`. Logged: `the tiles: N of 32 x 32 pixels`.
- The **picture**: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source; blitted onto the target.
- One set layout, all for the compute stage: binding 0 the top level, 1 a combined image sampler (the map, in
  `SHADER_READ_ONLY_OPTIMAL`), 2 a storage buffer (the pixels), 3 a storage buffer (the tiles), 4 a storage image (the
  picture). One set of it.
- Three compute pipelines with that layout and 12 bytes of push constants, `width`, `height` and `needles` (three
  `uint32_t`): `ao.comp` and `picture.comp` over `DispatchFor` of the target's size for groups of 8 x 8; `tiles.comp`
  over `DispatchFor` of the target's size for 32 x 32, one group a tile, its local size 16 x 16, after
  `SharedMemoryFits` of 4096 bytes. Each count checked by `ValidateDispatch` with the shader's own local size. Logged:
  `the picture: W x H, X x Y groups of 8 x 8; the tiles: X x Y groups of 16 x 16`.
- One command buffer a frame: `ao.comp`; a barrier from the compute shader's storage writes to its storage reads;
  `tiles.comp`; the same barrier; the picture from `UNDEFINED` to `GENERAL`; `picture.comp`; the picture to
  `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit; the target to its final
  layout; one `Submit`. `needles` is 1, or 0 with `--hide_needles`.

## The shaders

`Source/Shaders/ao.comp` starts with these lines and constants, which the checks depend on:

```glsl
#version 460
#extension GL_EXT_ray_query : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0) uniform accelerationStructureEXT scene;
layout(set = 0, binding = 1) uniform sampler2D cobbles;   // the normal map: one cobble, repeated

struct Pixel
{
    vec4 bent;     // xyz: the sum of the open directions; w: how many of the 16 got out
    vec4 normal;   // xyz: the normal the rays stand on, mapped on the floor; w: the surface, kFloor or kBall
};
layout(set = 0, binding = 2, std430) writeonly buffer Pixels
{
    Pixel pixel[];
} pixels;

layout(push_constant) uniform Push
{
    uint width;    // the picture's size
    uint height;
} push;

// The camera: a pinhole at kEye looking at kLookAt.
const vec3  kEye     = vec3(0.0, 4.0, 4.6);
const vec3  kLookAt  = vec3(0.0, 0.2, -0.4);
const float kTanHalf = 0.42;   // the tangent of half the angle of view, top to bottom

const float kFloor   = 0.0;    // the floor's custom index, and its surface in the record
const float kBall    = 1.0;
const float kCobble  = 0.5;    // one cobble, the whole map, covers 0.5 x 0.5 of the floor
const uint  kSamples = 16u;    // occlusion rays a pixel
const float kTmin    = 0.001;  // an occlusion ray starts past the surface it leaves
const float kRadius  = 0.8;    // occlusion is of what is near
```

One invocation for each pixel (x, y) inside `width` by `height`; its record is number `y × width + x`.

- The camera's ray as App A's, with these constants, walked to the closest hit. The floor fills the view: every pixel
  hits. t the committed distance, the hit point `kEye + t direction`.
- The custom index 0, the floor: its own normal `surface` is (0, 1, 0); the map's normal
  `tn = textureLod(cobbles, hit.xz / kCobble, 0).rgb × 2 - 1`; the normal the rays stand on,
  `normalize(tn.x T + tn.y B + tn.z N)` with T (1, 0, 0), B (0, 0, 1) and N (0, 1, 0). Otherwise a ball: `surface` and
  the normal are both the hit point less the ball's centre (the fourth column of the committed object-to-world matrix),
  normalised.
- Two directions across the normal and the hash as App A's. The rotation: `(Hash(x 1973 + y 9277), Hash(x 26699 +
  y 3181))` times 1 / 2^32. Ray i of 16: `u = fract(((i + 0.5) / 16, bitfieldReverse(i) / 2^32) + rotation)`,
  `r = sqrt(u.x)`, `phi = 2π u.y`, `d = r cos(phi) tangent + r sin(phi) other + sqrt(1 - u.x) normal`.
- A direction with `dot(d, surface) <= 0` leaves below the surface itself: blocked, not traced. Any other is traced from
  the hit point, least distance `kTmin`, greatest `kRadius`, flags `gl_RayFlagsOpaqueEXT |
  gl_RayFlagsTerminateOnFirstHitEXT`, cull mask 0xFF, walked to the end. If it commits nothing, it is open: `d` is added
  to the sum and 1 to the count.
- The record: `bent = (sum, count)`, `normal = (the normal, 0 for the floor or 1 for a ball)`.

`Source/Shaders/tiles.comp`: GLSL 450, local size 16 x 16; binding 2, the same records, `readonly`; binding 3, a std430
`writeonly` buffer of `vec4 tile[]`; the push constants `width` and `height`; a `shared vec4` array of 256. Group
(gx, gy) is the tile whose corner is (32 gx, 32 gy). Invocation (x, y) of the dispatch brings the sum of the `bent`
of the four pixels (2x, 2y), (2x + 1, 2y), (2x, 2y + 1) and (2x + 1, 2y + 1), each only if it is inside the picture,
else nothing; it writes that into its place, `gl_LocalInvocationIndex`, then `barrier()`; a tree of strides 128, 64
down to 1, a `barrier()` at the end of every step, every invocation reaching every barrier. Invocation 0 writes tile
`gy × (the number of groups across) + gx`: the sum's xyz made of length 1 (or 0 if it is 0), and its w over the tile's
own pixels times 16, its pixels being `min(32, width - 32 gx) × min(32, height - 32 gy)`.

`Source/Shaders/picture.comp`: GLSL 450, local size 8 x 8; bindings 2 and 3 `readonly`, binding 4 the picture, `rgba8`
`writeonly image2D`; all three push constants; ao.comp's `kEye` and `kLookAt`. For each pixel inside the picture:

- Its colour: the floor's `(0.80, 0.76, 0.70)` or a ball's `(0.86, 0.50, 0.36)` (by the record's w), times
  `0.55 × count / 16 + 0.45 × max(dot(normal, normalize(-0.55, 0.65, 0.52)), 0)`: the even sky by its openness, a lamp
  low on the left on its mapped normal.
- With `needles` not 0: its tile t, the pixel over 32; the tile's mean m; the tile's centre, its corner plus half of
  its size inside the picture (a tile at the edge is cut short); `forward`, `right`, `up` as the camera's; the tip, the
  centre plus 14 × (dot(m, right), -dot(m, up)). A pixel whose centre (x + 0.5, y + 0.5) lies within 0.6 of the
  segment from the centre to the tip is ink, `(0.08, 0.08, 0.10)`; one within 3 of the centre is the dot,
  `(m.xyz × 0.5 + 0.5) × m.w`.
- Alpha 1.

## Options

| Option | What it does | Default |
|---|---|---|
| `--hide_needles` | the picture alone, without the needles and dots | off |

The checks run at 528 x 336 (`--width 528 --height 336`, the spec's `args` line): 16 tiles across and a 17th of 16
pixels, 10 down and an 11th of 16.

## The checks (`expected.spec`)

Stage 3, `Shaders/ao.comp`: **Every ray query is walked through the scene**, and **The floor is told from a ball by the
custom index**.

Stage 5, the picture:

- An open tile's needle stands straight up
- In front of the big ball the bent normal leans away from it
- Beside the small ball the bent normal leans away from it
- A tile cut short by the picture's edge is averaged over its own pixels
- A cobble is lit on the lamp's side
- A cobble is dark on the far side from the lamp
- The big ball's underside stands on its own normal
- The floor beside the big ball is in its shade

Stage 4 catches a missing barrier between `ao.comp` and `tiles.comp`, or between `tiles.comp` and `picture.comp`
("READ_AFTER_WRITE hazard detected"), and the normal map left in `TRANSFER_DST_OPTIMAL`.

Three things no check here can see, each measured to pass all five stages on the course's GPU: the map's normal not made
of length 1 after the turn; the map read with `texture()` instead of `textureLod()` at level 0 (in a compute shader the compiler makes `texture()`
a read at level 0 too, the same code; and the map has one level); the
same sixteen directions at every pixel (App A's checks catch that mistake). Write them as above, and check them by
reading.

## Running it

```
RunApps.bat 131b
```
