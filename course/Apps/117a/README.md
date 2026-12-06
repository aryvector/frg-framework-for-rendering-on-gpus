# App 117a: a growing sunflower

Lesson 117, when build cost dominates. A sunflower's head of seeds, facing you, that **grows** a ring of new seeds every
second frame and **swirls** every frame: its outer seeds turn faster than its inner ones. All the seeds are one mesh in
one bottom-level acceleration structure. On a frame that added seeds, the bottom level must be **rebuilt**: a refit
keeps the triangles it has and may not add one. On a frame that only swirled, with the same triangles, it is
**refitted**: an update over the new points. A GPU timer measures each frame's rebuild or refit, and a bar chart under
the flower shows the times, orange for a rebuild, blue for a refit, so you can watch what each costs as the head grows.
As in Lessons 115 and 116, both levels are built by hand, with Vulkan's own calls (the framework's builder is
Lesson 118's). A compute shader sends one ray for each pixel through the top level with a ray query. It also uses two
older lessons: [80](../../lessons/80-timestamp-queries.html) (timestamps: `GpuTimer`, its regions reset, begun and
ended in the frame's command buffer, read one frame later, and checked with `ValidateTimings`) and
[115](../../lessons/115-blas-and-tlas.html) (a bottom level and a top level built by hand, and traced with a ray query).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Sunflower>(argc, argv)`.
- `Source/Sunflower.hpp` and `Source/Sunflower.cpp`: the class `Apps::Sunflower`, derived from `FRG::Framework::App`:
  its option, its Setup, its frames and its Cleanup.
- `Source/Shaders/sunflower.comp`: the shader that traces, and draws the chart.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, and stage 3 looks
for the shader by this path.

## The head (given)

The checks read the seeds to the pixel, so their places are given. In `Sunflower.cpp`, in an unnamed namespace inside
`namespace Apps` (it needs `Common/Maths.hpp`, `<algorithm>`, `<cmath>` and `<vector>`, and `using namespace FRG;` above
it):

```cpp
// A seed: a low cone of kSides triangles around its centre, which stands kDome towards the eye.
constexpr uint32_t kSides         = 32u;
constexpr uint32_t kPointsPerSeed = kSides + 1u;   // the centre, then the rim
constexpr float    kDome          = 0.3f;          // the centre's height, as a share of the seed's radius
constexpr float    kSeedShare     = 0.85f;         // a seed's radius, as a share of the spacing

// The head grows by --growth seeds every second frame, kGrowths times, to its largest, which has radius 1.
constexpr uint32_t kGrowths     = 8u;
constexpr float    kGoldenAngle = 2.39996323f;   // pi (3 - sqrt 5) radians: seed k is turned k times this
constexpr float    kSwirl       = 0.08f;         // radians a frame, at radius 1: the outer seeds turn fastest

// How many seeds the head has in a frame: one growth more every second frame, until it is full.
uint32_t SeedsAt(uint64_t frame, uint32_t growth)
{
    return growth * static_cast<uint32_t>(std::min<uint64_t>(frame / 2u + 1u, kGrowths));
}

// Every seed's points in a frame: seed k at radius spacing x sqrt(k + 0.5), turned k golden angles and swirled by the
// frame; its centre, then its rim, counter-clockwise seen from the eye.
void PlaceSeeds(uint32_t seeds, uint64_t frame, float spacing, std::vector<glm::vec3>& points)
{
    points.resize(static_cast<size_t>(seeds) * kPointsPerSeed);
    const float radius = kSeedShare * spacing;
    for (uint32_t k = 0u; k < seeds; ++k)
    {
        const float     r     = spacing * std::sqrt(static_cast<float>(k) + 0.5f);
        const float     angle = static_cast<float>(k) * kGoldenAngle + kSwirl * static_cast<float>(frame) * r;
        const glm::vec2 centre{r * std::cos(angle), r * std::sin(angle)};
        points[k * kPointsPerSeed] = glm::vec3{centre, kDome * radius};
        for (uint32_t j = 0u; j < kSides; ++j)
        {
            const float around = 2.f * Common::kPi * static_cast<float>(j) / static_cast<float>(kSides);
            points[k * kPointsPerSeed + 1u + j] =
                glm::vec3{centre + radius * glm::vec2{std::cos(around), std::sin(around)}, 0.f};
        }
    }
}

// kSides triangles a seed, each the centre and two neighbours on the rim.
std::vector<uint32_t> SeedIndices(uint32_t seeds)
{
    std::vector<uint32_t> indices;
    indices.reserve(static_cast<size_t>(seeds) * kSides * 3u);
    for (uint32_t k = 0u; k < seeds; ++k)
        for (uint32_t j = 0u; j < kSides; ++j)
            for (uint32_t i : {0u, 1u + j, 1u + (j + 1u) % kSides})
                indices.push_back(k * kPointsPerSeed + i);
    return indices;
}
```

The spacing is 1 over the square root of the largest head's seeds, `--growth` x 8, so the full head has radius 1 at any
growth.

## The device and the structures

- The option `--growth N` (default 80), the seeds the head gains every second frame. Anything outside 16 to 160 ends
  `Setup` before any device is made, `InvalidArgument`, with the option and the value in the sentence.
- The device: compute; the extensions `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations` and
  `VK_KHR_ray_query`; the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`.
- The head's buffers, made once for the **largest** head (`--growth` x 8 seeds: 640 at the default): its points
  placed for frame 0 with `PlaceSeeds`, and `SeedIndices` of all of them, each in a `Resources::HostBuffer` with the
  usages build input, read only, and shader device address. Host-visible: the CPU writes the points again every frame.
  A smaller head uses the first seeds of both buffers.
- The geometry of the first N seeds: a `TriangleMeshDesc` over the two buffers' addresses, N x 33 points with a
  stride of 12 bytes, N x 96 indices; `ValidateTriangles`; `DescribeTriangles`.
- One function makes a structure, without building it, for the most primitives it will ever hold: the sizes (asked
  with that most: they hold for every build of as many or fewer); a device-local buffer for the structure and the
  structure on it; a scratch buffer for its builds, and, when its flags allow updates, one for its updates, each made
  once and kept, its address rounded up with `AlignUp` to `minAccelerationStructureScratchOffsetAlignment`; the
  structure's address. Logged, for each:
  `the bottom level, for up to N triangles: B bytes; scratch S bytes for a build, U for an update` (`the top level,
  for up to N instances: ...`).
- The bottom level: made for the largest head's triangles, with `ALLOW_UPDATE` and `PREFER_FAST_BUILD`.
- One record, through `MakeInstance`: the head, the identity transform, the bottom level's address; in a host-visible
  buffer with the same two usages, made with `BufferBuilder` 15 bytes larger than the record, which is written at its
  first address that is a multiple of 16 (`RayTracing::AlignUp` of its address): a build reads it there, and a
  buffer's own address need not be one. The top level: one geometry of type instances, made for 1 primitive, with
  `PREFER_FAST_BUILD`.
- Nothing is built in `Setup`: every frame builds.
- The timer: `QueryTimestampProperties` of the GPU and the graphics queue's family (logged:
  `the timer: P ns a tick, B valid bits`), then a `GpuTimer` of two regions: region 0 the whole frame, region 1 the
  bottom level's rebuild or refit.
