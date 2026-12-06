# App 150a: a room, and the light that bounced

Lesson 150, ReSTIR for indirect light. A small room, open at the front: a white floor, ceiling and back wall, a red
wall on the left, a green one on the right, and a white box, lit by **one square lamp** hanging under the ceiling. The
lamp faces down, so the ceiling gets no light from it at all: every bit of light on the ceiling has **bounced once**,
off the floor and the walls. Each pixel finds that light with **one bounce a frame**, and keeps the point the bounce
found, with the light leaving it, in a **reservoir**; the reservoir is then reused, from last frame and from three
neighbours, with the **Jacobian** that a neighbour's point needs. 768 by 256, three square panels of the same view:

| Left: **the lamp alone** | Middle: **one bounce, no reuse** | Right: **one bounce, with ReSTIR's reuse** |
|---|---|---|
| the lamp's light, [Lesson 146](../../lessons/146-restir-for-direct-light.html)'s way: a reservoir of 8 points on the lamp, one shadow ray | the left panel plus this frame's bounce, its point's light found [Lesson 141](../../lessons/141-multiple-importance-sampling.html)'s way | the left panel plus the reservoir reused from last frame and from 3 neighbours, one visibility ray |

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::BounceRoom>(argc, argv)`.
- `Source/BounceRoom.hpp` and `Source/BounceRoom.cpp`: the class `Apps::BounceRoom`, derived from
  `FRG::Framework::App`: its options, its Setup (the device, the room, the buffers, the pipeline) and its frame.
- `Source/Shaders/room.comp`: both passes and all three panels.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's.

## The device, the room, the buffers, the pipeline and the frame

- The device: compute, with the acceleration structure, deferred host operations and ray query extensions, and the
  features `accelerationStructure`, `rayQuery` and `bufferDeviceAddress`.
- **The room**: two bottom levels, `Common::MakePlane(1, 1)` (a square 1 across at y = 0) and `Common::MakeCube(1)`;
  seven instances, each placed by a column-major transform whose columns are the x axis, the y axis, the z axis and
  the place:

| Custom index | What | Bottom level | x axis | y axis | z axis | Place |
|---|---|---|---|---|---|---|
| 0 | the floor | square | (2, 0, 0) | (0, 1, 0) | (0, 0, 2) | (0, 0, 0) |
| 1 | the ceiling | square | (2, 0, 0) | (0, -1, 0) | (0, 0, 2) | (0, 2, 0) |
| 2 | the back wall | square | (2, 0, 0) | (0, 0, 1) | (0, 2, 0) | (0, 1, -1) |
| 3 | the red wall | square | (0, 0, 2) | (1, 0, 0) | (0, 2, 0) | (-1, 1, 0) |
| 4 | the green wall | square | (0, 0, 2) | (-1, 0, 0) | (0, 2, 0) | (1, 1, 0) |
| 5 | the box | cube | (0.6, 0, 0) | (0, 1.2, 0) | (0, 0, 0.6) | (-0.4, 0.6, -0.35) |
| 6 | the lamp | square | (0.5, 0, 0) | (0, -1, 0) | (0, 0, 0.5) | (0, 1.98, 0) |

- The width must be three times the height (three square panels), else Setup ends with `InvalidArgument`; so must
  `--candidates 0`.
- The **picture**: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source; written by `room.comp`,
  blitted onto the target pixel for pixel.
- **The reservoirs**: one device-local storage buffer of three parts, each one 48-byte reservoir for every pixel of
  the view (the height by the height): part 0 holds this frame's reservoirs after pass 0; frame f's results go to part
  `1 + f % 2`, and frame f reads last frame's from part `1 + (f + 1) % 2`. **The surfaces**: one device-local storage
  buffer of one 48-byte `Surface` a pixel. Logged: `3 parts of 65536 reservoirs of 48 bytes; 65536 surfaces`.
- One set layout for the compute stage: binding 0 the picture (storage image, `GENERAL`), 1 the room (acceleration
  structure), 2 the reservoirs, 3 the surfaces (storage buffers). One set.
- The groups: `Pipelines::DispatchFor` of the view, in groups of 8 x 8, checked by `ValidateDispatch` (a problem ends
  Setup with `NotSupported`). Logged: `32 x 32 groups of 8 x 8, two passes a frame; 8 points on the lamp, 3 neighbours`.
- One compute pipeline from `Shaders/room.comp` with that layout and 20 bytes of push constants, `BounceRoom::Push`:
  the pass, the frame's index, the seed, the candidates and the neighbours, five `uint32_t`.
- **The frame**: a memory barrier from the compute shader's storage writes to its storage reads and writes (last
  frame's passes wrote what this one reads); the picture from `UNDEFINED` to `GENERAL`; for pass 0 and then pass 1:
  the push constants, the dispatch, and the same barrier (pass 1 reads what pass 0 wrote at other pixels); the
  picture to `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit; the target to
  its final layout; one `Submit`.

