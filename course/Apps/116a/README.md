# App 116a: swaying grass

Lesson 116, build, update, compaction. A meadow of 1,024 blades of grass bending in a gust that runs across it, and a
leaf the wind carries over it. All the blades are one mesh in one bottom-level acceleration structure, built once,
with the flag that allows updates; every frame the CPU bends the blades for that frame's time and the bottom level is
**refitted** to the new points: an update of the bottom level, which keeps its tree and moves its boxes. The leaf is a
second bottom level, built once and never changed. The top level holds one instance of each, and is **updated** every
frame after the refit: the leaf has moved, and the meadow's bounds have changed. As in Lesson 115, both levels are
built by hand, with Vulkan's own calls (the framework's builder is Lesson 118's). A compute shader sends one ray for
each pixel through the top level with a ray query. It also uses two older lessons:
[37](../../lessons/37-frame-pacing.html) (the frame loop: each frame's work from its own index, written while the GPU
is not reading it) and [32](../../lessons/32-push-descriptors-dynamic-offsets-and-descriptor-copies.html) (push
descriptors: the trace's two descriptors recorded into each frame's command buffer, with no pool and no set).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Meadow>(argc, argv)`.
- `Source/Meadow.hpp` and `Source/Meadow.cpp`: the class `Apps::Meadow`, derived from `FRG::Framework::App`: its
  option, its Setup, its frames and its Cleanup.
- `Source/Shaders/meadow.comp`: the shader that traces.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, and stage 3 looks
for the shader by this path.

## The meadow (given)

The checks read the blades to the pixel, so their places and shapes are given. In `Meadow.hpp`, inside the class,
public:

```cpp
    /// One blade where it grows: its root, its height and which way its flat side faces (given in the README).
    struct Blade final
    {
        glm::vec2 root;     ///< x and z on the ground
        float     height;
        float     facing;   ///< radians about y
    };
```

In `Meadow.cpp`, in an unnamed namespace inside `namespace Apps` (it needs `Common/CpuRandom.hpp`,
`Common/Maths.hpp`, `<cmath>` and `<vector>`, and `using namespace FRG;` above it):

```cpp
// The field: kRows x kRows blades, one every kSpacing, centred on the origin.
constexpr uint32_t kRows      = 32u;
constexpr float    kSpacing   = 0.1f;
constexpr float    kHalfWidth = 0.022f;   // half a blade's width at its root; it narrows to nothing at the tip

// A blade: kLevels pairs of points up its two edges and one point at the tip, nine points and seven triangles.
constexpr uint32_t kLevels         = 4u;
constexpr uint32_t kPointsPerBlade = 2u * kLevels + 1u;

// The wind: how far a blade bends at a time, in seconds.
constexpr float kPeriod = 2.f;    // seconds for one sway
constexpr float kWave   = 1.5f;   // radians of phase for each unit of x: the gust runs across the field

// Where each blade grows: four draws each, in this order, from one generator with its default seed.
std::vector<Meadow::Blade> PlantBlades()
{
    Common::CpuRandom          random;
    std::vector<Meadow::Blade> blades;
    for (uint32_t row = 0u; row < kRows; ++row)
        for (uint32_t column = 0u; column < kRows; ++column)
        {
            const float   x = (static_cast<float>(column) - 0.5f * static_cast<float>(kRows - 1u)) * kSpacing;
            const float   z = (static_cast<float>(row) - 0.5f * static_cast<float>(kRows - 1u)) * kSpacing;
            Meadow::Blade blade{};
            blade.root.x = x + random.Range(-0.4f, 0.4f) * kSpacing;
            blade.root.y = z + random.Range(-0.4f, 0.4f) * kSpacing;
            blade.height = random.Range(0.35f, 0.65f);
            blade.facing = random.Range(0.f, Common::kPi);
            blades.push_back(blade);
        }
    return blades;
}

// Every blade's nine points at a time: a blade's centre line leans downwind (+x) by bend x h^2 x its height at the
// share h of its height, so its root stays put and its tip goes furthest; bend rises and falls with the gust.
void ShapeBlades(const std::vector<Meadow::Blade>& blades, float wind, float seconds, std::vector<glm::vec3>& points)
{
    points.resize(blades.size() * kPointsPerBlade);
    for (size_t b = 0; b < blades.size(); ++b)
    {
        const Meadow::Blade& blade = blades[b];
        const float bend = wind * (0.55f + 0.45f * std::sin(2.f * Common::kPi * seconds / kPeriod - kWave * blade.root.x));
        const glm::vec3 across{std::cos(blade.facing), 0.f, std::sin(blade.facing)};
        for (uint32_t k = 0u; k <= kLevels; ++k)
        {
            const float     h = static_cast<float>(k) / static_cast<float>(kLevels);
            const glm::vec3 centre{blade.root.x + bend * h * h * blade.height, h * blade.height, blade.root.y};
            if (k == kLevels)
            {
                points[b * kPointsPerBlade + 2u * k] = centre;
                break;
            }
            const glm::vec3 side = across * (kHalfWidth * (1.f - h));
            points[b * kPointsPerBlade + 2u * k]      = centre - side;
            points[b * kPointsPerBlade + 2u * k + 1u] = centre + side;
        }
    }
}

