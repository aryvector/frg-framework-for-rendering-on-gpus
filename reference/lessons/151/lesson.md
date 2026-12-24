lesson: 151
title: The denoiser pass
emoji: 🧽
kind: Engine
shape: 4
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each tested.

# Warm-up

One fixit from Lesson 150, about ten minutes. A colleague's Jacobian makes a nearer point count for less. Before you
open a hint, say whether a small patch looks larger or smaller from twice as far away, seen at the same angle, and by
how much.

@fixit 150a

# Before you start

@outcome
A **denoiser**: each pixel averaged with its neighbours, so that the noise goes and the picture stays, in a few cheap
passes that stop at the edge of a [[surface]]. Measured first: Lesson 146's scene, filtered on the GPU four ways, then
five mistakes. Then `Denoiser.cpp`, in four steps.

**Time:** about two hours. Ten minutes of warm-up, forty of reading with measurements, then four steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Averaging neighbours {background}

**What it is for.** A path traced pixel stays noisy. One estimate a pixel of Lesson 146's scene, 32 candidate lights
and one shadow ray with no reuse, is 0.119 off the exact value, as Step 4 measures. A
**denoiser** takes the noisy picture and gives back a cleaner one.

**Where it sits.** After the path tracer has written its noisy image and before the picture is shown. It reads one
image and writes another, the same size.

**One pixel, by numbers.** Neighbouring pixels see nearly the same light, so averaging them cancels much of the noise.
Five pixels of one row, whose exact value is 0.5 each, came out noisy. Each is multiplied by a weight, and the five
products are added: that sum is the middle pixel's new value.

| Pixel, from the middle | -2 | -1 | 0 | 1 | 2 |
|---|---|---|---|---|---|
| its noisy value | 0.2 | 0.7 | 0.5 | 0.4 | 0.4 |
| its weight | 1/16 | 1/4 | 3/8 | 1/4 | 1/16 |
| value times weight | 0.0125 | 0.175 | 0.1875 | 0.1 | 0.025 |

The five products add up to 0.5. A plain mean of the five would give 2.2 / 5 = 0.44: the weights let the near pixels
count for more. They sum to 1, so a row whose pixels are all equal keeps its value.

The weights are a **kernel**. Each of its entries is a **tap**. These five are called the B3-spline taps; the name is
all this lesson needs of them. A picture is two dimensional, so the kernel is 5 by 5: each tap's weight is its
column's 1D weight times its row's.

@figure kernel

Why averaging helps, in Lesson 136's words ([Lesson 136](lesson:136#step-1), Steps 1 and 2): a pixel's noise has a
**spread**, how far one estimate strays from the exact value, and its square is the **variance**. When the pixels'
errors are independent, the variance of a weighted sum is the sum of the squared weights times one pixel's variance.
The five 1D weights' squares sum to (1 + 16 + 36 + 16 + 1) / 256 = 70/256 = 0.2734. Each 2D weight is a product of
two, so the 25 squares sum to 0.2734 squared, 0.0748, and one pass keeps its square root, 0.273, of the spread.

But the kernel cannot tell noise from the picture. It averages the box's bright top with the dimmer floor beside it
just as willingly.

## Step 2 · Reaching far in few reads {background}

To average over many pixels without reading them all, the **a-trous** ("with holes") [[filter]] applies the same 5 x 5
kernel several times, leaving holes between its taps.

The distance between two neighbouring taps is the **gap**, and it doubles each pass:

@figure gaps

Each pass averages pixels the passes before have already averaged, so five passes of 25 taps act like one wide,
smooth kernel.

## Step 3 · Guides: where the blur must stop {background}

The renderer knows two more things about each pixel, both exact, with no noise. Its **depth** is how far away the
[[surface]] it sees is. In Step 4's scene each pixel looks straight down from 2 above the floor, so the floor is at
depth 2.0 and the box's top, 0.55 high, at 1.45.

Its **normal** is the direction that [[surface]] faces, a unit vector. A tap whose depth or normal differs from the
pixel's is on another [[surface]], and its weight is multiplied down.

Depth and normal used so are **guides**:

@figure guides

On a [[surface]] that recedes, depth changes steadily from pixel to pixel. That change per pixel is the **depth
gradient**. The depth test expects the gradient times the tap's distance; only a jump much larger than that is an edge.
On a flat [[surface]] seen straight on, the gradient is 0, and a floor of 1e-4 makes any real jump an edge.

