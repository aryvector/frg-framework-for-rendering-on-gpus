# App 95a: a table of marbles, shaded from their ids

Lesson 95, the visibility buffer. Thirteen marbles stand on a wooden table. The first pass draws every triangle of
the scene and writes only one number a pixel: which triangle of which object covers it. The second pass covers the
screen with one triangle and, for each pixel, rebuilds everything else from that number: the triangle's three corners,
where the pixel lies among them, the object's texture, the light. Last, it draws a dark outline round every object,
which only the numbers can tell it where to put. It also uses two older lessons:
[90](../../lessons/90-mesh-and-task-shaders.html) (a mesh shader draws the scene, one workgroup a meshlet, and writes
each triangle's number itself, since nothing counts a mesh shader's triangles for it) and
[42](../../lessons/42-the-bindless-table.html) (every texture in one table, each object's material a place in it:
the binding's four flags, the device's features, a set whose size is chosen when it is made).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Marbles>(argc, argv)`.
- `Source/Marbles.hpp` and `Source/Marbles.cpp`: the class `Apps::Marbles`, derived from `FRG::Framework::App`: its
  Setup (the ids and their set, the materials and their table, the scene's four buffers, the two pipelines) and its
  frame.
- `Source/Shaders/scene.mesh` and `Source/Shaders/vis.frag`: the first pass.
- `Source/Shaders/fullscreen.vert` and `Source/Shaders/resolve.frag`: the second pass. Stage 3 checks
  `resolve.frag`, by this path.

## What it draws

The framework's target, 512 x 512 by default. Where no object is, the night: (0.055, 0.065, 0.110). The camera:
`Common::Perspective` of 40 degrees, the target's aspect, near 0.5, far 40, times `Common::LookAt` from (0, 6, 8) to
(0, 0.3, 0.1). `Common::Perspective` takes its angle in radians, and so does `glm::rotate`: `glm::radians` turns
degrees into them.

## The scene

Two meshes, in one pair of buffers:

- the table: `Common::MakePlane(11.f, 1u)`, 4 vertices and 2 triangles;
- one sphere, which every marble is drawn from: `Common::MakeSphere(1.f, 15u, 8u)`, 144 vertices and 210 triangles.

The **vertices**: the table's, then the sphere's, as `Common::Vertex3D` (32 bytes: position, normal, texture
coordinate). The **indices**: the table's 6, then the sphere's, each plus 4, so that every index is a place in the
vertices. Triangle t of the buffers is the indices 3t, 3t + 1 and 3t + 2: triangles 0 and 1 are the table, 2 to 211
the sphere. Both are storage buffers (`Resources::HostBuffer`): shaders read them, and no pipeline has a vertex
input.

The **objects**: the table first, then the thirteen marbles in the order below, 14 in all. An object is 80 bytes, as
the shaders read it (std430): a `mat4`, its `model`, which takes its mesh's points to the world; a `uint`, its
`material`, the place of its texture in the table of textures; a `float`, `uvScale`, how many times the texture
repeats across the mesh; and two `uint` of padding.

- The table: the identity matrix, material 0, `uvScale` 5.5.
- A marble: `uvScale` 1, its material from the list, and the matrix: translate to (x, radius, z), rotate by `turn`
  degrees about y, rotate by `tilt` degrees about x, scale by its radius (in that order of calls to
  `glm::translate`, `glm::rotate`, `glm::rotate`, `glm::scale`).

The marbles are given: copy this into `Marbles.cpp` (it needs `<array>`).

```cpp
/// One marble on the table: where it stands, how big it is, its material, and how it is turned.
struct Marble final
{
    float    x, z, radius;
    uint32_t material;   ///< 1 to 5
    float    tilt, turn; ///< degrees about x, then about y
};
constexpr std::array<Marble, 13> kMarbles{{
    {-1.70f, 2.30f, 0.66f, 4u, 35.f, 20.f},   {0.10f, 2.50f, 0.58f, 5u, -40.f, 75.f},  {1.90f, 2.20f, 0.74f, 1u, 25.f, 140.f},
    {1.55f, 1.05f, 0.40f, 2u, 60.f, 10.f},    {-2.80f, 0.50f, 0.56f, 5u, 20.f, 200.f}, {-1.20f, 0.30f, 0.70f, 3u, -30.f, 300.f},
    {0.45f, 0.20f, 0.52f, 1u, 50.f, 40.f},    {2.95f, 0.30f, 0.62f, 2u, -20.f, 110.f}, {-2.40f, -1.60f, 0.62f, 1u, 30.f, 250.f},
    {-0.70f, -1.90f, 0.50f, 2u, -50.f, 15.f}, {0.90f, -1.60f, 0.66f, 3u, 40.f, 170.f}, {2.60f, -1.80f, 0.54f, 4u, -25.f, 330.f},
    {0.20f, -3.40f, 0.60f, 5u, -150.f, 0.f},
}};
```

The **meshlets**: each object's triangles, in order, cut into runs of 32 at most. A meshlet is 16 bytes: four `uint`,
its `object`, its `firstTriangle` (a triangle of the buffers), its `triangleCount`, and padding. The table is one
meshlet of 2 triangles; a marble is 7, six of 32 and one of 18: 92 meshlets in all. Log, at Info:
`14 objects, 212 triangles in the buffers, 92 meshlets` (the numbers counted, not written).

## The first pass

Into two targets of the target's size: the **ids**, `R32_UINT`, cleared to 0 and stored; and a depth target,
`D32_SFLOAT`, cleared to 1.0. Depth test `LESS`, depth written; back faces culled, front faces counter-clockwise.

- `scene.mesh`: one workgroup draws one meshlet, `meshlets[gl_WorkGroupID.x]`; the draw launches 92 workgroups,
  92 x 1 x 1, with `vkCmdDrawMeshTasksEXT` (from the framework's `Functions()`). A workgroup is one invocation, and
  writes at most 96 vertices and 32 triangles: three vertices of its own for each triangle, read from the vertices
  through the indices, each at `viewProjection * model * position`. It tells `SetMeshOutputsEXT` what it writes:
  three times the meshlet's count of triangles as vertices, and its count of triangles. And for each triangle it writes
  `gl_PrimitiveID`: the object in the upper 24 bits, the triangle of the buffers in the lower 8.
- `vis.frag`: out, a `uint` at location 0: `gl_PrimitiveID` plus 1. 0 stays "nothing here".
- Its declarations, the same four buffers in set 0, are a contract with the set `Marbles.cpp` writes:

```glsl
struct Vertex  { float px, py, pz, nx, ny, nz, u, v; };
struct Object  { mat4 model; uint material; float uvScale; uint pad0; uint pad1; };
struct Meshlet { uint object; uint firstTriangle; uint triangleCount; uint pad; };

