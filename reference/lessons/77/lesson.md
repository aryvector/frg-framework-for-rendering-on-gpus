lesson: 77
title: Bandwidth as the limit
emoji: 📏
kind: Shader
shape: 4
time: about three hours: ten minutes of warm-up, forty of reading, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 76, about ten minutes. A colleague's clamp keeps Lesson 76's shader off levels with no memory,
until an eviction takes a level out of the middle. Before you open a hint, say which levels a level of detail above
the clamp can still reach.

@fixit 76a

# Before you start

@outcome
Every kernel is held back by one of two things: how fast the GPU [[moves]] bytes, or how fast it does arithmetic. Which
one depends on how much arithmetic the kernel does for each byte it [[moves]]. Measured first, on the course's GPU: the
bytes and arithmetic a second it reaches, and where the one stops being the limit. Also the cost of a loop count
the compiler cannot see, and what packing the data does. Then two apps on your framework, and `RunApps` checks both.
App A stores one gradient three ways, as floats, as bytes and as BC1 blocks, reads each whole and times it: fewer
bytes, and not the time they promise. App B blurs a plaid along its rows and along its columns, reading each texel 17
times or, through a tile in shared memory, 1.25 times, and times the four ways. Both apps check that the work was done
before they show its time.

**Time:** about three hours. Ten minutes of warm-up, forty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two limits {background}

**What it is for.** A kernel that is too slow is waiting for one of two things: its bytes, read from memory and written
back, or its arithmetic. Making it faster starts with knowing which, because work on the other changes nothing.

**Where it sits.** Two words measure the arithmetic. A {{FLOP|FLOP|FLOPs|One floating-point operation: one add or one multiply of two floats; a fused multiply-add counts as two.}}
is one add or one multiply of two floats. A *fused multiply-add*, `fma(a, b, c)`, is a × b + c in one instruction,
and counts as two FLOPs. The second word is the number that places a kernel:
{{arithmetic intensity|arithmetic intensity|arithmetic intensities|The FLOPs a kernel does for each byte it reads or writes in memory.}},
the FLOPs a kernel does for each byte it [[moves]].

**One kernel, by numbers.** It reads one float and writes one: 8 bytes an element. Between the two it does 4 FMAs.

| FMAs an element | FLOPs an element | Bytes an element | Intensity, FLOPs a byte |
|---|---|---|---|
| 4 | 8 | 8 | 1 |
| 64 | 128 | 8 | 16 |
| 1024 | 2048 | 8 | 256 |

At 1 FLOP a byte the kernel is done when its bytes have [[moved]]: the arithmetic costs next to nothing. At 256 it is
done when its arithmetic is. Plotted against intensity, the FLOPs a second a kernel reaches rise with it while bytes
set the time, until they meet the ceiling of the GPU's arithmetic, and stay there. The two lines are the
{{roofline|roofline|rooflines|A chart of the FLOPs a second a kernel can reach against its arithmetic intensity: a sloped roof set by the bytes a second, and a flat one set by the arithmetic.}}.
Below their meeting point fewer bytes make a kernel faster and less arithmetic does not; above it, the other way round.

## Step 2 · Measured: this GPU's roofline {background}

The kernel of Step 1, over 16 Mi elements (16 × 1024 × 1024), with 4, 16, 64, 256 or 1024 FMAs on four independent
chains. Each was timed with two GPU timestamps around the dispatch, the median of 5 runs (`renders/measure77.cpp`, run
by `renders/make.py`; all it printed is in `renders/make.out`). The GPU is the course's: lavapipe, a software GPU that
runs on the CPU (it reports Vulkan 1.4.318, `renders/gpu.out`), here on an AMD Ryzen 5 9600X with 6 cores
(`renders/machine.out`). The validation layer 1.4.357 was on; "the layer: nothing" is the program's own count of what
the layer reported.

@terminal renders/make.out 6-13 linux same

@figure roofline

GB/s is gigabytes a second, a thousand million bytes; GFLOP/s is a thousand million FLOPs a second. At 1 FLOP a byte
the kernel [[moved]] 29.89 GB/s. At 4 it did four times the arithmetic, 115.68 GFLOP/s, in 1.03 times the time,
4.64 ms against 4.49 (1.13 times in the second run, below): the arithmetic did not yet set the time. At 16 the time
rose to 7.58 ms, the bytes a second fell to 17.71, and the FLOPs reached 283.29 GFLOP/s: now the arithmetic set it.
So this kernel's two roofs, 29.89 GB/s and 283.29 GFLOP/s, meet at 283.29 / 29.89 = 9.5 FLOPs a byte (arithmetic).
At 64 and 256 FLOPs a byte the FLOPs a second fell, to between 75 and 82 in both runs: the arithmetic roof is not
flat for this kernel, and Step 3 shows why.

That 29.89 GB/s is what this kernel reached reading one float an invocation: its bytes roof, not the GPU's. Step 4
measures the same GPU [[moving]] 34.59 GB/s with `vec4` loads, and against that roof the meeting point would be at
8.2. A roofline is drawn for a kernel and the way it reads, not for the GPU alone. The course's GPU is the CPU
([Lesson 06](lesson:6)). A GPU with memory of its own [[moves]] many times these bytes and does many times these FLOPs,
and its meeting point is elsewhere; none was measured here.

Times are not the same twice. The program ran twice on the same day, each time with the machine kept free of the
course's other builds and runs (`renders/make-again.out` is the other run). In the second run the layer said nothing
again, and each time is between 0.66 and 1.51 times the one above. Its roofs, 29.93 GB/s and 317.22 GFLOP/s, meet
at 10.6. This page reasons from `renders/make.out`; Step 5 looks at how much a time changes from run to run.

@linux
The run shown is the Windows one, and the text reasons from it. On Linux, on the same machine, the kernel gave 25.07
GFLOP/s at 1 FLOP a byte, 85.16 at 4, 250.59 at 16, and 57.37 and 61.42 at 64 and 256: the same shape. Its two roofs meet
at 250.59 / 25.07 = 10.0.
@end

## Step 3 · Measured: a count the compiler cannot see {background}

The same kernel, the number of FMAs read from a push constant at run time rather than written into the shader:

@terminal renders/make.out 14-21 linux same

With the count in the code the kernel reached 115.68 GFLOP/s at 4 FLOPs a byte and 283.29 at 16; pushed, 61.11
and 75.43. Lavapipe is the driver of the course's GPU: it compiles each shader into code for the CPU. What it
compiled for each kernel, counted from its own print of the shaders in NIR, the form it keeps a shader in while it
compiles it (`GALLIVM_DEBUG=ir`; `renders/compiled.py`):

@terminal renders/compiled.out 1-12

`fmul` and `fadd` are NIR's multiply and add of floats, and `ffma` its fused multiply-add{os||; Mesa 26.3.3 writes `ffma_weak` here}. With the count in the code,
at 4, 16 and 64 FMAs, the loop is gone: every {os|multiply and add|`fma`} is written out, one after another. At the end, the three
adds {os|more than the multiplies |}add the `vec4`'s four components into the one float the kernel writes. At 256 and 1024
a loop remained whose body is one `vec4` fma, {os|four multiplies and four adds|four `ffma_weak`} a pass, as it did with the count pushed at
every count. So the count the compiler could see paid where it let the loop be written out. At 16 and 64 FMAs the
known count was 1.9 to 5.6 times as fast in the two runs; at 4, 1.09 and 1.65 times. Where a loop stayed in both, at
256 and 1024, the two took about the same time: the pushed kernel 0.88 to 1.07 of the other's in the two runs.

@linux
The times are Windows' again. On Linux the known count was 1.2 times as fast at 4 FMAs, 2.0 at 16 and 4.4 at 64. At 256
and 1024 the pushed kernel took 0.99 and 0.84 of the other's time.
@end

The two loops still differ (`renders/loops.py` prints both at 256 FMAs, `renders/loops.out`). The pushed one reads
the push constant again (`@load_ubo` in this print) and tests the count before each pass, at the top of the loop. The
other compares its counter with a number it knows, 64, after each pass. What these differences cost is past this
print: the machine code made from the two was not printed. The two kernels also differ in two smaller ways, an
`int` loop counter against a `uint`, and a pushed range of 16 bytes against 24; neither was measured on its own. A
roofline is drawn for one kernel as compiled. ({os|No `ffma` anywhere: each `fma` came out as a multiply and an add. Vulkan
allows that|On Windows, with Mesa 25.2.8, each `fma` came out as a multiply and an add. Vulkan
allows that}: its instruction for `fma` "is not required to be implemented in hardware as a fused operation", in the
words of the Vulkan proposal for `VK_KHR_shader_fma`.)

## Step 4 · Measured: fewer bytes, not less time {background}

16 Mi elements of four values each, read and written as `vec4` floats, 32 bytes an element. Then the same values
packed into one `uint` of 8-bit values, 8 bytes an element, with `unpackUnorm4x8` and `packUnorm4x8` around the
arithmetic. The arithmetic was not the same in both: the `vec4` kernel adds 1 to each value, the packed one multiplies
each by 0.5 and adds 0.25:

@terminal renders/make.out 1-5 linux same

