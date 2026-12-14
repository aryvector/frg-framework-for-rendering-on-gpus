lesson: 77
title: Bandwidth as the limit
emoji: 📏
kind: Shader
time: about three hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 76, about ten minutes. A colleague's clamp keeps Lesson 76's shader off levels with no memory,
until an eviction takes a level out of the middle. Before you open a hint, say which levels a level of detail above
the clamp can still reach.

@fixit 76a

# Before you start

@outcome
Every kernel is held back by one of two things: how fast the GPU [[moves]] bytes, or how fast it does arithmetic. Which
one depends on how much arithmetic the kernel does for each byte it [[moves]], and where that number stands against the
GPU's own. Measured first, on the course's GPU: how many bytes and FLOPs a second it reaches (a FLOP is one
floating-point operation: one add or one multiply of two floats), where the one stops being
the limit, what a loop count the compiler cannot see costs, and what packing the data does. Then two apps on your
framework, and `RunApps` checks both. App A stores one gradient three ways, as floats, as bytes and as BC1 blocks,
reads each whole and times it: fewer bytes, and not always less time. App B blurs a plaid along its rows and along its
columns, reading each texel 17 times or, through a tile in shared memory, 1.25 times, and times the four ways. Both
apps check that the work was done before they show its time.

**Time:** about three hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two limits {background}

A kernel that reads 4 bytes, adds 1 and writes 4 bytes is done when its bytes have [[moved]]: the add costs next to
nothing. A kernel that reads the same 4 bytes and then does a thousand multiply-adds on them is done when its
arithmetic is: the bytes cost next to nothing. Between the two is a point where both take as long, and the number
that places a kernel on one side or the other is its arithmetic intensity: the FLOPs it does for each byte it [[moves]].

Plotted against intensity, the FLOPs a second a kernel reaches rise with intensity, bytes-bound, until they meet the
ceiling of the GPU's arithmetic, and stay there: the roofline. Which side a kernel is on says what is worth doing to
it. Below the meeting point, fewer bytes make it faster and less arithmetic does not; above it, the other way round.

## Step 2 · Measured: this GPU's roofline {background}

A kernel over 16 Mi elements, one float in and one out, 8 bytes an element, and between them a fixed number of fused
multiply-adds, an FMA counted as two FLOPs, on four independent chains. Timed with two GPU timestamps around the
dispatch, the median of 5 runs (the maintainer's measurement, `renders/measure77.cpp`, run by `renders/make.sh`;
everything it printed is in `renders/make.out`, a run of 6 November). The GPU is the course's: lavapipe (llvmpipe, a
software GPU that runs on the CPU; it reports Vulkan 1.4.318). The validation layer was on, and "the layer: nothing" is
the program's own count of what the layer reported: its messenger records a report and lets the call go on.

@terminal renders/make.out 6-13

@figure roofline

GB/s is gigabytes a second, a thousand million bytes; GFLOP/s is a thousand million FLOPs a second. At 1 FLOP a byte
the kernel [[moved]] 7.22 GB/s, and its FLOPs were no more than that. At 4 it still [[moved]] about the same,
6.5 GB/s, and did 26 GFLOP/s: four times the arithmetic in about the same time, so the arithmetic was not yet what
set the time. From 16 up, the bytes per second fell and the FLOPs stayed between 22 and 36 GFLOP/s: the arithmetic
was the limit. So this kernel's two limits meet between 4 and 16 FLOPs a byte: its two roofs, 7.22 GB/s and
35.47 GFLOP/s, meet at 35.47 / 7.22 = 4.9. That 7.22 GB/s is what this kernel reached, reading one float an
invocation: a bytes roof for this kernel, not the GPU's. Step 4 measures the same GPU [[moving]] twice that, 15.09 GB/s,
with `vec4` loads, and against that roof the meeting point would be 35.47 / 15.09 = 2.35. A roofline is drawn for a
kernel and the way it reads, not for the GPU alone. The course's GPU is the CPU (Lesson 06): a GPU with memory of its
own [[moves]] many times these bytes and does many times these FLOPs, and its meeting point is elsewhere; that was not
measured here.

Times are not the same twice. The program was run again on 15 November (`renders/make-again.out`): the [[layer]] said
nothing again, the same lines came out with other times, and each time is between 0.84 and 1.40 times the one above.
No line of either file names the validation layer's version, because the program does not print it. The run of
6 November was made with 1.3.275, the only one this machine had then; 1.4.357, the course's, was installed on
12 November and is the one found by default since, so the second run was made with it. The roofs of that run, 6.55 GB/s and 31.98 GFLOP/s, meet at 4.9 as well. This page reasons
from the first run's numbers; Step 5 looks at how much a time changes from run to run.

## Step 3 · Measured: a count the compiler cannot see {background}

The same kernel, the number of FMAs read from a push constant at run time rather than written into the shader:

@terminal renders/make.out 14-21

The same arithmetic, the same bytes, and the ceiling fell from 22 to 36 GFLOP/s to under 10. Even at 1 FLOP a byte the
pushed one was slower, 4.00 against 7.22. Lavapipe is the driver of the course's GPU: it compiles each shader into code for the CPU. What it
compiled for each kernel, from its own print of the shaders in NIR, the form it keeps a shader in while it compiles it
(`GALLIVM_DEBUG=ir`; the maintainer's `renders/compiled.sh` and `renders/compiled.out`, which came out the same, line
for line, when it was run again on 15 November):

@terminal renders/compiled.out 1-12

`fmul` and `fadd` are NIR's multiply and add of floats, and `ffma` its fused multiply-add. With the count in the code,
at 4, 16 and 64 FMAs, the loop is gone: every multiply and add is written out, one after another (the three adds more
than the multiplies add the `vec4`'s four components into the one float the kernel writes, at the end). At 256 and
1024 a loop remained whose body is one `vec4` fma, four multiplies and four adds a pass, as it did with the count
pushed at every count. The two loops still differ (`renders/loops.sh` prints both at 256 FMAs, `renders/loops.out`):
the pushed one reads the push constant again (`@load_ubo` in this print) and tests the count before each pass, at the
top of the loop; the other compares its counter with a number it knows, 64, after each pass. And the known count still ran 2.3 and 2.4 times as fast at 256 and 1024 (22.62 against
9.92, 24.06 against 9.93): what made that difference is past this print, since the machine code made from it was not
printed. The two kernels also differ in two smaller ways, an `int` loop counter against a `uint`, and a pushed range of
16 bytes against 24; neither was measured on its own. A roofline is drawn for one kernel as compiled, not for the GPU
alone. (No `ffma` anywhere: each `fma` came out as a multiply and an add. Vulkan allows that: its instruction for
`fma` "is not required to be implemented in hardware as a fused operation", in the words of the Vulkan proposal for
`VK_KHR_shader_fma`.)

## Step 4 · Measured: fewer bytes, not always faster {background}

16 Mi elements of four values each, read and written as `vec4` floats, 32 bytes an element; then the same values
packed into one `uint` of 8-bit values, 8 bytes an element, with `unpackUnorm4x8` and `packUnorm4x8` around the
arithmetic. The arithmetic was not the same in both: the `vec4` kernel adds 1 to each value, the packed one multiplies
each by 0.5 and adds 0.25:

@terminal renders/make.out 1-5

Four times fewer bytes, and 2.78 times the time. The `vec4` kernel [[moved]] 15 GB/s, twice what Step 2's one float at a
time did: wide loads [[move]] more for each step. The packed kernel [[moved]] 1.36 GB/s, because what set its time was not
bytes but arithmetic: the unpacking and packing, which on this GPU are arithmetic like any other, and a multiply for
each value that the `vec4` kernel did not do. This measurement does not tell those two apart; it was not repeated
with the same arithmetic in both. Step 2 says which is the likelier: its kernel did four multiply-adds an element, over
the same 16 Mi elements, in 18.59 ms, which is little beside the packed kernel's 98.98 ms. Packing pays when a kernel
is bytes-bound and the conversion is cheap. Here the `vec4` kernel was bytes-bound, and the packed kernel's
arithmetic, most likely its conversion, cost more than the bytes it saved. Step 1's rule
held too: fewer bytes did not help a kernel whose limit had become arithmetic.

## Step 5 · Two apps: three formats, and a blur four ways {background}

Steps 2 to 4 measured kernels on buffers, in a program of the maintainer's. The two apps ask the same of images:
what a read of them costs, and what fewer bytes, or fewer reads, buy.

**App A, one gradient in three formats.** A gradient of 2048 by 2048 texels is stored three times: as
`R32G32B32A32_SFLOAT`, four floats a texel; as `R8G8B8A8_UNORM`, four bytes a texel, each value rounded to 8 bits
(Lesson 49); and as `BC1_RGB_UNORM_BLOCK`, 8 bytes for each block of 4 by 4 texels (Lesson 51), packed by the app on
the CPU:

@figure block_bytes

A compute shader reads each image whole, 64 texels an invocation, added into one float: as little arithmetic as a read
can have, so that the read is what takes the time. The app times each read, and draws what it found:

@figure picture_a

**The clock.** Steps 2 to 4 used the GPU's own timestamps, which the engine first has in [Lesson 80](lesson:80). Until
then the apps use the CPU's clock, read before a run is submitted and after its fence has been waited for. That time
holds more than the dispatch: the recording, the submission and the wait are in it too. So the work is made long,
milliseconds, and the rest is small beside it. Each format's read runs once without being timed, then five times; the
median is shown. Why, measured with the finished app and one more log line a format (`renders/first_run.sh`), three
runs of the app:

@terminal renders/first_run.out

The first run of a read took longer than the median of the five after it every time, nine times of nine: from 1.07
times as long to 4.6 times. That first run is not a read alone: its one submission also fills the 256 KiB of sums and
records a barrier before the dispatch (Step 12), and the timed runs hold the dispatch alone. This measurement does not
tell the fill from whatever else a first run costs. And five runs of the same read are not five equal times: the wide image's, in the first
run of the app, went from 7.63 to 15.77 ms. The first line of each run is the machine's load, 0.93 to 0.95 on its
2 cores: the number of processes wanting a core, averaged over the last minute (`/proc/loadavg`). That minute holds
the script's own work, the build of the app and its earlier runs, so the number does not say how much other work was
running; the same goes for the load lines of `renders/times.out` below. A median ignores a run or two that
something else stretched; a mean would carry them. And because a time changes from run to run and from machine to
machine, no check of either app reads one: the time bars are for you to read.

What `RunApps` can check is that the work was done. A read that skips texels is fast and wrong, so the app compares
every sum the shader wrote with its own, and the tile at the left of each row is green only when all 65536 match. That,
each format's bytes a texel, and what each format gives back are what the checks read; no check reads a time.

The finished app, three runs (`renders/times.sh`):

@terminal renders/times.out 1-15

A quarter of the bytes was never a quarter of the time. In these three runs the packed image was read 1.6 to 1.8
times as fast as the wide one, and BC1, an eighth of the packed image's bytes, took 1.7 to 2.4 times as long as the
packed one. In bytes a second the three formats fall apart: 6.73 to 8.79 GB/s, 2.99 to 3.41, and 0.18 to 0.22. Four
more runs of the same read are in `renders/appvariants.out` (Step 6: the reference run, and runs a04, a05 and a13,
whose mistakes are in the bytes bars and leave the read alone). There the packed image was the faster twice, by 1.4
times, and the slower twice; BC1 was slower than the packed image in three of the four. On this machine, with other
work running, even the order of the three is not the same in every run. What every run agrees on: a quarter of the
bytes never took as little as a quarter of the time, and a thirty-second of the bytes came nowhere near a
thirty-second of the time. Step 4 again, on images: fewer bytes help only
while turning them into numbers costs less than [[moving]] them. Four floats are read as they are. Four bytes must
each become a float. A BC1 texel must be worked out from its block's two colours and its code, and the course's GPU, which is the CPU, must do that work on its processor cores; how often, at
every fetch or once a block, was not looked at.
What lavapipe compiled for the three fetches was not looked at; that the conversion cost more than the bytes saved is
what the times say. How a hardware GPU compares, with its own memory and its own decoding of blocks, was not measured
here.

**App B, a blur four ways.** A plaid of 1024 by 1024 texels is blurred: each texel becomes the average of the 17
texels from 8 before it to 8 after it, along its row or along its column. Why would the direction matter? If an
image's texels lie in memory row after row, a row's neighbours are side by side and a column's are a whole row apart:

@figure rows_columns

The 64 bytes are this processor's cache line (`renders/machine.out`):

@terminal renders/machine.out

Row after row is what `VK_IMAGE_TILING_LINEAR` means. The apps' images are made with the default,
`VK_IMAGE_TILING_OPTIMAL`, "the driver's own arrangement" (Lesson 50, Step 1), and this lesson did not measure what
that arrangement is on the course's GPU, nor a linear image beside it. [Lesson 48](lesson:48), which App B uses, is
about an image's [[layers]] and its views, not about its tiling. So the app measures what it can: the same blur along rows
and along columns.

Then fewer reads. Read straight from the image, every texel is fetched 17 times, once by each invocation that has it
in reach. Lesson 57's tile fetches it once a group: a group of 64 invocations, 64 texels of one line, first copies
those 64 and 8 more at each end into shared memory, 80 fetches for 64 texels, and then every invocation averages from
the tile:

@figure line_tile

The four ways, rows and columns, straight and tiled, each write one [[layer]] of an image of four (Lesson 48), and the
picture shows a corner of each, with the reads a texel the shaders counted themselves, and the time:

@figure picture_b

The finished app, three runs:

@terminal renders/times.out 16-33

The reads fell from 17 a texel to 1.25, 13.6 times fewer, and in these three runs the time fell with them in every
one of the six pairs, but by 1.2 to 2.2 times, never 13.6: most likely, fetching the plaid was not most of what the clock holds. Each
invocation still adds 17 `vec4`s and stores one; through the tile it reads them from shared memory, not from the
image. And the CPU's clock also holds the recording, the submission and the wait. Four more runs of the same four blurs are in `renders/appvariants.out` (Step 6: the reference run, and runs b08,
b10 and b13, whose mistakes leave the blurs' work as it is): the tile was the faster in seven of their eight pairs,
and in the reference run the tiled rows took longer than the straight ones, 27.67 ms against 25.34.

Rows against columns had no steady winner. In the three runs above the rows were the faster twice and the columns
once, read straight, and the same tiled; in the four other runs, the rows three times of four, both ways. More often
the rows, on this machine, and not every time. And a steady difference would still not say why: the two directions
differ in more than the order of their reads, 16 by 1024 groups along the rows against 1024 by 16 along the columns.
Nothing here says that one direction reads this GPU's images faster.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every
line of what was said is in `renders/appvariants.out`, with the times each run logged). The checks are named by what
they read: App A's are the three rows' texels, the two loss panels, the three of the bytes bars and the three tiles;
App B's, the four of the straight panels, the six of the tiled panels and the three of the reads bars.

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 77 | the read fetches each cell's first texel 64 times, not its 64 texels | stage 5, 8 of 11 | the three tiles: fast, and wrong |
| a02 | 77 | groups counted for 128 cells across, not 256 | stage 5, 8 of 11 | the three tiles: half the sums never written |
| a03 | 77 | `textureLod` at each texel's centre, not `texelFetch` | stage 3 | "The read takes each texel as it is stored" |
| a04 | 77 | the bytes a texel taken as the bytes of a block | stage 5, 10 of 11 | BC1's bytes bar stops |
| a05 | 77 | every format taken to have blocks of 16 texels | stage 5, 10 of 11 | RGBA8's bytes bar |
| a13 | 77 | the bytes a texel divided as whole numbers | stage 5, 10 of 11 | BC1's bytes bar reaches |
| a06 | 77 | no run left untimed, and the mean kept, not the median | passes, 11 of 11 | none: no check reads a time |
| a07 | 49 | the 8-bit values cut off, not rounded | stage 5, 10 of 11 | the packed row's loss |
| a08 | 49 | the packed image made `R8G8B8A8_SRGB` | stage 5, 8 of 11 | the packed row's texel, its loss, its tile |
| a09 | 49 | the wide texel's four floats written alpha first | stage 5, 8 of 11 | the wide row's texel, its tile, the packed row's loss |
| a10 | 51 | the block's two colours swapped at the packing | stage 5, 9 of 11 | the BC1 row's texel, black; its loss |
| a11 | 51 | a block's texels taken as 4x + y, not 4y + x | passes, 11 of 11 | none |
| a12 | 51 | the copy's extent counted in blocks, not in texels | stage 5, 8 of 11 | the BC1 row's texel, its loss, its tile |
| a14 | 26 | no barrier between the fill of the sums and the first read | stage 4 | a hazard at the dispatch |
| b01 | 77 | the two directions swapped at the push | stage 5, 3 of 13 | three of the straight panels', the six tiled, "Read straight, 17 times" |
| b12 | 77 | read straight, the 17 texels taken across the line | stage 5, 9 of 13 | the four of the straight panels |
| b02 | 77 | every invocation copies the whole tile | stage 5, 12 of 13 | "no more than 1.25 times": 80.00 reads a texel |
| b03 | 77 | one added to the counter an invocation, not its reads | stage 5, 12 of 13 | "Read straight, 17 times": 1.00 |
| b15 | 77 | the timed runs count their reads too | stage 5, 12 of 13 | "no more than 1.25 times": 7.50 |
| b04 | 57 | no `barrier()` | stage 3 | "The tile is filled before it is read" |
| b05 | 57 | no halo before the group | stage 5, 10 of 13 | the two "before" checks, "1.25 times" |
| b06 | 57 | no halo after the group | stage 5, 10 of 13 | the two "after" checks, "1.25 times" |
| b11 | 57 | the tile from the group's first texel, not 8 before it | stage 5, 9 of 13 | "its own 17" and "before", for rows and columns |
| b07 | 57 | a return before `barrier()` for a texel past the edge | passes, 13 of 13 | none: no invocation is past the edge |
| b14 | 57 | `+=` in place of `atomicAdd`, in both blurs | stage 5, 11 of 13 | "Read straight, 17 times", "1.25 times": a race |
| b08 | 48 | every way's view a view of [[layer]] 0 | stage 5, 3 of 13 | the ten of the panels |
| b09 | 48 | the results made with one [[layer]] | stage 4, exit code 1 | the framework's own check of the view |
| b10 | 48 | the picture's shader given the 2D view of [[layer]] 0 | stage 4 | a validation error at the dispatch |
| b13 | 26 | no barrier after the fill of the counters | passes, 13 of 13 | none |

