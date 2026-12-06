# App 85a: an asteroid belt

Lesson 85, compute frustum culling. A planet with a belt of 512 rocks, seen from just above the belt. Each frame a
compute shader tests every rock's bounding sphere against the planes of the camera's volume and writes a draw command
for each rock it keeps; one `vkCmdDrawIndexedIndirectCount` draws as many as it counted; a tally along the bottom
shows the count, one pixel a rock. It also uses two older lessons:
[83](../../lessons/83-draw-indirect-and-multi-draw.html) (a pool of meshes, indexed commands that each name a mesh's
place in the pool and, by the first instance, an object, and a count of draws read from a buffer) and
[24](../../lessons/24-clipping-depth-clamp-and-the-viewport.html) (the view volume, whose inequalities are the
planes; the viewport, which gives the picture its shape; depth clamp, which draws what is nearer than the near plane).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Belt>(argc, argv)`.
- `Source/Belt.hpp` and `Source/Belt.cpp`: the class `Apps::Belt`, derived from `FRG::Framework::App`: its option, its
  Setup, its frames and its Cleanup.
- `Source/Shaders/rock.vert` and `Source/Shaders/rock.frag`: every rock, and the planet.
- `Source/Shaders/cull.comp`: the culling, one invocation a rock.
- `Source/Shaders/tally.vert` and `Source/Shaders/tally.frag`: the tally.

## The device, and what a frame draws into

- The device: a queue family that can draw and dispatch, and four features, all required: `depthClamp`,
  `multiDrawIndirect` and `drawIndirectFirstInstance` (Vulkan 1.0), `drawIndirectCount` (Vulkan 1.2).
- The **target**: the framework's, `512 x 512`; another size is refused (`InvalidArgument`). Every frame it starts in
  `UNDEFINED`, and the app leaves it in `frame.Target().FinalLayout()`. Cleared to `05070D`, stored as it is.
- The **scene's viewport** and scissor: the 512 x 480 pixels from (0, 0), depth 0 to 1. The 32 rows under it are the
  tally's.
- The **depth buffer**: `D32_SFLOAT`, 512 x 512, cleared to 1, test `LESS`, written.

## The scene (given)

- The **pool**: four meshes in one vertex buffer of `Common::Vertex3D` and one index buffer of `uint32_t`, in this
  order, each inside a sphere of radius 1. Their positions and normals are used.

  | Shape | Mesh |
  |---|---|
  | 0, a boulder | `Common::MakeSphere(1.f, 8u, 5u)` |
  | 1, a block | `Common::MakeCube(2.f / std::sqrt(3.f))` |
  | 2, a shard | `Common::MakeSphere(1.f, 4u, 2u)` |
  | 3, the planet | `Common::MakeSphere(1.f, 48u, 24u)` |

- The **objects**: a storage buffer of 513 entries of 32 bytes, `vec3 centre`, `float radius`, `vec3 colour` (as
  stored), `uint shape`. Objects 0 to 511 are the rocks; object 512 is the planet. Copy this as it is: the checks
  depend on it. `Rock` is your structure of those four members, and `kRocks` is 512.

```cpp
// Three rocks by hand, then the ring from the seed, and last the planet. Rock 0 drifts past the lens, nearer than the
// near plane; rock 1 lies across the near plane; rock 2 is a stray beyond the far plane.
std::vector<Belt::Rock> MakeBelt(uint32_t seed)
{
    constexpr std::array<uint32_t, 4> tints{0x9A8F80u, 0x7B746Du, 0xB09A7Eu, 0x66757Fu};
    std::vector<Belt::Rock> rocks;
    rocks.push_back({{4.79f, 3.076f, 21.048f}, 0.14f, Common::Colour::FromHex(0xC46A4Au).AsVec3(), 0u});
    rocks.push_back({{4.623f, 3.279f, 20.43f}, 0.22f, Common::Colour::FromHex(0x5F8FB0u).AsVec3(), 1u});
    rocks.push_back({{-46.002f, 13.64f, -12.518f}, 0.6f, Common::Colour::FromHex(0xE8E8E8u).AsVec3(), 2u});
    Common::CpuRandom random(seed);
    while (rocks.size() < kRocks)
    {
        const float    angle  = random.Range(0.f, 2.f * Common::kPi);
        const float    ring   = random.Range(13.f, 21.f);
        const float    y      = random.Range(-0.7f, 0.7f);
        const float    radius = random.Range(0.12f, 0.5f);
        const uint32_t shape  = random.Below(3u);
        const uint32_t tint   = tints[random.Below(4u)];
        rocks.push_back({{ring * std::cos(angle), y, ring * std::sin(angle)}, radius,
                         Common::Colour::FromHex(tint).AsVec3(), shape});
    }
    rocks.push_back({{0.f, 0.f, 0.f}, 7.f, Common::Colour::FromHex(0xD9A066u).AsVec3(), 3u});
    return rocks;
}
```

- The **camera**: the eye at (6, 3, 22), looking at (-9, -1.5, 2); `Common::Perspective` of 50
  degrees (it takes radians), aspect 512 / 480, near 2, far 48, times `Common::LookAt`.
- A **vertex** of object i (the draw's `gl_InstanceIndex`): `centre + radius * (Spin(i) * position)`, through the
  camera's matrix; its normal is `Spin(i) * normal`. The planet, shape 3, is not turned. Copy `Spin` as it is:

```glsl
// Every rock tumbles its own way: a turn about y, then one about x, both from its number.
mat3 Spin(uint rock)
{
    float a = 2.4 * float(rock), b = 1.7 * float(rock);
    mat3 aboutY = mat3(cos(a), 0.0, -sin(a), 0.0, 1.0, 0.0, sin(a), 0.0, cos(a));
    mat3 aboutX = mat3(1.0, 0.0, 0.0, 0.0, cos(b), sin(b), 0.0, -sin(b), cos(b));
    return aboutX * aboutY;
}
```

- A **pixel** of an object: its colour times `0.18 + 0.82 * max(dot(normal, sun), 0)`, with the sun at
  `normalize(vec3(0.5, 0.6, 0.62))` and the normal normalized. The planet's colour is first multiplied by
  `0.8 + 0.2 * sin(24 * y)`, y the mesh's own `position.y`: its bands.
- The pipeline: back faces culled, front faces counter-clockwise, **depth clamp on**.

## The culling, and what is drawn

- `Source/Shaders/cull.comp`: local size 64, one invocation a rock, 8 groups. Set 0: binding 0 the objects
  (`readonly`); binding 1 the four shapes, 16 bytes each, `uint indexCount`, `uint firstIndex`, `int vertexOffset`,
  `uint unused`: where each mesh lies in the pool (`readonly`); binding 2 the commands, 512 of
  `VkDrawIndexedIndirectCommand`, 20 bytes each (`writeonly`); binding 3 the count, one `uint`. Push constants: five
  planes, `vec4 planes[5]`.
- The **planes**: with the camera's matrix M (projection times view) and its rows r0 to r3, the five are r3 + r0,
  r3 - r0, r3 + r1, r3 - r1 and r3 - r2, each divided by the length of its xyz: the left, right, top, bottom and far
  planes, each normal pointing in. Not r2, the near plane: with depth clamp on, nothing is clipped there.
- The **test**: a rock is culled when, for any plane, `dot(plane.xyz, centre) + plane.w` is less than minus its
  radius. A rock that is kept takes a slot, what `atomicAdd` of 1 on the count returns, and writes its command there:
  its shape's `indexCount`, 1 instance, its shape's `firstIndex` and `vertexOffset`, and its own number as
  `firstInstance`. A culled rock writes nothing.
- Each frame: the count set to 0 (`vkCmdFillBuffer`); the dispatch; then one rendering: the planet by the app's own
  `vkCmdDrawIndexed`, with the planet's place in the pool and 512 as its first instance; then every kept rock by one
  `vkCmdDrawIndexedIndirectCount`: the commands from offset 0, the count from offset 0, a `maxDrawCount` of 512, a
  stride of 20.
- The **tally**, drawn last, through the whole target's viewport: a strip, the 512 x 32 pixels from (0, 480), `20242C`;
  over it a bar from (0, 488), 16 pixels high and as many pixels long as the count, `FFB000`. Its vertex shader reads
  the count from the buffer.
- At the end (`Cleanup`), the app reads the count and logs `the culling kept K of 512 rocks`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed N` | which belt: the ring's rocks come from this seed | 85 |

The checks run with the default seed, and with `--frames 2`: the picture is the second frame's, so a count that is
not set back to 0 shows. Try `--seed 7`.

## The checks (`expected.spec`)

Stage 3, the culling shader: **Each kept rock takes its slot atomically**.

Stage 5, the picture, at the default size and seed:

- The rock drifting past the lens is drawn
- A rock across the near plane is drawn whole
- A rock half below the picture is still drawn
- Each command draws its own rock
- A block is drawn from the block's place in the pool
- The picture has the viewport's shape
- The planet hides the rocks behind it
- The tally counts all 236 rocks
- The tally counts no more than 236

Stage 4 is where a barrier left out, a feature not asked for or a wrong stride shows, when the validation layer sees
it: `RunApps` runs the app with validation and synchronization validation on, and stops on any error. Lesson 85's
page, Step 7, lists every mistake measured, and the ones no check can see.

## Running it

```
RunApps.bat 85a
```

Five stages: your framework builds, the app builds, the shader's check, the run (validation on, no error), the
picture's checks. The capture is `Apps/85a/Output/RunApps/capture.png`; the log beside it has the line of what was
kept.
