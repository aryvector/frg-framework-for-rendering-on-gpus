# App 77b: rows, columns and a tile

Lesson 77, bandwidth as the limit. A plaid is blurred four ways: along its rows and along its columns, each read
straight from the image and through a tile in shared memory. Each way is timed on the CPU, and the shaders count the
texels they read; the picture shows a corner of each result, how many times each texel was read, and the time. It also
uses two older lessons: [57](../../lessons/57-workgroups-and-shared-memory.html) (a tile in shared memory, its halo,
the barrier) and [48](../../lessons/48-image-types-in-use.html) (one image of four layers, a 2D view of each layer, and
the image's own view of all four).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Blur>(argc, argv)`.
- `Source/Blur.hpp` and `Source/Blur.cpp`: the class `Apps::Blur`, derived from `FRG::Framework::App`: its option,
  its Setup (the plaid, the results, the two blurs, the measuring, the picture) and its frames.
- `Source/Shaders/direct.comp`, `Source/Shaders/tiled.comp` and `Source/Shaders/show.comp`: the blur read straight,
  the blur read through a tile, and the picture.

## What it draws

- The **target**: the framework's, 512 x 512 by default, cleared to `1E222A`, left in
  `frame.Target().FinalLayout()`. The **picture**, an image of the app's own, 512 x 512, `R8G8B8A8_UNORM`, storage and
  transfer source, written by `show.comp` and blitted onto the middle of the target at its own size,
  `VK_FILTER_NEAREST` (with `--window` the target is a swapchain image, made without storage usage). A target smaller
  than 512 x 512 is refused in `Setup`.
- Four **panels**, way w at (8 + 256 (w mod 2), 8 + 256 (w / 2)): way 0 rows straight (top left), 1 columns straight
  (top right), 2 rows tiled (bottom left), 3 columns tiled (bottom right). A panel is 240 x 208: its pixel (i, j) is
  texel (384 + i, 384 + j) of layer w of the results, as it is.
- Under each panel, in the panel's own coordinates (x and y counted from its top left corner): at y 214 to 221, the
  **reads bar**, `5E81AC`, 240 pixels for 17 reads a texel, a pixel wherever x is 0 or more and below
  240 × reads a texel / 17; at y 226 to 233, the **time bar**, `EBCB8B`, 240 pixels for the slowest way, the others in
  proportion. Everything else `1E222A`.

## The plaid

1024 x 1024, `R8G8B8A8_UNORM`, sampled and transfer destination, filled once in `Setup` through a staging
`HostBuffer` with `vkCmdCopyBufferToImage` and `MakeBufferImageCopy`, then left in `SHADER_READ_ONLY_OPTIMAL`; read
through a combined image sampler, `NEAREST`, clamp to edge. Texel (x, y), with u = x mod 64 and v = y mod 64, is the
last of these that holds, as stored bytes: `141828`; `6E3C8C` when 28 ≤ v < 36; `287878` when 28 ≤ u < 36; `3C5ADC`
when v < 4; `C83C3C` when u < 4; `F0DC50` when v = 62; `FFFFFF` when u = 62. Alpha 255.

## The blurs

- Each output texel is the average of the 17 texels along its row (rows) or its column (columns), from 8 before it to
  8 after it, a coordinate past the plaid's edge taken as the edge's texel.
- The **results**: one image, 1024 x 1024, 4 layers, `R8G8B8A8_UNORM`, storage and sampled. A 2D view of each layer
  (`Resources::ImageView::Create`, layer w, one layer): way w writes layer w. The image's own view, a 2D array of all
  four, is what `show.comp` reads.
- Both blur shaders: local size 64 x 1 x 1. Set 0: binding 0 the plaid (`sampler2D`); binding 1 the layer
  (`rgba8`, `writeonly image2D`); binding 2 a std430 storage buffer of four `uint`s, the reads counters. A push
  constant of 16 bytes: an `ivec2` direction, (1, 0) for rows and (0, 1) for columns; a `uint` count (1: add your reads
  to the counter); a `uint` way. A group is 64 texels of one line: along rows, group (gx, gy) is texels (64 gx, gy) to
  (64 gx + 63, gy), 16 x 1024 groups; along columns, group (gx, gy) is texels (gx, 64 gy) to (gx, 64 gy + 63), 1024 x
  16 groups.
- `Source/Shaders/direct.comp`: each invocation fetches its 17 texels from the plaid.
- `Source/Shaders/tiled.comp`: a `shared vec4` tile of 80 entries, entry i the texel i − 8 along the line from the
  group's first. Invocation k fills entries k and k + 64 (below 80): each of the 80 once. Then `barrier()`. Then each
  averages entries k to k + 16. Every invocation reaches the barrier. Before the pipeline is made, the tile's 1280
  bytes (80 `vec4`s of 16 bytes) are checked with `Pipelines::SharedMemoryFits` against `QueryComputeLimits`; a tile
  that does not fit fails `Setup`.
- Each shader counts its own `texelFetch`es and, when the push's count is 1, adds them with `atomicAdd` to counter
  `way`.
- Before the ways: the counters filled with 0, a barrier to the shaders, all four layers from `UNDEFINED` to
  `GENERAL`. Each way: one run with count 1, not timed; then `--runs` runs with count 0, each one
  `Commands::ImmediateSubmit` timed with `std::chrono::steady_clock`, the median kept. A run: the pipeline, the way's
  set, the push, the dispatch, a barrier from the shader's storage writes to the host's reads. Then the counters
  `Invalidate`d and read (reads a texel: a counter over 1024 × 1024), and the four layers to
  `SHADER_READ_ONLY_OPTIMAL`.
- The report: a std430 storage buffer from `HostBuffer`, four `float` reads bars then four `float` time bars, in
  pixels.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--runs N` | timed runs of each way (the median is drawn); 0 is refused | 5 |

## The checks (`expected.spec`)

Stage 3, `tiled.comp`: **The tile is filled before it is read**.

Stage 5, the picture:

- Along the rows, a stripe across stays sharp
- Along the rows, a stripe down is spread over 17 texels
- Along the columns, a stripe down stays sharp
- Along the columns, a stripe across is spread over 17 texels
- Through the tile, each texel averages its own 17
- The rows' tile brings in the 8 texels before its group
- The rows' tile brings in the 8 texels after its group
- Through the tile, the columns average their own 17
- The columns' tile brings in the 8 texels before its group
- The columns' tile brings in the 8 texels after its group
- Read straight, each texel is read 17 times
- Through the tile, each texel is read 1.25 times
- Through the tile, no more than 1.25 times

No check reads a time: times change from run to run and from machine to machine. Read them in the time bars and in
the log, `Output/RunApps/Blur.log`: for each way, "... reads, ... reads a texel; median of the runs ... ms".

## Running it

```
RunApps.bat 77b
```
