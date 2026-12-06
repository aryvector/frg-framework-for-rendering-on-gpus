lesson: 138
title: Accumulation buffers
emoji: 🧺
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 137, about ten minutes. A colleague's glossy floor comes out 1.6% too bright at exponent 64 and
twice the answer at exponent 1. Before you open a hint, say what 65 / 64 and 2 / 1 have in common.

@fixit 137a

# Before you start

@outcome
A path tracer that keeps going: each frame's samples folded into a **running average** that every later frame
improves; the **reset** that throws the average away when the picture changes; and the **cost**, how many frames a
target noise takes. Measured first, on the course's GPU (lavapipe, a software GPU that runs on the CPU): Lesson 136's floor for 64 frames of 4 samples, the sky doubled
halfway, a true running average beside a [[moving]] one; then 1,024 frames, and the history in 8 bits. Then
`Accumulation.cpp`, in three steps.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A running average {background}

A path tracer that draws each frame from scratch is stuck at one frame's noise. Keep an image of the average instead,
the **history**, and fold each new frame into it:

```
average = average + (frame - average) x weight
```

With weight 1 the frame replaces the average; with 1/2 it is the mean of the two; with 1/3, of three. In general the new
frame's **weight** is its share of everything so far: its samples over all the samples so far, its own included. Then
the history is always the mean of every sample so far, each frame counted by its samples (the plain mean of the frames
when they hold equally many samples), and after N frames of s samples its noise is Lesson 136's
`sigma / sqrt(N x s)`, sigma one sample's spread, still falling.

A **[[moving]] average** gives every frame the same share instead, alpha, say 0.2. Old frames then fade away on their
own, which is why temporal [[filters]], the ones that blend each new frame into what the frames before it left, use one
on purpose; the price is a floor. Unrolled, the average is alpha times the newest frame, plus alpha (1 - alpha) times the
one before, plus alpha (1 - alpha)^2 times the one before that, and so on. The frames are independent, so their spreads
add as squares: one frame's spread squared times alpha^2 (1 + (1 - alpha)^2 + (1 - alpha)^4 + ...), and that sum is
1 / (1 - (1 - alpha)^2), which is 1 / (alpha (2 - alpha)). So the noise settles at one frame's spread times
`sqrt(alpha / (2 - alpha))`, a third of it at alpha 0.2, and stays there. One frame's spread, not one sample's: for a
frame of 4 samples of spread 0.298 it is 0.149, and the floor 0.0497.

## Step 2 · Measured: 64 frames {background}

`renders/shaders/accumulate.comp`: Lesson 136's floor with albedo 0.5, 4 uniform samples a frame, the frame's index in
the seed so every frame draws new numbers; the left half folded in with the weights the framework's `NextAccumulationFrame`
gives, the right half with weights never less than 0.2. 256 by 128, 64 frames; from frame 32 the sky is twice as
bright, and the scene's version changes with it. The history is a 32-bit float image, read back after chosen frames
(`renders/measure138.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`). It was measured
with the validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318), with the layer's default
checks only (synchronization validation is not turned on). The program's own messenger takes the layer's errors and
lets each call go on (it returns `VK_FALSE`); a case's last line, "layer: nothing", means the messenger received no
error in it, and it received none in any case:

@terminal renders/make.out 1-14

@figure noise

