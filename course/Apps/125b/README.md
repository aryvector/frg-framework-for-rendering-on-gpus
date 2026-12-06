# App 125b: balls on a polished floor

Lesson 125, ray queries from a fragment shader. Five glossy balls stand on a floor of polished black and white tiles,
under a pale sky. Everything is **rasterised**, with a depth buffer; but the floor's fragment shader asks a **ray
query** what it mirrors: a ray from its point along the eye's ray mirrored about the floor's normal, through a top level
of the five balls. It brings back the ball it meets first, lit, or the sky. It also uses two older lessons:
[38](../../lessons/38-energy-conservation-and-fresnel.html) (how much the floor mirrors: Schlick's Fresnel term, little
seen from above and much seen at a slant, and taken from the floor's own colour) and
[33](../../lessons/33-tangent-space.html) (each tile's bevelled edges, a normal map in tangent space turned into the
world by a frame worked out from derivatives).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Atrium>(argc, argv)`.
- `Source/Atrium.hpp` and `Source/Atrium.cpp`: the class `Apps::Atrium`, derived from `FRG::Framework::App`: its
  Setup and its frames.
- `Source/Shaders/scene.vert`: both draws' vertex shader.
- `Source/Shaders/ball.frag`: the balls.
- `Source/Shaders/floor.frag`: the floor, with the reflection query.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, the app loads the
shaders by these paths, and stage 3 checks `Shaders/floor.frag`.

## The device

Graphics; the extensions `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations` and `VK_KHR_ray_query`;
the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`.

## The meshes and the structures

- The ball, `Common::MakeSphere(1, 48, 24)`, radius 1 about the origin: its vertices (`Common::Vertex3D`, 32 bytes)
  and indices in two `Resources::HostBuffer`s with the usages build input, read only; shader device address; and
  vertex buffer or index buffer.
- The floor, `Common::MakePlane(1)`: in two `HostBuffer`s with vertex buffer and index buffer usage only. It is drawn,
  and never built: a flat floor cannot mirror itself.
- One bottom level of the ball, `RayTracing::BuildBottomLevel` (Lesson 118), opaque.
- One top level of five instances, `RayTracing::BuildTopLevel`, one for each ball of the table, in its order: its
  transform a scale by the radius, then a move to (x, radius, z), 16 floats column by column as glm keeps it; its
  **custom index the ball's colour, 0xRRGGBB**: a custom index is any 24 bits the app chooses (Lesson 115), and a
  colour of three bytes is 24 bits. Logged: `5 balls: a top level of N bytes`.

| Ball | x | z | radius | colour |
|---|---|---|---|---|
| red | -1.5 | -0.8 | 0.6 | 0xD2402E |
| gold | 0.25 | 0.6 | 0.42 | 0xE8B23A |
| blue | 1.6 | -1.7 | 0.75 | 0x3A62D0 |
| green | -0.45 | -2.9 | 0.4 | 0x48B45A |
| white | 2.1 | 1.1 | 0.3 | 0xECE8E0 |

## The camera, the set and the pipelines

- The camera: `Common::Perspective` of 45 degrees (it takes radians: `glm::radians(45.f)`), the target's aspect, near
  0.1, far 60, times `Common::LookAt` from (0, 1.5, 5.2) towards (0, 0.35, -0.6). In a `HostBuffer` with uniform
  buffer usage: the view-projection, then the eye's position with w 1, 80 bytes.
- A depth image of the app's own: the target's size, `VK_FORMAT_D32_SFLOAT`, depth attachment usage.
- The set: binding 0, the top level, for the **fragment** stage; binding 1, the camera, a uniform buffer, for the vertex
  and fragment stages.
- Two pipelines (`GraphicsPipelineBuilder`), both with `scene.vert`: `floor.frag` and `ball.frag`. Each: one vertex
  binding of 32 bytes, position at location 0, normal at 1 (both `R32G32B32_SFLOAT`) and uv at 2 (`R32G32_SFLOAT`);
  no culling; the target's colour format; the depth format, depth test `LESS` and depth write; the set's layout; a
  push constant range of `sizeof(Draw)`, 80 bytes (the model matrix, then a colour), for the vertex and fragment
  stages.

## One frame

One command buffer: the target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL` and the depth image to
`DEPTH_ATTACHMENT_OPTIMAL`; rendering begun with the target cleared to 0xB8C8DC, the sky at the horizon, and depth to
1; the viewport and scissor of the whole target; the floor's pipeline and the set, the push constants (a scale by
(30, 1, 30), colour white), the floor drawn; the balls' pipeline and the set; for each ball, the push constants (its
model matrix, the same as its instance's, and its colour with alpha 1) and the ball drawn; rendering ended; the target
to its final layout; one `Submit`.

## The shaders

They share these declarations and these constants, which the checks depend on:

```glsl
// scene.vert
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUv;
layout(set = 0, binding = 1) uniform Camera { mat4 viewProjection; vec4 eye; } camera;
layout(push_constant) uniform Draw { mat4 model; vec4 colour; } draw;
layout(location = 0) out vec3 worldPosition;
layout(location = 1) out vec3 worldNormal;
layout(location = 2) out vec2 uv;

// ball.frag: the three inputs, the camera, the push block, and
layout(location = 0) out vec4 outColour;
const vec3  kSun     = normalize(vec3(0.5, 0.9, 0.6));   // towards the sun
const float kAmbient = 0.25;

// floor.frag: the three inputs, the camera, outColour, kSun and kAmbient, and
layout(set = 0, binding = 0) uniform accelerationStructureEXT scene;
const float kTiles   = 30.0;                             // tiles across the floor: one a unit
const vec3  kWhite   = vec3(0.80, 0.79, 0.76);
const vec3  kBlack   = vec3(0.05, 0.05, 0.06);
const vec3  kHorizon = vec3(0.722, 0.784, 0.863);        // the sky
const vec3  kZenith  = vec3(0.25, 0.42, 0.75);
const float kF0      = 0.04;                             // polished stone, square on
const float kStart   = 0.001;                            // the reflection ray's tmin
const float kBevel   = 0.08;                             // each edge's bevel, in parts of a tile
const float kSlope   = 0.6;                              // how steeply a bevel leans
```

- `scene.vert`: the world position, `model` times the vertex with w 1; the world normal, `mat3(model)` times the
  normal (the balls are scaled alike along every axis); uv as it came; `gl_Position`, the view-projection times the
  world position.
- **Lit**(albedo, n) = `albedo (kAmbient + (1 - kAmbient) max(dot(n, kSun), 0))`. **Shade**(albedo, n, toEye) = Lit
  plus a highlight, `0.35 pow(max(dot(n, normalize(kSun + toEye)), 0), 60)`. **Sky**(d) =
  `mix(kHorizon, kZenith, clamp(1.5 d.y, 0, 1))`.
- `ball.frag`: Shade of the push constants' colour, the normal made of length 1, and the direction to the eye.
- `floor.frag`:
  - **The frame** (Lesson 33): N, the normal made of length 1; from `dFdx` and `dFdy` of the world position and of
    uv, dP/du and dP/dv; T, the part of dP/du square to N, made of length 1; B = `cross(N, T)`, turned round where it
    does not point the way dP/dv does.
  - **The tile**: `tile = uv kTiles`; dark (kBlack) where `floor(tile.x) + floor(tile.y)` is even, else kWhite.
  - **The map's normal**, in tangent space, from `f = fract(tile)`: its x is -kSlope where `f.x < kBevel`, +kSlope
    where `f.x > 1 - kBevel`, else 0; its y the same from `f.y`; its z 1; made of length 1. Each bevel leans out
    towards the tile's edge. n = `normalize(mat3(T, B, N)` times it`)`.
  - **The reflection**: V, the direction from the point to the eye; one ray query from the world position along
    `reflect(-V, n)`, flags `gl_RayFlagsNoneEXT`, cull mask 0xFF, tmin `kStart`, tmax 100; `rayQueryProceedEXT` until it
    returns false. If the committed intersection is a triangle: the point hit, from the committed distance; the ball's
    centre, the fourth column of `rayQueryGetIntersectionObjectToWorldEXT(q, true)`; its colour, the committed
    instance's custom index, red the highest byte; what comes back is Shade of that colour, the normal from the centre
    to the point hit, and `-r` towards the eye. Otherwise, Sky of the direction.
  - **Fresnel** (Lesson 38): `F = kF0 + (1 - kF0) pow(1 - max(dot(n, V), 0), 5)`: for a mirror, the angle is between
    the normal and the eye. The colour: Lit of the tile's colour and n, times (1 - F), plus the reflection times F;
    alpha 1.

## Options

None of its own: the standard ones (`--width`, `--height`, `--frames` and the rest). The checks run at 640 x 400
(`--width 640 --height 400`, the spec's `args` line).

## The checks (`expected.spec`)

Stage 3, `Shaders/floor.frag`: **It asks a ray query what the floor mirrors** and **It reads the ball's colour from the
instance hit**.

Stage 5, the picture, at 640 x 400:

- The red ball, mirrored in a black tile
- The green ball, far behind, mirrored too
- A far black tile mirrors the sky
- A white tile gives up the light it mirrors
- A tile's far bevel mirrors the horizon
- A tile's near bevel faces the eye, dark
- A side bevel, along the tile, leaning sideways

Stage 4 catches the top level's binding for the vertex stage only.

Three choices no check can see here, measured: the reflection ray flagged `gl_RayFlagsTerminateOnFirstHitEXT`,
`rayQueryProceedEXT` called once (the balls are opaque, and the traversal ends in one call), and the hit's distance read
from the candidate after the loop. Do as above.

## Running it

```
RunApps.bat 125b
```
