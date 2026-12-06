# App 77a: one gradient, three formats

Lesson 77, bandwidth as the limit. One gradient is stored three ways: as four 32-bit floats a texel (16 bytes), as
four 8-bit values (4 bytes), and compressed as BC1 (8 bytes a block of 4 x 4 texels: half a byte a texel). A compute
shader reads each image whole, again and again, and the CPU times it; a second shader draws what each format gave back,
what it lost, its bytes and its time. It also uses two older lessons:
[49](../../lessons/49-formats-and-their-rules.html) (what a texel's bytes mean: 8-bit values rounded from floats) and
[51](../../lessons/51-compressed-formats.html) (BC1 blocks packed on the CPU, and sizes counted in blocks).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Gradients>(argc, argv)`.
- `Source/Gradients.hpp` and `Source/Gradients.cpp`: the class `Apps::Gradients`, derived from
  `FRG::Framework::App`: its option, its Setup (the sources, the read, the measuring, the picture) and its frames.
- `Source/Shaders/read.comp` and `Source/Shaders/show.comp`: the timed read, and the picture.

## What it draws

- The **target**: the framework's, 512 x 512 by default, cleared to `1E222A` and left in
  `frame.Target().FinalLayout()`. The **picture**, an image of the app's own, 512 x 512, `R8G8B8A8_UNORM`, storage and
  transfer source, written by `show.comp` and blitted onto the middle of the target at its own size,
  `VK_FILTER_NEAREST`. Why not write the target: with `--window` it is a swapchain image, `B8G8R8A8_UNORM`, made
  without storage usage; the blit converts. A target smaller than 512 x 512 is refused in `Setup`.
- Three **rows**, one a format, from the top: `R32G32B32A32_SFLOAT`, `R8G8B8A8_UNORM`, `BC1_RGB_UNORM_BLOCK`. Row k
  starts at y = 16 + 168 k. In each row:
  - at x 16 to 271, y 0 to 127 of the row, the **whole gradient** as that format gives it back: picture pixel
    (16 + i, row + j) is texel (8 i + 4, 16 j + 8);
  - at x 288 to 495, the **loss**, four times larger: picture pixel (288 + i, row + j) is texel
    (1000 + i / 4, 600 + j / 4), drawn as 0.5 + 16 × (this format's value − the `R32G32B32A32_SFLOAT` value), each
    channel, clamped to 0 to 1: grey where nothing was lost;
  - at x 16 to 31, y 136 to 155, the **check's tile**: `A3BE8C` when every sum of the timed read was right, `BF616A`
    when one was not, `4C566A` when nothing was checked;
  - from x 40, y 136 to 143, the **bytes bar**, `5E81AC`: 448 pixels for 16 bytes a texel, a pixel drawn wherever
    x − 40 is below 448 × bytes a texel / 16;
  - from x 40, y 148 to 155, the **time bar**, `EBCB8B`: 448 pixels for the slowest format's time, the others in
    proportion.
- Everything else in the picture is `1E222A`.

## The sources

- Before any image is made: `Formats::HasFamily` of the GPU (`Device().PhysicalHandle()`) and
  `Formats::CompressionFamily::Bc`. A GPU without the BC formats fails `Setup` with `NotSupported`: a compressed
  family is something a device need not have (Lesson 51).
- Each 2048 x 2048, sampled and transfer destination, filled once in `Setup` through a staging buffer
  (`Resources::HostBuffer`, transfer source), copied with `vkCmdCopyBufferToImage` and `MakeBufferImageCopy` of the
  image's description, level 0, layer 0, one layer, then left in `SHADER_READ_ONLY_OPTIMAL`.
- The **gradient**, texel (x, y), with u = x / 2047 and v = y / 2047, in floats:
  red 0.5 + 0.45 sin(2π (1.5 u + 0.3 v)), green 0.5 + 0.45 sin(2π (v + 0.2 u) + 1), blue
  0.5 + 0.45 sin(2π (0.8 u − 0.6 v) + 2), with 2π written 6.28318531.
- `R32G32B32A32_SFLOAT`: red, green, blue and 1, as floats. `R8G8B8A8_UNORM`: each of red, green and blue as
  `Formats::FloatToUnorm(value, 8)`, alpha 255.
- `BC1_RGB_UNORM_BLOCK`: blocks of 4 x 4 texels, row after row of blocks, 8 bytes a block; the block's texel (x, y)
  is its texel 4y + x, the order `PackBc1Block` takes its codes in. For each block: the smallest and largest
  value of each channel over its 16 texels; color0 the largest three and color1 the smallest, each as R5G6B5 (red
  `FloatToUnorm(value, 5)` in the top 5 bits, green with 6 bits, blue with 5). Equal: every code 0. Otherwise color0 >
  color1, a block of four colours: the four are what `Formats::DecodeBc1Block` gives for codes 0 to 3, and each texel
  takes the code of the nearest (the sum of the three channels' squared differences; the lowest code on a tie).
  `Formats::PackBc1Block` packs them.
- The bytes of each: `Formats::LevelBytes` of the format's `FindFormat` and 2048 x 2048 x 1; bytes a texel are those
  over 2048 × 2048.

## The read, timed

- `Source/Shaders/read.comp`: local size 8 x 8. Set 0, binding 0: the source, a `sampler2D` (a combined image sampler,
  `NEAREST`, clamp to edge). Binding 1: a `writeonly` std430 storage buffer of floats, `sums`. Invocation (x, y) is
  cell (x, y), texels (8 x, 8 y) to (8 x + 7, 8 y + 7): it reads each with `texelFetch`, rows of the cell in order, and
  adds red + green + blue of each to a float; sum k of the buffer is cell (k mod 256, k / 256). 256 x 256 cells: 32 x
  32 groups, from `Pipelines::DispatchFor`, checked with `ValidateDispatch`.
- The sums buffer: 65536 floats, storage and transfer destination, `HostCached`.
- For each format: one run that is not timed, after a `vkCmdFillBuffer` of every sum with `0xFFFFFFFF` (a NaN) and a
  barrier from that write to the shader's; then `--runs` runs, each one `Commands::ImmediateSubmit`, timed with
  `std::chrono::steady_clock` around it. A run: the pipeline, the format's set, the dispatch, a barrier from the
  compute shader's storage writes to the host's reads. The time shown is the median of the runs.
- Then the check: the sums `Invalidate`d and compared with the CPU's own, worked out in the shader's order from the
  texels as the CPU knows the image holds them (the floats; `UnormToFloat` of the bytes; `DecodeBc1Block` of each
  block). A sum may differ by 192 × 2/255 for BC1 and by 192 × 1e-4 for the others; a NaN is wrong.
- The **report**, a std430 storage buffer made with `HostBuffer` after the measuring: three rows of 16 bytes, each the
  bytes bar's length (a `float`), the time bar's length (a `float`), the verdict (a `uint`: 0, 1 or 2) and a `uint`
  unused.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--runs N` | timed runs of each format's read (the median is drawn); 0 is refused | 5 |

## The checks (`expected.spec`)

Stage 3, `read.comp`: **The read takes each texel as it is stored**.

Stage 5, the picture:

- The wide row gives the gradient back
- The packed row is the gradient rounded to 8 bits
- What 8 bits lose is centred on grey
- The BC1 row is made of four-colour blocks
- What BC1 loses stays within its blocks' colours
- RGBA8's bytes bar reaches a quarter
- BC1's bytes bar reaches a thirty-second
- BC1's bytes bar stops at a thirty-second
- The wide read summed every texel
- The packed read summed every texel
- The BC1 read summed every texel

No check reads a time: times change from run to run and from machine to machine. Read them in the time bars and in
the log, `Output/RunApps/Gradients.log`: for each format, "... MiB read a pass, median of the runs ... ms, ... GB/s",
then "65536 sums right, the largest difference ..." (or, at Error, "... of 65536 sums wrong").

## Running it

```
RunApps.bat 77a
```