- `Cleanup` destroys both structures with `vkDestroyAccelerationStructureKHR`, asking for the device only where a
  structure exists.

## Every frame

In this order:

1. If a frame came before, its times: `Read()` the timer (the framework waited for that frame's fence, so its work has
   run, and this frame has not yet reset the queries). Region 1 is a time only if both regions came back and
   `ValidateTimings` of region 1 inside region 0 says nothing; otherwise it is no time. Kept with the last frame's
   work, a rebuild or a refit, and its triangles: one bar of the chart, the last 16 kept. Logged:
   `a rebuild of N triangles: T ms` or `a refit of  N triangles: T ms` (two spaces, so the columns line up), or
   `...: no time: ` and why.
2. The chart written into its buffer (below).
3. The frame's seeds: `SeedsAt` of the frame's index; `PlaceSeeds` for the frame's index; the points copied into the
   vertex buffer's mapping.
4. The decision: if the seeds differ from those of the last build (none before the first), the head **grew**: its
   geometry is described again for this frame's seeds, and the bottom level is rebuilt; otherwise it is refitted.
5. In the frame's command buffer: the timer's `Reset`; `Begin` of region 0; `Begin` of region 1; the bottom level's
   build, mode `BUILD` with its build scratch, or refit, mode `UPDATE` with the structure as its own source and its
   update scratch, both with the flags it was made with; `End` of region 1.
6. A memory barrier from the build stage's acceleration-structure writes to the build stage's acceleration-structure
   reads; the top level built, mode `BUILD`, over its one record: its bottom level has changed under it; a barrier from
   the build stage's writes to the compute shader's acceleration-structure reads.
7. The trace (below), the picture blitted onto the target, the target left in its final layout; `End` of region 0;
   one `Submit`.

## The picture

- The picture: an image of the app's own, the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source,
  written by the shader, then blitted onto the target pixel for pixel. Why not write the target: with `--window` it is
  a swapchain image, made without storage usage.
- The chart: a host-visible storage buffer of 16 `vec4`s, one a bar, oldest first: x the kind (0 no bar, 1 a rebuild,
  2 a refit, 3 no time), y the bar's time as a share of the longest time on the chart (1 for no time).
