# App 116b: a compacted asteroid belt

Lesson 116, build, update, compaction. A lumpy moon in a tilted belt of 150 tumbling rocks, and over the bottom left,
four pairs of bars. Three rock meshes, a coarse one, a middling one and a fine one, each in a bottom-level
acceleration structure built with the flag that allows **compaction**; a query asks the device how many bytes each
would need now; each is copied, in compact mode, into a structure of exactly that size, and the originals are
destroyed: their memory is what compaction gives back. The top level names the compacted copies. The bars show each
rock's size compacted as a share of its size as built, and the three together's. As in Lesson 115, every structure is
built by hand, with Vulkan's own calls, and every buffer for one is made by hand too (the framework's builder and its
memory for structures are Lesson 118's). A compute shader sends one ray for each pixel through the top level with a
ray query, and lights the rock it hits by the normal of the very triangle the ray struck, whose corners it reads from
the rock's own buffers by their addresses. It also uses two older lessons:
[81](../../lessons/81-occlusion-and-pipeline-statistics-queries.html) (queries: a pool, reset before it is written, the
results read as 64-bit values with their availability) and [75](../../lessons/75-buffer-device-address.html) (buffer
device addresses: a block reached by address, laid out as the CPU wrote it).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Asteroids>(argc, argv)`.
- `Source/Asteroids.hpp` and `Source/Asteroids.cpp`: the class `Apps::Asteroids`, derived from
  `FRG::Framework::App`: its options, its Setup, its frames and its Cleanup.
- `Source/Shaders/asteroids.comp`: the shader that traces and draws the bars.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, and stage 3 looks
for the shader by this path.

## The rocks (given)

In `Asteroids.cpp`, in an unnamed namespace inside `namespace Apps` (it needs `<cmath>`, and `Common/Shapes.hpp` for
`glm::vec3`):

```cpp
// Three spheres of radius 1 at three levels of detail (slices around, stacks from pole to pole), made lumpy.
constexpr uint32_t kSlices[3] = {10u, 20u, 40u};
constexpr uint32_t kStacks[3] = {5u, 10u, 20u};

// How far a rock's surface is from its centre in the direction p (a point of the unit sphere): lumps of two sizes.
float Lumps(const glm::vec3& p)
{
    return 1.f + 0.22f * std::sin(2.7f * p.x + 1.3f) * std::sin(3.1f * p.y + 0.4f) * std::sin(2.3f * p.z + 2.2f) +
           0.10f * std::sin(6.1f * p.x + 0.5f) * std::sin(5.3f * p.y) * std::sin(6.7f * p.z + 1.1f);
}
```

Rock k is `Common::MakeSphere(1, kSlices[k], kStacks[k])` with each vertex's position p replaced by
p x `Lumps(p)`, and its indices as they are: 80, 360 and 1,520 triangles.

## The device, the rocks and their compaction

- The options: `--count N` (default 150), the rocks in the belt, from 30 to 300 (anything else ends `Setup` before
  any device is made, `InvalidArgument`, with the option and the value in the sentence); `--tilt D` (default 14), the
  degrees the belt is tilted about x.
- The device: compute; the extensions `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations` and
  `VK_KHR_ray_query`; the features `accelerationStructure`, `rayQuery`, and Vulkan 1.2's `bufferDeviceAddress` and
  `scalarBlockLayout`.
- Each rock's points (`glm::vec3`, 12 bytes each) and indices in two `Resources::HostBuffer`s with the usages build
  input, read only, and shader device address; both addresses kept: the build reads them, and so does the shader.
- One function makes a structure of a given size: a device-local buffer of exactly that many bytes, usages
  acceleration structure storage and shader device address, the structure on it, and its address. A second builds one,
  as Lesson 115's apps do: the sizes, the first function for the structure, scratch, the build and a barrier in one
  `ImmediateSubmit`.
- Each rock built with `ALLOW_COMPACTION` and `PREFER_FAST_TRACE`, from a `TriangleMeshDesc` with a stride of 12
  bytes, `ValidateTriangles` and `DescribeTriangles`.
- The compacted sizes: a query pool of 3 queries of type `VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR`,
  made with `vkCreateQueryPool`; one `ImmediateSubmit` that resets the three queries with `vkCmdResetQueryPool`, then
  writes the three sizes into queries 0, 1, 2 with one `vkCmdWriteAccelerationStructuresPropertiesKHR`; the results
  read with `vkGetQueryPoolResults`, flags `VK_QUERY_RESULT_64_BIT` and `VK_QUERY_RESULT_WITH_AVAILABILITY_BIT`, two
  64-bit values a query (the size, then its availability), a stride of 16; the pool destroyed. A query not available,
  or a size of 0, ends `Setup`, `VulkanCallFailed`, "rock K's compacted size did not come back". Logged, for each:
  `rock K, T triangles: built B bytes, compacted C`.
- The shares the bars show: for each rock, its compacted size divided by its size as built; and the three compacted
  sizes added up, divided by the three built sizes added up.
- The compaction: for each rock, a structure of its compacted size (the first function); one `ImmediateSubmit` of the
  three copies, `vkCmdCopyAccelerationStructureKHR` with mode `VK_COPY_ACCELERATION_STRUCTURE_MODE_COMPACT_KHR`, and
  after them a memory barrier from the build stage's acceleration-structure writes to the acceleration-structure reads
  of the build stage and the compute shader stage; then each original destroyed and its buffer freed. Logged:
  `the rocks' structures: B bytes of buffers before compaction, C after`.