// Seven triangles a blade: two between each level and the next, one up to the tip.
std::vector<uint32_t> BladeIndices(size_t blades)
{
    std::vector<uint32_t> indices;
    for (uint32_t b = 0u; b < blades; ++b)
    {
        const uint32_t first = b * kPointsPerBlade;
        for (uint32_t k = 0u; k + 1u < kLevels; ++k)
            for (uint32_t i : {2u * k, 2u * k + 1u, 2u * k + 2u, 2u * k + 1u, 2u * k + 3u, 2u * k + 2u})
                indices.push_back(first + i);
        for (uint32_t i : {2u * kLevels - 2u, 2u * kLevels - 1u, 2u * kLevels})
            indices.push_back(first + i);
    }
    return indices;
}
```

## The device and the structures

- The option `--wind W` (default 0.6), how far the gust bends a blade's tip as a share of its height. Anything outside
  0 to 1 ends `Setup` before any device is made, `InvalidArgument`, with the option and the value in the sentence.
- The device: compute; the extensions `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations`,
  `VK_KHR_ray_query` and `VK_KHR_push_descriptor`; the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's
  `bufferDeviceAddress`.
- The meadow: `PlantBlades()`; its points shaped for time 0 with `ShapeBlades` (the first frame's shape: the bottom
  level is built from it); `BladeIndices`. The points and the indices each in a `Resources::HostBuffer` with the
  usages build input, read only, and shader device address. Host-visible: the CPU writes the points again every
  frame. 9,216 points of 12 bytes, 7,168 triangles.
- The leaf: four points, (-0.25, 0, 0), (0, -0.13, 0), (0.25, 0, 0), (0, 0.13, 0), and the indices 0, 1, 2 and
  0, 2, 3, in two `HostBuffer`s with the same usages.
- One function builds a structure, as Lesson 115's apps do, from one geometry, its number of primitives and the flags
  to build with: the sizes; a device-local buffer for the structure and the structure on it; scratch for the build;
  and, when the flags allow updates, a second scratch buffer of the sizes' `updateScratchSize`, kept with the
  structure for every update of it, its address rounded up with `AlignUp` as the build's is; the build and a barrier
  in one `ImmediateSubmit`; the structure's address. Logged, for each structure:
  `a bottom level of N triangles: B bytes; scratch S bytes for a build, U for an update` (`a top level of N
  instances: ...` for the top level).
- The bottom levels: the meadow's with `ALLOW_UPDATE` and `PREFER_FAST_BUILD` (it is refitted every frame); the
  leaf's with `PREFER_FAST_TRACE` alone (it never changes). Each a `TriangleMeshDesc` with a stride of 12 bytes,
  `ValidateTriangles`, `DescribeTriangles`.
- Two records, through `MakeInstance`, kept in a `std::vector`: the meadow, the identity transform, custom index 0;
  the leaf where time 0 puts it (below), custom index 1. Both in a host-visible buffer with the same two usages, made
  with `BufferBuilder` 15 bytes larger than the records, which are written at its first address that is a multiple of
  16 (`RayTracing::AlignUp` of its address): a build reads them there, and a buffer's own address need not be one. Keep
  that offset into the buffer: every frame writes the records there again.
- The top level: one geometry of type instances, 2 primitives, built with `ALLOW_UPDATE` and `PREFER_FAST_BUILD`.
- Where the leaf is at a time t (seconds): at (-2.2 + 1.4 t, 1.05 + 0.12 sin 3t, 0.3 cos t), turned by 2t radians
  about y, and before that by 0.6 radians about x. With glm, read from the right as matrices apply:
  `translate(at) * rotate(2t, y) * rotate(0.6, x)`, copied into the description column by column.
- `Cleanup` destroys the three structures with `vkDestroyAccelerationStructureKHR`, asking for the device only where a
  structure exists.

## Every frame

Frame N is at t = N / 24 seconds (`frame.Index()`). In this order:

1. The blades shaped for t with `ShapeBlades`, and the points copied into the vertex buffer's mapping; the leaf's
   record made again for t, put in the vector's place 1, and the vector written into the instance buffer at the records'
   offset. Both now, before anything is recorded: the framework waited for the last frame's fence, so the GPU reads
   neither buffer.
2. The bottom level of the meadow refitted: an update, mode `VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR`, with the
   structure as both source and destination, the flags it was built with, the same geometry, and its update scratch.
3. A memory barrier from the build stage's acceleration-structure writes to the build stage's acceleration-structure
   reads.
4. The top level updated the same way, over the two records.
5. A memory barrier from the build stage's acceleration-structure writes to the compute shader's acceleration-structure
   reads.
6. The trace (below), then the picture blitted onto the target, and the target left in its final layout; one `Submit`.

## The picture

- The picture: an image of the app's own, the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source,
  written by the shader, then blitted onto the target pixel for pixel. Why not write the target: with `--window` it is
  a swapchain image, made without storage usage.
- The camera: the eye at (0, 1.5, 5.2), looking at (0, 0.2, 0), y up.
  `Common::Perspective(glm::radians(50.f), width / height, 1, 30) * Common::LookAt(eye, target)` is the matrix a
  rasteriser would use; the shader gets its inverse as its push constants, 64 bytes, `mat4 clipToWorld`.
- The set layout: binding 0, a storage image; binding 1, an acceleration structure; both for the compute stage; made
  with the flag `VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR`, and checked first with
  `ValidatePushDescriptorLayout` against `MaxPushDescriptors` (a sentence back ends `Setup`, `NotSupported`). No pool
  and no set are made.
- The trace, in each frame's command buffer: the picture from `UNDEFINED` to `GENERAL`; the pipeline bound; the two
  descriptors, the picture in `GENERAL` and the top level, pushed as set 0 with `PushDescriptors`; the push constants;
  the dispatch (`DispatchFor` of the target's size for groups of 8 x 8, checked by `ValidateDispatch`); the picture to
  `TRANSFER_SRC_OPTIMAL`.

## The shader

`Source/Shaders/meadow.comp` starts with these lines, the contract with the app's descriptors and push constants:

```glsl
#version 460
#extension GL_EXT_ray_query : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;

