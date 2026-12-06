# App 121a: falling leaves

Lesson 121, closest hit and any hit. Nineteen leaves falling through the air, against the sky. Each leaf is a square
**card**, two triangles, with a leaf painted on its texture; around the leaf, the texture is clear. The cards are built
**not opaque**, so every triangle a ray crosses is handed to an **any-hit shader** first: it reads the leaf's alpha at
the point crossed and ignores the candidate where the texture is clear, so the ray goes on through the card to the
leaves and the sky behind. The **closest-hit shader** then colours the nearest leaf that was kept. Without the any hit,
every card would be a pane of pale grey glass with a leaf printed on it. It also uses two older lessons:
[28](../../lessons/28-samplers-and-filtering.html) (the leaf read with linear filtering) and
[29](../../lessons/29-mipmaps-and-lod-selection.html) (a mip chain made on the CPU, each level the mean of four texels
of the one before, and the level each ray needs worked out by hand: a ray tracing shader has no derivatives). A texture
a shader samples also needs what [26](../../lessons/26-images-and-layouts.html) taught (sampled usage, and the image in
`SHADER_READ_ONLY_OPTIMAL` once it is copied) and what [31](../../lessons/31-descriptor-writes.html) taught (the
combined image sampler written with the layout the image is in).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Leaves>(argc, argv)`.
- `Source/Leaves.hpp` and `Source/Leaves.cpp`: the class `Apps::Leaves`, derived from `FRG::Framework::App`: its
  Setup and its frames.
- `Source/Shaders/camera.rgen`: the ray generation shader, the camera.
- `Source/Shaders/sky.rmiss`: miss index 0, the sky.
- `Source/Shaders/leaf.rahit`: the any-hit shader, which cuts the leaf out of its card.
- `Source/Shaders/leaf.rchit`: the closest-hit shader, which colours the leaf kept.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, the app loads the
shaders by these paths, and stage 3 checks `Shaders/leaf.rahit`.

## The device and the scene

- The device: compute as well as graphics; the extensions `VK_KHR_acceleration_structure`,
  `VK_KHR_deferred_host_operations` and `VK_KHR_ray_tracing_pipeline`; the features `accelerationStructure`,
  `rayTracingPipeline` and Vulkan 1.2's `bufferDeviceAddress`.
- The card: `Common::MakePlane(1, 1)`, a square 1 across in the xz plane, facing +y, its texture coordinates 0 to 1
  across it (4 vertices, 6 indices). Its vertices (`Common::Vertex3D`, 32 bytes: position, normal, uv) and indices go
  into two `Resources::HostBuffer`s with the usages build input, read only; shader device address; and **storage
  buffer**, since the hit shaders read them too. Both are members, kept for every frame.
- One bottom level of the card, `RayTracing::BuildBottomLevel` (Lesson 118), its `TriangleMeshDesc` with
  **`opaque` false**.
- One top level of nineteen instances of it, `RayTracing::BuildTopLevel`, each made with `MakeInstance`, mask 0xFF,
  custom index 0. Each transform, read from the right as matrices apply (with glm, `translate(...) * rotate(...) *
  ...`): a scale by `kCard`, 0.5; a turn of 90° about x, which stands the card up to face +z, the camera; a turn of
  `spin` about z; a turn of `tilt` about y; a move to (x, y, z). Logged: `19 leaves: a top level of N bytes`.

| x | y | z | spin | tilt |   | x | y | z | spin | tilt |
|---|---|---|---|---|---|---|---|---|---|---|
| -0.36 | -0.14 | -0.95 | 30 | 10 | | -1.30 | 0.45 | -5.0 | 60 | -25 |
| 0.10 | 0.05 | -2.2 | -20 | 25 | | 1.60 | 0.70 | -6.0 | -100 | 10 |
| 0.38 | 0.22 | -2.6 | 40 | -15 | | -2.0 | 0.9 | -7.5 | 10 | 30 |
| -0.05 | 0.30 | -2.9 | 170 | 20 | | 2.6 | -0.9 | -5.5 | 150 | -10 |
| 0.55 | -0.18 | -2.4 | -60 | 30 | | 3.4 | 0.5 | -7.0 | -150 | 20 |
| 0.30 | -0.05 | -3.1 | 95 | -30 | | -0.6 | -1.5 | -12 | 0 | 0 |
| -0.55 | 0.35 | -3.3 | -130 | 0 | | -6.3 | 4.5 | -16 | 20 | 0 |
| 0.85 | 0.30 | -3.6 | 15 | 35 | | 5.8 | 5.4 | -18 | -40 | 0 |
| 1.10 | -0.25 | -4.0 | -35 | -20 | | 1.4 | 4.4 | -20 | 75 | 0 |
| -0.95 | -0.40 | -3.8 | 120 | 15 | | | | | | |

The table is read down the left half, then down the right: that is the order of the instances (it changes nothing in
the picture, but it is the reference's).

## The leaf (given)

Copy it into `Leaves.cpp`'s unnamed namespace. `PaintLeaf` gives level 0's texel (x, y), in light, 0 to 1:

```cpp
// ---- The leaf (given in the README): level 0, in light, 0 to 1. ----