layout(std430, set = 0, binding = 0) readonly buffer Vertices { Vertex vertices[]; };
layout(std430, set = 0, binding = 1) readonly buffer Indices  { uint indices[]; };
layout(std430, set = 0, binding = 2) readonly buffer Objects  { Object objects[]; };
layout(std430, set = 0, binding = 3) readonly buffer Meshlets { Meshlet meshlets[]; };

layout(push_constant) uniform Camera { mat4 viewProjection; } camera;
```

  A `Vertex` is eight floats, not two `vec3` and a `vec2`: in std430 a `vec3` is aligned to 16 bytes, and the
  struct would be 48 bytes where `Common::Vertex3D` is 32.
- The device: `GraphicsOperations`; the extension `VK_EXT_mesh_shader` with its feature `meshShader`; the feature
  `geometryShader`, which `gl_PrimitiveID` in a fragment shader needs, with a mesh shader too; and Vulkan 1.3's
  `maintenance4` if `MeshShading::NeedsMaintenance4` says the mesh shader's SPIR-V needs it, so the mesh shader is
  compiled (`Shaders::LoadShaderCode`) before the device is made.
- Before the pipeline is made: `MeshShading::ValidateMeshStages` of a mesh and a fragment stage (a problem fails
  `Setup`); `vkCmdDrawMeshTasksEXT` required of `Functions()`; and the GPU's limits
  (`MeshShading::QueryMeshSupport`): 96 vertices, 32 triangles and a launch of 92 on the first axis, or `Setup`
  fails with `NotSupported`. The push constants: one `mat4`, for the stages `MeshShading::PushConstantStages` gives.
- After the pass, the hand-over: the ids from `COLOR_ATTACHMENT_OPTIMAL` to `SHADER_READ_ONLY_OPTIMAL`.

## The second pass

One rendering into the frame's target (nothing loaded, stored), one draw of 3 vertices with `fullscreen.vert`
(vertex k at clip position (-1, -1), (3, -1), (-1, 3): one triangle over the screen), no culling.

`resolve.frag`'s declarations, also a contract:

```glsl
struct Vertex { float px, py, pz, nx, ny, nz, u, v; };
struct Object { mat4 model; uint material; float uvScale; uint pad0; uint pad1; };

layout(set = 0, binding = 0) uniform usampler2D ids;
layout(std430, set = 1, binding = 0) readonly buffer Vertices { Vertex vertices[]; };
layout(std430, set = 1, binding = 1) readonly buffer Indices  { uint indices[]; };
layout(std430, set = 1, binding = 2) readonly buffer Objects  { Object objects[]; };
layout(set = 2, binding = 0) uniform sampler2D materials[];

