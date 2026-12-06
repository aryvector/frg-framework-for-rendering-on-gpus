# App 64b: a wave sort of bars

Lesson 64, wave-level algorithms. 256 coloured bars of random heights, sorted by height on the GPU: one workgroup of
256 invocations runs a radix sort of eight passes, one for each bit of a height, the lowest first; each pass is a
stable split, the bars whose bit is 0 first, then those whose bit is 1, each set in the order it had. Every pass is
drawn as a band of its own, so the picture shows the sort happening, from the bars as given at the top to a smooth
gradient at the bottom. It also uses two older lessons: [63](../../lessons/63-ballot-shuffle-clustered.html) (a ballot
and its bit counts: where each bar goes in a pass is counted with one ballot in each subgroup) and
[53](../../lessons/53-testing-checking-results.html) (checking results: the sorted bars are read back and compared,
exactly, with the CPU's own stable sort, and the verdict is drawn as the frame round the picture).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Bars>(argc, argv)`.
- `Source/Bars.hpp` and `Source/Bars.cpp`: the class `Apps::Bars`, derived from `FRG::Framework::App`: its option,
  its Setup, its check and its frames.
- `Source/Shaders/bars.comp`: the sort's compute shader. Stage 3 looks for it by this path.

## What it draws

- The **keys**: 256 heights from 0 to 255, `Common::CpuRandom(seed).Below(256)` in turn, place 0 first.
- The **picture**: an image of the app's own, 512 x 468, `R8G8B8A8_UNORM`, usage storage and transfer source, written
  by the compute shader and blitted onto the middle of the target (at (0, 22) on 512 x 512) with `VK_FILTER_NEAREST`.
  Nine **bands** of 52 rows, band p at rows 52p to 52p + 51 of the picture: band 0 the bars as given, band p the bars
  after pass p. In a band, the bar at place i fills columns 2i and 2i + 1: rows 0 to 47 hold the bar, its height
  `4 + key x 44 / 255` pixels (whole numbers) standing on row 47, in the colour `(key, 255 - |2 key - 255|, 255 - key)`
  (8-bit values: blue for 0, green in the middle, red for 255), the rest of the 48 the background `(18, 20, 28)`;
  rows 48 and 49 hold the place the bar came from as a grey, `(from, from, from)`; rows 50 and 51 the background.
- The **frame**: the target is cleared to the verdict's colour before the blit: `4C566A` (grey) before the check,
  `2E9E5B` (green) when the GPU's sort equals the CPU's, `D62828` (red) when it does not.

## The shader and the app

- `Source/Shaders/bars.comp`: local size 256. Set 0: binding 0 the keys (`readonly`, 256 `uint`s), binding 1 the sorted
  bars (`writeonly`, 256 `uvec2`s: the key, and the place it came from), binding 2 the picture (`rgba8`, `writeonly
  image2D`). One invocation a place, the place as Lesson 62 defines it:
  `gl_SubgroupID x gl_SubgroupSize + gl_SubgroupInvocationID`. Shared: the keys in their order now, the place each came
  from, and one count of zeros for each subgroup (256 of each). Each invocation puts its key and its place in shared
  memory and paints band 0. Then eight passes, b = 0 to 7: read the key and its place; `zero` when bit b of the key is
  0; `subgroupBallot(zero)`; the zeros before it in its subgroup, `subgroupBallotExclusiveBitCount`; the elected
  invocation writes the subgroup's `subgroupBallotBitCount` at its `gl_SubgroupID`; `barrier()`; the zeros before it,
  its count plus the counts of the subgroups numbered below its own, and all the zeros, the counts of all
  `gl_NumSubgroups`; a zero goes to the zeros before it, a one to all the zeros plus its place less the zeros before
  it; it writes its key and place there; `barrier()`; it paints its place's bar into band b + 1. Last, each writes the
  bar at its place into the sorted buffer.
- The sorted buffer is `MemoryUsage::HostCached`; after the dispatch, `Resources::RecordHostReadBarrier` from the
  compute shader's writes.
- The **check**: in Setup, the reference: the places sorted by key with `std::stable_sort`, and for each place of the
  result its key and the place it came from. Frame 1, before it records anything, reads what frame 0 wrote
  (`Invalidate`, then the mapped bytes) and compares all 256 keys and all 256 places, exactly; it logs how many of each
  differ, and sets the verdict.
- Setup refuses a GPU whose subgroups cannot take a ballot (`NotSupported`), a GPU on which one group of 256 cannot be
  dispatched (`Pipelines::ValidateDispatch`), and a target smaller than 512 x 468 (`InvalidArgument`).
- One frame: the picture from `UNDEFINED` to `GENERAL`; the dispatch of one group; the host-read barrier; the picture to
  `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the clear to the verdict's colour; a
  barrier from the clear to the blit; the blit; the target to its final layout; one `Submit`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed N` | which heights the bars are given | 64 |

The checks run with the defaults and `--frames 2` (the spec's `args` line): frame 1 checks what frame 0 sorted, and its
capture shows the verdict. Try another `--seed`: the picture's checks are worked out for seed 64, but the verdict is
worked out for any seed.

## The checks (`expected.spec`)

Stage 3, the shader:

- Each pass counts with a ballot
- The passes wait at barriers

Stage 5, the picture of frame 1:

- The first pass puts the even keys first, each set in its order
- The sorted bars never step down
- The sorted bars are the bars given: place 128 holds the key 130
- Equal keys keep the order they had: the first 171
- Equal keys keep the order they had: the last 171
- The GPU's sort is the CPU's stable sort

## Running it

```
RunApps.bat 64b
```