One frame of 4 samples spreads by 0.149, Lesson 136's 0.298 over the square root of 4. After 8 frames the running half
spread by 0.0525, after 32 by 0.0263: close to 0.149 over the square roots of 8 and 32, 0.0527 and 0.0263. The [[moving]] half
was already at its floor, 0.0496 against 0.0497: by hand, 0.149 x sqrt(0.2 / 1.8) = 0.04967 (`make.out` prints it with
the answer's `MovingAverageNoiseFloor`, the function Step 10 asks for). After the reset at frame 32 both started again
from one frame, 0.2966 and 0.2989 under the doubled sky, and at frame 63, the 32nd since the reset, the running half was
at 0.0530, the [[moving]] one at 0.0988, near its floor for a sky twice as bright, 0.298 x sqrt(0.2 / 1.8) = 0.0993.

## Step 3 · When to throw the average away {background}

The history is the average of one picture. Move the camera, edit the scene, resize the window, change the bounce
count, and it is the average of another: kept, the old picture smears into the new. So each frame comes with a **key**,
everything that decides the picture, and the framework compares it with the key the average was made under:

@figure key

@terminal renders/make.out 15-22

With the scene's version left unchanged, nothing reset at frame 32: the running half went on averaging, and after 64
frames it was the mean of both skies, 0.5003. The [[moving]] half came out right, 0.6671: it forgets on its own, which is
why a missing reset hides best in a [[moving]] average.

The first frame is a reset too, whatever its key: nothing has been accumulated, and the history holds whatever the image
held before, garbage or the last scene's average.

## Step 4 · Measured: three more mistakes {background}

@terminal renders/make.out 23-38

@terminal renders/make.out 61-68

- **The frame's index left out of the seed**: every frame drew the same numbers, so the average of 32 frames is one
  frame: the spread stayed at 0.1484.
- **The [[moving]] share in both halves**: the left half stalled at the floor too, 0.0999.
- **A reset blended, not assigned**: weight 1 gives `old + (frame - old) x 1`, which is the frame only while the old
  value is an ordinary number. In IEEE arithmetic, and on the course's GPU, NaN stays NaN, since any sum with a NaN in
  it is NaN; infinity becomes NaN, infinity minus infinity; and a huge old value swallows the frame: in float,
  `1e30 + (0.5 - 1e30)` is 0. A Vulkan shader need not even keep a NaN or an infinity: unless it declares the SPIR-V
  execution mode `SignedZeroInfNanPreserve`, the GPU may assume that none ever appears, and what it makes of one is
  undefined (Vulkan-Docs 1.4.357, the SPIR-V environment appendix; `accumulate.comp` declares no such mode,
  `renders/spec.txt`). The history started as NaN, as an image's memory may, and stayed NaN: each half's mean read NaN
  after every frame read back (the spread printed beside a NaN mean means nothing), and the 8-bit frame image after
  frame 63 averaged 1.0000: lavapipe wrote the NaN as 1, white. No specification says what a NaN written to 8 bits becomes: the
  shader's write is encoded as the Khronos Data Format Specification says ("Texel Encode" in Vulkan-Docs 1.4.357), and
  that specification (1.4.0) leaves rounding and special values to the API; Vulkan's own "Conversion From
  Floating-Point to Normalized Fixed-Point" clamps to 0 to 1 and does not mention a NaN either (`renders/spec.txt`). So
  another GPU may show it otherwise. Assigning the frame on a reset does not read the old value at all.

## Step 5 · Measured: why 32 bits {background}

@terminal renders/make.out 39-60

In 8 bits the history failed twice. At frame 32, one frame under the doubled sky, its mean was 0.6469 where 32-bit had
0.6704: a frame's estimates above 1 were clamped, since an 8-bit unsigned normalised value holds 0 to 1. And over 1,024
frames it stopped improving: 0.0195 at 64 frames, then 0.0137 at 256 and still 0.0137 at 1,024, where 32 bits reached
0.0047; its mean drifted to 0.3407. A late frame's correction, `(frame - average) / N`, is smaller than half a step of
1/255 once N is large, and, rounded to nearest, comes to nothing; the 32-bit float history keeps them all. Not quite
nothing at first: a frame's estimate lies between 0 and 1 around a mean of 1/3, so it can stray 0.67 above the average
but only 0.33 below, and for a while only the large upward corrections still reach half a step. A model of this case on
the CPU, with the shader's random numbers and the same weights (`renders/eightbit.py`, its output
`renders/eightbit.out`), gives the GPU's 0.0195, 0.0137 and 0.3407 when it rounds to nearest; in it, pixels stepped up
153,564 times and down 126,085 times between frames 64 and 255, then up 144 times and never down: the average climbed
to 0.3407 and froze. Rounding to nearest is not required: Vulkan's conversion to 8 bits says implementations *should*
round to nearest, and the Data Format Specification leaves rounding to the API (`renders/spec.txt`). A GPU that rounds
down loses every correction below a whole step, and its average falls: in the same model, 0.0445 after 1,024 frames.

