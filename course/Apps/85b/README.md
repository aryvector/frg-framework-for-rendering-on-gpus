# App 85b: a forest and its map

Lesson 85, compute frustum culling. A forest of 512 trees round a clearing, in autumn, with mountains far behind; and
in the corner a map of what the culling did: the same forest from straight above, the ground darker where the camera's
planes leave it out, every tree a dot, in its own colours if the culling kept it and grey if it did not. The trees
are culled by a compute shader and drawn by one `vkCmdDrawIndexedIndirectCount`, twice: once for the picture, once
for the map. It also uses two older lessons: [41](../../lessons/41-bindless-indexing.html) (every surface takes its
colours from one table of materials by a slot number; the slots come from `BindlessIndexAllocator`, and a slot given
back waits before it is handed out again) and [43](../../lessons/43-depth-precision.html) (reversed depth: 1 at the
near plane and 0 at the far one, in a float depth buffer, so that the mountains' snow, 0.03 in front of their rock
and more than 400 away, is told apart from it).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Forest>(argc, argv)`.
- `Source/Forest.hpp` and `Source/Forest.cpp`: the class `Apps::Forest`, derived from `FRG::Framework::App`: its
  option, its Setup, its frames and its Cleanup.
- `Source/Shaders/land.vert` and `Source/Shaders/land.frag`: every tree and the land, in the picture and on the map.
- `Source/Shaders/cull.comp`: the culling, one invocation a tree.

## The device, and what a frame draws into

- The device: a queue family that can draw and dispatch, and three features, all required: `multiDrawIndirect` and
  `drawIndirectFirstInstance` (Vulkan 1.0), `drawIndirectCount` (Vulkan 1.2).
- The **target**: the framework's, `512 x 512`; another size is refused (`InvalidArgument`). Every frame it starts in
  `UNDEFINED`, and the app leaves it in `frame.Target().FinalLayout()`. Cleared to the sky, `B7D4EC`, stored as it is.
- The **depth buffer**: `D32_SFLOAT`, 512 x 512. **Depth is reversed**: cleared to 0, the test
  `GREATER_OR_EQUAL`, written.

## The scene (given)

- The **pool**: two meshes in one vertex buffer of `Common::Vertex3D` and one index buffer of `uint32_t`: the tree,
  then the land. A vertex's `uv.x` says what it is, 0 bark, 1 crown, 2 ground, 3 rock, 4 snow; its `uv.y` runs from 0
  to 1 up the thing. Copy both as they are:

```cpp
// The tree's mesh: a trunk, a box from the ground to 0.3, and a crown, a cone of six faces from
// 0.22 to the top at 1. uv.x says which, 0 bark and 1 crown; uv.y runs from 0 to 1 up each.
Common::Mesh MakeTree()
{
    Common::Mesh tree = Common::MakeCube(1.f);
    for (Common::Vertex3D& v : tree.vertices)
        v = {{v.position.x * 0.07f, (v.position.y + 0.5f) * 0.3f, v.position.z * 0.07f},
             v.normal,
             {0.f, v.position.y + 0.5f}};
    const glm::vec3 top{0.f, 1.f, 0.f};
    for (int side = 0; side < 6; ++side)
    {
        const float a = static_cast<float>(side) * Common::kPi / 3.f, b = a + Common::kPi / 3.f;
        const glm::vec3 first{0.3f * std::cos(b), 0.22f, 0.3f * std::sin(b)};
        const glm::vec3 second{0.3f * std::cos(a), 0.22f, 0.3f * std::sin(a)};
        const glm::vec3 normal = glm::normalize(glm::cross(second - first, top - first));
        for (const glm::vec3& corner : {first, second, top})
        {
            tree.indices.push_back(static_cast<uint32_t>(tree.vertices.size()));
            tree.vertices.push_back({corner, normal, {1.f, corner.y > 0.5f ? 1.f : 0.f}});
        }
    }
    return tree;
}

