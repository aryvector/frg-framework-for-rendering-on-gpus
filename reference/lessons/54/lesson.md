lesson: 54
title: Testing: sweeps and edge cases
emoji: 🧹
kind: Testing
time: about two hours: ten minutes of warm-up, twenty-five of reading with measurements, then four steps of tests, each judged.
shape: 4

# Warm-up

One fixit from Lesson 53, about ten minutes. A colleague's test of a mean allows one percent, "so the test is not
flaky". Before you open a hint, write down the bound Lesson 53 worked out for a sum of 256 floats in order.

@fixit 53a

# Before you start

@outcome
Tests that sweep: one check run over every value of the things the code depends on (formats, sizes, [[layers]], mip
levels), each value chosen for an edge, and the first failure reported by name. You write four tests of `PlanUpload`,
a small function given to you that lays out an image's mip levels in one upload buffer. Then the judge runs your tests
on the correct `PlanUpload` and on five planted bugs.

**Time:** about two hours. Ten minutes of warm-up, twenty-five of reading with measurements, then four steps of tests,
each judged.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One check, every case {background}

**What it is for.** An image's texels reach the GPU through a staging buffer ([Lesson 15](lesson:15#step-1), Step 1).
The CPU writes every mip level into the buffer, one after another. Then one `vkCmdCopyBufferToImage` copies them into
the image, each region of the copy one mip level ([Lesson 48](lesson:48#step-7), Step 7). `PlanUpload`, this lesson's
subject, works out that layout, one region per level: where each level starts in the buffer, which part of the image
it fills, and the buffer's size.

**One case.** A `D16_UNORM` depth image of 13 by 7 texels, with its four levels, 2 bytes a texel:

@figure levels

**Every case.** A layout that is right for that image can be wrong for a 3-byte format, a compressed one, a thin image,
or six [[layers]]. A test of one case says nothing about the others. A
{{sweep|sweep|sweep,sweeps|One check run over every combination of the values the code depends on, each value there for a reason.}}
runs the same check over every combination of the values the code depends on. Each thing it varies is an
{{axis|sweep-axis|axis,axes|One thing a sweep varies, such as the format or the size, with its list of values.}}. This
lesson's four:

@figure axes

A format stores its texels in texel blocks ([Lesson 49](lesson:49#step-1), Step 1; [Lesson 51](lesson:51#step-1),
Step 1): one texel in an uncompressed format, a 4 by 4 square of texels in a compressed one. Each block is a fixed
number of bytes, `blockBytes`. An image's level takes whole blocks: 13 by 7 texels of a 4 by 4 format are 4 by 2
blocks.

`PlanUpload` treats each axis's values differently. The format sets the bytes of a block and the rule an offset keeps.
The size sets the levels and the blocks. The [[layers]] multiply the bytes. The level count sets how many regions
there are. An axis whose values the code treats alike adds time and no cases.

## Step 2 · The edges, chosen on purpose {background}

Each size is in the list for an edge the code might get wrong:

@figure edges

The same goes for every axis: one [[layer]] and six; one level, and the whole chain, which reaches 1 by 1. What is left
out is left out on purpose too. A side of 0 is not an image (Vulkan requires every side to be greater than 0,
VUID-VkImageCreateInfo-extent-00944 for the width, 00945 and 00946 for height and depth). So there is nothing to
sweep there.

## Step 3 · Bounded run time {background}

A sweep must be fast enough to run every time the tests run. This one, planned and checked with Lesson 51's
`CopyRegionProblems` by a measuring program (run on the course's machine; it is not in your copy):

@terminal renders/make.out 1-2

The four tests, built as `JudgeTests.bat` builds them (no optimisation), each run on its own five times. They are
timed in CPU time, the time the test program itself spent on the processor, so other work on the machine does not
count. Each time is a whole test program, start-up included, so it is more than the measuring program's:

@terminal renders/make.out 22-26

The plans are arithmetic on the CPU: nothing here is worth leaving out for time. The GPU test makes and copies ten
images, and takes longer than each sweep of 6784 images. So Step 11's test takes a sample, one format of each kind, and
leaves the whole sweep to the CPU.

## Step 4 · The rules being checked {background}

`PlanUpload` keeps two rules about where a region starts in the buffer, both for `vkCmdCopyBufferToImage`:

| VUID number | The rule |
|---|---|
| 07975 | "If dstImage does not have either a depth/stencil format or a multi-planar format, then for each element of pRegions, bufferOffset must be a multiple of the texel block size" |
| 07978 | "If dstImage has a depth/stencil format, the bufferOffset member of any element of pRegions must be a multiple of 4" |

(The Vulkan 1.4.357 registry's words.) [Lesson 51](lesson:51#step-6), Step 6 met 07975 among a compressed copy's block
rules. Each level starts at the end of the one before, rounded up to its rule. A level of whole blocks is always a
multiple of the block's bytes, so for a format without depth or stencil the rounding never shifts a level. For a depth
or stencil format it can: `D16_UNORM`'s level 0 above ends at byte 182, which is not a multiple of 4, so level 1 starts
at 184. And sizes count whole blocks: the 2 by 2 and 1 by 1 levels of a compressed image still take a block each
([Lesson 51](lesson:51#step-2), Step 2).

## Step 5 · What a test of one case misses {background}

A script on the course's machine, not in your copy, narrows this lesson's four tests to `R8G8B8A8_UNORM`, 256 by 256,
one [[layer]]. The GPU test asks for 1 format made, not 4. The narrow tests, judged:

@terminal renders/narrow.out 9-23

Every bug goes through. Each lives on an axis the narrow test does not move along. The one format has 4-byte texels, so
a level that is always aligned to 4 is right for it (bug 01). It is neither a depth format (bug 02) nor a compressed one
(bug 03). 256 by 256 is square, so halving its sides without a floor of 1 never reaches 0 (bug 04). With one
[[layer]], counting one [[layer]]'s bytes is right (bug 05).

## Step 6 · Report the case, not only the count {background}

A sweep checks thousands of cases, so its failure must say which one failed, or the failure cannot be run again. A
`CHECK` inside the loop would print a line for every failing case, thousands of them; one `CHECK` of a count alone says
how many, and not which. So each test here keeps going, counts the failures, keeps the first by name (the format, the
size, the [[layers]], the levels, and the level that broke), and reports once at the end. One message from this
lesson's tests, on bug 03 (`renders/perbug.out`):

@terminal renders/perbug.out 55-60

That names one image, and one level of it, to look at alone.

# Part 2 · Where the code goes

## Step 7 · Your file, and the judge as shipped {background}

Everything is in `testing\54-sweeps-and-edge-cases\`:

| File | What it is |
|---|---|
| `subject\PlanUpload.hpp` and `.cpp` | `PlanUpload(image)` and the rules it promises. Given; you do not change it. Read the header |
| `MyTests.cpp` | yours: four tests, each with its title, why it matters, a hint, and an empty body |
| `judge.txt`, `planted\` | one world, this GPU, and five bugs. Read them after the judge has named them |

Keep the titles: the judge's report and this page name the tests by them. A test is `FRG_TEST(title, why, hint)`, and
inside it `CHECK_MESSAGE(condition, message)` records a failure with its message and goes on, while `REQUIRE_MESSAGE`
ends the test where it fails ([Lesson 52](lesson:52#step-7), Step 7). The first three tests need no GPU: the plans are
arithmetic. The fourth is a GPU test, with Lesson 52's frame, shown again in Step 11.

`PlanUpload` calls your framework, so the judge runs only once `TestEngine.bat 51` has passed. As shipped, every test is
empty. From the course folder:

```
JudgeTests.bat 54
```

@terminal sim/step-0.txt 7-23

An empty test passes on the correct code, and on every bug too, so none of the five is caught.

# Part 3 · Write the tests

## Step 8 · Every region keeps the rules {think sim=8}

"PlanUpload keeps every region to the copy rules, for every format" sweeps every image and checks every region against
Step 4's two rules. `PlanUpload` takes an `ImageDesc` ([Lesson 26](lesson:26#step-16), Step 16) and returns a `Result`
holding an `UploadPlan`: `regions`, one `VkBufferImageCopy` per level, and `totalBytes`. One image:

```
ImageDesc rgb;                                   // 2D, R8G8B8A8_UNORM, 1 layer, 1 level
rgb.format = VK_FORMAT_R8G8B8_UNORM;             // 3 bytes a texel
rgb.extent = {13u, 7u};
rgb.mipLevels = MipLevelCount(rgb.extent);       // 4: 13 x 7, 6 x 3, 3 x 1, 1 x 1
Result<UploadPlan> plan = PlanUpload(rgb);       // bufferOffset 0, 273, 327, 336; totalBytes 339
std::vector<std::string> broken = CopyRegionProblems(rgb, plan->regions[2]);   // empty: 327 is a multiple of 3
```

`MipLevelCount` ([Lesson 26](lesson:26#step-12), Step 12) counts the whole chain. `CopyRegionProblems`
([Lesson 51](lesson:51#step-9), Step 9) lists the block rules a region breaks, 07975 among them, and leaves depth and
stencil formats to 07978, which it does not check. `FindFormat` and `AllFormats()` (`FormatTable.hpp`, given in
[Lesson 49](lesson:49#step-8)) give a format's `FormatInfo`, and the whole table: its `components[i].name` is a letter,
`'D'` for depth and `'S'` for stencil.

**The contract.** The whole sweep covers every format of the table but the three that hold both depth and stencil, the
eight sizes, 1 and 6 [[layers]], one level and the whole chain. The test fails unless no region breaks 07975 or, for a
format with a depth or stencil component, 07978. It fails once, with how many regions did and the first by name. A
combined depth-stencil format must be refused, with `InvalidArgument`.

Further cases, the whole chain, one [[layer]]:

| Version | `R8G8B8_UNORM` 13 x 7 | `D16_UNORM` 13 x 7 |
|---|---|---|
| correct | 0, 273, 327, 336 | 0, 184, 220, 228 |
| bug 01, aligns every level to 4 | 0, 276, 332, 344: regions 2 and 3 break 07975 | the same as correct |
| bug 02, aligns depth and stencil to the block | the same as correct | 0, 182, 218, 224: `CopyRegionProblems` finds nothing; 182 breaks 07978 |

On bug 01's region 2, `CopyRegionProblems` says "bufferOffset 332 is not a multiple of the block's 3 bytes
(VUID-vkCmdCopyBufferToImage-dstImage-07975)". `PlanUpload` of `D24_UNORM_S8_UINT` gives `InvalidArgument`,
"VK_FORMAT_D24_UNORM_S8_UINT holds depth and stencil: each aspect is uploaded apart".

@byhand
Q: The sweep with one level only, never the whole chain. Which of bugs 01 and 02 does this test still catch?
A: Neither. A plan of one level has one region, at offset 0, which is a multiple of everything. Only a second level can start in the wrong place.
Q: Bug 01 on `R8G8B8_UNORM` 13 x 7: why is region 1, at 276, not reported?
A: 276 is 92 × 3, a multiple of 3 by chance. Regions 2 and 3, at 332 and 344, are not. A sweep over sizes finds what one lucky size hides.
Q: The 07978 check left out. Does the judge still catch bug 02?
A: Yes, but Step 9's test names it: its own walk puts `D16_UNORM`'s level 1 at 184, and bug 02's plan says 182 (`renders/perbug.out`, "without Step 8's 07978 check"). The check is what names the rule broken.
Q: The test reads `GetError().Code()` of the combined format's result without checking that it is an error. When is that wrong?
A: When `PlanUpload` wrongly returned a plan: a `Result` holding a value has no error to read ([Lesson 10](lesson:10)). Read the code only once the result is known to be an error.

**Also required.** Every image of the sweep must get a plan (`REQUIRE_MESSAGE`, naming the image and the error's
detail). The sweep holds only formats the table knows, and no combined one, so a refusal there is a bug. No planted bug
refuses one: checked only by reading.

**Write** the test in `MyTests.cpp`. Steps 9 and 10 sweep the same images: write the sweep once.

@details Need a reminder? A function handed to a function
`std::function<void(const ImageDesc&, const UploadPlan&)>` (header `<functional>`) holds any function of that shape.
`[&](const ImageDesc& image, const UploadPlan& plan) { ... }` is a lambda: a function with no name, written where it is
passed; `[&]` lets it change the caller's variables, such as a count. `std::ostringstream` (header `<sstream>`) builds a
string with `<<`, as `std::cout` prints one; `.str()` gives it.
@end

@nudge
Three tests sweep the same images. What would one function above the tests take, so that each test passes in only what
it does with each image and its plan?

@nudge
A name for each image is needed by every message. What does it hold, so that the image can be made again from it alone?

@nudge
`CopyRegionProblems` leaves depth and stencil to 07978. How does the test know an image's format has a depth or stencil
component?

@mine

@seen

## Step 9 · The levels follow one another {think sim=9}

"PlanUpload's levels follow one another, and the total is ImageBytes" works out, for every image of the sweep, where
each level must start and end, from the header's rule, and compares the plan with that. `D16_UNORM`, Step 1's image:

```
ImageDesc d16;
d16.format = VK_FORMAT_D16_UNORM;
d16.extent = {13u, 7u};
d16.mipLevels = MipLevelCount(d16.extent);          // 4
d16.aspect = AspectFromFormat(d16.format);          // VK_IMAGE_ASPECT_DEPTH_BIT
Result<UploadPlan> plan = PlanUpload(d16);          // bufferOffset 0, 184, 220, 228; totalBytes 230
const FormatInfo* info = FindFormat(d16.format);    // blockBytes 2, one component, 'D'
VkExtent3D one = MipExtent(ExtentOf(d16), 1u);      // 6 x 3 x 1
VkDeviceSize levelOne = LevelBytes(*info, one);     // 36: 18 texels of 2 bytes
Result<VkDeviceSize> bytes = ImageBytes(d16);       // 226: 182 + 36 + 6 + 2, every level, no padding
```

`MipExtent` and `ExtentOf` are [Lesson 48](lesson:48#step-9)'s, Step 9: a level's size, halved and never below 1.
`LevelBytes` and `ImageBytes` are [Lesson 51](lesson:51#step-8)'s, Step 8: one [[layer]] of a level, and the whole
image, in whole blocks. `AspectFromFormat` (Lesson 26, Step 12) gives the part of the image a format is used through:
depth here. The 4 bytes between `ImageBytes` and `totalBytes` are the padding: 182 rounded up to 184, and 226 to 228.

**The contract.** For every image of the sweep, the test fails unless:

- each region's `bufferOffset` is the end of the level before (0 for the first) rounded up to the alignment, 4 for a
  depth or stencil format and `blockBytes` for any other;
- each level ends `LevelBytes` × [[layers]] after its start;
- `totalBytes` is both the end of the last level and `ImageBytes` plus the padding.

One count, the first by name.

Further cases, the whole chain:

| Version | Image | `bufferOffset`s | `totalBytes` | `ImageBytes` |
|---|---|---|---|---|
| correct | `BC1_RGB_UNORM_BLOCK` 13 x 7, 1 [[layer]] | 0, 64, 80, 88 | 96 | 96 |
| bug 03, counts texels, not blocks | the same | 0, 48, 64, 72 | 72 | 96 |
| correct | `R8G8B8A8_UNORM` 4 x 4, 6 [[layers]] | 0, 384, 480 | 504 | 504 |
| bug 05, one [[layer]]'s bytes | the same | 0, 64, 80 | 84 | 504 |
| bug 05 | `R8G8B8A8_UNORM` 4 x 4, 1 [[layer]] | 0, 64, 80 | 84 | 84 |

BC1 keeps 8 bytes for each 4 by 4 block, so its level 0, 4 by 2 blocks, takes 64 bytes. Bug 03 counts 91 texels at 8
bytes per 16 texels, 45 bytes in integer division, and starts level 1 at 48, 45 rounded up to the block's 8.

@byhand
Q: The test checks `totalBytes == ImageBytes` with no padding. What happens on the correct code?
A: It fails on the correct code: `D16_UNORM` 13 x 7 with its chain gives 230 and 226, and every depth or stencil image whose levels need rounding fails the same way.
Q: For a format without depth or stencil, how large is the padding?
A: 0, always: each level is whole blocks, a multiple of `blockBytes`, so the end of one level is already a multiple of the alignment. Checked here over the whole sweep.
Q: Why must the test compute each start itself, rather than check that each region starts after the one before ends?
A: Bug 02 starts `D16_UNORM`'s level 1 at 182, right after level 0 ends: after it, but not where the rule puts it. Only the start worked out from the rule, 184, shows it.
Q: `(end + align - 1) / align * align` with `end` 182 and `align` 4. What is it?
A: 184: 185 / 4 is 46 in integer division, and 46 × 4 is 184. With `end` 184 it stays 184.

**Also required.** An `ImageBytes` that returns an error counts as a problem, and its value is never read. No planted
bug makes it fail: checked only by reading.

**Write** the test.

@nudge
Two numbers walk with the regions, both `VkDeviceSize` from 0. One is the end so far. What is the other, and which
comparison at the end needs it?

@nudge
The format's `FormatInfo` is needed for both the alignment and `LevelBytes`. Where does it come from, and can it be null
for an image of the sweep?

@mine

@seen

## Step 10 · The extents, down to 1 x 1 {quick sim=10}

"PlanUpload's extents are each level's, down to 1 x 1, for thin images too" checks that every region covers its whole
level, and the right one. A thin image's levels, with `MipExtent`'s floor of 1 and without it:

@figure floor

In code:

```
ImageDesc strip;
strip.extent = {256u, 4u};
strip.mipLevels = MipLevelCount(strip.extent);      // 9: 256 halves 8 times to 1
Result<UploadPlan> plan = PlanUpload(strip);        // 9 regions, levels 0 to 8
VkExtent3D three = plan->regions[3].imageExtent;    // 32 x 1 x 1
VkExtent3D want = MipExtent(ExtentOf(strip), 3u);   // 32 x 1 x 1: 4 halved three times is 0, and the floor is 1
VkImageSubresourceLayers where = plan->regions[3].imageSubresource;
    // where: aspectMask VK_IMAGE_ASPECT_COLOR_BIT, mipLevel 3, baseArrayLayer 0, layerCount 1
```

**The contract.** For every image of the sweep, the test fails unless the plan has one region per mip level, and each
region k has:

- `MipExtent`'s extent at level k (width, height and depth);
- mip level k;
- the format's aspect;
- every [[layer]] from [[layer]] 0.

One count, the first by name.

Further cases, bug 04, which halves each side with no floor: `strip`'s levels 3 to 8 are 32 x 0 down to 1 x 0. Level 2
of 3 x 5 is 0 x 1, and level 3 of 13 x 7 is 1 x 0. A region of 0 rows copies nothing. Every size of the sweep that is
not square shows it at its last levels; a square one never does, since both sides reach 1 together.

**Write** the test.

@mine

@seen

## Step 11 · A sample on the GPU {think sim=11}

"A sample of formats goes to the GPU and back unchanged, every level" copies a few images in with their plans and out
again. The CPU sweep checks the plans against the rules as this course reads them. On the GPU, the validation layer
checks each copy against its own reading of the rules, and the bytes that come back show where each level went. Copies
cost more than plans (Step 3), so it samples eleven formats, one of each block size 1, 2, 3, 4, 8, 12 and 16 bytes and
of each kind. They are `R8_UNORM`, `R8G8_UNORM`, `R8G8B8_UNORM`, `R8G8B8A8_UNORM`, `R16G16B16A16_UNORM`,
`R32G32B32_SFLOAT`, `R32G32B32A32_UINT`, `BC1_RGB_UNORM_BLOCK`, `BC7_UNORM_BLOCK`, `D16_UNORM` and `S8_UINT`, each
13 x 7 with its whole chain and 2 [[layers]]. Which of them this GPU can make
(`CheckImageSupport`, [Lesson 50](lesson:50#step-11), Step 11, as the test asks):

@terminal renders/make.out 3-15

The test has Lesson 52's frame:

- `FRG_REQUIRE_GPU()` first;
- a `FRG::Test::ValidationWatch` that counts validation errors from where it is made;
- the kit (`FRG::Test::MakeKit()`: your device, allocator and command pool) inside a block;
- `FRG_CHECK_NO_VALIDATION_ERRORS(watch)` after it.

Two functions of `frg/tests/GpuKit.hpp` are new here:
`FRG::Test::MakeBuffer` makes a mapped buffer, and `FRG::Test::Run` records your commands, submits them and waits. One
image, `S8_UINT`, 1 byte a texel, its levels aligned to 4 (07978), there and back:

```
ImageDesc s8;
s8.format = VK_FORMAT_S8_UINT;
s8.extent = {13u, 7u};
s8.arrayLayers = 2u;
s8.mipLevels = MipLevelCount(s8.extent);            // 4
s8.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
s8.aspect = AspectFromFormat(s8.format);            // VK_IMAGE_ASPECT_STENCIL_BIT
Result<void> canMake = CheckImageSupport(kit->gpu.device.PhysicalHandle(), s8);   // nothing in it: it can be made
Result<UploadPlan> upload = PlanUpload(s8);         // bufferOffset 0, 184, 220, 228; totalBytes 230
Result<Image> image = Image::Create(kit->gpu.device, *kit->allocator, s8);         // made
Buffer source = FRG::Test::MakeBuffer(*kit, upload->totalBytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
Buffer back = FRG::Test::MakeBuffer(*kit, upload->totalBytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
std::vector<uint8_t> sent(upload->totalBytes);
std::mt19937 random(54u);
for (uint8_t& x : sent) x = uint8_t(random());      // sent[182], sent[183]: 240, 109, the padding after level 0
std::memcpy(source.MappedData(), sent.data(), sent.size());
std::memset(back.MappedData(), 0, sent.size());
Result<void> flushed = source.Flush();              // nothing in it
FRG::Test::Run(*kit, [&](VkCommandBuffer commands) {
    TransitionImage(commands, image->Handle(), s8.aspect, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    vkCmdCopyBufferToImage(commands, source.Handle(), image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                           uint32_t(upload->regions.size()), upload->regions.data());
    TransitionImage(commands, image->Handle(), s8.aspect, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                    VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    vkCmdCopyImageToBuffer(commands, image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, back.Handle(),
                           uint32_t(upload->regions.size()), upload->regions.data());
    RecordHostReadBarrier(commands, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
});                                                 // ran, with no validation error
Result<void> invalidated = back.Invalidate();       // nothing in it
const uint8_t* got = static_cast<const uint8_t*>(back.MappedData());
int levelOne = std::memcmp(got + 184, sent.data() + 184, 36);   // 0: level 1's 6 x 3 x 2 bytes came back
    // got[182], got[183]: 0, 0: the padding is not copied
```

The usages, the layouts and the barriers are the copy's rules, met in Lesson 26. `TransitionImage` (Step 14)
[[moves]] the image through its aspect to the layout each copy needs. Its barrier also makes the first copy's writes
visible to the second. `RecordHostReadBarrier` (Step 15) makes the copy's writes visible to the CPU. `Flush` and
`Invalidate` ([Lesson 16](lesson:16#step-13), Step 13) are for memory that is not coherent. `MemoryUsage::HostVisible`
is memory the CPU writes for the GPU to read, `HostCached` memory the CPU reads back ([Lesson 11](lesson:11#step-5),
Step 5). `std::memset(p, 0, n)` sets `n` bytes to 0, and `std::memcmp(a, b, n)` gives 0 when the `n` bytes match
(header `<cstring>`). Random bytes: a level copied to or from the wrong place brings back other bytes.

@figure compare

**The contract.** For each of the eleven formats:

- a format `CheckImageSupport` refuses with `NotSupported` is left out, and any other error fails the test;
- before any copy, the test's own arithmetic checks the plan. The checks: as many regions as levels, each the whole of
  its level and tightly packed, `bufferRowLength` and `bufferImageHeight` 0, each level's `LevelBytes` × [[layers]]
  inside `totalBytes`, no copy rule broken. A plan that fails is a problem and is not copied;
- each format made is copied there and back, and each level's bytes must come back the same.

One count, the first by name; a line saying how many of the 11 were made, printed with `MESSAGE(...)`, which fails
nothing; at least 4 made.

Further cases, the test on each planted bug (`renders/perbug.out`):

| Version | What the test does |
|---|---|
| bug 01 | passes: it also moves `R8_UNORM`'s levels, but onto multiples of 4, which break no rule for 1-byte texels; only the 3-byte format's levels break one, and this GPU cannot make it |
| bug 02 | `S8_UINT`'s region 1 breaks a copy rule, so it is not copied: 1 problem |
| bug 03 | 2 problems, the first `BC1_RGB_UNORM_BLOCK`'s level 2, which ends past the plan's `totalBytes` of 128 |
| bug 04 | 10 problems, the first `R8_UNORM`'s region 3, not the whole of level 3; 0 formats made, `got: 0 >= 4` |
| bug 05 | 10 problems, the first `R8_UNORM`'s level 0, which ends past the plan's `totalBytes` of 113; 0 made |

The judge never names this test: on every bug it catches, a test above it in your file fails first (Step 12). It is
there for what no planted bug does, a CPU test whose reading of the rules is wrong.

@byhand
Q: The test compares the two buffers whole, `std::memcmp(got, sent.data(), 230)`. What does that give on the correct code?
A: Not 0, so the test would fail: bytes 182 and 183 came back 0, 0 where 240, 109 were sent, and 226 and 227 the same way (`renders/padding.out`). The padding is in no region, so the copy never touches it. Compare each level at its offset, its bytes only.
Q: Both transitions through `VK_IMAGE_ASPECT_COLOR_BIT` instead of the format's aspect. What does the judge say?
A: The test fails on the correct code, at `D16_UNORM`, the first depth format of the sample. The layer stops the submission. It says the command buffer expects the depth aspect of mip level 3, array layer 1 to be in `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`, where it is still `VK_IMAGE_LAYOUT_UNDEFINED`. (Validation layer 1.4.357; the run "with both transitions through VK_IMAGE_ASPECT_COLOR_BIT" in `renders/perbug.out`.) A barrier through `COLOR` [[moves]] no depth texel.
Q: The test fails whenever `CheckImageSupport` refuses a format. What happens here, on the correct code?
A: It fails: this GPU cannot make `R8G8B8_UNORM` an image ([Lesson 50](lesson:50#step-1), Step 1; the `R8G8B8_UNORM` line above). Only `NotSupported`, the device's answer, means "left out".
Q: "Inside `totalBytes`" checked as `offset + levelBytes > totalBytes`. Which plan gets through?
A: One whose offset is near the largest 64-bit number: offset 2^64 - 8 with 16 bytes wraps round to 8, which is not more than 230. Two comparisons cannot wrap: the offset against `totalBytes`, then the level's bytes against what is left after it ([Lesson 15](lesson:15#step-2), Step 2 checks a write the same way).

**Also required.** `canMake`'s error code is read only when it is an error, and a plan, an image and a flush or
invalidate that fail stop the test (`REQUIRE_MESSAGE`, `REQUIRE`). The course's GPU has only coherent memory
([Lesson 16](lesson:16#step-5), Step 5), so a missing `Flush` or `Invalidate` passes here: checked only by reading. The
floor of 4 is this course's choice. Lesson 50, Step 4's tables promise features of some of the eleven on every device
(`R8G8B8A8_UNORM` and `D16_UNORM` among them). But `CheckImageSupport` also asks the limits of this kind of image, which
those tables do not cover.

**Write** the test.

@details Need a reminder? Random bytes that repeat
`std::mt19937 random(54u);` (header `<random>`) is a generator from the seed 54; each `random()` gives its next 32-bit
number, the same sequence for that seed with every compiler. `uint8_t(random())` keeps its low 8 bits. A failure can
then be run again with the same bytes.
@end

@nudge
What may stop the test, and what is only a problem to count? A format the device cannot make, a plan that is wrong, a
buffer that could not be made: which is which?

@nudge
`levelBytes` is worked out while the plan is checked. Where else does the test need each level's bytes?

@mine

@seen

# Run the judge

## Step 12 · Run the judge {quick}

```
JudgeTests.bat 54
```

@tests
PlanUpload keeps every region to the copy rules, for every format | the alignment rules; fails on bugs 01 and 02, and is the first to fail on both
PlanUpload's levels follow one another, and the total is ImageBytes | the bytes; fails on bugs 01, 02, 03 and 05, and is the first to fail on 03 and 05
PlanUpload's extents are each level's, down to 1 x 1, for thin images too | the extents, the aspect and the first [[layer]]; fails on bug 04, the first to fail on it
A sample of formats goes to the GPU and back unchanged, every level | the GPU and the validation layer agree; fails on bugs 02, 03, 04 and 05, never the first

The bugs in the last column are every bug each test fails on (`renders/perbug.out`). The judge names, for each bug, only
the first test in your file that fails on it, and leaves each bug's whole run in
`testing\54-sweeps-and-edge-cases\build\bin\`, as `01-this.txt` to `05-this.txt` (the bug, then the world).

**Done when** the judge says PASS. The GPU test makes the formats this GPU can make: 10 of the 11 here (Step 11); on
another GPU, fewer or more.

@box At work
Drivers are tested with suites of named cases, so a failure says which case failed. The Vulkan conformance suite has a
group of buffer-to-image copy tests, `buffer_to_image` (in its source, `vktApiCopiesAndBlittingTests.cpp`); which
formats and sizes those tests sweep is not checked here.
@end

# Where this shows up next

- [Lesson 55](lesson:55) starts compute pipelines; Lesson 72, the testing track's next, tests what races and hazards
  do.