## Step 6 · What the framework decides {background}

- **Whether the average is still valid**: every field of the key equal, the camera's matrix, the scene's version, the
  size, the bounce count.
- **The next frame**: a reset when nothing is accumulated or the key changed: frames and samples 0, the key the new one.
  The weight is the frame's samples over the samples so far plus its own, taken before it is counted: 1 after a reset,
  then 1/2, 1/3 for equal frames, and a frame of 12 samples after one of 4 gets 12 / 16. A frame has at least 1 sample:
  with none, the first weight would be 0 / 0.
- **The update**: `average + (sample - average) x weight`, a channel at a time.
- **The noise**: `sigma / sqrt(frames x samples a frame)`, sigma one sample's spread; infinite with no frames or no
  samples.
- **The cost**: the fewest frames that reach a target noise, at least 1: the ceiling of `(sigma / target)^2 / samples`,
  stepping back one frame while one fewer already reaches it, within a relative 1e-12. The target is above 0, and a
  frame has at least 1 sample: otherwise no number of frames reaches it.
- **The [[moving]] floor**: one frame's spread times `sqrt(alpha / (2 - alpha))`.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/PathTracing/Accumulation.cpp` (new) | the reset; the update and the noise; the cost and the floor | 8 to 10 |

`Accumulation.hpp` is given, with `AccumulationKey`, `AccumulationState` and `AccumulationStep`. Run `TestEngine.bat
138` (Linux: `./TestEngine.sh 138`) before writing anything. No test passes; 11 wait:

@terminal sim/step-0.txt 3-28

# Part 3 · Build it

## Step 8 · The reset {think} `bool AccumulationStillValid(const AccumulationKey& before, const AccumulationKey& now) noexcept;   AccumulationStep NextAccumulationFrame(AccumulationState& state, const AccumulationKey& now, uint32_t samplesPerFrame) noexcept;`

@job
`AccumulationStillValid` says whether an average made under one `AccumulationKey` still describes the picture another
key asks for. `NextAccumulationFrame` is called once a frame, before the frame is folded in: given what has been
accumulated so far (the `AccumulationState`), the key of the picture now, and this frame's samples a pixel, it returns
the frame's instructions, an `AccumulationStep`: whether to start the average over, the frame's index in it, and its
share of it, the weight. It also [[moves]] the state on by this frame. Neither can fail. Both go in the new
`Accumulation.cpp`.

@idea
1. **Is the average still of this picture?** The key holds everything that decides the picture (Step 3): the camera's
   matrix, 16 numbers in a `std::array`, the scene's version, the width and the height, and the most bounces. Still
   valid means every one of them equal, since any one changes the picture; `std::array`'s `==` compares all 16 numbers
   of the matrix, exactly.
2. **Two reasons to start over.** Nothing to keep: no frame has been accumulated yet, and the history holds whatever the
   image held before, garbage or the last scene's average. Nothing worth keeping: the key the average was made under,
   which the state remembers, is no longer valid for the key now, by station 1's function.
3. **Starting over.** The state's frames and samples go back to 0, and the key now becomes the state's key: the count
   starts again, and the next frame, under the same key, is not a reset again.
