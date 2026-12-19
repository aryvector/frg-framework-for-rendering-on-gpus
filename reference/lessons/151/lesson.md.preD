lesson: 151
title: The denoiser pass
emoji: 🧽
kind: Engine
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each tested.

# Warm-up

One fixit from Lesson 150, about ten minutes. A colleague's Jacobian makes a nearer point count for less. Before you
open a hint, say whether a small patch looks larger or smaller from twice as far away, seen at the same angle, and by how much.

@fixit 150a

# Before you start

@outcome
A **denoiser**: each pixel averaged with its neighbours, so that the noise goes, without the picture going with it.
The **a-trous** [[filter]] does it in a few cheap passes: a 5 x 5 kernel whose taps spread further each pass, gaps 1, 2, 4,
8, 16, and each tap weighed by how alike its **depth** and **normal** are to the pixel's, so that the blur stops at the
edge of a [[surface]]. Measured first: Lesson 146's floor, box and lights, one noisy estimate a pixel, filtered on the GPU
four ways, the GPU's result checked against the framework's to the last bit, then five mistakes. Then `Denoiser.cpp`, in
four steps.

**Time:** about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Averaging neighbours {background}

A pixel is still noisy: one estimate of Lesson 146's scene, 32 candidates and one shadow ray, with no reuse, is 0.119
off the exact value (the root mean square over band A's pixels). Neighbouring pixels see nearly the same light, so
averaging them cancels much of the noise. A small kernel does the averaging:

@figure kernel

Averaging lowers noise because independent errors partly cancel: the variance of a weighted sum is the sum of the
squared weights times one sample's variance. For this kernel that is 0.0748, so one pass keeps 0.273 of the noise's
spread. But the kernel cannot tell noise from the picture: it averages the box's bright top with the dimmer floor
beside it just as willingly.

## Step 2 · Reaching far in few reads {background}

To average over many pixels without reading them all, the **a-trous** ("with holes") [[filter]] applies the same 5 x 5
kernel several times, the gap between its taps doubling each pass:

@figure gaps

Each pass averages pixels that the passes before have already averaged, so five passes of 25 taps act like one wide,
smooth kernel. Later passes gain less than the first, because the noise they average is no longer independent.

## Step 3 · Guides: where the blur must stop {background}

The renderer knows more than the colour. Each pixel's **depth**, how far away its [[surface]] is, and its **normal**, the
way the [[surface]] faces, are exact, with no noise. A tap whose depth or normal differs from the pixel's is on another
[[surface]], and its weight is multiplied down:

@figure guides

The depth test allows for a slope: on a [[surface]] that recedes, depth changes steadily from pixel to pixel, and
`DepthWeight` expects that much change over the tap's distance. Only a jump much larger than the slope explains is an
edge. On a flat [[surface]] seen straight on, the gradient is 0 and the floor of 1e-4 makes any real jump an edge.

## Step 4 · Measured: four bands {background}

`renders/shaders/denoise.comp`: Lesson 146's scene rendered once, one RIS estimate of 32 candidates and one shadow ray a
pixel, the depth of what each pixel sees, then the [[filter]] on the GPU, each band of 64 columns on its own: A not
filtered, B 5 passes unguided, C 5 passes guided by depth, D 2 passes guided. Every pixel faces up here, so the normal
weight is 1 and depth does the work. Each band's mean and spread taken as `RunApps`' checks take them, its error against
Lesson 146's exact values, over the band and within 3 pixels of the box's edge, and two strips by the box's left edge;
then the framework's `ATrousIteration`, this lesson's answer, run on the CPU over the same noisy image and depths (`renders/measure151.cpp`, run
by `renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-17

@image 151-given.png,151-unguided.png Left: as given. Right: the guides ignored. Bands A to D, left to right.

- **The CPU and the GPU agree to the last bit, on the course's GPU**, lavapipe, a software GPU (llvmpipe, Vulkan
  1.4.318). Every float of the GPU's result equals what the
  framework's `ATrousIteration` makes of the same input, and so does every pixel of the 8-bit frame. Another GPU's `exp`
  and `pow` need not be correctly rounded, so there the last bits may differ. The lesson's GPU test allows each pixel
  0.0001 of its value, a bound taken from the precision table of the Vulkan specification, 1.4.357, and not tried on another GPU:
  Vulkan holds `pow` only to the precision of `exp2(y times log2(x))`, and `log2` near 1 only to within 2^-21, so at
  sigma 128 a normal weight may be off by 128 x 2^-21 x 0.69, 0.000042 of itself. What `exp2` itself may add, 3 + 2|x|
  units in the last place, is under a millionth here.
- **The blur**, band B, cut the error from 0.119 to 0.069, but its spread is 0.021 where the exact picture's own is
  0.077: it averaged away the noise and the picture with it. Just inside the box's edge it measured 0.291 where the
  exact value is 0.416, and the floor outside 0.297 where it is 0.207: the box bled onto the floor.
- **Guided**, band C, kept the edge: 0.414 inside, 0.224 outside; error 0.026, and 0.039 by the edge.
- **Two guided passes**, band D, did better still: 0.017, and 0.024 by the edge. Depth stops the blur at the box, but
  the box's shadow on the floor has the floor's depth on both sides, and five wide passes blur it away: in the picture,
  band C has lost the shadow that band D keeps.

The validation layer, 1.4.357, reported no error in any run, here and in Step 5 ("layer: nothing"). The messenger is
the measuring program's own: it hears errors only and lets every call go on. The program turns on the layer's default
checks, which do not include synchronization validation.

## Step 5 · Measured: five mistakes {background}

@terminal renders/make.out 18-67

| The change | What it shows |
|---|---|
| the guides ignored | band C blurs as band B does: 0.294 inside the edge, 0.300 outside; band D 0.389 inside |
| the gaps 1, 2, 3, 4, 5, not doubling | band B's spread 0.045, not 0.021; band C's error 0.014 |
| the sum not divided by the weights | band C's mean 0.094, far too dark (the exact mean is 0.259); band B's 0.163 |
| the depth weight comparing a pixel with itself | exactly the guides ignored |
| the output reading the other image | four passes' result: band B's spread 0.039 |

- **Not doubling**: five passes reach 4 x (1 + 2 + 3 + 4 + 5) + 1 = 61 pixels, not 125, so band B blurs less. Band
  C's error went down, 0.014 against 0.026: with less reach, less of the floor's shadow is blurred, as band D showed.
  Doubling is right for reach; whether so much reach is wanted is the question Lesson 152 answers.
- **Not divided**: inside an image, unguided, the 25 weights sum to 1, but at a band's edge taps are skipped, and at
  gap 16 every pixel of a 64-column band has at least one of its five tap columns outside it, and a corner pixel has 16
  of its 25 taps outside; guided, the depth weights shrink the sum further. Dividing by the weights actually used is what keeps
  the brightness.
- **A pixel compared with itself**: `depth_p - depth_p` is 0, every weight 1: no guide at all, and every number the same
  as ignoring the guides.
- **The other image**: the passes alternate between two images, so after 5 passes the result is in the second; the first
  holds the result of 4. Band D, whose two passes are copied on through the other three, is the same in both.

## Step 6 · What the framework decides {background}

- **The gaps**: `1 << iteration`. **The kernel**: the B3-spline taps `{1/16, 1/4, 3/8, 1/4, 1/16}`, a row tap times
  a column tap; 0 outside -2 to 2.
- **Depth**: `exp(-|depth_p - depth_q| / (sigma x max(|gradient| x distance, 1e-4)))`, the gradient the centre pixel's,
  the distance the tap's in pixels, `|(dx, dy)| x step`.
- **Normal**: `max(0, n_p . n_q)` to the power sigma: facing away counts 0, not borrowed from the back.
- **One pass**: taps outside the image skipped; the sum over the weights actually used. The centre tap's guides are 1
  for a unit normal, a finite depth, a finite gradient and a `sigmaDepth` above 0, so the weights never sum to 0; a pixel that sees no [[surface]]
  needs guides of its own first.
- **The plan**: two ping-pong images, a history, moments, a history length and the guides, 42 bytes a pixel, in 64
  bits; at most 8 passes.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/PathTracing/Denoiser.cpp` (new) | the kernel and its gaps; the two guide weights; one pass; the plan | 8 to 11 |

`Denoiser.hpp` is given, with `kB3Spline`, `DenoiserGuides` and `DenoiserPlan`. The new file's definitions go inside its
module's namespace, `FRG::PathTracing`; above that, a `using namespace` line names the RayTracing module,
`FRG::RayTracing`, for Lesson 129's `Vec3`, the type of the normals. Run `TestEngine.bat 151` (Linux:
`./TestEngine.sh 151`) before writing anything. No test passes; 9 wait:

@terminal sim/step-0.txt 3-24

# Part 3 · Build it

## Step 8 · The kernel and its gaps {quick} `uint32_t ATrousStepWidth(uint32_t iteration) noexcept;   float ATrousWeight(int dx, int dy) noexcept;`

@job
Two small functions that describe the [[filter]]'s taps. `ATrousStepWidth` gives the gap between taps in pass `iteration`:
1, 2, 4, 8, 16. `ATrousWeight` gives the kernel weight of the tap `dx` and `dy` steps from the centre, each from -2 to 2,
from the B3-spline taps `kB3Spline` that the header gives; outside the 5 x 5 footprint it is 0. They go in a new file,
`frg/src/PathTracing/Denoiser.cpp`, inside `namespace FRG::PathTracing`; neither can fail.

@idea
1. **The gaps double.** Pass 0's taps are 1 pixel apart, and each pass doubles the gap: 1, 2, 4, 8, 16, which is 2 to
   the power of the pass's number, a 1 shifted left by it. Doubling is what lets five passes of 25 taps reach 125 pixels
   across (Step 2). Step 10 takes each pass's gap from here, and Step 11's plan lists them.
2. **Outside the footprint, first.** A tap more than two steps from the centre, across or down, is not in the kernel:
   its weight is 0. That is decided before anything is looked up, because `kB3Spline` (given in the header) has only 5
   entries, and an offset of 3 would read a sixth that is not there.
3. **A row tap times a column tap.** The 5 x 5 kernel is two 1D kernels at once. `kB3Spline` holds the 1D weights with
   the centre in the middle, at index 2, so a tap's entry is at its offset plus 2; the tap's 2D weight is its column's
   entry times its row's. Each 1D kernel sums to 1, so the 25 products do too, and a flat image stays flat (Step 1).
   The figure is the kernel, weight by weight.

@figure kernel

@plan
1. In `Denoiser.cpp`, `ATrousStepWidth`: return an unsigned 1, `1u`, shifted left by the pass's number.
2. `ATrousWeight`: if the column offset or the row offset is below `-2` or above `2`, return `0.0f`.
3. Otherwise, return the entry of `kB3Spline` at the column offset plus 2, times its entry at the row offset plus 2.
   Each index becomes a `size_t` only now, after the check, when it cannot be negative.
4. Both functions are `noexcept`, as the header declares them.

@rules
`ATrousStepWidth(iteration)` is `1u << iteration` | the gaps double: the test "The gaps double: five passes reach 125 pixels" checks 1, 2, 4, 8 and 16 for passes 0 to 4. One more each pass (gaps 1 to 5, which reach 61 pixels, not 125: Step 5 measured band B's spread 0.045, not 0.021) fails that test and the plan's (`renders/mutations.out`, "gaps: one more each pass").
inside the footprint, `ATrousWeight(dx, dy)` is `kB3Spline[dx + 2] * kB3Spline[dy + 2]` | a row tap times a column tap, as the header says: the rows and columns each sum to 1, so the 25 weights do. The test "The B3-spline kernel sums to one" expects 0.140625 at the centre, 1/256 at (2, -2), and a sum of 1; a box kernel, 1/25 each, fails it and three more ("kernel: a box").
outside it, a `dx` or `dy` below -2 or above 2, the weight is 0, decided before the table is read | the header: 0 outside the 5 x 5 footprint. The test asks for 0 at a distance of 3; a weight taken from the footprint's edge there, 1/16 x 3/8, fails it ("kernel: outside the footprint, the edge's weight"). Reading `kB3Spline` at index 5 would read past its 5 entries, undefined behaviour no test can be counted on to catch: that the check comes first is checked only by reading it.
both `noexcept`, as the header declares them | a definition whose exception specification differs from its declaration's does not compile ("kernel: noexcept left off (does not build)"). A shift, and a lookup after a range check, cannot fail.

@checks

@hint
`kB3Spline` is a `std::array<float, 5>` in `PathTracing/Denoiser.hpp`, the centre at index 2, so a tap's index is its
offset plus 2. Index it with a `size_t`: `size_t(dx + 2)`, made only after the range check, when `dx + 2` cannot be
negative. The shift is on an unsigned 1, `1u`.

@pseudo
ATrousStepWidth(iteration):
    return 1u shifted left by iteration

ATrousWeight(dx, dy):
    if dx or dy is below -2 or above 2: return 0
    return kB3Spline[dx + 2] * kB3Spline[dy + 2]

@mine

@seen

## Step 9 · The guides {think} `float DepthWeight(float depthP, float depthQ, float depthGradient, float pixelDistance, float sigmaDepth) noexcept;   float NormalWeight(RayTracing::Vec3 nP, RayTracing::Vec3 nQ, float sigmaNormal) noexcept;`

@job
How much a tap counts, judged by what the renderer knows without noise (Step 3). `DepthWeight` takes the pixel's depth
and the tap's, the depth gradient at the pixel (the change in depth per pixel of screen), the tap's distance in pixels,
and `sigmaDepth`; it gives 1 for the same depth, falling towards 0 as the difference grows past what the slope explains.
`NormalWeight` takes the two normals and `sigmaNormal`; it gives 1 for [[surfaces]] that face the same way and 0 for ones at
right angles or facing away. Neither can fail.

@idea
1. **Depth: how much change does the slope explain?** The question is not "is the depth different?" but "is it more
   different than the slope explains?". On a receding [[surface]] depth changes steadily, so a tap some pixels away is
   expected to differ by the gradient times that distance (Step 3). The slope's size is what counts, not its direction:
   a slope going the other way is as much a slope, so the gradient's absolute value is used.
2. **A floor for a flat [[surface]].** Seen straight on, the gradient is 0 and so is the change to expect. Dividing by
   it would make any jump infinitely surprising, and the same depth 0 / 0, which is NaN. A floor of 1e-4 on the
   expected change keeps the division finite and still makes any real jump an edge.
3. **The weight falls with the surprise.** The depths' difference, as a size, divided by `sigmaDepth` times the expected
   change, says how surprising the tap is; the weight is e to the minus that. The same depth gives 1; exactly the
   expected change gives 1 / e at sigma 1; a jump far past it gives nearly 0. A larger `sigmaDepth` forgives more.
4. **Normals: the cosine of the angle between them.** For two unit normals the dot product, the three products of
   matching components added, is the cosine of the angle between them: 1 facing the same way, 0 at right angles,
   negative facing away. `Vec3` is Lesson 129's three floats, `std::array<float, 3>`, in `FRG::RayTracing`.
5. **Clamped at 0, then sharpened.** A negative cosine becomes 0, so a [[surface]] never borrows light from its back.
   Raising it to the power `sigmaNormal` (128 in the guides) makes even a small angle count for less: 8 degrees apart
   counts for 0.286. The figure has both weights, with numbers.

@figure guides

@plan
1. `DepthWeight`: the expected change is the gradient's absolute value times the tap's distance, or the floor 1e-4 if
   that is larger (`std::max`, given two floats: the floor written as a float).
2. Return e to the power of minus the absolute difference of the two depths, divided by `sigmaDepth` times the expected
   change (`std::exp` and `std::fabs`).
3. `NormalWeight`: the dot product of the two normals, the three products of matching components, added.
4. Return the larger of `0.0f` and the dot product, raised to the power `sigmaNormal` (`std::pow`).
5. Both functions are `noexcept`, as the header declares them.

@rules
`DepthWeight` is exp(-|depthP - depthQ| / (sigmaDepth x expected)), with expected the larger of |depthGradient| x pixelDistance and 1e-4 | SVGF's depth test, as the header gives it. The test "Depth decides what is an edge" expects 1 for the same depth, and exactly the expected change, a jump of 0.3 against a gradient of 0.1 over 3 pixels, to give 1 / e at sigma 1. The depths' difference taken signed fails it, and the edge test and the GPU test with it: a tap farther away than the pixel then counts for more than 1 ("depth: the difference signed").
the gradient's absolute value | a slope going the other way is as much a slope: the same test expects 1 / e for a gradient of -0.1 too. Signed, the expected change is negative, the floor takes over, and the weight is near 0 ("depth: the gradient signed").
the floor of 1e-4 | on a flat [[surface]], gradient 0, there is no slope to explain a jump, and the test expects a jump of 0.3 there to come out below 0.000001. Without the floor, the same depth on a flat [[surface]] divides 0 by 0 and comes out NaN where the test expects 1; three tests fail ("depth: no floor").
`sigmaDepth` divides | a larger sigma forgives more: the same test expects 1 / sqrt(e) at sigma 2 for the same jump. Left out, only that test fails ("depth: sigma left out").
`NormalWeight` is the dot product of the two normals, at least 0, not its absolute value | the header: max(0, nP . nQ). The test "Normals decide which [[surfaces]] share light" expects 1 for the same normal at sigma 128, 0.5 at 60 degrees with sigma 1, 0 at right angles, and 0 for a normal facing the other way. An absolute value would make that last one 1, and a [[surface]] would borrow light from its back ("normal: an absolute value").
raised to the power `sigmaNormal` | 8 degrees apart at sigma 128 counts for 0.286, as the test expects; without the power, 0.990, and the GPU test fails too: its bottom rows are tilted 8 degrees ("normal: no power").
both `noexcept`, as the header declares them | as Step 8's: a definition that differs from its declaration here does not compile. Floating-point arithmetic throws nothing.

@checks

@hint
`std::exp`, `std::fabs` and `std::pow` take and return `float` here. `std::max` needs both arguments of one type, so
the floor is `1e-4f` and the clamp `0.0f`; with `1e-4` (a `double`) the call does not compile. `Vec3` is Lesson 129's
`std::array<float, 3>`, in `FRG::RayTracing`: the file names that module with a `using namespace` line above its own
namespace. The dot product is the three products of matching components, added.

@pseudo
DepthWeight(depthP, depthQ, gradient, distance, sigma):
    expected = max(|gradient| * distance, 1e-4)
    return exp(-|depthP - depthQ| / (sigma * expected))

NormalWeight(nP, nQ, sigma):
    facing = nP[0]*nQ[0] + nP[1]*nQ[1] + nP[2]*nQ[2]
    return pow(max(0, facing), sigma)

@mine

@seen

## Step 10 · One pass {think} `void ATrousIteration(std::span<const float> in, std::span<float> out, uint32_t width, uint32_t height, uint32_t iteration, const DenoiserGuides* guides) noexcept;`

@job
One a-trous pass over a `width` x `height` grey image, from `in` to `out`, at the gap of pass `iteration`. Each output
pixel is the weighted average of those of its 25 taps that lie inside the image. A tap's weight is the kernel's
(Step 8); when `guides` is not null, it is also multiplied by its depth and normal weights (Step 9). With `guides` null
the pass is a plain blur. It returns nothing and cannot fail.

@idea
1. **Every pixel, and for each its 25 taps.** Two loops, one inside the other. The pass's gap comes from
   `ATrousStepWidth` (Step 8), which gives it in pixels; the tap of offsets dx and dy, each from -2 to 2, lies dx gaps
   across and dy gaps down from the pixel (Step 2).
2. **A tap outside the image is skipped.** Not [[moved]] to the edge: an edge pixel read again for each tap past it
   would count several times. A tap's coordinates can go below 0, so they are kept signed, and the test comes before
   they become an index: an index made first would read memory that is not the image's.
3. **The tap's weight.** `ATrousWeight` (Step 8) gives the kernel's share, a number from 1/256 to 0.140625. With guides,
   it is multiplied by `DepthWeight` and `NormalWeight` (Step 9), each 1 for a tap like the centre and less for one
   less like it. Each guide compares the centre with the tap: their depths, and their normals. Only the gradient is
   the centre's alone, and the distance is the tap's offset times the gap, in pixels, so that on a slope the change to
   expect grows with the real distance.
4. **A sum, and the weights that went into it.** Each tap used adds its weight times its value to a sum, and its weight
   to a total of weights.
5. **Divided by the weights actually used.** Not by 1: at a border, and wherever the guides cut weights down, they no
   longer add up to 1 (Step 5, "not divided"). The centre tap is always inside, so the total is never 0 for a pixel with
   proper guides. The figure is the two loops.

@figure onepass

@plan
1. Take the pass's gap from `ATrousStepWidth`, and keep it as an `int`.
2. For each row of the image, and in it each column: the pixel's index is its row times the width plus its column.
   Start a sum and a total of weights at 0.
3. For each row offset from `-2` to `2`, and in it each column offset from `-2` to `2`: the tap's column is the pixel's
   column plus the column offset times the gap, and its row likewise, both as `int`.
4. If the tap's column or row is below 0, or its column is at or past the width, or its row at or past the height, go
   on to the next tap.
5. Otherwise, the tap's index is its row times the width plus its column. Its weight is `ATrousWeight` of the two
   offsets.
6. If guides were given: multiply the weight by `DepthWeight` of the pixel's depth, the tap's depth, the pixel's
   gradient, the distance and the guides' `sigmaDepth`, and by `NormalWeight` of the pixel's normal, the tap's normal
   and the guides' `sigmaNormal`. The distance is the square root of the two offsets squared and added, times the gap.
7. Add the weight times the tap's value in the input to the sum, and the weight to the total.
8. After the 25 taps, write the sum divided by the total to the pixel's place in the output.

@rules
the tap of `dx`, `dy` (each from -2 to 2) is at `x + dx * step`, `y + dy * step`, `step` being `ATrousStepWidth(iteration)` | the header's "What must hold"; Step 2: the same 25 taps, spread by the gap. Taps from -1 to 1 only, 9 of them, fail three tests ("pass: 3 x 3 taps").
a tap outside the image is skipped: in neither the sum nor the weights | the header: the taps "that lie inside the image". The test "A flat image passes through unchanged, to the border" runs a ramp one row high, 0, 1, 2, ...: its left end must average 0, 1 and 2, weighed 3/8, 1/4 and 1/16, to 6/11 (and the right end to 7 - 6/11). Clamped to the edge, it would count 0 three times and come out 0.375; clamping fails that test and the GPU test ("pass: clamped taps").
the outside test, `< 0` or at or past `width` or `height`, comes before the tap is used as an index | the same test sets each image in the middle of a longer buffer of NaN, so a tap read from outside comes out NaN and fails; in a real buffer it would read whatever lies there. Off by one (`> width`) fails that test ("pass: bounds off by one"). No check at all reads outside the buffer, which is undefined behaviour: in the run kept here it failed that test and "Guides stop the blur at an edge", whose image has no NaN around it, so its taps read whatever lay beside the vector (`renders/mutations.out`, "pass: no outside check"). Which other tests such a read breaks depends on that memory, so no test can be counted on to catch it but the NaN one.
`out[p]` is the sum of weight x `in[q]` over the taps used, divided by the sum of their weights | the header's "What must hold". At a corner the weights used sum to (11/16)^2, not 1. The test "A flat image passes through unchanged, to the border" expects a flat 0.42 to stay 0.42 at every pixel, for passes 0 to 3, with and without guides. Step 5: not divided, band C came out 0.094. Not divided, three tests fail ("pass: not renormalised").
unguided, one pass over independent noise keeps 0.0748 of its variance, 0.273 of its spread | the header's arithmetic (Step 1): the variance of a weighted sum is the sum of the squared weights times one sample's, (0.2734375)^2 here, once the weights sum to 1. The test "One pass cuts independent noise to 0.273 of its spread" measures it on 256 x 256 pixels of unit noise, away from the border, and expects it within 5% of 0.0748; this lesson's answer gives 0.0758 (`renders/noise.cpp`, `renders/noise.out`). The rules above give it; a 3 x 3 kernel or a box kernel fails it.
with guides, a tap's weight is `ATrousWeight(dx, dy)` times `DepthWeight` times `NormalWeight` | the header. The test "Guides stop the blur at an edge" makes a step, value 0 at depth 1 on the left and 1 at depth 2 on the right: unguided, the two pixels beside the edge blur towards each other (above 0.1 and below 0.9); guided, at gap 2, they must stay 0 and 1, to within a millionth or two (doctest's `epsilon(1e-6)`). With the guides ignored, it fails, and so does the GPU test ("pass: guides ignored").
the depth weight is given the centre pixel's depth and gradient, the tap's depth, the distance `sqrt(dx*dx + dy*dy) * step`, and `sigmaDepth`; the normal weight the two normals and `sigmaNormal` | the header: gradient_p and |(dx, dy)| x step. On a slope the change to expect grows with the real distance, gap included; and at the edge of its slope the taps' gradients differ from the centre's. The depths and normals compared are the centre's and the tap's: a pixel compared with itself is Step 5's measured mistake, exactly the guides ignored. The distance without the gap, the tap's gradient in place of the centre's, and the normal weight left out are each caught only by the GPU test ("pass: the distance without the gap", "pass: the tap's gradient", "pass: no normal weight").
your pass agrees with the GPU's, pixel by pixel | the test "The GPU's guided pass agrees with yours" runs one guided pass, gap 2, over a 32 x 16 image of noise with a jump in depth from 1 to 2 halfway across, a slope of 0.05 a pixel on the right, and the bottom four rows' normals tilted 8 degrees. Each pixel must agree with yours within 0.0001 of its value (plus 0.000001): a GPU's `exp` and `pow` need not be correctly rounded (Step 4).
the weights never sum to 0, as long as each pixel has a unit normal, a finite depth and gradient, and `sigmaDepth` is above 0 | the header's "What must hold": the centre tap is always inside, with kernel weight 3/8 x 3/8 and guides of 1. A zero normal makes its own normal weight 0, and an infinite depth, an infinite gradient or a `sigmaDepth` of 0 makes the centre's depth weight NaN: a pixel that sees no [[surface]] needs guides of its own first (Step 6). No test gives such a pixel, so this is checked only by reading it.
nothing is written to `in` | the header gives it as a span of `const float`, so the compiler refuses a write to it ("pass: the result written into in (does not build)"). Writing into the image being read would feed half-filtered pixels to the rest of the pass; the passes alternate between two images instead (Step 5, "the other image").
`noexcept`, as the header declares it | as Step 8's. Arithmetic and Steps 8 and 9's functions cannot fail.

@checks

@hint
Keep the tap's coordinates as `int`, since they go below 0: `int(x) + dx * step`, compared with `int(width)` and
`int(height)`; only after the check make the index, `size_t(qy) * width + size_t(qx)`. The pixel's own index is
`size_t(y) * width + x`. `guides` is a pointer: test it, then read `guides->depth[p]`, `guides->normal[q]` and the
rest. The distance is `std::sqrt(float(dx * dx + dy * dy)) * float(step)`.

@pseudo
ATrousIteration(in, out, width, height, iteration, guides):
    step = ATrousStepWidth(iteration), as an int
    for each row y, and in it each column x:
        p = y * width + x;  sum = 0;  weights = 0
        for dy from -2 to 2, and in it dx from -2 to 2:
            qx = x + dx * step;  qy = y + dy * step      (ints)
            if qx < 0 or qy < 0 or qx >= width or qy >= height:
                next tap
            q = qy * width + qx
            weight = ATrousWeight(dx, dy)
            if guides:
                distance = sqrt(dx*dx + dy*dy) * step
                weight *= DepthWeight(depth[p], depth[q],
                                      depthGradient[p], distance,
                                      sigmaDepth)
                          * NormalWeight(normal[p], normal[q],
                                         sigmaNormal)
            sum += weight * in[q];  weights += weight
        out[p] = sum / weights

@mine

@seen

## Step 11 · The plan {quick} `DenoiserPlan PlanDenoiser(VkExtent2D extent, uint32_t iterations) noexcept;`

@job
Say what a denoiser's images cost for an image of `extent` and `iterations` passes, before any is made.
`PlanDenoiser` returns a `DenoiserPlan`: the extent, the number of passes (at most 8), the gap of each pass, the bytes
of each kind of image, and the total, every size in 64 bits. It cannot fail.

@idea
1. **The images, and their bytes a pixel.** Step 6 lists them: two ping-pong images the passes alternate between
   (RGBA16F, 8 bytes each, 16 for the pair), a history (RGBA16F, 8), moments (RG32F, 8), a history length (R16_UINT,
   2) and the guides (depth R32F and a packed normal RG16, 8): 42 bytes a pixel. This lesson uses the ping-pong pair
   and the guides; the history, the moments and the history length are for Lesson 152's spatiotemporal [[filter]].
2. **The pixels counted in 64 bits, from the first multiplication.** 65,536 x 65,536 is 4,294,967,296 pixels, one past
   the largest 32-bit number before any bytes are multiplied in. A product of two 32-bit numbers is worked out in 32
   bits and wraps round, so one of them is made 64-bit before the multiplication, not the result after it.
3. **At most 8 passes, and their gaps.** The plan has room for 8 gaps, so a request for more is cut to 8. Each pass's
   gap is `ATrousStepWidth` (Step 8) of its number; the slots past the last pass stay 0, as a default `DenoiserPlan`
   already has them.
4. **The bytes.** Each kind of image costs the pixels times its bytes a pixel, and the total is the five added. The
   figure is the bytes, image by image.

@figure plan

@plan
1. `PlanDenoiser`: start from a default `DenoiserPlan`, whose gaps are all 0, and store the extent in it as given.
2. Its number of passes is the smaller of the request and `8u` (`std::min`, both unsigned).
3. For each of those passes, store `ATrousStepWidth` of the pass's number in that pass's slot of `stepWidths`.
4. Count the pixels: the extent's width, made a `uint64_t` first, times its height.
5. Set `pingPongBytes` to the pixels times `16u`, `historyBytes` and `momentsBytes` each to the pixels times `8u`,
   `historyLengthBytes` to the pixels times `2u`, and `guideBytes` to the pixels times `8u`.
6. Set `totalBytes` to the five added, and return the plan.

@rules
`extent` is stored as given; `iterations` is the smaller of the request and 8 | the header: at most 8, and `stepWidths` holds 8. The test "What a denoiser's images cost" expects 1920 x 1080 back ("plan: extent not kept" fails it), and asks for 12 passes and expects 8; a cap of 7 fails it ("plan: a cap of 7").
`stepWidths[i]` is `ATrousStepWidth(i)` for each pass, and the rest stay 0 | the header: "The first `iterations` gaps; the rest 0". The test asks for 5 passes and expects 16 in `stepWidths[4]` and 0 in `stepWidths[5]`; all 8 gaps filled fails it ("plan: all 8 gaps filled").
the number of pixels is `width x height` in 64 bits | the header: every size in 64 bits. 65,536 x 65,536 is 4,294,967,296 pixels, past 32 bits on its own; at 42 bytes a pixel the test expects 180,388,626,432 bytes. Done in 32 bits, it fails ("plan: 32-bit pixels").
per pixel: `pingPongBytes` 16 (two RGBA16F images), `historyBytes` 8 (RGBA16F), `momentsBytes` 8 (RG32F), `historyLengthBytes` 2 (R16_UINT), `guideBytes` 8 (depth R32F and a normal RG16); `totalBytes` their sum | the header's formats. At 1080p the test expects 33,177,600 bytes of ping-pong images and 87,091,200 in all; a history of 16 bytes fails it ("plan: history 16 bytes").
`noexcept`, as the header declares it | as Step 8's. A few multiplications, in 64 bits, cannot fail.

@checks

@hint
Start from a default `DenoiserPlan`: its `stepWidths` are all 0 already. `std::min(iterations, 8u)` compares two
unsigned numbers. Make the first operand 64-bit, `uint64_t(extent.width) * extent.height`: `extent.width *
extent.height` alone is a 32-bit product, which for a large image has wrapped round before it is stored.

@pseudo
PlanDenoiser(extent, iterations):
    plan = a default DenoiserPlan              (every gap 0)
    plan.extent = extent
    plan.iterations = min(iterations, 8)
    for i below plan.iterations:
        plan.stepWidths[i] = ATrousStepWidth(i)
    pixels = uint64_t(width) * height
    pingPongBytes      = pixels * 16    (two RGBA16F images)
    historyBytes       = pixels * 8     (RGBA16F)
    momentsBytes       = pixels * 8     (RG32F)
    historyLengthBytes = pixels * 2     (R16_UINT)
    guideBytes         = pixels * 8     (depth R32F, normal RG16)
    totalBytes = the five added
    return plan

@mine

@seen

# Run the tests

## Step 12 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 151)
TestEngine.bat 151
REM this lesson and every one before it
TestEngine.bat 151 upto
```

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

**Done when** all 9 pass, and `TestEngine.bat 151 upto` passes too. The last test runs a compute shader on the GPU.

Of 25 small changes to the reference implementation's code for this lesson, 23 were caught by these tests and the
other 2 were refused by the compiler (`renders/mutations.py`, `renders/mutations.out`). Three of the 23, the distance
without the gap, the tap's gradient in place of the centre's and the normal weight left out, were caught only by the
GPU test.

@box At work
SVGF, the [[filter]] real-time path tracers have used since 2017, is these a-trous passes guided by depth and normal, with
one more guide: each pixel's own noise, tracked over frames, so that the blur also stops where brightness changes by
more than the noise explains. That is Lesson 152. Many production denoisers since are learned [[filters]], fed guides
of the same kind: normals, often depth and albedo, and for [[moving]] pictures a history.
@end

# Where this shows up next

- [Lesson 152](lesson:152) is spatiotemporal [[filtering]].
