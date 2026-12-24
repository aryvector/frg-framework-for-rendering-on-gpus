lesson: 138
title: Accumulation buffers
emoji: 🧺
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.
shape: 4

# Warm-up

One fixit from Lesson 137, about ten minutes. A colleague's glossy floor comes out 1.6% too bright at exponent 64 and
twice the answer at exponent 1. Before you open a hint, say what 65 / 64 and 2 / 1 have in common.

@fixit 137a

# Before you start

@outcome
A path tracer that keeps going. Each frame is folded into a **running average** that every later frame improves. The
**reset** throws the average away when the picture changes. The **cost** is how many frames a target noise takes.
Measured first on the course's GPU (lavapipe, a software GPU that runs on the CPU): Lesson 136's scene for 64 frames,
the sky doubled halfway, a true running average beside a [[moving]] one. Then 1,024 frames, the average kept in 8
bits. Then `Accumulation.cpp`, in three steps.

**Time:** about two hours. Ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A running average {background}

**What it is for.** A path tracer that draws each frame from scratch is stuck at one frame's noise. Lesson 136's App A
([Step 13](lesson:136#step-13)) did better. It kept each pixel's **running mean**, the mean of its estimates so far, in a
float image. It [[moved]] that mean towards each new frame's estimate by a share of the gap:

```
float mean = 0.75f;                      // frame 0: the mean is its estimate
mean = mean + (0.5f - mean) / 2.f;       // frame 1 estimates 0.5: 0.625, the mean of the two
mean = mean + (1.f - mean) / 3.f;        // frame 2 estimates 1: 0.75, the mean of the three
```

This lesson puts that into the framework. The image that keeps the average from frame to frame is the **history**.
Where it sits: the framework, on the CPU, counts the frames (`Accumulation.cpp`, Steps 8 to 10); a compute shader
folds each frame into the history, every pixel at once (Step 2's `accumulate.comp`).
The share a frame [[moves]] it by is the frame's **weight**: 1, 1/2 and 1/3 above. Weight 1 replaces the average; 1/2
makes it the mean of two.

**Samples, not frames.** A frame's weight is its share of all the samples so far, its own included. Three frames of 4
samples get 4/4, 4/8 and 4/12: 1, 1/2, 1/3, as above. A frame of 12 samples after one of 4 gets 12 / 16 = 3/4, since it
holds three quarters of the samples. With these weights the history is the mean of every sample so far. After N frames
of s samples its noise is Lesson 136's law ([Step 2](lesson:136#step-2)): one sample's **spread** (its standard
deviation, sigma) over the square root of all the samples, `sigma / sqrt(N × s)`, still falling.

**A [[moving]] average.** Give every frame the same weight instead, alpha, say 0.2. Old frames then fade on their own,
so a change in the picture leaves no trail for long (Step 3 measures it). The price is a **noise floor**, a noise it
never goes below: one frame's spread times `sqrt(alpha / (2 - alpha))`, a third at alpha 0.2. In Lesson 136's scene
one sample spreads by 0.298, so a frame of 4 samples spreads by 0.298 / sqrt(4) = 0.149, and the noise floor is
0.0497.

@details Deeper: where sqrt(alpha / (2 - alpha)) comes from
Unrolled, a [[moving]] average is alpha times the newest frame, plus alpha (1 - alpha) times the one before, plus
alpha (1 - alpha)^2 times the one before that, and so on. The frames are independent, so their spreads add as squares:
one frame's spread squared times alpha^2 (1 + (1 - alpha)^2 + (1 - alpha)^4 + ...). That sum is 1 / (1 - (1 - alpha)^2),
which is 1 / (alpha (2 - alpha)). The square root of alpha^2 / (alpha (2 - alpha)) is `sqrt(alpha / (2 - alpha))`.
@end

## Step 2 · Measured: 64 frames {background}

`renders/shaders/accumulate.comp` draws Lesson 136's scene into a 256 by 128 image, for 64 frames: its floor of albedo
0.5, 4 uniform samples a pixel each frame. The frame's index goes in the seed, so every frame draws new numbers. The
left half folds each frame in with the weight the framework's `NextAccumulationFrame` gives; the right half is a
[[moving]] average, every weight at least 0.2. From frame 32 the sky is twice as bright, and the scene's version
changes with it. The history is a 32-bit float image, read back after chosen frames (`renders/measure138.cpp`;
everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-14

Lines 3 to 6 are what Step 1's formulas expect, worked out before the run: the exact mean, 1/3 and then 2/3 under the
doubled sky, one frame's spread, and each half's spread. Frames count from 0, so frame 7 is the 8th since the reset.
Each frame line gives a half's mean and its spread over its 16,384 pixels. The shader also writes each frame's
average to an 8-bit image, the picture to show; "the 8-bit frame image" reads it after the last frame. "layer:
nothing": the validation layer 1.4.357 reported no error in that case, nor in any other.

- **The running half kept falling.** 0.0525 after 8 frames, 0.0263 after 32: 0.149 over the square roots of 8 and 32
  gives 0.0527 and 0.0263.
- **The [[moving]] half was already at its noise floor**, 0.0496 against 0.0497.
- **After the reset at frame 32** both started again from one frame, 0.2966 and 0.2989, under the doubled sky. At frame
  63, 32 frames later, the running half was at 0.0530, the [[moving]] one at 0.0988, near its new noise floor, 0.0993.

## Step 3 · When to throw the average away {background}

The history is the average of one picture. Move the camera, and it is the average of another: kept, the old picture
smears into the new (Lesson 147 shows the smear). So each frame comes with a **key**, everything that decides the
picture, and the framework compares it with the key the average was made under. The framework's key, `AccumulationKey`:

| Field | Changes when |
|---|---|
| `viewProjection`, 16 floats | the camera [[moves]] or turns |
| `sceneVersion` | anything in the scene [[moves]], appears or changes: the app adds 1 |
| `extent`, the width and the height | the window is resized |
| `maxBounces` | the bounce count changes: fewer bounces is a darker picture |

Any one field changed, and the average starts again: a **reset**. Case 2 is case 1 with the scene's version left
unchanged at frame 32:

@terminal renders/make.out 15-22

Nothing reset at frame 32, so the running half went on averaging: after 64 frames it was the mean of both skies,
0.5003. The [[moving]] half came out right, 0.6671, since it forgets on its own: it hides the missing reset.

The first frame is a reset too, whatever its key. Nothing has been accumulated, and the history holds whatever the image
held before: garbage, or the last scene's average.

## Step 4 · Measured: three more mistakes {background}

@terminal renders/make.out 23-38

@terminal renders/make.out 61-68

- **The frame's index left out of the seed** (case 3): every frame drew the same numbers, so the average of 32 frames is
  one frame. The spread stayed at 0.1484. Its 8-bit frame image reads 0.6458 where the history has 0.6699: under
  the doubled sky one frame's estimates go above 1, and 8 bits clamp them to 1 (Step 5 measures the same).
- **The [[moving]] share in both halves** (case 4): the left half stalled at the noise floor too, 0.0999.
- **A reset blended, not assigned** (case 8). The history started as a **NaN**, "not a number", the float that 0 / 0
  gives, as an image's memory may hold. Weight 1 gives `old + (frame - old) × 1`, and any sum with a NaN in it is a NaN:
  the history stayed NaN. The 8-bit frame image after frame 63 averaged 1.0000: lavapipe wrote the NaN as 1, white.
  The shader in `accumulate.comp` assigns the frame when the weight is 1, so it never reads the old value.

@details Deeper: other old values, and what the specifications say
Blending with weight 1 is the frame only while the old value is an ordinary number. An infinity becomes a NaN (infinity
minus infinity), and a huge old value swallows the frame: in float, `1e30 + (0.5 - 1e30)` is 0. A Vulkan shader need
not even keep a NaN or an infinity. Unless it declares the SPIR-V execution mode `SignedZeroInfNanPreserve`, the GPU may
assume none ever appears, and what it makes of one is undefined (Vulkan-Docs 1.4.357, the SPIR-V environment appendix).
`accumulate.comp` declares no such mode. No specification says what a NaN written to 8 bits becomes. Vulkan's
"Conversion From Floating-Point to Normalized Fixed-Point" clamps to 0 to 1 and does not mention a NaN. The Khronos
Data Format Specification 1.4.0 leaves special values to the API. Another GPU may show it otherwise. The quotes are in
`renders/spec.txt`.
@end

## Step 5 · Measured: why 32 bits {background}

An 8-bit UNORM channel ([Lesson 49](lesson:49#step-3)) holds 256 values from 0 to 1, each 1/255 apart. Cases
5 and 7 keep the history in 8 bits; case 6 is case 7 in 32 bits:

@terminal renders/make.out 39-60

In 8 bits the history failed twice.

- **At frame 32** its mean was 0.6469 where 32 bits had 0.6704: under the doubled sky some estimates are above 1, and
  8 bits clamp them to 1.
- **Over 1,024 frames it stopped improving**: 0.0195 at 64 frames, 0.0137 at 256 and still 0.0137 at 1,024, where 32
  bits reached 0.0047. Its mean drifted up to 0.3407.

Frame N [[moves]] the average by `(estimate - average) / N`. The write to 8 bits rounds to the nearest step, so a
move smaller than half a step, 1/510 = 0.00196, comes to nothing. An estimate lies between 0 and 1, so for a pixel
whose average is near 1/3, as most are, it can stray up to 2/3 above the average but only 1/3 below:

| Frame N | Largest move up, (2/3) / N | Largest move down, (1/3) / N | Kept, against 0.00196 |
|---|---|---|---|
| 64 | 0.0104 | 0.0052 | both |
| 256 | 0.0026 | 0.0013 | only up: the mean drifts up |
| 1,024 | 0.00065 | 0.00033 | neither: the average is frozen |

A 32-bit float history keeps every move.

@figure noise

@details Deeper: the same frames modelled on the CPU, and rounding down
`renders/eightbit.py` repeats case 7's left half on the CPU, with the shader's random numbers and the same weights (its
output `renders/eightbit.out`). Rounding to nearest, it gives the GPU's 0.0195, 0.0137 and 0.3407; pixels stepped up
153,564 times and down 126,085 times between frames 64 and 255, then up 144 times and never down. Rounding to nearest
is not required: Vulkan's conversion to 8 bits says implementations *should* round to nearest, and the Data Format
Specification leaves rounding to the API (`renders/spec.txt`). A GPU that rounds down loses every upward move below
a whole step and turns every downward move, however small, into a whole step down, so its average falls. In the same
model, from frame 256 on, pixels stepped down 390,052 times and never up, and the average was 0.0445 after 1,024
frames.
@end

## Step 6 · What the framework decides {background}

Steps 1 to 5 come down to six questions, each answered by one function of the framework:

- is the average still valid;
- the next frame's reset and weight;
- the update;
- the noise;
- the cost;
- the [[moving]] average's noise floor.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/PathTracing/Accumulation.cpp` (new) | the reset; the update and the noise; the cost and the floor | 8 to 10 |

The file starts with the module's `Pch.hpp`, then `PathTracing/Accumulation.hpp`, and its functions go in the namespace
`FRG::PathTracing`. `Accumulation.hpp` is given: the key, `AccumulationState`, `AccumulationStep` and the six
functions. It uses `Vec3`, the `std::array<float, 3>` of `FRG::RayTracing` ([Lesson 129](lesson:129#step-7)). Run
`TestEngine.bat 138` before writing anything. All 11 tests wait, for six functions:

@terminal sim/step-0.txt 29-40

# Part 3 · Build it

## Step 8 · The reset {think sim=8} `bool AccumulationStillValid(const AccumulationKey& before, const AccumulationKey& now) noexcept;   AccumulationStep NextAccumulationFrame(AccumulationState& state, const AccumulationKey& now, uint32_t samplesPerFrame) noexcept;`

`AccumulationStillValid` says whether an average made under the key `before` still describes the picture `now` asks
for. `NextAccumulationFrame` is called once a frame, before the frame is folded in, and returns the frame's
instructions.

Two structs carry the state, both in the header. An `AccumulationState` is what has been accumulated so far: `key`, the
key the average was made under, `frames` and `samples`, all 0 to start with. An `AccumulationStep` is one frame's
instructions: `reset`, whether to start over; `frame`, the frame's index in the average; and `weight`.

```
AccumulationKey key;                                         // key: every field 0
AccumulationState state;                                     // state: 0 frames, 0 samples
AccumulationStep a = NextAccumulationFrame(state, key, 4);   // a: reset, frame 0, weight 1     state: 1 frame, 4 samples
AccumulationStep b = NextAccumulationFrame(state, key, 4);   // b: frame 1, weight 0.5         state: 2 frames, 8 samples
AccumulationStep c = NextAccumulationFrame(state, key, 8);   // c: frame 2, weight 0.5         state: 3 frames, 16 samples
key.sceneVersion = 2;                                        // the scene changed
bool same = AccumulationStillValid(state.key, key);          // same: false
AccumulationStep d = NextAccumulationFrame(state, key, 4);   // d: reset, frame 0, weight 1     state: 1 frame, 4 samples
```

`a` is a reset although the state's own key equals `key`: nothing has been accumulated. `c`'s 8 samples are half of 16.

**The contract.** `AccumulationStillValid` is true when every field of the two keys is equal. `NextAccumulationFrame`
starts over under `now` when nothing is accumulated or the key changed, and returns the frame's index and its share
of the samples so far, its own included; the state counts the frame.

More cases:

| The call | The result | Why |
|---|---|---|
| keys that differ only in `viewProjection[12]`, by 0.001 | not valid | any field, any one of the 16 numbers |
| keys that differ only in the height, 1080 and 720 | not valid | the width and the height are both compared |
| a frame of 12 samples after one of 4 | weight 0.75 | 12 / (4 + 12) |
| four frames of 4 | weights 1, 1/2, 1/3, 1/4; state 4 frames, 16 samples | the running mean |

@byhand
Q: A version works the weight out after counting the frame in. What is `a.weight`?
A: 0.5: 4 / (4 + 4), where the first frame must replace the history with weight 1. Five tests fail (`renders/mutations.out`, "next: weight after counting").
Q: A version weights by frames, 1 / (frames so far + 1). What is `c.weight`?
A: 1/3, where `c` holds half the samples. The test "A frame with more samples counts for more" fails, and so does the GPU test ("next: weighted by frames").
Q: A version does not keep the new key on a reset. What does one more `NextAccumulationFrame(state, key, 4)` after `d` return?
A: Another reset, frame 0, weight 1: the state's key still has version 0, so every frame of the new scene starts over. Four tests fail ("next: the key not kept").

**Also required.** The weight is divided in `double`: `samples` is a 64-bit count, and a float holds whole numbers
exactly only up to 2^24. No test counts more than 40 samples, and with the division in float every test passed
(`renders/mutations.out`, "next: the weight in float"), so this is checked only by reading your code. So is the
comparison of all 16 numbers of the matrix: the tests change only element 12, and comparing only that one passed them
all ("valid: one number of the camera"). Every function of the header is declared `noexcept`, and a definition must
say so too. Without it cl (MSVC 19.51) refuses it, "error C2382: 'FRG::PathTracing::NextAccumulationFrame':
redefinition; different exception specifications" (`renders/mutations.out` tried three of the six functions: {os|each
failed so|GCC built
each with a warning, and clang refuses it}).

**Write** `AccumulationStillValid` and `NextAccumulationFrame`, the first functions of the new `Accumulation.cpp`.

@details Need a reminder? A reference parameter
`AccumulationState& state` is the caller's own object under another name, not a copy. A change the function makes to
`state.frames` is a change to the caller's `state`, still there for the next call.
@end

@nudge
After a reset, what must the state's samples be for the weight to come out exactly 1?

@nudge
Does the weight need the state as it was before this frame, or after it is counted?

@mine

@seen Four of 11: the keys, a changed picture, and the GPU test, whose running averages need only this step's weights.

## Step 9 · The update and the noise {quick sim=9} `RayTracing::Vec3 Accumulate(RayTracing::Vec3 average, RayTracing::Vec3 sample, float weight) noexcept;   double ExpectedNoise(double sigmaPerSample, uint32_t samplesPerFrame, uint64_t frames) noexcept;`

`Accumulate` is the running average's update, the one the shader makes for every pixel. `ExpectedNoise` says how much
the average still spreads after some frames.

```
Vec3 avg = Accumulate({123.0f, -4.0f, 9.0f}, {0.5f, 0.25f, 1.0f}, 1.0f);   // avg: (0.5, 0.25, 1): weight 1 lands on it
avg = Accumulate(avg, {1.5f, 0.25f, 0.0f}, 0.5f);                          // avg: (1, 0.25, 0.5): halfway
double n1 = ExpectedNoise(0.298, 4, 64);                                    // n1: 0.018625, 0.298 / sqrt(256)
double n2 = ExpectedNoise(0.298, 256, 1);                                   // n2: 0.018625 too
double n3 = ExpectedNoise(0.0, 4, 0);                                       // n3: infinity: no frames
double n4 = ExpectedNoise(0.0, 0, 5);                                       // n4: infinity: no samples
```

**The contract.** `Accumulate` returns `average + (sample - average) × weight`, a channel at a time. `ExpectedNoise`
returns `sigmaPerSample / sqrt(frames × samplesPerFrame)`, worked in `double`, and infinity when there are no frames or
no samples: infinity means no estimate yet.

`Accumulate` treats weight 1 like any other: assigning the frame on a reset (Step 4) is the shader's choice.

**Write** `Accumulate` and `ExpectedNoise`.

@details Need a reminder? std::numeric_limits
`std::numeric_limits<T>`, from `<limits>`, gathers the limits of the type `T`: its largest value, its smallest, and
for a floating-point type its infinity. `std::numeric_limits<double>::infinity()` is a `double` holding infinity.
@end

@nudge
For a sigma of 0 and no frames, what does the formula give, and what must `ExpectedNoise` return?

@mine

@seen Eight of 11: the update and the noise, which the first frame, equal frames and more samples also needed.

## Step 10 · The cost and the floor {think sim=10} `uint64_t FramesToReach(double sigmaPerSample, uint32_t samplesPerFrame, double targetNoise) noexcept;   double MovingAverageNoiseFloor(double sigmaPerFrame, double alpha) noexcept;`

`FramesToReach` says what a target noise costs: the fewest frames after which Step 9's `ExpectedNoise` is at most the
target. `MovingAverageNoiseFloor` says where a [[moving]] average stops getting better (Step 1).

```
uint64_t a = FramesToReach(0.298, 4, 1.0 / 255.0);   // a: 1444: (0.298 / (1/255))^2 / 4 is 1443.6, rounded up
uint64_t b = FramesToReach(0.298, 4, 0.5);           // b: 1: one frame is already below 0.5
uint64_t c = FramesToReach(0.0, 4, 0.01);            // c: 1: no noise, but the picture still takes a frame
uint64_t d = FramesToReach(0.9, 4, 0.03);            // d: 225: (0.9 / 0.03)^2 / 4, exactly
double f = MovingAverageNoiseFloor(0.3, 0.2);        // f: 0.1, a third of 0.3
double g = MovingAverageNoiseFloor(0.3, 1.0);        // g: 0.3: weight 1 keeps only the latest frame
```

`a` turns Step 1's law round: `sigma / sqrt(N × s)` is at most the target when N is at least
`(sigma / target)^2 / s`. A whole number of frames is the **ceiling** of that, the next whole number up.

`d` sits on a boundary. In `double`, two of its numbers land a hair away from where they are on paper:

| Worked in `double` | On paper | In `double` |
|---|---|---|
| `(0.9 / 0.03)^2 / 4` | 225 | 225.00000000000006, whose ceiling is 226 |
| `ExpectedNoise(0.9, 4, 225)` | 0.03 | 0.030000000000000002, above 0.03 |

**The contract.** `FramesToReach` returns the fewest frames, at least 1, after which `ExpectedNoise` is at most
`target × (1 + 1e-12)`. `MovingAverageNoiseFloor` returns `sigmaPerFrame × sqrt(alpha / (2 - alpha))`.

More cases:

| The call | The result | Why |
|---|---|---|
| `FramesToReach(0.9, 1, 0.03)` | 900 | on paper 900, in `double` a hair above |
| `FramesToReach(1.8, 8, 0.03)` | 450 | the same |
| `FramesToReach(0.298, 4, 0.01)` | 223 | 222.01 rounded up; the noise at 223 frames is at most 0.01 |
| `MovingAverageNoiseFloor(0.3, 0.05)` | 0.0480 | above 1,000 frames of a true average, 0.3 / sqrt(1000) = 0.0095 |

@byhand
Q: A version returns the ceiling as it is. What is `d`?
A: 226, one frame too many. The test "On an exact boundary, not one frame too many" fails (`renders/mutations.out`, "frames: no step back").
Q: A version takes a frame off the ceiling while the noise at one frame fewer is at most the target exactly. What is `d`?
A: 226 too: at 225 frames the noise is 0.030000000000000002, above 0.03, so no frame comes off ("frames: no allowance").
Q: A version leaves out "at least 1". What is `c`?
A: 0: (0 / 0.01)^2 / 4 is 0, and so is its ceiling. The test "The frames a target noise costs" expects 1 ("frames: no at-least-1").
Q: A version writes 1 - alpha for 2 - alpha. What is `f`?
A: 0.15: 0.3 × sqrt(0.2 / 0.8). The test "A [[moving]] average stops getting better" fails ("[[moving]]: 1 - alpha").

**Also required.** The fewest frames, even when that is two or more below the ceiling. No test needs two frames taken
off, and a single check passed them all ("frames: if, not while"), so this is checked only by reading your code.
So is that the allowance is relative: an absolute 1e-12 gives the same frames on every input the tests use
(`renders/allowance.out`). The caller keeps the target above 0 and the samples at least 1 (the header's preconditions);
nothing here checks them.

**Write** `FramesToReach` and `MovingAverageNoiseFloor`.

@details Need a reminder? std::ceil
`std::ceil(x)`, from `<cmath>`, is the smallest whole number not below `x`, still a `double`: `std::ceil(1443.6)` is
1444.0. `uint64_t(y)` turns a whole `double` into an integer.
@end

@nudge
Your first answer can be one frame too many. Which of Step 9's functions tells you whether one frame fewer is enough?

@nudge
What do the frames on paper come to for a sigma of 0, and what must the answer be then?

@nudge
After one frame is taken off, could one fewer still be enough?

@mine

@seen All 11: the cost, the boundary and the floor.

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
TestEngine.bat 138
TestEngine.bat 138 upto
```

The first runs this lesson's tests; the second, this lesson's and every one before it.

@tests
An unchanged frame keeps the average | unchanged
Anything that changes the picture throws the average away | any change
The first frame replaces whatever the [[buffer]] held | the first frame
Equal frames get 1, 1/2, 1/3: the running mean | 1, 1/2, 1/3
A frame with more samples counts for more | by samples
A changed picture starts the count again | the count again
The noise after N frames is Lesson 136's law | the noise
The frames a target noise costs | the cost
On an exact boundary, not one frame too many | the boundary
A [[moving]] average stops getting better | the floor
On the GPU, NextAccumulationFrame's weights make the running average the mean of every frame since the reset | on the GPU

**Done when** all 11 pass, and `TestEngine.bat 138 upto` passes too. On the course's GPU it ends with
`1258 of 1258 passing.` and says that 7 GPU tests were skipped, each with its reason: earlier lessons' tests that
lavapipe cannot run. The last test of this lesson folds 4,096 numbers drawn in a compute shader into running averages
with your weights.

@details Deeper: what the tests catch
Of 31 small changes to the [[reference]] code for this lesson (`renders/mutations.py`, its output `renders/mutations.out`),
25 were caught by these tests (its counts of 15 tests are these 11 and 4 from `TestMain.cpp` and `TestCraft.cpp`).
Three {os|do not compile|pass, since GCC builds them with a warning}: `noexcept` left out of `NextAccumulationFrame`, `ExpectedNoise` and `FramesToReach` ({os|error
C2382, Step 8|Step 8}). Three {os||more }pass, each said above to be checked only by reading:

- only one number of the camera's matrix compared;
- the weight divided in float;
- at most one frame taken off the ceiling, not as many as it takes.
@end

@box At work
Offline and interactive path tracers keep exactly this running average while the [[view]] is still, and reset it the
moment anything changes. Real-time renderers, whose [[views]] never stay still, use a [[moving]] average with
reprojection instead and accept its noise floor, then hand what is left to a denoiser. Lesson 147 reprojects; Lesson 151
denoises.
@end

# Where this shows up next

- [Lesson 139](lesson:139) is random numbers per pixel.
