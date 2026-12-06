# App 105b: a meadow path

Lesson 105, coverage and sample masks. A path runs to the horizon between two hedges of grass, at four samples a
pixel. The left hedge is a cut-out: a fragment whose alpha is below 0.5 is discarded, as
[Lesson 44](../../lessons/44-transparency-and-sort-order.html) (Step 6) draws leaves. The right hedge is the same
grass drawn with alpha to coverage: the fragment's alpha says how many of the pixel's samples it keeps. The grass is a
texture with all its levels ([Lesson 29](../../lessons/29-mipmaps-and-lod-selection.html)), so far down the path each
pixel reads a small level whose alpha is the mean of blades and gaps: the cut-out hedge thins out and vanishes, the
other fades into a haze. One pipeline draws both hedges: alpha to coverage is its dynamic state
([Lesson 100](../../lessons/100-dynamic-state.html)), switched off for the left hedge and on for the right.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Meadow>(argc, argv)`.
- `Source/Meadow.hpp` and `Source/Meadow.cpp`: the class `Apps::Meadow`, derived from `FRG::Framework::App`: its
  option, its Setup (the device, the four-sample images, the grass, the hedges, two pipelines) and its frame.
- `Source/Shaders/fullscreen.vert` and `backdrop.frag`: the sky and the field.
- `Source/Shaders/hedge.vert` and `hedge.frag`: the hedges.

## What it draws

The framework's target, 512 x 512 by default, seen from a camera at (0, 0.35, 0) looking along -z:
`Common::Perspective` of 50 degrees (it takes radians), aspect 1, near 0.1, far 100, times `Common::LookAt` from
(0, 0.35, 0) to (0, 0.35, -1). The horizon is the target's middle row.

**The sky and the field**, drawn first over the whole target with one triangle (`fullscreen.vert`: corner k at
(-1, -1), (3, -1), (-1, 3)), no depth test, no depth writes. `fullscreen.vert` hands `backdrop.frag` the corner's clip
y, -1 at the top and 1 at the bottom; with h that value as it arrives:

| Where | Colour |
|---|---|
| h below 0, the sky | `mix((0.85, 0.90, 0.95), (0.38, 0.62, 0.92), -h)`: lighter towards the horizon |
| h 0 or more, the field | `mix((0.55, 0.47, 0.33), (0.33, 0.26, 0.17), h)`: darker towards the camera |

**The hedges**: two upright rectangles, one each side of the path, at x = -0.8 (the left one) and x = 0.8 (the
right), from the ground, y 0, to y 1, and from z = -0.5 to z = -60. Each is two triangles, six corners: near-low,
far-low, far-high, near-low, far-high, near-high, the left hedge's six first, then the right's, in one vertex buffer
(`Resources::HostBuffer`). A corner is `Meadow::Corner`, 20 bytes: `glm::vec3 position`, then `glm::vec2 uv`, with
u = the corner's distance along the path, -z (one tile of the grass a unit), and v = 0 at the top, 1 at the ground.
The scene is mirrored about the target's middle column: each hedge is the other's mirror image.

## The grass (given)

Copy this into `Meadow.cpp` (it needs `Common/CpuRandom.hpp`, `<cmath>` and `<vector>`). `PaintGrass(seed)` gives level
0 of the texture, 128 x 128 texels, row 0 at the top, each texel RGBA8 packed into a `uint32_t` as
r | g << 8 | b << 16 | a << 24 (its bytes in memory are r, g, b, a, `VK_FORMAT_R8G8B8A8_UNORM`).

```cpp
constexpr uint32_t kGrassSize = 128u;