Four times fewer bytes, and far from a quarter of the time: 1.05 times the `vec4` kernel's here, 0.73 in the second
run. The `vec4` kernel [[moved]] 34.59 GB/s, 1.16 times Step 2's one float at a time (1.22 in the second run): wide
loads [[move]] more for each step. The packed kernel [[moved]] 8 bytes an element, as Step 2's kernel did; that
kernel, with 4 FMAs, took 4.49 ms, and the packed one 16.29 ms (4.48 and 10.81 in the second run).
What set its time was not bytes but arithmetic: the unpacking and packing, which
on this GPU are arithmetic like any other, and a multiply for each value. This measurement does not tell those two
apart. Packing pays when a kernel is bytes-bound and the conversion is cheap. Here the packed kernel's arithmetic took
back most of what its bytes saved: Step 1's rule, fewer bytes do not help a kernel whose limit has become arithmetic.

@linux
On Linux the packed kernel took 0.86 of the `vec4` kernel's time, 13.78 ms against 15.97: still far from a quarter.
@end

## Step 5 · Two apps: three formats, and a blur four ways {background}

Steps 2 to 4 measured kernels on buffers, in a program of their own. The two apps ask the same of images: what a read
of them costs, and what fewer bytes, or fewer reads, buy.

**App A, one gradient in three formats.** A gradient of 2048 by 2048 texels is stored three times:

- as `R32G32B32A32_SFLOAT`, four floats a texel;
- as `R8G8B8A8_UNORM`, four bytes a texel, each value rounded to 8 bits ([Lesson 49](lesson:49));
- as `BC1_RGB_UNORM_BLOCK`, 8 bytes for each block of 4 by 4 texels ([Lesson 51](lesson:51)), packed by the app on
  the CPU.

@figure block_bytes

A compute shader reads each image whole, 64 texels an invocation, added into one float: as little arithmetic as a read
can have, so that the read is what takes the time. The app times each read, and draws what it found:

@figure picture_a

**The clock.** Steps 2 to 4 used the GPU's own timestamps, which the engine first has in [Lesson 80](lesson:80). Until
then the apps use the CPU's clock, read before a run is submitted and after its fence has been waited for. That time
holds more than the dispatch: the recording, the submission and the wait are in it too. Each format's read runs once
without being timed, then five times; the {{median|median|medians|The middle value of a sorted list: half the values are at most it, half at least.}}
of the five is shown. Why, measured in three runs of the finished app with one more log line a format
(`renders/first_run.out`), the machine kept free of the course's other builds and runs. The first line is how many
logical processors the CPU has:

@terminal renders/first_run.out

The first run of a read took longer than the median of the five after it, nine times of nine: from {os|5.9
to 18.8|3.8
to 7.7} times as long. That first run is not a read alone: its one submission also fills the 256 KiB of sums and
records a barrier before the dispatch (Step 12), and the timed runs hold the dispatch alone. This measurement does
not tell the fill from whatever else a first run costs. And five runs of the same read are not five equal times: the
packed image's, in the third run of the app, went from {os|1.67 to 2.84|2.02 to 2.31} ms. A median ignores a run or two that something
else stretched; a mean would carry them.

**The check.** A time changes from run to run and from machine to machine, so no check of either app reads one: the
time bars are for you to read. What `RunApps` can check is that the work was done. A read that skips texels is fast
and wrong. So the app compares every sum the shader wrote with its own, and the tile at the left of each row is green
only when all 65536 match.

**What App A measured.** The finished app, three runs, the machine kept free in the same way (`renders/times.out`):

@terminal renders/times.out 1-16 linux same

In these three runs the packed image was read in 0.68 to 0.92 of the wide one's time. BC1, a thirty-second of the
wide image's bytes, took 0.86 to 0.98 of it, more slowly than the packed one every time. In bytes a second
the three formats fall apart: 25.04 to 27.31 GB/s, 7.41 to 9.25,
and 0.87 to 0.92. Step 4 again, on images: fewer bytes help only while turning them into numbers costs less than
[[moving]] them. Four floats are read as they are. Four bytes must each become a float. A BC1 texel must be worked out
from its block's two colours and its code, and the course's GPU, which is the CPU, does that work on its processor
cores. How often, at every fetch or once a block, was not looked at, nor what lavapipe compiled for the three
fetches. The times say that the conversion took back most of what the bytes saved. How a GPU with memory of
its own, and its own decoding of blocks, compares was not measured here.

@linux
The run shown is Windows'. On Linux the three runs were less alike: the packed image was read in 0.48 to 1.13 of the wide
one's time, and BC1 in 0.71 to 1.69. A thirty-second of the bytes never came near a thirty-second of the time there
either.
@end

**App B, a blur four ways.** A plaid of 1024 by 1024 texels is blurred: each texel becomes the average of the 17
texels from 8 before it to 8 after it, along its row or along its column. Why would the direction matter? If an
image's texels lie in memory row after row, a row's neighbours are side by side and a column's are a whole row apart:

@figure rows_columns

The 64 bytes are this processor's cache line, the block memory [[moves]] to the processor at a time
(`renders/machine.out`):

@terminal renders/machine.out

