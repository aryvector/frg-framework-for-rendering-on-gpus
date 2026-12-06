# App 115a: a chain of twelve links

Lesson 115, BLAS and TLAS. Twelve torus links closed into a ring. The link is one mesh in one bottom-level
acceleration structure; the chain is twelve instances of it in one top-level structure, each with a transform of its
own and its number as custom index. The framework has no builder for acceleration structures yet (Lesson 118 writes
it), so this app builds both structures by hand, with Vulkan's own calls. A compute shader sends one ray for each
pixel through the top level with a ray query, and shades the link it hits in the link's own space. It also uses two
older lessons: [114](../../lessons/114-acceleration-structure-basics.html) (`DescribeTriangles`, `ValidateTriangles`
and `AlignUp`; and an instance's transform, a 4 x 4 matrix column by column, through `MakeInstance`) and
[24](../../lessons/24-clipping-depth-clamp-and-the-viewport.html) (the view volume and the viewport transform, gone
through backwards: from a pixel to the points of the near and far planes under it).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Chain>(argc, argv)`.
- `Source/Chain.hpp` and `Source/Chain.cpp`: the class `Apps::Chain`, derived from `FRG::Framework::App`: its
  options, its Setup, its frames and its Cleanup.
- `Source/Shaders/chain.comp`: the shader that traces.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, and stage 3 looks
for the shader by this path.

## The link (given)

In its own space a link is a torus around the z axis: its tube's middle is a circle of radius 0.5 in the xy plane, and
the tube's radius is 0.1. 48 rings of 24 points: 1,152 vertices of three floats, and 2,304 triangles with 32-bit
indices. Copy this into `Chain.cpp`, in an unnamed namespace (it needs `Common/Maths.hpp`, `<cmath>` and `<vector>`, and
`using namespace FRG;` above it, or `FRG::Common::kPi` written in full):

```cpp
// The link, in its own space: a torus around the z axis.
constexpr float    kMajor  = 0.5f;    // from the link's centre to the middle of its tube
constexpr float    kMinor  = 0.1f;    // the tube's radius
constexpr uint32_t kAround = 48u;     // quads around the ring
constexpr uint32_t kTube   = 24u;     // quads around the tube

// ---- The link's mesh (given in the README). ----

// The torus's points: kAround rings of kTube points each. Point (i, j) is at angle u = i / kAround of a turn around z
// and v = j / kTube of a turn around the tube.
std::vector<glm::vec3> TorusVertices()
{
    std::vector<glm::vec3> points;
    points.reserve(kAround * kTube);
    for (uint32_t i = 0u; i < kAround; ++i)
        for (uint32_t j = 0u; j < kTube; ++j)
        {
            const float u = 2.f * Common::kPi * static_cast<float>(i) / static_cast<float>(kAround);
            const float v = 2.f * Common::kPi * static_cast<float>(j) / static_cast<float>(kTube);
            const float fromAxis = kMajor + kMinor * std::cos(v);
            points.push_back({fromAxis * std::cos(u), fromAxis * std::sin(u), kMinor * std::sin(v)});
        }
    return points;
}

// Two triangles for each quad between ring i and the next, point j and the next; the last of each joins the first.
std::vector<uint32_t> TorusIndices()
{
    std::vector<uint32_t> indices;
    indices.reserve(kAround * kTube * 6u);
    for (uint32_t i = 0u; i < kAround; ++i)
        for (uint32_t j = 0u; j < kTube; ++j)
        {
            const uint32_t i1 = (i + 1u) % kAround, j1 = (j + 1u) % kTube;
            const uint32_t a = i * kTube + j, b = i1 * kTube + j, c = i1 * kTube + j1, d = i * kTube + j1;
            for (uint32_t k : {a, b, c, a, c, d}) indices.push_back(k);
        }
    return indices;
}
```

## The device and the two structures

- The device: compute; the extensions `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations` and
  `VK_KHR_ray_query`; the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`.
- The link's vertices and its indices, each in a `Resources::HostBuffer` with the usages build input, read only, and
  shader device address.
- One function builds a structure, bottom or top level, from one geometry and its number of primitives. In order:
  the extension's functions from `Functions()`; the sizes, from `vkGetAccelerationStructureBuildSizesKHR` (a build on
  the device, mode build, the flag prefer fast trace); a device-local buffer of the structure's size, usages
  acceleration structure storage and shader device address, and the structure made on it with
  `vkCreateAccelerationStructureKHR`; a scratch buffer of the scratch size plus the device's
  `minAccelerationStructureScratchOffsetAlignment`, usages storage buffer and shader device address, its address
  rounded up with `AlignUp`; one `ImmediateSubmit` that records `vkCmdBuildAccelerationStructuresKHR` and, after it, a
  memory barrier from the build stage's acceleration-structure writes to the acceleration-structure reads of the build
  stage and the compute shader stage; and the structure's address, from `vkGetAccelerationStructureDeviceAddressKHR`.
- The bottom level: a `TriangleMeshDesc` of the two buffers' addresses, the counts and a stride of 12 bytes;
  `ValidateTriangles` (a sentence back ends Setup, `InvalidArgument`); `DescribeTriangles`; the build. Logged:
  `one link: 2304 triangles, a bottom level of N bytes`.
- The instances, one for each of the `--links` links (L of them). Link i is at the angle a = i / L of a turn; its
  centre is (r cos a, 0, r sin a), with r = 0.7 / (2 sin(180° / L)), which puts neighbouring centres 0.7 apart. Its
  transform, read from the right, as matrices apply: for an even i, a quarter turn about x; then a turn about y by
  90° - a; then the move to its centre. With glm: `translate(centre) * rotate(90° - a, y)`, times `rotate(90°, x)`
  for an even i. Its custom index is i; its mask stays 0xFF; its bottom level is the link's address. Each through
  `MakeInstance`: a refusal ends Setup, `InvalidArgument`.
