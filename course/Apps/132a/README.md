# App 132a: two moons at dusk

Lesson 132, where the seams show. Two copies of one **low-poly moon**, 224 flat triangles shaded with smooth vertex
normals so that they look round, side by side under a low sun from the right, each with a small pebble hanging just
off its lit side. Everything is **rasterised**; every fragment that faces the sun asks a **ray query** whether
anything lies between it and the sun. The ray is traced against the flat triangles, while the shading pretends the
moon is round, and along the **terminator**, where the light grazes the moon, the two disagree.

- The **left moon** starts its shadow rays from Lesson 129's offset origin of the point on the triangle, alone: its
  terminator comes out in steps, one for each ring of facets. The seams show.
- The **right moon** starts them from **Hanika's shift**: the point moved off the flat triangle towards the round
  surface the vertex normals describe, then offset. Its terminator is smooth, and the pebble's shadow is still there,
  rim and all.
- Over the right moon its triangles' **edges** are drawn as lines, so you can see that it is made of the same flat
  triangles as the left one.

It also uses two older lessons: [25](../../lessons/25-rasterisation-rules-sample-locations-and-depth-bias.html) (the
edges lie in their triangles' own planes and win the depth test only by a **depth bias**, with a slope factor) and
[129](../../lessons/129-traced-shadow-integration.html) (every shadow ray starts from `OffsetRayOrigin`, moved off its
surface by float steps, with tmin 0).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Moons>(argc, argv)`.
- `Source/Moons.hpp` and `Source/Moons.cpp`: the class `Apps::Moons`, derived from `FRG::Framework::App`: its Setup
  and its frames.
- `Source/Shaders/scene.vert`: the vertex shader of every draw.
- `Source/Shaders/scene.frag`: the moons' fragment shader, with the shadow ray and the shift.
- `Source/Shaders/seam.frag`: the edges' fragment shader: one colour.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, the app loads the
shaders by these paths, and stage 3 checks `Shaders/scene.frag`.

## The device

Graphics; the extensions `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations` and `VK_KHR_ray_query`;
the features `accelerationStructure`, `rayQuery`, Vulkan 1.2's `bufferDeviceAddress`, and two of Vulkan 1.0's:
`geometryShader` (a fragment shader that reads `gl_PrimitiveID` needs it) and `fillModeNonSolid` (polygons drawn as
lines).

## The mesh and the structures

- One mesh, two spheres from Common in one list: the moon, `Common::MakeSphere(1, 16, 8)` (153 vertices, 224
  triangles, no triangles at the poles), then the pebble, `Common::MakeSphere(0.22, 32, 16)` (561 vertices, 960
  triangles), every vertex moved by `normalize(0.55, 0.25, 0.8) + 0.25 kSun`, 0.03 off the moon along the sun's
  direction (0.010 from the moon's triangles at the nearest). The pebble's indices count on from the moon's vertices:
  each is its own index plus 153. Check that there are 224 + 960 triangles, and fail Setup if not.
- `kSun`, the direction towards the sun: `normalize(1, 0.35, 0.3)`.
- The vertices (`Common::Vertex3D`, 32 bytes: position, normal, uv) in one `Resources::HostBuffer` and the indices in
  another, each with the usages build input read only, shader device address, **storage buffer** (the fragment shader
  reads both), and vertex buffer or index buffer.
- One bottom level of the whole mesh, with `RayTracing::BuildBottomLevel` (Lesson 118) of one `TriangleMeshDesc`, its
  vertex stride 32; every message of `ValidateTriangles` fails Setup.
- One top level of two instances of it, `RayTracing::BuildTopLevel`: the left moon moved to (-1.3, 0, 0), the right
  moon to (1.3, 0, 0), each transform 16 floats column by column. Logged:
  `1184 triangles a moon, two moons: a top level of N bytes`.

## The camera, the set and the pipelines

- The camera: **orthographic**, so that both moons are seen from the same direction: `Common::Orthographic` of x from
  -1.4 times the target's aspect to 1.4 times it, y from -1.4 to 1.4, near 1, far 20, times `Common::LookAt` from
  (0, 1.5, 9) towards the origin. The view-projection, 64 bytes, in a `HostBuffer` with uniform buffer usage.
- A depth image of the app's own: the target's size, `VK_FORMAT_D32_SFLOAT`, depth attachment usage.
- The set: binding 0, the top level, for the **fragment** stage; binding 1, the camera, a uniform buffer, for the
  vertex stage; binding 2, the vertices, and binding 3, the indices, storage buffers, for the fragment stage.
- Two pipelines (`GraphicsPipelineBuilder`), both with `scene.vert`, one vertex binding of 32 bytes, position at
  location 0 and normal at location 1, both `R32G32B32_SFLOAT`; back faces culled; the target's colour format; the
  depth format and the depth test `LESS`; the set's layout; a push constant range of `sizeof(Draw)`, 20 bytes, for the
  vertex and fragment stages.
  - `solid`: with `scene.frag`, depth write on.
  - `seam`: with `seam.frag`, depth write off, **polygon mode `Line`**, and **`SetDepthBias(-1, -1)`**: a constant
    factor of -1 and a slope factor of -1, towards the eye.

## One frame

One command buffer: the target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL` and the depth image to
`DEPTH_ATTACHMENT_OPTIMAL`; rendering begun with the target cleared to (0.07, 0.08, 0.13), alpha 1, and depth to 1;
the viewport and scissor of the whole target; the vertex and index buffers bound; `solid` and the set; for each moon,
left then right, its push constants (`Draw`: its place, w 0, and its start: 0 for the left, 1 for the right) and the
whole mesh drawn; then, with `--seams lines`, `seam` and the set, the right moon's push constants, and its first
224 x 3 indices drawn (the moon's own triangles, not the pebble's); rendering ended; the target to its final layout;
one `Submit`.

## The shaders

They share these declarations, the contract with the app and with one another, and these constants, which the checks
depend on:

```glsl
// scene.vert
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(set = 0, binding = 1) uniform Camera { mat4 viewProjection; } camera;
layout(push_constant) uniform Draw { vec4 place; uint start; } draw;
layout(location = 0) out vec3 worldPosition;
layout(location = 1) out vec3 worldNormal;

// scene.frag
layout(location = 0) in vec3 worldPosition;   // on the flat triangle
layout(location = 1) in vec3 worldNormal;     // the vertex normals blended: the smooth normal, not yet of length 1
layout(set = 0, binding = 0) uniform accelerationStructureEXT scene;
layout(set = 0, binding = 2, std430) readonly buffer Vertices { float vertexData[]; };   // Common::Vertex3D: 8 floats
layout(set = 0, binding = 3, std430) readonly buffer Indices { uint index[]; };
layout(push_constant) uniform Draw { vec4 place; uint start; } draw;
layout(location = 0) out vec4 outColour;
const uint  kOffsetAlone = 0u, kShifted = 1u;
const vec3  kSun     = normalize(vec3(1.0, 0.35, 0.3));   // towards the sun
const vec3  kAlbedo  = vec3(0.85, 0.8, 0.75);
const float kAmbient = 0.04;
```

- `scene.vert`: the world position, the vertex's position plus `place.xyz`; the normal as it is (a move turns no
  normal); `gl_Position`, the view-projection times the world position.
