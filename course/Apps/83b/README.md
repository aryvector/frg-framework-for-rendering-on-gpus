# App 83b: a city skyline

Lesson 83, draw indirect and multi-draw. A city at dusk: 64 buildings on a dark ground, boxes, towers with a setback,
and spires in the middle, their windows lit. The whole city is **one call**: 65 indexed commands in one buffer, the
ground's and one for each building, each naming its mesh in a shared pool and, by its first instance, its entry in a
table of buildings. It also uses three older lessons: [21](../../lessons/21-pipeline-builder.html)
(the depth test: the nearer surface is kept, whatever the order of the draws),
[24](../../lessons/24-clipping-depth-clamp-and-the-viewport.html) (a projection with y up drawn through a viewport
turned over, and depth from 0 at the near plane to 1 at the far one) and
[45](../../lessons/45-multisampling-and-resolve.html) (four samples a pixel, resolved onto the target: smooth edges).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Skyline>(argc, argv)`.
- `Source/Skyline.hpp` and `Source/Skyline.cpp`: the class `Apps::Skyline`, derived from `FRG::Framework::App`: its
  option, its Setup and its frames.
- `Source/Shaders/city.vert`: yours. `Source/Shaders/city.frag`: given below, the light and the windows.

## The device, and what a frame draws into

- The device: the features `multiDrawIndirect` and `drawIndirectFirstInstance`, both required.
- The **target**: the framework's, 512 x 512 by default. Every frame it starts in `UNDEFINED`, and the app leaves it in
  `frame.Target().FinalLayout()`.
- **Four samples a pixel.** `Rasterizer::ChooseSampleCount` for the target's format and `VK_FORMAT_D32_SFLOAT`, wanting
  4; anything but 4 is a failure of Setup (`NotSupported`). Setup logs `drawing with 4 samples a pixel`. Two images of
  the app's own, the target's size, 4 samples (`Resources::ImageBuilder`): the colour image, the target's format,
  usage colour attachment and transient attachment; the depth image, `D32_SFLOAT`, usage depth-stencil attachment and
  transient attachment.
- One rendering a frame: the colour image cleared to the sky, `1E2A44`, stored as it is, and resolved onto the target
  when the rendering ends (`Rasterizer::MakeResolvingColorAttachment`); the depth image cleared to 1, not stored.

## The pool: four meshes

Four meshes of `Common::Vertex3D`, each standing on y = 0 with its foot from -0.5 to 0.5 in x and z and its top at
y = 1: the ground (a flat square), the box, the setback tower and the spire. They are given: copy this into
`Skyline.cpp`.

```cpp
enum Shape : uint32_t { kGround = 0u, kBox = 1u, kSetback = 2u, kSpire = 3u };

// A part of a mesh: @p from scaled and moved, its indices counted on from the vertices already there.
void Append(Common::Mesh& to, const Common::Mesh& from, glm::vec3 scale, glm::vec3 offset)
{
    const uint32_t base = static_cast<uint32_t>(to.vertices.size());
    for (Common::Vertex3D v : from.vertices)
    {
        v.position = v.position * scale + offset;
        to.vertices.push_back(v);
    }
    for (uint32_t i : from.indices)
        to.indices.push_back(base + i);
}

