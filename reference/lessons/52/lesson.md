lesson: 52
title: Testing: ask before you test
emoji: 🧪
kind: Testing
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then four steps of tests, each judged.
shape: 4

# Warm-up

One fixit from Lesson 51, about ten minutes. A colleague's mip chain layout puts the last level in the wrong place.
Before you open a hint, write down how many bytes a BC1 level of 2 by 2 takes, and of 1 by 1.

@fixit 51a

# Before you start

@outcome
Tests that ask the device before they test: a test that needs a feature, a format feature or a limit asks for it, and
is skipped, with its reason, where the device lacks it; a test that needs nothing runs everywhere. You write tests, not
framework code: eight tests of `PlanTexture`, a small function given to you that fits a texture to the device. Then a
judge runs your tests on the correct `PlanTexture` and on seven planted bugs, on this GPU and on two pretend smaller
ones, and says what they missed.

**Time:** about two hours: ten minutes of warm-up, thirty of reading with measurements, then four steps of tests, each
judged.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One test, three endings {background}

A test that needs something of the GPU can end three ways.

@figure outcomes

It **passes**: the GPU had what it needed, and the code did the right thing. It **fails**: the GPU had what it needed,
and something was wrong, in the code or in the test. Or it is **skipped**: the GPU lacks what the test needs, so there
is nothing to check here. The course's GPU tests have been skipped on a machine with no GPU since Lesson 10, and
[Lesson 23](lesson:23#step-16), Step 16 says the next part: "on a GPU without what a test needs, it is skipped, and the
reason is printed beside it". The macro that does it is `FRG_REQUIRE_GPU_SUPPORT(condition, reason)`, in
`frg/tests/GpuSupport.hpp`: unless the condition holds, the test is recorded as skipped, with the reason, and returns.

A skip is not a pass, and the summary counts the two apart. Lesson 48's tests, run on this GPU with `imageCubeArray`
taken away (Step 5 shows how):

@terminal renders/skip.out 1-3

Lesson 48 has 19 tests: 18 ran and passed, and the cube array test was skipped. Its line says that it checked nothing
here, and why. This lesson is about the two ways of getting a skip wrong:

- A test that **does not ask** fails on a GPU that lacks what it needs, which is not a bug. Or it passes there,
  checking nothing and saying it checked.
- A test that **asks the wrong question** skips where it could have run, and the bug it was written for goes through.

## Step 2 · What the GPU has, and what the device was made with {background}

A feature can be asked about twice, and the two answers differ. What the GPU has is asked of the physical device,
`vkGetPhysicalDeviceFeatures`, before any device exists. What a device was made with is what its creation turned on.
FRG keeps that in `Device::EnabledFeatures()`, and turns a feature on only when asked, as Lesson 26, Step 21's
`DeviceBuilder::SetImageCubeArray` and `SetSamplerAnisotropy` do.

This machine's GPU is lavapipe, Mesa's software GPU, `llvmpipe (LLVM 21.1.7, 256 bits)`; no hardware GPU was measured
for this lesson. A plain Vulkan program (`renders/measure52.cpp`, built and run by `renders/make.py`) asks it:

@terminal renders/make.out 1-12

The validation layer that ran is 1.4.357 (line 2); the GPU is a Vulkan 1.4 device (line 3) and has `imageCubeArray` and
`samplerAnisotropy` (line 5). Then a device made without `imageCubeArray` is asked for a `CUBE_ARRAY` view, a view
that treats several cubes as one array (Lesson 26, Step 7). The layer names the rule,
VUID-VkImageViewCreateInfo-viewType-01004 (lines 11 and 12): "If the imageCubeArray feature is not enabled, viewType
must not be VK_IMAGE_VIEW_TYPE_CUBE_ARRAY".

The call still returned 0, `VK_SUCCESS`. The layer hands each report to the program's messenger callback ([Lesson
10](lesson:10#step-24), Step 24), and the callback's answer decides: `VK_FALSE` lets the call go on to the driver;
`VK_TRUE` stops it in the layer. The measuring program's callback answers `VK_FALSE`, so the driver made the view.
The tests' callback answers `VK_TRUE` (`frg/tests/GpuDevice.hpp`). The same view, answered that way:

@terminal renders/make.out 77-78

-1000011001 is `VK_ERROR_VALIDATION_FAILED_EXT`: the call never reached the driver.

@figure two_questions

So a test of code that uses a feature asks the GPU, and skips without it; with it, it makes a device that turns it on.
And the code under test must ask the device it was given, not the GPU: a device made without a feature cannot use it.

## Step 3 · The optional part of a required format {background}

Lesson 50, Step 4 showed the formats every device must have, each with the features Vulkan requires of it. Some
features are left out on purpose. In the Vulkan specification (1.4.357; read there, not run here), in its "Mandatory
Format Support: 32-bit Components" table, `VK_FORMAT_R32G32B32A32_SFLOAT` must be sampled, but need not be filtered:
its `SAMPLED_IMAGE_FILTER_LINEAR` column is empty. In the 16-bit table, `VK_FORMAT_R16G16B16A16_SFLOAT` must be both.
This GPU filters both: lines 6 and 7 above. Bit 12, `0x1000`, is `SAMPLED_IMAGE_FILTER_LINEAR`, and `0x...dd83` has it.

So an HDR texture, high dynamic range, whose colours are floating-point numbers that may go beyond 0 to 1, has a choice
on each device: 32-bit floats, which keep every bit, where they can be filtered; 16-bit floats, whose filtering is
promised, where not. A test of that choice is two tests, one for each kind of device.

## Step 4 · The limits, and what they promise {background}

A limit is a number the device reports, and the specification sets the smallest value it may have. A 2D texture of
`R8G8B8A8_UNORM` can be up to 16384 by 16384 here, with 15 mip levels (line 8): the limits of one kind of image, which
`QueryImageLimits` ([Lesson 50](lesson:50#step-10), Step 10) asks for. Another device may be smaller. The Vulkan SDK's
minimum-requirements profile (`VP_LUNARG_minimum_requirements.json`, SDK 1.4.357) gives the floors:
`maxImageDimension2D` at least 4096, and 8192 on a Vulkan 1.4 device.

So a test of code that fits a texture to the device must not assume 16384. It asks the device for its own number, and
asks for more than that. A test that asks for a fixed 20000 by 20000 tests nothing on a GPU whose limit is 32768.

## Step 5 · A smaller GPU, pretended {background}

This GPU has everything this lesson asks about, so a test's skip, and a bug only a smaller GPU shows, would never run
here. The course ships a
{{pretend device|pretend-device|pretend device,pretend devices|This GPU, seen through a Vulkan layer that answers the device's questions with less than it has: fewer features, a format feature taken away, a smaller limit. It runs a test's path for a device that lacks something, on one that has it.}}
for that: a small Vulkan layer, `VK_LAYER_FRG_pretend`, in `tools/pretend-layer`. A layer ([Lesson 05](lesson:5#step-3),
Step 3) is code the loader puts between the program and the driver; it sees every call. This one changes the answers to
the device questions. The environment variable `FRG_PRETEND` says what to take away, for example
`no-feature=imageCubeArray;max-image-2d=4096`. The judge's smaller GPU:

@terminal renders/make.out 14-25

The 2D limit is 4096, with 13 levels; `imageCubeArray` is false; `R32G32B32A32_SFLOAT` has lost bit 12 (`0x...cd83`). A
device that turns `imageCubeArray` on is refused with -8, `VK_ERROR_FEATURE_NOT_PRESENT`, as a real GPU without it would
refuse it. The device also says Vulkan 1.3 (`the device's apiVersion 1.3.0`), on purpose.

@details Deeper: why the smaller GPU says Vulkan 1.3
Vulkan 1.4 requires `imageCubeArray`, `samplerAnisotropy` and a 2D limit of at least 8192 (the same SDK profile);
Vulkan 1.3 requires none of the three. So whenever `FRG_PRETEND` takes anything away, the pretend layer says the device
is a 1.3 device, which may lack them, and FRG accepts a 1.3 device (its floor, `kApiFloor` in
`Devices/ApiVersion.hpp`). The judge never pretends a smaller `maxSamplerAnisotropy`: the Vulkan specification's limits
table (1.4.357; read there, not run here) makes 16 the least that a device which supports `samplerAnisotropy` may
report, and 1 the least for one that does not. The pretend layer has no setting for that limit.
@end

Each [[layer]] sees what the one below it says, so their order decides which device the validation layer checks against.

@figure layers

With `R16G16B16A16_UNORM`'s sampling taken away, the same sampled image twice:

@terminal renders/make.out 40-52

@terminal renders/make.out 54-65

With the validation layer above the pretend one (the first run), it sees the pretend device, and reports the image
(`validation: VUID-VkImageCreateInfo-imageCreateMaxMipLevels-02251`, then `1 validation error(s)`). With the pretend
layer on top, the validation layer sees the real GPU, and reports nothing about the image (`0 validation error(s)` on
the sampled image's line). Both runs return 0: the messenger is Step 2's first one, which lets a reported call
through. The judge puts the validation layer first.

@details Deeper: the rule the first run breaks, and the real tool
02251 says an image's creation limits must not be undefined. The specification measures an image against the device's
answer to `vkGetPhysicalDeviceImageFormatProperties2` for that kind of image, and the pretend layer answers that
question with `VK_ERROR_FORMAT_NOT_SUPPORTED` for any usage that needs a feature it took away (read in
`PretendLayer.cpp`). After that error the image's creation limits are undefined, and 02251 is named after the first of
them, the mip levels. What the layer reports on a real GPU without the feature was not run: there is no such GPU on
this machine. The real tool for this job is the Khronos Profiles layer, `VK_LAYER_KHRONOS_profiles`, in the Vulkan
SDK, which reads a whole device description from a file; the course's own layer is built from source by the judge, so
it needs nothing installed.
@end

## Step 6 · The test matrix, and the judge {background}

One run on one GPU checks one column of a
{{test matrix|test-matrix|test matrix|The tests down one side and the devices they run on across the other, with what each test must do on each device: pass, or be skipped. A bug that only one kind of device shows is caught only in its column.}}:
the tests down one side, the devices across the top, and in each cell what the test must do there.

@figure matrix

`JudgeTests.bat` runs that matrix. It builds your tests once against the correct `PlanTexture` and once against each of
seven planted bugs. It runs every build in three worlds: this GPU as it is, the smaller GPU above, and a GPU without
`samplerAnisotropy`. In each world it first asks the device, with plain Vulkan, what each test needs (the lesson's
`judge.txt` says which test needs what), so it knows which tests must skip there.

Your tests pass the judge when, on the correct code, each passes or skips exactly as that world's device calls for, and
every planted bug makes at least one test fail somewhere. Bugs 02 and 05 are caught only on the smaller GPU (the
figure's last row, measured with this lesson's reference tests: `renders/matrix.out`): code written on a GPU with 32-bit
filtering and a 16384 limit, which never asked, is right there and wrong elsewhere.

# Part 2 · Where the code goes

## Step 7 · Your file, the tools of a test, and the judge as shipped {background}

Everything is in `testing\52-ask-before-you-test\`:

| File | What it is |
|---|---|
| `subject\PlanTexture.hpp` and `.cpp` | `PlanTexture(device, request)`, the function under test. Given; you do not change it. Its header's promises are what your tests check |
| `MyTests.cpp` | yours: eight tests, each with its title, why it matters, a hint, and an empty body |
| `judge.txt` | the worlds, what each test needs, and the bugs |
| `planted\` | the bugs. Read them after the judge has named them: your tests are meant to find them |

`MyTests.cpp` starts with `using namespace` lines for `FRG::Core`, `FRG::Devices`, `FRG::Resources`, `FRG::Formats`,
and `using namespace Subject;` for the code under test. Keep every title: the judge finds the tests by them.

`PlanTexture.hpp` declares two types. A `TextureRequest` is what a material asks for:

- `width` and `height`;
- `cubes`: 0 for a 2D texture, 1 for a cube map, 2 or more for a cube array of that many cubes;
- `hdr`: floating-point texels (Step 3);
- `srgb`: 8-bit texels that hold sRGB-encoded colour ([Lesson 46](lesson:46#step-1), Step 1);
- `anisotropy`: the anisotropic filtering asked for, where 1 is none (Step 11).

`{1000u, 600u}` fills in the width and height and leaves the rest as they start: a 2D, 8-bit texture, no anisotropy.
A `TexturePlan` is what `PlanTexture` returns inside a `Result`: `image`, the `ImageDesc` ([Lesson
26](lesson:26#step-16), Step 16) of the image to make, and `anisotropy`, for its sampler.

This is the course's first lesson in which you write tests. A test is `FRG_TEST(title, why, hint) { ... }`
(`frg/tests/TestSupport.hpp`): the body runs, and when it fails, TestEngine prints the why and the hint under it. The
judge does not: it prints only the lines of the failure, so read the hint in `MyTests.cpp`. Inside, a GPU test uses
these, one each:

- `CHECK(condition)` records a failure when the condition is false, prints the condition and the values it compared,
  and goes on.
- `CHECK_MESSAGE(condition, message)` does the same, and prints the message too. The message is built with `<<`, as
  for `std::cout`.
- `REQUIRE_MESSAGE(condition, message)` is a `CHECK_MESSAGE` that ends the test where it fails: for a value the rest of
  the test cannot do without.
- `FRG_REQUIRE_GPU()` is the first line of every GPU test: with no GPU at all, the test is skipped.
- `FRG::Test::ValidationWatch watch` counts the validation errors from where it is made, and
  `FRG_CHECK_NO_VALIDATION_ERRORS(watch)`, the last line, fails the test if there were any.
- `FRG::Test::MakeKit()` (`frg/tests/GpuKit.hpp`) makes a kit, held by a `std::unique_ptr`: an instance and a device
  in `kit->gpu`, an allocator in `*kit->allocator`, and a command pool. It turns on no feature, unless you hand it a
  function that does (Step 10).

Two demonstration tests, added to the shipped `MyTests.cpp` and judged (`renders/judged.out`, "demo"):

```
FRG_TEST("Demo: what CHECK, CHECK_MESSAGE and REQUIRE_MESSAGE print",
         "A demonstration for Lesson 52, Step 7, not one of the lesson's tests.",
         "Read what the judge says about each line.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        Result<TexturePlan> plan = PlanTexture(kit->gpu.device, {1000u, 600u});
        REQUIRE_MESSAGE(plan, "1000 x 600: no plan");
        CHECK(plan->image.mipLevels == 10u);
        CHECK(plan->image.mipLevels == 11u);
        CHECK_MESSAGE(plan->image.mipLevels == 11u, "1000 x 600 has " << plan->image.mipLevels << " mip levels");
        Result<TexturePlan> none = PlanTexture(kit->gpu.device, {0u, 600u});
        REQUIRE_MESSAGE(none, "0 x 600: no plan: " << none.GetError().Detail());
        CHECK(plan->image.mipLevels == 12u);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Demo: what a skip prints",
         "A demonstration for Lesson 52, Step 7, not one of the lesson's tests.",
         "Read what the judge says about it.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(false, "a demonstration: this test always skips");
}
```

@terminal renders/judged.out 18-31

The first `CHECK` held and printed nothing. Each failure prints its condition and `got:` with the values; the
`CHECK_MESSAGE` adds its message. The second `REQUIRE_MESSAGE` failed and ended the test, so the last `CHECK`, which
would have failed, printed nothing: no line of the test after a failed `REQUIRE_MESSAGE` runs. A `Result` ([Lesson
10](lesson:10)) prints as `an error:` and its detail. The block `{ ... }` ends the kit's life before the watch is read,
so an error reported when the device is destroyed is counted too.

The judge objected to the skip: `judge.txt` gives that title no "needs" line, so the judge expects it to run. And a
test that fails on the correct code fails on every bug too: the judge's last part named the first demo as the catcher
of all seven, and still said "Not yet: 11 problem(s)". Your file has no demos: they were added to a copy of the
shipped file for this run.

`PlanTexture` calls your framework (Lessons 10, 26 and 50), so the judge runs only once `TestEngine.bat 51` has passed.
As shipped, every test is empty, so every test passes everywhere. From the course folder:

```
JudgeTests.bat 52
```

@terminal sim/step-0.txt 4-60

An empty test passes on the bugs too, so none is caught. And the four tests that need something passed five times in
worlds where they had nothing to check: five problems.

# Part 3 · Write the tests

## Step 8 · Tests that run everywhere {think sim=8}

The first two tests. "PlanTexture fits a texture too large for the device, and keeps its shape" checks the header's
promise for a size the device cannot make: halved, width and height together, until it fits the largest image of that
kind, and the full mip chain of the size that fits. "Every plan PlanTexture makes is an image the device can make" asks
the device itself, through `Image::Create` ([Lesson 26](lesson:26#step-19), Step 19). `kit` is a kit from
`FRG::Test::MakeKit()`; `QueryImageLimits` gives a `Result<ImageLimits>`, and `->` reads its value:

```
ImageDesc ofPlan;                                  // 2D, R8G8B8A8_UNORM, extent 0 x 0: the extent is not asked about
ofPlan.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
VkExtent3D most = QueryImageLimits(kit->gpu.device.PhysicalHandle(), ofPlan)->maxExtent;   // 16384 x 16384 x 1
Result<TexturePlan> wide = PlanTexture(kit->gpu.device, {4u * most.width, 2u * most.height});
    // wide: 16384 x 8192, 15 mip levels: 65536 x 32768 halved twice
Result<TexturePlan> tall = PlanTexture(kit->gpu.device, {most.width, 4u * most.height});
    // tall: 4096 x 16384, 15 mip levels
Result<TexturePlan> thin = PlanTexture(kit->gpu.device, {3u * most.width, 7u});
    // thin: 12288 x 1, 14 mip levels: 49152 x 7 halved twice, and 7 / 4 rounded down
Result<Image> image = Image::Create(kit->gpu.device, *kit->allocator, thin->image);   // made
```

`ofPlan`'s usage is the one the header gives every plan, so `most` is the limit of the kind of image a plan is.
`MipLevelCount` ([Lesson 26](lesson:26#step-12), Step 12) counts a full chain: 15 for 16384, 14 for 12288.

**The contract.** Both tests run in every world: `judge.txt` gives them no "needs" line. The first fails unless each
plan exists, fits `most`, keeps width : height exactly, and has the full chain of its own size; the second unless the
plan of each kind of request its hint names (8-bit, sRGB, HDR, a cube, an odd size) is an image the device makes.

Four bugs show here. A bug's plan that cannot be made comes back as `NotSupported`, because `PlanTexture` checks its
plan with `CheckImageSupport` (Lesson 50, Step 11) before returning it:

| Version | `wide` | `tall` | `thin` |
|---|---|---|---|
| correct | 16384 x 8192, 15 levels | 4096 x 16384, 15 levels | 12288 x 1, 14 levels |
| bug 03, fits the width only | the same | `NotSupported`: the height 65536, and mipLevels 17 | the same |
| bug 04, the chain of the size asked | `NotSupported`: mipLevels 17 | `NotSupported`: mipLevels 17 | `NotSupported`: mipLevels 16 |
| bug 07, halves once | `NotSupported`: the width 32768, and mipLevels 16 | `NotSupported`: the height 32768, and mipLevels 16 | `NotSupported`: the width 24576 |
| bug 05, fits to 16384 | the same | the same | the same |

Bug 05 is right on this GPU, whose limit is 16384. On the smaller GPU, whose limit is 4096, `most` is 4096, `wide` asks
for 16384 x 8192, and bug 05 keeps it: the first test fails at its plan, "3 reasons" (`renders/matrix.out`).

For the second test, on this GPU: `{1000u, 600u}`, the same with `srgb`, 512 x 512 with `hdr`, 256 x 256 with
`cubes = 1`, and `thin` each give a plan, and `Image::Create` makes each plan's image with no validation error.

@byhand
Q: A first test that asks only for `wide`. Does it catch bug 03?
A: No. Bug 03 halves both sides while the width is too wide, and `wide` is then 16384 x 8192, the correct plan. Only `tall`, too tall but not too wide, shows it.
Q: A first test that steps past a missing plan (`if (!plan) continue;`). Which of bugs 03, 04, 05 and 07 does it catch on this GPU?
A: None. In the table, every plan a bug does return is the correct one; each bug shows only as a missing plan. The test must require the plan.
Q: A first test that asks for a fixed 20000 x 20000. Which bug goes through?
A: Bug 03: 20000 x 20000 is too wide as well as too tall, so halving while too wide fixes both. Measured (`renders/judged.out`, "fixed"): bug 03 NOT CAUGHT. Bug 04 is still caught here, by the mip check: halved once to 10000 x 10000, its plan keeps 15 levels where 14 is the chain.
Q: The shape compared in 32-bit products, `got.width * h == got.height * w`, on a GPU whose limit is 65536. What are the two products for `wide`?
A: Both 0. 65536 x 131072 and 32768 x 262144 are 2^33, and 32 bits keep the remainder after 2^32. A plan of the wrong shape, 65536 x 16384, gives 0 == 0 too. `uint64_t(a) * b` multiplies in 64 bits (`a * b` of two `uint32_t` is 32 bits, however large the answer). In `uint64_t` the right plan's two products are both 8589934592; the wrong plan's are 8589934592 and 4294967296, which differ.

**Also required.** Each message names the size asked for, and the plan's error detail when there is no plan. A test
reads a `Result`'s error only when there is one.

**Write** the first two tests in `MyTests.cpp`.

@details Need a reminder? A loop over a few pairs
`for (const auto& [count, size] : {std::pair{2u, 64u}, std::pair{3u, 16u}})` walks a list written in place, an
`std::initializer_list` (header `<initializer_list>`), naming each pair's halves `count` and `size`. The pairs are
`std::pair`s (header `<utility>`).
@end

@nudge
Both tests need `most`, and both need a plan or a stop. Which two small functions, above the tests in an unnamed
namespace, would keep each test short?

@nudge
Where does a bug show in the table: in a plan that comes back wrong, or in a plan that does not come back? Which tool
stops the test there, naming the request?

@mine

@seen The 5 problems are not this step's tests: they are the four tests of Steps 9 to 11 that need something, still
empty, passing in worlds where they should have skipped (Step 7).

## Step 9 · A format feature, both ways {think sim=9}

The two tests of the floating-point format. "PlanTexture picks 32-bit floats where the device can filter them" and
"PlanTexture takes 16-bit floats where 32-bit ones cannot be filtered" plan the same HDR texture, and each runs only on
the kind of device its answer is right for. `QueryFormatFeatures` ([Lesson 50](lesson:50#step-8), Step 8) gives a
format's features; `optimal` is the 64-bit set for optimal tiling, which textures use:

```
FormatFeatures r32 = QueryFormatFeatures(kit->gpu.device.PhysicalHandle(), VK_FORMAT_R32G32B32A32_SFLOAT);
    // r32.optimal 0x40018000dd83: SAMPLED_IMAGE and SAMPLED_IMAGE_FILTER_LINEAR both in it
TextureRequest sky{1024u, 1024u};
sky.hdr = true;
Result<TexturePlan> plan = PlanTexture(kit->gpu.device, sky);   // plan->image.format VK_FORMAT_R32G32B32A32_SFLOAT
```

A format's features belong to the GPU: no device turns them on, so there is one question here, not Step 2's two. Under
the pretend layer the answer is the pretend GPU's.

**The contract.** The 32-bit test runs only where the GPU's optimal set has both `SAMPLED_IMAGE` and
`SAMPLED_IMAGE_FILTER_LINEAR` for `R32G32B32A32_SFLOAT`, and expects that format; the 16-bit test runs only where it
lacks them, and expects `R16G16B16A16_SFLOAT`.

That is the question `PlanTexture.cpp` asks, and the one `judge.txt` names ("filters VK_FORMAT_R32G32B32A32_SFLOAT").
Further cases, from `renders/make.out` (lines 6, 19 and 32) and `renders/matrix.out`:

| World | `r32.optimal` | The correct plan | Bug 02, R32 for every HDR texture |
|---|---|---|---|
| this GPU | `0x40018000dd83` | `R32G32B32A32_SFLOAT` | the same |
| the smaller GPU | `0x40018000cd83`: no `FILTER_LINEAR` | `R16G16B16A16_SFLOAT` | `R32G32B32A32_SFLOAT`: the 16-bit test fails, `got: 109 == 97` |
| without anisotropic filtering | `0x40018000dd83` | `R32G32B32A32_SFLOAT` | the same |

`got:` shows a format as its number: 109 is `VK_FORMAT_R32G32B32A32_SFLOAT`, 97 `VK_FORMAT_R16G16B16A16_SFLOAT`.

@byhand
Q: In which of the judge's worlds does the 16-bit test run?
A: Only on the smaller GPU, the one world whose `R32G32B32A32_SFLOAT` lacks `FILTER_LINEAR`. It is the only test that can catch bug 02.
Q: `0x40018000dd83` and `0x40018000cd83`: which bit differs, and is `SAMPLED_IMAGE` (bit 0) still there?
A: `0x1000`, bit 12, `SAMPLED_IMAGE_FILTER_LINEAR`. Bit 0 is in both: the smaller GPU can still sample the format, without filtering.
Q: The question asked as "has either bit": `(set & both) != 0`. What does the judge say?
A: On the smaller GPU, `SAMPLED_IMAGE` alone answers yes: the 32-bit test runs there and fails on the correct code (`got: 97 == 109`), and the 16-bit test is skipped where it should run. Two problems, and bug 02 NOT CAUGHT (`renders/judged.out`, "either").
Q: One test with an `if`, checking R32 where the GPU filters and R16 where not. Why not?
A: It runs everywhere and passes everywhere, and never says which branch it checked. Two tests are each run or skipped as a whole, and the judge holds each to its own world.

**Also required.** Each skip's reason says what is missing, such as "this GPU cannot filter R32G32B32A32_SFLOAT": the
judge prints it beside the skip, and does not compare the words.

**Write** the two tests.

@nudge
Both tests ask the same question, one each way. Where should the question live so that the two can never ask it
differently?

@nudge
`FRG_REQUIRE_GPU_SUPPORT` needs the question's answer, and the answer needs a physical device. Where in the test is
the first point at which you have one?

@mine

@seen The 2 problems left are Steps 10 and 11's empty tests: the cube array test passing on the smaller GPU, and the
anisotropy limit test on the GPU without anisotropic filtering.

## Step 10 · Supported, and enabled {think sim=10}

The two cube array tests, Step 2's two questions in code. "PlanTexture makes a cube array on a device with
imageCubeArray" needs the feature. "PlanTexture refuses a cube array on a device made without imageCubeArray" needs
nothing: every GPU can make a device without a feature. `kit` is a plain kit, and `cubeKit` one made by
`FRG::Test::MakeKit` with a function that calls `SetImageCubeArray(true)` ([Lesson 26](lesson:26#step-21), Step 21):

```
VkPhysicalDeviceFeatures gpuHas{};
vkGetPhysicalDeviceFeatures(kit->gpu.device.PhysicalHandle(), &gpuHas);   // imageCubeArray VK_TRUE: the GPU has it
bool made = kit->gpu.device.EnabledFeatures().imageCubeArray;          // false: kit's device was made without it
TextureRequest pair{128u, 128u};
pair.cubes = 2u;
Result<TexturePlan> refused = PlanTexture(kit->gpu.device, pair);
    // NotSupported: "a cube array needs the imageCubeArray feature, and this device was created without it"
Result<TexturePlan> plan = PlanTexture(cubeKit->gpu.device, pair);   // VK_IMAGE_VIEW_TYPE_CUBE_ARRAY, 12 layers
Result<Image> image = Image::Create(cubeKit->gpu.device, *cubeKit->allocator, plan->image);   // made
```

Two cubes are 12 [[layers]], six faces a cube. A test reads a `Result`'s error with `GetError()`, and its `Code()` and
`Detail()`, only after checking there is one.

**The contract.** The first test skips unless the GPU has `imageCubeArray`, and then expects two cubes planned as a
`CUBE_ARRAY` of 12 [[layers]] on a device made with it, and the image made. The second, on a plain kit in every world,
expects `NotSupported` with `imageCubeArray` in the detail.

Further cases (`renders/make.out`, `renders/matrix.out`, `renders/judged.out`):

| Case | Result |
|---|---|
| bug 01, which asks the GPU, on `kit` | two cubes planned: `CUBE_ARRAY`, 12 [[layers]]. The second test fails, "two cubes were planned ..." |
| bug 01 on the smaller GPU | refused: the GPU lacks the feature too, so both questions answer no. Not caught there |
| `MakeKit` with `SetImageCubeArray(true)` on the smaller GPU | no kit: your `Device::Create` refuses it ([Lesson 23](lesson:23#step-10), Step 10), `got: an error: llvmpipe (LLVM 21.1.7, 256 bits) lacks: imageCubeArray`, and the test fails |
| one cube (`cubes = 1`) on `kit` | a `CUBE` view of 6 [[layers]]: no feature needed |

@byhand
Q: The first test makes `cubeKit` first, then asks the GPU through it, then skips. What does the judge say on the smaller GPU?
A: FAILED, not skipped: "your device could not be created, so this test cannot run: llvmpipe (LLVM 21.1.7, 256 bits) lacks: imageCubeArray". The test never reached its question (`renders/judged.out`, "order"). Ask first, through a plain kit.
Q: The first test asks `kit->gpu.device.EnabledFeatures().imageCubeArray` instead of the GPU. Where does it run?
A: Nowhere: a plain kit's device is made without the feature on every GPU, so it is skipped in all three worlds. The judge objects twice ("on a device that has what it needs: here it checks nothing") and notes that it "ran in no world" (`renders/judged.out`, "enabled"). Fixit 52a is that mistake, with anisotropy.
Q: In which worlds does the second test catch bug 01?
A: This GPU and the one without anisotropic filtering, which both have `imageCubeArray`. On the smaller GPU bug 01 also refuses (`renders/matrix.out`).

**Write** the two tests.

@details Need a reminder? A function written in place
`[](DeviceBuilder& b) { b.SetImageCubeArray(true); }` is a lambda: a function with no name, written where it is passed.
`MakeKit` takes one as its first argument and calls it with its `DeviceBuilder` before it builds the device.
@end

@nudge
The kit with the feature cannot be made on a GPU without it. What must the test know before it makes that kit, and
which kit can tell it?

@nudge
The second test checks three things about one refusal. Which of them may it read when `PlanTexture` wrongly returned a
plan?

@mine

@seen The 1 problem left is Step 11's empty anisotropy limit test, passing on the GPU without anisotropic filtering.

## Step 11 · Anisotropy: a feature and a limit {quick sim=11}

Step 10's two tests again, for `samplerAnisotropy`, with a limit on top: the plan's anisotropy is never more than the
device's `maxSamplerAnisotropy`, which `Properties().limits` holds ([Lesson 10](lesson:10#step-28), Step 28). `kit` is
Step 10's plain kit, and `anisoKit` is made with `SetSamplerAnisotropy(true)`:

```
float most = anisoKit->gpu.device.Properties().limits.maxSamplerAnisotropy;   // 16
TextureRequest grass{1024u, 1024u};
grass.anisotropy = 4.0f * most;
Result<TexturePlan> plan = PlanTexture(anisoKit->gpu.device, grass);   // plan->anisotropy 16: the limit
Result<TexturePlan> none = PlanTexture(kit->gpu.device, grass);        // none->anisotropy 1: kit was made without it
SamplerDesc fromPlan;
fromPlan.maxAnisotropy = plan->anisotropy;
Result<Sampler> sampler = Sampler::Create(anisoKit->gpu.device, fromPlan);   // made
```

**The contract.** "PlanTexture keeps anisotropy within the device's limit" skips unless the GPU has `samplerAnisotropy`,
and then expects exactly the device's limit for a request above it. "PlanTexture turns anisotropy off on a device made
without samplerAnisotropy" expects 1 on a plain kit in every world. Each makes a sampler from its plan with
`Sampler::Create` ([Lesson 26](lesson:26#step-24), Step 24).

Bug 06 keeps the request on any device: on `kit`, 8 asked gives 8, and the second test fails in all three worlds
(`renders/matrix.out`). Its sampler fails too: validation layer 1.4.357 reports
VUID-VkSamplerCreateInfo-anisotropyEnable-01070, "If the samplerAnisotropy feature is not enabled, anisotropyEnable
must be VK_FALSE", the tests' messenger stops the call, and the watch counts the error.

Every world here reports 16 (`renders/make.out` lines 4, 17 and 30), so a test that expects 16, not the device's own
number, passes here; on a GPU that reports more it fails on the correct code. Nothing here runs that: it is checked
only by reading.

**Write** the two tests.

@mine

@seen

# Run the judge

## Step 12 · Run the judge {quick}

```
JudgeTests.bat 52
```

@tests
PlanTexture fits a texture too large for the device, and keeps its shape | runs everywhere; bugs 03, 04, 05, 07
Every plan PlanTexture makes is an image the device can make | runs everywhere; the device's own answer; bugs 04, 05, 07
PlanTexture picks 32-bit floats where the device can filter them | needs the filtering
PlanTexture takes 16-bit floats where 32-bit ones cannot be filtered | needs it missing; bug 02
PlanTexture makes a cube array on a device with imageCubeArray | needs the feature
PlanTexture refuses a cube array on a device made without imageCubeArray | runs everywhere; bug 01
PlanTexture keeps anisotropy within the device's limit | needs the feature
PlanTexture turns anisotropy off on a device made without samplerAnisotropy | runs everywhere; bug 06

The bugs in the last column are every bug the test fails on, in any world (`renders/matrix.out`). The judge names only
the first test that catches each bug.

**Done when** the judge says PASS. On your own GPU the first world is that GPU, so which tests skip there may differ
from the course's: the judge asks your device, as it asks the pretend ones. If a test ran in no world at all, the judge
says so: that test is unchecked on your machine.

@box At work
A larger test suite meets the same question: a test that needs what a device lacks must say so, not pass, and no one
device runs every test, so the suite runs on several. Where the other devices are not at hand, they can be pretended:
this course does it with `FRG_PRETEND`, and the Vulkan SDK's Khronos Profiles layer (Step 5's Deeper box) does it from a
device description file. A test that skips everywhere you run it is checked nowhere.
@end

# Going deeper

@details Why the judge asks each world with plain Vulkan
The judge decides which tests must skip by asking the device itself, not your framework and not your tests: a bug in
your framework or a wrong question in your test cannot then make the judge expect the wrong thing.
@end

# Where this shows up next

- [Lesson 53](lesson:53) is about checking results: reading back, exact or within a tolerance, and when a tolerance
  hides a bug.
- [Lesson 54](lesson:54) sweeps a test over formats, sizes, layers and levels, the matrix grown large.