## Step 4 · Measured: four bands {background}

A program in plain Vulkan, `renders/measure151.cpp`, built with the course's compiler, MSVC 19.51, and linked with this
lesson's answer, so its build script is not in your copy. Everything it printed is in `renders/make.out`.

- **On the GPU**: `renders/shaders/denoise.comp` renders Lesson 146's scene once, one RIS estimate of 32 candidates
  ([Lesson 145](lesson:145#step-2), Step 2) and one shadow ray a pixel, with the depth of what each pixel sees. Then it
  [[filters]] the image, each band of 64 columns on its own: A not filtered, B 5 passes unguided, C 5 passes guided by
  depth, D 2 passes guided. Every pixel sees a flat surface facing up, so the normal weight is 1, the gradient 0, and
  depth does the work.
- **Printed for each band**: its mean and spread, its **error** and two strips beside the box's left edge. The error
  is the square root of the mean squared difference from Lesson 146's exact values, over the band and within 3 pixels
  of the box's edge.
- **On the CPU**: this lesson's `ATrousIteration` over the same noisy image and depths, compared with the GPU's result.

@terminal renders/make.out 1-17

@image 151-given.png,151-unguided.png Left: as given. Right: the guides ignored. Bands A to D, left to right.

- **The blur**, band B, cut the error from 0.119 to 0.069, but its spread is 0.021, where the exact picture's own is
  0.077. Just inside the box's edge it gave 0.291 where the exact value is 0.416, and outside 0.297 where it is 0.207:
  the box bled onto the floor.
- **Guided**, band C, kept the edge: 0.414 inside, 0.224 outside; error 0.026, and 0.039 by the edge.
- **Two guided passes**, band D, did better: 0.017, and 0.024 by the edge. Depth stops the blur at the box. But
  the box's shadow on the floor has the floor's depth on both sides, and five wide passes blur it away. In the left
  picture, band C has lost the shadow that band D keeps.
- {os|**The CPU and the GPU agree to the last bit** on the course's GPU, lavapipe (`llvmpipe (LLVM 21.1.7, 256 bits)`, a GPU
  in software on the CPU). Every float of the GPU's result matches, and every pixel of the 8-bit frame.|**The CPU and the
  GPU agree to within 0.000000089** on the course's GPU, lavapipe (a GPU in software on the CPU). Not every float
  matches to the last bit, but every pixel of the 8-bit frame does.}

The line `layer: nothing` says the validation layer, 1.4.357, reported no error while that case ran. The program's
own messenger, the object the layer reports each message to ([Lesson 10](lesson:10#step-9), Step 9), hears errors
only and lets every call go on. Synchronization validation, the layer's check for reads and writes that nothing
orders ([Lesson 26](lesson:26#step-2), Step 2), is off by default and was not turned on.

@details Deeper: another GPU may differ in the last bits
Another GPU's `exp` and `pow` need not be correctly rounded. The precision table of the Vulkan specification, 1.4.357
(appendix "SPIR-V Environment", section "Precision and Operation of SPIR-V Instructions"), holds `pow` only to the
precision of `exp2(y times log2(x))`, and `log2` near 1 only to within 2^-21. So at sigma 128 a normal weight may be
off by 128 x 2^-21 x 0.69 (0.69 is ln 2), 0.000042 of itself. What `exp2` itself may add is 3 + 2|x| units in the
last place, with x = 128 x log2(cos 8 degrees) = -1.81: 6.6 units, under a millionth of the weight (arithmetic). The
lesson's GPU test allows each pixel 0.0001 of its value plus 0.000001. That bound comes from the table and has not
been tried on another GPU.
@end

## Step 5 · Measured: five mistakes {background}

The same program, the shader changed one way at a time:

@terminal renders/make.out 18-67

| The change | What it shows |
|---|---|
| the guides ignored | band C blurs as band B does: 0.294 inside the edge, 0.300 outside; band D 0.389 inside |
| the gaps 1, 2, 3, 4, 5, not doubling | band B's spread 0.045, not 0.021; band C's error 0.014 |
| the sum not divided by the weights | band C's mean 0.094, far too dark (the exact mean is 0.259); band B's 0.163 |
| the depth weight comparing a pixel with itself | exactly the guides ignored |
| the output reading the other image | four passes' result: band B's spread 0.039 |

@details Deeper: why each mistake shows as it does
- **Not doubling**: five passes reach 4 x (1 + 2 + 3 + 4 + 5) + 1 = 61 pixels, not 125, so band B blurs less. Band
  C's error went down, 0.014 against 0.026: with less reach, less of the floor's shadow is blurred, as band D showed.
  Whether so much reach is wanted is the question Lesson 152 answers.
- **Not divided**: the 25 weights sum to 1 only when every tap is inside. At gap 16, every pixel of a 64-column band has
  at least one of its five tap columns outside it, and a corner pixel has 16 of its 25 taps outside. Guided, the depth
  weights shrink the sum further.
- **A pixel compared with itself**: `depth_p - depth_p` is 0, so every depth weight is 1: no guide at all.
- **The other image**: the passes alternate between two images, so after 5 passes the result is in the second, and the
  first holds the result of 4. Band D, whose two passes are copied on through the other three, is the same in both.
@end

## Step 6 · What the framework decides {background}

Given in the header: the B3-spline taps, `kB3Spline`. Written in Steps 8 to 11:

- a tap outside the image skipped, not [[moved]] to the edge;
- the depth floor, with the centre pixel's gradient;
- at most 8 passes;
- the images' sizes, counted in 64 bits.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/PathTracing/Denoiser.cpp` (new) | the kernel and its gaps; the two guide weights; one pass; the plan | 8 to 11 |

`PathTracing/Denoiser.hpp` is given, in `frg/include/`, with `kB3Spline`, `DenoiserGuides` and `DenoiserPlan`. The new
file starts with the module's `Pch.hpp`, then `PathTracing/Denoiser.hpp`. Its definitions go inside the namespace
`FRG::PathTracing`. Above that, a `using namespace FRG::RayTracing;` line names the module of Lesson 129's `Vec3`, the
type of the normals. Run `TestEngine.bat 151` before writing anything. All 9 tests wait, for six functions:

@terminal sim/step-0.txt 25-36

# Part 3 · Build it

## Step 8 · The kernel and its gaps {quick sim=8} `uint32_t ATrousStepWidth(uint32_t iteration) noexcept;   float ATrousWeight(int dx, int dy) noexcept;`

Two small functions that describe the [[filter]]'s taps. `ATrousStepWidth` gives the gap of pass `iteration`.
`ATrousWeight` gives the weight of the tap `dx` across and `dy` down from the centre, counted in taps.

```
uint32_t g0 = ATrousStepWidth(0u);   // g0: 1
uint32_t g4 = ATrousStepWidth(4u);   // g4: 16, the fifth pass's gap
float centre = ATrousWeight(0, 0);   // centre: 0.140625, 3/8 x 3/8
float corner = ATrousWeight(2, -2);  // corner: 0.00390625, 1/16 x 1/16
float past = ATrousWeight(3, 0);     // past: 0, outside the 5 x 5 footprint
```

**The contract.** `ATrousStepWidth` returns the gap of pass `iteration`: 1 for pass 0, twice the gap before for each
pass after. `ATrousWeight` returns the product of the column's and the row's 1D tap; outside the 5 x 5 it is 0.

`kB3Spline`, in the header, is a `std::array<float, 5>` holding the five 1D taps, the centre tap at index 2.

@byhand
Q: What is `ATrousWeight(1, 0)`?
A: 0.09375: 1/4 for the column, 3/8 for the row.
Q: A version returns `iteration + 1`. What is `g4`, and which tests fail?
A: 5. "The gaps double: five passes reach 125 pixels" and "What a denoiser's images cost" fail (`renders/mutations.out`, "gaps: one more each pass"). Step 5 measured the same gaps on the GPU.
Q: A version clamps `dx` and `dy` to -2 and 2 and reads the table, with no 0 outside. What is `past`?
A: 0.0234375, the edge's weight, 1/16 x 3/8. "The B3-spline kernel sums to one" fails ("kernel: outside the footprint, the edge's weight").

**Also required.** The range check comes before the table is read: `kB3Spline[5]` would read past its 5 entries,
undefined behaviour no test can be counted on to catch, so that order is checked only by reading. Both functions are
`noexcept`, as the header declares them. Without it cl (MSVC 19.51) refuses the definition: "error C2382:
'FRG::PathTracing::ATrousWeight': redefinition; different exception specifications".

**Write** `ATrousStepWidth` and `ATrousWeight`, the first functions of the new `Denoiser.cpp`.

@details Need a reminder? Shifting left
`v << n` [[moves]] the bits of an unsigned `v` n places toward the high end, and zeros come in at the bottom: `3u << 2`
is 12, binary 11 becoming 1100.
@end

@mine

@seen Two of 9: the gaps and the kernel.

## Step 9 · The guides {think sim=9} `float DepthWeight(float depthP, float depthQ, float depthGradient, float pixelDistance, float sigmaDepth) noexcept;   float NormalWeight(RayTracing::Vec3 nP, RayTracing::Vec3 nQ, float sigmaNormal) noexcept;`

How much a tap counts, judged by Step 3's guides. `DepthWeight` takes the pixel's depth and the tap's, the pixel's
depth gradient, the tap's distance in pixels and `sigmaDepth`. `NormalWeight` takes the two normals and `sigmaNormal`.
Each gives 1 for a tap like the pixel and less for one less like it.

```
float same = DepthWeight(2.0f, 2.0f, 0.0f, 3.0f, 1.0f);    // same: 1, no change at all
float slope = DepthWeight(1.0f, 1.3f, 0.1f, 3.0f, 1.0f);   // slope: 0.368, 1 / e: the change 0.3 is what the slope explains
float edge = DepthWeight(1.0f, 1.3f, 0.0f, 3.0f, 1.0f);    // edge: 0: on a flat surface 0.3 is 3,000 times the floor
Vec3 up{0.0f, 1.0f, 0.0f};                                  // up: a normal facing straight up
float alike = NormalWeight(up, up, 128.0f);                 // alike: 1
float back = NormalWeight(up, Vec3{0.0f, -1.0f, 0.0f}, 1.0f);   // back: 0: the dot product -1, clamped to 0
```

The change a slope explains is the gradient's size times the distance: 0.1 x 3 = 0.3 for `slope`. The **surprise** is
the depths' difference, as a size, over `sigmaDepth` times that change, and the weight is e to the minus the surprise.
For `edge` the gradient is 0, so the floor 1e-4 stands in for the change, and 0.3 / 1e-4 is a surprise of 3,000.

For two unit normals the **dot product**, the three products of matching components added, is the cosine of the angle
between them: 1 facing the same way, 0 at right angles, negative facing away.

**The contract.** `DepthWeight` returns `exp(-|depthP - depthQ| / (sigmaDepth x max(|depthGradient| x pixelDistance,
1e-4)))`. `NormalWeight` returns the larger of 0 and the dot product of `nP` and `nQ`, to the power `sigmaNormal`.

More cases:

| The call | The result | Why |
|---|---|---|
| `slope`'s, with a gradient of -0.1 | 0.368 | a slope going the other way is as much a slope: its size counts |
| `slope`'s, with `sigmaDepth` 2 | 0.607, 1 / sqrt(e) | a larger sigma forgives more |
| two normals 60 degrees apart, `sigmaNormal` 1 | 0.5 | cos 60 degrees |
| two normals at right angles, `sigmaNormal` 1 | 0 | the dot product is 0 |
| two normals 8 degrees apart, `sigmaNormal` 128 | 0.286 | cos 8 degrees is 0.99027, and that to the 128th is 0.286 |

@byhand
Q: A version takes the depths' difference signed, `-(depthP - depthQ)`. What is `slope`?
A: 2.718, e: the tap is farther away than the pixel, so it counts for more than 1. "Depth decides what is an edge", "Guides stop the blur at an edge" and the GPU test fail (`renders/mutations.out`, "depth: the difference signed").
Q: A version drops the floor. What is `same`?
A: NaN: the gradient is 0, so the expected change is 0, and 0 / 0 is NaN where the test expects 1. Three tests fail ("depth: no floor").
Q: A version uses the gradient signed, with no size taken. What does the first row of More cases give?
A: 0: the expected change is -0.3, the floor 1e-4 takes over, and 0.3 is a jump of 3,000. "Depth decides what is an edge" fails ("depth: the gradient signed").
Q: A version takes the dot product's absolute value in place of the larger of it and 0. What is `back`?
A: 1: a [[surface]] would borrow light from its back. "Normals decide which [[surfaces]] share light" fails ("normal: an absolute value").
Q: A version leaves the power out. What does the last row of More cases give?
A: 0.990. "Normals decide which [[surfaces]] share light" fails, and so does the GPU test, whose bottom rows are tilted 8 degrees ("normal: no power").

**Also required.** `sigmaDepth` divides: left out, only the sigma-2 row of More cases changes, and "Depth decides what
is an edge" fails ("depth: sigma left out"). Both functions are `noexcept`, as the header declares them. `std::max`
needs both arguments of one type: given a `float` and the `double` `1e-4`, cl stops with "error C2672: 'std::max': no
matching overloaded function found".

**Write** `DepthWeight` and `NormalWeight`.

@details Need a reminder? Lesson 129's Vec3
`Vec3` is `std::array<float, 3>`, three floats, declared in `RayTracing/ShadowRays.hpp` in `FRG::RayTracing`. Its
components are read by index: for `Vec3 v{0.5f, 0.25f, 2.0f};`, `v[1]` is 0.25.
@end

@nudge
For a tap some pixels away on a slope, how much change in depth is no surprise? And when there is no slope at all?

@nudge
The dot product of two normals facing away is negative. What must happen to it before the power?

@mine

@seen Four of 9: both guides.

## Step 10 · One pass {think sim=10} `void ATrousIteration(std::span<const float> in, std::span<float> out, uint32_t width, uint32_t height, uint32_t iteration, const DenoiserGuides* guides) noexcept;`

One a-trous pass over a `width` x `height` grey image, from `in` to `out`, at the gap of pass `iteration`. With
`guides` null it is a plain blur; otherwise each tap's weight is also multiplied by its two guide weights.

A ramp one row high, 0 to 7, through pass 0:

```
std::vector<float> ramp{0, 1, 2, 3, 4, 5, 6, 7};   // ramp: one row of 8 pixels, 0 to 7
std::vector<float> out(8);                         // out: 8 pixels, all 0
ATrousIteration(ramp, out, 8u, 1u, 0u, nullptr);   // out: 0.545 1.133 2 3 4 5 5.867 6.455
```

Pixel 0's taps at -2 and -1 lie outside the image, so they are skipped. The taps at 0, 1 and 2 give 0 x 3/8, 1 x 1/4
and 2 x 1/16, 0.375 in all. That is divided by the weights used, 3/8 + 1/4 + 1/16 = 11/16: 6/11, 0.545. In the
middle all five taps are inside, and a ramp averages to its own value.

`DenoiserGuides`, in the header, holds the guides: three spans of one entry per pixel, `depth`, `normal` and
`depthGradient`, then `sigmaDepth` and `sigmaNormal`. A step, 16 by 8 pixels: value 0 at depth 1 on the left half,
value 1 at depth 2 on the right, gradient 0 and normals up everywhere. The vectors `v`, `depth`, `gradient` and
`normal` hold it. One pass at gap 2, without guides and with them:

```
DenoiserGuides guides{depth, normal, gradient, 1.0f, 128.0f};   // guides: the image's depths, normals, gradients; sigmas 1 and 128
std::vector<float> blurred(16 * 8), kept(16 * 8);                // two outputs, all 0
ATrousIteration(v, blurred, 16u, 8u, 1u, nullptr);   // blurred at (7, 3): 0.3125   at (8, 3): 0.6875
ATrousIteration(v, kept, 16u, 8u, 1u, &guides);      // kept at (7, 3): 0        at (8, 3): 1
```

Pixel (7, 3) is the last of the left half. Its tap columns at gap 2 are 3, 5, 7, 9 and 11, holding 0, 0, 0, 1 and 1:
unguided it gets 1/4 + 1/16 = 0.3125 of the right half's 1. Guided, the right half's depth is a jump of 1 on a flat
[[surface]], and its taps weigh nothing.

**The contract.** Each output pixel is the weighted mean of its taps that lie inside the image: the sum of weight x `in`
over them, divided by the sum of their weights. A tap's weight is Step 8's, times, with guides, Step 9's two weights.

The tap `dx`, `dy` lies `dx` gaps across and `dy` gaps down. Its distance for the depth weight is in pixels, the gap
included. Only the gradient is the pixel's alone. The depths and the normals compare the pixel with the tap.

More cases:

| The input | The result | Why |
|---|---|---|
| a flat 0.42, passes 0 to 3, with guides and without | 0.42 at every pixel | divided by the weights used, even at a corner, where they sum to (11/16)^2 |
| 256 x 256 pixels of independent noise of variance 1, one unguided pass | variance 0.0758 away from the border | Step 1's arithmetic gives 0.0748; the test allows 5% |
| the image in the middle of a longer [[buffer]] of NaN | no NaN in the result | a tap outside the image is never read |

@byhand
Q: A version clamps a tap outside the image to the nearest edge pixel. What is `out[0]` for the ramp?
A: 0.375: pixel 0 is counted three times, with weights 1/16, 1/4 and 3/8, and the weights then sum to 1. "A flat image passes through unchanged, to the border" and the GPU test fail (`renders/mutations.out`, "pass: clamped taps").
Q: A version writes the sum without dividing it. What does the flat 0.42 give at a corner, in pass 0?
A: 0.199: 0.42 x (11/16)^2. "A flat image passes through unchanged, to the border", "Guides stop the blur at an edge" and the GPU test fail ("pass: not renormalised").
Q: A version never multiplies in the guides. What is `kept` at (7, 3)?
A: 0.3125, as `blurred`. "Guides stop the blur at an edge" and the GPU test fail ("pass: guides ignored").
Q: A version gives `DepthWeight` the tap's offset without the gap, or the tap's gradient, or leaves the normal weight out. Which test catches it?
A: Only the GPU test, whose image has a slope, a jump and tilted normals ("pass: the distance without the gap", "pass: the tap's gradient", "pass: no normal weight").
Q: A version's outside test reads `qx > width` and `qy > height`, one too far. What does the NaN-padded flat image, 20 by 12, give in pass 0?
A: NaN in the bottom two rows and in the last two pixels of the row above: a tap that lands one past the image's last row reads the NaN after it. "A flat image passes through unchanged, to the border" {os|fails|crashes: GCC's library stops the run at the first index past the end of `in`} ("pass: bounds off by one").

**Also required.** The outside test comes before the tap is used as an index. With no outside test, {os|only the
NaN-padded test caught the reads outside the [[buffer]], in the run kept here|the
NaN-padded test crashes at the first read outside the [[buffer]], and the run stops there} ("pass: no outside check"). Nothing is
written to `in`, a span of `const float`: cl refuses the write with "error C3892: 'in': assignment to const-qualified
variable of type 'std::span<const float,18446744073709551615>'". `noexcept`, as the header declares it.

**Write** `ATrousIteration`.

@details Need a reminder? A span, and a pointer that may be null
A `std::span<const float>` is a [[view]] of floats someone else owns: where they start and how many there are. They can
be read through it, never changed. A `std::vector<float>` passes as one without being copied. A pointer such as
`const Image* im` may be `nullptr`: `if (im)` asks whether it points at something, and `im->width` reads a member.
@end

@nudge
A tap's column can be below 0. In which type do you keep it, and when may it become an index?

@nudge
At a corner, 16 of the 25 taps are missing. What must the division use, so that a flat image stays flat?

@nudge
Which of the guides' numbers belong to the pixel alone, and which compare the pixel with the tap?

@mine

@seen Eight of 9: the pass, and the GPU test, which ran on lavapipe.

@details Deeper: the weights never sum to 0, for proper guides
The centre tap is always inside, with kernel weight 3/8 x 3/8. For a unit normal, a finite depth and gradient and a
`sigmaDepth` above 0, its guides are 1, so the sum of the weights is never 0. A zero normal makes the centre's own
normal weight 0, and an infinite gradient or a `sigmaDepth` of 0 makes its depth weight NaN. A pixel that sees no
[[surface]] needs a unit normal and a finite depth of its own before it is filtered. No test gives such a pixel, so
this is checked only by reading.
@end

## Step 11 · The plan {quick sim=11} `DenoiserPlan PlanDenoiser(VkExtent2D extent, uint32_t iterations) noexcept;`

What a denoiser's images cost for an image of `extent` and `iterations` passes, before any is made. `PlanDenoiser`
returns a `DenoiserPlan`: the extent, the number of passes, the gap of each, and the bytes of each kind of image.

```
DenoiserPlan d = PlanDenoiser({1920u, 1080u}, 5u);   // d.extent: 1920 x 1080   d.iterations: 5   d.stepWidths: 1 2 4 8 16 0 0 0
uint64_t ping = d.pingPongBytes;                     // ping: 33177600, 2,073,600 pixels x 16 bytes
uint64_t total = d.totalBytes;                       // total: 87091200, 42 bytes a pixel
uint32_t capped = PlanDenoiser({1920u, 1080u}, 12u).iterations;   // capped: 8
uint64_t huge = PlanDenoiser({65536u, 65536u}, 5u).totalBytes;    // huge: 180388626432, 4,294,967,296 pixels x 42
```

A format's name gives its bytes a pixel ([Lesson 49](lesson:49#step-1), Step 1):

- RGBA16F is four channels of 16 bits, 4 x 2 = 8 bytes;
- RG32F two of 32 bits, 8;
- R16_UINT one of 16, 2;
- R32F 4 and RG16 4, 8 together.

@figure plan

**The contract.** The plan keeps `extent` as given, and `iterations` capped at 8. `stepWidths` holds `ATrousStepWidth`
of each pass and 0 after the last. Each size is the pixels times the bytes a pixel the figure gives, counted in 64 bits
from the first multiplication, and `totalBytes` is the five added.

This lesson uses the ping-pong pair and the guides. The history, the moments and the history length are for Lesson
152's [[filter]] over time.

@byhand
Q: A version counts the pixels as `extent.width * extent.height`, stored in a `uint64_t`. What is `huge`?
A: 0. Two `uint32_t` are multiplied in 32 bits, before the result is stored: 65,536 x 65,536 is 2^32, which wraps to 0. "What a denoiser's images cost" fails ("plan: 32-bit pixels").
Q: A version fills all 8 slots of `stepWidths`. What is `d.stepWidths[5]`?
A: 32, where the test expects 0 ("plan: all 8 gaps filled").
Q: What is `totalBytes` at 3840 x 2160?
A: 348,364,800: 8,294,400 pixels x 42 bytes.

**Also required.** `noexcept`, as the header declares it.

**Write** `PlanDenoiser`.

@details Need a reminder? A default DenoiserPlan
`DenoiserPlan fresh;` gives every member the value written beside it in the header: `stepWidths{}` is eight 0s,
`iterations{5u}` is 5, and every size is 0.
@end

@mine

@seen All 9. Under the count, six INFO lines from the framework's log: the GPU test made a device on lavapipe and
built its compute pipeline.

# Run the tests

## Step 12 · Run the tests {quick}

```
cd frg
TestEngine.bat 151
TestEngine.bat 151 upto
```

The first runs this lesson's tests; the second, this lesson's and every one before it.

@tests
The gaps double: five passes reach 125 pixels | 1, 2, 4, 8, 16
The B3-spline kernel sums to one | the kernel, and 0 outside it
Depth decides what is an edge | the depth weight, its slope, its floor and sigma
Normals decide which [[surfaces]] share light | the normal weight, its power, and 0 facing away
A flat image passes through unchanged, to the border | skipped taps, not clamped, and the sum over the weights used
One pass cuts independent noise to 0.273 of its spread | the kernel's arithmetic, measured
Guides stop the blur at an edge | the guides multiplied in
What a denoiser's images cost | the plan, in 64 bits, at most 8 passes
The GPU's guided pass agrees with yours | a GPU's pass, every pixel, on a slope and with tilted normals

**Done when** all 9 pass, and `TestEngine.bat 151 upto` passes too. On the course's GPU it ends with
`1305 of 1305 passing.` and says that 7 GPU tests were skipped, each with its reason: earlier lessons' tests that this
machine cannot run. The last test of this lesson runs a compute shader; on a machine with no Vulkan device it is
skipped, and says why.

@details Deeper: how the tests themselves were tested
`renders/mutations.py` makes 25 small changes to the [[reference]] engine's code for this lesson, and
`renders/mutations.out` says which test caught each. The run counts 13 tests: these 9 and 4 from TestMain.cpp and
TestCraft.cpp, the test program's own files, which the mutation program builds in too. 23 changes were caught. {os|The
other 2 do not build: `ATrousWeight` without `noexcept` (error C2382) and the result written into `in` (error C3892).|One
does not build: the result written into `in`. The last, `ATrousWeight` without `noexcept`, passes: GCC builds it with a warning (clang refuses it).}
Three of the 23, the distance without the gap, the tap's gradient in place of the centre's and the normal weight left
out, were caught only by the GPU test.
@end

@box At work
SVGF, the [[filter]] real-time path tracers have used since 2017, is these a-trous passes guided by depth and normal.
It adds one more guide, each pixel's own noise tracked over frames, so that the blur also stops where brightness
changes by more than the noise explains. That is Lesson 152. Learned denoisers, neural networks trained on
pictures, take guides of the same kind.
@end

# Where this shows up next

- [Lesson 152](lesson:152) is spatiotemporal [[filtering]].