// The four meshes, each with its foot at y = 0, x and z from -0.5 to 0.5, and its top at y = 1.
std::array<Common::Mesh, 4> Meshes()
{
    const Common::Mesh cube = Common::MakeCube(1.f);
    std::array<Common::Mesh, 4> m;
    m[kGround] = Common::MakePlane(1.f);
    Append(m[kBox], cube, {1.f, 1.f, 1.f}, {0.f, 0.5f, 0.f});
    Append(m[kSetback], cube, {1.f, 0.6f, 1.f}, {0.f, 0.3f, 0.f});        // the lower 60 %, the whole foot
    Append(m[kSetback], cube, {0.6f, 0.4f, 0.6f}, {0.f, 0.8f, 0.f});      // the upper 40 %, set back
    Append(m[kSpire], cube, {1.f, 0.75f, 1.f}, {0.f, 0.375f, 0.f});       // the tower, three quarters
    // The spire: four triangles from the top's corners to the point, each with its own normal.
    const glm::vec3 apex{0.f, 1.f, 0.f};
    const glm::vec3 corner[4] = {{-0.5f, 0.75f, 0.5f}, {0.5f, 0.75f, 0.5f}, {0.5f, 0.75f, -0.5f},
                                 {-0.5f, 0.75f, -0.5f}};
    for (int k = 0; k < 4; ++k)
    {
        const glm::vec3 a = corner[k], b = corner[(k + 1) % 4];
        const glm::vec3 n = glm::normalize(glm::cross(b - a, apex - a));
        const uint32_t base = static_cast<uint32_t>(m[kSpire].vertices.size());
        m[kSpire].vertices.push_back({a, n, {0.f, 1.f}});
        m[kSpire].vertices.push_back({b, n, {1.f, 1.f}});
        m[kSpire].vertices.push_back({apex, n, {0.5f, 0.f}});
        for (uint32_t i : {0u, 1u, 2u})
            m[kSpire].indices.push_back(base + i);
    }
    return m;
}
```

Their vertices go one after another into one vertex buffer, in that order, and their indices, 32 bits each, into one
index buffer, each mesh's indices counted from its own first vertex (`Resources::HostBuffer` for both).

## The table of buildings

One storage buffer of 65 entries, 32 bytes each, read by the vertex shader at set 0, binding 0 (`std430`):

```cpp
struct Building final
{
    glm::vec4 place;    // x and z of the middle of its foot, its width, its height
    glm::vec4 colour;   // its walls' colour, as stored; w is 1 for a building, 0 for the ground
};
```

- Entry 0 is the ground: place (0, 0, 600, 0), colour `2B2F2A`, w 0.
- Entries 1 to 64 are the buildings, row by row, `row` from 0 to 7 and in each row `column` from 0 to 7:
  `x = (column - 3.5) x 12`, `z = (row - 3.5) x 12`. From one `Common::CpuRandom` made with the seed, in this order
  for each building: `width = Range(6, 9)`; `height = (8 + 52 x centre) x Range(0.6, 1.2)`, with
  `centre = exp(-(x² + z²) / 900)`; the walls, `kWalls[Below(6)]`. Place (x, z, width, height), colour the walls' with
  w 1.

```cpp
// The walls' colours, as stored.
constexpr std::array<uint32_t, 6> kWalls{0x8C8F99u, 0xB8A58Au, 0x6F7F95u, 0xA0877Au, 0x5C6B7Eu, 0xC7C2B8u};
```

## The commands: one call

- The **eye** is at (-40, 28, 128). The buildings are sorted by the distance from the eye to the middle of their foot
  (x, 0, z), nearest first (`std::stable_sort`: equal distances keep the table's order).
- **65 commands**, `VkDrawIndexedIndirectCommand`, 20 bytes each, in one buffer (`Resources::HostBuffer`, usage
  indirect buffer). Command 0 is the ground: its mesh, 1 instance, first instance 0. Then one command for each
  building in the sorted order: the mesh by its height (above 40 the spire, above 25 the setback tower, else the box),
  as `indexCount`, `firstIndex` and `vertexOffset`; 1 instance; `firstInstance` its entry in the table.
- Before the buffer is made, the call is checked as it will be made: `ValidateIndirectDraw` of the buffer's 1300 bytes
  and usage, offset 0, 65 draws, stride 20, command size 20, with `QueryIndirectLimits` of the GPU, each feature kept
  only if the device was made with it (`Features().IsEnabled(...)`). A problem is a failure of Setup (`NotSupported`).
  Setup logs `65 draws in one call, 1300 bytes of commands`.
- Each frame, the whole city is one `vkCmdDrawIndexedIndirect` of the buffer: offset 0, 65 draws, stride 20.

## The camera, the pipeline, the shaders

- The camera looks from the eye at (4, 22, 0), y up (`Common::LookAt`); the projection is
  `glm::perspectiveRH_ZO(glm::radians(40.f), width / height, 1.f, 400.f)`: y up, depth 0 at the near plane and 1 at the
  far one. The matrix pushed to the vertex shader is `projection x view`, 64 bytes.
- The viewport: `Rasterizer::FlippedViewport` of the target's size (Lesson 24), checked with
  `Rasterizer::ViewportProblems` against the device's limits; the scissor, the whole target.
- The pipeline: `city.vert` and `city.frag`; the vertex layout of `Common::Vertex3D`; no culling; the target's format;
  the depth format, the depth test with `VK_COMPARE_OP_LESS`, depth writes on; 4 samples; one set layout (binding 0, a
  storage buffer, the vertex stage); a push-constant range of 64 bytes for the vertex stage. Index type
  `VK_INDEX_TYPE_UINT32`.
- `Source/Shaders/city.vert`: in, `position`, `normal` and `uv` at locations 0, 1 and 2; the table at set 0,
  binding 0; the push block, one `mat4`. The building is the table's entry at `gl_InstanceIndex`. With
  `size = (width, height, width)`: `world = (x, 0, z) + position x size`;
  `faceNormal = normalize(normal / max(size, 0.001))`; out, at locations 0 to 3: `world` (a `vec3`), and flat,
  `faceNormal` (a `vec3`), the building's colour (a `vec4`) and `gl_InstanceIndex` as a `uint`; `gl_Position` is the
  matrix times (world, 1).
- `Source/Shaders/city.frag`, given:

```glsl
#version 450
// A wall lit by the low sun, with windows two units wide and three tall, some lit; a roof darker; the ground plain.
layout(location = 0) in vec3 world;
layout(location = 1) flat in vec3 faceNormal;
layout(location = 2) flat in vec4 walls;
layout(location = 3) flat in uint building;