// The land's mesh: the ground; twelve mountains far behind the forest, each one's snow, a
// triangle over its top 35 percent, 0.03 nearer the forest than its rock; then the rock. uv.x: 2 ground, 3 rock,
// 4 snow.
Common::Mesh MakeLandMesh()
{
    Common::Mesh land;
    // One triangle: its three corners, what it is, and how far up it each corner is, 0 to 1.
    const auto triangle = [&](std::array<glm::vec3, 3> corners, float what, std::array<float, 3> up) {
        const glm::vec3 normal = what == 2.f ? glm::vec3(0.f, 1.f, 0.f) : glm::vec3(0.f, 0.f, 1.f);
        for (size_t k = 0; k < 3u; ++k)
        {
            land.indices.push_back(static_cast<uint32_t>(land.vertices.size()));
            land.vertices.push_back({corners[k], normal, {what, up[k]}});
        }
    };
    // The ground, 1200 across: low at its near edge, high at its far one.
    triangle({{{-600.f, 0.f, 600.f}, {600.f, 0.f, 600.f}, {600.f, 0.f, -600.f}}}, 2.f, {0.f, 0.f, 1.f});
    triangle({{{-600.f, 0.f, 600.f}, {600.f, 0.f, -600.f}, {-600.f, 0.f, -600.f}}}, 2.f, {0.f, 1.f, 1.f});
    Common::CpuRandom random(7u);
    std::vector<glm::vec4> peaks;   // x, height, half its width, z
    for (int k = 0; k < 12; ++k)
    {
        const float x      = -330.f + 60.f * static_cast<float>(k) + random.Range(-20.f, 20.f);
        const float height = random.Range(60.f, 130.f);
        const float half   = random.Range(60.f, 110.f);
        peaks.push_back({x, height, half, -330.f - random.Range(0.f, 60.f)});
    }
    // The snow first, then the rock behind it: where the depth buffer cannot tell them apart, the rock, drawn last,
    // takes the pixel.
    for (const glm::vec4& p : peaks)
        triangle({{{p.x - 0.35f * p.z, 0.65f * p.y, p.w + 0.03f}, {p.x + 0.35f * p.z, 0.65f * p.y, p.w + 0.03f},
                   {p.x, p.y, p.w + 0.03f}}},
                 4.f, {0.f, 0.f, 1.f});
    for (const glm::vec4& p : peaks)
        triangle({{{p.x - p.z, 0.f, p.w}, {p.x + p.z, 0.f, p.w}, {p.x, p.y, p.w}}}, 3.f, {0.f, 0.f, 1.f});
    return land;
}
```

- The **objects**: a storage buffer of 513 entries of 32 bytes, `vec3 foot`, `float height`, `float spread`,
  `uint species` (0 pine, 1 birch, 2 maple) and two unused `uint`. Objects 0 to 511 are the trees; object 512 is the
  land, a "tree" of height and spread 1 at the origin, so that one vertex shader draws both. Copy this as it is; `Tree`
  is your structure of those members, `kTrees` is 512, `kHalf` 150 and `kEye` the camera's eye:

```cpp
// The forest: 512 trees from the seed, none in the clearing round the camera; last, the land.
std::vector<Forest::Tree> MakeForest(uint32_t seed)
{
    std::vector<Forest::Tree> trees;
    Common::CpuRandom random(seed);
    while (trees.size() < kTrees)
    {
        const float    x       = random.Range(-kHalf, kHalf);
        const float    z       = random.Range(-kHalf, kHalf);
        const float    height  = random.Range(7.f, 15.f);
        const float    spread  = random.Range(0.6f, 1.1f);
        const uint32_t species = random.Below(3u);
        if (x * x + (z - kEye.z) * (z - kEye.z) < 12.f * 12.f)
            continue;
        trees.push_back({{x, 0.f, z}, height, spread, species, {0u, 0u}});
    }
    trees.push_back({{0.f, 0.f, 0.f}, 1.f, 1.f, 0u, {0u, 0u}});
    return trees;
}
```

- A **vertex** of object i (the draw's `gl_InstanceIndex`): `foot + position * vec3(across, height, across)` with
  `across = height * spread`; its normal is the mesh's divided by that same vector.
- The **camera**: the eye at (0, 14, 70), looking at (0, 9, 10); `Common::Perspective` of 50 degrees (it
  takes radians), aspect 1, with the near plane 0.1 and the far plane 500 **given the other way round**, far first:
  depth is then 1 at the near plane and 0 at the far one. Times `Common::LookAt`.

## The table of materials, and the seasons

- A **material** is two colours, 32 bytes: `vec4 low`, `vec4 high`. A surface's colour is
  `mix(low, high, along)`, `along` the vertex's `uv.y`; in the picture it is then multiplied by
  `0.5 + 0.5 * max(dot(normal, sun), 0)`, with the sun at `normalize(vec3(0.4, 0.8, 0.45))`.
- The **table**: a storage buffer of 12 materials, every row 0 at first. Which row a material is in is a **slot**,
  handed out by a `Descriptors::BindlessIndexAllocator` of 12 slots and 1 frame in flight. Nothing in the app may
  assume a slot's number: the shader is told, in push constants, which slot each of the eight uses reads now, in this
  order: bark, pine, birch, maple, ground, rock, snow, culled.
- The materials that last the year, added in this order at Setup (each takes a slot and is written into its row), each
  low then high: bark `4A3728`, `6B5138`; pine
  `1F4D2E`, `2F6B3C`; rock `5B5F6B`, `8A8E99`; snow `DDE6EE`, `FFFFFF`; culled `6A6A6A`, `8C8C8C`. Then spring's
  birch, maple and ground.
- **A season a frame**: frame f is drawn in season f modulo 4, spring first. Copy the year as it is:

```cpp
// A year, a season a frame: each season's colours for the birches, the maples and the ground,
// each from low to high. Spring and summer have the same ground.
struct Season final
{
    uint32_t birchLow, birchHigh, mapleLow, mapleHigh, groundLow, groundHigh;
};
constexpr std::array<Season, 4> kYear{{
    {0x7FBF4Fu, 0xB6E06Au, 0x5FAF5Au, 0xF2A7C3u, 0x3F7A3Au, 0x6FA050u},   // spring
    {0x4F9A3Cu, 0x7FC050u, 0x2F7F3Au, 0x4FA046u, 0x3F7A3Au, 0x6FA050u},   // summer
    {0xD9A520u, 0xFFD84Au, 0xA62B1Fu, 0xF0642Au, 0x7A6A35u, 0xA89050u},   // autumn
    {0x8A8078u, 0xB5ADA5u, 0x6F625Au, 0x94877Du, 0xD5DEE6u, 0xF2F6FAu},   // winter
}};
```

- The table is **made ready for a frame's season before that frame is recorded**: spring's at Setup, and every later
  season's right after the frame before it is submitted, while that frame is still being drawn. To make a season
  ready, for the birch, the maple and the ground in that order: a material whose two colours are the same as the
  season before's keeps its slot; one that changes gives its slot back (`Release`) and takes a new one (`Acquire`),
  and its two colours are written into that row of the buffer, and no other row: `Buffer::Write` of the one material
  at the slot times 32 bytes. The frame being drawn may still read the row given back, so nothing is written there:
  the allocator keeps that slot waiting. A table with no free slot is an error, `OutOfMemory`, and ends the run.
- `EndFrame` once a frame, first thing in the frame: the frame before is over (the framework waited for it), and the
  slots given back while it was drawn become free.
- Which use a vertex has: bark for `uv.x` 0; for 1 the crown of the tree's species, pine, birch or maple; then ground,
  rock, snow for 2, 3, 4.

## The culling, and what is drawn

- `Source/Shaders/cull.comp`: local size 64, one invocation a tree, 8 groups. Set 0: binding 0 the objects
  (`readonly`); binding 2 the six planes, `vec4 planes[6]` (`readonly`); binding 3 the commands, 512 of
  `VkDrawIndexedIndirectCommand`, 20 bytes each (`writeonly`); binding 4 the count, one `uint`. Push constant: the
  tree's `indexCount`. (Binding 1 is the table of materials, for the fragment shader.)
- The **planes**: with the camera's matrix M (projection times view) and its rows r0 to r3, the six are r3 + r0,
  r3 - r0, r3 + r1, r3 - r1, r2 and r3 - r2, each divided by the length of its xyz, each normal pointing in. They are
  in a storage buffer, because the map's fragment shader reads them too.
- A tree's **bounding sphere**: its centre is its foot raised by half its height; its radius is 0.6 of its height.
- The **test**: a tree is culled when, for any plane, `dot(plane.xyz, centre) + plane.w` is less than minus the
  radius. A tree that is kept takes a slot, what `atomicAdd` of 1 on the count returns, and writes its command there:
  the tree's `indexCount`, 1 instance, first index 0, vertex offset 0, and its own number as `firstInstance`.
- Each frame: the count set to 0 (`vkCmdFillBuffer`); the dispatch; then two renderings.
- **The picture**, the first rendering, the whole target, colour and depth cleared: the land by the app's own
  `vkCmdDrawIndexed`, with the land's place in the pool and 512 as its first instance; then every kept tree by one
  `vkCmdDrawIndexedIndirectCount` (the commands and the count from offset 0, a `maxDrawCount` of 512, a stride of 20).
- **The map**, a second rendering that keeps the colour and clears the depth to 0 again; its viewport and scissor are
  the 200 x 200 pixels from (304, 8). Its camera: `Common::Orthographic(-150, 150, -150, 150, 200, 1)` (reversed
  too) times `Common::LookAt` from (0, 100, 0) to the origin with (0, 0, -1) as up: the forest from above, the main
  camera's way ahead up the picture. On the map every tree is a dot: `across` is `5.5 / 0.3`, whatever the tree, so
  its crown is 5.5 in radius, a dot about 7 pixels across; and colours are flat: `along` is 1, and there is no
  sunlight. Three draws:
  1. the land, its ground multiplied by 0.55 wherever the ground's point is outside any of the six planes;
  2. all 512 trees, one `vkCmdDrawIndexed` of 512 instances, every tree in the culled material;
  3. the kept trees, by the same `vkCmdDrawIndexedIndirectCount` as the picture's, in their own materials.
- At the end (`Cleanup`), the app reads the count and logs `the culling kept K of 512 trees`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed N` | which forest: the trees come from this seed | 85 |

The checks run with the default seed, and with `--frames 3`: the picture is the third frame's, autumn. Try
`--frames 4`, winter, and `--frames 1`, spring.

## The checks (`expected.spec`)

Stage 3, the culling shader: **Each kept tree takes its slot atomically**.

Stage 5, the picture, at the default size and seed:

- A tree the camera sees is in colour on the map
- A tree behind the camera is grey on the map
- A tree whose sphere reaches into the wedge is kept
- The map's ground is bright where the camera sees
- The map's ground is dark where the camera does not see
- The birches have turned gold
- The maples have turned red
- A pine near the camera hides what is behind it
- The ground has turned with the season
- A mountain's snow is in front of its rock

Stage 4 is where a barrier left out or a feature not asked for shows, when the validation layer sees it, and where a
table that fills up ends the run. Lesson 85's page, Step 7, lists every mistake measured, and the ones no check can
see.

## Running it

```
RunApps.bat 85b
```

Five stages: your framework builds, the app builds, the shader's check, the run (validation on, no error), the
picture's checks. The capture is `Apps/85b/Output/RunApps/capture.png`; the log beside it has the line of what was
kept.
