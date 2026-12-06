# App 97a: a tray of gems, deferred two ways

Lesson 97, bandwidth compared with a G-buffer. One tray of seven faceted gems is drawn through two deferred pipelines,
side by side, at four samples a pixel. Left, a G-buffer: its first pass writes what each sample's surface is, an albedo
and a normal, 12 bytes. Right, a visibility buffer: its first pass writes which triangle, 4 bytes. The upper half of
each column is the tray lit from what was stored; the lower half is what was stored, shown as colours, with a bar of
its bytes a pixel. It also uses two older lessons:
[94](../../lessons/94-render-target-management.html) (render targets: their size from the output's, their usage from
the list of their uses) and [45](../../lessons/45-multisampling-and-resolve.html) (several samples a pixel: the count
every attachment's format allows, and what the samples cost).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Gems>(argc, argv)`.
- `Source/Gems.hpp` and `Source/Gems.cpp`: the class `Apps::Gems`, derived from `FRG::Framework::App`: its two options,
  its Setup (the gems, the targets, the sets, the four pipelines) and its frame.
- `Source/Shaders/gems.vert`, `gbuffer.frag` and `vis.frag`: the two first passes.
- `Source/Shaders/fullscreen.vert`, `lighting.frag` and `resolve.frag`: the two second passes.

## What it draws

The framework's target, 512 x 512 by default, in two columns, each as wide as the targets below:

| | Left column, x 0 to 255: the G-buffer | Right column, x 256 to 511: the visibility buffer |
|---|---|---|
| y 0 to 255 | the tray, lit from the albedo and the normal | the tray, lit from the ids |
| y 256 to 511 | sample 0's normal, as a colour | sample 0's id, as a colour |
| y 480 to 495 | the bar: the G-buffer's bytes a pixel | the bar: the visibility buffer's bytes a pixel |

A pixel (x, y) of a column shows the targets' texel (x mod 256, y mod 256). Where no gem is, the velvet,
(0.035, 0.020, 0.070). The rendering that draws the two columns first clears the target to the velvet.

## The gems (given)

The tray is given: copy this into `Gems.cpp` (it needs `Common/CpuRandom.hpp`, `Common/Maths.hpp`, `<array>`, `<cmath>`,
`<utility>` and `<vector>`). `BuildGems(seed, corners, facets)` appends three corners for each triangle, in the world,
and one `Facet` for each triangle: 218 triangles. `Gems::Facet` is two `glm::vec4`: the facet's `normal` (out of the
gem, unit length, w unused) and its `albedo` (the gem's colour, alpha 1), 32 bytes, as a std430 shader block reads it.

```cpp
// One triangle of a gem, its corners turned so that its front faces out of the gem, and its Facet.
void AppendTriangle(glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 centre, glm::vec3 colour,
                    std::vector<glm::vec3>& corners, std::vector<Gems::Facet>& facets)
{
    glm::vec3 normal = glm::normalize(glm::cross(b - a, c - a));
    if (glm::dot(normal, (a + b + c) / 3.f - centre) < 0.f)
    {
        std::swap(b, c);
        normal = -normal;
    }
    corners.insert(corners.end(), {a, b, c});
    facets.push_back({glm::vec4{normal, 0.f}, glm::vec4{colour, 1.f}});
}

// One gem of `sides` sides: a flat table on top, a crown sloping down to the girdle, a pavilion down to a point.
// 4 x sides - 2 triangles. `turn` takes the gem's own axes to the world's; its table faces its own +y.
void AppendGem(glm::vec3 centre, float radius, const glm::mat3& turn, glm::vec3 colour, uint32_t sides,
               std::vector<glm::vec3>& corners, std::vector<Gems::Facet>& facets)
{
    const auto ring = [&](uint32_t i, float r, float y) {
        const float angle = 2.f * Common::kPi * static_cast<float>(i % sides) / static_cast<float>(sides);
        return centre + turn * (radius * glm::vec3{r * std::cos(angle), y, r * std::sin(angle)});
    };
    const auto table  = [&](uint32_t i) { return ring(i, 0.55f, 0.42f); };
    const auto girdle = [&](uint32_t i) { return ring(i, 1.00f, 0.12f); };
    const glm::vec3 point = centre + turn * (radius * glm::vec3{0.f, -0.90f, 0.f});
    for (uint32_t i = 0u; i < sides; ++i)
    {
        if (i >= 1u && i + 1u < sides)
            AppendTriangle(table(0u), table(i), table(i + 1u), centre, colour, corners, facets);    // the table, a fan
        AppendTriangle(table(i), girdle(i), girdle(i + 1u), centre, colour, corners, facets);       // the crown: two
        AppendTriangle(table(i), girdle(i + 1u), table(i + 1u), centre, colour, corners, facets);   // triangles a side
        AppendTriangle(girdle(i), point, girdle(i + 1u), centre, colour, corners, facets);          // the pavilion
    }
}

// The tray: one large gem in the middle and six around it, a little behind, each turned its own way by the seed.
void BuildGems(uint32_t seed, std::vector<glm::vec3>& corners, std::vector<Gems::Facet>& facets)
{
    constexpr std::array<glm::vec3, 7> kColours{{
        {0.85f, 0.92f, 1.00f},   // the diamond, in the middle
        {0.86f, 0.10f, 0.22f}, {0.98f, 0.62f, 0.12f}, {0.10f, 0.72f, 0.38f},
        {0.13f, 0.33f, 0.92f}, {0.62f, 0.30f, 0.88f}, {0.15f, 0.80f, 0.85f},
    }};
    Common::CpuRandom random(seed);
    for (uint32_t gem = 0u; gem < 7u; ++gem)
    {
        const float yaw   = random.Range(-0.45f, 0.45f);
        const float pitch = 0.5f * Common::kPi + random.Range(-0.45f, 0.45f);   // the table towards the camera, or nearly
        const float spin  = random.Range(0.f, 2.f * Common::kPi);
        glm::mat4 turn{1.f};
        turn = glm::rotate(turn, yaw, glm::vec3{0.f, 1.f, 0.f});
        turn = glm::rotate(turn, pitch, glm::vec3{1.f, 0.f, 0.f});
        turn = glm::rotate(turn, spin, glm::vec3{0.f, 1.f, 0.f});
        if (gem == 0u)
        {
            AppendGem({0.f, 0.f, 0.f}, 0.95f, glm::mat3{turn}, kColours[gem], 10u, corners, facets);
            continue;
        }
        const float around = Common::kPi / 6.f + Common::kPi / 3.f * static_cast<float>(gem - 1u);
        AppendGem({1.55f * std::cos(around), 1.55f * std::sin(around), -0.5f}, 0.62f, glm::mat3{turn}, kColours[gem], 8u,
                  corners, facets);
    }
}
```

- The corners go into a vertex buffer (`Resources::HostBuffer`, 12 bytes a corner), the facets into a storage buffer
  (`HostBuffer` again). The gems are drawn with one `vkCmdDraw` of every corner, so `gl_PrimitiveID` is the triangle's
  place in the facets.
- The camera: `Common::Perspective` of 40 degrees (it takes radians), aspect 1, near 1, far 20, times
  `Common::LookAt` from (0, 0, 6.2) to the origin.

## The targets

- **Size**: `FrameGraph::ResolveExtent` of a `TargetSize` relative to the output, scale 0.5, and the target's extent:
  256 x 256 for the default output.
- **Sample count**: `Rasterizer::ChooseSampleCount` of the GPU (`Device().PhysicalHandle()`), the four formats below
  and `--samples` (4). A count of 1 fails `Setup` with `NotSupported`: the second passes read multisampled targets.
- **Usage**: `FrameGraph::RequiredUsage` of each target's uses, after `ValidateUses` (a problem fails `Setup`).

| Target | Format | Uses |
|---|---|---|
| albedo (G-buffer) | `R8G8B8A8_UNORM` | `ColourWrite`, `Sampled` |
| normal (G-buffer) | `R16G16B16A16_SFLOAT` | `ColourWrite`, `Sampled` |
| ids (visibility buffer) | `R32_UINT` | `ColourWrite`, `Sampled` |
| depth (both first passes) | `D32_SFLOAT` | `DepthWrite` |

- **Bytes**: a sample of the G-buffer is its two targets' texels, 4 + 8 bytes; a sample of the visibility buffer is one
  id, 4 bytes; each from `Formats::FindFormat(format)->blockBytes`. The depth target is the same for both pipelines and
  is not counted. Log, at Info: `the targets: W x H, S samples a pixel`, then for `the G-buffer` and for
  `the visibility buffer`: `NAME: B bytes a sample, P a pixel, T in all` (P = B x S, T = P x W x H).

## The first passes

Both draw every corner with `Shaders/gems.vert`, the depth test `LESS` with depth writes, the depth target cleared to
1.0 (and not stored), their colour targets cleared to 0 and stored, a viewport and scissor of the targets' size, and
the targets' sample count.

- `gems.vert`: in, a `vec3` at location 0, the corner in the world; a push block of one `mat4`, the camera's view and
  projection; `gl_Position` is the matrix times the corner.
- `gbuffer.frag`: set 0, binding 0, the facets (a `readonly` std430 storage buffer of `Facet`: `vec4 normal`,
  `vec4 albedo`). Out: location 0, the albedo (the facet's colour, alpha 1); location 1, the normal (the facet's, w 1).
  The facet is the one at `gl_PrimitiveID`.
- `vis.frag`: out, a `uint` at location 0: `gl_PrimitiveID` plus 1. 0 stays "nothing here".
- The device: `GraphicsOperations`, and the feature `geometryShader`, which `gl_PrimitiveID` in a fragment shader
  needs.
- Order in the frame: the three colour targets to `COLOR_ATTACHMENT_OPTIMAL` and the depth target to
  `DEPTH_ATTACHMENT_OPTIMAL`, from `UNDEFINED`; the G-buffer's first pass; a barrier on the depth target
  (`DEPTH_ATTACHMENT_OPTIMAL` to itself); the visibility buffer's first pass; the three colour targets to
  `SHADER_READ_ONLY_OPTIMAL`.

## The second passes

One rendering into the frame's target (cleared to the velvet, stored), two draws of 3 vertices with
`Shaders/fullscreen.vert` (corner k at clip position (-1, -1), (3, -1), (-1, 3): one triangle over the viewport), each
with a viewport and scissor of its column: x 0 or 256, the targets' width, the target's whole height. Each fragment
shader is pushed two `uint`s, `samples` and `bytesPerSample`, and reads its targets with `texelFetch` at
`ivec2(gl_FragCoord.xy) % textureSize(target)`, sample by sample (a nearest sampler; the targets in
`SHADER_READ_ONLY_OPTIMAL`).

- `lighting.frag`: set 0, binding 0 the albedo, binding 1 the normal, both `sampler2DMS`.
  - Upper half (the pixel's y below the targets' height): for every sample, its albedo and normal; a normal whose
    length squared is below 0.25 gives the velvet, any other `Shade(albedo, normalize(normal))`; the colour is the mean
    over the samples.
  - Lower half: sample 0's normal; shorter than that, the velvet; else `normalize(normal) * 0.5 + 0.5`.
- `resolve.frag`: set 0, binding 0 the ids, a `usampler2DMS`; binding 1 the facets, as in `gbuffer.frag`.
  - Upper half: for every sample, its id; 0 gives the velvet, any other `Shade` of the albedo and normal of facet
    `id - 1`; the colour is the mean over the samples.
  - Lower half: sample 0's id; 0 gives the velvet, any other `IdColour(id)`.
- Both, in the lower half, over the rest: the **bar**, where the texel's y is 224 to 239 and its x is 8 to 247. With
  `along = x - 8` and `perSample = 4 * bytesPerSample` (4 pixels a byte): the bar's colour where
  `along < perSample * samples` and `along % perSample != 0` (a one-pixel gap at the start of each sample's part),
  else the track, (0.10, 0.10, 0.14). The bar's colour: (0.98, 0.80, 0.30) in `lighting.frag`, (0.35, 0.85, 0.95) in
  `resolve.frag`.
- The light, the same in both:

```glsl
const vec3 kLight = normalize(vec3(0.35, 0.55, 0.75));     // towards the light
const vec3 kHalf  = normalize(kLight + vec3(0.0, 0.0, 1.0));   // halfway between the light and the viewer

vec3 Shade(vec3 albedo, vec3 n)
{
    const float diffuse = max(dot(n, kLight), 0.0);
    const float glint   = pow(max(dot(n, kHalf), 0.0), 48.0);
    return albedo * (0.10 + 0.90 * diffuse) + vec3(1.00, 0.97, 0.90) * 0.8 * glint;
}
```

- A colour of its own for every id, in `resolve.frag`:

```glsl
vec3 IdColour(uint id)
{
    const uint h = id * 2654435761u;
    return vec3(float((h >> 8) & 255u), float((h >> 16) & 255u), float((h >> 24) & 255u)) / 255.0;
}
```

## Options

| Option | Meaning | Default |
|---|---|---|
| `--samples N` | the most samples a pixel to draw with: 2, 4, 8 ... (another number is refused) | 4 |
| `--seed N` | how the gems are turned | 97 |

The checks read the picture of the defaults.

## The checks (`expected.spec`)

Stage 5, the picture:

- The G-buffer's normal keeps its sign
- The lighting reads the albedo and the normal from their own targets
- The resolve finds the triangle's own facet
- An id is the triangle's number plus 1
- Where no gem is, the G-buffer's column is velvet
- Where no gem is, the visibility buffer's column is velvet
- Every sample is lit, then the lit colours are averaged
- The resolve lights every sample's triangle
- An id is never averaged
- Under the G-buffer's column: its normals
- Under the visibility buffer's column: its ids, a colour each
- The G-buffer's bar counts 12 bytes a sample, four times
- The G-buffer's bar stops at 48 bytes
- The visibility buffer's bar counts 4 bytes a sample, four times
- The visibility buffer's bar stops at 16 bytes
- The targets are half the output's size
- The nearer gem hides the farther, in the G-buffer
- The nearer gem hides the farther, in the visibility buffer

Stage 4 is a check too: the run must end with code 0 and the validation layer must report nothing. A target made
without one of its uses, a pipeline whose sample count is not its targets', or a target read in the layout it was
written in stops there.

## Running it

```
RunApps.bat 97a
```