The lessons are those each mistake belongs to: this lesson's (77), the older ones the apps use, and Lesson 26's
barriers. Every check of both apps fails for at least one mistake aimed at it, and every older lesson the apps use has
mistakes that are caught: by a check of the picture, at stage 3, or at stage 4.

Four runs pass every stage. Run a06 times badly, and no check reads a time (Step 5). Run a11 turns each BC1 block on
its diagonal: the app's own check still passes, because the CPU works its sums out from the blocks it packed, right or
wrong; the gradient is smooth enough that the turned blocks lose little more; and every texel the gradient panel
shows is its block's texel (0, 0), which the turn leaves in place (Step 9). Run b07 returns before the [[barrier]],
undefined behaviour that nothing here can show, for no invocation is past the plaid's edge (Step 16). Run b13 leaves
out a barrier, and the synchronisation checks said nothing, though they reported the same mistake in App A (run a14):
Step 17 says why. Each of the four is checked only by reading it.

Run b01 shows what a [[layer]] holds where nothing wrote it. With the directions swapped each way covers only 16
columns, or 16 rows, of its [[layer]], and the rest is whatever its memory held: the rows' panel showed the plaid
unblurred, which is why "a stripe across stays sharp" passed there by chance; the other three panels were black. Run
b14 is a race, and was made twice: its four counters held 2217072, 2210408, 163117 and 163266 reads the first time and
2199256, 2191827, 162732 and 162456 the second, where 17825792 and 1310720 were read (Step 15).


# Part 2 · Where the code goes

