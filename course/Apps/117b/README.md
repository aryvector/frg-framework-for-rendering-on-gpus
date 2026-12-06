# App 117b: a city and its drones

Lesson 117, when build cost dominates. A city of 256 towers that never moves, and six drones that fly through it on
circles, leaving a faint trail where they were a frame before. The towers are one top-level acceleration structure,
**built once** in `Setup` and traced every frame; the drones are a **second top level**, small, **rebuilt every frame**
from their new places. Rebuilding the city every frame would draw the same picture, at the cost of a build over 256
records for six that moved: splitting what never moves from what moves keeps each frame's builds as small as what
changed. The shader traces both levels and keeps the nearer hit. As in Lessons 115 and 116, every structure is built
by hand, with Vulkan's own calls (the framework's builder is Lesson 118's). It also uses two older lessons:
[114](../../lessons/114-acceleration-structure-basics.html) (instances: each tower and each drone a record made by
`MakeInstance` from a transform, column by column, and a custom index, its colour) and
[37](../../lessons/37-frame-pacing.html) (a ring: `FrameRing` picks the slot frame f builds its drones into, so the
other slot still holds the last frame's, which the shader draws as the trail).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Skyline>(argc, argv)`.
- `Source/Skyline.hpp` and `Source/Skyline.cpp`: the class `Apps::Skyline`, derived from `FRG::Framework::App`: its
  option, its Setup, its frames and its Cleanup.
- `Source/Shaders/skyline.comp`: the shader that traces.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, and stage 3 looks
for the shader by this path.

## The city and the drones (given)

The checks read the towers and the drones to the pixel, so their places are given. In `Skyline.hpp`, inside the class,
public:

```cpp
    /// One tower where it stands (given in the README).
    struct Tower final
    {
        glm::vec2 at;       ///< x and z of its middle
        float     height;
        uint32_t  colour;   ///< 0 to 3: its custom index
    };
```

In `Skyline.cpp`, in an unnamed namespace inside `namespace Apps` (it needs `Common/CpuRandom.hpp`, `<cmath>` and
`<vector>`, and `using namespace FRG;` above it):

```cpp
// The city: kBlocks x kBlocks towers, one every kStreet, centred on the origin.
constexpr uint32_t kBlocks     = 16u;
constexpr float    kStreet     = 0.5f;
constexpr float    kTowerWidth = 0.3f;

// Where each tower stands, how tall it is and its colour: two draws each, in this order, from one generator with its
// default seed.
std::vector<Skyline::Tower> PlanCity()
{
    Common::CpuRandom           random;
    std::vector<Skyline::Tower> towers;
    for (uint32_t row = 0u; row < kBlocks; ++row)
        for (uint32_t column = 0u; column < kBlocks; ++column)
        {
            Skyline::Tower tower{};
            tower.at.x       = (static_cast<float>(column) - 0.5f * static_cast<float>(kBlocks - 1u)) * kStreet;
            tower.at.y       = (static_cast<float>(row) - 0.5f * static_cast<float>(kBlocks - 1u)) * kStreet;
            const float u    = random.Uniform();
            tower.height     = 0.25f + 1.5f * u * u;
            tower.colour     = random.Below(4u);
            towers.push_back(tower);
        }
    return towers;
}

// Drone d's centre in a frame: on a circle about the city's middle, at its own height, half of them each way round.
constexpr float kDroneRadius = 0.16f;
glm::vec3 DroneAt(uint32_t d, uint64_t frame)
{
    const float radius = 1.2f + 0.45f * static_cast<float>(d);
    const float height = 0.9f + 0.2f * static_cast<float>(d % 6u);
    const float speed  = (d % 2u == 0u ? 1.f : -1.f) * (0.20f - 0.012f * static_cast<float>(d));   // radians a frame
    const float angle  = 1.05f * static_cast<float>(d) + speed * static_cast<float>(frame);
    return {radius * std::cos(angle), height, radius * std::sin(angle)};
}
```

## The device and the structures

- The option `--drones N` (default 6). Anything outside 1 to 12 ends `Setup` before any device is made,
  `InvalidArgument`, with the option and the value in the sentence.
- The device: compute; the extensions `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations` and
  `VK_KHR_ray_query`; the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`.
- One function makes a structure: the sizes; a device-local buffer for the structure and the structure on it; a
  scratch buffer for its builds, made once and kept with it, its address rounded up with `AlignUp` to
  `minAccelerationStructureScratchOffsetAlignment`; the structure's address. Another records a build of it, mode
  `BUILD`, with its scratch; a third builds it at once in `Setup`, the build and a barrier from the build stage's
  acceleration-structure writes to the build stage's and the compute shader's acceleration-structure reads, in one
  `ImmediateSubmit`.
- Two shapes, each a bottom level with `PREFER_FAST_TRACE`, built once: `Common::MakeCube(1)` and
  `Common::MakeSphere(1, 16, 8)`, their points read out of `Common::Vertex3D` by its stride, 32 bytes, from
  `HostBuffer`s with the usages build input, read only, and shader device address; `ValidateTriangles`,
  `DescribeTriangles`.
- The city: one record a tower of `PlanCity()`, in its order, through `MakeInstance`: the cube, its transform
  `translate(at.x, height / 2, at.y) * scale(0.3, height, 0.3)` (glm, read from the right: scaled, then stood in its
  place), copied into the description column by column; custom index the tower's colour. The records in a
  host-visible buffer with the same two usages, made with `BufferBuilder` 15 bytes larger than they are, written at its
  first address that is a multiple of 16 (`RayTracing::AlignUp` of its address): a build reads them there, and a
  buffer's own address need not be one. Its top level, 256 records, `PREFER_FAST_TRACE`, built once. Logged:
  `the city: 256 towers, one top level, built once`.
- The ring: a `Presentation::FrameRing` of 2, and two slots. Each slot: a buffer for `--drones` records (the same
  usages, 15 bytes larger, the records always written at its first address that is a multiple of 16), a top level
  made for that many, with `PREFER_FAST_BUILD`, and a descriptor set (below). In `Setup` each slot's records are
  written for frame 0 and its top level built once: frame 0 traces the other slot as the last frame's, and a top
  level must be built before it is traced. Logged:
  `the drones: 6, one top level in each of 2 slots, rebuilt every frame`.
- A drone's record: the sphere, its transform `translate(DroneAt(d, frame)) * scale(0.16)`, column by column; custom
  index d.
- `Cleanup` destroys the five structures with `vkDestroyAccelerationStructureKHR`, asking for the device only where a
  structure exists.

## Every frame

1. The frame's slot, `SlotFor` of the frame's index. Its drones' records made for the frame's index and written into
   that slot's buffer, at the same offset: the GPU reads neither slot now, since the framework waited for the last
   frame's fence.
2. In the frame's command buffer: that slot's top level built, mode `BUILD`, over its records; a memory barrier from the
   build stage's acceleration-structure writes to the compute shader's acceleration-structure reads.
3. The trace with that slot's set, the picture blitted onto the target, the target left in its final layout; one
   `Submit`. The other slot is not touched: it holds the last frame's drones.

## The picture

- The picture: an image of the app's own, the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source,
  written by the shader, then blitted onto the target pixel for pixel.
- The set layout: binding 0 the picture, a storage image; bindings 1, 2 and 3, acceleration structures: the city,
  this frame's drones, the last frame's drones; all for the compute stage. One pool of 2 sets. Slot s's set binds the
  city, slot s's drones at binding 2 and the other slot's at binding 3.
- The trace, in each frame's command buffer: the picture from `UNDEFINED` to `GENERAL`; the pipeline and the slot's
  set bound; the dispatch (`DispatchFor` of the target's size for groups of 8 x 8, checked by `ValidateDispatch`); the
  picture to `TRANSFER_SRC_OPTIMAL`. No push constants.

## The shader

`Source/Shaders/skyline.comp` starts with these lines, the contract with the app's set:

```glsl
#version 460
#extension GL_EXT_ray_query : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT city;
layout(set = 0, binding = 2) uniform accelerationStructureEXT drones;
layout(set = 0, binding = 3) uniform accelerationStructureEXT trail;
```

One invocation for each pixel (x, y); one outside the picture's size returns.

- The camera: a pinhole at (0, 7, 7.5) looking at (0, 0, 0.3), y up, the tangent of half the angle of view 0.42 top to
  bottom; `forward`, `right = normalize(cross(forward, (0, 1, 0)))`, `up = cross(right, forward)`; through the
  pixel's centre, `screen = (pixel + 0.5) / size x 2 - 1`, the direction
  `normalize(forward + screen.x x aspect x 0.42 x right - screen.y x 0.42 x up)`.
- The light: towards the sun (0.48, 0.80, 0.36); a surface is its colour times `0.30 + 0.70 max(dot(normal, sun), 0)`.
- 1, the city. A query of `city`, `gl_RayFlagsOpaqueEXT`, cull mask 0xFF, 0 to 100, walked. A committed triangle: a
  tower, nearest its distance; its face is the axis of the largest part of the struck point in the cube's own space
  (the origin and direction of the ray in the instance's own space, `rayQueryGetIntersectionObjectRayOriginEXT` and
  `...DirectionEXT`), with that part's sign: the towers are never turned, so that is the normal in the world; colour
  by custom index: (0.85, 0.82, 0.74), (0.52, 0.62, 0.76), (0.78, 0.56, 0.44), (0.42, 0.46, 0.54). No hit and the ray
  going down, meeting y = 0 nearer than 100: the ground, nearest its distance, (0.20, 0.22, 0.21) lit from straight up. Otherwise the sky,
  `mix((0.70, 0.78, 0.88), (0.20, 0.34, 0.62), clamp(2.5 direction.y + 0.3, 0, 1))`, nearest 100.
- 2, this frame's drones. A query of `drones`, the same flags and mask, 0 to **nearest**: only a drone nearer than
  what the city put there is found. A committed triangle: the drone, lit, its normal the struck point in the sphere's
  own space turned into the world (`mat3` of `rayQueryGetIntersectionObjectToWorldEXT`), its colour by custom index,
  modulo 6: (1.00, 0.22, 0.32), (0.20, 0.92, 0.40), (0.25, 0.55, 1.00), (1.00, 0.82, 0.10), (0.90, 0.30, 1.00),
  (0.10, 0.95, 0.95); nearest its distance.
- 3, the last frame's drones. A query of `trail`, 0 to nearest. A committed triangle: the colour so far mixed 0.45 of
  the way to that drone's lit colour, worked out the same way.
- Alpha 1.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--drones N` | how many drones fly through the city: from 1 to 12 (anything else ends Setup, `InvalidArgument`) | 6 |

Try `--drones 12`, and `--frames 40` with `--capture_frame` at a few values. The checks run with the default, 12
frames.

## The checks (`expected.spec`)

Stage 3, the shader: **The shader walks each ray through the top levels**; **The shader colours by the instance's
custom index**.

Stage 5, the picture of frame 11:

- A tower takes its colour from its custom index
- The street between the towers is open
- A drone is where frame 11 puts it
- The last frame's drone shows as a trail
- Two frames back, nothing is left
- A drone behind a tower is hidden by it

What no check can see, each measured to pass all five stages on the course's GPU: the city rebuilt every frame as
well, which draws the same picture at a higher cost; and the two slots made in `Setup` but not built there, which
frame 0 traces as its trail (the validation layer 1.4.357 said nothing, and frame 11's picture is the same). Build the
city once, and both slots in `Setup`. Lesson 117, Step 6 lists every mistake that was measured, and what `RunApps`
said.

## Running it

```
RunApps.bat 117b
```