Row after row is what `VK_IMAGE_TILING_LINEAR` means. The apps' images are made with the default,
`VK_IMAGE_TILING_OPTIMAL`, "the driver's own arrangement" ([Lesson 50](lesson:50#step-1), Step 1). This lesson did
not measure what that arrangement is on the course's GPU, nor a linear image beside it. So the app measures what it
can: the same blur along rows and along columns.

**The tile.** Read straight from the image, every texel is fetched 17 times, once by each invocation that has it
in reach. [Lesson 57](lesson:57)'s tile fetches it once a group. A group of 64 invocations, 64 texels of one line,
first copies those 64 and 8 more at each end into shared memory: 80 fetches for 64 texels. Then every invocation
averages from the tile:

@figure line_tile

The four ways, rows and columns, straight and tiled, each write one [[layer]] of an image of four
([Lesson 48](lesson:48)). The picture shows a corner of each, with the reads a texel the shaders counted themselves,
and the time:

@figure picture_b

**What App B measured.** The finished app, three runs:

@terminal renders/times.out 17-34 linux same

The reads fell from 17 a texel to 1.25, 13.6 times fewer. In these three runs the tile was the faster in five of the
six pairs, by 1.23 to 1.35 times, never 13.6. In the sixth, the columns of the second run, it was the slower, 7.98 ms
against 7.82. Most likely, fetching the plaid was not most of what the clock holds. Each invocation still adds 17
`vec4`s and stores one, through the tile from shared memory rather than from the image. And the CPU's clock holds
more than the dispatch, as said above.

Rows against columns had no steady winner: read straight, the columns were the faster twice and the rows once;
tiled, the other way round. A steady difference would still not say why: the two directions differ in more than the
order of their reads, 16 by 1024 groups along the rows against 1024 by 16 along the columns. Nothing here says that
one direction reads this GPU's images faster.

@linux
The run shown is Windows'. On Linux the tile was the faster in four of the six pairs, by 1.07 to 1.34 times, and the slower
in two, by 2 and 4 percent. Read straight, the rows were the faster all three times; tiled, twice.
@end

## Step 6 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's [[reference]] framework,
on Windows 11 with lavapipe and validation layer 1.4.357. The mistakes are `renders/variants/*.patch`. What each run
printed, less the Why and Hint paragraphs, and the lines each run logged about its sums and reads, are in
`renders/appvariants.out`. A mistake stops `RunApps` at one of three stages:

- stage 3, when the compiled shader lacks what the spec looks for;
- stage 4, when the app fails or the layer reported an error (the framework's messenger logs each report and lets the
  call go on, so the run ends and fails on the count);
- stage 5, on the checks of the picture that read what the mistake changed.

Each build step's By-hand answers name these runs.

Four runs pass every stage: a06, a11, b07 and b13. Each is a mistake all the same; Steps 9, 12, 16 and 17 say why each
passes here, and that it is checked only by reading.

@details Deeper: all 29 runs
| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 77 | the read fetches each cell's first texel 64 times, not its 64 texels | stage 5, 8 of 11 | the three tiles: fast, and wrong |
| a02 | 77 | groups counted for 128 cells across, not 256 | stage 5, 8 of 11 | the three tiles: half the sums never written |
| a03 | 77 | `textureLod` at each texel's centre, not `texelFetch` | stage 3 | "The read takes each texel as it is stored" |
| a04 | 77 | the bytes a texel taken as the bytes of a block | stage 5, 10 of 11 | "BC1's bytes bar stops at a thirty-second" |
| a05 | 77 | every format taken to have blocks of 16 texels | stage 5, 10 of 11 | "RGBA8's bytes bar reaches a quarter" |
| a13 | 77 | the bytes a texel divided as whole numbers | stage 5, 10 of 11 | "BC1's bytes bar reaches a thirty-second" |
| a06 | 77 | no run left untimed, and the mean kept, not the median | passes, 11 of 11 | none: no check reads a time |
| a07 | 49 | the 8-bit values cut off, not rounded | stage 5, 10 of 11 | the packed row's loss |
| a08 | 49 | the packed image made `R8G8B8A8_SRGB` | stage 5, 8 of 11 | the packed row's texel, its loss, its tile |
| a09 | 49 | the wide texel's four floats written alpha first | stage 5, 8 of 11 | the wide row's texel, its tile, the packed row's loss |
| a10 | 51 | the block's two colours swapped at the packing | stage 5, 9 of 11 | the BC1 row's texel, black; its loss |
| a11 | 51 | a block's texels taken as 4x + y, not 4y + x | passes, 11 of 11 | none: Step 9 |
| a12 | 51 | the copy's extent counted in blocks, not in texels | stage 5, 8 of 11 | the BC1 row's texel, its loss, its tile |
| a14 | 26 | no barrier between the fill of the sums and the first read | stage 4 | a hazard at each format's first dispatch |
| b01 | 77 | the two directions swapped at the push | stage 5, 3 of 13 | three checks of the straight panels, the six of the tiled ones, and "Read straight, each texel is read 17 times" |
| b12 | 77 | read straight, the 17 texels taken across the line | stage 5, 9 of 13 | the four checks of the straight panels |
| b02 | 77 | every invocation copies the whole tile | stage 5, 12 of 13 | "Through the tile, no more than 1.25 times": 80.00 reads a texel |
| b03 | 77 | one added to the counter an invocation, not its reads | stage 5, 12 of 13 | "Read straight, each texel is read 17 times": 1.00 |
| b15 | 77 | the timed runs count their reads too | stage 5, 12 of 13 | "Through the tile, no more than 1.25 times": 7.50 |
| b04 | 57 | no `barrier()` | stage 3 | "The tile is filled before it is read" |
| b05 | 57 | no halo before the group | stage 5, 10 of 13 | the two "before" checks, "each texel is read 1.25 times" |
| b06 | 57 | no halo after the group | stage 5, 10 of 13 | the two "after" checks, "each texel is read 1.25 times" |
| b11 | 57 | the tile from the group's first texel, not 8 before it | stage 5, 9 of 13 | "its own 17" and "before", for rows and columns |
| b07 | 57 | a return before `barrier()` for a texel past the edge | passes, 13 of 13 | none: Step 16 |
| b14 | 57 | `+=` in place of `atomicAdd`, in both blurs | stage 5, 11 of 13 | the two checks of 17 and 1.25 reads a texel: a race |
| b08 | 48 | every way's view a view of [[layer]] 0 | stage 5, 3 of 13 | the ten checks of the panels |
| b09 | 48 | the results made with one [[layer]] | stage 4 | `Setup` fails at `"results"`: the framework's own check of the view |
| b10 | 48 | the picture's shader given the 2D view of [[layer]] 0 | stage 4 | a validation error at the dispatch |
| b13 | 26 | no barrier after the fill of the counters | passes, 13 of 13 | none: Step 17 |

The lessons are those each mistake belongs to: this lesson's (77), the older ones the apps use, and
[Lesson 26](lesson:26#step-25)'s barriers. Every check of both apps fails for at least one mistake aimed at it. Run b01
shows what a [[layer]] holds where nothing wrote it. With the directions swapped, each straight way covers only 16
columns, or 16 rows. The rows' panel showed the plaid unblurred, which is why "a stripe across stays sharp" passed
there by chance; the other three panels were black. Vulkan leaves the contents of memory nothing wrote undefined;
on this GPU they read as black.
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, five files and six {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/77a/Source/` (new) | `main.cpp`, `Gradients.hpp`, `Gradients.cpp`, `Shaders/read.comp`, `Shaders/show.comp` | 8 to 12 |
| `Apps/77b/Source/` (new) | `main.cpp`, `Blur.hpp`, `Blur.cpp`, `Shaders/direct.comp`, `Shaders/tiled.comp`, `Shaders/show.comp` | 13 to 18 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its option, its checks), and
`expected.spec`, the checks. Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses,
`ExecuteIteration` records and submits one frame, and `main.cpp` runs the class. App A also uses
[Lesson 49](lesson:49) (what a format's bytes are, and values rounded to 8 bits) and [Lesson 51](lesson:51) (BC1
blocks, and sizes counted in blocks). App B uses [Lesson 57](lesson:57) (a tile in shared memory, its halo, its
[[barrier]], and an atomic add) and [Lesson 48](lesson:48) (one image of four [[layers]] and its views).

`RunApps.bat 77` runs both apps, App A then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 77a` runs App A alone. Stage 3 checks the shader the spec's
`shader` line names: App A's `read.comp`, for `texelFetch`, and App B's `tiled.comp`, for its [[barrier]]. What the
two apps need of the GPU, as the course's GPU reports it (`renders/gpu.py`):

@terminal renders/gpu.out

App A asks for the BC formats before it makes its BC1 image (Step 9), and App B checks its tile's 1280 bytes of shared
memory against `maxComputeSharedMemorySize` (Step 16). Run `RunApps.bat 77a` before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a cleared target {quick sim=8}

App A's first form runs and clears the target to the background, `1E222A`, and draws nothing. The colour, as the code
will give it:

```
Colour background = Colour::FromHex(0x1E222A);        // background: r 0.118, g 0.133, b 0.165: each byte over 255
VkClearColorValue clear = background.AsClearColor();  // clear.float32: 0.118, 0.133, 0.165, 1: stored as 30, 34, 42
```

**The contract.** `Setup` makes, in one named step `"device"`, a device whose queue family can also dispatch compute
work. Each frame clears the target to `1E222A`, leaves it in `FinalLayout()`, and submits once.

Both of this app's shaders are compute shaders. A `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) asks for
a queue family that can dispatch them with `ComputeOperations()`; `CreateDevice` takes the set. `RunSteps`
([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and stops at the first that fails. The frame
starts with the target in `UNDEFINED`: `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14) [[moves]] it to
`TRANSFER_DST_OPTIMAL`, a layout `vkCmdClearColorImage` may write in, and on to `FinalLayout()`, the layout the
framework captures it from. `Colour::FromHex` (`Common/Colour.hpp`) takes the three bytes as they are, and the target
is `UNORM`, which stores the clear's numbers as they are.

**Also required.** The class `Apps::Gradients` in `Source/Gradients.hpp` and `Source/Gradients.cpp`; `main.cpp` only
runs it (the README's names). One `Submit` a frame (`Framework/App.hpp`: "ExecuteIteration must Submit exactly once").
At 512 by 512 the finished picture covers the whole target, so no check of the finished app reads the clear. These
three are checked only by reading.

**Write** `main.cpp`, `Gradients.hpp` and `Gradients.cpp`.

@details Need a reminder? Moving an object
`std::move(features)` hands an object's contents to the call that takes it, leaving the original empty. A
`DeviceFeatureSet` owns its structures and cannot be copied, so the only way into `CreateDevice` is a move: make the
set, ask it for what you need, then move it in.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 10 writes.

## Step 9 · One gradient, stored three ways {think sim=9}

`Setup`'s second step, `"sources"`, makes the three images: one gradient of 2048 by 2048 texels, worked out once as
floats, then stored as floats, as bytes and as BC1 blocks. For each format it also keeps two things for later steps:
its bytes a texel, and the sum of every cell of 8 by 8 texels as a shader will read them back. One texel, the one the
checks of the first two rows read, by numbers:

```
float u = 676 / 2047.0f;                                                           // 0.3302: x over 2047
float v = 1064 / 2047.0f;                                                          // 0.5198: y over 2047
float red = 0.5f + 0.45f * std::sin(6.28318531f * (1.5f * u + 0.3f * v));         // 0.1338
float green = 0.5f + 0.45f * std::sin(6.28318531f * (v + 0.2f * u) + 1.0f);       // 0.0502
float blue = 0.5f + 0.45f * std::sin(6.28318531f * (0.8f * u - 0.6f * v) + 2.0f); // 0.9462
uint32_t packedRed = FloatToUnorm(red, 8);                                         // 34: 0.1338 x 255 = 34.12, rounded
float readBack = UnormToFloat(packedRed, 8);                                       // 0.1333: 34 / 255, what a shader reads
```

The wide image holds the three floats and 1, 16 bytes; a shader reads back the very floats. The packed image holds
34, 13, 241 and 255, 4 bytes; a shader reads back each byte over 255, up to half a 255th from the float
([Lesson 49](lesson:49#step-9), Step 9: `FloatToUnorm` and `UnormToFloat`). The BC1 image holds blocks
([Lesson 51](lesson:51#step-4), Step 4): 8 bytes for 16 texels, two colours as R5G6B5 and a two-bit code a texel that
picks one of four colours made from the two. The app's encoder is the simplest that works for a smooth gradient:

@figure encode_bc1

```
uint16_t color0 = uint16_t(FloatToUnorm(0.9f, 5) << 11 | FloatToUnorm(0.5f, 6) << 5 | FloatToUnorm(0.2f, 5)); // 0xE406: 28, 32, 6
uint16_t color1 = uint16_t(FloatToUnorm(0.1f, 5) << 11 | FloatToUnorm(0.1f, 6) << 5 | FloatToUnorm(0.1f, 5)); // 0x18C3: 3, 6, 3
std::array<uint8_t, 16> codes{0, 1, 2, 3};                       // texels 0 to 3 take codes 0 to 3, the rest 0
std::array<std::byte, 8> block = PackBc1Block(color0, color1, codes);   // 8 bytes: color0, color1, then the codes
std::array<TexelValue, 16> four = DecodeBc1Block(block, false);  // four[2].rgba[0]: 0.634, (2 x 28/31 + 3/31) / 3
VkDeviceSize bytes = LevelBytes(*FindFormat(VK_FORMAT_BC1_RGB_UNORM_BLOCK), {2048, 2048, 1}); // 2097152: 512 x 512 x 8
double perTexel = double(bytes) / (2048.0 * 2048.0);             // 0.5
```

`TexelValue` ([Lesson 49](lesson:49)) holds a texel's four values in `rgba`: `four[2].rgba[0]` is the red of texel 2.

**The contract.** `"sources"` returns `NotSupported` with a sentence when the GPU lacks the BC formats. Otherwise it
makes three 2048 by 2048 images, `R32G32B32A32_SFLOAT`, `R8G8B8A8_UNORM` and `BC1_RGB_UNORM_BLOCK`, filled from the
README's gradient and left in `SHADER_READ_ONLY_OPTIMAL`. For each it keeps its bytes a texel and the 65536 cell sums
of its texels as a shader reads them back.

A device must have every format of at least one compressed [[family]], not of the BC one
([Lesson 51](lesson:51#step-3), Step 3), so ask `HasFamily` ([Lesson 51](lesson:51#step-10), Step 10) first. The four
colours of a block are not worked out again here. A block packed with the codes 0 to 3 and given to `DecodeBc1Block`
([Lesson 51](lesson:51#step-11), Step 11) returns them in its first four texels, as in the trace. `LevelBytes`
([Lesson 51](lesson:51#step-8), Step 8) counts a level's bytes in whole blocks; `FindFormat`
(`Formats/FormatTable.hpp`) describes the format.

The cell sums are what Step 12 checks the shader against. So each is made from the texels as a shader reads them back
(the floats; `UnormToFloat` of the bytes; `DecodeBc1Block` of each block). A sum adds red + green + blue of each, the
cell's rows in order and each row's texels in order: floats added in another order can round to another float. A sum
made from the gradient's floats would be wrong for the packed image by up to half a 255th a value.

Each image is made as [Lesson 48](lesson:48#step-11)'s were filled:

- `ImageBuilder` ([Lesson 26](lesson:26#step-16), Step 16), sampled and transfer destination;
- a staging `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) of the bytes;
- `MakeBufferImageCopy` of the image's description, whose extent is in texels for BC1 too;
- one `ImmediateSubmit` ([Lesson 15](lesson:15#step-16), Step 16) on the framework's `SetupPool()`. It [[moves]] the
  image to `TRANSFER_DST_OPTIMAL`, copies, [[moves]] it to `SHADER_READ_ONLY_OPTIMAL`, and waits, so the staging
  buffer may go as soon as it returns.

| Format | Bytes | Bytes a texel | What a shader reads back of the red of texel (676, 1064) |
|---|---|---|---|
| `R32G32B32A32_SFLOAT` | 67108864 | 16 | 0.1338, the float |
| `R8G8B8A8_UNORM` | 16777216 | 4 | 0.1333, 34 / 255 |
| `BC1_RGB_UNORM_BLOCK` | 2097152 | 0.5 | the colour its block's code for it picks |

@byhand
Q: Texel (1596, 136), which the BC1 row's check reads? Its three floats, and its bytes in the packed image?
A: 0.9178, 0.8049, 0.2405; packed 234, 205, 61. The BC1 row's check expects 233, 204, 60 within 3: its block's colour for that texel's code.
Q: `color0` and `color1` above packed the other way round?
A: color0 0x18C3 is then not above color1 0xE406: the block has three colours and black for code 3. Run a10 made that mistake: the BC1 row reads black at (215, 360), and "The BC1 row is made of four-colour blocks" and "What BC1 loses stays within its blocks' colours" fail, 9 of 11.
Q: The wide texel's four floats written alpha first?
A: The wide row reads (255, 34, 13) at (100, 82), not (34, 13, 241). Three checks fail (run a09): the wide row's, its tile, and the packed row's loss, which is drawn against the wide image.
Q: The 8-bit values cut off by a cast, not rounded?
A: Cutting off loses only downwards. The packed row's loss panel is darker than grey, mean 0.4687 against the finished app's 0.4997 (`renders/loss.out`), and "What 8 bits lose is centred on grey" fails (run a07).
Q: The packed image made `R8G8B8A8_SRGB`?
A: A read of an `_SRGB` format decodes its bytes as "the sRGB encoding of light" ([Lesson 49](lesson:49#step-7), Step 7). So (100, 250) reads 4, 1, 224 for 34, 13, 241, all 65536 packed sums are wrong, and three checks fail (run a08).
Q: The copy's extent counted in blocks, 512 by 512?
A: The copy writes only the top-left 512 by 512 texels, a sixteenth of the image: the 61440 cells outside them are never written. Inside, it reads the buffer as rows of 512 texels where they are rows of 2048: `MakeBufferImageCopy` leaves `bufferRowLength` 0, rows as wide as the copy. So 2062 of the 4096 cells there are wrong too. 63502 of 65536 sums are wrong, and the BC1 row's three checks fail (run a12).
Q: The bytes a texel taken as a block's bytes, 8 for BC1? As a block's bytes over 16 for every format? Divided as whole numbers?
A: BC1's bar is 16 times too long, and "BC1's bytes bar stops at a thirty-second" fails (run a04). RGBA8's bar is 16 times too short, and "RGBA8's bytes bar reaches a quarter" fails (run a05). 2097152 / 4194304 is 0 in whole numbers: BC1's bar is empty and "BC1's bytes bar reaches a thirty-second" fails (run a13).
Q: A block's texel (x, y) taken as texel 4x + y?
A: Every check passes (run a11). The CPU's read-back decodes the same blocks, so the sums agree. The gradient is so smooth that a block turned on its diagonal loses little more. And every texel the gradient panel reads is its block's texel (0, 0), which the turn leaves in place. Checked only by reading.

**Also required.** `HasFamily` before any image is made: the course's GPU has the BC formats, so the refusal never
runs here, checked only by reading. The staging buffer's usage `TRANSFER_SRC`, and each image's `SAMPLED` and
`TRANSFER_DST` ("dstImage must have been created with the VK_IMAGE_USAGE_TRANSFER_DST_BIT usage flag set",
`VUID-vkCmdCopyBufferToImage-dstImage-00177`). One Info line a format in the log: its name and its bytes.

**Write** the step `"sources"`: the members for the three images, their bytes a texel and their cell sums; the
gradient, the encoder and the cell sums in the unnamed namespace of `Gradients.cpp`.

@details Need a reminder? Copying bytes
`std::memcpy(destination, source, n)` copies n bytes from one place to another, whatever the type that lives there.
Four floats into a `std::vector<std::byte>` at byte 16 i is `std::memcpy(data.data() + 16 * i, values, 16)`.
@end

@nudge
Two of the three formats do not give back the gradient's floats. Which list should each format's cell sums be made
from?

@nudge
A row of the image holds 2048 / 4 = 512 blocks. Where in the bytes does block (bx, by) start?

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the three images are first made
at Step 10.

## Step 10 · The read: 64 texels in, one sum out {think sim=10}

A new file, `Source/Shaders/read.comp`, and two more steps of `Setup`, `"sets"` and `"reader"`. The shader is the work
that will be timed: one invocation reads a cell of 8 by 8 texels of the source whole and writes one `float`, the sum of
their red, green and blue. One invocation, by numbers:

```
DispatchSize groups = DispatchFor({256, 256, 1}, {8, 8, 1}); // 32 x 32 x 1 groups: one invocation a cell
uint32_t cellX = 5, cellY = 2;                               // the invocation's global id: cell (5, 2)
uint32_t firstX = cellX * 8, firstY = cellY * 8;             // (40, 16): its first texel; its last is (47, 23)
uint32_t place = cellY * 256 + cellX;                        // 517: where its sum goes in the buffer
uint32_t wide = 64 * 16, packed = 64 * 4, bc1 = 64 / 2;      // 1024, 256, 32: the bytes it reads, by format
```

@figure cells

**The contract.** `read.comp`, local size 8 by 8: invocation (x, y) adds red + green + blue of the 64 texels of cell
(x, y) into one `float`. It fetches them with `texelFetch` at level 0, row by row, and stores the sum at y × 256 + x.
An invocation past the last cell returns. `"sets"` makes the sampler, the sums buffer, one set layout and one set a
format; `"reader"` counts the groups, checks them, and builds the pipeline.

To see what a format's bytes cost, the kernel does as little else as it can: 64 texels in, 4 bytes out. `texelFetch`
reads one texel by its whole-number coordinates, as the image holds it. It compiles to `OpImageFetch`, which stage 3
looks for; `texture` and `textureLod` compile to a sampling instruction, with the sampler's filter in the way. The
three images are read by one shader, so one set layout serves: a combined image sampler at binding 0 and a storage
buffer at binding 1 (`DescriptorSetLayoutBuilder`, [Lesson 30](lesson:30#step-11), Step 11). The sampler:
`Filter::Nearest`, `AddressMode::ClampToEdge`. `DescriptorAllocator` ([Lesson 30](lesson:30#step-18), Step 18) hands
out one set a format; size its pool now for four sets, Step 11's set the largest: three sampled images, a storage image
and a storage buffer. `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Step 11) writes each: its image in
`SHADER_READ_ONLY_OPTIMAL`, where Step 9 left it, and the one sums buffer. The sums buffer is 65536 floats from
`BufferBuilder` ([Lesson 15](lesson:15#step-10), Step 10) with `MemoryUsage::HostCached`, the memory for what the CPU
reads back ([Lesson 11](lesson:11#step-5), Step 5). `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) counts the
groups. `ValidateDispatch` ([Lesson 55](lesson:55#step-11), Step 11) checks them against `QueryComputeLimits`
([Lesson 55](lesson:55#step-10), Step 10), since `vkCmdDispatch` returns nothing. `ComputePipelineBuilder`
([Lesson 55](lesson:55#step-13), Step 13) builds the pipeline from the shader's file and the set layout. Nothing
dispatches it yet: Step 12 does.

@byhand
Q: Invocation (255, 255)?
A: Texels (2040, 2040) to (2047, 2047), the image's last cell; its sum goes to place 65535, the buffer's last.
Q: The groups counted for 128 cells across, not 256?
A: Half of each pass is never read: 32768 of 65536 sums are wrong in each format, all three tiles are red, and 8 of 11 checks pass (run a02).
Q: `textureLod` at each texel's centre in place of `texelFetch`?
A: `RunApps` stops at stage 3: "The read takes each texel as it is stored" finds no `OpImageFetch` (run a03).
Q: The cell's first texel fetched 64 times, in place of its 64 texels?
A: Fast and wrong (run a01): the medians fall to under half a millisecond, and 63634, 63700 and 930 sums of 65536 are wrong. The three tiles are red: one wrong sum is enough. BC1's allowance is 78 times the others' (Step 12), and fewer of its sums are counted wrong.

**Also required.** The sums buffer's two usages: the shader stores to it
(`VUID-VkWriteDescriptorSet-descriptorType-00331`)
and Step 12 fills it (`VUID-vkCmdFillBuffer-dstBuffer-00029`). An invocation past the last cell returns: at 256 by 256
cells in groups of 8 by 8 none is, so no run reaches it; and `ValidateDispatch` never refuses 32 by 32 groups here
(`renders/gpu.out`). Both checked only by reading.

**Write** `read.comp`, and the steps `"sets"` and `"reader"`.

@nudge
`gl_GlobalInvocationID.xy` is a `uvec2`, and `textureSize(source, 0)` an `ivec2`. Which do you make the other before
you compare them?

@nudge
The cell's first texel is the cell times what?

@mine

@seen Every stage runs now, and the picture is still Step 8's: one colour. The one check that passes reads the
background where BC1's bytes bar must stop; the other ten read the same colour where they expect something drawn.

## Step 11 · The picture: three rows, their bars and their tiles {think sim=11}

A new file, `Source/Shaders/show.comp`, two more steps of `Setup`, `"report"` and `"picture"`, and the frame's dispatch
and blit. `RunApps` reads pixels: a number the app worked out reaches a check only if the app draws it. So each
format's row shows, each at a place the README fixes:

- the gradient as the format gives it back;
- what it lost;
- a tile for the check of its sums;
- a bar for its bytes a texel and a bar for its time.

@figure picture_a

The checks' pixels, by numbers:

```
int y = 360;                                  // a line of the picture: the BC1 row's texel check is at (215, 360)
int format = (y - 16) / 168;                  // 2: row k starts at line 16 + 168 k
int line = (y - 16) - 168 * format;           // 8: line 8 of that row
int texelX = 8 * (215 - 16) + 4;              // 1596: the gradient panel shows every 8th texel across
int texelY = 16 * line + 8;                   // 136: and every 16th down
float rgba8Bar = 448.0f * 4.0f / 16.0f;       // 112: RGBA8's bytes bar, pixels 40 to 151
float bc1Bar = 448.0f * 0.5f / 16.0f;         // 14: BC1's, pixels 40 to 53; pixel 54 stays background
```

**The contract.** `show.comp` draws the 512 by 512 picture the README describes, from the three images and a report of
three rows of 16 bytes: each row's two bar lengths in pixels and its verdict. `"report"` writes the report with
`HostBuffer`; `"picture"` makes the picture's image, its set and its pipeline, and refuses a target smaller than 512
by 512, `InvalidArgument`. Each frame dispatches the shader and blits the picture onto the middle of the cleared target.

The report is one struct laid out twice: the shader's `std430` block of three rows, each a `float`, a `float`, a
`uint` and a `uint`, 16 bytes a row with no padding. The C++ `Report` has the same fields in the same order. The
CPU works the lengths out: 448 pixels for 16 bytes a texel, and 448 for the slowest format's time, 0 while there is no
time. `HostBuffer` (Lesson 15, Step 19) writes the data when it makes the buffer, so `"report"` must run after the
measuring: Step 12 puts its step before this one. Until then every time bar is empty and every tile is `4C566A`, "not
checked". The loss panel takes a corner of the image, texel (1000, 600) on, four times larger. It draws
0.5 + 16 × (this format's value − the wide image's value), clamped to 0 to 1: grey where nothing was lost.

The target, with `--window`, is a swapchain image without storage usage ([Lesson 37](lesson:37#step-16), Step 16). So
the picture is an image of the app's own, `R8G8B8A8_UNORM`, storage and transfer source, written in `GENERAL` and
[[moved]] to `TRANSFER_SRC_OPTIMAL`. `vkCmdBlitImage` puts it on the target at its own size, `VK_FILTER_NEAREST`,
converting the format where the two differ ([Lesson 56](lesson:56#step-3), Step 3). The clear and the blit both write
the target, so between them goes a barrier from the clear's write to the blit's (`RecordMemoryBarrier`,
[Lesson 26](lesson:26#step-25), Step 25).

| The check | Its pixel | What it needs |
|---|---|---|
| "The wide row gives the gradient back" | (100, 82) | texel (676, 1064) of the wide image: 34, 13, 241 |
| "RGBA8's bytes bar reaches a quarter" | (151, 323) | the packed row's bar drawn to its 112th pixel |
| "BC1's bytes bar reaches", "stops at a thirty-second" | (53, 491), (54, 491) | BC1's bar drawn to its 14th pixel and no further |
| the three tiles | (23, 160), (23, 328), (23, 496) | `A3BE8C` exactly: verdict 1, Step 12's |

@byhand
Q: Line y = 10, above the first row. What does `(y - 16) / 168` give, and why must the shader test y first?
A: In C++, −6 / 168 is 0: integer division rounds towards zero (what the shader's division gives was not measured). Row 0, with a line of −6: the gradient panel would fetch a texel above the image; a row of −1 is no row either. So the shader tests y ≥ 16 before it trusts the row.
Q: Picture pixel (300, 190) of the loss panel?
A: Row 1, line 6: texel (1000 + 12 / 4, 600 + 6 / 4) = (1003, 601), drawn as 0.5 + 16 × (packed − wide), each channel.
Q: The middle of a 640 by 640 target?
A: The picture's corner at ((640 − 512) / 2, (640 − 512) / 2) = (64, 64); the blit's second corner (576, 576, 1).

**Also required.** The picture's usages: the shader stores to it (`VUID-VkWriteDescriptorSet-descriptorType-00339`)
and the blit reads it (`VUID-vkCmdBlitImage-srcImage-00219`). The barrier between the clear and the blit:
[Lesson 56](lesson:56#step-12), Step 12 measured it left out, a `WRITE_AFTER_WRITE` hazard at `vkCmdBlitImage`; not
measured again here. A target smaller than 512 by 512 refused: no run here asks for one, checked only by reading.

**Write** `show.comp`, the steps `"report"` and `"picture"`, and the frame's part before and after the clear.

@nudge
Row k starts at line 16 + 168 k. From a pixel's y, how do you get k and the line within the row?

@nudge
`VkImageBlit`'s second corner is one past the last pixel. What is its z?

@mine

@seen The three rows are there: the gradient three times, the wide row's loss flat grey, the packed row's a fine grain,
BC1's in blocks; the bytes bars at 448, 112 and 14 pixels. No time bar yet, and the three tiles are `4C566A`, "not
checked": the three checks of the tiles are the ones that fail.

## Step 12 · The measuring, and its check {think sim=12}

`Gradients.hpp` and `Gradients.cpp` again: one option, `--runs`, and one more step of `Setup`, `"measure"`, placed
before `"report"`. For each format: one run not timed, then `--runs` runs with the CPU's clock around each, the median
kept; then every sum the shader wrote compared with Step 9's. The median, and the comparison, by numbers:

```
std::vector<double> runs{9.1, 3.2, 3.1, 3.3, 3.0};                 // five timed runs, ms; the first was disturbed
std::sort(runs.begin(), runs.end());                               // 3.0, 3.1, 3.2, 3.3, 9.1
double median = runs[runs.size() / 2];                             // 3.2: the 9.1 does not move it
double mean = (3.0 + 3.1 + 3.2 + 3.3 + 9.1) / 5;                   // 4.34: the 9.1 would carry it
float unwritten = std::bit_cast<float>(0xFFFFFFFFu);               // a NaN: what the fill leaves where no run wrote
bool wrongIfAbove = std::fabs(unwritten - 12.5f) > 0.0192f;        // false: written so, a NaN passes
bool wrongIfNotWithin = !(std::fabs(unwritten - 12.5f) <= 0.0192f); // true: written so, a NaN is wrong
```

@figure clock

**The contract.** `"measure"` runs each format's read once, not timed, after filling the sums with `0xFFFFFFFF`, then
`--runs` times, each run one `ImmediateSubmit` with `steady_clock` read before and after, and keeps the median. Then it
compares every sum with Step 9's: verdict 1 when all 65536 are within the allowance, 2 when any is not. `--runs 0` is
`InvalidArgument`.

The engine's timer for the GPU's own time is [Lesson 80](lesson:80)'s; until then the clock is the CPU's, around
`ImmediateSubmit` (Lesson 15, Step 16), which records, submits and waits for the fence. The first run is thrown away
(Step 5 measured why). The three formats write the same buffer, so a cell the second format's runs never wrote would
still hold the first format's sum. So before each format's first run, `vkCmdFillBuffer` fills the buffer with bits
that make a NaN, and a NaN compares false with everything. A barrier goes between the fill and the shader's writes, a
transfer write before a compute shader's storage write (`RecordMemoryBarrier`, Lesson 26, Step 25). After each
dispatch, one from the shader's writes to the host's reads, and `Invalidate` ([Lesson 16](lesson:16#step-13), Step 13)
before the CPU reads. The allowance: the CPU knows the wide and packed values exactly, so a value may differ by 1e-4,
room for sums rounded differently. BC1 is decoded by the GPU, which rounds its own way, up to 1.4 of 255 from the rule
([Lesson 51](lesson:51#step-5), Step 5). So there a value may differ by 2 of 255. A sum is 192 values: 64 texels of
three channels.

| Format | Allowed for a sum | The largest difference, in the [[reference]] run of `renders/appvariants.out` |
|---|---|---|
| `R32G32B32A32_SFLOAT` | 192 × 1e-4 = 0.0192 | 0.0000 |
| `R8G8B8A8_UNORM` | 0.0192 | 0.0002 |
| `BC1_RGB_UNORM_BLOCK` | 192 × 2 / 255 = 1.506 | 0.5486 |

@byhand
Q: `--runs 4`: the sorted times 3.0, 3.1, 3.2, 3.3. Which is kept?
A: `runs[2]`, 3.2: the upper of the two middle ones.
Q: The barrier between the fill and the first dispatch left out?
A: Stage 4 (run a14). The validation layer (1.4.357) reports "vkCmdDispatch(): WRITE_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT writes to VkBuffer 0x180000000018[sums], which was previously written by vkCmdFillBuffer." three times, once a format. The messenger lets each call go on, and the run ends "The validation layer reported 3 error(s)", exit code 1.
Q: No untimed run, and the mean kept in place of the median?
A: All 11 checks pass (run a06): no check reads a time. Checked only by reading.
Q: Half the groups dispatched (run a02, Step 10). What does the check count?
A: 32768 of 65536 sums wrong in each format: the cells its runs never wrote still hold the fill's NaN.

**Also required.** `--runs`, default 5, added with `AddOption`. The barrier to the host's reads and the `Invalidate`:
[Lesson 26](lesson:26#step-6), Step 6 measured that this GPU gives the CPU the writes with or without the barrier. Its
one memory type is coherent ([Lesson 16](lesson:16#step-5), Step 5). So neither shows here. The comparison written
as "not within": no run writes it the other way. The fill itself: run a02 keeps it, so no run shows what it adds. These
four checked only by reading. Each format's log lines at Info, its median and "65536 sums right", or at Error how many
are wrong.

**Write** the option and the step `"measure"`.

@details Need a reminder? Timing with std::chrono
`std::chrono::steady_clock::now()` reads a clock that only goes forward. The difference of two readings is a
duration; `std::chrono::duration<double, std::milli>(b - a).count()` gives it in milliseconds, as a `double`.
@end

@details Need a reminder? Sorting, and a float from bits
`std::sort(v.begin(), v.end())` puts a vector's values in ascending order, in place. `std::bit_cast<float>(u)`
(`<bit>`) reads the 32 bits of `u` as a float, unchanged. `std::fabs(x)` is x without its sign.
@end

@nudge
A sum no run wrote holds the fill's bits. What does any comparison with a NaN give, and which way must yours be
written so that it counts as wrong?

@nudge
The report is copied into its buffer when `"report"` runs. Where must `"measure"` go?

@mine

@seen

## Step 13 · App B: the app, and a cleared target {quick sim=13}

App B's first form is App A's of Step 8, under another name: the class `Apps::Blur`, cleared to the same `1E222A`.

**The contract.** `Setup` makes, in one named step `"device"`, a device whose queue family can also dispatch compute
work. Each frame clears the target to `1E222A`, leaves it in `FinalLayout()`, and submits once.

**Also required.** The class in `Source/Blur.hpp` and `Source/Blur.cpp`; `main.cpp` only runs it. Write it from what
you remember of Step 8, and look there only where you are stuck.

**Write** `main.cpp`, `Blur.hpp` and `Blur.cpp`.

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs `Shaders/tiled.comp`, Step 16's.

## Step 14 · The plaid, and four layers for the results {think sim=14}

`Blur.hpp` and `Blur.cpp` again: two more steps of `Setup`. `"source"` paints the plaid on the CPU and uploads it;
`"results"` makes one image of four [[layers]], one a way of blurring, a view of each [[layer]] to write through, and
four counters. A plaid shows which way it was blurred: blurred along its rows, a stripe across stays sharp and a stripe
down is spread over 17 texels; along its columns, the other way round. Each texel is one of seven colours, chosen by
its place in a square of 64 by 64, the README's later rule over the earlier:

| Texel | u = x mod 64, v = y mod 64 | The last rule that holds | Colour |
|---|---|---|---|
| (388, 394) | 4, 10 | none | `141828`, the cloth |
| (386, 394) | 2, 10 | u < 4 | `C83C3C`, a red stripe down |
| (382, 394) | 62, 10 | u = 62 | `FFFFFF`, a white thread down |
| (400, 385) | 16, 1 | v < 4 | `3C5ADC`, a blue stripe across |
| (412, 413) | 28, 29 | 28 ≤ u < 36, after 28 ≤ v < 36 | `287878`, not `6E3C8C` |

One texel's bytes, as the image stores them:

```
uint32_t c = 0xC83C3C;                         // texel (386, 394): the red stripe down
std::byte red = std::byte(c >> 16);            // 0xC8: the first byte, R of R8G8B8A8
std::byte green = std::byte(c >> 8);           // 0x3C: the cast keeps the lowest 8 bits
std::byte blue = std::byte(c);                 // 0x3C; the fourth byte is 255
size_t at = (size_t(394) * 1024 + 386) * 4;    // 1615368: where the texel starts in the bytes
```

**The contract.** `"source"` makes the plaid, 1024 by 1024 `R8G8B8A8_UNORM`, filled through a staging buffer and left
in `SHADER_READ_ONLY_OPTIMAL`, and a sampler, nearest and clamp to edge. `"results"` makes one image of 1024 by 1024 by
4 [[layers]], `R8G8B8A8_UNORM`, storage and sampled; a 2D view of each [[layer]]; and a buffer of four `uint32_t`
counters, storage and transfer destination, `HostCached`.

The plaid is uploaded as Step 9's images were. The four results are the same size and format and are read together by
the picture's shader, so one image of four [[layers]] ([Lesson 48](lesson:48#step-1), Step 1) holds them:
`SetArrayLayers(4)` on the `ImageBuilder`. The view the image makes of itself is then a 2D array of all four
(`ViewTypeFor`, [Lesson 26](lesson:26#step-17), Step 17), which Step 18's shader reads. A blur's shader stores to an
`image2D`, one [[layer]], so each way also needs a second kind of view of the same image
([Lesson 48](lesson:48#step-5), Step 5). `ImageView::Create` ([Lesson 48](lesson:48#step-12), Step 12) makes it:
type 2D, a range of one [[layer]], [[layer]] w for way w. It needs the image's description: keep the builder's
`Desc()`.

@figure layers

@byhand
Q: Texel (446, 446)?
A: u 62, v 62: `F0DC50` (v = 62), then `FFFFFF` (u = 62), the later rule: white.
Q: Which byte of the plaid starts texel (0, 1)?
A: Byte 4096: one row of 1024 texels of 4 bytes before it.
Q: The results made with one [[layer]]?
A: `Setup` fails at its step 3 of 6, `"results"`. `ImageView::Create` refuses the view of [[layer]] 1 before Vulkan is asked, "InvalidArgument: the image view '[[layer]] 1' breaks 2 rules:", "the view starts at [[layer]] 1; the image has 1 (VUID-VkImageViewCreateInfo-image-06724)" and "the view sees [[layers]] 1 to 1; the image has 1 (VUID-VkImageViewCreateInfo-subresourceRange-06725)". Stage 4 stops, exit code 1 (run b09; [Lesson 48](lesson:48#step-10), Step 10).
Q: Every way's view a view of [[layer]] 0?
A: All four ways write [[layer]] 0, the last over the others, and [[layers]] 1 to 3 are never written: the ten checks of the panels fail, 3 of 13 (run b08).

**Also required.** The plaid sampled and transfer destination; the counters' transfer-destination usage, for Step 17's
fill (`VUID-vkCmdFillBuffer-dstBuffer-00029`).

**Write** the steps `"source"` and `"results"`.

@nudge
What does a 2D view of one [[layer]] need to be told that the image's own view was not?

@nudge
`ImageView::Create` takes the image's description. Where can you still get it after the builder has built the image?

@mine

@seen Still stage 3.

## Step 15 · The blur, read straight from the image {think sim=15}

A new file, `Source/Shaders/direct.comp`, and one more step of `Setup`, `"blurs"`. One invocation a texel, in groups of
64 texels along one row or one column. Each fetches the 17 texels from 8 before its own to 8 after it, straight from
the plaid, and stores their average in its way's [[layer]]. One invocation along the rows, by numbers:

```
int dirX = 1, dirY = 0;                         // the pushed direction: along the rows
int groupX = 6, groupY = 394;                   // one group of the 16 x 1024
int firstX = groupX * 64, firstY = groupY;      // (384, 394): the group's first texel
int x = firstX + 2 * dirX, y = firstY + 2 * dirY; // (386, 394): invocation 2's texel
int from = x - 8 * dirX, to = x + 8 * dirX;     // 378 to 394: its 17 texels along the row
int red = (4 * 0xC8 + 0xFF + 12 * 0x14) / 17;   // 76: four of the red stripe, the white thread, twelve of the cloth
uint32_t reads = 17u * 1024 * 1024;             // 17825792: every texel fetched 17 times
```

The average is (76, 46, 57): the pixel "Along the rows, a stripe down is spread over 17 texels" reads.

**The contract.** `direct.comp`, local size 64: invocation k of group (gx, gy) blurs the texel first + k × dir, first
being (64 gx, gy) along the rows and (gx, 64 gy) along the columns. It averages the 17 texels from −8 to 8 along dir,
each coordinate clamped to the plaid, and stores the average in its [[layer]]. When the push's `count` is 1, it adds
its 17 fetches to `reads[way]` with `atomicAdd`. `"blurs"` makes the set layout both blurs share, four sets, and this
shader's pipeline with a push range of 16 bytes.

One shader serves both directions: the direction is pushed, (1, 0) or (0, 1). The push constant is one struct laid
out twice: the shader's block an `ivec2` `dir`, a `uint` `count` and a `uint` `way`. The C++ `Pass` is two `int32_t`
and two `uint32_t`, 16 bytes in the same order. The pipeline declares the range for the compute stage
(`AddPushConstantRange`, [Lesson 55](lesson:55#step-12), Step 12). The count is the shader's own: a `uint` that goes
up at every `texelFetch`, added at the end with `atomicAdd` ([Lesson 57](lesson:57#step-8), Step 8). Atomic, because
thousands of invocations add to one counter at once and a plain add loses some. The set layout: binding 0 the plaid
with the sampler, binding 1 a storage image, binding 2 the counters. Set w names the 2D view of [[layer]] w in
`GENERAL`, the layout a shader stores in. Size the pool for five sets: these four and Step 18's, which has the same
three kinds.

| Way | Group (gx, gy) | Its first texel | Invocation 2's texel and its 17 |
|---|---|---|---|
| rows, (1, 0) | (6, 394) | (384, 394) | (386, 394): x 378 to 394 |
| columns, (0, 1) | (394, 6) | (394, 384) | (394, 386): y 378 to 394 |
| rows, (1, 0) | (0, 0) | (0, 0) | (2, 0): x −6 to 10, the six below 0 clamped to 0 |

@byhand
Q: Along the columns, texel (394, 386)? Its 17 and their average?
A: (394, 378) to (394, 394): four of the blue stripe across (y 384 to 387), the yellow thread across (y 382), twelve of the cloth. The average is (42, 51, 85), the pixel "Along the columns, a stripe across is spread over 17 texels" reads.
Q: The two directions swapped at the push?
A: Each straight way covers 16 columns, or 16 rows, of its [[layer]] and no more: 0.27 reads a texel, and ten checks fail, 3 of 13 (run b01).
Q: The 17 taken across the line instead of along it?
A: The rows' way averages down and the columns' across: the four checks of the straight panels fail, 9 of 13 (run b12).
Q: One added to the counter an invocation, not its 17?
A: 1.00 reads a texel, and "Read straight, each texel is read 17 times" fails (run b03).
Q: `+=` in place of `atomicAdd`, in both blurs?
A: A race: most adds were lost. The four counters held 2.10, 2.05, 0.15 and 0.15 reads a texel, and the two checks of 17 and 1.25 fail (run b14). A race's numbers differ from run to run.

**Also required.** The clamp at the plaid's edge: the panels show texels 384 to 623 across and 384 to 591 down, so no
check reads a texel within 8 of the edge; checked only by reading. Set w's binding 1 in `GENERAL`:
[Lesson 57](lesson:57#step-9), Step 9 measured a storage image in another layout; a set naming another layout was not
measured here, checked only by reading.

**Write** `direct.comp`, the struct `Pass`, and the step `"blurs"` with its first pipeline.

@nudge
`gl_WorkGroupID` and `gl_LocalInvocationID` are `uvec3`s. What must you make them before you multiply by `pass.dir`?

@nudge
How many `imageStore`s does one invocation make, and at which texel?

@mine

@seen Still stage 3: `RunApps` checks `tiled.comp` before it runs the app.

## Step 16 · The blur, read through a tile {think sim=16}

A new file, `Source/Shaders/tiled.comp`, and more of `"blurs"`. The same result by another route. Each group first
copies its 64 texels of the line, and 8 more at each end, into a tile of 80 entries in shared memory, each texel fetched
once. It waits at a [[barrier]]; then each invocation averages its 17 from the tile. One invocation, by numbers:

```
int k = 10;                                     // invocation 10 of a group
int first = k, second = k + 64;                 // 10 and 74: the entries it fills, 74 being below 80
int texelOfSecond = second - 8;                 // 66: entry 74 holds the texel 66 along the line from the group's first
int own = k + 8;                                // 18: its own texel's entry; it averages entries 10 to 26
double perTexel = 80.0 / 64.0;                  // 1.25 fetches a texel, in place of 17
uint32_t tileBytes = 80 * 16;                   // 1280: 80 vec4s of shared memory
```

@figure line_tile

**The contract.** `tiled.comp`, with `direct.comp`'s local size, bindings and push: the group fills a `shared` tile of
80 `vec4`s, entry i the texel i − 8 along the line from its first (clamped), each entry once. `barrier()`; then
invocation k averages entries k to k + 16 and stores the average at its texel, if inside the plaid, counting its
fetches as `direct.comp` does. `"blurs"` also checks the tile's 1280 bytes with `SharedMemoryFits`, `NotSupported` when
they do not fit, and builds the second pipeline.

Shared memory is one group's own ([Lesson 57](lesson:57#step-1), Step 1): no group can read another's tile, so the 8
texels beyond each end, the [[halo]] ([Lesson 57](lesson:57#step-2), Step 2), are loaded by the group itself. An
invocation reads 17 entries, most of them written by others: `barrier()` makes every invocation of the group wait until
all have filled theirs ([Lesson 57](lesson:57#step-3), Step 3). The picture cannot be trusted to show a missing one
([Lesson 57](lesson:57#step-4), Step 4), so stage 3 looks for `OpControlBarrier` in the compiled shader. Every
invocation of a group must reach the same [[barrier]], so nothing returns before it: the test for the plaid's edge
comes after, around the store. `SharedMemoryFits` ([Lesson 55](lesson:55#step-11), Step 11) compares the bytes with
`maxSharedMemorySize`, at least 16384 on every device ([Lesson 55](lesson:55#step-5), Step 5).

| Invocation k | Entries it fills | Its own entry | The entries it averages |
|---|---|---|---|
| 0 | 0 and 64 | 8 | 0 to 16 |
| 15 | 15 and 79 | 23 | 15 to 31 |
| 16 | 16 | 24 | 16 to 32 |
| 63 | 63 | 71 | 63 to 79 |

@byhand
Q: Which group's texel does entry 0 hold, and entry 79?
A: Entry 0 the texel 8 before the group's first; entry 79 the texel 71 after it, 8 past the group's last.
Q: Entry i filled with the texel i, not i − 8?
A: The tile starts at the group: every tiled texel shows the average of the 17 texels 8 further on. Four checks fail, "its own 17" and "before" for the rows and for the columns, 9 of 13 (run b11). The two "after" checks pass by chance: 8 texels on, the 17 hold the same thread, stripe and cloth.
Q: Without the 8 entries before the group? After it?
A: Entries 0 to 7, or 72 to 79, are never written: the two "before" checks fail (run b05), or the two "after" (run b06). Both count 72 fetches for 64 texels, 1.12 reads a texel, so "Through the tile, each texel is read 1.25 times" fails too: 10 of 13 each.
Q: Every invocation copying the whole tile?
A: The blur is right, 80.00 reads a texel, and "Through the tile, no more than 1.25 times" fails, 12 of 13 (run b02).
Q: No `barrier()`?
A: `RunApps` stops at stage 3: "The tile is filled before it is read" (run b04).
Q: A return before `barrier()` for a texel past the edge?
A: Every check passes (run b07): at 1024 texels and groups of 64, no invocation is past the edge. Undefined behaviour that nothing here can show: checked only by reading.

**Also required.** `SharedMemoryFits` before the pipeline is built: this GPU allows 32768 bytes (`renders/gpu.out`), so
it never fails here, checked only by reading. One Info line: the tile's entries and its bytes.

**Write** `tiled.comp`, and the rest of `"blurs"`.

@nudge
80 entries, 64 invocations. A loop that starts at the invocation's own place: in steps of what, and up to where?

@nudge
Where must `barrier()` be, relative to the loop and to the `if` that tests the edge?

@mine

@seen Every stage runs now, and the picture is still Step 13's: one colour. The one check that passes reads the
background just past the tiled reads bar; the other twelve read the same colour where they expect a panel or a bar.

## Step 17 · Four ways, each counted once and timed {think sim=17}

`Blur.hpp` and `Blur.cpp` again: the option `--runs`, and one more step of `Setup`, `"measure"`. Each way runs once
counting its reads, not timed, then `--runs` times without counting, with the CPU's clock around each, as in Step 12.
One way, by numbers:

```
uint32_t way = 3;                                         // columns, tiled
bool rows = way % 2 == 0;                                 // false: columns
bool straight = way < 2;                                  // false: tiled.comp's pipeline
DispatchSize groups = rows ? DispatchSize{16, 1024, 1} : DispatchSize{1024, 16, 1}; // 1024 x 16 x 1
int32_t dirX = rows ? 1 : 0, dirY = rows ? 0 : 1;         // (0, 1)
uint32_t counted = 1024 * 16 * 80;                        // 1310720: its counter, after its one counted run
double perTexel = counted / (1024.0 * 1024.0);            // 1.25
```

**The contract.** `"measure"` fills the four counters with 0 and [[moves]] the four [[layers]] to `GENERAL`. It runs
each way once with `count` 1, not timed, then `--runs` times with `count` 0, timed, the median kept. Then it reads the
counters back, works out each way's reads a texel, and [[moves]] the [[layers]] to `SHADER_READ_ONLY_OPTIMAL`.
`--runs 0` is `InvalidArgument`.

The counting is an atomic add an invocation, a million adds a run to one shared counter: work the blur does not need,
so only the untimed run counts. The counters are filled with 0 once, before everything, and each way has its own. A
barrier goes from that fill to the shaders' reads and writes, an add being both. All four [[layers]] go to `GENERAL`
in one move from `UNDEFINED`, for nothing in them is worth keeping: `TransitionImage` with the image's own handle
[[moves]] every [[layer]]. After the last run they go to `SHADER_READ_ONLY_OPTIMAL`, where Step 18's shader reads
them. Each run's barrier to the host's reads, and `Invalidate` before the counters are read, are Step 12's.

| Way | Pipeline | Groups | Direction | Panel |
|---|---|---|---|---|
| 0, rows, straight | `direct.comp` | 16 x 1024 | (1, 0) | top left |
| 1, columns, straight | `direct.comp` | 1024 x 16 | (0, 1) | top right |
| 2, rows, tiled | `tiled.comp` | 16 x 1024 | (1, 0) | bottom left |
| 3, columns, tiled | `tiled.comp` | 1024 x 16 | (0, 1) | bottom right |

@byhand
Q: Way 0's counter after its counted run, and its reads a texel?
A: 17825792, 17.00: 16 × 1024 groups of 64 invocations, 17 fetches each.
Q: The timed runs counting too, with `--runs 5`?
A: Each counter holds six runs' reads: 102.00 and 7.50 a texel, and "Through the tile, no more than 1.25 times" fails, 12 of 13 (run b15). The straight ways' bar is full either way.
Q: The barrier after the fill of the counters left out?
A: Every check passes and the validation layer reports nothing (run b13). In App A the same mistake was a hazard (run a14), because there the fill and the dispatch share one command buffer. Here the fill is a submission of its own, which `ImmediateSubmit` has waited for before the first dispatch is recorded. Checked only by reading.

**Also required.** `--runs`, default 5. The timing itself, the barriers to the host and the `Invalidate`: as in Step
12, checked only by reading. One Info line a way: its name, its count, its reads a texel and its median.

**Write** the option and the step `"measure"`.

@nudge
Fill the counters once, before the loop over the ways, or before each way? What would each choice count?

@nudge
`vkCmdPushConstants` needs a pipeline's [[layout]]. Which pipeline's?

@mine

@seen The four ways run and are logged, 17.00 and 1.25 reads a texel, but nothing draws them yet: the picture is still
one colour, and the same one check passes.

## Step 18 · The picture: four panels and their bars {think sim=18}

A new file, `Source/Shaders/show.comp`, one more step of `Setup`, `"picture"`, and the frame's dispatch and blit. Four
panels, one a way, each a corner of that way's [[layer]] texel for texel, and under each its reads bar and its time
bar:

@figure picture_b

The pixel the check of Step 15's texel reads, by numbers:

```
int px = 10, py = 18;                           // "Along the rows, a stripe down is spread over 17 texels"
int way = px / 256 + 2 * (py / 256);            // 0: rows, straight; the squares are 256 a side
int qx = px - 256 * (px / 256) - 8;             // 2: the place in the panel, 8 pixels in from the square
int qy = py - 256 * (py / 256) - 8;             // 10
int texelX = 384 + qx, texelY = 384 + qy;       // (386, 394) of layer 0: Step 15's texel
float tiledBar = 240.0f * 1.25f / 17.0f;        // 17.6: a tiled way's reads bar, places 0 to 17
```

**The contract.** `show.comp` draws the 512 by 512 picture. Way w's panel, 240 by 208, starts at (8, 8) in the square
at (256 (w mod 2), 256 (w / 2)). Its pixel (i, j) is texel (384 + i, 384 + j) of [[layer]] w. Under the panel, at its
lines 214 to 221 and 226 to 233: the reads bar and the time bar. `"picture"` makes the report, the picture, its
set and its pipeline, and refuses a target smaller than 512 by 512, `InvalidArgument`; each frame is Step 11's.

The results' own view is a 2D array (Step 14): the shader declares a `sampler2DArray`, and `texelFetch` takes a third
coordinate, the [[layer]], here the way. The reads bar is 240 pixels for 17 reads a texel; the time bar 240 for the
slowest way. The CPU works both out into a `std430` block of two arrays of four `float`s, 32 bytes, laid out as the
C++ `Report`. The set comes from Step 15's pool, sized for it. The frame: the picture [[moved]] to `GENERAL`, the
dispatch, the picture to `TRANSFER_SRC_OPTIMAL`; after the clear, the barrier from the clear to the blit, and the blit
onto the middle of the target.

@byhand
Q: Picture pixel (274, 294)?
A: Way 3, columns tiled; place (10, 30); texel (394, 414) of [[layer]] 3: (62, 41, 87), what "Through the tile, the columns average their own 17" expects.
Q: The checks at (25, 481) and (26, 481): which places of which bar?
A: Way 2's reads bar, places 17 and 18. 17.6 draws 17 and not 18: "Through the tile, each texel is read 1.25 times" and "no more than 1.25 times".
Q: The picture's shader given the 2D view of [[layer]] 0 in place of the image's own view?
A: Stage 4 (run b10). The validation layer (1.4.357) reports at the picture's `vkCmdDispatch` "the combined image sampler descriptor [VkDescriptorSet 0x3f000000003f, Set 0, Binding 0, Index 0, variable "results"] VkImageViewType is VK_IMAGE_VIEW_TYPE_2D but the OpTypeImage has (Dim = 2D) and (Arrayed = 1)." (`VUID-vkCmdDispatch-viewType-07752`); the messenger lets the call go on, and the run ends "The validation layer reported 1 error(s)", exit code 1.

**Also required.** Step 11's rules for the picture, its layouts, the barrier and the blit, for the same reasons. A
target smaller than 512 by 512 refused: as in Step 11, checked only by reading.

**Write** `show.comp`, the step `"picture"`, and the frame's part before and after the clear.

@nudge
`p.x / 256` is 0 or 1 for a pixel of the picture. What does that give you, with `p.y / 256`?

@nudge
The bars start at the panel's left edge. From which place, and at which lines of the panel's own coordinates?

@mine

@seen

# Run it

## Step 19 · Run it {quick}

```
RunApps.bat 77
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run with the course's
[[reference]] framework in place of yours. In a window, `RunApps.bat 77a window` and `RunApps.bat 77b window`; both
finished apps ran so, each capture checked against its spec (`renders/window.out`):

@terminal renders/window.out 1-10

`RunApps` checks that the work was done and counted: the texels each format gives back, the bytes a texel, the sums,
the four blurs, the reads a texel. It checks no time. What it cannot see is yours to check by reading: Steps 9, 12, 15,
16 and 17 list it, each with its reason.

Then read your own logs, `Apps\77a\Output\RunApps\Gradients.log` and `Apps\77b\Output\RunApps\Blur.log`, beside
Step 5's. Which format does your GPU read fastest? Does the tile pay more on yours? Do rows beat columns? Then play:
`RunApps` passes no option, so from the course folder `Apps\77a\Build\app.exe --runs 21` starts the app it built,
with a median of 21 runs; `--width 640 --height 640` shows the picture on its cleared background.

@box At work
A slow kernel is placed on Step 2's chart first: its measured FLOPs a second against its intensity, under the GPU's
two ceilings. Which ceiling it is under says what to work on; work on the other changes nothing. And a kernel's time
counts only once its results are checked: run a01 was fast, and wrong.
@end

# Where this shows up next

- [Lesson 78](lesson:78) turns to the engine again: robustness and null descriptors.
- [Lesson 80](lesson:80) is timestamp queries: the GPU's own clock, in place of the CPU's clock these two apps
  timed with.