- `Cleanup` destroys every structure that still exists with `vkDestroyAccelerationStructureKHR`.

## The belt

Every transform is read from the right, as matrices apply, with glm, and copied into the description column by column.
`tilt` is `glm::rotate` by `glm::radians(tilt)` about x (`glm::rotate` takes radians).

- First the moon: rock 2's compacted structure, `tilt * scale(0.9)`, custom index 3.
- Then rock i of the belt, for i from 0 to N - 1, kind k = i % 3: rock k's compacted structure, custom index k. Five
  draws from one `Common::CpuRandom` with its default seed, in this order: angle `Range(0, 2π)`, radius
  `Range(1.6, 2.9)`, height `Range(-0.15, 0.15)`, size `Range(0.05, 0.14)`, turn `Range(0, 2π)`. Its centre
  at = (radius cos angle, height, radius sin angle); its transform
  `tilt * translate(at) * rotate(turn, normalize(at + (0, 1, 0))) * scale(size)`.
- Each record through `MakeInstance` (a refusal ends `Setup`, `InvalidArgument`); the records in a host-visible buffer
  with the usages build input, read only, and shader device address, made with `BufferBuilder` 15 bytes larger than
  they are and written at its first address that is a multiple of 16 (`RayTracing::AlignUp` of its address): a build
  reads them there, and a buffer's own address need not be one; the top level built from them with
  `PREFER_FAST_TRACE`.

## The picture

- The picture: an image of the app's own, the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source,
  written by the shader, then blitted onto the target pixel for pixel.
- The camera: the eye at (0, 1.7, 5.6), looking at the origin, y up.
  `Common::Perspective(glm::radians(50.f), width / height, 1, 12) * Common::LookAt(eye, origin)`; the shader gets its
  inverse.
- The set: binding 0, the picture, a storage image in `GENERAL`; binding 1, the top level; both for the compute stage.
- The push constants, 128 bytes, in this order: `mat4 clipToWorld` (that inverse); `vec4 kept` (the four shares: rocks
  0, 1, 2, all three); the three rocks' points' addresses; the three rocks' indices' addresses (a `VkDeviceAddress`
  each, 8 bytes).
- One frame, one command buffer: the picture from `UNDEFINED` to `GENERAL`; the pipeline, the set, the push constants,
  the dispatch (`DispatchFor` for groups of 8 x 8, checked by `ValidateDispatch`); the picture to
  `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit; the target to its final
  layout; one `Submit`.

## The shader

`Source/Shaders/asteroids.comp` starts with these lines, the contract with the app's set and push constants. The
two `buffer_reference` blocks are types of pointer, each reached by an address (Lesson 75): a rock's points as three
floats each, 12 bytes, `scalar`, as the CPU wrote them; its indices, one `uint` each.

```glsl
#version 460
#extension GL_EXT_ray_query : require
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_scalar_block_layout : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;

