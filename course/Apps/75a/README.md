# App 75a: an orrery

Lesson 75, buffer device address. A sun, a planet, its moon, the moon's moon and one more: each body orbits the one
before it, and each leaves a fading trail of where it has been. The chain is a **linked list** in one buffer: each
body's node holds the **address** of the next body's node, and the nodes do not sit in the buffer in the chain's order.
The vertex shaders find each body by following those addresses from the first, whose address is **pushed**: the app
draws with no descriptor set at all. It also uses two older lessons:
[21](../../lessons/21-pipeline-builder.html) (a pipeline's push-constant range: the address and the time reach the
shaders as push constants) and [45](../../lessons/45-multisampling-and-resolve.html) (four samples a pixel, resolved
into the target, so the bodies' edges are smooth).

## Files

Write these in `Apps/75a/Source/`: `main.cpp`, which only runs the app (`FRG::Framework::Run` of `Apps::Orrery`);
`Orrery.hpp` and `Orrery.cpp`, the class `Orrery` in `namespace Apps`, derived from `FRG::Framework::App`; and the three
shaders `Shaders/orrery.vert`, `Shaders/trail.vert` and `Shaders/orrery.frag`.

## What it draws

- The **sky**: the target (512 x 512 by default) cleared to `0A0E1F`.
- The **trails**: for each body but the sun, a line strip of `--trail` points (720 by default): point j is where the
  body was j frames ago, its colour mixed with the sky's by j / trail (all colours as 8-bit values, mixed as numbers).
- The **bodies**, over the trails: each a disc of 48 triangles round its centre, in its own colour, the sun first and
  each body after it drawn over the one before.

## The chain

Time t is the frame's index (frame 0 is time 0). Body k's centre is body k - 1's plus `orbit` pixels at the angle
`phase + speed x t` (x to the right, y down, angles in radians); the sun's centre is the target's middle.

| Body | Slot | Orbit | Radius | Phase | Speed (a frame) | Colour |
|---|---|---|---|---|---|---|
| the sun | 5 | 0 | 34 | 0 | 0 | `FFC94A` |
| the planet | 2 | 150 | 18 | 0.4 | 0.011 | `4FA3FF` |
| its moon | 7 | 58 | 10 | 2.0 | -0.047 | `E5E9F0` |
| the moon's moon | 0 | 24 | 6 | 4.0 | 0.13 | `FF6B6B` |
| the last | 3 | 11 | 3 | 1.0 | -0.29 | `A3E635` |

- The **pool**: 8 nodes of 32 bytes, in one buffer 15 bytes larger than that, host-visible, with the usages
  `STORAGE_BUFFER` and `SHADER_DEVICE_ADDRESS`. The pool starts at the buffer's first address that is a multiple of
  16: the shaders' references declare 16, their load of `phase` is marked `Aligned 16`, and the address must be as
  aligned as that (`VUID-RuntimeSpirv-PhysicalStorageBuffer64-06315`); Vulkan does not promise it of the buffer's own
  address. The pool's address: the buffer's address plus 15, divided by 16, times 16; the nodes are written at that
  address less the buffer's. A node, as the shaders read it (`std430`): `next` (the address of the next body's node, 8
  bytes; 0 for the last body), then the floats `orbit`, `size` (the radius), `phase`, `speed`, then `colour` (a `uint`,
  the bytes red, green, blue, 255, red the lowest, as `unpackUnorm4x8` reads them), then an unused `uint`. Body k sits
  at its slot: byte 32 x slot of the pool. Slots no body uses are zero.
- The **head** is the sun's node: the pool's address plus 5 x 32.

## The shaders and the app

- `Source/Shaders/orrery.vert`: the bodies, one draw of 5 instances of 144 vertices, no vertex input. Instance k starts
  at the head and follows `next` k times, adding each body's orbit offset to the centre as it goes; it stops at a
  `next` of 0, and after 8 nodes at most. Vertex v is corner v % 3 of triangle v / 3 of the disc: the centre, then the
  rim at angles 2 pi x (v / 3) / 48 and 2 pi x (v / 3 + 1) / 48. It hands the fragment shader the body's node
  **address**, as a `flat uvec2`, and a fade of 0.
- `Source/Shaders/trail.vert`: the trails, one draw of `--trail` vertices and 4 instances, starting at instance 1: vertex
  j of instance k walks to body k at time t - j, and hands on body k's node address and the fade j / trail. Topology
  `LINE_STRIP`.
- `Source/Shaders/orrery.frag`: makes the address it is handed a `Node` reference again, reads the colour through it,
  and writes it mixed with the sky by the fade.
- Both vertex shaders are pushed 24 bytes: the head's address (`uint64_t`, offset 0), the target's size (`vec2`, 8),
  the time (`float`, 16) and the trail's length (`uint`, 20). Each pipeline has one push-constant range: the vertex
  stage, offset 0, 24 bytes. No pipeline has a descriptor set layout.
- The bodies' pipeline culls nothing (`CullMode::None`): the disc's triangles, their corners in the order the angles
  grow, are back faces to the builder's default, which would cull every disc.
- The device is made with the `bufferDeviceAddress` feature (`VkPhysicalDeviceVulkan12Features`) and `shaderInt64`,
  both required; the framework then makes its allocator give memory device addresses.
- Four samples a pixel: `ChooseSampleCount` for the target's format, asking for 4; a GPU that cannot give 4 is
  refused (`NotSupported`). An image of the target's size and format, 4 samples, colour-attachment and transient usage.
  One rendering a frame, cleared to the sky, drawing the trails then the bodies, resolved (average) into the target
  when it ends; the target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL` before, and to its final layout after.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--trail N` | how many frames of each body's path its trail shows | 720 |

The checks run with the defaults and `--frames 60` (the spec's `args` line): the captured frame is frame 59, time 59.
Try `--frames 400`, or `--trail 2000`.

## The checks (`expected.spec`)

Stage 3, the fragment shader:

- The fragment shader makes the body's address a reference again

Stage 5, the picture of frame 59:

- The sky is cleared
- The first body, at the pushed address, is the sun in the middle
- The planet is found by following the sun's next address, at time 59
- The moon orbits the planet
- The moon's moon orbits the moon
- The last body ends the chain
- The trails show where the bodies were
- Edges are smoothed: four samples a pixel, resolved

Stage 4 is where most mistakes of the addresses and the push constants show: RunApps runs the app with validation on,
and stops on any validation error, on a failed Setup and on a crash. Measured on the course's GPU, with validation
layer 1.4.357: without
`bufferDeviceAddress` or `shaderInt64`, the layer's errors; the pool without `SHADER_DEVICE_ADDRESS` usage, Setup
fails; a `next` that is not an address, or the head pushed where the shaders do not read it, a
crash (exit code -1073741819, an access violation);
the push-constant range missing, for the wrong stage, or too small, the layer's errors; the pipelines made for one
sample while the image has four, the layer's error. Seen by no check of `RunApps`, and to be checked by reading: the
pool's rounding up to a multiple of 16 (every such buffer here starts on a multiple of 16, so the pool is always at
the buffer's own address; with the address forced 4 bytes off, the layer's GPU-assisted validation reports the
pool not rounded, `VUID-RuntimeSpirv-PhysicalStorageBuffer64-06315`) and the walk's bound of 8 nodes.

## Running it

```
RunApps.bat 75a
```