layout(push_constant) uniform Camera { mat4 viewProjection; } camera;
```

Set 1 is the very set the first pass binds as its set 0. For each pixel:

1. The id: `texelFetch` of `ids` at the pixel's own texel (a nearest sampler). 0 is the night.
2. Otherwise the id less 1 is the object, in its upper 24 bits, and the triangle, in its lower 8. The triangle's
   three corners are read from the vertices through the indices.
3. Each corner goes through `viewProjection * model`, as in the first pass, and lands on the screen at its x and y
   over its w, times 0.5, plus 0.5, times the ids' size.
4. The pixel's three weights among the corners on the screen (`gl_FragCoord.xy` is the pixel's centre), each divided
   by its corner's w, then all three by their sum.
5. The weights times the corners' texture coordinates and normals give the pixel's own. The colour of the object's
   material there: `textureLod` of `materials[nonuniformEXT(object.material)]` at the texture coordinate times
   `uvScale`, level 0.
6. The light: `Shade` of that colour and the normal, taken to the world by the upper 3 x 3 of `model` and made of
   length 1.

```glsl
const vec3 kNight = vec3(0.055, 0.065, 0.110);            // where no object is
const vec3 kLight = normalize(vec3(-0.45, 0.80, 0.40));   // towards the light
const vec3 kHalf  = normalize(kLight + normalize(vec3(0.0, 0.59, 0.81)));   // halfway between the light and the viewer

vec3 Shade(vec3 albedo, vec3 n)
{
    const float diffuse = max(dot(n, kLight), 0.0);
    const float glint   = pow(max(dot(n, kHalf), 0.0), 60.0);
    return albedo * (0.22 + 0.78 * diffuse) + vec3(0.55) * glint;
}
```

7. The **outline**: the pixel's object against the objects of the four texels 2 to its right, 2 to its left, 2
   below and 2 above, each of those places clamped into the target. The object of an id of 0 is "none", which is
   an object like any other here. If any of the four differs, the colour is a quarter of what it was. Alpha 1.

While the app is being built, the page asks for an id shown as a colour of its own:

```glsl
vec3 IdColour(uint id)
{
    const uint h = id * 2654435761u;
    return vec3(float((h >> 8) & 255u), float((h >> 16) & 255u), float((h >> 24) & 255u)) / 255.0;
}
```

## The materials

Seven textures, 64 x 64, `R8G8B8A8_UNORM`, sampled with the builder's default sampler (linear, repeating): the
table's wood (material 0), five marbles' (1 to 5), and the missing material, squares of magenta and black, which is
what an object shows when its material was never set. They are painted by the code below, which is given: copy it
into `Marbles.cpp` (it needs `Common/Maths.hpp`, `<cmath>` and `<vector>`). Each is filled through a staging buffer
(`HostBuffer`, a copy in `Commands::ImmediateSubmit` with the framework's `SetupPool()`) and left in
`SHADER_READ_ONLY_OPTIMAL`.

```cpp
constexpr uint32_t kMaterials   = 6u;    // 0 the table's, 1 to 5 the marbles'
constexpr uint32_t kMissing     = 6u;    // the texture of a mistake: what an object with no material shows
constexpr uint32_t kTextureSize = 64u;

/// The colour of material @p material at (u, v), each from 0 to 1. Every pattern repeats from one edge to the other.
glm::vec3 MaterialColour(uint32_t material, float u, float v)
{
    const auto fract = [](float x) { return x - std::floor(x); };
    const auto wave  = [](float x) { return std::sin(2.f * Common::kPi * x); };
    switch (material)
    {
    case 0u:   // the table: boards of two woods, a dark seam between them
    {
        const float a = fract(2.f * u), b = fract(2.f * v);
        if (a < 0.04f || b < 0.04f) return {0.20f, 0.13f, 0.08f};
        return (a < 0.5f) == (b < 0.5f) ? glm::vec3{0.62f, 0.44f, 0.27f} : glm::vec3{0.47f, 0.31f, 0.19f};
    }
    case 1u:   // candy: red and white stripes, slanted
        return fract(4.f * u + 2.f * v) < 0.5f ? glm::vec3{0.90f, 0.12f, 0.16f} : glm::vec3{0.96f, 0.94f, 0.90f};
    case 2u:   // ocean: bands of three blues, waving
    {
        const float band = fract(3.f * v + 0.12f * wave(2.f * u));
        return band < 0.34f ? glm::vec3{0.08f, 0.22f, 0.62f} : band < 0.67f ? glm::vec3{0.16f, 0.62f, 0.86f} : glm::vec3{0.85f, 0.95f, 1.00f};
    }
    case 3u:   // sun: orange dots on yellow
    {
        const float a = fract(6.f * u) - 0.5f, b = fract(3.f * v) - 0.5f;
        return a * a + b * b < 0.09f ? glm::vec3{0.95f, 0.42f, 0.08f} : glm::vec3{0.98f, 0.84f, 0.22f};
    }
    case 4u:   // plum: squares of purple and pink
        return (fract(3.f * u) < 0.5f) == (fract(2.5f * v) < 0.5f) ? glm::vec3{0.46f, 0.16f, 0.62f} : glm::vec3{0.96f, 0.56f, 0.76f};
    case 5u:   // tiger: green and near-black stripes, waving
        return fract(5.f * u + 0.10f * wave(3.f * v)) < 0.5f ? glm::vec3{0.20f, 0.74f, 0.34f} : glm::vec3{0.05f, 0.10f, 0.07f};
    default:   // the missing material: squares of magenta and black
        return (fract(4.f * u) < 0.5f) == (fract(4.f * v) < 0.5f) ? glm::vec3{1.00f, 0.00f, 1.00f} : glm::vec3{0.00f, 0.00f, 0.00f};
    }
}

