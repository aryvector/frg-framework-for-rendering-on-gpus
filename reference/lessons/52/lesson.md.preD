lesson: 52
title: Testing: ask before you test
emoji: 🧪
kind: Testing
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then four steps of tests, each judged.

# Warm-up

One fixit from Lesson 51, about ten minutes. A colleague's mip chain layout puts the last level in the wrong place.
Before you open a hint, write down how many bytes a BC1 level of 2 by 2 takes, and of 1 by 1.

@fixit 51a

# Before you start

@outcome
Tests that ask the device before they test: a test that needs a feature, a format feature or a limit asks for it, and
is skipped, with its reason, where the device lacks it; a test that needs nothing runs everywhere. In this lesson you
write tests, not framework code: eight tests of `PlanTexture`, a small function given to you that fits a texture to the
device. Measured on the course's GPU: what it has, what a smaller GPU would lack, and what Vulkan says when a test does
not ask. Then a judge runs your tests on the correct `PlanTexture` and on seven planted bugs, on this GPU and on two
pretend smaller ones, and says what they missed.

**Time:** about two hours: ten minutes of warm-up, thirty of reading with measurements, then four steps of tests, each
judged.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One test, three endings {background}

A test that needs something of the GPU can end three ways. It **passes**: the GPU had what it needed, and the code
did the right thing. It **fails**: the GPU had what it needed, and something was wrong, in the code or in the test. Or
it is **skipped**: the GPU lacks what the test needs, so there is nothing to check here. The course's tests have been
skipping since Lesson 10, on a machine with no GPU at all, and since Lesson 23 on a GPU without what one test
needs: Lesson 23, Step 16 says so, "on a GPU without what a test needs, it is skipped, and the reason is printed beside
it". The macro that does it is `FRG_REQUIRE_GPU_SUPPORT(condition, reason)`, in `frg/tests/GpuSupport.hpp`: unless the
condition holds, the test is recorded as skipped, with the reason, and returns.

@figure outcomes

A skip is not a pass. The summary counts the two apart. Lesson 48's tests, run on this GPU with `imageCubeArray`
taken away (Step 5 shows how):

@terminal renders/skip.out 1-3

Lesson 48 has 16 tests: 15 ran and passed, and one, the cube array test, was skipped; the line says plainly that it
checked nothing here, and why. The two mistakes this lesson is about are the opposite ways of getting it wrong:

- A test that **does not ask** fails on a GPU that lacks what it needs: a failure that is not a bug, on every
  machine without that feature. Or worse, it passes on one that lacks it, checking nothing and saying it checked.
- A test that **asks the wrong question** skips where it could have run, and a bug it was written for goes through.

## Step 2 · What the GPU has, and what the device was made with {background}

There are two questions about a feature, and they have different answers. What the GPU has is asked of the physical
device, `vkGetPhysicalDeviceFeatures`, before any device exists. What a device was made with is what its creation turned
on: FRG keeps it, `Device::EnabledFeatures()`, and turns a feature on only when asked, as Lesson 26, Step 21's
`DeviceBuilder::SetImageCubeArray` and `SetSamplerAnisotropy` do. On the course's GPU, with plain Vulkan:

@terminal renders/make.out 1-12

The validation layer that ran is 1.4.357 (line 2), and the GPU says Vulkan 1.4 (line 3). The GPU has `imageCubeArray`
and `samplerAnisotropy` (line 5). A device made without `imageCubeArray`, asked for a `CUBE_ARRAY` view anyway: the
validation layer named the rule, VUID-VkImageViewCreateInfo-viewType-01004 (lines 11 and 12): "If the imageCubeArray feature is not enabled, viewType must not be VK_IMAGE_VIEW_TYPE_CUBE_ARRAY", as
Lesson 26, Step 7 said. The call still returned 0, `VK_SUCCESS`: this program's messenger returns `VK_FALSE`, which lets
a reported call go on to the driver, and the driver made the view. The tests' messenger returns `VK_TRUE`
(`frg/tests/GpuDevice.hpp`), and then the layer stops the call. The same view, with the messenger answering that way:

@terminal renders/make.out 77-78

-1000011001 is `VK_ERROR_VALIDATION_FAILED_EXT`: the call never reached the driver. Enabled, not supported.

@figure two_questions

So a test of code that uses a feature asks the GPU, and skips without it; with it, it makes a device that turns it on.
And the code itself must ask the device it was given, not the GPU: a device made without the feature cannot use it,
however capable the GPU.

## Step 3 · The optional part of a required format {background}

Lesson 50, Step 4 showed what every device must have: a table of formats, each with the features Vulkan requires of
it. Some features are left out, on purpose. In the specification's "Mandatory Format Support: 32-bit Components" table,
`VK_FORMAT_R32G32B32A32_SFLOAT` is required to be sampled, but not filtered: its `SAMPLED_IMAGE_FILTER_LINEAR` column is
empty. In the 16-bit table, `VK_FORMAT_R16G16B16A16_SFLOAT` is required to be both. On the course's GPU both are
filtered (lines 6 and 7 above: bit 12, `0x1000`, is `SAMPLED_IMAGE_FILTER_LINEAR`, and `0x...dd83` has it).

So a texture of floating-point colour has a choice to make on each device: 32-bit floats, which keep every bit, where
they can be filtered; 16-bit floats, whose filtering is guaranteed, where not. A test of that choice is really two
tests, one for each kind of device: one that needs the filtering, and one that needs it to be missing.

## Step 4 · The limits, and what they promise {background}

A limit is a number the device reports, with a smallest value the specification allows. On the course's GPU, a 2D
texture of `R8G8B8A8_UNORM` can be up to 16384 by 16384, with 15 mip levels (line 8): the limits of one kind of image,
as Lesson 50, Step 5 calls them, and `QueryImageLimits` (Lesson 50, Step 10) asks the same question for any kind of image. The specification's table of required limits says how
small another device's can be: `maxImageDimension2D` at least 4096 (8192 on a Vulkan 1.4 device), and `maxSamplerAnisotropy` at least 16 on a device
with `samplerAnisotropy`, and 1 without it.

A test of code that fits a texture to the device must not assume 16384: it asks for the device's own number and asks
for more than that. Then the same test means the same thing on every device. A test that asks for a fixed 20000 by
20000 tests nothing on a GPU whose limit is 32768.