4. **The frame's share.** Its index is the frames counted so far, 0 after a reset. Its weight is its share of all the
   samples once it is in (Step 1): its samples over the samples so far plus its own, taken before it is counted, so
   that after a reset it is 4 / (0 + 4), exactly 1, the frame replacing the history. Samples, not frames: a frame of 12
   samples after one of 4 holds three quarters of them. The division is done in `double`: the samples are a 64-bit
   count, and a float holds whole numbers exactly only up to 2^24. No test comes near that (the most samples any test
   counts is 40): with the division in float, every test passed (`renders/mutations.out`, "next: the weight in float"),
   so this is checked only by reading it. A frame has at least 1 sample, and the header makes
   that the caller's to keep: with none, the first weight would be 0 / 0.
5. **Counting the frame in.** Then the state gains 1 frame and this frame's samples. The state is the caller's own,
   passed by reference, so the next call sees this one's count. The figure is the decision.

@figure key

@plan
1. Make `Accumulation.cpp`, the file Step 7 names, with its definitions inside the module's namespace,
   `FRG::PathTracing`, and above it a using-namespace line for `FRG::RayTracing`, whose `Vec3` (Lesson 129) Step 9 uses.
2. `AccumulationStillValid`: true when the two keys' [[view]]-projection matrices are equal (the arrays compared whole), and
   their scene versions, their widths, their heights and their most bounces are equal too.
3. `NextAccumulationFrame`: make an `AccumulationStep`. It is a reset when the state holds no frames, or when
   `AccumulationStillValid` says the state's key no longer holds for the key now.
4. On a reset, set the state's frames and samples to `0u` and its key to the key now.
5. The step's frame: the state's frames. Its weight: the samples a frame over the sum of the state's samples and the
   samples a frame, both as `double`, the quotient made a `float`.
6. Add 1 to the state's frames and the samples a frame to its samples. Return the step.
7. Define both `noexcept`, as the header declares them.

@rules
still valid means every field of the key equal: all 16 numbers of `viewProjection`, `sceneVersion`, the width and the height of `extent`, and `maxBounces` | the header: "every field equal"; any one of them changes the picture. Step 3: with the scene's version left unchanged, the running half averaged two skies, 0.5003. The test "Anything that changes the picture throws the average away" changes each field alone, the camera by one thousandth in one number (element 12), and expects each to be no longer valid; each field left out of the comparison was caught (`renders/mutations.out`). The other 15 numbers of the matrix are not: with only element 12 compared, every test passed (`renders/mutations.out`, "valid: one number of the camera"), so they are checked only by reading it. "An unchanged frame keeps the average" expects two equal keys valid.
a reset when the state's `frames` is 0, whatever the key | the header: "With nothing accumulated yet ... it starts over". The history holds garbage, or the last scene's average, until a first frame replaces it (Step 3). The test "The first frame replaces whatever the buffer held" gives a fresh state a default key, equal to the state's own default key, and expects a reset; an empty state not taken as a reset failed it (`renders/mutations.out`).
a reset when the state's key is no longer valid for the key now | the header: "or a key that is no longer valid". The average is of another picture. The test "A changed picture starts the count again" changes the scene's version after five frames and expects a reset; with only an empty state taken as a reset, it failed (`renders/mutations.out`, "next: a changed key not a reset").
on a reset, `frames` and `samples` go to 0 and `key` becomes the key now | the header: "frames and samples 0, the key now, and reset true". The count starts again: with the samples at 0 the weight comes out 4 / (0 + 4) = 1, and with the new key kept, the next frame, under the same key, does not reset again. Samples kept, frames kept, or the key not kept on a reset: each was caught (`renders/mutations.out`). The test "A changed picture starts the count again" expects frame 0 and weight 1, then 1 frame and 4 samples in the state, then a next frame that is not a reset, with weight 0.5.
`frame` is the frames so far, before this one is counted | the header: "frame is the frames so far"; it is the frame's index in the average, 0 after a reset, as the tests "The first frame replaces whatever the buffer held" and "A changed picture starts the count again" expect; one more failed both (`renders/mutations.out`).
the weight is samplesPerFrame over the state's samples plus samplesPerFrame, taken before the frame is counted | the header: "taken before this frame is counted". 4 / (0 + 4) is 1, the first frame replacing the history, and the tests compare it with exactly `1.0f`; counted first, it would be 4 / 8, and five tests failed (`renders/mutations.out`, "next: weight after counting"). For equal frames it is 1, 1/2, 1/3, 1/4: the test "Equal frames get 1, 1/2, 1/3: the running mean".
samples, not frames | a frame of 12 samples after one of 4 holds three quarters of all the samples: the test "A frame with more samples counts for more" expects 12 / 16 = 0.75, where 1/2 would undercount it. The GPU test catches it too, with its frames of 8 and 16 samples after the reset (`renders/mutations.out`, "next: weighted by frames").
then `frames` grows by 1 and `samples` by samplesPerFrame | the header: "Then the frame and its samples are added". The test "Equal frames get 1, 1/2, 1/3: the running mean" expects 4 frames and 16 samples after four frames of 4; the samples not counted, four tests failed (`renders/mutations.out`).
both `noexcept`, as the header declares them | C++ refuses a definition whose exception specification differs from its declaration's: without it, the code does not build (`renders/mutations.out`, "next: noexcept left out", measured on `NextAccumulationFrame`; the rule is the same for `AccumulationStillValid`). Comparisons and counting cannot fail.