/// Material @p material as kTextureSize x kTextureSize texels of R8G8B8A8_UNORM, row by row from v = 0.
std::vector<uint32_t> PaintMaterial(uint32_t material)
{
    std::vector<uint32_t> texels(kTextureSize * kTextureSize);
    for (uint32_t y = 0u; y < kTextureSize; ++y)
        for (uint32_t x = 0u; x < kTextureSize; ++x)
        {
            const glm::vec3 c = MaterialColour(material, (static_cast<float>(x) + 0.5f) / kTextureSize,
                                               (static_cast<float>(y) + 0.5f) / kTextureSize);
            const auto byte = [](float value) { return static_cast<uint32_t>(value * 255.f + 0.5f); };
            texels[y * kTextureSize + x] = byte(c.r) | (byte(c.g) << 8u) | (byte(c.b) << 16u) | 0xff000000u;
        }
    return texels;
}
```

The **table**: one descriptor set of one binding, an array of 16 combined image samplers for the fragment stage,
with the flags `Descriptors::RequiredBindingFlags()` gives, in a layout made with
`VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT`, allocated with a count of 16 from a pool of its own
made with `VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT`. Why not Lesson 42's `BindlessTable` itself: its
`Create` asks whether the device was made with `DeviceBuilder::SetDescriptorIndexing`, a switch the framework's
`DeviceFeatureSet` does not set, and refuses (measured: `FeatureUnsupported`). The app makes the same set from the
same parts.

- A texture's place in the table is what a `Descriptors::BindlessIndexAllocator` of 16 places (and 1 frame in
  flight) gives: `Acquire()`. The missing material is placed first, so it has place 0; then materials 0 to 5.
- An object's `material` is the place its material was given, not the material's number.
- The device: `runtimeDescriptorArray`, `shaderSampledImageArrayNonUniformIndexing`,
  `descriptorBindingPartiallyBound`, `descriptorBindingSampledImageUpdateAfterBind`,
  `descriptorBindingUpdateUnusedWhilePending` and `descriptorBindingVariableDescriptorCount`, all of
  `VkPhysicalDeviceVulkan12Features`.
- Log, at Info: `6 materials and the missing one in a table of 16`.

## Options

None of its own: the framework's standard options only.

## The checks (`expected.spec`)

Stage 3, `resolve.frag`:

- The second pass reads the ids with texelFetch
- Nothing is sampled at a level the GPU works out

Stage 5, the picture:

- Where no object is, the night
- The first triangle of the first object is drawn
- The weights are corrected for perspective
- The 1 is taken off: the table's second triangle
- The table wears the wood, many times over
- A marble wears its own material
- A marble's pixel is rebuilt from its own triangle
- The nearer marble hides the farther
- The last meshlet is launched
- A meshlet writes only its own triangles
- An object is outlined on every side
- No outline runs along the picture's edge

Stage 4 is a check too: the run must end with code 0 and the validation layer must report nothing. That is where
these stop: no hand-over between the passes; the ids made without `SAMPLED`, or their sampler left linear; a device
without `meshShader`, `geometryShader`, `runtimeDescriptorArray` or `shaderSampledImageArrayNonUniformIndexing`, or
without `maintenance4` when the SPIR-V needs it; the table's pool without its flag; a table too small for its
textures; a texture written to another place than the one it was given; and a second pass that rebuilds a pixel whose
id is 0.

Three things no check can see on this GPU; write them as above, and check them by reading: the four flags of the
table's binding; the four features that go with them; and the textures left in `SHADER_READ_ONLY_OPTIMAL` after
their upload.

## Running it

```
RunApps.bat 95a
```