## Step 5 · A smaller GPU, pretended {background}

The course's GPU has everything this lesson asks about, so a test's skip path, and a bug that only a smaller GPU shows,
would never run here. The course ships a {{pretend device|pretend-device|pretend device,pretend devices|This GPU, seen through a Vulkan layer that answers the device's questions with less than it has: fewer features, a format feature taken away, a smaller limit. It runs a test's path for a device that lacks something, on one that has it.}}
for that: a small Vulkan layer, `VK_LAYER_FRG_pretend`, in `tools/pretend-layer`. A layer (Lesson 05, Step 3) sits between the program and
the driver and sees every call; this one changes the answers to the device questions. The environment variable
`FRG_PRETEND` says what to take away, for example
`no-feature=imageCubeArray;max-image-2d=4096`. The judge's smaller GPU:

@terminal renders/make.out 14-25

The 2D limit is 4096, with 13 levels, `imageCubeArray` is false, and `R32G32B32A32_SFLOAT` has lost bit 12 (`0x...cd83`).
A device that turns `imageCubeArray` on is refused, -8, `VK_ERROR_FEATURE_NOT_PRESENT`, as a real GPU without it would
refuse it. And the device says Vulkan 1.3 (line 16), where this GPU says 1.4.318 (Step 2's line 3).

The judge's worlds stay inside what the specification allows: a pretend device must still be a Vulkan device. Vulkan
1.4 requires of every device three things that the judge's two pretend GPUs take away or lower between them: `imageCubeArray`,
`samplerAnisotropy`, and a 2D limit of at least 8192. Vulkan 1.3 requires none of the three. A 1.4 device without them
is a device the specification does not allow, so whenever `FRG_PRETEND` takes anything away, the pretend layer also
says the device is a Vulkan 1.3 device (measured for the GPU without anisotropic filtering too). The two pretend GPUs
stand for real 1.3 GPUs, which can lack all three. FRG accepts a 1.3 device (its floor, `kApiFloor` in
`Devices/ApiVersion.hpp`), and the judge runs this lesson's tests on both pretend GPUs as 1.3 devices. For the same
reason, the judge cannot pretend a smaller `maxSamplerAnisotropy`: 16 is the least a device with the feature may report
(Step 4). And this GPU's BC formats are never hidden: it
has no other compression [[family]], and Lesson 51, Step 3 says every device has one whole.

The order of the [[layers]] matters: each sees what the one below it says.

@figure layers

With `R16G16B16A16_UNORM`'s sampling taken away, which Vulkan does not require either, the same sampled image twice:

@terminal renders/make.out 40-52

@terminal renders/make.out 54-65

With the validation layer (1.4.357, line 41) above the pretend one (the first run), it sees the pretend device, whose
`R16G16B16A16_UNORM` cannot be sampled, and the image makes the layer report
VUID-VkImageCreateInfo-imageCreateMaxMipLevels-02251 (line 49). A mip-level rule, for a sampling feature: the
specification measures an image against the device's answer to `vkGetPhysicalDeviceImageFormatProperties2` for that
kind of image, and the pretend device answers that question with an error, `VK_ERROR_FORMAT_NOT_SUPPORTED`, for any
usage that needs a feature it took away (read from `PretendLayer.cpp`). After an error, the specification says, the
image's creation limits are undefined, and 02251 is the rule that they must not be, named after the first of them, the
largest number of mip levels. What the layer reports on a real GPU without that feature was not run here: there is no such
GPU on this machine. With the pretend layer on top, the validation layer
sees the real GPU, and says nothing about the image (line 63: 0 validation errors); line 64 is Step 2's cube array view
again. (Both runs return 0: the same messenger as Step 2's, which lets a reported call through.) The judge puts the validation layer first. The real tool
for this job is the Khronos Profiles layer, `VK_LAYER_KHRONOS_profiles`, in the Vulkan SDK, which reads a whole device
description from a file; the course's own layer is built from source by the judge, so it needs nothing installed.

## Step 6 · The test matrix, and the judge {background}

One run on one GPU checks one column of a
{{test matrix|test-matrix|test matrix|The tests down one side and the devices they run on across the other, with what each test must do on each device: pass, or be skipped. A bug that only one kind of device shows is caught only in its column.}}:
the tests down one side, the devices across the top, and in each cell what the test must do there.

@figure matrix

`JudgeTests` runs that matrix. It builds your tests once against the correct `PlanTexture` and once against each of
seven planted bugs, and runs every build in three worlds: this GPU as it is, the smaller GPU above, and a GPU without
`samplerAnisotropy`. Before it runs anything in a world, it asks that world's device, with plain Vulkan, what each
test needs (the lesson's `judge.txt` says which test needs what), so it knows which tests must skip there. Your tests
pass the judge when, on the correct code, each one passes or skips exactly as that world's device calls for, and when
every planted bug makes at least one test fail somewhere. It names a bug only once a test has caught it.

Two of the seven are caught only on the smaller GPU (the figure, measured with this lesson's reference tests): code
written on a GPU with 32-bit filtering and a 16384 limit, which never asked, is right there and wrong elsewhere.

# Part 2 · Where the code goes

## Step 7 · Your file, and the judge as shipped {background}

Everything is in `testing/52-ask-before-you-test/`:

- `subject/PlanTexture.hpp` and `.cpp`: `PlanTexture(device, request)`, the function under test. It is given, and you do
  not change it. Read the header: its rules are what your tests check.
- `MyTests.cpp`: yours. Eight tests, each with its title, why it matters, and a hint, and an empty body. Keep the
  titles: the judge finds the tests by them. The file starts with `using namespace` lines for the modules it uses
  (`FRG::Core`, `FRG::Devices`, `FRG::Resources`, `FRG::Formats`) and `using namespace Subject;`: the code under test
  is in `namespace Subject`.
- `judge.txt`: the worlds, what each test needs, and the bugs. `planted/`: the bugs. Read them after the judge has
  named them, not before: your tests are meant to find them.

`PlanTexture` calls your FRG (Lessons 10, 26 and 50), so the judge runs only once `TestEngine 51` has passed. As
shipped, every test is empty, so every test passes everywhere, and the judge says what that misses:

```
REM Linux: ./JudgeTests.sh 52
JudgeTests.bat 52
```

@terminal sim/step-0.txt 1-58

An empty test passes on the bugs too, so none is caught. And the four tests that need something passed, five times in
all, in worlds where they had nothing to check: five problems. On this GPU, the 16-bit test (which needs 32-bit
filtering to be missing); on the smaller GPU, the 32-bit test and the cube array test; on the GPU without anisotropic
filtering, the 16-bit test again and the anisotropy limit test.

# Part 3 · Write the tests

## Step 8 · Tests that run everywhere {think}

@job
Write the first two tests in `MyTests.cpp`, the two that need nothing of the device but a GPU. "PlanTexture fits a
texture too large for the device, and keeps its shape" asks for textures larger than this device can make, and checks
the plan that comes back: it fits, it is the same picture (width : height kept), and it has the full mip chain of the
size it was fitted to. "Every plan PlanTexture makes is an image the device can make" plans a handful of ordinary
textures and hands each plan to the device, which must make the image. Where a plan is missing, or does not fit, or
an image cannot be made, the message says which request it was.

@idea
The map of this step: two small functions and two tests. Stations 1 and 2 are the frame both tests share. 3 to 6
are the first test and its two functions, the largest extent and a plan that must exist, which the second test uses
too. 7 is the second test: the device makes each plan's image.

1. **A GPU, and nothing more.** Both tests need a GPU and no feature. `FRG_REQUIRE_GPU()` (`GpuSupport.hpp`) skips
   only where there is no GPU at all, which never happens under the judge. `judge.txt` gives these two tests no
   "needs" line, so in the judge's test matrix (Step 6) they must pass in every column: any other skip is a problem.
2. **The frame of a GPU test.** A `FRG::Test::ValidationWatch` counts the validation errors from the moment it is
   made. `FRG::Test::MakeKit()` (`GpuKit.hpp`) gives a kit, a device with an allocator and a command pool, as a
   `std::unique_ptr`. `FRG_CHECK_NO_VALIDATION_ERRORS` at the end fails the test if the layer reported anything. The
   kit lives in a block that ends before that check, so an error reported when the device is destroyed is counted
   too.
3. **"Too large" for this device, whatever it is.** `QueryImageLimits` ([Lesson 50](lesson:50#step-10)) asks the GPU
   for the largest image of one kind, and gives a `Result` holding an `ImageLimits`, whose `maxExtent` is the largest
   width and height, or an error. The kind to ask about is the one a plan is made of: `R8G8B8A8_UNORM`, with the three
   usages the header gives a plan. A fixed number would mean nothing on a GPU whose limit is larger; and code that
   fits to a fixed 16384 (bug 05) is right on this GPU and wrong on the smaller one (Step 5).
4. **Requests that show each wrong way of fitting.** Ask for multiples of that largest extent. 4 × most wide by
   2 × most tall is too large both ways; most wide by 4 × most tall is too large in height only. Code that fits the
   width alone (bug 03) gets the first right and the second wrong; four times needs two halvings, so code that halves
   once (bug 07) fails too.
5. **Where a bug shows: at the plan.** `PlanTexture` checks its own plan with `CheckImageSupport` (Lesson 50) before
   it returns it (the header), so a side or a mip chain that is too large comes back as a `NotSupported` error, not as
   a plan. That is where bugs 03, 04, 05 and 07 show, so the test must require a plan and stop there, naming the
   request and the error's detail. A test that stepped past a missing plan would catch none of the four.
6. **What a plan that does come back must be.** The header's promises: it fits; it is the same picture, width :
   height kept; and it has the full mip chain of its own size, which `MipLevelCount`
   ([Lesson 26](lesson:26#step-12)) counts from a `VkExtent2D`. The shape is compared as two products, plan width ×
   height asked against plan height × width asked, so that no division rounds; in 64 bits, so that no product wraps.
7. **The device as the witness.** The second test does not trust the plan's own check of itself. For a handful of
   ordinary requests, and one too large, it makes the image with `Image::Create` ([Lesson 26](lesson:26#step-19)),
   which gives the image or an error, with the validation layer watching.

@plan
1. Above the tests, in an unnamed namespace, write a function that takes the kit and gives the largest extent: an
   `ImageDesc` of `VK_FORMAT_R8G8B8A8_UNORM`, 1 by 1, with the usages sampled, transfer destination and transfer
   source; ask `QueryImageLimits` about the kit's physical device and that description; require an answer with
   `REQUIRE_MESSAGE`, the error's detail in the message; return its `maxExtent`.
2. Write a second function that takes the kit and a request, calls `PlanTexture` with the kit's device and the
   request, requires a plan with `REQUIRE_MESSAGE` (the request's size and the error's detail in the message), and
   returns the plan.
3. In the first test: `FRG_REQUIRE_GPU()`, then a `FRG::Test::ValidationWatch`. In a block: make a kit with
   `MakeKit()`, and take the largest extent.
4. For two requests, four times the largest width by twice the largest height, and the largest width by four times
   the largest height: get the plan. Check its width and height are at most the largest. Check the shape: the plan's
   width times the height asked for equals the plan's height times the width asked for, multiplied as `uint64_t`.
   Check its `mipLevels` equals `MipLevelCount` of its extent. The messages of the fit and shape checks name the
   request; the mip check is a plain `CHECK`, with no message.
5. After the block, `FRG_CHECK_NO_VALIDATION_ERRORS` with the watch.
6. The second test has the same frame and five requests: 1000 by 600; the same in sRGB; 512 by 512 HDR; one cube of
   256; three times the largest width by 7. For each: get the plan, make an image from its description with
   `Image::Create`, the kit's device and its allocator, and check that it was made, the request's size and the
   error's detail in the message.

@rules
neither test skips anywhere: each starts with `FRG_REQUIRE_GPU()` and asks nothing else | `judge.txt` gives these two titles no "needs" line, so the judge expects them to pass in all three worlds, and a skip in any of them counts as a problem on the correct code. `FRG_REQUIRE_GPU` skips only where there is no GPU at all (Step 1), which never happens under the judge.
keep each test's title exactly as shipped | the judge finds your tests by their titles (Step 7); a renamed test is a different test to it.
the frame of a GPU test: a `FRG::Test::ValidationWatch` made first, the kit made inside a block, `FRG_CHECK_NO_VALIDATION_ERRORS(watch)` after the block | `GpuSupport.hpp`: "A GPU test makes one first, and checks it last"; the block ends the kit's life before the check, so an error reported when the device is destroyed (a leak, which `GpuSupport.hpp` explains in the message) is counted too. Each planted bug fails an earlier check of its test, before the watch is read (bugs 01 to 05 and 07 at a `REQUIRE` or a `CHECK` of the plan, bug 06 at the anisotropy check), so no bug needs this one to be caught (read from the code): checked only by reading it.
"too large" is measured from the device: the largest 2D image of `R8G8B8A8_UNORM`, usage `SAMPLED`, `TRANSFER_DST` and `TRANSFER_SRC`, asked with `QueryImageLimits` | a limit belongs to one kind of image (Step 4), and that is the kind a plan is made of (the header: a plan's usage is those three bits). A texture fitted to a fixed 16384 instead of the device's own limit (bug 05) is right on this GPU, whose limit is 16384, and wrong on the smaller one, whose limit is 4096 (Step 5): the two tests catch it only there (renders/matrix.out).
ask for 4 × most wide by 2 × most tall, and most wide by 4 × most tall, `most` being that largest extent | one request is too large both ways, one only in height: code that fits the width alone (bug 03) passes the first and fails the second. Four times needs two halvings, so code that halves once (bug 07) fails too (renders/matrix.out: both, in every world).
when `PlanTexture` returns an error where a plan is expected, the test fails and stops there (`REQUIRE_MESSAGE`), naming the size asked for and the error's detail; it never steps past a missing plan | this is where bugs 03, 04, 05 and 07 show: each leaves a side, or the mip chain, too large, and `PlanTexture`'s own `CheckImageSupport` (the last thing `PlanTexture.cpp` does; the header: "NotSupported ... when CheckImageSupport refuses the plan") turns that plan into a `NotSupported` error, its reasons in the detail. A test that skipped a missing plan (`if (!plan) continue`) would catch none of the four.
for a plan that does come back: it fits, its width at most `most.width` and its height at most `most.height` | the header's promise ("until it fits the largest image of that kind"), checked on the plan itself. With the subject as it is, no planted bug gets this far: `CheckImageSupport` refuses a plan with a side too large first. Checked only by reading it.
the shape is kept exactly: the plan's width × the height asked for equals the plan's height × the width asked for, in 64-bit integers | the header: "halved, width and height together ..., so the shape is kept". A product compares the two ratios with no division to round. For any plan that fits, a side is at most `most` and a side asked for at most 4 × most, so a product is at most 4 × most × most (2 × most × most for the right plan): 2^30 on this GPU, 2^32 on a GPU whose limit is 32768 (one past the largest `uint32_t`), 2^34 on one whose limit is 65536. The specification sets only the least a limit may be (Step 4), so 64 bits holds the product on any device. With the limits measured here (16384 on this GPU, 4096 on the smaller one), halving both sides together keeps the ratio exactly, so the check needs no tolerance. No planted bug changes the shape of a plan that comes back: checked only by reading it.
the plan's `mipLevels` is `MipLevelCount` of the plan's own extent | the header: "the full mip chain of the size that fits". The chain of the size asked for is longer than the device allows (bug 04), so a plan with it cannot be made: here `CheckImageSupport` refuses it (17 levels against this GPU's 15), and it shows as a missing plan (the rule above). This check is the header's promise for a plan that does come back: checked only by reading it.
one of the second test's requests is too large: 3 × most by 7 | with bugs 04, 05 and 07 its plan is refused, and the test fails at the plan (renders/matrix.out: the second test fails on all three, bug 05 only on the smaller GPU). The other four requests, 1000 by 600, the same in sRGB, 512 by 512 HDR and a cube of 256 (`cubes = 1`), are one of each kind of plan the header describes; no planted bug is caught by them.
each plan's image is made with `Image::Create(device, allocator, plan.image)`, and it must succeed, its error's detail in the message | the device's answer, with the validation layer watching, rather than the plan's own check of itself (`CheckImageSupport`, which `PlanTexture` already ran). With this subject, every planted bug that breaks a plan is refused at the plan first: checked only by reading it.

@checks Bug 05 is caught only in the world "smaller": on this GPU the device's limit is 16384, so the bug's fixed 16384 is right here.

@hint
`QueryImageLimits(physical, desc)` (Lesson 50, Step 10) takes the GPU the kit's device runs on,
`kit.gpu.device.PhysicalHandle()`, and an `ImageDesc`; the extent you give it does not matter (1 by 1 will do), and
its `maxExtent` is a `VkExtent3D`. `MipLevelCount` (Lesson 26, Step 12) takes a `VkExtent2D`, which is what
`plan.image.extent` is. `FRG::Test::MakeKit()` returns a `std::unique_ptr` to the kit: `kit->gpu.device`,
`*kit->allocator`. Two small functions above the tests, in an unnamed namespace, save repeating yourself in every
test from here on: one that asks the largest extent, one that plans and `REQUIRE`s a plan. A `uint32_t` times a
`uint32_t` is still 32 bits: convert one side to `uint64_t` before multiplying.

@pseudo
Largest(kit):
    probe = ImageDesc: R8G8B8A8_UNORM, extent 1 x 1,
            usage SAMPLED | TRANSFER_DST | TRANSFER_SRC
    limits = QueryImageLimits(kit's physical device, probe)
    REQUIRE_MESSAGE limits, with the error's detail
    return limits.maxExtent

Plan(kit, request):
    plan = PlanTexture(kit's device, request)
    REQUIRE_MESSAGE plan: "<w> x <h>: no plan: <the error's detail>"
    return the plan's value

test "fits a texture too large ...":
    FRG_REQUIRE_GPU(); watch = a ValidationWatch
    in a block:
        kit = MakeKit(); most = Largest(kit)
        for (w, h) in (4 most.width, 2 most.height),
                      (most.width, 4 most.height):
            plan = Plan(kit, {w, h}); got = plan.image.extent
            CHECK_MESSAGE got.width <= most.width
                          and got.height <= most.height
            CHECK_MESSAGE uint64(got.width) * h == uint64(got.height) * w
            CHECK plan.image.mipLevels == MipLevelCount(got)
    FRG_CHECK_NO_VALIDATION_ERRORS(watch)

test "Every plan ... can make":
    the same frame
    requests: 1000 x 600; 1000 x 600 with srgb; 512 x 512 with hdr;
              256 x 256 with cubes = 1; 3 most.width x 7
    for each request r:
        plan = Plan(kit, r)
        image = Image::Create(kit's device, kit's allocator, plan.image)
        CHECK_MESSAGE image, naming r's size and the error's detail

@mine

@seen The 5 problems on the last line are not this step's tests: they are the four tests of Steps 9 to 11 that
need something, still empty, passing in worlds where they should have skipped (Step 7).

## Step 9 · A format feature, both ways {think}

@job
The two tests of the floating-point format. "PlanTexture picks 32-bit floats where the device can filter them" plans
an HDR texture and expects `R32G32B32A32_SFLOAT`; "PlanTexture takes 16-bit floats where 32-bit ones cannot be
filtered" plans the same texture and expects `R16G16B16A16_SFLOAT`. Each runs only on the kind of device its answer is
right for, and on the other kind is skipped, with a reason that says what is missing.

@idea
1. **One question decides the branch.** `PlanTexture` takes `R32G32B32A32_SFLOAT` for an HDR texture when the device
   can filter it, and `R16G16B16A16_SFLOAT` otherwise (the header; Step 3). Each test runs exactly where the code
   takes its branch, so on every device one of the two runs and the other is skipped, and across the judge's worlds
   both run somewhere.
2. **Asked of the GPU.** A format's features belong to the GPU: no device turns them on, unlike Step 2's features.
   `QueryFormatFeatures` ([Lesson 50](lesson:50#step-8)) takes the physical device and a format, and gives its
   `FormatFeatures`; their `optimal` member is the 64-bit set for optimal tiling, which textures use. Under the pretend
   layer the answer is the pretend GPU's (Step 5), so the same test asks the right thing in every world.
3. **Exactly the code's question, and the judge's.** `PlanTexture.cpp` asks for both `SAMPLED_IMAGE` and
   `SAMPLED_IMAGE_FILTER_LINEAR` in that set; the judge asks the same question to decide which of the two tests must
   skip in each world. The set ANDed with the two bits must equal the two bits: "not zero" would ask whether it has
   either, a different question. One function that asks, used by both tests, keeps the two questions the same.
4. **The question needs the kit.** It is asked of the GPU the kit's device runs on, so it comes after the kit is made.
   `FRG_REQUIRE_GPU_SUPPORT(condition, reason)` (`GpuSupport.hpp`) records a skip with its reason and returns from
   the test, so nothing after it runs. The reason says what is missing: the judge prints it beside the skip ("right to
   skip: ..."), and so does TestEngine; neither compares the words, but "skipped" alone would not say whether that was
   meant.
5. **A request about the format only.** 512 by 512, HDR: small and square, near no limit, so the format is the only
   thing in question.
6. **Two tests, not one with an if.** Each is run or skipped as a whole, and each has one meaning; one test with both
   branches would pass everywhere and never say which one ran.

@plan
1. Above the tests, write a function that takes the kit and answers whether its GPU filters 32-bit floats: ask
   `QueryFormatFeatures` about the kit's physical device and `VK_FORMAT_R32G32B32A32_SFLOAT`, take the `optimal` set,
   and answer whether it holds both `VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT` and
   `VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT`.
2. In the 32-bit test, in the usual frame, after the kit is made: `FRG_REQUIRE_GPU_SUPPORT` with that answer, and the
   reason `"this GPU cannot filter R32G32B32A32_SFLOAT"`.
3. Plan a 512 by 512 HDR request with Step 8's function, and check the plan's format is
   `VK_FORMAT_R32G32B32A32_SFLOAT`.
4. In the 16-bit test, the same, with the answer turned round and the reason
   `"this GPU filters R32G32B32A32_SFLOAT, so there is no fallback to see"`; check the format is
   `VK_FORMAT_R16G16B16A16_SFLOAT`.

@rules
the question: with optimal tiling, does `R32G32B32A32_SFLOAT` have both `SAMPLED_IMAGE` and `SAMPLED_IMAGE_FILTER_LINEAR`, asked of the GPU the kit's device runs on with `QueryFormatFeatures` | it is the question the code asks (`PlanTexture.cpp`: the optimal-tiling features, both bits; the header says only "when the device can filter that format"), and the one the judge asks to decide which of the two must skip in each world (`judge.txt`: `filters VK_FORMAT_R32G32B32A32_SFLOAT`, which `Judge.cpp` checks as both bits in `optimalTilingFeatures`). Asked differently, a test is "ok" where the judge expects "skipped", or the other way, and each is a problem on the correct code.
the 32-bit test skips with `FRG_REQUIRE_GPU_SUPPORT` unless the answer is yes, and then expects the plan's format to be `R32G32B32A32_SFLOAT` | `judge.txt`: it needs the filtering, so it must skip on the smaller GPU and run on the other two. On a device that cannot filter the format there is nothing for it to check; the shipped empty test passed there, a problem (Step 7). No planted bug is caught by it (renders/matrix.out).
the 16-bit test is the same with the condition the other way, and expects `R16G16B16A16_SFLOAT` | `judge.txt`: it "lacks" the filtering, so it runs only where 32-bit filtering is missing, which among the judge's worlds is only the smaller GPU. It is the one test that catches code taking 32-bit floats without asking (bug 02), and only there (renders/matrix.out).

@checks Problems on the correct code: 5 → 2 (the two float tests now skip where the judge expects). Bug 02 is caught only in the world "smaller", the one world where the 16-bit test runs.

@hint
`QueryFormatFeatures(physical, format)` returns a `FormatFeatures`; its `optimal` member is a `VkFormatFeatureFlags2`,
the 64-bit answer, so the bits are the `_2_` ones: `VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT` and
`VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT`. Mask with both and compare with both: a non-zero mask is "has
either of them", a different question. One function that asks, used by both tests, keeps the two questions the same.

@pseudo
FiltersR32(kit):
    need = SAMPLED_IMAGE | SAMPLED_IMAGE_FILTER_LINEAR   (the _2_ bits)
    have = QueryFormatFeatures(kit's physical device,
                               R32G32B32A32_SFLOAT).optimal
    return (have & need) == need

test "picks 32-bit floats ...":
    FRG_REQUIRE_GPU(); watch; in a block:
        kit = MakeKit()
        FRG_REQUIRE_GPU_SUPPORT(FiltersR32(kit),
            "this GPU cannot filter R32G32B32A32_SFLOAT")
        hdr = a 512 x 512 request, hdr = true
        CHECK Plan(kit, hdr).image.format == R32G32B32A32_SFLOAT
    FRG_CHECK_NO_VALIDATION_ERRORS(watch)

test "takes 16-bit floats ...": the same, but
    FRG_REQUIRE_GPU_SUPPORT(not FiltersR32(kit), the reason
        "this GPU filters R32G32B32A32_SFLOAT, so there is no
         fallback to see")         (one string, on one line)
    and the format R16G16B16A16_SFLOAT

@mine

@seen The 2 problems left are Steps 10 and 11's empty tests: the cube array test passing on the smaller GPU, and the
anisotropy limit test on the GPU without anisotropic filtering.

## Step 10 · Supported, and enabled {think}

@job
The two cube array tests. "PlanTexture makes a cube array on a device with imageCubeArray": on a GPU that has the
feature, `PlanTexture`, on a device made with it turned on, plans two cubes as a `CUBE_ARRAY` view of 12 [[layers]], and the image can be
made from the plan; on a GPU without the feature, the test is skipped, saying so. "PlanTexture refuses a cube array on
a device made without imageCubeArray": on any GPU, `PlanTexture`, given a device made without the feature, refuses
two cubes, with `NotSupported`, and names the feature.

@idea
1. **Two questions, one test each.** These are Step 2's two questions: what the GPU has, and what a device was made
   with. The first test needs the feature, so it asks what the GPU has; the second tests the refusal on a device made
   without the feature, and needs nothing.
2. **Asking the GPU, through a kit of its own.** `vkGetPhysicalDeviceFeatures` fills a `VkPhysicalDeviceFeatures`
   with what the physical device has, before any device is made with anything. A test reaches the physical device
   through a kit (`PhysicalHandle()` of the kit's device); a plain kit asks for no feature, so no missing feature can stop it, and
   what the GPU has does not depend on how that kit's device was made. Write the question as a small function: Step 11 asks it
   again.
3. **The question before the kit with the feature.** The order is the trap. A kit made with the feature on a GPU
   without it fails, not skips: your `Device::Create` refuses a feature the GPU lacks
   ([Lesson 23](lesson:23#step-10)), and `MakeKit` requires a device. So the skip comes first. The figure is this order.
4. **Then a device that turns it on.** The code asks the device what it was made with, not the GPU (the header: "only
   on a device created with imageCubeArray ENABLED"). `SetImageCubeArray(true)` ([Lesson 26](lesson:26#step-21)) turns
   it on, given through `MakeKit`'s tweak, a function handed the `DeviceBuilder` before the device is built. Two cubes
   then plan as a `CUBE_ARRAY` view of 12 [[layers]], six faces a cube, and `Image::Create` making the image is the
   device's own answer that the plan is right.
5. **The refusal runs everywhere.** Every GPU can make a device without the feature, so the second test asks nothing,
   and runs in every world. It is the test that tells code asking the device from code asking the GPU (bug 01): on a
   GPU that has the feature, code that asks the GPU plans the cube array where it must refuse.
6. **What a refusal must say, and when to read it.** An error, its code `NotSupported`, the feature named in its
   detail (the header), so the caller knows what to turn on. A `Result`'s error is read only when there is one: its
   `GetError()` is undefined when it holds a value (`Result.hpp`, [Lesson 10](lesson:10)).

@figure ask_flow

@plan
1. Above the tests, write a function that takes the kit and returns what its GPU has: a zeroed
   `VkPhysicalDeviceFeatures`, filled by `vkGetPhysicalDeviceFeatures` from the kit's physical device.
2. In the first test, in the usual frame: make a plain kit with `MakeKit()`, ask that function, and
   `FRG_REQUIRE_GPU_SUPPORT` on its `imageCubeArray`, with the reason `"this GPU has no imageCubeArray"`.
3. Then make the kit the test plans on: `MakeKit`, given a tweak that calls `SetImageCubeArray` with `true`.
4. Plan two cubes of 256: a 256 by 256 request whose cube count is `2u`. Check the plan's `viewType` is
   `VK_IMAGE_VIEW_TYPE_CUBE_ARRAY` and its `arrayLayers` is `12u`. Make the image with `Image::Create`, and check it
   was made, the error's detail in the message.
5. In the second test, in the usual frame: a plain `MakeKit()`, no question. Call `PlanTexture` with the same request.
   Check that it gave an error; only if it did, check that the error's code is `NotSupported` and that its detail
   contains `"imageCubeArray"`.

@rules
the first test asks the GPU, with `vkGetPhysicalDeviceFeatures`, before it makes a kit with the feature, and skips with its reason ("this GPU has no imageCubeArray") when `imageCubeArray` is false | `judge.txt`: the test needs `feature imageCubeArray`, so it must skip on the smaller GPU and run on the other two. A kit made with the feature on a GPU without it fails, not skips: your `Device::Create` refuses a feature the GPU lacks, `FeatureUnsupported`, the GPU's name then `" lacks: imageCubeArray"` (Lesson 23, Step 10's table, with Lesson 26, Step 21's row), and under the pretend layer the GPU lacks it, because the layer changes what `vkGetPhysicalDeviceFeatures2` reports too. `MakeKit`, through `MakeGpu`, `REQUIRE`s a device, so the test fails with "your device could not be created, so this test cannot run". Without that refusal in your framework, the pretend device itself would refuse `vkCreateDevice`, -8, `VK_ERROR_FEATURE_NOT_PRESENT`, as Step 5 measured with plain Vulkan. Either way: a failure, not a skip. This path was not run here: it is read from the code.
the device the test plans on is made with `SetImageCubeArray(true)` (Lesson 26, Step 21), through `MakeKit`'s tweak | the code checks what the device was made with (`EnabledFeatures`; the header: "only on a device created with imageCubeArray ENABLED"); on a device without the feature the correct `PlanTexture` refuses the request, and the test fails on the correct code, a problem.
two cubes of 256 (`cubes = 2`): the plan's `viewType` is `VK_IMAGE_VIEW_TYPE_CUBE_ARRAY` and its `arrayLayers` 12; and `Image::Create` makes it | the header: "a cube array: only on a device created with imageCubeArray ENABLED"; six faces a cube. The correct `PlanTexture` holds the test to it (expecting anything else fails there); no planted bug is caught by this test (renders/matrix.out).
the second test uses a plain `MakeKit()` and asks no question | `judge.txt` gives it no "needs" line: a device made without the feature exists on every GPU, so the test runs in every world. On this GPU and on the one without anisotropic filtering, the GPU has `imageCubeArray`, so code that asks the GPU (bug 01) plans the cube array, and this test fails; on the smaller GPU both questions answer no, and bug 01 is not seen there (renders/matrix.out; the matrix figure, Step 6).
two cubes must be refused: the result is an error, its code `ErrorCode::NotSupported`, and its detail contains `imageCubeArray` | the header's promise: `NotSupported` for a cube array on a device without `imageCubeArray` enabled. A `CUBE_ARRAY` view on such a device breaks VUID-VkImageViewCreateInfo-viewType-01004, and the driver does not refuse it: with plain Vulkan and a messenger that lets reported calls through, `vkCreateImageView` returned 0, `VK_SUCCESS` (Step 2's measurement). Only the validation layer reports it, where it is installed (1.4.357 here, Step 2's line 2; under the tests' messenger it also stops the call, which then returns -1000011001, `VK_ERROR_VALIDATION_FAILED_EXT`: measured in Step 2); the refusal in `PlanTexture` is what stops it everywhere. Bug 01 fails the first of the three checks; the code and the detail are held to the header by the correct code, and no planted bug reaches them.
the code and the detail are read only when there is an error | `Result.hpp`: `GetError()` is "Undefined if HasValue is true"; a plan that wrongly succeeds fails the first check, with its own message. Checked only by reading it.

@checks Problems on the correct code: 2 → 1 (the cube array test now skips on the smaller GPU). Bug 01 is caught on this GPU and on the one without anisotropic filtering; it is not seen on the smaller GPU, where both questions answer no (renders/matrix.out).

@hint
`vkGetPhysicalDeviceFeatures(physical, &features)` fills a `VkPhysicalDeviceFeatures`; zero it first (`{}`). `MakeKit`
takes a tweak, a function given the `DeviceBuilder` before the device is built:
`FRG::Test::MakeKit([](DeviceBuilder& b) { b.SetImageCubeArray(true); })`. `Result`'s error has `Code()` and `Detail()`;
`std::string::find` returns `npos` when the text is not there. Write the GPU question as a small function: Step 11
asks it again.

@pseudo
GpuFeatures(kit):
    has = a zeroed VkPhysicalDeviceFeatures
    vkGetPhysicalDeviceFeatures(kit's physical device, &has)
    return has

test "makes a cube array ...":
    FRG_REQUIRE_GPU(); watch; in a block:
        FRG_REQUIRE_GPU_SUPPORT(GpuFeatures(a plain kit).imageCubeArray,
            "this GPU has no imageCubeArray")
        kit = MakeKit, the tweak: SetImageCubeArray(true)
        two = a 256 x 256 request, cubes = 2
        plan = Plan(kit, two)
        CHECK plan.image.viewType == CUBE_ARRAY
        CHECK plan.image.arrayLayers == 12
        CHECK_MESSAGE Image::Create(...plan.image) succeeded
    FRG_CHECK_NO_VALIDATION_ERRORS(watch)

test "refuses a cube array ...":
    FRG_REQUIRE_GPU(); watch; in a block:
        kit = MakeKit()                    (no tweak, no question)
        two = a 256 x 256 request, cubes = 2
        plan = PlanTexture(kit's device, two)
        CHECK_MESSAGE plan is an error
        if it is:
            CHECK its code == NotSupported
            CHECK_MESSAGE its detail contains "imageCubeArray"
    FRG_CHECK_NO_VALIDATION_ERRORS(watch)

@mine

@seen The 1 problem left is Step 11's empty anisotropy limit test, passing on the GPU without anisotropic filtering.

## Step 11 · Anisotropy: a feature and a limit {quick}

@job
The two anisotropy tests. "PlanTexture keeps anisotropy within the device's limit": on a GPU with `samplerAnisotropy`,
`PlanTexture`, on a device made with it on, is asked for more anisotropy than the device's limit, and the plan must
give exactly the limit, which then makes a sampler. "PlanTexture turns anisotropy off on a device made without
samplerAnisotropy": on any GPU, `PlanTexture`, on a device made without the feature, is asked for 8, and the plan
must give 1, which makes a sampler too.

@idea
1. **Step 10's pattern, for a second feature.** The test that needs `samplerAnisotropy` asks the GPU first (Step 10's
   function answers this too) and skips without it; then it plans on a device made with
   `SetSamplerAnisotropy(true)` ([Lesson 26](lesson:26#step-21)), because the code asks the device what it was made
   with. The test of the refusal asks nothing, and runs everywhere.
2. **On top of the feature, a limit.** The device's `Properties()` ([Lesson 10](lesson:10#step-28)) is its GPU's
   `VkPhysicalDeviceProperties`; `limits.maxSamplerAnisotropy` in it is a `float`, at least 16 where the feature is
   (Step 4). 16 is the floor, not a promise of what a GPU reports: ask above the device's own number, not above 16.
3. **Expect the limit, exactly.** The header says the plan's anisotropy is never more than the limit; asked for more,
   the plan holds the device's own number, unchanged, so the comparison needs no tolerance.
4. **The refusal, whatever is asked.** On a device made without the feature, the plan's anisotropy is 1, none (the
   header). Any request above 1 shows whether the plan turned it off.
5. **The device judges the plan.** A `SamplerDesc` turns anisotropic filtering on when its `maxAnisotropy` is above 1
   (`Sampler.hpp`); `Sampler::Create` ([Lesson 26](lesson:26#step-24)) makes the sampler or gives an error, with the
   validation layer watching: above 1 without the feature breaks VUID-VkSamplerCreateInfo-anisotropyEnable-01070,
   above the limit 01071.

@plan
1. In the limit test, in the usual frame: a plain kit, Step 10's function, and `FRG_REQUIRE_GPU_SUPPORT` on its
   `samplerAnisotropy`, with the reason `"this GPU has no samplerAnisotropy"`.
2. Make the kit the test plans on with a tweak that calls `SetSamplerAnisotropy` with `true`. Take the limit:
   `maxSamplerAnisotropy`, in the limits of the device's `Properties()`.
3. Plan a 512 by 512 request that asks for four times the limit; check that the plan's anisotropy equals the limit.
4. Make a `SamplerDesc` whose `maxAnisotropy` is the plan's anisotropy; make a sampler from it with `Sampler::Create`
   and the kit's device, and check that it was made, the error's detail in the message.
5. In the refusal test, in the usual frame: a plain `MakeKit()`, no question. Plan a 512 by 512 request that asks for
   `8.0f`; check that the plan's anisotropy is `1.0f`; make the sampler the same way, and check that it was made.

@rules
the limit test asks the GPU for `samplerAnisotropy` first, as Step 10's test asks for `imageCubeArray`, and skips with its reason ("this GPU has no samplerAnisotropy") | `judge.txt`: it needs `feature samplerAnisotropy`, so it must skip on the GPU without anisotropic filtering. A kit with the feature, made before the question, would fail there, not skip, for Step 10's reason: your `Device::Create` refuses `samplerAnisotropy` on a GPU that lacks it, `FeatureUnsupported` (Lesson 23, Step 10, with Lesson 26, Step 21's row), and `MakeGpu` `REQUIRE`s a device; without that refusal, the pretend layer refuses a `vkCreateDevice` that turns on a feature it hides (`tools/pretend-layer`). Read from the code, not run here.
then a device made with `SetSamplerAnisotropy(true)` (Lesson 26, Step 21) | the code checks what the device was made with (the header: "only on a device created with samplerAnisotropy enabled"); without it the correct plan's anisotropy is 1, and the test fails on the correct code, a problem.
`most` is the device's `Properties().limits.maxSamplerAnisotropy`; ask for 4 × most; the plan's anisotropy must equal `most`, exactly | the header: "never more than its limit, maxSamplerAnisotropy"; `PlanTexture.cpp` clamps the request to the limit, so the plan holds the device's own number. The judge cannot tell a test that assumes 16: every world here reports 16 (the fourth line of Step 2's measurements and of Step 5's; the GPU without the feature too, measured), so asking the device is checked only by reading it. On a GPU that reports more, a test that assumed 16 fails on correct code. No planted bug is caught by this test (renders/matrix.out).
the refusal test uses a plain kit, asks for 8, and expects 1 exactly | the header: "without the feature, the plan's anisotropy is 1 (none)". It runs in every world, so code that uses anisotropy whether or not the device was made with it (bug 06) fails it in all three (renders/matrix.out).
in both, a `SamplerDesc` with `maxAnisotropy` set to the plan's anisotropy makes a sampler with `Sampler::Create`, which must succeed | above 1 without the feature is VUID-VkSamplerCreateInfo-anisotropyEnable-01070, above the limit 01071 (Lesson 26, Step 23): the device and the validation layer judge the plan. Bug 06 already fails the check above, so no planted bug needs this one: checked only by reading it.

@checks Problems on the correct code: 1 → 0 (the anisotropy limit test now skips on the GPU without anisotropic filtering). Bug 06 is caught in all three worlds (renders/matrix.out).

@hint
`kit->gpu.device.Properties()` is the GPU's `VkPhysicalDeviceProperties`; the limit is a `float`. Step 10's
function that asks the GPU answers `samplerAnisotropy` too. A `SamplerDesc` turns anisotropic filtering on when
`maxAnisotropy` is above 1 (`Sampler.hpp`); `Sampler::Create(device, desc)` is Lesson 26, Step 24.

@pseudo
test "keeps anisotropy within the device's limit":
    FRG_REQUIRE_GPU(); watch; in a block:
        FRG_REQUIRE_GPU_SUPPORT(
            GpuFeatures(a plain kit).samplerAnisotropy,
            "this GPU has no samplerAnisotropy")
        kit = MakeKit, the tweak: SetSamplerAnisotropy(true)
        most = kit's device Properties().limits.maxSamplerAnisotropy
        sharp = a 512 x 512 request, anisotropy = 4 * most
        plan = Plan(kit, sharp)
        CHECK plan.anisotropy == most
        desc = a SamplerDesc, maxAnisotropy = plan.anisotropy
        CHECK_MESSAGE Sampler::Create(kit's device, desc) succeeded
    FRG_CHECK_NO_VALIDATION_ERRORS(watch)

test "turns anisotropy off ...":
    the same frame, a plain kit, no question
    sharp = a 512 x 512 request, anisotropy = 8
    plan = Plan(kit, sharp); CHECK plan.anisotropy == 1
    the sampler, made the same way, must succeed

@mine

@seen

# Run the judge

## Step 12 · Run the judge {quick}

```
REM Linux: ./JudgeTests.sh 52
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

The bugs in the second column are every bug the test fails on, in any world, from a run of every build in every world
kept beside this page; the judge itself names only the first test that catches each bug, so it names the first test
for bugs 04, 05 and 07, and never the second.

**Done when** the judge says PASS. On your own GPU the first world is that GPU, so which tests skip there may differ
from the course's: the judge asks your device, as it asks the pretend ones. If a test ran in no world at all (your GPU
lacks a feature, and so does every pretend world), the judge says so: that test is unchecked on your machine. JudgeTests
was run here on Linux only; `JudgeTests.bat` and the pretend layer on Windows have not been run, and may need fixes.

@box At work
Real test suites ask the same way. The Vulkan conformance tests report a test as "NotSupported" where the device lacks
what it needs, which is neither a pass nor a fail; and teams run them on several devices, real or described by the
Khronos Profiles layer, because no one device runs every test. The question to ask of every test that skips: on which
device does it run, and who runs that device?
@end

# Going deeper

@details Why the judge asks each world with plain Vulkan
The judge decides which tests must skip by asking the device itself, not your code and not your tests, as
`GpuSupport.hpp` asks whether there is a GPU at all: a bug in your framework or a wrong question in your test cannot then
make the judge expect the wrong thing.
@end

# Where this shows up next

- [Lesson 53](lesson:53) is about checking results: reading back, exact or within a tolerance, and when a tolerance
  hides a bug.
- [Lesson 54](lesson:54) sweeps a test over formats, sizes, layers and levels, the matrix grown large.
