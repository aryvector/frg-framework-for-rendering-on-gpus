# App 58a: the brightest star

Lesson 58, reductions and prefix sums. The app makes a night sky on the CPU, finds its brightest pixel on the GPU with a
parallel max reduction, draws a gold ring round it, and checks the GPU's answer against the CPU's own. It also uses two
older lessons: [55](../../lessons/55-compute-pipelines.html) (the groups for a sky that is not a multiple of the group,
checked against the device's limits) and [53](../../lessons/53-testing-checking-results.html) (the GPU's result read back
and compared exactly with a reference written apart from it, the verdict drawn). The barriers between its commands are
[Lesson 26](../../lessons/26-images-and-layouts.html)'s.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Starfinder>(argc, argv)`.
- `Source/Starfinder.hpp` and `Source/Starfinder.cpp`: the class `Apps::Starfinder`, derived from
  `FRG::Framework::App`: its options, its Setup, the CPU's sky and reference, the check, and its frames.
- `Source/Shaders/brightest.comp` (the reduction) and `Source/Shaders/sky.comp` (the paint).

## What it draws

- The **target**: the framework's, 512 x 512 by default, `R8G8B8A8_UNORM`. Every frame it starts in `UNDEFINED`, and
  the app leaves it in `frame.Target().FinalLayout()`.
- The **frame**: the whole target cleared to the verdict's colour, stored as it is: `4C566A` (grey) before any check,
  `2E9E5B` (green) when the GPU's answer is the CPU's, `D62828` (red) when it is not.
- The **picture**: an image of the app's own, 484 x 484, `R8G8B8A8_UNORM`, usage storage and transfer source, written
  by the paint shader and blitted onto the target at `((width - 484) / 2, (height - 484) / 2)`, (14, 14) by default, at
  its own size, with `VK_FILTER_NEAREST`.
- The **sky**: 484 x 484 brightness values, 0 to 16383, one `uint32_t` a pixel, row after row (index `y * 484 + x`),
  made on the CPU in this order:
  1. The Milky Way: pixel (x, y) is `(150 - d) * 6` where `d = |x + y - 483|` is below 150, else 0.
  2. `--stars` random stars (1200), from `Common::CpuRandom` seeded with `--seed` (58): for each, `x = Below(484)`,
     `y = Below(484)`, `u = Below(1000)`, in that order, and the peak `400 + u * u * u / 80000` (at most 12862).
  3. The decoy: peak 15000 at (97, 352). Then the brightest: peak 16383 at (482, 141), in the last column of groups.
  A star of peak P sets each pixel at (dx, dy) from its centre with `dx² + dy² <= 9` to the larger of what it holds and
  `P * 4 / (4 + 3 * (dx² + dy²))`, in whole numbers.
- The **colour** of a pixel of brightness v: `t = sqrt(v / 16383)`; from `0B1026` (night) to `4A6FA5` (glow) as t goes
  from 0 to 0.5, from there to white at 0.85, from there to `FFE6B3` (warm) at 1, mixed as stored numbers.
- The **ring**: every pixel whose distance from the pixel the result names is from 10 to 13 is `FFC300` (gold).

## The reduction

- The **key** of a pixel: `(brightness << 18) | index`. Brightness fits 14 bits and the index 18 (484 x 484 = 234256 <
  262144), so the largest key is the brightest pixel, and its low 18 bits say where it is.
- `Source/Shaders/brightest.comp`: local size 16 x 16. Set 0, binding 0: the sky, a `readonly` std430 storage buffer
  of `uint`; binding 1: the result, one `uint key`. Each invocation's key goes into a `shared` array of 256; a tree in
  shared memory (strides 128, 64 ... 1) leaves the group's largest key in entry 0, a `barrier()` after the writes and
  after every step; invocation 0 then raises the result with `atomicMax`. An invocation past the sky's edge has no
  pixel: it brings the key 0 and still reaches every barrier.
- `Source/Shaders/sky.comp`: local size 16 x 16, the same set; binding 2: the picture, `rgba8`, `writeonly image2D`. One
  invocation a pixel: the colour, then the ring round the pixel `key & 0x3FFFF` names.
- The C++ side: the sky in a `HostBuffer` (storage usage). The result in a `HostBuffer` of one `uint32_t`, usage
  storage and transfer destination, made holding `0xFFFFFFFF` (a key no pixel has, which no atomic max can lower, so a
  frame that forgets to clear it shows). The groups: `Pipelines::DispatchFor` of 484 x 484 for 16 x 16 (31 x 31), checked
  with `ValidateDispatch` and the shared array with `SharedMemoryFits` against `QueryComputeLimits`, before anything is
  recorded (Lesson 55).
- One frame: the result cleared to 0 (`vkCmdFillBuffer`); a barrier from the clear to the shaders; the reduction; a
  barrier from its writes to the paint shader's reads, and one to the host's read (`RecordHostReadBarrier`); the picture
  from `UNDEFINED` to `GENERAL`, the paint, the picture to `TRANSFER_SRC_OPTIMAL`; the target to
  `TRANSFER_DST_OPTIMAL`, cleared to the verdict, a barrier, the blit, the target to its final layout; one `Submit`.
- The **check**: the CPU finds the largest key itself, by a plain loop over every pixel, when it makes the sky. Frame k,
  from 1, before it records anything, reads the key frame k - 1 left in the result (the framework has waited for that
  frame's fence; `Invalidate`, then the mapping), compares it with the CPU's with `==`, logs both, and keeps the
  verdict. Frame 0 shows grey: nothing has been checked yet.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed N` | the random seed of the stars | 58 |
| `--stars N` | how many random stars, besides the two placed by hand | 1200 |

The checks run with the defaults, and with `--frames 2` (the spec's `args` line): frame 1 checks frame 0's answer, and
its capture shows the verdict. Try another `--seed`: the two placed stars stay where they are, the rest move.

## The checks (`expected.spec`)

Stage 3, the reduction's shader: **The tree's steps wait for each other**.

Stage 5, the picture of frame 1, at the default size and options:

- The ring is round the brightest star
- No ring round the next brightest
- The last column of groups is covered
- The GPU's brightest is the CPU's

Stage 4 is where a barrier left out shows, when the validation layer sees it: `RunApps` runs the app with validation and
synchronization validation on, and fails on any error. Three mistakes pass every stage on the course's GPU, measured
with validation layer 1.4.357 (Lesson 58's page, Step 7): the tree's barrier inside its `if` (undefined behaviour this
GPU runs right), no barrier between the reduction and the paint shader (the layer reported nothing), and no barrier to
the host's read (the layer reported nothing, and the key was right after the fence here; Lesson 16, Step 4: it is
needed on every GPU, coherent memory or not). Write all three right anyway, and check them by reading.

## Running it

```
RunApps.bat 58a
```