@checks Three tests of this step's rules, the first frame, equal frames and more samples, also fold numbers in with Step 9's `Accumulate`, so they pass there. The GPU test runs a compute shader; without a Vulkan device it is reported as skipped.

@hint
`std::array` has an `==` that compares every element, exactly. Turn both numbers of the weight into `double` before
dividing: in integers, 4 / 8 is 0. The state is passed by reference, so the function changes the caller's own.

@pseudo
AccumulationStillValid(before, now):
    true when viewProjection, sceneVersion, extent.width,
    extent.height and maxBounces are all equal

NextAccumulationFrame(state, now, samplesPerFrame):
    step.reset = state.frames == 0
                 or not AccumulationStillValid(state.key, now)
    if step.reset:
        state.frames = 0, state.samples = 0, state.key = now
    step.frame = state.frames
    step.weight = float(double(samplesPerFrame)
                        / double(state.samples + samplesPerFrame))
    state.frames += 1, state.samples += samplesPerFrame
    return step

@mine

@seen

## Step 9 · The update and the noise {quick} `RayTracing::Vec3 Accumulate(RayTracing::Vec3 average, RayTracing::Vec3 sample, float weight) noexcept;   double ExpectedNoise(double sigmaPerSample, uint32_t samplesPerFrame, uint64_t frames) noexcept;`

@job
`Accumulate` is the running average's update, the one the shader makes for every pixel: it [[moves]] the `average` towards
the new `sample` by the `weight`, a channel at a time, and returns the new average. `ExpectedNoise` says how much the
average still spreads after `frames` frames of `samplesPerFrame` samples, given one sample's spread: infinite when there
are no frames or no samples, since there is no estimate yet. Neither can fail.

@idea
1. **The update, as a step.** Step 1's formula, written as a step from the old average towards the sample: the average
   plus the sample's difference from it, times the weight, a channel at a time. Weight 1 lands on the sample, 1/2
   halfway; one multiply a channel, the form the shader uses.
2. **Weight 1 is not special here.** On a reset a shader assigns the frame instead of blending it: blended, a NaN stays
   NaN, an infinity becomes NaN, and an old 1e30 swallows the frame (Step 4). That choice is the shader's: the GPU
   test's shader assigns when the weight is 1, and its history starts as NaN. `Accumulate` is the formula, nothing more.
3. **The noise.** Lesson 136's law, one sample's spread over the square root of the samples in the average, with the
   samples the frames times the samples a frame: frames of 4 samples add up like samples, as Step 2 measured. The
   product is taken in `double`.
