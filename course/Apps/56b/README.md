# App 56b: life on a torus

Lesson 56, the dispatch model. Conway's Game of Life, one generation a frame, one invocation a cell, on a board whose
edges join (a torus); at generation 64 the app reads the GPU's board back and checks it, cell for cell, against a run of
its own on the CPU, and the frame around the board shows the verdict. It also uses three older lessons:
[48](../../lessons/48-image-types-in-use.html) (one image of two layers, a view of each),
[53](../../lessons/53-testing-checking-results.html) (a result checked exactly against a reference written apart from
it, from inputs that are the same every run) and [37](../../lessons/37-frame-pacing.html) (the frame loop: one dispatch
a frame, the ring's slot choosing what it reads).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Life>(argc, argv)`.
- `Source/Life.hpp` and `Source/Life.cpp`: the class `Apps::Life`, derived from `FRG::Framework::App`: its options,
  its Setup and its frames.
- `Source/Shaders/life.comp`: the compute shader that steps the board, one generation a frame.

## What it draws

- The **board**: 121 x 121 cells. A cell's value is its age: 0 dead, 1 born in this generation, 2 alive for two, and so
  on. The rule: a live cell with 2 or 3 live neighbours lives on, one generation older; any other live cell dies (0); a
  dead cell with exactly 3 live neighbours is born (1). A cell's neighbours are the 8 around it, and off one edge is on
  at the other: x - 1 of column 0 is column 120, and the same for rows.
- **Generation 0**: `Common::CpuRandom` with the seed `--seed` (56), the cells row after row, top row first, left to
  right: alive (1) when `Below(100)` is less than `--density` (30), else dead.
- The **state**: one image, `R32_UINT`, 121 x 121, **two array layers**, usage storage, transfer source and transfer
  destination. Generation k is in layer k % 2. Two views of it, `VK_IMAGE_VIEW_TYPE_2D`, each of one layer
  (`Resources::ImageView::Create`, Lesson 48). Generation 0 is copied into layer 0 in Setup from a `HostBuffer`, with
  `Resources::MakeBufferImageCopy` for mip level 0, layer 0; then both layers wait in `GENERAL`.
- The **picture**: an image of the app's own, 121 x 121, `R8G8B8A8_UNORM`, storage and transfer source: one pixel a
  cell, coloured by age: dead `0E1726`, 1 `FFF1A8`, 2 `FFC857`, 3 to 7 `F08A4B`, 8 to 31 `D7263D`, 32 or more
  `6A4C93`. These are the bytes stored: no sRGB curve here.
- The **target**: cleared to the verdict's colour, `4C566A` before the check has run, `2E9E5B` when the GPU matched
  the CPU, `D62828` when it did not; then the picture blitted onto it with `VK_FILTER_NEAREST`, each cell 4 x 4 pixels,
  the 484 x 484 board at `((width - 484) / 2, (height - 484) / 2)`, (14, 14) by default.

## The frames

Frame k shows generation k and computes generation k + 1, with **one dispatch**:

- `Source/Shaders/life.comp`: local size 8 x 8. Set 0: binding 0, generation k (`r32ui`, `readonly uimage2D`);
  binding 1, generation k + 1 (`r32ui`, `writeonly uimage2D`); binding 2, the picture (`rgba8`, `writeonly image2D`).
  Each invocation is one cell: it counts the live neighbours in generation k, stores the cell's age in generation
  k + 1, and paints the cell's colour in generation k. An invocation past the board's edge returns at once.
- Two descriptor sets: set 0 reads the view of layer 0 and writes the view of layer 1; set 1 the other way round. Frame
  k uses the set `FrameRing(2).SlotFor(frame.Index())` names (Lesson 37's ring: frame k modulo 2).
- The groups: `Pipelines::DispatchFor` of 121 x 121 for 8 x 8, checked with `ValidateDispatch` against
  `QueryComputeLimits` before anything is recorded: 16 x 16.
- After the dispatch, a memory barrier from the compute shader's storage writes to the compute shader's storage reads:
  the next frame's dispatch reads what this one wrote.

## The check

Setup runs the same rule on the CPU, in C++, from the same generation 0, `--generations` (64) times: the reference. At
the start of frame 64 (the frame before it has finished: the framework waits for its fence), the app reads layer 0 of
the state back with `Resources::ReadBack` (Lesson 26; it reads mip level 0, layer 0: that is why `--generations` must be
even, and the app refuses an odd number in Setup), compares every cell's age with the CPU's, logs
`generation 64: A cells alive on the GPU, B on the CPU, D cells differ`, and from then on clears the target to green
(no cell differs) or red. Ages are whole numbers: equal or wrong, no tolerance (Lesson 53).

RunApps runs it with `--frames 65` (the spec's `args` line), so the captured frame is frame 64: generation 64, and the
verdict.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--generations N` | the generation checked against the CPU's; even | 64 |
| `--seed S` | the seed of generation 0 | 56 |
| `--density P` | percent of cells alive in generation 0 | 30 |

Try `--seed 7 --density 45 --frames 201 --generations 200`. The checks run with the defaults.

## The checks (`expected.spec`)

Stage 3, the shader: **The next generation is written as a storage image**.

Stage 5, the picture of frame 64:

- The GPU's generation 64 matches the CPU's, cell for cell
- The board shows a late generation, not generation 0
- A still life has lived 32 generations or more
- The last column of cells is computed
- The last row of cells is computed

Stage 4 is where a view of the wrong type shows: RunApps runs the app with validation and synchronization validation
on. Two things no check sees here: the barrier between one frame's dispatch and the next (measured: without it,
synchronization validation reports nothing, with the framework waiting for each frame's fence before the next frame),
and the bounds check of the shader. Write both, and check them by reading.

## Running it

```
RunApps.bat 56b
```