layout(buffer_reference, scalar, buffer_reference_align = 4) readonly buffer Points { vec3 p[]; };
layout(buffer_reference, std430, buffer_reference_align = 4) readonly buffer Indices { uint i[]; };

layout(push_constant) uniform Frame
{
    mat4 clipToWorld;
    vec4 kept;
    Points points[3];
    Indices indices[3];
} frame;
```

One invocation for each pixel (x, y); one outside the picture's size returns.

- The ray and the query as in App A (Lesson 115's), cull mask 0xFF, flags `gl_RayFlagsOpaqueEXT`.
- No hit: space, (0.01, 0.012, 0.03), but where `(x * 73856093) ^ (y * 19349663)`, as a `uint`, modulo 997 is below
  3: a star, (0.85, 0.85, 0.85).
- A committed triangle: its material m, the committed custom index; its rock, the smaller of m and 2 (the moon, 3, is
  rock 2's mesh); `first` = 3 x the committed primitive index; its corners a, b, c the rock's points at the indices
  `first`, `first + 1`, `first + 2`. The normal: `cross(b - a, c - a)` through the first three columns of the object-to-
  world matrix, normalised, and turned round if it faces away from the eye (its dot product with the ray's direction
  above 0). The colour: material m's, times `0.06 + 0.94 max(dot(normal, light), 0)`, light = normalize(-0.5, 0.6, 0.6).
  The materials: 0 (0.62, 0.56, 0.50), 1 (0.72, 0.42, 0.30), 2 (0.45, 0.52, 0.62), 3 (0.86, 0.80, 0.66).
- The bars, over all of that, with H the picture's height and base = H - 24: the panel is x from 8 to 171 and y from
  base - 124 to H - 13, coloured (0.05, 0.05, 0.08). In it, pair p (0 to 3) is 40 pixels wide from x = 20 + 40 p, and
  "up" is base - y. Its grey bar, (0.55, 0.57, 0.62), the size as built: x from 0 to 11 into the pair, up from 0 to 99.
  Its orange bar, (1.00, 0.58, 0.12), compacted: x from 14 to 25 into the pair, up from 0 while up < 100 x share, the
  share `kept[p]`, taken as 1.15 if it is larger.
- Alpha 1.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--count N` | rocks in the belt: from 30 to 300 (anything else ends Setup, `InvalidArgument`) | 150 |
| `--tilt D` | degrees the belt is tilted about x | 14 |

Try `--count 300 --tilt 30`. The checks run with the defaults.

## The checks (`expected.spec`)

Stage 3, the shader: **The shader asks which triangle the ray struck**.

Stage 5, the picture:

- The moon is lit face by face, by its own triangles
- A rock of the first kind, at the front of the belt
- A rock of the second kind, lit by its own corners
- The compacted size of all three was asked for, and came back
- Rock 1's share is its own compacted size over its own built size

On the course's GPU each structure's compacted size is exactly its size as built, so every orange bar is as tall as
its grey one: there was nothing to reclaim. On another GPU the orange bars may be shorter. The two checks of the bars
read only the foot of the fourth orange bar and a point above the second grey bar's top, so they hold wherever a
compacted size is between 3 and 108 hundredths of the size as built: the specification does not promise that, and it
was checked on the course's GPU only.

Stage 4 is where most mistakes of the compaction and the query show (Lesson 116, Step 6, measured each): a pool never
reset, the results read with the wrong stride, without 64 bits or without their availability, one size asked for
where three are read (each stops `Setup` with "rock K's compacted size did not come back" or a validation error), a
top level over structures never written or already destroyed (the app crashed).

What no check can see, each measured to pass all five stages on the course's GPU: the rocks built without
`ALLOW_COMPACTION` (the validation layer 1.4.357 does not report it, and this GPU answers the query anyway); the copies
in mode `CLONE`, or into structures of the built size, or the originals kept (here every compacted size is the built
size); the query of the serialization size (56 bytes more than built here, a bar one pixel taller); and no barrier after
the copies. Write all of them as the README says, and check them by reading.

## Running it

```
RunApps.bat 116b
```