4. **No estimate is not a perfect estimate.** With no frames, or no samples, the answer is infinity, returned before
   the formula: sigma / 0 is infinity only while sigma is above 0, and 0 / 0 is NaN. The figure is the noise, measured.

@figure noise

@plan
1. `Accumulate`: return a `Vec3` whose every channel is the average's, plus the sample's minus the average's times the
   weight.
2. `ExpectedNoise`: if the frames are `0u` or the samples a frame are `0u`, return
   `std::numeric_limits<double>::infinity()`.
3. Otherwise return the sample's spread over the square root (`std::sqrt`) of the frames times the samples a frame,
   each turned into a `double` first.
4. Define both `noexcept`, as the header declares them.

@rules
`Accumulate` gives average + (sample - average) × weight, a channel at a time | the header's formula, "as the shader does it": one multiply. The test "The first frame replaces whatever the buffer held" folds the sample (0.5, 0.25, 1) into an average of (123, -4, 9) with weight 1 and compares the result with the sample exactly; "Equal frames get 1, 1/2, 1/3: the running mean" folds 1, 2, 3 and 4 in with the weights of Step 8 and expects 2.5. Green taken from the red sample, and the sample in place of the change, were each caught (`renders/mutations.out`).
`ExpectedNoise` is sigmaPerSample / sqrt(frames × samplesPerFrame) | the header's formula. Step 2: 8 frames of 4 samples spread like 32 samples, 0.0525 against 0.149 / sqrt(8). The test "The noise after N frames is Lesson 136's law" expects 0.018625 both for 64 frames of 4 and for 1 frame of 256 samples, with a sigma of 0.298: counted by frames alone, the first would come out twice as large, 0.298 / sqrt(64), and three tests failed (`renders/mutations.out`, "noise: frames only").
no frames, or no samples: infinity, returned before the formula | the header: "Infinite with no frames, or no samples". There is no estimate yet, not a perfect one. sigma / 0 is infinity only while sigma is above 0, and 0 / 0 is NaN: the test asks it of a sigma of 0, with no frames and with five frames of no samples; without the branch, and with no samples left out of it, it failed (`renders/mutations.out`).
both `noexcept`, as the header declares them | C++ refuses a definition whose exception specification differs from its declaration's: without it, the code does not build (`renders/mutations.out`, "noise: noexcept left out", measured on `ExpectedNoise`; the rule is the same for `Accumulate`). Arithmetic cannot fail.

@checks

@hint
`std::numeric_limits<double>::infinity()` is the infinity, `std::sqrt` the root; the test asks with `std::isinf`.
Multiply `double(frames)` by `double(samplesPerFrame)`. `Vec3` is Lesson 129's `std::array<float, 3>`, so the update returns its
three channels in braces.

@pseudo
Accumulate(average, sample, weight):
    for each channel k:
        result[k] = average[k] + (sample[k] - average[k]) * weight
    return result

ExpectedNoise(sigmaPerSample, samplesPerFrame, frames):
    if frames == 0 or samplesPerFrame == 0: return infinity
    return sigmaPerSample
           / sqrt(double(frames) * double(samplesPerFrame))

@mine

@seen

## Step 10 · The cost and the floor {think} `uint64_t FramesToReach(double sigmaPerSample, uint32_t samplesPerFrame, double targetNoise) noexcept;   double MovingAverageNoiseFloor(double sigmaPerFrame, double alpha) noexcept;`

@job
`FramesToReach` says what a target noise costs: the fewest frames, at least 1, after which Step 9's `ExpectedNoise` is
at most `targetNoise`, for frames of `samplesPerFrame` samples, one sample spreading by `sigmaPerSample`.
`MovingAverageNoiseFloor` says where a [[moving]] average, every frame given the same share `alpha`, stops getting
better, from one frame's spread (Step 1). The caller keeps the target above 0 and the samples at least 1 (the header's
preconditions). Neither can fail.

@idea
1. **Turn the law round.** Lesson 136's sigma / sqrt(N s) is at most the target when N is at least
   (sigma / target)^2 / s. The fewest whole frames is the ceiling of that.