constexpr uint32_t kSide   = 128u;   // the leaf's texture is kSide x kSide texels
constexpr uint32_t kLevels = 8u;     // 128, 64, 32, 16, 8, 4, 2, 1

struct Texel final
{
    float r, g, b, a;
};

// A leaf from its stalk at the bottom (v = 0) to its tip (v = 1): green, lighter towards the tip, a pale vein down the
// middle and seven pairs of side veins, and a fine chequer of light and dark texels. Around it, clear texels (alpha 0)
// of a pale grey: the colour a card shows where nothing cuts it away.
Texel PaintLeaf(uint32_t x, uint32_t y)
{
    const float u = (static_cast<float>(x) + 0.5f) / kSide, v = (static_cast<float>(y) + 0.5f) / kSide;
    const float across = std::abs(u - 0.5f);                       // 0 down the middle
    const float along  = (v - 0.08f) / 0.88f;                      // 0 at the leaf's base, 1 at its tip
    if (along <= 0.f || along >= 1.f)
        return across < 0.018f && v < 0.08f ? Texel{0.30f, 0.20f, 0.06f, 1.f}   // the stalk
                                            : Texel{0.80f, 0.80f, 0.80f, 0.f};  // clear
    const float halfWidth = 0.40f * std::pow(std::sin(3.14159265f * along), 0.7f) * (1.f - 0.25f * along);
    if (across >= halfWidth)
        return {0.80f, 0.80f, 0.80f, 0.f};
    const bool vein = across < 0.014f || (std::fmod((along - across * 1.1f) * 7.f + 7.f, 1.f) < 0.09f && across < halfWidth * 0.85f);
    const float shade = ((x + y) & 1u) ? 1.12f : 0.88f;           // the chequer: averaged away by the first level
    if (vein)
        return {0.42f * shade, 0.52f * shade, 0.14f * shade, 1.f};
    return {(0.08f + 0.14f * along) * shade, (0.30f + 0.12f * along) * shade, 0.04f * shade, 1.f};
}
```

## The texture

- An image of the app's own (`Resources::ImageBuilder`): 128 x 128, `R8G8B8A8_UNORM`, 8 levels, usage sampled and
  transfer destination.
- The levels, made in Setup on the CPU, in `float`: level 0 is `PaintLeaf` of every texel; level k's texel (x, y) is the
  mean, channel by channel, alpha too, of level k - 1's texels (2x, 2y), (2x + 1, 2y), (2x, 2y + 1) and (2x + 1, 2y + 1).
  Each texel is stored as four bytes, red first: each channel clamped to 0 to 1, times 255, rounded to the nearest.
- The bytes of all 8 levels one after another, level 0 first, in one staging buffer (`Resources::HostBuffer`, transfer
  source); one `VkBufferImageCopy` a level (`Resources::MakeBufferImageCopy`, at the level's offset); in one
  `Commands::ImmediateSubmit`: the image from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`, the copies, then
  `SHADER_READ_ONLY_OPTIMAL`. Logged: `the leaf: 8 levels from 128 x 128, 87380 bytes`.
- The sampler (`Resources::SamplerBuilder`): linear filtering, linear between levels, clamped to the edge.

## The pipeline and the binding table

- The picture: an image of the app's own, the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source,
  written by the ray generation shader, then blitted onto the target pixel for pixel (with `--window` the target is a
  swapchain image without storage usage; the blit converts its format).
- The set: binding 0, the picture, a storage image in `GENERAL`, for the ray generation stage; binding 1, the top
  level, for the ray generation stage; binding 2, the leaf, a combined image sampler in `SHADER_READ_ONLY_OPTIMAL`;
  bindings 3 and 4, the card's vertices and indices, storage buffers. Bindings 2 to 4 for the any-hit and the
  closest-hit stages.
- The pipeline, with `RtPipelineBuilder`: the stages `camera.rgen`, `sky.rmiss`, `leaf.rchit`, `leaf.rahit`; the
  groups, in this order: 0 a general group of `camera.rgen`, 1 a general group of `sky.rmiss`, 2 **a triangle hit group
  of `leaf.rchit` as its closest hit and `leaf.rahit` as its any hit**; recursion depth 1; the set's layout.