- The records in a host-visible buffer with the same two usages as the mesh, made with `Resources::BufferBuilder` 15
  bytes larger than the records. A build reads them at an address that must be a multiple of 16, and nothing promises
  a buffer's address is one: write them with `Write` at the buffer's address rounded up to 16 (`RayTracing::AlignUp`),
  less the buffer's address. That rounded address is the records' address.
- The top level: one geometry of type instances, its data the records' address, and L primitives; the same function
  builds it. Logged: `12 links: a top level of N bytes`.
- `Cleanup` destroys both structures with `vkDestroyAccelerationStructureKHR`, asking for the device only where a
  structure exists: `Cleanup` also runs after a Setup that failed before there was a device.

## The picture

- The picture: an image of the app's own, the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source,
  written by the shader, then blitted onto the target pixel for pixel. Why not write the target: with `--window` it is
  a swapchain image, `B8G8R8A8_UNORM`, made without storage usage; the blit converts.
- The camera: the eye at (4.6 sin e, 2.6, 4.6 cos e), with e the `--eye_angle`, looking at the origin, y up.
  `Common::Perspective(glm::radians(45.f), width / height, 3.5, 7.5) * Common::LookAt(eye, origin)` is the matrix a
  rasteriser would use; the shader gets its inverse.
- The set: binding 0, the picture, a storage image in `GENERAL`; binding 1, the top level; both for the compute stage.
  The push constants: 68 bytes, `mat4 clipToWorld` (that inverse) and `uint links` (L).
- One frame, one command buffer: the picture from `UNDEFINED` to `GENERAL`; the pipeline, the set, the push constants,
  the dispatch (`DispatchFor` of the target's size for groups of 8 x 8, checked by `ValidateDispatch`); the picture to
  `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit; the target to its final
  layout; one `Submit`.

## The shader

`Source/Shaders/chain.comp` starts with these lines, which are the contract with the app's set and push constants, in
syntax the course has not used before:

```glsl
#version 460
#extension GL_EXT_ray_query : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;

layout(push_constant) uniform Camera
{
    mat4 clipToWorld;
    uint links;
} camera;
```

One invocation for each pixel (x, y); one outside the picture's size returns.

- The ray: `clip = ((x + 0.5) / width * 2 - 1, (y + 0.5) / height * 2 - 1)`; the near point is
  `clipToWorld * (clip, 0, 1)` and the far point `clipToWorld * (clip, 1, 1)`, each with its x, y and z divided by its
  w. The ray starts at the near point and goes towards the far point: least distance 0, greatest distance the distance
  between them (the reach).
- The query: `rayQueryInitializeEXT` with the flags `gl_RayFlagsOpaqueEXT` and the cull mask 0xFF;
  `rayQueryProceedEXT` until it returns false.
- No committed triangle: the sky, (0.035, 0.045, 0.085).
- A committed triangle at distance t:
  - the hit in the link's own space: the query's object-space ray origin plus t times its object-space ray direction;
  - the normal: the hit less the nearest point of the tube's middle circle, which is 0.5 x normalize(hit.x, hit.y, 0);
    then through the first three columns of the query's object-to-world matrix, and normalised;
  - the link's colour: `0.5 + 0.5 cos(2π (i / L + (0, 1/3, 2/3)))`, with i the committed custom index;
  - lit: the colour times `0.2 + 0.8 max(dot(normal, light), 0)`, with light = normalize(0.3, 0.9, 0.5);
  - the pixel: `mix(lit, sky, 0.85 t / reach)`.
- Alpha 1.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--links L` | how many links: even, from 6 to 20 (anything else ends Setup, `InvalidArgument`) | 12 |
| `--eye_angle E` | degrees the eye has gone around the chain | 0 |

Try `--eye_angle 40`. Try `--links 16`: the chain no longer fits between the camera's near and far planes, and the
near plane cuts the nearest links open, as a rasteriser's clipping would (Lesson 24). The checks run with the
defaults.

## The checks (`expected.spec`)

Stage 3, the shader: **The shader walks each ray through the top level**, and **A link's colour comes from its custom
index**.

Stage 5, the picture, at the default size and options:

- Link 3, nearest the eye, stands upright in its own colour
- Link 2 lies flat, and is lit as it lies
- An upright link is turned to follow the chain
- The far side of the chain is there, and fainter
- The near side of the chain is at the bottom, and bright
- Inside the chain, the sky

Stage 4 is where most of the structures' mistakes show: RunApps runs the app with the validation layer on, and stops
on any validation error. A device without the deferred-host-operations extension or any of the three features, a
buffer made without the usage its use needs, the top level never written into the set, the records 4 bytes past a
multiple of 16, a structure never destroyed: each was measured, and each stops there (Lesson 115, Step 6). So
does the crash of a shader that asks a ray that hit nothing for its custom index.

Five things no check can see, each measured to pass all five stages on the course's GPU: no barrier after a build
(it is still wrong: the next reader of a structure must be made to wait for the build's writes); the scratch address
not rounded up (this GPU's alignment is 8, and every address here was a multiple of 8 already); the records written at
the buffer's own address, not rounded up to 16 (every buffer's address here was a multiple of 16 already; on an AMD
RX 9070 XT one was not); `ComputeOperations()`
left out (this GPU has one queue family, which computes); and a ray through each pixel's corner, not its centre (half
a pixel moves no pixel a check reads). Write all five as above, and check them by reading.

## Running it

```
RunApps.bat 115a
```