- `scene.frag`: `ns`, the smooth normal made of length 1; `lit = max(dot(ns, kSun), 0)`. Where lit is above 0, the
  shadow ray:
  - The triangle under the fragment: `t = gl_PrimitiveID`, its corners' vertex numbers `index[3t]`, `index[3t + 1]`,
    `index[3t + 2]`; corner v's position is floats `8v` to `8v + 2` of `vertexData`, plus `place.xyz`, and its normal
    floats `8v + 3` to `8v + 5`.
  - The flat normal `ng`: the cross product of B - A and C - A, turned to the side of `ns` if it points away from
    it, made of length 1.
  - The start: the point itself, `worldPosition`, for the left moon (`start` 0). For the right moon (`start` 1),
    Hanika's shift: the point's weights in the triangle, `wA` and `wB` the shares of the area its triangles with BC
    and with CA have (the dot product of each one's cross product with the face's, over the face's own), `wC` what
    they leave of 1; for each corner V with normal nV, `t = p - V`, less `min(dot(t, nV), 0) nV`; the start is
    `wA (A + tA) + wB (B + tB) + wC (C + tC)`.
  - One ray query from **`OffsetRayOrigin(start, ng)`** (Lesson 129's, in GLSL: each coordinate moved by
    `int(256 n)` steps of its float's bit pattern, away from zero when n points away from zero; a coordinate under
    1/32 in size by n / 65536 instead) along `kSun`, tmin **0**, tmax 100, flags `gl_RayFlagsOpaqueEXT` and
    `gl_RayFlagsTerminateOnFirstHitEXT`, cull mask 0xFF; `rayQueryProceedEXT` in a loop. Where the committed
    intersection is a triangle, lit is 0.
  - The colour: `kAlbedo (lit + kAmbient)`, alpha 1.
- `seam.frag`: the colour (0.62, 0.45, 0.22), alpha 1.

## Options

| Option | Choices | Default | What it does |
|---|---|---|---|
| `--seams` | `lines`, `none` | `lines` | draws the right moon's edges, or not |

And the standard ones (`--width`, `--height`, `--frames` and the rest). The checks run at 512 x 256, with the seams.

## The checks (`expected.spec`)

Stage 3, `Shaders/scene.frag`: **It lets the shadow ray's traversal run**.

Stage 5, the picture, at 512 x 256:

- The left moon shows its seams: false shadow just inside the terminator
- The right moon, at the same place, is dimly lit
- The pebble's real shadow on the right moon survives
- The contact shadow keeps its rim
- The right moon's lit side is lit
- Under the pebble, its shadow is whole
- The left moon's lit side is lit: no acne
- The right moon's seams are drawn whole

Stage 4 stops the run for two mistakes of the device and the buffers: the feature `geometryShader` not asked for,
and the mesh's buffers without the storage buffer usage. Without `fillModeNonSolid` the seam pipeline is not made and
Setup fails.

Choices no check can see here, measured: the depth bias with its slope factor alone, `SetDepthBias(0, -1)` (on a
`D32_SFLOAT` depth image the constant factor is one step of the float, too small to matter); the offset along the
smooth normal instead of the flat one; the flat normal not turned to the smooth normal's side (every triangle of
`MakeSphere` is wound so that it faces out already); and the seams writing depth. Do as above.

## Running it

```
RunApps.bat 132a
```