- The binding table, laid out by hand (the framework's own comes in Lesson 123), from the device's
  `VkPhysicalDeviceRayTracingPipelinePropertiesKHR`: the stride is the handle size rounded up to the handle alignment;
  each region holds one record and is the stride rounded up to the base alignment long; ray generation first (its
  size and stride that length), then miss (group 1), then hit (group 2), each region's stride and size the stride. The
  buffer: host visible, usages shader binding table and shader device address, the base alignment larger than the
  table, and the table placed at the first address in it that is a multiple of the base alignment. The callable region
  is empty, all zeros. Logged: `the binding table: 96 bytes, the miss record at 32, the hit record at 64` (the numbers
  are this GPU's).
- One frame, one command buffer: the picture from `UNDEFINED` to `GENERAL`; the pipeline and the set at the ray
  tracing bind point; `vkCmdTraceRaysKHR` over the target's width and height; the picture to `TRANSFER_SRC_OPTIMAL`;
  the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit; the target to its final layout; one `Submit`.

## The shaders

They share these declarations, the contract with the app's set and with one another, and these constants, which the
checks depend on:

```glsl
// camera.rgen
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(location = 0) rayPayloadEXT vec3 colour;          // the light the ray brings back
const vec3  kEye     = vec3(0.0, 0.0, 0.0);
const float kTanHalf = 0.40;                              // the tangent of half the angle of view, top to bottom

// sky.rmiss
layout(location = 0) rayPayloadInEXT vec3 colour;
const vec3 kHorizon = vec3(0.70, 0.78, 0.86);
const vec3 kZenith  = vec3(0.16, 0.34, 0.72);

// leaf.rahit
layout(set = 0, binding = 2) uniform sampler2D leaf;
layout(set = 0, binding = 3, std430) readonly buffer Vertices { float vertices[]; };   // 8 floats a vertex
layout(set = 0, binding = 4, std430) readonly buffer Indices { uint indices[]; };      // 3 a triangle
hitAttributeEXT vec2 bary;                                // the weights of the triangle's corners 1 and 2
const float kTanHalf       = 0.40;                        // the camera's
const float kTexelsPerUnit = 256.0;                       // 128 texels across a card 0.5 wide

// leaf.rchit
layout(set = 0, binding = 2) uniform sampler2D leaf;
layout(set = 0, binding = 3, std430) readonly buffer Vertices { float vertices[]; };
layout(set = 0, binding = 4, std430) readonly buffer Indices { uint indices[]; };
layout(location = 0) rayPayloadInEXT vec3 colour;
hitAttributeEXT vec2 bary;
const float kTanHalf       = 0.40;
const float kTexelsPerUnit = 256.0;
```

- `camera.rgen`: for launch (x, y) of a launch of width w and height h, `screen = ((x + 0.5) / w, (y + 0.5) / h) * 2
  - 1`; `direction = normalize((screen.x (w / h) kTanHalf, -screen.y kTanHalf, -1))`. Set `colour` to 0; trace from
  `kEye`, flags **`gl_RayFlagsNoneEXT`**, cull mask 0xFF, record offset 0, record stride 1, miss index 0, least distance
  0.001, greatest 100, payload location 0. Store each channel of `colour` encoded with the sRGB curve: clamped to 0 to
  1, then `12.92 l` up to 0.0031308 and `1.055 l^(1/2.4) - 0.055` above; alpha 1.
- `sky.rmiss`: `up = clamp(2 normalize(gl_WorldRayDirectionEXT).y + 0.4, 0, 1)`; the colour is
  `mix(kHorizon, kZenith, up)`.
- Both hit shaders work out the same two things for the triangle the ray crosses:
  - **its texture coordinate**: corner k (0, 1, 2) of triangle `gl_PrimitiveID` is vertex
    `indices[3 gl_PrimitiveID + k]`, whose uv is `vertices[8 index + 6]` and `vertices[8 index + 7]`; the coordinate
    at the point crossed is `uv0 (1 - bary.x - bary.y) + uv1 bary.x + uv2 bary.y`;
  - **its level**: `pixel = 2 kTanHalf / gl_LaunchSizeEXT.y`, the angle one pixel covers;
    `level = log2(gl_HitTEXT pixel kTexelsPerUnit)`, from the texels one pixel covers at the distance of the point
    crossed (every card faces the camera nearly enough to leave its slant out).
- `leaf.rahit`: where `textureLod(leaf, coordinate, level).a` is below 0.5, `ignoreIntersectionEXT`; otherwise
  nothing, and the candidate is a hit.
- `leaf.rchit`: `colour = textureLod(leaf, coordinate, level).rgb`.

## Options

None of its own: the standard ones (`--width`, `--height`, `--frames` and the rest). Try `--width 1280 --height 720`.
The checks run at 640 x 360 (`--width 640 --height 360`, the spec's `args` line).

## The checks (`expected.spec`)

Stage 3, `Shaders/leaf.rahit`: **The any hit ignores the clear texels**, **And never ends the ray**, and **The level is
worked out by hand: the power of two of texels a pixel**.

Stage 5, the picture, at 640 x 360:

- Through the near card's clear corner, the sky
- Through another card's clear corner, the leaf behind it
- A leaf's middle, from its own texel
- The near leaf, magnified smoothly
- A far leaf, read from a coarse level: no shimmer
- A far leaf is there

Stage 4 catches what changes no pixel here: the card's buffers without storage usage, the set's bindings without the
any-hit stage, the leaf in a layout other than the one its descriptor names, the leaf's image without sampled usage,
and the hit group's two shaders the other way round.

Three choices no check can see here, measured: the sampler taking the nearest level in place of a blend of two, the
any hit reading the alpha at level 0 while the closest hit reads the level worked out, and each card turned about the
vertical before its spin. Do as above.

## Running it

```
RunApps.bat 121a
```