- The set: binding 0 the picture, a storage image; binding 1 the top level; binding 2 the chart, a storage buffer; all
  for the compute stage. One pool, one set, written once.
- The push constants, 8 bytes: `uint seeds`, the frame's seeds, and `float radius`, the head's radius, spacing x
  (sqrt(seeds - 0.5) + 0.85).
- The trace, in each frame's command buffer: the picture from `UNDEFINED` to `GENERAL`; the pipeline and the set
  bound; the push constants; the dispatch (`DispatchFor` of the target's size for groups of 8 x 8, checked by
  `ValidateDispatch`); the picture to `TRANSFER_SRC_OPTIMAL`.

## The shader

`Source/Shaders/sunflower.comp` starts with these lines, the contract with the app's set and push constants:

```glsl
#version 460
#extension GL_EXT_ray_query : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(set = 0, binding = 2) readonly buffer Chart
{
    vec4 bars[16];
} chart;

layout(push_constant) uniform Head
{
    uint  seeds;
    float radius;
} head;
```

One invocation for each pixel (x, y); one outside the picture's size returns.

- The bottom 100 rows: the chart, on (0.07, 0.08, 0.10). Sixteen slots across from x = 16 to the width less 16; in
  the middle three fifths of slot k, bar k, if its kind is not 0: from the row 12 above the bottom, up as many rows as
  its share of 76 (at least 3), in (0.95, 0.45, 0.12) for a rebuild, (0.20, 0.70, 0.85) for a refit, (0.85, 0.10,
  0.10) for no time.
- Elsewhere the ray: a pinhole at (0, -0.42, 3.5) looking straight down -z, the tangent of half the angle of view 0.56
  top to bottom; through the pixel's centre, `screen = (pixel + 0.5) / size x 2 - 1`, the direction
  `normalize(screen.x x aspect x 0.56, -screen.y x 0.56, -1)`.
- The query: `rayQueryInitializeEXT` with `gl_RayFlagsOpaqueEXT`, the cull mask 0xFF, from the eye, 0 to 100;
  `rayQueryProceedEXT` until it returns false.
- A committed triangle: the seed is its primitive index over 32; its age, the seed over seeds - 1 (1 for a head of
  one seed); `mix((0.26, 0.13, 0.04), (0.98, 0.72, 0.16), age)` times `0.45 + 0.55 x` the weight of the triangle's
  first corner, 1 - u - v of `rayQueryGetIntersectionBarycentricsEXT`: the seed's centre, bright, and its rim, dark.
- No hit: where the ray meets the plane z = 0, at r from the middle. Within the head's radius, its backing,
  (0.13, 0.065, 0.02). Past it, a petal, where `reach = (r - radius) / 0.42` is below 1 and
  `abs(fract(atan(y, x) / 2 pi x 21) - 0.5)` is below `0.45 sin(pi clamp(0.15 + 0.85 reach, 0, 1))`:
  (1.00, 0.80, 0.08) times `1 - 0.35 reach`. Otherwise the sky,
  `mix((0.10, 0.32, 0.16), (0.26, 0.48, 0.78), clamp(0.5 - 0.6 screen.y, 0, 1))`.
- Alpha 1.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--growth N` | the seeds the head gains every second frame, 8 times: from 16 to 160 (anything else ends Setup, `InvalidArgument`) | 80 |

Try `--growth 160` (a head of 1,280 seeds, 40,960 triangles: watch the bars grow) and `--growth 16`, and
`--frames 24`, which runs on after the head is full: every frame from 15 on is a refit. The checks run with the
default, 16 frames.

## The checks (`expected.spec`)

Stage 3, the shader: **The shader walks each ray through the top level**.

Stage 5, the picture of frame 15:

- The newest seeds are in the head
- A seed is where frame 15's swirl has carried it
- Where a seed was in frame 14, the head's backing shows now
- Frame 0's bar is a rebuild, and its time was read
- Frame 1's bar is a refit
- Frame 13's bar is a refit
- Frame 14's bar is a rebuild

No check reads a time. The bars' heights are this machine's times, and change from run to run: the checks read only
each bar's colour, at its foot, which says what the frame did and whether its time was read. Stage 4 is where most
mistakes of the structures and the timer show: RunApps runs the app with the validation layer on, and stops on any
validation error, a crash or a failed `Setup` (Lesson 117, Step 6 lists what was measured).

What no check can see, each measured to pass all five stages on the course's GPU: a head that grew refitted with its
new count in place of a rebuild (the validation layer 1.4.357 does not report that rule, and this GPU drew it right);
no barrier between the bottom level's build and the top level's; and the region's timestamps swapped with every
available region taken as a time, without `ValidateTimings`, which gives bars of equal height and times of 18 million
million milliseconds in the log. Write all of them as above, and check them by reading.

## Running it

```
RunApps.bat 117a
```