2. **At least one frame.** A scene with no noise, sigma 0, gives 0 and a ceiling of 0, but the picture still takes the
   one frame that draws it.
3. **Floating point's trap: a hair above a whole number.** A number that is whole on paper can come out a hair above
   it, and its ceiling is then one frame too many: (0.9 / 0.03)^2 / 4 is 225 on paper and 225.00000000000006 in
   `double`, whose ceiling is 226. So after the ceiling, ask downwards: while one frame fewer already reaches the
   target, take it. Ask with Step 9's `ExpectedNoise`, which gives the noise after a number of frames, so the answer is
   judged by the same arithmetic the test judges it by. A loop, not a single check: after each frame taken off, it asks
   again.
4. **An allowance of a relative 1e-12.** The same hair works the other way: 0.9 / sqrt(900) is 0.030000000000000002
   in `double`, above the 0.03 it equals on paper. Compared exactly, 225 frames would not reach the target, and the
   step back would stop at 226; so "reaches" means at most the target times (1 + 1e-12).
5. **What the caller keeps.** A target of 0 is reached by no number of frames, and 0 samples a frame divides by 0: the
   header makes both the caller's to avoid, and nothing here checks them.
6. **The floor.** Step 1's formula: one frame's spread times the square root of alpha over (2 - alpha). The figure is
   the search.

@figure cost

@plan
1. `FramesToReach`: the ratio of the sample's spread to the target; the estimate, that ratio squared, over the samples a
   frame as a `double`.
2. The answer: `1u` if the estimate is at most 1; otherwise the estimate's ceiling (`std::ceil`), made a `uint64_t`.
3. While the answer is above 1 and `ExpectedNoise` at one frame fewer is at most the target times (1 + 1e-12), take
   one frame off. Return the answer.
4. `MovingAverageNoiseFloor`: the frame's spread times the square root of alpha over (2 - alpha).
5. Define both `noexcept`, as the header declares them.

@rules
the estimate is (sigma / target)^2 / samplesPerFrame, and the answer its ceiling | the header: "the ceiling of (sigma / target)^2 / samplesPerFrame", the fewest whole frames that reach it. The test "The frames a target noise costs" expects 1,444 frames for a sigma of 0.298 at 4 samples a frame to reach 1/255, (0.298 × 255)^2 / 4 being 1443.6, and 1 frame to reach 0.5; and it checks that `ExpectedNoise` at the answer for a target of 0.01 is at most 0.01. Rounded down, it failed (`renders/mutations.out`).
at least 1 frame | the header: "The fewest frames, at least 1". A scene with no noise, sigma 0, gives 0 and a ceiling of 0, but the picture still takes the one frame that draws it: the test asks `FramesToReach` for a sigma of 0 at 4 samples a frame and a target of 0.01, and expects 1; without the at-least-1, it failed (`renders/mutations.out`).
then one frame fewer while the answer is above 1 and `ExpectedNoise` at one frame fewer is at most the target times (1 + 1e-12) | the header: "one frame fewer is taken while it already reaches the target". The test "On an exact boundary, not one frame too many": (0.9 / 0.03)^2 / 4 is 225 on paper and 225.00000000000006 in double, whose ceiling is 226. It also expects 900 at 1 sample a frame and 450 for a sigma of 1.8 at 8. Without the step back, it failed (`renders/mutations.out`). No test needs two frames taken off (226 to 225, 901 to 900, 451 to 450): with a single check in place of the loop, every test passed (`renders/mutations.out`, "frames: if, not while"), so the loop is checked only by reading it.
the allowance of a relative 1e-12 | the header: "within a relative 1e-12". 0.9 / sqrt(900) is 0.030000000000000002 in double, a hair above the target it equals on paper: without the allowance, 225 frames would not reach 0.03, the step back would stop at 226, and the boundary test failed (`renders/mutations.out`, "frames: no allowance"). No test tells a relative allowance from an absolute one: every test's target lies between 1/255 and 0.5, and an allowance of plus 1e-12 gives the same frames on every input the tests use (`renders/allowance.py`, its output `renders/allowance.out`), so that it is relative is checked only by reading it.
`MovingAverageNoiseFloor` is sigmaPerFrame × sqrt(alpha / (2 - alpha)) | the header's formula; Step 1, and Step 2: the [[moving]] half's floor, 0.149 × sqrt(0.2 / 1.8) = 0.0497, measured 0.0496. The test "A [[moving]] average stops getting better" expects 0.1 for 0.3 at a share of 0.2, 0.3 at a share of 1 (only the latest frame kept), and, at 0.05, a floor above what 1,000 frames of a true average reach; 1 - alpha in place of 2 - alpha, and the root left out, each failed it (`renders/mutations.out`).
both `noexcept`, as the header declares them | C++ refuses a definition whose exception specification differs from its declaration's: without it, the code does not build (`renders/mutations.out`, "frames: noexcept left out", measured on `FramesToReach`; the rule is the same for `MovingAverageNoiseFloor`). Arithmetic cannot fail.