## Step 7 · Two apps, five files and six {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/77a/Source/` (new) | `main.cpp`, `Gradients.hpp`, `Gradients.cpp`, `Shaders/read.comp`, `Shaders/show.comp` | 8 to 12 |
| `Apps/77b/Source/` (new) | `main.cpp`, `Blur.hpp`, `Blur.cpp`, `Shaders/direct.comp`, `Shaders/tiled.comp`, `Shaders/show.comp` | 13 to 18 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its option, its checks) and
`expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21), as in Lesson 56. Each also uses two older lessons,
where it needs them:

- App A uses [Lesson 49](lesson:49) (what a format's bytes are: four floats in the order of the format's name, and
  values rounded to 8 bits with `FloatToUnorm`) and [Lesson 51](lesson:51) (BC1: whether the GPU has it, a block's
  two colours and sixteen codes packed with `PackBc1Block`, a level's bytes counted in blocks, and its copy's extent
  in texels).
- App B uses [Lesson 57](lesson:57) (a tile in shared memory with its halo, the [[barrier]] between filling it and
  reading it, and an atomic add to a counter many invocations share) and [Lesson 48](lesson:48) (one image of four
  [[layers]], a 2D view of each [[layer]] to write through, and the image's own view of all four to read).

`RunApps` checks each app in five stages and stops at the first that fails ([Lesson 56](lesson:56#step-6), Step 6).
Stage 3 reads one compiled shader of each app for what the picture cannot be trusted to show: `read.comp` for
`texelFetch`, and `tiled.comp` for its [[barrier]]. What the two apps need of the GPU, as the course's GPU reports it
(`renders/gpu.sh`):

@terminal renders/gpu.out

App A asks for the BC formats before it makes its BC1 image (Step 9), and App B checks its tile's 1280 bytes of shared
memory against the device's limit (Step 16). No window can be opened here, as this machine has no display. The
framework's `--headless_surface` runs the same window path on a surface with no screen: a swapchain, its images as the
targets, `B8G8R8A8_UNORM`, each frame presented. Both finished apps on it, each capture checked against its
`expected.spec` (`renders/window.sh`):

@terminal renders/window.out

`RunApps 77` runs both apps, App A and then App B; `RunApps 77a` runs only App A. Run `RunApps.bat 77a` (Linux:
`./RunApps.sh 77a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a cleared target {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Gradients.hpp` and `Gradients.cpp`. The class
`Apps::Gradients` makes a device that can dispatch compute work; each frame, it clears the whole target to the
background, `1E222A`, and leaves it in the layout the framework expects. Its input is the command line, which the
framework reads; its result, a captured frame of one colour. A device that cannot be made comes back from `Setup` as an
error, which the framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **A device that can compute.** `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and
   logs the first that fails. The first is `CreateDevice`, given a `DeviceFeatureSet`
   ([Lesson 06](lesson:6#step-16), Step 16) on which `ComputeOperations()` asks for a queue family that can also
   dispatch compute work: both of this app's shaders are compute shaders. No feature of the device is switched on:
   whether this GPU has BC1 at all is a question about a format, asked in Step 9.
3. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame: what it held is gone.
   `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14) [[moves]] it to `TRANSFER_DST_OPTIMAL`, a layout a clear
   may write in, and works out the barrier from the two layouts.
4. **The background, then the layout the framework reads.** `vkCmdClearColorImage` fills it with `1E222A`.
   `Colour::FromHex` (`Common/Colour.hpp`) takes the three bytes as they are, with no sRGB decoding, and the target is
   `UNORM`, which stores the clear's numbers as they are. Then the target goes to its `FinalLayout()`, the layout the
   framework captures it from.
5. **One submission.** The frame's command buffer is begun, recorded, ended and given to `Submit` once; the framework
   then waits for the frame's fence.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Gradients.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Gradients`.
2. `Gradients.hpp`: the class `Gradients`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`.
3. `Gradients.cpp`: the constructor passes the name `"Gradients"` and a one-line brief to `App`.
4. `Setup`: return `RunSteps` of one step, `"device"`: a `DeviceFeatureSet`, its `ComputeOperations()`, then return
   `CreateDevice` given that set, moved in: a feature set cannot be copied.
5. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
6. Move the frame's target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with
   `TransitionImage`, colour aspect.
7. Clear it with `vkCmdClearColorImage` to `Colour::FromHex()` of `0x1E222A`, its `AsClearColor()`, over its one level
   and one [[layer]].
8. Move it on to the target's `FinalLayout()`; end the command buffer; return what the frame's `Submit` returns.

@rules
the class `Apps::Gradients`, derived from `FRG::Framework::App`, in `Source/Gradients.hpp` and `Source/Gradients.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
a device with `ComputeOperations()` | the shaders are compute shaders: the set asks for a queue family that can also dispatch compute work (`Devices/DeviceFeatureSet.hpp`), and the framework chooses a GPU that has everything the set requires.
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`), and the framework starts every frame with the target in `UNDEFINED`.
the clear colour `1E222A`, through `Colour::FromHex` | the README's background. At 512 by 512 the finished picture covers the whole target, so no check of the finished app reads the cleared target: with `--width 640` the clear is the border around the picture. Checked only by reading it.
the target left in `FinalLayout()` | the framework reads the target from that layout after the frame (`Framework/App.hpp`, `TargetImage::FinalLayout`). Lesson 56, Step 8 measured the target left in `TRANSFER_DST_OPTIMAL`: stage 4 stops.
one `Submit` a frame | the header's "What must hold" for `Frame::Submit` (`Framework/App.hpp`): a second `Submit` in a frame is refused by `Submit` itself, `InvalidArgument`, "Frame::Submit called twice in frame N: a frame submits once", and submits nothing; a frame with none is reported by `ExecuteIteration`'s caller, `InvalidArgument`, "ExecuteIteration must Submit exactly once; frame N submitted 0 times". Neither was run here: checked only by reading it.

@checks Stage 3 first looks for `Source/Shaders/read.comp`, which Step 10 writes: no check is read until then.

@hint
Lesson 56's App A started the same way; the sample in `Framework/App.hpp`'s comment is the shape: the class, `Setup`
with `RunSteps` and its steps as lambdas, `ExecuteIteration` with `frame.CommandBuffer()`, `vkBeginCommandBuffer`,
`vkEndCommandBuffer` and `frame.Submit`. `Resources::TransitionImage` is in `Resources/Image.hpp`. A
`VkImageSubresourceRange` of the colour aspect, level 0, one level, [[layer]] 0, one [[layer]], is "the whole target".
`Colour::FromHex` gives a `Colour`, and the clear takes a `VkClearColorValue`: the colour's `AsClearColor()` gives one. The trap:
`DeviceFeatureSet` cannot be copied, so make it, call `ComputeOperations()` on it, then `std::move` it in.

@pseudo
main(argc, argv): return Run<Apps::Gradients>(argc, argv)

Gradients(): App("Gradients", "One gradient in three formats, ...")

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet; features.ComputeOperations()
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST,
                         FromHex(0x1E222A).AsClearColor(), all of it)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 10 writes.

## Step 9 · One gradient, stored three ways {think}

@job
`Gradients.hpp` and `Gradients.cpp` again: one more step of `Setup`, `"sources"`. It works the gradient out once, as
floats, for 2048 by 2048 texels; makes its bytes three times, as four floats a texel, as four bytes a texel and as BC1
blocks; and for each makes an image of that format, copies the bytes in through a staging buffer and leaves the image
ready to be read by a shader. For each format it keeps two things for later steps: the bytes a texel, and the sum of
every cell of 8 by 8 texels as a shader will read them back, worked out on the CPU. It logs each format's bytes. Its
inputs are the README's numbers; its results, three images, three bytes a texel and three lists of 65536 sums. A GPU
without the BC formats is `NotSupported`, with a sentence; an image, a buffer or a copy that fails comes back as it
was.

@idea
1. **Ask before you use.** BC1 belongs to the BC [[family]] of compressed formats, and a device must have one [[family]],
   not this one ([Lesson 51](lesson:51#step-3), Step 3). `HasFamily` ([Lesson 51](lesson:51#step-10), Step 10) says
   whether this GPU has it. Asked first, a GPU without it ends `Setup` with a sentence, not with an image that the
   device refuses to make.
2. **One gradient, as floats.** Three slow waves, one a channel, each between 0.05 and 0.95, worked out for every
   texel into one list: all three formats are made from the same numbers, so what differs afterwards is the format's
   doing.
3. **Wide: the floats themselves.** `R32G32B32A32_SFLOAT` holds four floats a texel, the first component of its
   name at the lowest address ([Lesson 49](lesson:49#step-2), Step 2): red, green, blue and 1 are copied in as they
   are, 16 bytes a texel, and a shader reads back the very floats.
4. **Packed: each value rounded to 8 bits.** `FloatToUnorm` ([Lesson 49](lesson:49#step-9), Step 9) turns a float
   from 0 to 1 into the nearest of the 256 values a byte holds; `UnormToFloat` is what a shader reads back from that
   byte, the byte over 255. Four bytes a texel, and up to half a 255th of each value lost.
5. **Blocks: two colours and sixteen codes.** A BC1 block is 8 bytes for 16 texels
   ([Lesson 51](lesson:51#step-4), Step 4): two colours as R5G6B5, and a two-bit code a texel that picks one of four
   colours made from the two. The app's encoder is the simplest that works for a smooth gradient: color0 is the largest
   of each channel over the block and color1 the smallest, so color0 > color1 and the block has four colours; each
   texel takes the code of the nearest. The four colours are not worked out again here: a block packed with the codes
   0, 1, 2 and 3 and given to `DecodeBc1Block` ([Lesson 51](lesson:51#step-11), Step 11) returns them, by the
   decoder's own arithmetic. `PackBc1Block` (the same step) packs the block. The figure is one block.
6. **What a shader will read back, kept.** For each format the CPU knows every texel as a shader will read it: the
   floats; `UnormToFloat` of the bytes; `DecodeBc1Block` of each block. Their sums over every cell of 8 by 8, red +
   green + blue of each texel, in the order Step 10's shader adds them, are what Step 12 checks the shader's sums
   against. The order matters: floats added in another order can round to another float.
7. **Bytes a texel, counted in blocks.** `FindFormat` (`Formats/FormatTable.hpp`, given with Lesson 49) describes a
   format; `LevelBytes` ([Lesson 51](lesson:51#step-8), Step 8) gives the bytes of a level of that format, counted in
   whole blocks. Over the level's texels, as a `double`: 16, 4, and for BC1 a half.
8. **The image, and the copy.** `ImageBuilder` ([Lesson 26](lesson:26#step-16), Step 16; `Build`, Step 19) makes each
   image, to be sampled and to be copied into. `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes the
   staging buffer with the bytes in it. `MakeBufferImageCopy` ([Lesson 48](lesson:48#step-11), Step 11) describes the
   copy of a whole level from the image's own description: its extent is in texels for BC1 too. `ImmediateSubmit`
   ([Lesson 15](lesson:15#step-16), Step 16), on the framework's `SetupPool()`, records the image [[moved]] to
   `TRANSFER_DST_OPTIMAL`, the copy, and the image [[moved]] to `SHADER_READ_ONLY_OPTIMAL`, and waits for the GPU: so
   the staging buffer may be dropped as soon as it returns ([Lesson 15](lesson:15#step-6), Step 6).

@figure encode_bc1

@plan
1. `Gradients.hpp`: three members, each an array of three, one a format: `sources_`, of `std::optional` of
   `Resources::Image`; `expected_`, of vectors of `float`; `bytesPerTexel_`, of `double`. One function, `MakeSources`.
2. `Gradients.cpp`, the unnamed namespace: the size, 2048; the cell, 8; the cells a side, 256; the three formats in an
   array, `VK_FORMAT_R32G32B32A32_SFLOAT`, `VK_FORMAT_R8G8B8A8_UNORM`, `VK_FORMAT_BC1_RGB_UNORM_BLOCK`, and their names
   as text for the log.
3. A function `GradientAt` of a texel's x and y: the README's three waves, in `float`s, as a `glm::vec3`.
4. A function `Pack565` of a colour: `FloatToUnorm()` of red with 5 bits, of green with 6 and of blue with 5, the red
   in the top 5 bits of a 16-bit number, the green in the next 6.
5. A function `EncodeBc1` of a block's 16 texels (texel 4y + x): the smallest and the largest of each channel;
   `color0` is `Pack565` of the largest, `color1` of the smallest. Equal: return `PackBc1Block()` of the two and 16
   codes of 0. Otherwise pack a block of the two with the codes 0, 1, 2, 3 and give it to `DecodeBc1Block()`: its
   first four texels are the four colours. For each texel, the code whose colour has the smallest sum of squared
   differences over the three channels, the lowest code on a tie. Return `PackBc1Block()` of the two colours and the
   16 codes.
6. A function `CellSums` of 2048 x 2048 texels: for each cell, row of cells after row, a `float` that starts at 0 and
   has red + green + blue of each of the cell's texels added to it, the cell's rows in order and each row's texels in
   order; 65536 sums.
7. `MakeSources`: if `HasFamily()` of the GPU and `CompressionFamily::Bc` is false, return `Failed` with
   `ErrorCode::NotSupported` and a sentence. Fill the list of the gradient's texels with `GradientAt`.
8. For each format: its `FormatInfo` from `FindFormat()`; its bytes, `LevelBytes()` of that and 2048 x 2048 x 1; its
   bytes a texel, those bytes as a `double` over 2048 times 2048.
9. Its bytes, and its texels as read back. Wide: the three floats and `1.f`, 16 bytes a texel; read back, the same.
   Packed: each channel `FloatToUnorm()` with 8 bits into one byte, alpha 255; read back, `UnormToFloat()` of that
   byte. BC1: for each block, row of blocks after row, its 16 texels from the gradient, `EncodeBc1`, the 8 bytes into
   the data; read back, `DecodeBc1Block()` of those 8 bytes, texel by texel.
10. `expected_` of the format is `CellSums` of the texels as read back.
11. The image: `ImageBuilder`, extent 2048 by 2048, the format, usage `VK_IMAGE_USAGE_SAMPLED_BIT` and
    `VK_IMAGE_USAGE_TRANSFER_DST_BIT`, its name; built into `sources_`. The staging buffer: `HostBuffer()` of the
    bytes with `VK_BUFFER_USAGE_TRANSFER_SRC_BIT`. The region: `MakeBufferImageCopy()` of the builder's description,
    level 0, [[layer]] 0, one [[layer]].
12. `ImmediateSubmit()` on `SetupPool()`: the image from `VK_IMAGE_LAYOUT_UNDEFINED` to
    `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; `vkCmdCopyBufferToImage` with the region; the image on to
    `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`. A failure is returned. Log the format's name, its bytes and its bytes
    a texel.
13. `Setup`: one more step after `"device"`, `"sources"`, calling `MakeSources()`.

@rules
== Asking, and the gradient
`HasFamily` of the GPU and `CompressionFamily::Bc`, before any image is made; false is `NotSupported` | a device must have every format of at least one [[family]], not of this one (Lesson 51, Step 3). The course's GPU has the BC [[family]], so the refusal never runs here: checked only by reading it.
the gradient as the README gives it, in `float`s, 2π written `6.28318531f` | every check of the three rows reads a texel of it: "The wide row gives the gradient back" expects 34, 13, 241 at (100, 82), texel (676, 1064), where the three waves are 0.1338, 0.0502 and 0.9462.
== The wide and the packed image
wide: red, green, blue and `1.f`, four floats in that order, 16 bytes a texel | "the first component specified in the name of the format is in the lowest memory addresses" (the specification, quoted in Lesson 49, Step 2). Measured, alpha written first: (100, 82) is 255, 34, 13, and the wide row's check, its tile and the packed row's loss fail (run a09).
packed: `VK_FORMAT_R8G8B8A8_UNORM`, each channel `FloatToUnorm(value, 8)`, alpha 255 | rounding to the nearest loses as much above as below. Measured, cut off by a cast: "What 8 bits lose is centred on grey" fails, the panel's mean 0.4687 (run a07) for the finished app's 0.4997 (`renders/loss.sh`, `renders/loss.out`: shadertool's own measure of the finished app's picture). Measured, the image made `R8G8B8A8_SRGB`: (100, 250) reads 4, 1, 224 for 34, 13, 241, and three checks fail (run a08): the bytes of an `_SRGB` format hold "the sRGB encoding of light", and a read decodes them (Lesson 49, Step 7).
== The BC1 image
blocks of 4 by 4 texels, row of blocks after row, 8 bytes each; inside a block, texel 4y + x | `PackBc1Block` takes the codes "in that order, texel 4y + x" (`Formats/Compressed.hpp`), and the whole level is copied from the buffer's start, tightly packed (`MakeBufferImageCopy`, Lesson 51, Step 6). Measured, a block's texels taken as 4x + y: every check passes (run a11). The CPU's read-back makes the same mistake's image its truth, so the sums agree; the gradient is so smooth that a block turned on its diagonal loses little more; and every texel the gradient panel reads is its block's texel (0, 0), which the turn leaves in place. Checked only by reading it.
`color0` the largest of each channel and `color1` the smallest, as R5G6B5, `color0` packed first | with color0 > color1 a block has four colours; the other way round, three and black (Lesson 51, Step 4). Measured, the two swapped at the packing: "The BC1 row is made of four-colour blocks" reads black at (215, 360), whose code is 3, and "What BC1 loses stays within its blocks' colours" fails too (run a10).
each texel the code of the nearest of the four colours `DecodeBc1Block` gives | the README's rule; the sums' check (Step 12) decodes with the same function, and "What BC1 loses stays within its blocks' colours" reads how far the texels are from their colours.
the copy's region from `MakeBufferImageCopy` of the image's description: the whole level, in texels | a copy's extent is in texels for a compressed image too (Lesson 51, Step 6). Measured, the extent counted in blocks, 512 by 512: fifteen sixteenths of the image are never written, 63502 of the BC1 read's 65536 sums come out wrong, and the three checks of the BC1 row fail (run a12).
== Bytes, and the read-back
bytes a texel: `LevelBytes` of the format and 2048 x 2048 x 1, as a `double`, over 2048 × 2048 | Step 11 draws the bytes bars from it. Measured: a block's bytes taken as a texel's, BC1's bar is 16 times too long and "BC1's bytes bar stops at a thirty-second" fails (run a04); every format taken to have blocks of 16 texels, "RGBA8's bytes bar reaches a quarter" fails (run a05); divided as whole numbers, BC1's half a byte is 0 and "BC1's bytes bar reaches a thirty-second" fails (run a13).
`expected_`: `CellSums` of the texels as a shader reads them back, in the shader's order | Step 12 compares the shader's sums with these, to 1e-4 a value for the two formats whose values the CPU knows exactly. A sum made from the gradient's floats for every format would be wrong for the packed image by up to half a 255th a value.
each image sampled and transfer destination, left in `SHADER_READ_ONLY_OPTIMAL`; the staging buffer transfer source | the copy writes the image ("dstImage must have been created with the VK_IMAGE_USAGE_TRANSFER_DST_BIT usage flag set", `VUID-vkCmdCopyBufferToImage-dstImage-00177`) from the buffer (`VUID-vkCmdCopyBufferToImage-srcBuffer-00174`), and Step 10's set names the layout the shader reads the image in. Lesson 57, Step 9 measured a sampled image left in another layout: stage 4 stops. Not measured again here.

@checks Still stage 3: the shader is Step 10's.

@hint
`Formats::FloatToUnorm`, `UnormToFloat` and `FindFormat` come with `Formats/Formats.hpp` and `Formats/FormatTable.hpp`;
`LevelBytes`, `HasFamily`, `PackBc1Block` and `DecodeBc1Block` with `Formats/Compressed.hpp`. `DecodeBc1Block` takes a
`std::span<const std::byte, 8>` and `false` (no alpha), and returns 16 `TexelValue`s whose `rgba` holds four numbers
from 0 to 1. The device's GPU is `Device().PhysicalHandle()`. `glm::min` and `glm::max` of two `glm::vec3` work channel
by channel. `std::memcpy` puts four floats, or a block's 8 bytes, into a `std::vector<std::byte>`. The trap: the
texels as read back are not the gradient for two of the three formats: keep a second list, and sum that.

@pseudo
constants: kSize 2048, kCell 8, kCells 256
           kFormats = R32G32B32A32_SFLOAT, R8G8B8A8_UNORM,
                      BC1_RGB_UNORM_BLOCK; kNames, the same as text

GradientAt(x, y): u = x / 2047, v = y / 2047, tau = 6.28318531
    return (0.5 + 0.45 sin(tau (1.5 u + 0.3 v)),
            0.5 + 0.45 sin(tau (v + 0.2 u) + 1),
            0.5 + 0.45 sin(tau (0.8 u - 0.6 v) + 2))

Pack565(c): FloatToUnorm(c.r, 5) << 11 | FloatToUnorm(c.g, 6) << 5
            | FloatToUnorm(c.b, 5)

EncodeBc1(texels[16]):
    low, high = the smallest and largest of each channel
    color0 = Pack565(high); color1 = Pack565(low); codes = 16 zeros
    if color0 == color1: return PackBc1Block(color0, color1, codes)
    palette = DecodeBc1Block(PackBc1Block(color0, color1, {0,1,2,3}))
    for each texel i: codes[i] = the code 0..3 whose palette colour
        is nearest (squared differences of r, g, b; the first wins)
    return PackBc1Block(color0, color1, codes)

CellSums(texels): for cy, cx in 0..255: s = 0 (a float)
        for dy, dx in 0..7: t = texel (8 cx + dx, 8 cy + dy)
            s += t.r + t.g + t.b
        sums[cy * 256 + cx] = s

MakeSources:
    if not HasFamily(Device().PhysicalHandle(), Bc):
        return Failed(NotSupported, "this GPU has no BC formats ...")
    exact[y * 2048 + x] = GradientAt(x, y), every texel
    for each format k:
        info = *FindFormat(kFormats[k])
        bytes = LevelBytes(info, {2048, 2048, 1})
        bytesPerTexel_[k] = double(bytes) / (2048.0 * 2048)
        data = bytes bytes; readBack = 2048 * 2048 vec3
        wide:   texel i: memcpy {r, g, b, 1.f}; readBack[i] = exact[i]
        packed: texel i, channel c: stored = FloatToUnorm(value, 8)
                data[4 i + c] = stored; data[4 i + 3] = 255
                readBack[i][c] = UnormToFloat(stored, 8)
        BC1:    block (bx, by): its 16 texels of exact, texel 4y + x
                block = EncodeBc1(them); memcpy to 8 (by * 512 + bx)
                readBack of the 16 = DecodeBc1Block(block, false)
        expected_[k] = CellSums(readBack)
        builder = ImageBuilder: 2048 x 2048, kFormats[k],
                  usage SAMPLED | TRANSFER_DST, name kNames[k]
        builder.Build(Device(), Allocator()).MoveInto(sources_[k])
        staging = HostBuffer(Device(), Allocator(), data,
                             TRANSFER_SRC, "staging")
        region = MakeBufferImageCopy(builder.Desc(), 0, 0, 1)
        ImmediateSubmit(Device(), SetupPool(), record:
            TransitionImage(UNDEFINED -> TRANSFER_DST)
            vkCmdCopyBufferToImage(staging, image, TRANSFER_DST, region)
            TransitionImage(TRANSFER_DST -> SHADER_READ_ONLY))
        log: name, bytes, "%.1f bytes a texel"
    return Ok

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the three images are first made at Step 10.

## Step 10 · The read: 64 texels in, one sum out {think}

@job
A new file, `Source/Shaders/read.comp`, and two more steps of `Setup`, `"sets"` and `"reader"`. The shader is the work
that will be timed: one invocation reads a cell of 8 by 8 texels of the source whole and writes one `float`, the sum of
their red, green and blue. `"sets"` makes what the shader reads and writes through: a sampler that takes texels as
they are, a buffer for the 65536 sums that the CPU can read back, a set layout, and one set a format, each naming that
format's image and the same buffer. `"reader"` counts the groups, checks them against the device's limits and builds
the pipeline. Nothing dispatches it yet: Step 12 does. A dispatch past a limit is `NotSupported`, with the limit's
sentence.

@idea
1. **A kernel that only reads.** To see what a format's bytes cost, the kernel must do as little else as it can: 64
   texels in, 3 adds a texel, 4 bytes out. The source is 64 MiB, 16 MiB or 2 MiB; the sums are 256 KiB, whatever the
   format. What changes from format to format is the bytes read, and whatever the GPU must do to turn them into four
   floats.
2. **`texelFetch`, not a filter.** `texelFetch` reads one texel by its whole-number coordinates, level 0, as the image
   holds it. It compiles to `OpImageFetch`, which stage 3 looks for; `texture` and `textureLod` compile to a sampling
   instruction, with the sampler's filter in the way.
3. **One invocation a cell.** Invocation (x, y) is cell (x, y), texels (8x, 8y) to (8x + 7, 8y + 7), read row by row.
   Its sum goes to place y × 256 + x of the buffer: the order Step 9's `CellSums` used. An invocation past the last
   cell returns: none is, at 256 by 256 cells and groups of 8 by 8, but the shader does not count on that.
4. **One set layout, three sets.** The three images are read by the same shader, so one set layout serves: a combined image
   sampler at binding 0 and a storage buffer at binding 1 (`DescriptorSetLayoutBuilder`,
   [Lesson 30](lesson:30#step-11), Step 11). `DescriptorAllocator` ([Lesson 30](lesson:30#step-18), Step 18) hands
   out one set a format, and `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Step 11) writes each: its image's
   view with the sampler, in the layout Step 9 left it in, and the one sums buffer. The pool is sized now for the
   fourth set, Step 11's, the largest: three sampled images, a storage image and a storage buffer.
5. **A buffer the CPU reads back.** `BufferBuilder` ([Lesson 15](lesson:15#step-10), Step 10) with
   `MemoryUsage::HostCached`, the memory for what the CPU reads back ([Lesson 11](lesson:11#step-5), Step 5); storage
   usage for the shader, and transfer destination for the fill Step 12 records.
6. **The groups, checked before anything is recorded.** `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) rounds
   256 by 256 cells up into groups of 8 by 8: 32 by 32. `ValidateDispatch` ([Lesson 55](lesson:55#step-11), Step 11)
   checks them against the GPU's limits, which `QueryComputeLimits` ([Lesson 55](lesson:55#step-10), Step 10) reads:
   `vkCmdDispatch` returns nothing, so a driver cannot report a dispatch past a limit (Lesson 55, Step 6 measured a
   driver making pipelines past a limit without a word). `ComputePipelineBuilder` ([Lesson 55](lesson:55#step-13), Step 13) builds the pipeline from the shader's
   file and the set layout.

@figure cells

@plan
1. `read.comp`: GLSL version 450; local size 8 by 8; at set 0, binding 0, `source`, a `sampler2D`; at binding 1, a
   `writeonly` buffer block, `std430`, holding one array of `float`, `sums`. A constant `int`, the cell, 8.
2. `main`: the cells a side are `textureSize()` of the source at level 0, over the cell; the invocation's cell is the
   global invocation [[id]]'s x and y. Past the last cell either way: return.
3. A `float` sum from 0; for each of the cell's 8 rows, for each of its 8 texels: `texelFetch()` of the source at the
   cell times 8 plus the place in the cell, level 0; add its red + green + blue to the sum.
4. Store the sum at the cell's y times the cells across, plus its x.
5. `Gradients.hpp`: the members `sampler_`, `sums_`, `readLayout_`, `sets_`, `reader_`, each an `std::optional` (of
   `Resources::Sampler`, `Resources::Buffer`, `Descriptors::DescriptorSetLayout`, `Descriptors::DescriptorAllocator`,
   `Pipelines::Pipeline`); `readSets_`, three `VkDescriptorSet`; `readGroups_`, a `Pipelines::DispatchSize`; the
   functions `MakeSets` and `MakeReader`.
6. `MakeSets`: the sampler from `SamplerBuilder`, filter `Filter::Nearest`, address mode `AddressMode::ClampToEdge`.
   The sums buffer from `BufferBuilder`: 65536 times the size of a `float`, usage
   `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT` and `VK_BUFFER_USAGE_TRANSFER_DST_BIT`, memory `MemoryUsage::HostCached`.
7. The set layout from `DescriptorSetLayoutBuilder`: binding 0 `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER`, binding 1
   `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`, both for the compute stage.
8. The allocator from `DescriptorAllocatorBuilder`: 4 sets a pool; a set of up to 3 combined image samplers, 1
   storage image and 1 storage buffer.
9. For each format: `Allocate()` a set of that set layout into `readSets_`; with a `DescriptorWriter`, `WriteImage()` at
   binding 0, the source's `View()`, the sampler, `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`, and `WriteBuffer()` at
   binding 1, the sums buffer whole; `Update()` the set.
10. `MakeReader`: `readGroups_` is `DispatchFor()` of 256 x 256 x 1 cells for groups of 8 x 8 x 1. If
    `ValidateDispatch()` of them against `QueryComputeLimits()` of the GPU returns any message, return `Failed` with
    `ErrorCode::NotSupported` and the first.
11. Return the pipeline from `ComputePipelineBuilder`: the shader at `ShaderPath()` of `"Shaders/read.comp"`, the
    set layout; built into `reader_`.
12. `Setup`: two more steps, `"sets"` and `"reader"`.

@rules
the file `Source/Shaders/read.comp`, local size 8 by 8 | the spec's `shader` line names it for stage 3; the app counts its groups for 8 by 8.
each texel read with `texelFetch`, level 0 | stage 3's "The read takes each texel as it is stored" looks for `OpImageFetch`. Measured, `textureLod` at each texel's centre: `RunApps` stops at stage 3 (run a03).
all 64 texels of the cell, rows of the cell in order, red + green + blue of each added to one `float` | the tiles' three checks (Step 12) compare every sum with `CellSums`'. Measured, the cell's first texel fetched 64 times in place of its 64 texels: the median run takes about a millisecond, 0.80, 0.76 and 1.25 ms for the three formats, and all three tiles are red (run a01).
sum k at cell (k mod 256, k / 256): place y × cells across + x | the CPU's sums are in that order (Step 9). A sum in another place is compared with another cell's.
binding 0 a `sampler2D`, binding 1 a `std430` buffer of `float`s; the set layout a combined image sampler and a storage buffer, both for the compute stage | the README's bindings: the pipeline is made from this shader and this set layout, and each of the shader's two declarations must find a binding of its type there. No run here makes a binding of another type: checked only by reading it.
each image written into its set with `SHADER_READ_ONLY_OPTIMAL` | the layout Step 9 left the image in: a descriptor names the layout its image is in when the shader reads it. Lesson 57, Step 9 measured a set naming a layout its image was not in: stage 4 fails (run a11 there). Not measured again here.
the sums buffer: 65536 floats; storage and transfer-destination usage; `HostCached` | the shader stores to it ("the buffer member of each element of pBufferInfo must have been created with the VK_BUFFER_USAGE_STORAGE_BUFFER_BIT usage flag set", `VUID-VkWriteDescriptorSet-descriptorType-00331`), Step 12 fills it ("dstBuffer must have been created with the VK_BUFFER_USAGE_TRANSFER_DST_BIT usage flag set", `VUID-vkCmdFillBuffer-dstBuffer-00029`) and reads it on the CPU.
the groups: `DispatchFor` of 256 x 256 x 1 for 8 x 8 x 1, checked with `ValidateDispatch` | 32 by 32 groups cover every cell. Measured, the groups counted for 128 cells across: half the sums are never written, and all three tiles are red, 32768 of 65536 sums wrong each (run a02).

@checks

@hint
`Resources::SamplerBuilder` is in `Resources/Sampler.hpp`; the descriptor classes in
`Descriptors/DescriptorSetLayout.hpp`; `DispatchFor`, `ValidateDispatch` and `QueryComputeLimits` in
`Pipelines/Compute.hpp`; `ComputePipelineBuilder` in `Pipelines/GraphicsPipelineBuilder.hpp`. In GLSL,
`gl_GlobalInvocationID.xy` is a `uvec2`: `ivec2(...)` it. `textureSize(source, 0)` is an `ivec2`. `VK_WHOLE_SIZE` is
"the buffer whole" for `WriteBuffer`. The trap: the cell's first texel is the cell times 8, not the cell.

@pseudo
read.comp:
    #version 450; local size 8 x 8
    binding 0: sampler2D source
    binding 1: std430 writeonly buffer Sums { float sums[]; }
    kCell = 8
    main:
        cells = textureSize(source, 0) / kCell
        cell = ivec2(global invocation id .xy)
        if cell.x >= cells.x or cell.y >= cells.y: return
        sum = 0.0
        for dy in 0..7: for dx in 0..7:
            texel = texelFetch(source, cell * kCell + (dx, dy), 0)
            sum += texel.r + texel.g + texel.b
        sums[cell.y * cells.x + cell.x] = sum

MakeSets:
    sampler_ = SamplerBuilder: Nearest, ClampToEdge, name "texels"
    sums_ = BufferBuilder: size 65536 * sizeof(float),
            usage STORAGE_BUFFER | TRANSFER_DST, HostCached, "sums"
    readLayout_ = DescriptorSetLayoutBuilder:
            0 COMBINED_IMAGE_SAMPLER, 1 STORAGE_BUFFER, COMPUTE
    sets_ = DescriptorAllocatorBuilder: 4 sets a pool; a set of
            3 COMBINED_IMAGE_SAMPLER, 1 STORAGE_IMAGE, 1 STORAGE_BUFFER
    for each format k:
        readSets_[k] = sets_->Allocate(*readLayout_)
        DescriptorWriter
            .WriteImage(0, sources_[k]->View(), sampler,
                        SHADER_READ_ONLY, COMBINED_IMAGE_SAMPLER)
            .WriteBuffer(1, sums, 0, VK_WHOLE_SIZE, STORAGE_BUFFER)
            .Update(Device(), readSets_[k])

MakeReader:
    readGroups_ = DispatchFor({256, 256, 1}, {8, 8, 1})
    problems = ValidateDispatch(readGroups_, {8, 8, 1},
                   QueryComputeLimits(Device().PhysicalHandle()))
    if any: return Failed(NotSupported, problems.front())
    reader_ = ComputePipelineBuilder
        .SetShader(ShaderPath("Shaders/read.comp"))
        .AddDescriptorSetLayout(*readLayout_).Build(Device())

@mine

@seen Every stage runs now, and the picture is still Step 8's: one colour. The one check that passes reads the background where BC1's bytes bar must stop; the other ten read the same colour where they expect something drawn.

## Step 11 · The picture: three rows, their bars and their tiles {think}

@job
A new file, `Source/Shaders/show.comp`, two more steps of `Setup`, `"report"` and `"picture"`, and the frame's
dispatch and blit. `show.comp` draws the 512 by 512 picture: for each format a row with the whole gradient as that
format gives it back, a corner of it four times larger showing what the format lost, the check's tile, the bytes bar
and the time bar. `"report"` turns what the app knows about each format into what the shader draws, three rows of
16 bytes in a buffer: the two bars' lengths in pixels and the verdict. `"picture"` makes the picture's image, the
shader's set and its pipeline. Each frame the shader draws the picture, and the frame blits it onto the middle of the
cleared target. A target smaller than the picture is refused, `InvalidArgument`. The times and the verdicts are
Step 12's: until then every time bar is empty and every tile says "not checked".

@idea
1. **A count made visible.** `RunApps` reads pixels. A number the app worked out, bytes a texel, a time, whether
   65536 sums were right, reaches a check only if the app draws it. So each becomes a bar or a tile at a place the
   README fixes, and the checks read those pixels.
2. **The report: one struct, laid out twice.** The shader reads a `std430` block of three rows, each a `float`, a
   `float`, a `uint` and a `uint`: 16 bytes a row, no padding anywhere. The C++ `Report` is the same fields in the
   same order. The bars' lengths are worked out on the CPU, in pixels: 448 for 16 bytes a texel, and 448 for the
   slowest format's time. The shader only compares a pixel's place with a length.
3. **`HostBuffer` copies once.** `HostBuffer` (Lesson 15, Step 19) writes the data into the buffer when it makes it:
   so `"report"` runs after the measuring, which is why Step 12 puts its step before this one in `Setup`.
4. **The whole gradient, and what was lost.** The left panel reads every 8th texel across and every 16th down. A loss
   of half a 255th cannot be seen there, so the right panel takes a corner of the image, texel by texel, four times
   larger, and draws 0.5 + 16 × (this format's value − the wide image's value): grey where nothing was lost, each
   channel lighter or darker where the format gave back more or less.
5. **An image of the app's own, then a blit.** The shader stores to a storage image. The target, with `--window`, is a
   swapchain image without storage usage ([Lesson 37](lesson:37#step-16), Step 16), so the picture is an image of the
   app's own, storage and transfer source, and `vkCmdBlitImage` puts it on the target, converting the format where the
   two differ ([Lesson 56](lesson:56#step-3), Step 3).
6. **Between the clear and the blit, a barrier.** Both write the target. `RecordMemoryBarrier`
   ([Lesson 26](lesson:26#step-25), Step 25) from the clear's write to the blit's makes the second wait for the first.

@figure picture_a

@plan
1. `show.comp`: GLSL version 450; local size 8 by 8; at set 0, bindings 0, 1 and 2, three `sampler2D`s, `wide`,
   `packed` and `blocks`; at binding 3, `picture`, `rgba8`, `writeonly`, an `image2D`; at binding 4, a `readonly`
   buffer block, `std430`, of three `Row`s, a `Row` being a `float` `bytesBar`, a `float` `timeBar`, a `uint`
   `verdict` and a `uint` `unused`.
2. Constants: the README's six colours, each over 255; the corner's first texel, (1000, 600); the gain, 16.
3. A function `Fetch` of a format, 0 to 2, and a texel: `texelFetch()` of that format's sampler at the texel, level 0,
   its `.rgb`.
4. `main`: the pixel is the global invocation [[id]]'s x and y; outside 512 by 512, return. The colour starts as the
   background. The format is (y − 16) / 168; the place in the row, (y − 16) less 168 times the format.
5. From y 16 on and for formats 0 to 2, the first that holds: in the row's first 128 lines and x 16 to 271, `Fetch`
   of the format at texel (8 (x − 16) + 4, 16 × the place + 8). In the first 128 lines and x 288 to 495: the texel is
   the corner plus ((x − 288), the place) / 4; the colour is 0.5 + the gain × (`Fetch` of the format less `Fetch` of
   format 0), clamped to 0 to 1. In lines 136 to 155 and x 16 to 31: the verdict's colour, right for 1, wrong for 2,
   unchecked otherwise. In lines 136 to 143, x from 40, and x − 40 below the row's `bytesBar`: the bytes colour. In
   lines 148 to 155, x from 40, and x − 40 below `timeBar`: the time colour.
6. `imageStore()` the colour at the pixel, alpha 1.
7. `Gradients.hpp`: the struct `Report`, public, holding three `Row`s as the shader's; the members `milliseconds_`
   (three `double`) and `verdicts_` (three `uint32_t`), all zero until Step 12; `report_`, `picture_`, `showLayout_`,
   `shower_`, `showSet_`, `showGroups_`; the functions `MakeReport` and `MakePicture`.
8. `MakeReport`: a `Report` of zeros. The slowest time is the largest of `milliseconds_`. For each format: its
   `bytesBar` is 448 times its bytes a texel over 16; its `timeBar`, 448 times its time over the slowest, or 0 when the
   slowest is 0; its verdict from `verdicts_`. Return `HostBuffer()` of that one `Report`, storage-buffer usage, into
   `report_`.
9. `MakePicture`: a target narrower or lower than 512 is `InvalidArgument`. The picture from `ImageBuilder`: 512 by
   512, `VK_FORMAT_R8G8B8A8_UNORM`, usage `VK_IMAGE_USAGE_STORAGE_BIT` and `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`.
10. The set layout: bindings 0 to 2 combined image samplers, 3 a storage image, 4 a storage buffer, compute stage. One
    set of it from Step 10's allocator. Written: the three sources' views with the sampler in
    `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`; the picture's view, no sampler, `VK_IMAGE_LAYOUT_GENERAL`; the report,
    the size of a `Report`.
11. `showGroups_` is `DispatchFor()` of 512 x 512 x 1 for 8 x 8 x 1; the pipeline from `"Shaders/show.comp"` and the
    set layout, into `shower_`.
12. `Setup`: two more steps, `"report"` then `"picture"`.
13. `ExecuteIteration`, before the target's part: the picture from `VK_IMAGE_LAYOUT_UNDEFINED` to
    `VK_IMAGE_LAYOUT_GENERAL`; bind the pipeline and the set; `vkCmdDispatch` of `showGroups_`; the picture on to
    `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`.
14. After the clear: `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_CLEAR_BIT` with
    `VK_ACCESS_2_TRANSFER_WRITE_BIT` to `VK_PIPELINE_STAGE_2_BLIT_BIT` with `VK_ACCESS_2_TRANSFER_WRITE_BIT`. Then
    `vkCmdBlitImage`: the picture whole, onto the square of its own size in the middle of the target,
    `VK_FILTER_NEAREST`.

@rules
== The shader
the file `Source/Shaders/show.comp`; three `sampler2D`s at bindings 0 to 2 in the order wide, packed, BC1; `rgba8` `writeonly` `image2D` at 3; the report at 4 | the README's bindings: the set `"picture"` writes names the three images in that order, and the rows are in it.
row k from y 16 + 168 k; the gradient panel at x 16 to 271, its pixel (i, j) texel (8 i + 4, 16 j + 8) | the checks read fixed pixels: (100, 82), (100, 250) and (215, 360) are texels (676, 1064), (676, 1064) and (1596, 136) of the three images.
the loss: 0.5 + 16 × (the format's value − the wide image's), clamped, at x 288 to 495, texel (1000 + i / 4, 600 + j / 4) | "What 8 bits lose is centred on grey" reads its mean, 0.4997, and "What BC1 loses stays within its blocks' colours" how much it scatters, 0.0655 (both in `renders/loss.out`).
the tile at x 16 to 31, lines 136 to 155 of the row: `A3BE8C` for verdict 1, `BF616A` for 2, `4C566A` otherwise | the three checks of the tiles read (23, 160), (23, 328) and (23, 496) for 163, 190, 140 exactly.
the bytes bar from x 40, lines 136 to 143, drawn where x − 40 is below its length; the time bar the same at lines 148 to 155 | the bytes bars' three checks read (151, 323), (53, 491) and (54, 491): 448 × 4 / 16 is 112 pixels, x 40 to 151; 448 × 0.5 / 16 is 14, x 40 to 53, and x 54 is background.
== The report
`Report`: three rows of `float`, `float`, `uint32_t`, `uint32_t`, in the shader's order | the shader reads the bytes by `std430`: 16 bytes a row, the verdict at byte 8 of each. A field out of place puts a bar's length where the verdict is read.
`bytesBar` 448 × bytes a texel / 16; `timeBar` 448 × the time / the slowest, 0 when there is no time yet | the bytes bars' checks, above. No check reads a time bar: a time changes from run to run (Step 5).
`"report"` after the measuring, `HostBuffer` after the `Report` is filled | `HostBuffer` writes the data when it makes the buffer. At this step the report holds no time and no verdict: the tiles are `4C566A`.
== The picture and the frame
the picture: 512 by 512, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer source | the shader stores to it ("the imageView member of each element of pImageInfo must have been created with the VK_IMAGE_USAGE_STORAGE_BIT usage flag set", `VUID-VkWriteDescriptorSet-descriptorType-00339`) and the blit reads it ("srcImage must have been created with the VK_IMAGE_USAGE_TRANSFER_SRC_BIT usage flag set", `VUID-vkCmdBlitImage-srcImage-00219`); `rgba8` in the shader is this format.
the picture in `GENERAL` for the dispatch, then `TRANSFER_SRC_OPTIMAL` for the blit | a storage image is written in `GENERAL` (Lesson 56, Step 3), and the blit names the layout its source is in. Lesson 57, Step 9 measured a storage image never [[moved]] to `GENERAL` and a blit's source never [[moved]] to `TRANSFER_SRC_OPTIMAL`: stage 4 stops both times. Not measured again here.
the barrier from the clear to the blit | both write the target, and nothing else orders them. Lesson 56, Step 12 measured the same barrier left out: stage 4 fails on a `WRITE_AFTER_WRITE` hazard reported at `vkCmdBlitImage`. Not measured again here.
the blit onto the middle of the target, at the picture's own size, `VK_FILTER_NEAREST` | every check reads a pixel of the picture at its own place: at 512 by 512 the middle is (0, 0). A blit to another size would [[move]] every one of them.
a target smaller than 512 by 512 refused, `InvalidArgument` | the blit would reach past the target's edge: refused at once, with a sentence. No run here asks for a smaller target: checked only by reading it.

@checks

@hint
`VkImageBlit` has two corners for the source and two for the destination, `srcOffsets` and `dstOffsets`: the second
corner is one past the last pixel, and its z is 1. The middle of the target starts at (the target's width − 512) / 2.
In the shader, test y against 16 before trusting the format: for y 0 to 15, y − 16 is negative, and (y − 16) / 168
rounds towards zero, to row 0, with a place in the row below 0: the gradient panel would fetch a texel above the image. `HostBuffer` has a form that takes a `std::span` of any plain struct:
`std::span<const Report>(&report, 1u)`. The trap is the order of `Setup`'s steps: `"report"` must come before
`"picture"`, which writes the report's buffer into the set.

@pseudo
show.comp:
    #version 450; local size 8 x 8
    bindings 0..2: sampler2D wide, packed, blocks
    binding 3: rgba8 writeonly image2D picture
    struct Row { float bytesBar; float timeBar; uint verdict;
                 uint unused; }
    binding 4: std430 readonly buffer Report { Row rows[3]; } report
    colours / 255: background (30, 34, 42), bytes (94, 129, 172),
        time (235, 203, 139), right (163, 190, 140),
        wrong (191, 97, 106), unchecked (76, 86, 106)
    kCorner = (1000, 600); kGain = 16
    Fetch(format, texel): texelFetch(that format's sampler, texel, 0).rgb
    main:
        p = ivec2(global id .xy); if p outside 512 x 512: return
        colour = background
        format = (p.y - 16) / 168; y = (p.y - 16) - 168 * format
        if p.y >= 16 and format < 3:
            if y < 128 and 16 <= p.x < 272:
                colour = Fetch(format, (8 * (p.x - 16) + 4, 16 * y + 8))
            else if y < 128 and 288 <= p.x < 496:
                texel = kCorner + (p.x - 288, y) / 4
                colour = clamp(0.5 + kGain * (Fetch(format, texel)
                                              - Fetch(0, texel)), 0, 1)
            else if 136 <= y < 156 and 16 <= p.x < 32:
                colour = right, wrong or unchecked, by rows[format].verdict
            else if 136 <= y < 144 and p.x >= 40
                    and p.x - 40 < rows[format].bytesBar: colour = bytes
            else if 148 <= y < 156 and p.x >= 40
                    and p.x - 40 < rows[format].timeBar: colour = time
        imageStore(picture, p, vec4(colour, 1))

MakeReport:
    report = Report{}; slowest = the largest of milliseconds_
    for each format k:
        rows[k].bytesBar = 448 * bytesPerTexel_[k] / 16
        rows[k].timeBar = slowest > 0 ? 448 * milliseconds_[k] / slowest
                                      : 0
        rows[k].verdict = verdicts_[k]
    report_ = HostBuffer(Device(), Allocator(), span of the one
                         report, STORAGE_BUFFER, "report")

MakePicture:
    if TargetWidth() < 512 or TargetHeight() < 512:
        return Failed(InvalidArgument, "the target must be at least ...")
    picture_ = ImageBuilder: 512 x 512, R8G8B8A8_UNORM,
               usage STORAGE | TRANSFER_SRC, "picture"
    showLayout_ = 0, 1, 2 COMBINED_IMAGE_SAMPLER; 3 STORAGE_IMAGE;
                  4 STORAGE_BUFFER; all COMPUTE
    showSet_ = sets_->Allocate(*showLayout_)
    writer: k = 0..2: WriteImage(k, sources_[k]->View(), sampler,
                                 SHADER_READ_ONLY, COMBINED_IMAGE_SAMPLER)
            WriteImage(3, picture_->View(), no sampler, GENERAL,
                       STORAGE_IMAGE)
            WriteBuffer(4, report, 0, sizeof(Report), STORAGE_BUFFER)
            Update(Device(), showSet_)
    showGroups_ = DispatchFor({512, 512, 1}, {8, 8, 1})
    shower_ = ComputePipelineBuilder: "Shaders/show.comp", showLayout_

Setup: ... "reader", then "report", "picture"

ExecuteIteration, after the begin:
    TransitionImage(cb, picture, colour, UNDEFINED -> GENERAL)
    shower_->Bind(cb); bind showSet_ at the compute point
    vkCmdDispatch(cb, showGroups_)
    TransitionImage(cb, picture, GENERAL -> TRANSFER_SRC)
  after the clear:
    RecordMemoryBarrier(cb, CLEAR, TRANSFER_WRITE -> BLIT, TRANSFER_WRITE)
    x0 = (TargetWidth() - 512) / 2; y0 = (TargetHeight() - 512) / 2
    blit: src (0, 0, 0)..(512, 512, 1), dst (x0, y0, 0)..(x0 + 512,
          y0 + 512, 1), colour, level 0, layer 0, one layer
    vkCmdBlitImage(cb, picture, TRANSFER_SRC, target, TRANSFER_DST,
                   the blit, NEAREST)

@mine

@seen The three rows are there: the gradient three times, the wide row's loss flat grey, the packed row's a fine grain, BC1's in blocks; the bytes bars at 448, 112 and 14 pixels. No time bar yet, and the three tiles are `4C566A`, "not checked": the three checks of the tiles are the ones that fail.

## Step 12 · The measuring, and its check {think}

@job
`Gradients.hpp` and `Gradients.cpp` again: one option, `--runs`, and one more step of `Setup`, `"measure"`, placed
before `"report"`. For each format it runs the read once without timing it, then `--runs` times with the CPU's clock
around each run, and keeps the median. Then it reads the sums back and compares every one with Step 9's: the format's
verdict is 1 when all 65536 match and 2 when any does not. It logs, for each format, the MiB read a pass, the median
and the GB/s that makes, and the check's result. Its inputs: `--runs` (5); its results: `milliseconds_` and
`verdicts_`, which Step 11's report draws. `--runs 0` is refused, `InvalidArgument`; a submission that fails comes back
as it was.

@idea
1. **A clock around the whole run.** The engine's timer for the GPU's own time is [Lesson 80](lesson:80)'s. Until
   then the honest clock is the CPU's: `std::chrono::steady_clock` read before `ImmediateSubmit` and after it returns.
   `ImmediateSubmit` (Lesson 15, Step 16) records, submits and waits for the fence, so the time holds all of that and
   the dispatch. The work is made long, milliseconds, so that the rest is small beside it. The figure is one run.
2. **One run first, not timed.** The first run of each format's read took longer than the runs after it (Step 5
   measured it, without telling why; that run also holds station 5's fill), so it is thrown away.
3. **The median of several.** On a busy machine a run now and then takes far longer than the others. The median of
   five ignores one or two such runs; a mean would carry them.
4. **A time counts only if the work was done.** A read that skips texels is fast and wrong (Step 6, run a01). So after
   the timed runs the CPU compares every sum the shader wrote with its own.
5. **Every sum starts as a NaN.** The three formats write the same buffer. A cell the second format's run never wrote
   would still hold the first format's sum, which may be near enough to pass. So before each format's first run,
   `vkCmdFillBuffer` fills the buffer with the bits `0xFFFFFFFF`, which as a `float` is a NaN: a NaN compares false
   with everything, and a sum nobody wrote is counted wrong.
6. **Two barriers, and an invalidate.** Between the fill and the shader's writes to the same buffer, one for the buffer:
   `RecordMemoryBarrier` (Lesson 26, Step 25) from the transfer's write to the compute shader's. After the dispatch,
   one from the shader's writes to the host's reads. And `Invalidate` ([Lesson 16](lesson:16#step-13), Step 13)
   before the CPU reads the mapped memory, for memory that is not coherent.
7. **How close is right.** The CPU knows the wide and the packed image's values exactly, so a value may differ by
   1e-4: room for sums rounded differently, far less than a texel. BC1 is decoded by the GPU, which rounds its own way,
   up to 1.4 of 255 from the rule here ([Lesson 51](lesson:51#step-5), Step 5): there a value may differ by 2 of 255,
   Lesson 51's own allowance. A sum is 192 values.

@figure clock

@plan
1. `Gradients.hpp`: a member `runs_`, a `uint32_t`, 5; the function `Measure`.
2. The constructor: `AddOption()` of `"runs"`, a line of help, and `runs_`.
3. `Setup`: the step `"measure"`, between `"reader"` and `"report"`.
4. `Measure`: `runs_` of 0 is `InvalidArgument`, with a sentence. Then for each format:
5. A lambda that records one run into a command buffer: bind the reader; bind the format's set at the compute point;
   `vkCmdDispatch` of `readGroups_`; `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` with
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to `VK_PIPELINE_STAGE_2_HOST_BIT` with `VK_ACCESS_2_HOST_READ_BIT`.
6. The first run, one `ImmediateSubmit()` on `SetupPool()`: `vkCmdFillBuffer` of the whole sums buffer with
   `0xFFFFFFFFu`; `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT` with
   `VK_ACCESS_2_TRANSFER_WRITE_BIT` to the compute shader stage with `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`; then the
   run. A failure is returned.
7. `runs_` times: the clock's time; `ImmediateSubmit()` of the run alone, a failure returned; the clock again; the
   difference in milliseconds, as a `double`, onto a list.
8. Sort the list; `milliseconds_` of the format is its middle entry, the one at half its size.
9. `Invalidate()` the sums buffer, a failure returned. What a sum may differ by: 192 times 2 / 255 when the format's
   `FormatInfo` says `compressed`, 192 times 1e-4 otherwise. Count the sums whose difference from `expected_` is not
   within that, written so that a NaN counts; keep the largest difference.
10. `verdicts_` of the format: 1 when none is wrong, 2 otherwise.
11. Log at Info the format's name, the MiB read a pass, the median in ms and the GB/s (the bytes a pass over the
    milliseconds times 1e6); then at Info the number of sums, "sums right" and the largest difference, or at Error the
    number wrong, "of", the number of sums, "sums wrong".

@rules
== The timing
`--runs`, default 5; 0 refused, `InvalidArgument` | the README's option. With no run there is no median.
one run not timed, then `--runs` runs, each one `ImmediateSubmit` with `steady_clock` read before and after it | the README's measuring. No check reads a time, so none sees this: measured, with no untimed run and the mean kept, every check passes (run a06). Checked only by reading it.
the median: the sorted list's entry at half its size | the same: no check reads it.
== The check
the fill of every sum with `0xFFFFFFFF` before each format's first run | a cell no run wrote must not pass with another format's sum. Measured, half the groups dispatched (run a02): each of the three formats reports 32768 of 65536 sums wrong, the cells its own runs did not write. That run keeps the fill, so it shows the check counting an unwritten cell, not what the fill adds: no run leaves the fill out with a mistake that skips cells in one format only. The fill itself is checked only by reading it.
the barrier between the fill and the first dispatch | both write the sums, a transfer and then a shader, in one command buffer. Measured, left out: stage 4 fails. FRG's messenger logs the synchronisation checks' `WRITE_AFTER_WRITE` hazard at `vkCmdDispatch` three times, once a format, and lets each call go on; the run ends with "The validation layer reported 3 error(s)" and exit code 1 (run a14; the validation layer is 1.4.357).
the barrier from the shader's writes to the host's reads, and `Invalidate` before the read | a fence orders the CPU after the GPU, not the GPU's writes before the CPU's reads (Lesson 26, Step 6), and memory that is not coherent needs the invalidate (Lesson 16, Step 13). Neither can be seen here: Lesson 26, Step 6 measured that this GPU gives the CPU the writes with the barrier or without it, and that the synchronisation checks do not report it missing; and the course's GPU has one memory type, a coherent one (Lesson 16, Step 5). Checked only by reading them.
a sum wrong unless its difference is within 192 × 1e-4, or 192 × 2 / 255 for BC1; a NaN wrong | the three checks of the tiles, (23, 160), (23, 328) and (23, 496), expect `A3BE8C` exactly. Here the largest differences were 0.0000, 0.0002 and 0.5486, of 0.0192, 0.0192 and 1.506 allowed. The comparison is written as "not within", since a NaN is neither within nor beyond. No run writes it the other way: checked only by reading it.
`verdicts_`: 1 right, 2 wrong | Step 11's shader draws `A3BE8C` for 1 and `BF616A` for 2.
`"measure"` before `"report"` | the report is copied into its buffer when `"report"` runs (Step 11). After it, the measuring would change nothing that is drawn: the picture would stay Step 11's, its tiles `4C566A`.

@checks

@hint
`std::chrono::steady_clock::now()` twice, and `std::chrono::duration<double, std::milli>` of the difference, `.count()`
of it. `std::sort` orders them. The mapped sums are `sums_->MappedData()`, read as `const float*`.
`Formats::FindFormat(format)->compressed` tells BC1 from the others. The trap is the NaN: `d > allowed` is false for a
NaN, so a test written that way counts an unwritten sum as right. Write `!(d <= allowed)`.

@pseudo
Gradients(): ... AddOption("runs", "Timed runs of each ...", runs_)

Setup: ... "reader", then "measure", then "report", "picture"

Measure:
    if runs_ == 0: return Failed(InvalidArgument, "--runs must be ...")
    for each format k:
        record(cb): reader_->Bind(cb); bind readSets_[k] (compute)
                    vkCmdDispatch(cb, readGroups_)
                    RecordMemoryBarrier(cb, COMPUTE_SHADER,
                        SHADER_STORAGE_WRITE -> HOST, HOST_READ)
        ImmediateSubmit(Device(), SetupPool(), cb:
            vkCmdFillBuffer(cb, sums, 0, VK_WHOLE_SIZE, 0xFFFFFFFF)
            RecordMemoryBarrier(cb, ALL_TRANSFER, TRANSFER_WRITE
                -> COMPUTE_SHADER, SHADER_STORAGE_WRITE)
            record(cb))                          (not timed)
        times = empty
        runs_ times: start = steady_clock now
                     ImmediateSubmit(Device(), SetupPool(), record)
                     times += (now - start) in ms
        sort times; milliseconds_[k] = times[size / 2]

        sums_->Invalidate()
        allowed = 3 * 8 * 8 * (compressed ? 2.0 / 255 : 1e-4)
        got = sums_->MappedData() as floats; wrong = 0; worst = 0
        for each sum i: d = |got[i] - expected_[k][i]|
            worst = max(worst, d); if not (d <= allowed): wrong += 1
        verdicts_[k] = wrong == 0 ? 1 : 2
        log Info: name, "%.1f MiB read a pass, median of the runs
            %.2f ms, %.2f GB/s"
        log Info: "<n> sums right, the largest difference %.4f"
            or Error: "<wrong> of <n> sums wrong"

@mine

@seen

## Step 13 · App B: the app, and a cleared target {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Blur.hpp` and `Blur.cpp`. The class `Apps::Blur`
makes a device that can dispatch compute work, and each frame clears the target to the background, `1E222A`, and
leaves it in the layout the framework expects: the same first form as App A's, under another name. Its input is the
command line; its result, a captured frame of one colour. A device that cannot be made comes back from `Setup` as an
error.

@idea
1. **The same skeleton.** `main.cpp` hands `Apps::Blur` to `FRG::Framework::Run`; `Setup` is `RunSteps` with one step,
   `"device"`: a `DeviceFeatureSet` with `ComputeOperations()`, moved into `CreateDevice` (Step 8, and
   [Lesson 37](lesson:37#step-16), Step 16).
2. **The same frame.** Begin; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the clear to `1E222A`; the target
   to its `FinalLayout()`; end; one `Submit`.
3. **Written again, not copied.** The second time is where it sticks: write it from what you remember of Step 8, and
   look only where you are stuck.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Blur.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Blur`.
2. `Blur.hpp`: the class `Blur`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`.
3. `Blur.cpp`: the constructor passes the name `"Blur"` and a one-line brief to `App`.
4. `Setup`: `RunSteps` of one step, `"device"`, as in Step 8.
5. `ExecuteIteration`: as in Step 8: begin, the target to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`, the clear to
   `0x1E222A`, the target to `FinalLayout()`, end, `Submit`.

@rules
the class `Apps::Blur`, derived from `FRG::Framework::App`, in `Source/Blur.hpp` and `Source/Blur.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
a device with `ComputeOperations()` | all three of this app's shaders are compute shaders (Step 8).
the target cleared in `TRANSFER_DST_OPTIMAL`, left in `FinalLayout()`, one `Submit` a frame | Step 8's three rules, for the same reasons.

@checks Stage 3 first looks for `Source/Shaders/tiled.comp`, which Step 16 writes: no check is read until then.

@hint
Everything here is Step 8's, with `Blur` for `Gradients`. If the app builds and `RunApps` stops at stage 3 asking for
`Shaders/tiled.comp`, this step is done.

@pseudo
main(argc, argv): return Run<Apps::Blur>(argc, argv)

Blur(): App("Blur", "A plaid blurred along its rows and ...")

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet; features.ComputeOperations()
              return CreateDevice(move(features)) })

ExecuteIteration(frame): as Step 8's:
    begin; target UNDEFINED -> TRANSFER_DST; clear to FromHex(0x1E222A)
    target -> FinalLayout(); end; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs `Shaders/tiled.comp`, Step 16's.

## Step 14 · The plaid, and four layers for the results {think}

@job
`Blur.hpp` and `Blur.cpp` again: two more steps of `Setup`. `"source"` paints the plaid, 1024 by 1024 texels of four
bytes, on the CPU, makes its image, copies the texels in through a staging buffer, leaves the image ready to be read,
and makes the sampler every shader of this app reads with. `"results"` makes one image of four [[layers]], one for each
way of blurring; a 2D view of each [[layer]], which that way's shader will write through; and a buffer of four counters,
one a way, for the shaders' counts of their reads. Inputs: the README's plaid. Results: the plaid's image, the
sampler, the results image with its description kept, its four views, and the counters' buffer. An object that cannot
be made comes back as its error.

@idea
1. **A picture that shows which way it was blurred.** A plaid has stripes across and stripes down. Blurred along its
   rows, a stripe across stays sharp and a stripe down is spread over 17 texels; blurred along its columns, the other
   way round. So one glance, and one pixel for a check, tells the two ways apart. The thin threads, one texel wide,
   make the spread exact to check: a thread and a stripe in 17 texels give an average no other 17 give.
2. **The plaid's bytes, stored as they are.** Each texel is one of seven colours, chosen by its place in a square of 64
   by 64, the later rule over the earlier. The image is `R8G8B8A8_UNORM`: the bytes are stored and read back as they
   are, over 255. It is uploaded as Step 9's images were: `HostBuffer`, `MakeBufferImageCopy`
   ([Lesson 48](lesson:48#step-11), Step 11), `ImmediateSubmit` with the two [[moves]] and the copy.
3. **Four results, one image.** The four ways' results are the same size and format and are read together by the
   picture's shader. An image with four [[layers]] ([Lesson 48](lesson:48#step-1), Step 1) holds them as one object:
   `SetArrayLayers` on the `ImageBuilder`. The view `Image` makes of itself is then a 2D array of all four
   (`ViewTypeFor`, [Lesson 26](lesson:26#step-17), Step 17): what the picture's shader reads, as a `sampler2DArray`,
   choosing the [[layer]] by number.
4. **A 2D view of each [[layer]], to write through.** A blur's shader stores to an `image2D`: one [[layer]]. A second kind of
   view of the same image gives it that ([Lesson 48](lesson:48#step-5), Step 5): `ImageView::Create`
   ([Lesson 48](lesson:48#step-12), Step 12) with the type 2D and a range of one [[layer]], [[layer]] w for way w. It needs the
   image's description, which is why the builder's is kept. The figure is the image and its five views.
5. **Counters the CPU reads back.** Four `uint`s in a buffer with `MemoryUsage::HostCached`, storage usage for the
   shaders' adds and transfer destination for the fill that zeroes them (Step 17).

@figure layers

@plan
1. `Blur.hpp`: the members `source_` (an `std::optional` of `Resources::Image`), `sampler_`, `resultsDesc_` (a
   `Resources::ImageDesc`), `results_`, `layers_` (an array of four `std::optional` of `Resources::ImageView`) and
   `reads_` (a buffer); the functions `MakeSource` and `MakeResults`.
2. `Blur.cpp`, the unnamed namespace: the size, 1024; a function `PlaidAt` of a texel's x and y that returns its
   colour as the README lists it: with u and v the x and y modulo 64, start from `0x141828` and let each later rule
   that holds replace it.
3. `MakeSource`: a vector of 1024 × 1024 × 4 bytes; for each texel, the three bytes of `PlaidAt`, red first, and 255.
4. The image from `ImageBuilder`: 1024 by 1024, `VK_FORMAT_R8G8B8A8_UNORM`, usage `VK_IMAGE_USAGE_SAMPLED_BIT` and
   `VK_IMAGE_USAGE_TRANSFER_DST_BIT`, into `source_`. A staging `HostBuffer()` of the bytes, transfer source. The
   region from `MakeBufferImageCopy()`: level 0, [[layer]] 0, one [[layer]].
5. `ImmediateSubmit()` on `SetupPool()`: the image to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`, the copy, the image to
   `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`; a failure returned.
6. The sampler from `SamplerBuilder`, `Filter::Nearest`, `AddressMode::ClampToEdge`, into `sampler_`.
7. `MakeResults`: an `ImageBuilder` of 1024 by 1024, `VK_FORMAT_R8G8B8A8_UNORM`, `SetArrayLayers()` of 4, usage
   `VK_IMAGE_USAGE_STORAGE_BIT` and `VK_IMAGE_USAGE_SAMPLED_BIT`; keep its `Desc()` in `resultsDesc_`; build it into
   `results_`.
8. For each way w, 0 to 3: an `ImageViewDesc` of type `VK_IMAGE_VIEW_TYPE_2D` whose range is the colour aspect, level
   0, one level, [[layer]] w, one [[layer]], and whose debug name is `"layer "` and then w; `ImageView::Create()` of the device, the image's handle, `resultsDesc_` and that
   description, into `layers_` at w.
9. The counters from `BufferBuilder`: four times the size of a `uint32_t`, usage `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`
   and `VK_BUFFER_USAGE_TRANSFER_DST_BIT`, `MemoryUsage::HostCached`, into `reads_`.
10. `Setup`: two more steps after `"device"`: `"source"` and `"results"`.

@rules
the plaid as the README lists it, the later rule over the earlier; bytes red, green, blue, 255 | every check of the four panels is an average of 17 of its texels: "Along the rows, a stripe down is spread over 17 texels" expects (4 × `C83C3C` + `FFFFFF` + 12 × `141828`) / 17 at texel (386, 394), which is 76, 46, 57.
the plaid `R8G8B8A8_UNORM`, sampled and transfer destination, left in `SHADER_READ_ONLY_OPTIMAL`; the sampler nearest and clamp to edge | the shaders read it with `texelFetch`, which uses no filter; a combined image sampler still needs a sampler. The layout is the one the blurs' sets name (Step 15).
the results: one image, 1024 by 1024, four [[layers]], `R8G8B8A8_UNORM`, storage and sampled | the blurs store to it and the picture's shader reads it. Measured, made with one [[layer]]: `ImageView::Create` refuses the view of [[layer]] 1 before Vulkan is asked, "the image view '[[layer]] 1' breaks 2 rules" (Lesson 48, Steps 10 and 12), `Setup` fails at `"results"`, and stage 4 stops with exit code 1 (run b09).
a 2D view of each [[layer]]: type 2D, [[layer]] w, one [[layer]] | a shader's `image2D` is one [[layer]]. Measured, every view of [[layer]] 0: all four ways write [[layer]] 0, the last over the others, and [[layers]] 1 to 3 are never written; all ten checks of the four panels fail (run b08).
the image's own view left as it is: a 2D array of all four | the picture's shader declares a `sampler2DArray` (Step 18). Measured, given the 2D view of [[layer]] 0 instead: stage 4 fails. FRG's messenger logs the validation layer's error at the picture's `vkCmdDispatch`, the view's type "is VK_IMAGE_VIEW_TYPE_2D but the OpTypeImage has (Dim = 2D) and (Arrayed = 1)", and lets the call go on; the run ends with "The validation layer reported 1 error(s)" and exit code 1 (run b10; the validation layer is 1.4.357).
the counters: four `uint32_t`, storage and transfer destination, `HostCached` | the shaders add to them, Step 17 fills them with 0 (`VUID-vkCmdFillBuffer-dstBuffer-00029`) and reads them on the CPU.

@checks Still stage 3.

@hint
`Resources::ImageViewDesc` and `ImageView::Create` are in `Resources/ImageView.hpp`. An `ImageViewDesc`'s `range` is a
`VkImageSubresourceRange`: aspect, first level, level count, first [[layer]], [[layer]] count. `ImageBuilder::Desc()` returns
the description the builder has gathered: take it before `Build`, or after, it does not change. A colour `0xRRGGBB`
gives its red as `c >> 16`, its green as `c >> 8` and its blue as `c`, each cut to a byte by the cast. The trap: the
image's own view is already the array view; do not make a fifth.

@pseudo
constants: kSize 1024

PlaidAt(x, y): u = x % 64; v = y % 64; c = 0x141828
    if 28 <= v < 36: c = 0x6E3C8C      if 28 <= u < 36: c = 0x287878
    if v < 4: c = 0x3C5ADC             if u < 4: c = 0xC83C3C
    if v == 62: c = 0xF0DC50           if u == 62: c = 0xFFFFFF
    return c                           (in this order)

MakeSource:
    texels = 1024 * 1024 * 4 bytes
    each (x, y): c = PlaidAt(x, y); bytes c >> 16, c >> 8, c, 255
    builder = ImageBuilder: 1024 x 1024, R8G8B8A8_UNORM,
              usage SAMPLED | TRANSFER_DST, "plaid"
    builder.Build(Device(), Allocator()).MoveInto(source_)
    staging = HostBuffer(Device(), Allocator(), texels,
                         TRANSFER_SRC, "staging")
    region = MakeBufferImageCopy(builder.Desc(), 0, 0, 1)
    ImmediateSubmit(Device(), SetupPool(), record:
        TransitionImage(UNDEFINED -> TRANSFER_DST)
        vkCmdCopyBufferToImage(staging, image, TRANSFER_DST, region)
        TransitionImage(TRANSFER_DST -> SHADER_READ_ONLY))
    sampler_ = SamplerBuilder: Nearest, ClampToEdge, "texels"

MakeResults:
    builder = ImageBuilder: 1024 x 1024, R8G8B8A8_UNORM,
              SetArrayLayers(4), usage STORAGE | SAMPLED, "results"
    resultsDesc_ = builder.Desc()
    builder.Build(Device(), Allocator()).MoveInto(results_)
    for way w = 0..3:
        view = ImageViewDesc: type 2D,
               range {colour, level 0, 1 level, layer w, 1 layer},
               debugName "layer " + to_string(w)
        layers_[w] = ImageView::Create(Device(), results_->Handle(),
                                       resultsDesc_, view)
    reads_ = BufferBuilder: size 4 * sizeof(uint32_t),
             usage STORAGE_BUFFER | TRANSFER_DST, HostCached, "reads"

@mine

@seen Still stage 3.

## Step 15 · The blur, read straight from the image {think}

@job
A new file, `Source/Shaders/direct.comp`, and one more step of `Setup`, `"blurs"`. The shader blurs one line of the
plaid: one invocation a texel, in groups of 64 texels along one row or along one column; each invocation fetches the 17
texels from 8 before its own to 8 after it along that line, straight from the plaid, and stores their average in its
[[layer]]. It counts its own fetches and, when asked, adds them to its way's counter. `"blurs"` makes the set layout both
blur shaders share, four sets, one a way, each naming the plaid, that way's [[layer]] and the counters, and the pipeline
for `direct.comp`, with a push constant of 16 bytes: the direction, whether to count, and the way. Nothing dispatches
it yet: Step 17 does.

@idea
1. **A group is 64 texels of one line.** The local size is 64 by 1 by 1. Along the rows, group (gx, gy) is texels
   (64 gx, gy) to (64 gx + 63, gy): 16 groups across, 1024 down. Along the columns, group (gx, gy) is texels
   (gx, 64 gy) to (gx, 64 gy + 63): 1024 across, 16 down. One shader serves both: the direction is pushed, (1, 0) or
   (0, 1), and the invocation's texel is the group's first plus its place in the group times the direction.
2. **17 fetches a texel.** From 8 before to 8 after along the line: `texelFetch` at the texel plus k times the
   direction, for k from −8 to 8. Past the plaid's edge there is no texel; the README's rule there is the edge's
   texel, and the shader makes sure of it by clamping the coordinate itself.
3. **Every texel read 17 times.** Each texel of the plaid is fetched by the 17 invocations that have it in reach:
   17 × 1024 × 1024 = 17,825,792 fetches for 1,048,576 texels. That number is what Step 16's tile is for.
4. **The shader counts its own reads.** A `uint` that goes up by one at every `texelFetch`, added at the end to
   counter `way` of the buffer with `atomicAdd` ([Lesson 57](lesson:57#step-8), Step 8): thousands of invocations
   add to the same counter at once, and a plain add can lose some. Only when the push's `count` is 1: the adds
   are extra work that the timed runs leave out.
5. **One set layout, four sets.** Binding 0 the plaid with the sampler, binding 1 a storage image, binding 2 the
   counters. Set w names the 2D view of [[layer]] w (Step 14) at binding 1, in `GENERAL`, the layout a shader stores in.
   The pool holds five sets: these four and Step 18's, which has the same three kinds of descriptor.
6. **The push constant: one struct, laid out twice.** The shader's block is an `ivec2`, a `uint` and a `uint`; the
   C++ `Pass` is two `int32_t` and two `uint32_t`: 16 bytes, the same order. The pipeline declares the range, for the
   compute stage (`AddPushConstantRange`, [Lesson 55](lesson:55#step-12), Step 12).

@plan
1. `direct.comp`: GLSL version 450; local size x 64; at set 0, binding 0, `plaid`, a `sampler2D`; binding 1, `result`,
   `rgba8`, `writeonly`, an `image2D`; binding 2, a `std430` buffer block of four `uint`s, `reads`; a `push_constant`
   block of an `ivec2` `dir`, a `uint` `count` and a `uint` `way`. Two constant `int`s: the line, 64; the radius, 8.
2. `main`: the size is `textureSize()` of the plaid, level 0. The group's first texel: when the direction's x is 1,
   (the work group [[id]]'s x times 64, its y); otherwise (its x, its y times 64).
3. The invocation's texel is the first plus the local invocation [[id]]'s x times the direction; outside the size,
   return.
4. A `vec4` sum from 0 and a `uint` count from 0. For k from −8 to 8: add `texelFetch()` of the plaid at the texel
   plus k times the direction, clamped between (0, 0) and the size less one, level 0; add one to the count.
5. `imageStore()` at the texel: the sum over 17.
6. When the push's `count` is not 0: `atomicAdd()` of the count to `reads` at the push's `way`.
7. `Blur.hpp`: the struct `Pass`, public: `int32_t` `dirX` and `dirY`, `uint32_t` `count` and `way`. The members
   `blurLayout_`, `sets_`, `blurSets_` (four `VkDescriptorSet`) and `direct_` (a pipeline); the function `MakeBlurs`.
8. `MakeBlurs`: the set layout from `DescriptorSetLayoutBuilder`: binding 0 a combined image sampler, 1 a storage image,
   2 a storage buffer, compute stage. The allocator from `DescriptorAllocatorBuilder`: 5 sets a pool, one of each of
   the three kinds a set.
9. For each way w: `Allocate()` a set into `blurSets_`; write binding 0, the plaid's `View()` with the sampler in
   `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`; binding 1, the handle of `layers_` at w, no sampler,
   `VK_IMAGE_LAYOUT_GENERAL`; binding 2, the counters whole; `Update()`.
10. The pipeline from `ComputePipelineBuilder`: `"Shaders/direct.comp"`, the set layout, `AddPushConstantRange()` for the
    compute stage, offset 0, the size of `Pass`; into `direct_`.
11. `Setup`: one more step, `"blurs"`.

@rules
the file `Source/Shaders/direct.comp`, local size 64 by 1 by 1 | the README's shader; Step 17 counts its groups for 64 texels of a line.
bindings 0, 1, 2: `sampler2D`, `rgba8` `writeonly` `image2D`, a `std430` buffer of four `uint`s; the push block `ivec2`, `uint`, `uint`; `Pass` the same 16 bytes | the set, the pipeline's range and the shader must agree, and Step 17 pushes a `Pass`.
the group's first texel from the direction: (64 gx, gy) along rows, (gx, 64 gy) along columns; the invocation's texel that plus its place times the direction | Step 17 dispatches 16 by 1024 groups for rows and 1024 by 16 for columns. Measured, the two directions swapped at the push: each straight way covers 16 columns or 16 rows of its [[layer]] and no more, 0.27 reads a texel, and ten checks fail (run b01).
the 17 texels along the line, from 8 before to 8 after | "a stripe across stays sharp" and "a stripe down is spread", along the rows, and their two twins along the columns. Measured, the 17 taken across the line: the rows' way averages down and the columns' across, and those four checks fail (run b12).
a coordinate past the edge clamped to the edge | the README's rule. No check reads a texel within 8 of the plaid's edge: the panels show texels 384 to 623 across and 384 to 591 down. Checked only by reading it.
the sum over 17 | every panel's check is an average of 17.
the count: one for every `texelFetch`, added with `atomicAdd` to `reads[way]` when `count` is not 0 | "Read straight, each texel is read 17 times" reads the reads bar's last pixel, (247, 225). Measured, one added an invocation: 1.00 reads a texel, and the check fails (run b03). Measured, `+=` in place of `atomicAdd` in both blurs: a race, in which most adds were lost. Run twice, the four counters held 2.11, 2.11, 0.16 and 0.16 reads a texel, then 2.10, 2.09, 0.16 and 0.15, and this check and "Through the tile, each texel is read 1.25 times" fail both times (run b14).
set w's binding 1 the 2D view of [[layer]] w, in `GENERAL` | a storage image is written in `GENERAL`; Step 17 [[moves]] the four [[layers]] there before the first run. Lesson 57, Step 9 measured a storage image that was not in `GENERAL` when its pass ran: stage 4 fails (run a15 there). A set naming another layout was not measured here: checked only by reading it.

@checks Still stage 3: the spec's shader is `tiled.comp`, Step 16's.

@hint
`gl_WorkGroupID` and `gl_LocalInvocationID` are `uvec3`s: turn what you take from them into `int`s before the
arithmetic with `pass.dir`. `clamp(p, ivec2(0), size - 1)` clamps both coordinates at once. `atomicAdd(reads[i], n)`
needs the buffer block not to be `readonly`. `layers_[w]->Handle()` is the view's `VkImageView`. The trap: one
`imageStore` an invocation, at the invocation's own texel, not the group's first.

@pseudo
direct.comp:
    #version 450; local size x = 64
    binding 0: sampler2D plaid
    binding 1: rgba8 writeonly image2D result
    binding 2: std430 buffer Reads { uint reads[4]; }
    push_constant Pass { ivec2 dir; uint count; uint way; } pass
    kLine = 64; kRadius = 8
    main:
        size = textureSize(plaid, 0)
        first = pass.dir.x == 1 ? (work group id .x * kLine, .y)
                                : (work group id .x, .y * kLine)
        p = first + int(local invocation id .x) * pass.dir
        if p.x >= size.x or p.y >= size.y: return
        sum = vec4(0); n = 0
        for k = -kRadius .. kRadius:
            sum += texelFetch(plaid, clamp(p + k * pass.dir,
                                           (0, 0), size - 1), 0)
            n += 1
        imageStore(result, p, sum / 17.0)
        if pass.count != 0: atomicAdd(reads[pass.way], n)

Pass { int32 dirX, dirY; uint32 count, way; }

MakeBlurs:
    blurLayout_ = DescriptorSetLayoutBuilder: 0 COMBINED_IMAGE_SAMPLER,
                  1 STORAGE_IMAGE, 2 STORAGE_BUFFER, all COMPUTE
    sets_ = DescriptorAllocatorBuilder: 5 sets a pool; a set of
            1 COMBINED_IMAGE_SAMPLER, 1 STORAGE_IMAGE, 1 STORAGE_BUFFER
    for way w = 0..3:
        blurSets_[w] = sets_->Allocate(*blurLayout_)
        DescriptorWriter
            .WriteImage(0, source_->View(), sampler, SHADER_READ_ONLY,
                        COMBINED_IMAGE_SAMPLER)
            .WriteImage(1, layers_[w]->Handle(), no sampler, GENERAL,
                        STORAGE_IMAGE)
            .WriteBuffer(2, reads, 0, VK_WHOLE_SIZE, STORAGE_BUFFER)
            .Update(Device(), blurSets_[w])
    direct_ = ComputePipelineBuilder
        .SetShader(ShaderPath("Shaders/direct.comp"))
        .AddDescriptorSetLayout(*blurLayout_)
        .AddPushConstantRange(COMPUTE, 0, sizeof(Pass)).Build(Device())

@mine

@seen Still stage 3: `RunApps` checks `tiled.comp` before it runs the app.

## Step 16 · The blur, read through a tile {think}

@job
A new file, `Source/Shaders/tiled.comp`, and more of `"blurs"`. The shader gives the same result as `direct.comp` by
another route: each group first copies its 64 texels of the line, and 8 more at each end, from the plaid into a tile of
80 entries in shared memory, each texel fetched once; it waits at a [[barrier]]; then each invocation averages its 17 from
the tile, with no fetch at all. It counts its fetches as `direct.comp` does. `"blurs"` checks that the tile's 1280
bytes of shared memory fit this device, logs them, and builds the second pipeline. A tile that does not fit is
`NotSupported`, with both numbers.

@idea
1. **Each texel once a group.** Read straight, a texel is fetched 17 times. A group's 64 invocations need 80 texels
   between them: their own 64 and the 8 beyond each end. Brought in once each, that is 80 fetches for 64 texels, 1.25
   a texel, in place of 17.
2. **The tile and its halo.** Shared memory is one group's own ([Lesson 57](lesson:57#step-1), Step 1): no group can
   read another's tile, so the 8 texels beyond each end, the [[halo]] ([Lesson 57](lesson:57#step-2), Step 2), are
   loaded by the group itself. Entry i of the tile is the texel i − 8 along the line from the group's first: entries
   0 to 7 the halo before, 8 to 71 the group's own, 72 to 79 the halo after. Past the plaid's edge the coordinate is
   clamped, as in `direct.comp`.
3. **Filling it together.** 80 entries, 64 invocations: invocation k fills entry k, and entry k + 64 when that is
   below 80. A loop from k in steps of 64 says both. Every entry is written once, by one invocation.
4. **The [[barrier]].** An invocation reads 17 entries, most of them written by others. `barrier()` between the filling
   and the reading makes every invocation of the group wait until all have filled theirs
   ([Lesson 57](lesson:57#step-3), Step 3). The picture cannot be trusted to show a missing one
   ([Lesson 57](lesson:57#step-4), Step 4), so stage 3 looks for it in the compiled shader, `OpControlBarrier`.
5. **Everyone reaches it.** Every invocation of a group must reach the same [[barrier]] (Lesson 57, Step 3). So nothing
   returns before it: the test for a texel past the image's edge comes after, around the store.
6. **Its own texel is entry k + 8.** Invocation k averages entries k to k + 16: its own, entry k + 8, and 8 either
   side.
7. **Does the tile fit?** 80 `vec4`s are 1280 bytes. `SharedMemoryFits` ([Lesson 55](lesson:55#step-11), Step 11)
   compares that with the device's `maxComputeSharedMemorySize`, which is at least 16384 on every device (Lesson 55,
   Step 5): it fits everywhere, and the check costs one line.

@figure line_tile

@plan
1. `tiled.comp`: the version, the local size, the three bindings and the push block of `direct.comp`. Three constant
   `int`s: the line, 64; the radius, 8; the tile's length, the line plus twice the radius. The tile: a `shared` array
   of `vec4`, of that length.
2. `main`: the size and the group's first texel, as in `direct.comp`.
3. A `uint` count from 0. For i from the local invocation [[id]]'s x while below 80, adding 64: entry i of the tile is
   `texelFetch()` of the plaid at the first texel plus (i − 8) times the direction, clamped between (0, 0) and the
   size less one, level 0; add one to the count.
4. `barrier()`.
5. The invocation's texel is the first plus its place times the direction. Inside the size: a `vec4` sum of the 17
   entries from its place to its place plus 16; `imageStore()` at the texel, the sum over 17.
6. When the push's `count` is not 0: `atomicAdd()` of the count to `reads` at the push's `way`.
7. `Blur.hpp`: the member `tiled_`, a pipeline.
8. `MakeBlurs`, after the first pipeline: the limits from `QueryComputeLimits()` of the GPU; the tile's bytes, 80
   times 16. If `SharedMemoryFits()` of the bytes and the limits is false, return `Failed` with
   `ErrorCode::NotSupported`, naming the bytes and the limit's `maxSharedMemorySize`. Log the tile's entries and its
   bytes at Info.
9. The second pipeline as the first, from `"Shaders/tiled.comp"`, into `tiled_`.

@rules
the file `Source/Shaders/tiled.comp`, with `direct.comp`'s local size, bindings and push block | the spec's `shader` line names it for stage 3; both shaders use one set layout and one `Pass`.
the tile: `shared`, 80 `vec4`s | 64 texels and 8 at each end. The app checks 1280 bytes against the device's limit, and so must the shader's declaration match it.
entry i the texel i − 8 along the line from the group's first | "Through the tile, each texel averages its own 17", at texel (414, 394) for the rows and (394, 414) for the columns. Measured, entry i filled with texel i: every tiled texel shows the average of the 17 texels 8 further on, and four checks fail, "its own 17" and "before" for the rows and for the columns (run b11). The two "after" checks pass by chance: 8 texels on from the texel they read, the 17 hold the same thread, the same stripe and the same cloth.
every entry filled: the loop from the invocation's place in steps of 64, up to 80 | the halos' four checks. Measured, without the 8 before: entries 0 to 7 are never written, and "brings in the 8 texels before its group" fails for rows and for columns (run b05); without the 8 after, the two "after" checks (run b06). Both runs count 72 fetches for 64 texels, logged as 1.12 reads a texel, and "Through the tile, each texel is read 1.25 times" fails too.
each entry filled once, by one invocation | "Through the tile, no more than 1.25 times" reads the first pixel past the reads bar, (26, 481). Measured, every invocation copying the whole tile: the blur is right, 80.00 reads a texel, and the check fails (run b02).
`barrier()` after the filling and before the first read, outside any `if` | Lesson 57, Steps 3 and 4. Stage 3's "The tile is filled before it is read" looks for `OpControlBarrier`. Measured: without it, `RunApps` stops there (run b04).
no return before the [[barrier]] | every invocation of the group must reach it (Lesson 57, Step 3). Measured, a return before it for a texel past the edge: every check passes (run b07), for at 1024 texels and groups of 64 no invocation is past the edge. Checked only by reading it.
the average: entries k to k + 16, over 17 | the same average as `direct.comp`'s: the tiled panels' checks expect the same colours as the straight ones at the same texels.
`SharedMemoryFits` of 1280 bytes before the pipeline is built; false is `NotSupported` | Lesson 55, Step 6: a driver made a pipeline past the limit and said nothing. It never fails here, 1280 being under every device's limit: checked only by reading it.

@checks

@hint
`shared vec4 tile[kTile];` is declared outside `main`, like a global. The fill's loop variable is an `int` that starts
at `int(gl_LocalInvocationID.x)`. The clamp is the same call as in `direct.comp`, on the coordinate, not on i.
`Pipelines::SharedMemoryFits` and `QueryComputeLimits` are in `Pipelines/Compute.hpp`. The trap is the [[barrier]]'s place:
after the whole loop, and before the `if` that tests the edge.

@pseudo
tiled.comp:
    #version 450; local size x = 64; bindings and push as direct.comp
    kLine = 64; kRadius = 8; kTile = kLine + 2 * kRadius      (80)
    shared vec4 tile[kTile]
    main:
        size = textureSize(plaid, 0)
        first = as direct.comp
        n = 0
        for i = int(local invocation id .x); i < kTile; i += kLine:
            tile[i] = texelFetch(plaid, clamp(first + (i - kRadius)
                                 * pass.dir, (0, 0), size - 1), 0)
            n += 1
        barrier()
        p = first + int(local invocation id .x) * pass.dir
        if p.x < size.x and p.y < size.y:
            here = int(local invocation id .x) + kRadius
            sum = tile[here - 8] + ... + tile[here + 8]
            imageStore(result, p, sum / 17.0)
        if pass.count != 0: atomicAdd(reads[pass.way], n)

MakeBlurs, after direct_:
    limits = QueryComputeLimits(Device().PhysicalHandle())
    tileBytes = 80 * 16
    if not SharedMemoryFits(tileBytes, limits):
        return Failed(NotSupported, "the tile, <bytes> bytes, is more
            shared memory than a group may have here, <limit>")
    log Info: "the tile: 80 texels, 1280 bytes of shared memory a group"
    tiled_ = ComputePipelineBuilder: "Shaders/tiled.comp",
             blurLayout_, push range (COMPUTE, 0, sizeof(Pass))

@mine

@seen Every stage runs now, and the picture is still Step 13's: one colour. The one check that passes reads the background just past the tiled reads bar; the other twelve read the same colour where they expect a panel or a bar.

## Step 17 · Four ways, each counted once and timed {think}

@job
`Blur.hpp` and `Blur.cpp` again: the option `--runs`, and one more step of `Setup`, `"measure"`. It zeroes the four
counters and [[moves]] the four [[layers]] to the layout a shader stores in. Then for each way, rows straight, columns
straight, rows tiled, columns tiled: one run that counts its reads and is not timed, then `--runs` runs that do not
count, each with the CPU's clock around it; the median is kept. Then it reads the counters back, works out each way's
reads a texel, logs them with the medians, and [[moves]] the four [[layers]] to the layout they are read in. Its results:
`milliseconds_` and `readsPerTexel_`, four each, for Step 18's picture. `--runs 0` is refused, `InvalidArgument`; a
submission that fails comes back as it was.

@idea
1. **The same clock, the same reasons.** `steady_clock` around `ImmediateSubmit`, one run first that is not timed,
   the median of the rest: Step 12's measuring, four times.
2. **Count once, time without counting.** The counting is an atomic add an invocation, a million adds a run to one
   counter that every group shares: work the blur does not need. So the push's `count` is 1 in the untimed first run
   and 0 in the timed ones. The counters are filled with 0 once, before everything, and each way has its own, so the
   four counts never mix.
3. **Which pipeline, which groups, which push.** Ways 0 and 1 use `direct.comp`'s pipeline, 2 and 3 `tiled.comp`'s.
   Even ways go along the rows: 16 by 1024 groups, the direction (1, 0). Odd ways along the columns: 1024 by 16, the
   direction (0, 1). The groups and the direction must say the same thing: the shader lays its groups out by the
   direction it is pushed (Step 15). Those counts are within what every device allows, 65535 groups on an axis and
   128 invocations a group (Lesson 55, Step 5).
4. **The [[layers]]' layout, around the runs.** A storage image is written in `GENERAL`: all four [[layers]] go there in one
   [[move]] before the first run, from `UNDEFINED`, for nothing in them is worth keeping. After the last run they go
   to `SHADER_READ_ONLY_OPTIMAL`, where Step 18's shader samples them. `TransitionImage` with the image's own handle
   [[moves]] every [[layer]] of it.
5. **The barriers.** Between the fill of the counters and the shaders' adds, `RecordMemoryBarrier` from the
   transfer's write to the compute shader's reads and writes: an add reads the counter and writes it. After each
   dispatch, one from the shader's writes to the host's reads, as in Step 12. Then `Invalidate` before the CPU reads.
6. **Reads a texel.** A way's counter over 1024 × 1024: 17 for the straight ways, 1.25 for the tiled ones.

@plan
1. `Blur.hpp`: the members `runs_` (a `uint32_t`, 5), `milliseconds_` and `readsPerTexel_` (four `double` each); the
   function `Measure`.
2. The constructor: `AddOption()` of `"runs"`, a line of help, and `runs_`.
3. `Measure`: `runs_` of 0 is `InvalidArgument`. Then one `ImmediateSubmit()` on `SetupPool()`: `vkCmdFillBuffer` of
   the counters whole with 0; `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT` with
   `VK_ACCESS_2_TRANSFER_WRITE_BIT` to `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` with
   `VK_ACCESS_2_SHADER_STORAGE_READ_BIT` and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`; the results image from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_GENERAL`. A failure is returned.
4. For each way w: rows when w is even; the pipeline, `direct_` when w is below 2 and `tiled_` otherwise; the groups,
   16 by 1024 by 1 for rows and 1024 by 16 by 1 for columns.
5. A lambda that records one run, given the count: a `Pass` of the direction, the count and the way; bind the
   pipeline and the way's set; `vkCmdPushConstants` of the `Pass`, compute stage, offset 0; `vkCmdDispatch` of the
   groups; `RecordMemoryBarrier()` from the compute shader's storage writes to the host's reads.
6. One `ImmediateSubmit()` of a run with the count 1, not timed. Then `runs_` times: the clock, an
   `ImmediateSubmit()` of a run with the count 0, the clock; the milliseconds onto a list. Sort it; the way's
   `milliseconds_` is its middle entry.
7. After the four ways: `Invalidate()` the counters; each way's `readsPerTexel_` is its counter as a `double` over
   1024 times 1024; log at Info the way's name, its counter, its reads a texel and its median.
8. Return one more `ImmediateSubmit()`: the results image from `VK_IMAGE_LAYOUT_GENERAL` to
   `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`.
9. `Setup`: one more step, `"measure"`.

@rules
the counters filled with 0 before any run, and a barrier from that write to the shaders' reads and writes | a buffer's memory is not promised to start at 0, and the reads bars are drawn from the counters. Measured, the barrier left out: every check passes and stage 4 reports nothing (run b13). In App A the same mistake was a hazard (run a14), for there the fill and the dispatch are in one command buffer; here the fill is in a submission of its own, which `ImmediateSubmit` has waited for before the first dispatch is recorded, and the synchronisation checks reported nothing across the two. Checked only by reading it.
all four [[layers]] in `GENERAL` before the first run, and in `SHADER_READ_ONLY_OPTIMAL` after the last | the layouts the sets name: `GENERAL` at the blurs' binding 1 (Step 15), `SHADER_READ_ONLY_OPTIMAL` at the picture's binding 0 (Step 18). Lesson 57, Step 9 measured a storage image never [[moved]] to `GENERAL` and a sampled image left out of `SHADER_READ_ONLY_OPTIMAL`: stage 4 stops. Not measured again here.
way w: `direct.comp` for 0 and 1, `tiled.comp` for 2 and 3; rows for 0 and 2, columns for 1 and 3; set w | the panels' places: the checks read rows straight at the top left, columns straight at the top right, rows tiled and columns tiled under them.
rows: 16 by 1024 groups and the direction (1, 0); columns: 1024 by 16 and (0, 1) | the shader places a group by the direction (Step 15). Measured, the directions swapped: ten checks fail (run b01).
the first run of a way with `count` 1, not timed; the timed runs with `count` 0 | each way's counter then holds exactly one run's reads: 17,825,792 or 1,310,720. Measured, counted in every run: the counters hold six runs' reads, 102.00 and 7.50 a texel, and "Through the tile, no more than 1.25 times" fails (run b15); the straight ways' bar is full either way. The timing itself no check reads (Step 12): checked only by reading it.
the barrier from the shader's writes to the host, and `Invalidate` before the counters are read | as in Step 12: checked only by reading them.
reads a texel: the counter as a `double` over 1024 × 1024 | "Read straight, each texel is read 17 times" and the two checks of 1.25: the bars are 240 pixels for 17.

@checks

@hint
The four ways differ in three things, each a line: `way % 2 == 0` is "rows", `way < 2` is "straight". A reference to a
`Pipelines::Pipeline` picks one of the two without copying it. `vkCmdPushConstants` takes the pipeline's `Layout()`,
the stage, the offset, the size and a pointer to the `Pass`. The counters are `reads_->MappedData()`, read as
`const uint32_t*`. The trap: fill the counters once, before the loop over the ways, not before each way.

@pseudo
Blur(): ... AddOption("runs", "Timed runs of each way ...", runs_)

Measure:
    if runs_ == 0: return Failed(InvalidArgument, "--runs must be ...")
    ImmediateSubmit(Device(), SetupPool(), cb:
        vkCmdFillBuffer(cb, reads, 0, VK_WHOLE_SIZE, 0)
        RecordMemoryBarrier(cb, ALL_TRANSFER, TRANSFER_WRITE ->
            COMPUTE_SHADER, SHADER_STORAGE_READ | SHADER_STORAGE_WRITE)
        TransitionImage(cb, results, colour, UNDEFINED -> GENERAL))
    for way w = 0..3:
        rows = w % 2 == 0
        pipeline = w < 2 ? direct_ : tiled_
        groups = rows ? {16, 1024, 1} : {1024, 16, 1}
        record(cb, count):
            pass = {rows ? 1 : 0, rows ? 0 : 1, count, w}
            pipeline.Bind(cb); bind blurSets_[w] (compute)
            vkCmdPushConstants(cb, layout, COMPUTE, 0, sizeof(Pass), pass)
            vkCmdDispatch(cb, groups)
            RecordMemoryBarrier(cb, COMPUTE_SHADER,
                SHADER_STORAGE_WRITE -> HOST, HOST_READ)
        ImmediateSubmit(..., record(cb, 1))          (not timed)
        runs_ times: start = now; ImmediateSubmit(..., record(cb, 0))
                     times += (now - start) in ms
        sort times; milliseconds_[w] = times[size / 2]
    reads_->Invalidate(); counted = reads_->MappedData() as uint32s
    for way w: readsPerTexel_[w] = double(counted[w]) / (1024.0 * 1024)
        log Info: name, "<n> reads, %.2f reads a texel; median of the
            runs %.2f ms"
    return ImmediateSubmit(..., cb:
        TransitionImage(cb, results, GENERAL -> SHADER_READ_ONLY))

@mine

@seen The four ways run and are logged, 17.00 and 1.25 reads a texel, but nothing draws them yet: the picture is still one colour, and the same one check passes.

## Step 18 · The picture: four panels and their bars {think}

@job
A new file, `Source/Shaders/show.comp`, one more step of `Setup`, `"picture"`, and the frame's dispatch and blit. The
shader draws the 512 by 512 picture: four panels, one a way, each a corner of that way's [[layer]] texel for texel, and
under each the reads bar and the time bar. `"picture"` turns the four reads a texel and the four medians into bar
lengths in a report buffer, makes the picture's image, the shader's set and its pipeline. Each frame the shader draws
the picture, and the frame blits it onto the middle of the cleared target, as App A's did. A target smaller than the
picture is refused, `InvalidArgument`.

@idea
1. **Four panels, two by two.** The picture is four squares of 256. Way w's square is at column w mod 2 and row
   w / 2: straight above, tiled below; rows on the left, columns on the right. A panel is 240 by 208, 8 pixels in
   from its square's corner, and shows texels (384, 384) to (623, 591) of its [[layer]] as they are: a blurred result is
   judged pixel for texel.
2. **All four [[layers]] through one view.** The results' own view is a 2D array (Step 14): the shader declares a
   `sampler2DArray` and `texelFetch` takes a third coordinate, the [[layer]], which here is the way.
3. **The bars.** Under each panel, in the panel's own coordinates. The reads bar is 240 pixels for 17 reads a texel,
   so a tiled way's 1.25 is 17.6 pixels: pixels 0 to 17 of the bar. The time bar is 240 pixels for the slowest of the four ways. Both lengths are worked out on the CPU
   and read from a `std430` block of two arrays of four `float`s: 32 bytes, laid out as the C++ `Report`.
4. **The frame.** Step 11's, with this app's names: the picture [[moved]] to `GENERAL`, the dispatch, the picture to
   `TRANSFER_SRC_OPTIMAL`; after the clear, the barrier from the clear to the blit, and the blit of the picture at
   its own size onto the middle of the target.

@figure picture_b

@plan
1. `show.comp`: GLSL version 450; local size 8 by 8; at set 0, binding 0, `results`, a `sampler2DArray`; binding 1,
   `picture`, `rgba8`, `writeonly`, an `image2D`; binding 2, a `readonly` `std430` buffer block of two arrays of four
   `float`s, `readsBar` and `timeBar`.
2. Constants: the background, the reads colour and the time colour, each over 255; the corner, (384, 384).
3. `main`: the pixel; outside 512 by 512, return. The way is x / 256 plus twice y / 256. The place in the panel is
   the pixel less its square's corner, less (8, 8).
4. The colour starts as the background. Where the place is inside 240 by 208: `texelFetch()` of the results at (the
   corner plus the place, the way), level 0. Otherwise, where the place's x is 0 or more: with its y from 214 to 221
   and its x below the way's `readsBar`, the reads colour; with its y from 226 to 233 and its x below the way's
   `timeBar`, the time colour.
5. `imageStore()` the colour at the pixel, alpha 1.
6. `Blur.hpp`: the struct `Report`, public: four `float` `readsBar`, four `float` `timeBar`. The members `report_`,
   `picture_`, `showLayout_`, `showSet_`, `shower_`, `showGroups_`; the function `MakePicture`.
7. `MakePicture`: a target narrower or lower than 512 is `InvalidArgument`. A `Report`: each way's `readsBar` is 240
   times its reads a texel over 17; its `timeBar`, 240 times its median over the slowest, or 0 when the slowest is 0.
   `HostBuffer()` of that one `Report`, storage-buffer usage, into `report_`.
8. The picture from `ImageBuilder`: 512 by 512, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer source.
9. The set layout: binding 0 a combined image sampler, 1 a storage image, 2 a storage buffer, compute stage. A set of it
   from Step 15's allocator. Written: the results' own `View()` with the sampler in
   `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`; the picture's view in `VK_IMAGE_LAYOUT_GENERAL`; the report.
10. `showGroups_` is `DispatchFor()` of 512 x 512 x 1 for 8 x 8 x 1; the pipeline from `"Shaders/show.comp"` and the
    set layout, into `shower_`.
11. `Setup`: one more step, `"picture"`, last.
12. `ExecuteIteration`: the dispatch before the target's part and the barrier and blit after the clear, as in Step
    11.

@rules
the file `Source/Shaders/show.comp`; `results` a `sampler2DArray` at binding 0, the picture at 1, the report at 2 | the set `"picture"` writes; the results' own view is a 2D array (Step 14).
way w's square at (256 (w mod 2), 256 (w / 2)); its panel 240 by 208 from 8 pixels in; panel pixel (i, j) texel (384 + i, 384 + j) of [[layer]] w | every check of the panels reads a fixed pixel: (10, 18) is panel pixel (2, 10) of way 0, texel (386, 394) of [[layer]] 0.
the reads bar at lines 214 to 221 of the panel's own coordinates, from the panel's left edge, drawn where the place's x is below its length; the time bar at lines 226 to 233 | the reads bars' three checks: (247, 225) is the 240th pixel of way 0's bar, and (25, 481) and (26, 481) the 18th and 19th of way 2's.
`Report`: four `float`s then four `float`s; `readsBar` 240 × reads a texel / 17; `timeBar` 240 × the median / the slowest | 17 reads a texel fills the bar: 240 pixels. 1.25 gives 17.6: the pixel at place 17 drawn, the one at 18 not. No check reads a time bar.
the results read in `SHADER_READ_ONLY_OPTIMAL`, through the image's own view | where Step 17 left the four [[layers]]. Measured, the 2D view of [[layer]] 0 given in its place: stage 4 fails on the validation layer's error, which FRG's messenger logs while the call goes on (run b10, Step 14).
the picture 512 by 512, `R8G8B8A8_UNORM`, storage and transfer source; `GENERAL` for the dispatch, `TRANSFER_SRC_OPTIMAL` for the blit; the barrier from the clear to the blit; the blit at the picture's own size, `VK_FILTER_NEAREST` | Step 11's rules, for the same reasons.
a target smaller than 512 by 512 refused, `InvalidArgument` | as in Step 11, and like it checked only by reading it.

@checks

@hint
`texelFetch(results, ivec3(x, y, layer), 0)` reads one texel of one [[layer]]. `p.x / 256` is 0 or 1 for a pixel of the
picture, and so is `p.y / 256`. The bars start at the panel's left edge, so test the place's x from 0, and their lines
are below the panel, 214 and on. Everything on the C++ side has a twin in Step 11. The trap: the picture's set comes
from Step 15's pool, which was sized for five sets with this one in mind.

@pseudo
show.comp:
    #version 450; local size 8 x 8
    binding 0: sampler2DArray results
    binding 1: rgba8 writeonly image2D picture
    binding 2: std430 readonly buffer Report { float readsBar[4];
                                               float timeBar[4]; } report
    colours / 255: background (30, 34, 42), reads (94, 129, 172),
                   time (235, 203, 139)
    kCorner = (384, 384)
    main:
        p = ivec2(global id .xy); if p outside 512 x 512: return
        way = p.x / 256 + 2 * (p.y / 256)
        q = p - (p.x / 256, p.y / 256) * 256 - (8, 8)
        colour = background
        if 0 <= q.x < 240 and 0 <= q.y < 208:
            colour = texelFetch(results, (kCorner + q, way), 0).rgb
        else if q.x >= 0 and 214 <= q.y < 222
                and q.x < report.readsBar[way]: colour = reads
        else if q.x >= 0 and 226 <= q.y < 234
                and q.x < report.timeBar[way]: colour = time
        imageStore(picture, p, vec4(colour, 1))

MakePicture:
    if TargetWidth() < 512 or TargetHeight() < 512:
        return Failed(InvalidArgument, "the target must be at least ...")
    report = Report{}; slowest = the largest of milliseconds_
    for way w: report.readsBar[w] = 240 * readsPerTexel_[w] / 17
               report.timeBar[w] = slowest > 0 ?
                   240 * milliseconds_[w] / slowest : 0
    report_ = HostBuffer(Device(), Allocator(), span of the one
                         report, STORAGE_BUFFER, "report")
    picture_ = ImageBuilder: 512 x 512, R8G8B8A8_UNORM,
               usage STORAGE | TRANSFER_SRC, "picture"
    showLayout_ = 0 COMBINED_IMAGE_SAMPLER, 1 STORAGE_IMAGE,
                  2 STORAGE_BUFFER, all COMPUTE
    showSet_ = sets_->Allocate(*showLayout_)
    DescriptorWriter
        .WriteImage(0, results_->View(), sampler, SHADER_READ_ONLY,
                    COMBINED_IMAGE_SAMPLER)
        .WriteImage(1, picture_->View(), no sampler, GENERAL,
                    STORAGE_IMAGE)
        .WriteBuffer(2, report, 0, sizeof(Report), STORAGE_BUFFER)
        .Update(Device(), showSet_)
    showGroups_ = DispatchFor({512, 512, 1}, {8, 8, 1})
    shower_ = ComputePipelineBuilder: "Shaders/show.comp", showLayout_

Setup: ... "measure", then "picture"

ExecuteIteration: as Step 11's: picture UNDEFINED -> GENERAL,
    bind, dispatch showGroups_, picture -> TRANSFER_SRC; after the
    clear: barrier CLEAR -> BLIT, blit onto the middle, NEAREST

@mine

@seen

# Run it

## Step 19 · Run it {quick}

```
REM Linux: ./RunApps.sh 77
RunApps.bat 77
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and the
course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or on
a hardware GPU, and no window was opened: this machine has no display. The nearest it comes is Step 7's run of both
finished apps on the window path with `--headless_surface`.

`RunApps` checks that the work was done and counted: the texels each format gives back, the bytes a texel, the sums,
the four blurs, the reads a texel. It checks no time. So what it cannot see is yours to check by reading: the timing
code itself (the run that is not timed, the clock around each run, the median); the barriers to the host and the
`Invalidate` before a read-back; App A's fill of the sums before each format's first run, and its comparison written
so that a NaN counts as wrong; App A's question to the GPU about the BC formats, and the order of a block's texels;
App B's barrier after the fill of its counters, its clamp at the plaid's edge, and that nothing returns before
`barrier()`. Steps 9, 12, 15, 16 and 17 say why for each, and Step 6 measured the ones that can be run.

Then read your own log, `Apps/77a/Output/RunApps/Gradients.log` and `Apps/77b/Output/RunApps/Blur.log`, beside Step
5's. Which format does your GPU read fastest, and by how much? Does the tile pay more on yours than the 1.2 to 2.2
times here? Do rows beat columns? On a hardware GPU each answer may differ from this page's: none of them was
measured here. Then play: `--runs 21` steadies a median on a busy machine, and `--width 640 --height 640` shows the
picture on its cleared background.

@box At work
Profilers draw Step 2's chart for real kernels: each kernel a point, its measured FLOPs a second against its measured
intensity, under the GPU's two ceilings. The first question asked of a slow kernel is which ceiling it is under;
optimising the other is work for nothing. And every benchmark of a kernel is checked for its results first: a fast
wrong kernel is a common benchmark mistake.
@end

# Where this shows up next

- [Lesson 78](lesson:78) turns to the engine again: robustness and null descriptors.
- [Lesson 80](lesson:80) is timestamp queries: the GPU's own clock, in place of the CPU's clock these two apps
  timed with.
