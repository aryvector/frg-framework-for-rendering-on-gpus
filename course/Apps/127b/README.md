# App 127b: divergence

Lesson 127, when inline beats a pipeline. A floor and three balls, matte, striped and mirror, traced by **one compute
shader with ray queries**, one invocation a ray: every decision a pipeline's binding table would make is a branch in
it. The same 65,536 rays are traced twice in one dispatch. On the left, **in order**: each lane traces the ray through
its own pixel, so the lanes of a subgroup look at neighbouring pixels and mostly meet the same thing. On the right,
**shuffled**: each lane traces the ray a shuffle gives it, and stores the colour at that ray's own pixel, so the
picture comes out whole and the same. Before any lane branches on what its ray met, each subgroup counts with
**ballots** how many different branches its lanes will take, and a heat map under each picture shows it, lane by lane:
the price of branching inline, which a pipeline's scheduler may hide and a compute shader cannot. It also uses two
older lessons: [63](../../lessons/63-ballot-shuffle-clustered.html) (a ballot for each branch, its bits counted, and one
elected lane adding the subgroup's count with an atomic) and `Common::CpuRandom` for the shuffle
([Lesson 139](../../lessons/139-random-numbers-per-pixel.html), later in the course, makes random numbers on the GPU;
here the CPU's repeatable ones are used, so that every machine shuffles the same way).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Divergence>(argc, argv)`.
- `Source/Divergence.hpp` and `Source/Divergence.cpp`: the class `Apps::Divergence`, derived from
  `FRG::Framework::App`: its option, its Setup, its frame and its Cleanup.
- `Source/Shaders/divergence.comp`: the rays, the votes, the branches.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, and stage 3 looks
for `Shaders/divergence.comp` by this path.

## The layout, the device and the subgroups

- The target is square; the pictures are its upper half, each half the width, and the heat maps its lower half. A
  `--width` that is not a multiple of 16, or a `--height` that is not the width, ends Setup before any device is made,
  `InvalidArgument`. The checks run at the default 512 x 512: two pictures of 256 x 256 over two heat maps.
- The device: compute; the extensions `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations` and
  `VK_KHR_ray_query`; the features `accelerationStructure`, `rayQuery` and Vulkan 1.2's `bufferDeviceAddress`.
- The subgroups: `VkPhysicalDeviceSubgroupProperties`, chained behind `VkPhysicalDeviceProperties2`. A GPU whose
  compute shaders have no subgroup operations, or whose operations do not include both basic and ballot, is refused:
  Setup ends with `NotSupported`. Logged: `subgroups: N lanes` (8 on the course's GPU).

## The scene

Two bottom levels, `Common::MakePlane(1, 1)` and `Common::MakeSphere(1, 48, 24)`, built as in App 127a; four instances
through `MakeInstance`, in this order, in one top level:

| Instance | Transform | Custom index | Its branch |
|---|---|---|---|
| the floor | the plane scaled by 12 | 0 | 1 |
| the matte ball | the sphere scaled by 0.45, moved to (-0.9, 0.45, 0.3) | 1 | 2 |
| the striped ball | scaled by 0.55, moved to (0.15, 0.55, -0.5) | 2 | 3 |
| the mirror ball | scaled by 0.4, moved to (1.0, 0.4, 0.5) | 3 | 4 |

Branch 0 is the sky. Logged: `the scene: a floor and 3 balls, a top level of N bytes`.

## The shuffle

- `--seed N` (default 127). The shuffle is the list of every ray of one picture, 0 to n² - 1 for pictures of side n
  (ray r is the one through pixel (r % n, r / n)), put in an order by `Common::CpuRandom(seed)` with Fisher and Yates'
  method: for `i` from n² - 1 down to 1, swap places `i` and `Below(i + 1)`. Every ray once, each order equally likely.
- In a `Resources::HostBuffer`, usage storage buffer. Logged:
  `the shuffle: 65536 rays, seed 127; the first lane traces ray R`.

## The shader

`divergence.comp` starts with these lines, the contract with the app:

```glsl
#version 460
#extension GL_EXT_ray_query : require
#extension GL_KHR_shader_subgroup_ballot : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0) uniform accelerationStructureEXT scene;
layout(set = 0, binding = 1, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 2, std430) readonly buffer Shuffle { uint rays[]; } shuffle;
layout(set = 0, binding = 3, std430) buffer Counts
{
    uint branches[2];    // per half: the different branches each subgroup took, added up
    uint subgroups[2];   // per half: the subgroups
} counts;
```

One invocation, a **lane**, at each (x, y) with x from 0 to 2n - 1 and y from 0 to n - 1; n is half the picture's
width. A lane with x below n is in the left half (side 0); the others in the right (side 1).

1. **Its ray.** Its own place in its half, `own = (x - side n, y)`; on the left the ray `own.y n + own.x`, on the right
   `shuffle.rays[own.y n + own.x]`; the ray's pixel, `home = (ray % n, ray / n)`.
2. **The query.** The eye (0, 1.0, 3.6) looking at (0, 0.45, 0), the camera of App 127a with 0.55 for 0.6, through
   `home`; tmin 0.001, tmax 100, opaque, cull mask 0xFF; walked until `rayQueryProceedEXT` returns false. The branch:
   0 when nothing is committed, otherwise the committed custom index plus 1.
3. **The vote**, where every lane of the subgroup is, before anything branches: for each branch b from 0 to 4,
   `subgroupBallot(branch == b)`; the subgroup takes branch b when `subgroupBallotBitCount` of it is above 0. `taken`,
   from 1 to 5, is how many it takes. The lane stores `kHeat[taken - 1]` at (x, y + n): (0.10, 0.12, 0.30),
   (0.35, 0.20, 0.55), (0.80, 0.25, 0.30), (0.95, 0.60, 0.15), (1.00, 0.95, 0.60), each brighter than the one before.
   One lane, `subgroupElect()`, adds
   `taken` to `counts.branches[side]` and 1 to `counts.subgroups[side]` with `atomicAdd`.
4. **The branches**, a `switch` on the branch, with `L = normalize(-0.5, 0.8, 0.4)` and `lambert = 0.2 + 0.8 x
   max(dot(normal, L), 0)`; the point is the eye plus the direction times the committed distance, a ball's normal from
   its centre (the object-to-world matrix's last column) to the point:
   - 0, the sky: `mix((0.93, 0.86, 0.74), (0.32, 0.50, 0.82), clamp(dir.y x 2 + 0.3, 0, 1))`;
   - 1, the floor: its square, `(floor(2x) + floor(2z)) & 1`, (0.80, 0.78, 0.72) for 0 and (0.50, 0.48, 0.46) for 1,
     times `lambert` of up;
   - 2, the matte ball: (0.85, 0.25, 0.20) times `lambert`;
   - 3, the striped ball: (0.25, 0.70, 0.35) where `fract(point.y x 8)` is below 0.5, else (0.92, 0.92, 0.88), times
     `lambert`;
   - 4, the mirror ball: a second query from the point along `reflect(dir, normal)`, tmin 0.001, tmax 100: nothing,
     0.9 times the sky of that direction; the floor (custom index 0), 0.8 times its square's colour at the second hit;
     a ball, (0.45, 0.42, 0.40).
5. The colour, alpha 1, stored at the ray's pixel in the lane's half: `home + (side n, 0)`.

## The frame

- The **picture**: an image of the app's own, the target's size, `R8G8B8A8_UNORM`, usages storage, transfer source and
  transfer destination. The **counts**: four `uint32_t` in a `Resources::HostBuffer`, usages storage buffer and
  transfer destination.
- The set, for the compute stage: binding 0 the top level, 1 the picture (a storage image in `GENERAL`), 2 the shuffle,
  3 the counts. A compute pipeline with its layout; the dispatch `DispatchFor` 2n x n in groups of 8 x 8, checked by
  `ValidateDispatch`. Logged: `the dispatch: G x H groups of 8 x 8, R rays`.
- In the frame's command buffer: the counts filled with 0; the picture to `TRANSFER_DST_OPTIMAL` and cleared to magenta,
  (1, 0, 1), the colour of a pixel no ray wrote; a barrier from the clear to the compute shader's reads and writes; the
  picture to `GENERAL`; the pipeline, the set, the dispatch; a barrier for the host to read the counts; the picture to
  `TRANSFER_SRC_OPTIMAL`, blitted onto the target pixel for pixel; the target left in its final layout; one `Submit`.
- `Cleanup`, after the last frame (the framework waited for it): the counts, after `Invalidate`, logged for each half:
  `in order: S subgroups took B branches, M each` and `shuffled: ...`. Cleanup also runs after a Setup that failed,
  perhaps before there are counts.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed N` | the seed of the shuffle | 127 |

Try `--seed 1`: the right picture is the same, the right heat map is another confetti, and the shuffled half's count
moves a little: 24001 branches for 24035, still 2.93 each; the in-order half never reads the shuffle and stays 8496, 1.04
each (measured, Lesson 127, Step 6). The checks run with the default; no check depends on it.

## The checks (`expected.spec`)

Stage 3, `divergence.comp`:

- Each ray query is walked through the scene
- The subgroup votes with a ballot
- The votes are counted

Stage 5, the picture:

- In order: the sky
- In order: the matte ball
- In order: the striped ball
- In order: the mirror ball shows the sky
- Shuffled: each colour goes to its own ray's pixel
- Shuffled: every pixel is written once
- In order, a subgroup in the sky takes one branch
- In order, nearly every subgroup takes one branch
- Shuffled, the subgroups take many branches

The heat maps are the course's GPU's: its subgroups have 8 lanes, a row of 8 pixels of a group of 8 x 8. A GPU with
subgroups of 32 or 64 lanes counts the branches of more lanes at once, and its heat maps would be brighter. The colours rise
in brightness from 1 branch to 5, and the checks' ranges are wide on the bright side, so that they are meant to hold
for subgroups of 8 to 64 lanes; only the course's GPU, of 8, was run. No check reads the seed: any seed is a fair
shuffle. Lesson 127, Step 6 lists every mistake measured and where it stops, including those no check can see.

## Running it

```
RunApps.bat 127b
```