layout(location = 0) out vec4 colour;

const vec3 kSun = normalize(vec3(-0.6, 0.5, 0.65));

uint Hash(uint x)
{
    uint state = x * 747796405u + 2891336453u;
    uint word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

void main()
{
    vec3 c = walls.rgb * (0.35 + 0.65 * max(dot(faceNormal, kSun), 0.0));
    if (walls.w > 0.5 && abs(faceNormal.y) < 0.01)
    {
        float across = abs(faceNormal.x) > 0.5 ? world.z : world.x;
        vec2 cell = vec2(across / 2.0, world.y / 3.0);
        vec2 f = fract(cell);
        if (world.y > 1.5 && f.x > 0.25 && f.x < 0.75 && f.y > 0.3 && f.y < 0.75)
        {
            ivec2 i = ivec2(floor(cell));
            uint h = Hash(building * 7919u + uint(i.x + 1000) * 131u + uint(i.y));
            c = (h & 255u) < 100u ? vec3(1.0, 0.82, 0.48) : vec3(0.13, 0.16, 0.22);
        }
    }
    colour = vec4(c, 1.0);
}
```

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed N` | which city: the widths, heights and colours come from it | 83 |

Try `--seed 5`, or `--width 1024 --height 512` for a wide view. The checks run with the defaults.

## The checks (`expected.spec`)

Stage 3: none; this app has no shader method checks.

Stage 5, the picture, at the default size and seed:

- The sky is above the city
- The ground lies in front of the city
- The one call draws the far buildings too
- The tallest spire has its point
- A tower hides the spire behind it
- A building's edge against the sky is smoothed

Stage 4 catches three mistakes whatever the picture does (on the course's GPU each of the first two changes the
picture as well): a stride smaller than a command, a pipeline or a depth image whose sample
count is not the colour image's, and the app's own check of the call, which ends Setup with exit code 1 on a device
made without `multiDrawIndirect`. Two things no check sees: the order of the commands (with the depth test on, the
picture is the same far first as near first) and `glm::perspectiveRH_NO` in place of `perspectiveRH_ZO` (in this scene
it only moves the near plane from 1 to about 2 units, and nothing is that near). Write both as above, and check them
by reading.

## Running it

```
RunApps.bat 83b
```
