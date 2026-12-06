# App 115b: a chequered planet

Lesson 115, BLAS and TLAS. A chequered planet, its moon and a lamp, over a chequered floor. Two meshes, a sphere and a
square, each in a bottom-level acceleration structure of its own; four instances of them in one top-level structure.
Each instance carries the two numbers the top level adds: a custom index, which is its material, and a mask, which
says which rays may hit it. A compute shader sends a ray from the eye for each pixel, and a second ray towards the
lamp for the shadows; the lamp's own sphere is seen by the first kind and skipped by the second. As in App A, both
levels are built by hand. It also uses two older lessons:
[114](../../lessons/114-acceleration-structure-basics.html) (the custom index, a 24-bit field that `MakeInstance`
packs and checks; the material is read by it, never by the record's position) and
[56](../../lessons/56-the-dispatch-model.html) (the dispatch: a picture whose sides are not multiples of the group,
group counts rounded up, and invocations past the edge that do nothing).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Planet>(argc, argv)`.
- `Source/Planet.hpp` and `Source/Planet.cpp`: the class `Apps::Planet`, derived from `FRG::Framework::App`: its
  options, its Setup, its frames and its Cleanup.
- `Source/Shaders/planet.comp`: the shader that traces.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, and stage 3 looks
for the shader by this path.

## The two bottom levels

- The device: as App A's. Compute; the extensions `VK_KHR_acceleration_structure`,
  `VK_KHR_deferred_host_operations` and `VK_KHR_ray_query`; the features `accelerationStructure`, `rayQuery` and
  Vulkan 1.2's `bufferDeviceAddress`.
- The function that builds a structure: App A's, as it is.
- The sphere: `Common::MakeSphere(1, 64, 32)`, radius 1 around the origin, 3,968 triangles. The square:
  `Common::MakePlane(1, 1)`, side 1 in the xz plane, 2 triangles. For each: its vertices (`Common::Vertex3D`, 32 bytes,
  the position first) and its indices in two `Resources::HostBuffer`s with the usages build input, read only, and
  shader device address; a `TriangleMeshDesc` with a stride of 32 bytes; `ValidateTriangles`; `DescribeTriangles`; the
  build. Logged, for each: `a mesh of N triangles: a bottom level of M bytes`.

## The four instances

Stored in this order, which is not the order of their materials. Each transform is read from the right, as matrices
apply; with glm, `translate(...) * rotate(...) * scale(...)`:

| Stored | Instance | Mesh | Transform | Custom index | Mask |
|---|---|---|---|---|---|
| 0 | the planet | sphere | a turn about y by `--spin`; a turn about z by `--tilt`; a move to (0, 0.3, 0) | 1 | 0x03 |
| 1 | the lamp | sphere | a scale by 0.15; a move to the lamp's position | 3 | 0x01 |
| 2 | the floor | square | a scale by 16; a move to (0, -1, 0) | 0 | 0x03 |
| 3 | the moon | sphere | a scale by 0.36; a turn about x by -35°; a move to (-1.75, 0.55, 1.1) | 2 | 0x03 |

- The lamp's position: (2.6 cos a, 1.9, 2.6 sin a), with a the `--lamp_angle`.
- The masks: bit 0x01, the rays from the eye may hit it; bit 0x02, the rays towards the lamp may hit it, so it casts a
  shadow. The lamp is a sphere around the light itself: seen, and casting no shadow.
- Each through `MakeInstance`, with its mesh's bottom level's address: a refusal ends Setup, `InvalidArgument`.
- The records in a host-visible buffer, usages build input, read only, and shader device address, 15 bytes larger than
  they are (`Resources::BufferBuilder`), written at its first address that is a multiple of 16 (`RayTracing::AlignUp`
  of its address; `Write` at that less its address): a build reads them there, and a buffer's own address need not be
  one.
- The top level: one geometry of type instances, 4 primitives. Logged:
  `4 instances of 2 bottom levels: a top level of N bytes`.
- `Cleanup` destroys the three structures, asking for the device only where a structure exists.

## The picture

- The picture: an image of the app's own, the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source,
  written by the shader, then blitted onto the target pixel for pixel (with `--window` the target is a swapchain
  image without storage usage; the blit converts its format).
- The set: binding 0, the picture, a storage image in `GENERAL`; binding 1, the top level; both for the compute stage.
  The push constants: 16 bytes, the lamp's position in the first 12.
- The dispatch: `DispatchFor` of the target's size for groups of 8 x 8, checked by `ValidateDispatch`. Logged:
  `the picture: W x H, X x Y groups of 8 x 8`. The checks run at 500 x 300: 63 x 38 groups.
- One frame, one command buffer: the picture from `UNDEFINED` to `GENERAL`; the pipeline, the set, the push constants,
  the dispatch; the picture to `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the
  blit; the target to its final layout; one `Submit`.

## The shader

`Source/Shaders/planet.comp` starts with these lines, the contract with the app's set and push constants, and these
constants, which the checks depend on:

```glsl
#version 460
#extension GL_EXT_ray_query : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;

layout(push_constant) uniform Light
{
    vec3 position;   // the lamp's centre, in the world
} light;

// The camera: a pinhole at kEye looking at kLookAt.
const vec3  kEye     = vec3(0.0, 1.6, 5.4);
const vec3  kLookAt  = vec3(0.0, 0.2, 0.0);
const float kTanHalf = 0.40;   // the tangent of half the angle of view, top to bottom

// The materials, by custom index: the floor, the planet, the moon, the lamp. Two colours each, for the two kinds of
// square.
const vec3 kFirst[4]  = vec3[4](vec3(0.82, 0.82, 0.78), vec3(0.90, 0.36, 0.14), vec3(0.24, 0.52, 0.86), vec3(1.00, 0.95, 0.70));
const vec3 kSecond[4] = vec3[4](vec3(0.22, 0.24, 0.30), vec3(0.96, 0.86, 0.62), vec3(0.92, 0.93, 0.96), vec3(1.00, 0.95, 0.70));

const vec3  kHorizon = vec3(0.56, 0.68, 0.86);
const vec3  kZenith  = vec3(0.08, 0.16, 0.40);
```

One invocation for each pixel (x, y); one outside the picture's size returns.

- The ray from the eye: `forward = normalize(kLookAt - kEye)`, `right = normalize(cross(forward, (0, 1, 0)))`,
  `up = cross(right, forward)`; `screen = ((x + 0.5) / width * 2 - 1, (y + 0.5) / height * 2 - 1)`;
  `direction = normalize(forward + screen.x (width / height) kTanHalf right - screen.y kTanHalf up)`. From `kEye`,
  least distance 0.001, greatest 100, flags `gl_RayFlagsOpaqueEXT`, cull mask 0x01.
- No committed triangle: the sky, `mix(kHorizon, kZenith, clamp(2.5 direction.y + 0.25, 0, 1))`.
- A committed triangle at distance t. Its material is the committed custom index, no larger than 3.
  - The hit in the world: `kEye + t direction`. The hit in the instance's own space: the query's object-space ray
    origin plus t times its object-space ray direction.
  - The floor (material 0): the normal is (0, 1, 0); its square is `(floor(world.x), floor(world.z))`.
  - Any other: the normal is the own-space hit through the first three columns of the query's object-to-world matrix,
    normalised; with p the own-space hit normalised, its square is
    `(floor(atan(p.x, p.z) / 2π x 12 + 6), floor(acos(p.y) / π x 6))`.
  - The base colour: `kFirst[material]` where the square's two numbers add up to an even number, `kSecond[material]`
    otherwise.
  - The lamp (material 3): the base colour, as it is.
  - Any other: `toLamp = light.position - world`, its length the distance; `facing = max(dot(normal, toLamp /
    distance), 0)`. A second ray query, from `world + 0.002 normal` towards the lamp, least distance 0, greatest the
    distance, flags `gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT`, cull mask 0x02. In shadow if it
    commits any intersection. The pixel: `base x (0.18 + 0.82 facing)`, or `base x 0.18` in shadow.
- Alpha 1.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--tilt T` | degrees the planet's axis leans | 23 |
| `--spin S` | degrees the planet has turned about its axis | 20 |
| `--lamp_angle A` | degrees the lamp has gone around the planet | 35 |

Try `--lamp_angle 120 --width 500 --height 300`: the shadows swing round. Try `--tilt 0 --spin 0`: the planet's squares
stand straight. The checks run with the defaults, at 500 x 300 (`--width 500 --height 300`, the spec's `args` line).

## The checks (`expected.spec`)

Stage 3, the shader: **The material comes from the custom index**, and **Not from the instance id**.

Stage 5, the picture, at 500 x 300 with the default options:

- The lamp is seen, and shines
- The floor is lit: the lamp does not stand in its own light
- The planet's shadow lies on the floor
- The planet has material 1, and its squares lean with it
- The next square is the other colour
- The moon is the same sphere, with its own material
- The last columns are traced
- The last rows are traced

Stage 4 catches here the kinds of mistake it catches in App A (measured there, not again here), and one thing more,
measured here: the lamp's position never pushed. A custom index that needs more than 24 bits stops Setup:
`MakeInstance` refuses it.

Four things no check can see, each measured to pass all five stages on the course's GPU: the eye's rays with cull mask
0xFF (every instance here has bit 0x01); the custom index not limited to 3 (none here is larger); the shader without
its test of the picture's size (a write outside an image has no effect); and the second query without
`gl_RayFlagsTerminateOnFirstHitEXT` (the same picture; without the flag the walk may go on past the first hit it
finds, which was not measured). Write them as above, and check them by reading.

## Running it

```
RunApps.bat 115b
```