layout(push_constant) uniform Camera
{
    mat4 clipToWorld;
} camera;
```

One invocation for each pixel (x, y); one outside the picture's size returns.

- The ray, as in Lesson 115's App A: `clip = ((x + 0.5) / width * 2 - 1, (y + 0.5) / height * 2 - 1)`; the near point
  `clipToWorld * (clip, 0, 1)` and the far point `clipToWorld * (clip, 1, 1)`, each divided by its w; from the near
  point towards the far one, least distance 0, greatest the distance between them (the reach).
- The query: `rayQueryInitializeEXT` with `gl_RayFlagsOpaqueEXT` and the cull mask 0xFF; `rayQueryProceedEXT` until it
  returns false.
- A committed triangle of custom index 1, the leaf: (0.90, 0.38, 0.08) on its primitive 0, three quarters of that on
  its primitive 1.
- Any other committed triangle, a blade: the hit point (origin + t x direction); `mix(root, tip, clamp(hit.y / 0.65,
  0, 1))` with root (0.06, 0.22, 0.04) and tip (0.62, 0.80, 0.25), times `0.8 + 0.2 fract(blade x 0.618034)`, where
  blade is the primitive index divided by 7 (seven triangles a blade).
- No hit, the ray going down, and the ground y = 0 within the reach: the ground, (0.33, 0.27, 0.16) times
  `0.7 + 0.3 clamp(length(ground.xz) / 8, 0, 1)`, where ground is where the ray meets y = 0.
- Otherwise the sky: `mix((0.80, 0.88, 0.95), (0.35, 0.55, 0.85), clamp(3 direction.y, 0, 1))`.
- Alpha 1.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--wind W` | how far the gust bends a blade's tip, as a share of its height: from 0 to 1 (anything else ends Setup, `InvalidArgument`) | 0.6 |

Try `--wind 1` and `--wind 0`, and `--frames 48` (two seconds: a whole sway) with `--capture_frame` at a few values.
The checks run with the default, 31 frames.

## The checks (`expected.spec`)

Stage 3, the shader: **The shader walks each ray through the top level**.

Stage 5, the picture of frame 30, 1.25 seconds in:

- A blade leans where frame 30's gust has bent it
- Where a blade stood in the first frame, the ground shows now
- The leaf is where frame 30 has carried it
- The leaf has left where it started

Stage 4 is where most mistakes of the updates and the push descriptors show: RunApps runs the app with the validation
layer on, and stops on any validation error, a crash or a failed `Setup`. A level built without `ALLOW_UPDATE` (here it
then has no update scratch, and the app crashed), an update without its source, no barrier between the update and the
trace, a set layout without the push flag, descriptors pushed to the wrong set, pushed in the first frame only, or
without the top level, a device without `VK_KHR_push_descriptor`: each was measured, and each stops there (Lesson 116,
Step 6).

What no check can see, each measured to pass all five stages on the course's GPU: the top level updated before the
refit; the updates made with other flags than the builds (the validation layer 1.4.357 does not report that rule);
both levels built anew every frame in place of the updates; no barrier between the refit and the top level's update;
and the points written after the frame's submit, a race that this run did not lose. Write all of them as above, and
check them by reading.

## Running it

```
RunApps.bat 116a
```