@checks

@hint
`std::ceil` rounds up; make the result a `uint64_t` after it. Use Step 9's `ExpectedNoise` for the check, so the answer
is judged by the same arithmetic the test judges it by. The step back is a `while`, not an `if`: after each frame taken
off, it asks again. No test needs two frames taken off (226 to 225, 901 to 900, 451 to 450), so an `if` passes them
too: the `while` is checked only by reading it.

@pseudo
FramesToReach(sigmaPerSample, samplesPerFrame, targetNoise):
    ratio = sigmaPerSample / targetNoise
    frames = ratio * ratio / double(samplesPerFrame)
    n = 1 if frames <= 1, else the ceiling of frames, as uint64
    while n > 1 and ExpectedNoise(sigmaPerSample, samplesPerFrame,
                                  n - 1) <= targetNoise * (1 + 1e-12):
        n = n - 1
    return n

MovingAverageNoiseFloor(sigmaPerFrame, alpha):
    return sigmaPerFrame * sqrt(alpha / (2 - alpha))

@mine

@seen

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 138)
TestEngine.bat 138
REM this lesson and every one before it
TestEngine.bat 138 upto
```

@tests
An unchanged frame keeps the average | unchanged
Anything that changes the picture throws the average away | any change
The first frame replaces whatever the buffer held | the first frame
Equal frames get 1, 1/2, 1/3: the running mean | 1, 1/2, 1/3
A frame with more samples counts for more | by samples
A changed picture starts the count again | the count again
The noise after N frames is Lesson 136's law | the noise
The frames a target noise costs | the cost
On an exact boundary, not one frame too many | the boundary
A [[moving]] average stops getting better | the floor
On the GPU, NextAccumulationFrame's weights make the running average the mean of every frame since the reset | on the GPU

**Done when** all 11 pass, and `TestEngine.bat 138 upto` passes too. The last test runs a compute shader on the GPU.

Of 31 small changes to the reference code for this lesson (`renders/mutations.py`, its output `renders/mutations.out`),
25 were caught by these tests. Three do not compile, as the rules say: `noexcept` left out of `NextAccumulationFrame`,
`ExpectedNoise` and `FramesToReach`. Three pass, each said on the page to be checked only by reading it: only one number of
the camera's matrix compared, the weight divided in float, and the step back as a single check, not a loop.

@box At work
Offline and interactive path tracers keep exactly this running average while the [[view]] is still, and reset it the moment
anything changes; real-time renderers, whose [[views]] never stay still, use a [[moving]] average with reprojection instead and
accept its floor, then hand what is left to a denoiser. Lesson 147 reprojects; Lesson 151 denoises.
@end

# Where this shows up next

- [Lesson 139](lesson:139) is random numbers per pixel.