## The shader

`Source/Shaders/room.comp` starts with these lines:

```glsl
#version 460
#extension GL_EXT_ray_query : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;

struct StoredReservoir
{
    vec3  point;       // the sample point: where a bounce landed
    float weightSum;
    vec3  normal;      // its normal
    uint  count;       // M
    vec3  radiance;    // the light leaving it towards the pixel
    float W;
};
layout(set = 0, binding = 2, std430) buffer Reservoirs { StoredReservoir r[]; } reservoirs;   // three parts

struct Surface
{
    vec4 point;    // w: 1 for a point of the room, 0 for the sky and the lamp
    vec4 normal;   // w: what it is, its custom index
    vec4 direct;   // the lamp's light there; for the sky and the lamp, the colour to show
};
layout(set = 0, binding = 3, std430) buffer Surfaces { Surface s[]; } surfaces;

layout(push_constant) uniform Push
{
    uint pass_;
    uint frame;
    uint seed;
    uint candidates;
    uint neighbours;
} push;
```

- One invocation for each pixel of the view, `size` the picture's height; one outside the view returns. Its index is
  `y x size + x`. Every random number comes from the stream `PixelRng(x, y, size, frame x 2 + pass + 65536 x seed)`
  ([Lesson 139](../../lessons/139-random-numbers-per-pixel.html)'s PCG), in the order written here.
- **The camera's ray** from the eye `(0, 1, 3.4)` through the pixel's centre: `ndc = (pixel + 0.5) / size x 2 - 1`, the
  direction `normalize(ndc.x x 0.42, -ndc.y x 0.42, -1)`, tMax 100, opaque, cull mask `0xFF`. What a ray meets is its
  custom index, and its normal and albedo come from it: floor (0, 1, 0), ceiling (0, -1, 0), back wall (0, 0, 1), red
  wall (1, 0, 0), green wall (-1, 0, 0), lamp (0, -1, 0); the box's normal is face `primitive / 2` of
  `Common::MakeCube`'s six, in its order `+x, -x, +y, -y, +z, -z`. Albedos: 0.72 grey for floor, ceiling, back wall and
  box; red wall `(0.70, 0.12, 0.10)`; green wall `(0.12, 0.55, 0.15)`. Every ray from a point starts at
  `OffsetRayOrigin(p, n)`, [Lesson 129](../../lessons/129-traced-shadow-integration.html)'s.
- **The lamp**: the square from -0.25 to 0.25 in x and z at y = 1.98, area 0.25, sending `Le = (16, 14.5, 12)` down; a
  point on it is `((2a - 1) x 0.25, 1.98, (2b - 1) x 0.25)` from two numbers a, b. A shadow or visibility ray stops at
  `(1 - 1e-4)` of the distance to its point.
- **Pass 0**, at the point the camera sees (the sky: black; the lamp: `Le`; for both, an empty reservoir and a
  `Surface` of zeros with `direct` the colour shown, in the left and middle panels):
  - **The lamp's light**, Lesson 146's way: `candidates` times, a lamp point (a, b), its target
    `Luminance(Le) x cos x cos' / d^2` (cos at the point, cos' at the lamp, each 0 when not above 0), its weight the
    target x the lamp's area, offered with the next u: the sum and the count grow, and the point is kept when
    `u x sum < weight`. `W = sum / (count x target kept)`, 0 when nothing was kept. The light: one shadow ray to the
    point kept, `albedo / pi x Le x cos x cos' / d^2 x W`, or 0. `Luminance` is `0.2126 r + 0.7152 g + 0.0722 b`.
  - **The bounce**: a cosine-weighted direction about the normal (r, then phi: `phi = 2 pi u`), traced to tMax 10. The
    fresh reservoir has a count of 1 whether the bounce meets a wall or not; if it meets one that is not the lamp, the
    point there, its normal and the light leaving it are offered with the weight `Luminance(L) x pi` (the target over
    the pdf: `Luminance(L) x cos / (cos / pi)`), its target `Luminance(L) x cos` and u = 0; then finalised.
  - **The light leaving the bounce's point**, Lesson 141's way: one lamp point (a, b), with a shadow ray, weighed by
    the balance heuristic `pdfLamp / (pdfLamp + pdfCosine)`; and one cosine-weighted direction (r, phi) that, if it
    meets the lamp from below, is weighed by `pdfCosine / (pdfLamp + pdfCosine)`. `pdfLamp = d^2 / (cos' x area)`,
    `pdfCosine = cos / pi`; each sample's light is `albedo / pi x Le x cos / its pdf x its weight`.
  - **Temporal reuse**, from frame 1 on: an empty reservoir; the fresh one combined in (next u), then this pixel's
    reservoir from last frame's part (next u); finalised. To **combine** a stored reservoir: offer its point with the
    weight `target here x W x count x J` (J is 1 here) and its target here, then add its count. Stored at part 0, with
    the `Surface`. Left panel: the lamp's light. Middle panel: the lamp's light plus the fresh reservoir's
    `albedo / pi x L x cos x W`.
- **Pass 1**, at each pixel with a point of the room: an empty reservoir; its own part 0 reservoir combined in (next
  u); then `neighbours` times: a neighbour `q = pixel + (floor(u x 21) - 10, floor(u x 21) - 10)` from the next two
  numbers, then one more u; skipped when q is outside the view, is the pixel, is the sky or the lamp, faces another
  way (`dot` of the normals below 0.9) or lies off the pixel's plane by more than 0.05; else its part 0 reservoir
  combined in with its target here and, when its W is above 0, the **Jacobian**
  `J = (cos at s towards here / cos at s towards there) x (|there - s|^2 / |here - s|^2)` (s its point, the cosines
  taken with s's normal, absolute; 0 when the one towards there is 0). Then finalised; one visibility ray to its
  point; its count cut to at most 20; stored in this frame's part. Right panel: the lamp's light plus the reservoir's
  light, `albedo / pi x L x cos x W` if the point is seen.
- Every panel's colour is clamped to 0 to 1 and written raised to the power 1 / 2.2.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed N` | mixed into every pixel's random numbers | 150 |
| `--candidates N` | points on the lamp each pixel's direct-light reservoir is offered | 8 |
| `--neighbours N` | neighbours each pixel takes in, in the right panel | 3 |

The checks run 16 frames at 768 x 256 (the spec's `args` line) and read the last.

## The checks (`expected.spec`)

Stage 5, the picture:

- Reuse quiets the ceiling
- Reuse keeps the ceiling's brightness
- Without reuse the middle panel stays grainy
- Each of the bounce point's two samples weighed by the balance heuristic
- The bounce point's light is counted once
- The lamp's own light on the floor
- The box casts its shadow
- A stored reservoir counts at most 20 candidates

Some mistakes pass every check, and are wrong all the same: Lesson 150, Step 6 has the runs.

## Running it

```
RunApps.bat 150a
```
