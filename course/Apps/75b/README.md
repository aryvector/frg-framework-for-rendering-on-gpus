# App 75b: particle soup

Lesson 75, buffer device address. 64 strands of 64 particles swim round a bowl: each strand's head follows a looping
path, and every other particle follows the one ahead of it. All the particles live in **one buffer**: two arrays of
positions and one of colours. A compute shader moves them, reading one array of positions and writing the other, each
through an **address** it is pushed; the vertex shader reads the positions and the colours through **two addresses into
the same buffer**. No descriptor set anywhere. It also uses two older lessons:
[23](../../lessons/23-lines-points-and-polygon-mode.html) (points: a point list, `gl_PointSize`, the `largePoints`
feature, and `gl_PointCoord` to make each point round) and [37](../../lessons/37-frame-pacing.html) (a ring:
`FrameRing` picks which array of positions a frame reads and which it writes).

## Files

Write these in `Apps/75b/Source/`: `main.cpp`, which only runs the app (`FRG::Framework::Run` of `Apps::Soup`);
`Soup.hpp` and `Soup.cpp`, the class `Soup` in `namespace Apps`, derived from `FRG::Framework::App`; and the three
shaders `Shaders/soup.comp`, `Shaders/soup.vert` and `Shaders/soup.frag`.

## What it draws

- The **bowl**: the target (512 x 512 by default) cleared to `10242A`.
- The **particles**: one point each, at the positions of the frame's time, round (a fragment whose `gl_PointCoord` is
  more than 0.5 from (0.5, 0.5) is discarded), opaque. A head is 9 pixels across, any other particle 4. Vertex v draws
  particle `(v % 64) x 64 + 63 - v / 64`: every strand's last particle first and the heads last, so that no body covers
  a head.

## The soup

- Particle i = 64 s + j is particle j of strand s; j = 0 is the head.
- Strand s's head at time t, with a = 2 pi s / 64: x = 256 + 170 cos(a + 0.021 t) + 50 cos(3a - 0.053 t), y = 256 +
  170 sin(a + 0.021 t) + 50 sin(3a - 0.053 t) (pixels, y down, in `float`).
- At time 0 every particle of a strand is at its head. From time t to t + 1, the head goes to its place at t + 1, and
  every other particle i goes `--follow` of the way (0.5 by default) from where it was at t towards where particle
  i - 1 was at t: `mix(p[i], p[i - 1], follow)`, both read from time t.
- Colours, as `vec4`s of numbers from 0 to 1 (each colour's 8-bit values over 255, then multiplied): strand s has colour s % 8 of
  `FF5D73`, `FFB347`, `F9F871`, `7CE38B`, `4CC9F0`, `7B8CFF`, `C77DFF`, `FF8FD8`; particle j is that colour times
  1 - 0.75 j / 63, alpha 1.
- The **buffer**: 131072 bytes and 15 more, host-visible, usages `STORAGE_BUFFER` and `SHADER_DEVICE_ADDRESS`. The
  soup, 131072 bytes, starts at the buffer's first address that is a multiple of 16: the shaders' references declare
  16, an address must be as aligned as each load's and store's `Aligned` operand says
  (`VUID-RuntimeSpirv-PhysicalStorageBuffer64-06315`), and Vulkan does not promise 16 of the buffer's own address. The
  soup's address: the buffer's address plus 15, divided by 16, times 16. From the soup's start, bytes 0 to 32767: positions 0 (4096 `vec2`s); 32768 to 65535: positions 1; 65536 on:
  the colours (4096 `vec4`s). The CPU writes the time-0 positions into positions 0 and the colours, once, in Setup,
  at the soup's offset in the buffer. Three addresses: the soup's, plus 32768, plus 65536.

## The shaders and the app

- `Source/Shaders/soup.comp`: local size 64, one invocation a particle, 64 groups (`Pipelines::DispatchFor`). Pushed
  24 bytes: the address of the positions it reads (`uint64_t`, offset 0), of the positions it writes (8), the time it
  writes (`float`, 16) and the follow (20). It casts each address to a reference to an array of `vec2`.
- `Source/Shaders/soup.vert` and `Source/Shaders/soup.frag`: a point list, no vertex input, 4096 vertices. Pushed 24
  bytes: the positions' address (offset 0), the colours' address (8), the target's size (`vec2`, 16). The vertex
  shader writes `gl_PointSize`.
- The device is made with `ComputeOperations()` and the features `bufferDeviceAddress`
  (`VkPhysicalDeviceVulkan12Features`), `shaderInt64` and `largePoints`, all required.
- The **ring**: a `Presentation::FrameRing` of 2. Frame f reads positions `SlotFor(f)` and writes positions
  `SlotFor(f + 1)`, the positions of time f + 1, and draws the positions it wrote.
- One frame: the compute pipeline, its push, the dispatch; a barrier from the compute shader's storage writes to the
  vertex shader's storage reads; the target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL`; one rendering, cleared to
  the bowl, drawing the 4096 points; the target to its final layout; one `Submit`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--follow F` | how far each particle goes, each frame, towards the one ahead of it; above 0 and at most 1, or Setup stops with `InvalidArgument` | 0.5 |

The checks run with the defaults and `--frames 150` (the spec's `args` line): the captured frame is frame 149, showing
time 150. Try `--follow 0.2` for long strands, or `--frames 600`.

## The checks (`expected.spec`)

Stage 3, the compute shader:

- The positions' addresses are numbers, made references

Stage 5, the picture of frame 149:

- The bowl is cleared
- A head is where its path is at time 150
- A head is 9 pixels across
- A head is round: the corners of its square are left out
- Each particle's colour comes through the colours' address
- Each particle follows the one ahead as it was the frame before
- The points drawn are the positions this frame wrote

Stage 4 is where a point list without `gl_PointSize` shows (validation layer 1.4.357's error, at the pipeline), and the soup made
without `SHADER_DEVICE_ADDRESS` usage (Setup fails). Seen by no check of `RunApps` on the course's GPU, and to be checked by reading:
the barrier between the compute shader's writes and the vertex shader's reads (left out, the layer reported nothing,
synchronization validation on with its shader-access setting, and the picture was right; why, the run does not show), the `largePoints`
feature (this GPU draws points of size 9 without it), and the soup's rounding up to a multiple of 16 (this GPU starts
every such buffer on a multiple of 64, so the soup is always at the buffer's own address here; with the address forced
4 bytes off, the layer's GPU-assisted validation reports the soup not rounded,
`VUID-RuntimeSpirv-PhysicalStorageBuffer64-06315`).

## Running it

```
RunApps.bat 75b
```