// Level 0 of the grass: kGrassSize x kGrassSize texels, RGBA8 packed as r | g << 8 | b << 16 | a << 24, row 0 at the
// top. Sixteen blades a tile, each standing on the bottom row, tapering to its tip and leaning its own way; alpha 255 in a
// blade and 0 between them. The tile wraps across, as the sampler repeats it.
std::vector<uint32_t> PaintGrass(uint32_t seed)
{
    struct Blade final
    {
        float x, halfWidth, height, lean;
    };
    constexpr uint32_t kBlades = 16u;
    constexpr float    kSize   = static_cast<float>(kGrassSize);
    Common::CpuRandom  random(seed);
    std::vector<Blade> blades;
    for (uint32_t i = 0u; i < kBlades; ++i)
    {
        const float x         = (static_cast<float>(i) + random.Range(0.2f, 0.8f)) * kSize / kBlades;
        const float halfWidth = random.Range(2.5f, 4.0f);
        const float height    = random.Range(0.55f, 0.95f) * kSize;
        const float lean      = random.Range(-18.f, 18.f);
        blades.push_back({x, halfWidth, height, lean});
    }
    std::vector<uint32_t> texels(kGrassSize * kGrassSize);
    for (uint32_t y = 0u; y < kGrassSize; ++y)
        for (uint32_t x = 0u; x < kGrassSize; ++x)
        {
            const float up    = kSize - 0.5f - static_cast<float>(y);   // above the bottom row, in texels
            bool        blade = false;
            for (const Blade& b : blades)
            {
                const float t = up / b.height;
                if (t >= 1.f)
                    continue;
                float d = static_cast<float>(x) + 0.5f - (b.x + b.lean * t * t);
                d -= kSize * std::round(d / kSize);   // the nearest copy of the blade, across the wrap
                blade = blade || std::abs(d) < b.halfWidth * (1.f - t);
            }
            const float    shade = up / kSize;   // darker at the root, lighter towards the tips
            const uint32_t r     = static_cast<uint32_t>(std::lround(26.f + (120.f - 26.f) * shade));
            const uint32_t g     = static_cast<uint32_t>(std::lround(77.f + (196.f - 77.f) * shade));
            const uint32_t b     = static_cast<uint32_t>(std::lround(20.f + (64.f - 20.f) * shade));
            texels[y * kGrassSize + x] = r | g << 8u | b << 16u | (blade ? 255u : 0u) << 24u;
        }
    return texels;
}
```

## The texture

- One image, 128 x 128, `VK_FORMAT_R8G8B8A8_UNORM`, all 8 levels (128, 64, ... 1), sampled and transfer-destination
  usage.
- Level 0 is `PaintGrass(seed)`. Each next level is made on the CPU: its texel (x, y) is the mean of the four texels
  (2x, 2y), (2x + 1, 2y), (2x, 2y + 1), (2x + 1, 2y + 1) of the level above, channel by channel, alpha too:
  (sum + 2) / 4 of each byte.
- All levels go one after another into one staging buffer (`HostBuffer`, transfer-source usage), one
  `VkBufferImageCopy` a level (`Resources::MakeBufferImageCopy`); in one `Commands::ImmediateSubmit`: the image from
  `UNDEFINED` to `TRANSFER_DST_OPTIMAL`, `vkCmdCopyBufferToImage` of every level, then to `SHADER_READ_ONLY_OPTIMAL`.
- Log, at Info, one line a level: `level K: S x S, mean alpha A`.
- The sampler: linear filter, linear mipmaps; address mode repeat in u, clamp to edge in v (and w).
- Set 0, binding 0: the texture and its sampler, a combined image sampler, for the fragment stage.

## The hedges' pipeline, and the frame

- `hedge.vert`: in, location 0 a `vec3` (the position), location 1 a `vec2` (uv); a push block of one `mat4` at offset 0,
  the camera's projection times view, for the vertex stage; out, uv at location 0;
  `gl_Position` = the matrix times (position, 1).
- `hedge.frag`: set 0, binding 0, a `sampler2D`; a push block for the fragment stage with one `uint cutout` at offset
  64. The texel is `texture(grass, uv)`, the level the GPU's choice. Where `cutout` is not 0 and the texel's alpha is
  below 0.5: `discard`. Otherwise it writes the texel, its alpha included.
- The pipeline: one vertex binding of 20 bytes, the two attributes; no culling; the depth test `LESS` with depth writes
  on, depth format `D32_SFLOAT`; 4 samples; one colour attachment in the target's format, no blending; the dynamic state
  `VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT` (beside the viewport and the scissor, which the builder makes dynamic
  already).
- The device: `GraphicsOperations`, the extension `VK_EXT_extended_dynamic_state3`, and its feature
  `extendedDynamicState3AlphaToCoverageEnable`. The command is the framework's `Functions().vkCmdSetAlphaToCoverageEnableEXT`.
- The sample count and the images: as App 105a: `ChooseSampleCount` of the target's format and `D32_SFLOAT`, 4 wanted,
  any other count `NotSupported`; a colour image and a depth image of the target's size at 4 samples.
- The frame: the colour image and the target to `COLOR_ATTACHMENT_OPTIMAL`, the depth image to
  `DEPTH_ATTACHMENT_OPTIMAL`, from `UNDEFINED`; one rendering whose colour attachment is
  `MakeResolvingColorAttachment` of the colour image into the target, cleared to (0, 0, 0, 0), and whose depth
  attachment is the depth image cleared to 1.0, not stored; the sky and the field; then two draws of six corners:
  - the left hedge (corners 0 to 5): alpha to coverage `VK_FALSE`, `cutout` 1;
  - the right hedge (corners 6 to 11): alpha to coverage `VK_TRUE`, `cutout` 0.
  Each draw binds the pipeline, sets the viewport and the scissor (the whole target) and alpha to coverage, binds the
  set and the vertex buffer and pushes the camera and `cutout`. One `Pipelines::DynamicStateTracker` for the command
  buffer hears of each bind (`BindPipeline` with the pipeline's three dynamic states) and each state set (`Set`); before
  each draw, any problem `CheckDraw` gives fails the frame with `InvalidArgument` and that message. Then the target to
  its `FinalLayout()`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed N` | how the blades stand and lean | 105 |

The checks read the picture of the defaults.

## The checks (`expected.spec`)

Stage 3, the shader `hedge.frag`:

- The grass is sampled at the level the GPU chooses
- The cut-out discards

Stage 5, the picture:

- The sky is drawn and resolved into the target
- The left hedge's gaps are sky: the cut-out discards them
- The right hedge's gaps are sky: alpha 0 keeps no sample
- The left hedge loses a blade's thin tip
- The right hedge keeps a share of the same tip
- The far end of the cut-out hedge has gone
- The far end of the right hedge fades instead of vanishing
- The far end of the right hedge is a smooth haze, not noise
- The middle of the right hedge is smooth too

Stage 4 is a check too: the run must end with code 0 and the validation layer must report nothing. A pipeline that
does not list alpha to coverage as dynamic, a device without its feature, or a draw before alpha to coverage is set,
stops there.

## Running it

```
RunApps.bat 105b
```
