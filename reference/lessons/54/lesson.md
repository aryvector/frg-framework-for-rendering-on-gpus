lesson: 54
title: Testing: sweeps and edge cases
emoji: 🧹
kind: Testing
time: about two hours: ten minutes of warm-up, twenty-five of reading with measurements, then four steps of tests, each judged.

# Warm-up

One fixit from Lesson 53, about ten minutes. A colleague's test of a mean allows one percent, "so the test is not flaky".
Before you open a hint, write down the bound Lesson 53 worked out for a sum of 256 floats in order.

@fixit 53a

# Before you start

@outcome
Tests that sweep: one check run over every value of the things that matter, formats, sizes, [[layers]], levels, with the
sizes chosen for their edges, and the first failure reported by name. In this lesson you write four tests of
`PlanUpload`, a small function given to you that lays out an image's levels in one upload buffer. Measured: how large
the sweep is and how long it takes, and which planted bugs a test of one format and one size lets through. Then the
judge runs your tests on the correct code and on five planted bugs.

**Time:** about two hours: ten minutes of warm-up, twenty-five of reading with measurements, then four steps of tests,
each judged.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One check, every case {background}

A [[layout]] that is right for `R8G8B8A8_UNORM` at 256 by 256 can be wrong for a 3-byte format, a depth format, a
compressed one, a thin image, or six [[layers]]. A test of one case says nothing about the others. A sweep runs the same
check over every combination of the things the code depends on, its axes:

@figure axes

Each axis is there because `PlanUpload` treats its values differently: the format's block size and kind set the
alignment and the bytes, the size sets the levels and the blocks, the [[layers]] multiply the bytes, the level count sets
how many regions there are. An axis whose values the code treats alike adds time and no cases.

## Step 2 · The edges, chosen on purpose {background}

A sweep's values are not random. Each size is in the list for an edge the code might get wrong:

@figure edges

The same goes for every axis: one [[layer]] and six; one level, and the whole chain, which reaches 1 by 1. What is left out
is left out on purpose too: a size of 0 is not an image (Vulkan requires every side to be at least 1), so there is
nothing to sweep there.

## Step 3 · Bounded run time {background}

A sweep must be fast enough to run every time the tests run. This one, measured on the course's machine:

@terminal renders/make.out 1-2

6784 images, 21624 regions, every one checked with Lesson 51's `CopyRegionProblems`, in under a twentieth of a second
of CPU time: the plans are arithmetic, on the CPU. That measurement is built with `-O1` and does only the check; the
tests you write are built as `JudgeTests` builds them, with no optimisation, and do more (a name for each image, a
`REQUIRE` for each plan). Those, timed on their own, the CPU time of each run (other work on the machine does not
count):

@terminal renders/make.out 22-25

Under a tenth of a second each, for the whole sweep: nothing here is worth leaving out for time. The GPU part is
different: each image made, filled and copied takes real work, so the GPU test (Step 11) takes a sample, one format
of each kind, and leaves the whole sweep to the CPU. The rule of thumb: sweep where it is cheap, sample where it is
not, and say which is which.

## Step 4 · The rules being checked {background}

`PlanUpload` keeps the copy's rules, which Lesson 51, Step 6 began. Two are about where a region starts in the buffer.
VUID-vkCmdCopyBufferToImage-dstImage-07975: if the image does not have a depth/stencil format, "bufferOffset must be a
multiple of the texel block size". And 07978: "If dstImage has a depth/stencil format, the bufferOffset member of any
element of pRegions must be a multiple of 4". The levels are laid one after another, so each level's start is the end
of the one before, rounded up to the rule: for a 3-byte format that is a multiple of 3, which 4 is not; for `D16_UNORM`,
whose block is 2 bytes, a multiple of 4. And the sizes count whole blocks, so the 2 by 2 and 1 by 1 levels of a
compressed image still take a block each (Lesson 51, Step 2).

## Step 5 · What a test of one case misses {background}

The same four tests, narrowed to `R8G8B8A8_UNORM`, 256 by 256, one [[layer]]:

@terminal renders/narrow.txt 14-22

Every bug goes through. The one format is a 4-byte one, so aligning everything to 4 is right for it (bug 01); it is
not a depth format (bug 02) or a compressed one (bug 03); 256 by 256 is square, so halving without a floor never
reaches 0 before 1 by 1 (bug 04); and with one [[layer]], counting one [[layer]]'s bytes is right (bug 05). Each bug lives on an
axis the narrow test does not move along.

## Step 6 · Report the case, not only the count {background}

A sweep checks thousands of cases, so its failure message must say which one failed, or the failure cannot be run
again. The tests here count the failures and keep the first by name: the format, the size, the [[layers]], the levels,
and the level that broke, which points straight at one image to debug. A `CHECK` inside the loop would print a line
for every failing case, thousands of them; one `CHECK` of a count alone would say how many, and not which.

# Part 2 · Where the code goes

## Step 7 · Your file, and the judge as shipped {background}

Everything is in `testing/54-sweeps-and-edge-cases/`:

- `subject/PlanUpload.hpp` and `.cpp`: the function under test, and the rules it keeps. Read the header.
- `MyTests.cpp`: yours. Four tests, each with its title, why it matters, and a hint, and an empty body. Keep the
  titles as they are: the judge's report and this page name the tests by them.
- `judge.txt` and `planted/`: one world, this GPU, and five bugs. Read them after the judge has named them.

As shipped, every test is empty, so every test passes, and the judge says what that misses:

```
REM Linux: ./JudgeTests.sh 54
JudgeTests.bat 54
```

@terminal sim/step-0.txt 6-22

# Part 3 · Write the tests

## Step 8 · Every region keeps the rules {think}

@job
Write "PlanUpload keeps every region to the copy rules, for every format" in `MyTests.cpp`. It plans every image of a
sweep (every format of the table except the combined depth-stencil ones, Step 2's sizes, one and six [[layers]], one
level and the whole chain) and checks every region of every plan against the copy's rules. If any region breaks one,
the test fails once, with how many did and the first by name. Then it checks the one promise the sweep leaves out: a
combined depth-stencil format is refused. The sweep is worth writing once, as a function the next two steps use too.

@idea
1. **No GPU, no kit.** The plans are arithmetic on the CPU (Step 3), and nothing in this test asks a device anything,
   so it needs neither `FRG_REQUIRE_GPU()` nor a kit. Leaving them out says what the test needs, and lets it run on a
   machine without a GPU too; under the judge, whose one world has a GPU, it changes nothing.
2. **One image of the sweep, described.** A small function makes an `ImageDesc` (Resources/Image.hpp, Lesson 26) from
   a format, a size, a [[layer]] count and whether to have the whole chain. `MipLevelCount` (Lesson 26, Step 12) gives the
   whole chain's level count for an extent, and `AspectFromFormat` (the same step) the aspect a format is used through.
   The usage is transfer source and destination, which Step 11's copies need.
3. **A name for each image.** Step 6: a failure must say which image, so that it can be run again. A second function
   writes the format's name (`NameOf`, Core/VkNames.hpp, given in Lesson 05, Step 16, gives it as text), the size, the
   [[layers]] and the levels.
4. **The axes, as a function.** `AllFormats()` (FormatTable.hpp, given in Lesson 49) lists every format the table
   knows, each a `FormatInfo` with its components, named by letter, and its `blockBytes`. The sweep takes each of them
   but the combined depth-stencil ones (the header refuses those), with Step 2's eight sizes, 1 and 6 [[layers]], one
   level and the whole chain. For each image, `PlanUpload` gives a plan in a `Result`, or an error; the sweep hands the
   image and its plan to a function it is given. Three tests then share one set of axes, and a size added to the list is
   added to all three.
5. **Check each region with what is already written.** `CopyRegionProblems` (Lesson 51, Step 9) gives the list of
   block rules a region breaks, 07975 among them, empty when it keeps them all. It leaves depth and stencil to 07978
   (Step 4), so this test adds that one: for a format with a depth or stencil component, an offset that is not a
   multiple of 4 is a problem too.
6. **Count, keep the first, report once.** Step 6: a `CHECK` inside the loop would print a line for each of thousands
   of regions; one check of a count, with the first by name, says how many and which.
7. **The promise the sweep leaves out.** A combined depth-stencil format must be refused, with `InvalidArgument`: one
   image of one, planned on its own. Its error's code is read only when it is an error.

@plan
1. Above the tests, in an unnamed namespace, write the function that describes an image: given a format, a width, a
   height, a [[layer]] count and whether to have the whole chain, an `ImageDesc` with that format, extent and [[layers]];
   its mip levels `MipLevelCount` of the extent for the whole chain, otherwise 1; its usage
   `VK_IMAGE_USAGE_TRANSFER_SRC_BIT` and `VK_IMAGE_USAGE_TRANSFER_DST_BIT`; its aspect `AspectFromFormat` of the format.
2. A function that names an image: `NameOf` of its format, its width and height, its [[layers]] and its levels, in one
   string (a `std::ostringstream` builds it).
3. A function that says whether a `FormatInfo` has a component named D or S.
4. The sweep: a function given what to do with each image and its plan. For each format of `AllFormats()`, skip it if
   it has both a D and an S component. For each of the eight sizes, for 1 and 6 [[layers]], for one level and the whole
   chain: describe the image, call `PlanUpload`, and `REQUIRE_MESSAGE` that it gave a plan, the message the image's name
   and the error's detail. Hand the image and the plan to the function, and count the image. Return the count.
5. In the test, a count of bad regions and a string for the first. Call the sweep with a lambda that captures both by
   reference. For each region of the plan, ask `CopyRegionProblems`; find the format's `FormatInfo` with `FindFormat`,
   and if it has a depth or stencil component and the region's offset is not a multiple of 4, add a problem naming 07978.
   If the region has problems, count it, and if it is the first, keep the image's name, the level and the first problem.
6. One `CHECK_MESSAGE` that the count is 0; its message: how many regions, of how many images, and the first.
7. Then describe `VK_FORMAT_D24_UNORM_S8_UINT`, 16 by 16, one [[layer]], one level, and call `PlanUpload`.
   `CHECK_MESSAGE` that it is an error; only if it is, `CHECK` that its code is `ErrorCode::InvalidArgument`.

@rules
the formats: every one of `AllFormats()` except those with both a depth (D) and a stencil (S) component | the header refuses the combined formats, so the sweep leaves them out and the promise is checked once, below. The rules depend on the block size and the kind (Step 4): bug 01 shows only on a format whose block is not 4 bytes, and bug 02 only on a depth or stencil format (Step 5's narrow run lets both through). That leaves 212 formats (Step 3's run).
the sizes 1 × 1, 3 × 5, 4 × 4, 13 × 7, 64 × 1, 1 × 64, 256 × 4 and 256 × 256; [[layers]] 1 and 6; `mipLevels` 1, or `MipLevelCount` of the extent | each value is there for an edge (Step 2's figure), and the planted bugs show on some of them only: an alignment mistake only from level 1 on (level 0 starts at 0), so only with the whole chain; bug 05 only with more than one [[layer]]; bug 04 only on a size that is not square, with the whole chain (Steps 9 and 10, whose tests share this sweep). 212 formats × 8 sizes × 2 × 2 is Step 3's 6784 images.
each image's usage is `TRANSFER_SRC` and `TRANSFER_DST`, and its `aspect` is `AspectFromFormat(format)` | the same description serves Step 11, which copies into the image and out of it: a copy needs those usages (VUID-vkCmdCopyBufferToImage-dstImage-00177, VUID-vkCmdCopyImageToBuffer-srcImage-00186). The aspect makes the description the image's own: Lesson 48's `MakeBufferImageCopy`, which `PlanUpload` calls, reads `ImageDesc::aspect`, and a `D16_UNORM` image described as `COLOR` would be wrong for any code that reads it. No view is made from these images (a view needs a usage such as `SAMPLED`, VUID-VkImageViewCreateInfo-image-04441, and `Image::Create` makes one only then), and no test reads the field: `PlanUpload` sets each region's aspect from the format itself. Checked only by reading it.
every image of the sweep must have a plan: `REQUIRE_MESSAGE`, with the image's name and the error | the header refuses only a format the table lacks and a combined depth-stencil one, and the sweep has neither, so any refusal is a bug; and reading the value of a `Result` that holds an error is a bug (Result.hpp). No planted bug refuses an image of the sweep: checked only by reading it.
for each region, `CopyRegionProblems(desc, region)`; and when the format has a depth or stencil component, an offset that is not a multiple of 4 is a problem too, naming 07978 | Step 4's two rules: VUID-vkCmdCopyBufferToImage-dstImage-07975 for the block, which `CopyRegionProblems` (Lesson 51, Step 9) checks and leaves depth and stencil to 07978, which the test adds. The judge catches bug 01 with the first and bug 02 with the second (What you see now). The levels test of Step 9 catches bug 02 too, from the other side (a level that starts where the rule does not put it), so the judge passes your tests even without the 07978 check (run here, in this lesson's renders/perbug.out: bug 02 is then named by the levels test); the check is what names the rule, 07978, in the message.
`D24_UNORM_S8_UINT`, 16 by 16, one [[layer]], one level: `PlanUpload` must return an error, and its code must be `ErrorCode::InvalidArgument`, read only when it is an error | the header's promise: each aspect of a combined format is copied apart. A `Result`'s `GetError()` is undefined when it holds a value (Result.hpp). No planted bug plans a combined format: checked only by reading it.

@checks

@hint
`AllFormats()` and `FindFormat(format)` are in `FormatTable.hpp` (given in Lesson 49): a `FormatInfo` has
`componentCount`, `components[i].name` (a `char`: `'D'`, `'S'`, `'R'` ...), `blockBytes` and `format`. `NameOf(format)`,
in `VkNames.hpp`, gives a format's name. `CopyRegionProblems(image, region)` (Lesson 51, Step 9) returns a
`std::vector<std::string>`, empty when the region is fine. A sweep that takes a
`std::function<void(const ImageDesc&, const UploadPlan&)>` is given a lambda that captures the count and the first
message by reference, `[&]`.

@pseudo
Shape(format, width, height, layers, fullChain):
    an ImageDesc: format, extent {width, height}, arrayLayers = layers,
    mipLevels = MipLevelCount(extent) if fullChain, else 1,
    usage TRANSFER_SRC | TRANSFER_DST, aspect = AspectFromFormat(format)

Name(desc): "<format name> <w> x <h>, <layers> layer(s), <levels> level(s)"
DepthOrStencil(info): a component named 'D' or 'S'

Sweep(each):
    sizes = 1x1, 3x5, 4x4, 13x7, 64x1, 1x64, 256x4, 256x256
    for each format f of AllFormats():
        skip f if it has both a 'D' and an 'S' component
        for each size, for layers in 1 and 6, for full in no and yes:
            desc = Shape(f.format, size, layers, full)
            plan = PlanUpload(desc)
            REQUIRE_MESSAGE plan: "<Name(desc)>: <the error's detail>"
            each(desc, plan); images += 1
    return images

test "PlanUpload keeps every region to the copy rules ...":
    bad = 0, first = ""
    images = Sweep(for each region k of the plan:
        problems = CopyRegionProblems(desc, region)
        if DepthOrStencil and bufferOffset % 4 != 0:
            add "bufferOffset N is not a multiple of 4 (07978)"
        if problems: if bad is 0, first = name, level k, problems[0]
                     bad += 1)
    CHECK_MESSAGE bad == 0: "<bad> regions break a rule, of
        <images> images; the first: <first>"
    refused = PlanUpload(Shape(D24_UNORM_S8_UINT, 16, 16, 1, no))
    CHECK_MESSAGE refused is an error
    if it is: CHECK its code == InvalidArgument

@mine

@seen

## Step 9 · The levels follow one another {think}

@job
Write "PlanUpload's levels follow one another, and the total is ImageBytes". Over the same sweep, the test works out
for itself where each level must start and where it ends, from the header's rule, and compares the plan with that.
Then it checks the plan's `totalBytes` two ways: against the end of the last level, and against Lesson 51's
`ImageBytes` plus the padding the rounding put between levels. Every problem is counted, and the first named.

@idea
1. **The same sweep.** Step 8's function, given what to do with each image and its plan; the format's `FormatInfo`
   from `FindFormat` (FormatTable.hpp, given in Lesson 49, Step 8), which gives a pointer to the format's entry in the
   table, null only for a format the table does not know (every format of the sweep comes from the table).
2. **The alignment, from the rules.** 4 for a format with a depth or stencil component, the block size for any other
   (Step 4).
3. **Lay the levels out yourself.** As the header says: each level starts at the end of the one before, rounded up to
   the alignment, and holds its bytes for every [[layer]]. `MipExtent` (Lesson 48, Step 9) gives a level's extent from
   the image's, which `ExtentOf` (the same step) gives; `LevelBytes` (Lesson 51, Step 8) the bytes of one [[layer]] of
   it, in whole blocks. A plan that starts a level in the wrong place, or counts a level's bytes wrongly, then disagrees
   with the test's own walk.
4. **Keep the padding.** The bytes the rounding skipped, added up as the walk goes: the second path below needs them.
5. **A second, independent path to the size.** `ImageBytes` (Lesson 51, Step 8) gives the image's bytes, every level
   and [[layer]], in a `Result`, or an error. With the padding added, it must equal the plan's `totalBytes`, and so must
   the end of the test's own last level.
6. **One count for every problem.** Starts and totals alike, the first kept by name, and one check at the end (Step
   6).

One image of the sweep, `D16_UNORM` at 13 by 7 with its whole chain, as the correct `PlanUpload` lays it out:

@terminal renders/make.out 16-21

@figure levels

@plan
1. A count of problems and a string for the first; a problem counts one, and keeps its message if it is the first.
2. Call Step 8's sweep with a lambda. In it, find the format's `FormatInfo` with `FindFormat`. The alignment is 4 if it
   has a depth or stencil component (Step 8's function), otherwise its `blockBytes`.
3. Two numbers from 0, both `VkDeviceSize`: the end so far, and the padding.
4. For each region k: the start is the end rounded up to a multiple of the alignment; add the start less the end to the
   padding. If the region's offset is not the start, that is a problem, naming the image, the level, the offset and the
   start. Then the end is the start plus `LevelBytes` of the level's extent (`MipExtent` of `ExtentOf` the image, at
   level k) times the [[layers]].
5. After the regions, call `ImageBytes` with the image. If it failed, or the plan's `totalBytes` is not the end, or not
   the bytes plus the padding, that is a problem, naming the image, `totalBytes`, the end, the bytes (or the error's
   detail) and the padding.
6. After the sweep, one `CHECK_MESSAGE` that there are no problems, naming how many and the first.

@rules
the alignment is 4 for a format with a depth or stencil component, and the format's `blockBytes` for any other | VUID-vkCmdCopyBufferToImage-dstImage-07978 for depth and stencil, 07975 for the rest (Step 4). 07975 is not a rule for depth or stencil formats; 07978 is, and since their block sizes divide 4 (`D16_UNORM` 2, `S8_UINT` 1, the others 4), an offset that keeps 07978 is a multiple of the block too.
each region's `bufferOffset` must be the end of the level before (0 for the first) rounded up to the alignment | the header: "each starts at the first offset after the one before that keeps the rules". The test computes where a level must start from the rule, not from the plan: a level that starts early overwrites the one before it. This test fails on bugs 01 and 02 too, which Step 8's names first (Step 12's table).
each level ends `LevelBytes` of its extent, times the [[layers]], after its start | the header: every level of every [[layer]], "counted in whole blocks (Lesson 51's LevelBytes)". A plan that counts one [[layer]] is short by the rest, and only six [[layers]] show it (bug 05); a compressed level counted in texels shows too (bug 03). The judge catches both with this test (What you see now).
`totalBytes` must equal the end of the last level, and `ImageBytes(desc)` plus the padding; an `ImageBytes` that returns an error is a problem, never read | the header: "totalBytes ends after the last". `ImageBytes` is Lesson 51's own count of the image's bytes, from a different path: the two must agree, apart from the rounding between levels. In the figure: 230 = 226 + 4. Reading the value of a `Result` that holds an error is a bug (Result.hpp), and an image of the sweep that `ImageBytes` cannot size is a disagreement, not a reason to skip the check; no planted bug makes it fail, so that part is checked only by reading it.

@checks This test also fails on bugs 01 and 02, which Step 8's test already catches: the judge names only the first test in your file that fails on a bug (Step 12).

@hint
`LevelBytes(format, extent)` takes a `FormatInfo` and a `VkExtent3D`; `MipExtent(extent, level)` and `ExtentOf(desc)` are
Lesson 48, Step 9's. `ImageBytes(desc)` returns a `Result<VkDeviceSize>`. To round `end` up to a multiple of `align`:
`(end + align - 1) / align * align`, all in `VkDeviceSize`.

@pseudo
test "PlanUpload's levels follow one another ...":
    bad = 0, first = ""
    Sweep(for each image desc and its plan:
        f = FindFormat(desc.format)
        align = 4 if DepthOrStencil(f) else f.blockBytes
        end = 0, padding = 0
        for each region k:
            start = end rounded up to a multiple of align
            padding += start - end
            if region k's bufferOffset != start:
                a problem: "<name>, level k at <offset>, not <start>"
            end = start + LevelBytes(f, MipExtent(ExtentOf(desc), k))
                          * desc.arrayLayers
        bytes = ImageBytes(desc)
        if bytes failed, or totalBytes != end,
           or totalBytes != bytes + padding:
            a problem: name, totalBytes, end, ImageBytes and padding)
    CHECK_MESSAGE bad == 0: "<bad> problems; the first: <first>"
(a problem: if bad is 0 keep its message as first; bad += 1)

@mine

@seen

## Step 10 · The extents, down to 1 x 1 {quick}

@job
Write "PlanUpload's extents are each level's, down to 1 x 1, for thin images too". Over the same sweep, every plan
has one region per level, and every region covers its whole level: the extent `MipExtent` gives for it, its own mip
level, every [[layer]] from the first, and the format's aspect. Every problem is counted, and the first named.

@idea
1. **The same sweep.** Step 8's function, with a lambda for each image and its plan.
2. **One region per level.** The header promises one region for each mip level, in level order: count them first.
3. **What each level should be.** `MipExtent` (Lesson 48, Step 9) gives each level's size, floor of 1 included, from
   the image's extent (`ExtentOf`, the same step). Each region is compared with it, and with its own level and every
   [[layer]].
4. **The edge is any image that is not square.** On a square image both sides reach 1 together, so a halving with no
   floor never shows; on any other the shorter side runs out first. On 256 by 4 that is from level 3 on (the figure);
   even 3 by 5 and 13 by 7 have a last level of no rows.
5. **Where it goes, too.** The aspect must be the format's (`AspectFromFormat`, Lesson 26, Step 12) and the first
   [[layer]] 0: the header promises both.
6. **One count, the first by name.** As in Steps 8 and 9.

@figure floor

@plan
1. A count of problems and a string for the first, as in Step 9.
2. Call Step 8's sweep with a lambda. If the plan's regions are not as many as the image's mip levels, that is a
   problem, naming the image and how many regions it has.
3. For each region k: the level's extent is `MipExtent` of `ExtentOf` the image, at level k. The region is the level
   when its extent's width, height and depth are those, its mip level is k, and its [[layer]] count is the image's.
   If it is not, that is a problem, naming the image, the level, the region's width and height and the level's.
4. Otherwise, if its aspect is not `AspectFromFormat` of the format, or its first [[layer]] is not 0, that is a problem,
   naming both, and what they should be.
5. After the sweep, one `CHECK_MESSAGE` that there are no problems, naming how many and the first.

@rules
as many regions as `mipLevels` | the header: one region per mip level, in level order. No planted bug changes the count: checked only by reading it.
region k's `imageExtent` is `MipExtent(ExtentOf(desc), k)`, width, height and depth; its `imageSubresource.mipLevel` is k; its `layerCount` is the image's `arrayLayers` | the header: "each region covers its level whole: MipExtent of the image at that level, every layer". A halving without a floor reaches 0 rows on a thin image before the other side reaches 1, and a region of 0 rows copies nothing (bug 04). Every size of the sweep that is not square shows it at its last levels: 3 x 5 (level 2 is 0 x 1), 13 x 7 (level 3 is 1 x 0), 64 x 1, 1 x 64 and 256 x 4; the thin ones, in Step 2's list for this, show it plainest, from level 1 or 3 on. That is also why Step 11's 13 x 7 image fails on bug 04 (Step 12's table). The judge catches bug 04 with this test (What you see now); no planted bug changes the level or the [[layer]] count.
its `aspectMask` is `AspectFromFormat(format)` and its `baseArrayLayer` 0 | the header promises the format's aspect (Lesson 26's `AspectFromFormat`) and every [[layer]]: a plan that left the aspect `COLOR` for `D16_UNORM`, or started at [[layer]] 1, would otherwise be seen only by the GPU sample of Step 11, and only on a device that can make that format. No planted bug breaks these two: checked only by reading it.

@checks

@hint
A `VkBufferImageCopy` has `imageExtent` (a `VkExtent3D`) and `imageSubresource`, with `aspectMask`, `mipLevel`,
`baseArrayLayer` and `layerCount`. `MipExtent` returns a `VkExtent3D`: compare its depth too.

@pseudo
test "PlanUpload's extents are each level's ...":
    bad = 0, first = ""
    Sweep(for each image desc and its plan:
        if the plan has not mipLevels regions: a problem
        for each region k:
            want = MipExtent(ExtentOf(desc), k)
            same = imageExtent == want (width, height, depth)
                   and mipLevel == k and layerCount == arrayLayers
            if not same: a problem: "<name>, level k: <w> x <h>,
                         not <want w> x <want h>"
            else if aspectMask != AspectFromFormat(format)
                 or baseArrayLayer != 0: a problem naming both)
    CHECK_MESSAGE bad == 0: "<bad> regions; the first: <first>"

@mine

@seen

## Step 11 · A sample on the GPU {think}

@job
Write "A sample of formats goes to the GPU and back unchanged, every level". Eleven formats, one for each of the block
sizes 1, 2, 3, 4, 8, 12 and 16 bytes and one of each kind, each as an image of 13 by 7 with its whole chain and 2
[[layers]]. Each one the device can make is planned, its plan checked, then random bytes are copied into the image with
the plan's regions and out again, and every level's bytes must come back the same. A format the device says it cannot
make is left out; at least 4 of the 11 must be made, a floor below the five every device is promised (idea 6).

@idea
1. **Why a GPU at all.** The CPU sweep checks the plans against the rules as this course reads them; the GPU, with
   the validation layer watching, is the rules themselves. Copies cost real work, so here you sample rather than sweep
   (Step 3). The frame is Lesson 52, Step 8's: `FRG_REQUIRE_GPU()`, a `FRG::Test::ValidationWatch`,
   `FRG::Test::MakeKit()` (GpuKit.hpp: your device, allocator and command pool) in a block, and
   `FRG_CHECK_NO_VALIDATION_ERRORS` after it.
2. **The sample.** One format of each kind (plain, compressed BC1 and BC7, depth, stencil) and of the block sizes 1,
   2, 3, 4, 8, 12 and 16 bytes: `R8_UNORM`, `R8G8_UNORM`, `R8G8B8_UNORM`, `R8G8B8A8_UNORM`,
   `R16G16B16A16_UNORM`, `R32G32B32_SFLOAT`, `R32G32B32A32_UINT`, `BC1_RGB_UNORM_BLOCK`, `BC7_UNORM_BLOCK`, `D16_UNORM`
   and `S8_UINT`. The table's 6-, 24- and 32-byte formats are left to the CPU sweep. Each is Step 8's image of 13 by 7,
   its whole chain, 2 [[layers]]: odd sides, levels down to 1 x 1, and more than one [[layer]], in one image.
3. **Can the device make it?** `CheckImageSupport` (Lesson 50, Step 11) gives a `Result` with nothing in it when the
   device can make the image, `NotSupported` when it cannot, and `VulkanCallFailed` when one of its queries fails.
   `NotSupported` is the device's answer: the format is left out, and that is not a failure. Any other error is a query
   that went wrong, not an answer, so it fails the test rather than hide as "left out".
4. **Is the plan sane, by the test's own arithmetic?** Before anything reaches the GPU: as many regions as levels, each
   the whole of its level, each level's bytes inside `totalBytes`, and no copy rule broken. A plan that fails is a
   problem, kept by name, and is never copied: the GPU only gets a plan the CPU checks pass. "Inside" is two
   comparisons, the offset against the size and then the level's bytes against what is left after it, because an offset
   plus a size can wrap round past the largest 64-bit number and look small (Lesson 15, Step 2 checks a write the same
   way).
5. **The round trip.** `Image::Create` (Lesson 26, Step 19) makes the image. `FRG::Test::MakeBuffer` (GpuKit.hpp) makes
   a mapped buffer: one host-visible for the input, filled with random bytes from a `std::mt19937` and flushed; one
   host-cached for the output, zeroed. Random bytes: a level copied to or from the wrong place brings back other bytes.
   `FRG::Test::Run` (GpuKit.hpp) records, submits and waits: the image to the copy-in layout, the copy in with the
   plan's regions, the image to the copy-out layout, the copy out with the same regions, and a barrier for the host's
   read. `TransitionImage` (Lesson 26, Step 14) records a layout change with its barrier; `RecordHostReadBarrier` (Lesson
   26, Step 15) makes the copy's writes visible to the host. Then the output is invalidated.
6. **Every level's bytes, and only those.** Compare each level at its offset, its bytes only: the padding between
   levels is not copied. One count, the first by name; and at the end, at least 4 formats made. The specification's
   "Required Format Support" tables promise five of the eleven, on every device, the `SAMPLED_IMAGE` feature with
   optimal tiling: `R8_UNORM`, `R8G8_UNORM`, `R8G8B8A8_UNORM`, `R32G32B32A32_UINT` and `D16_UNORM`; and from Vulkan 1.1
   "Formats that are required to support VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT must also support
   VK_FORMAT_FEATURE_TRANSFER_SRC_BIT and VK_FORMAT_FEATURE_TRANSFER_DST_BIT". Those tables are of the format's
   features; `CheckImageSupport` also asks the limits of this one kind of image (13 by 7, 4 levels, 2 [[layers]]), which
   the tables do not cover, so the floor is one below five, a choice of this course. A device that makes fewer than 4
   refuses most of what every device is promised: the sample then checks too little to mean anything, and the test says
   so rather than pass.

@figure sample_flow

Which of the eleven the course's GPU (llvmpipe, the CPU device of Lesson 06) can make, asked with `CheckImageSupport`
as the test asks (the measurement only asks; the test then makes and copies each):

@terminal renders/make.out 3-15

The comparison, on one image of the sample: `S8_UINT`, 1 byte a texel, its levels aligned to 4 (07978), in the two
buffers. The bytes are worked out on the CPU from the header's rule and `std::mt19937` seeded 54, as the test makes
them (this lesson's renders/padding.out):

@figure compare

@plan
1. The frame of a GPU test: `FRG_REQUIRE_GPU()`, a `FRG::Test::ValidationWatch`, a block that makes the kit with
   `FRG::Test::MakeKit()`, and `FRG_CHECK_NO_VALIDATION_ERRORS` with the watch after the block. In the block, the
   physical device is the kit's device's `PhysicalHandle()`.
2. A count of formats made, a count of problems and a string for the first. For each of the eleven formats, describe
   the image with Step 8's function: 13 by 7, 2 [[layers]], the whole chain.
3. Ask `CheckImageSupport` with the physical device and the image. If it gives an error, `REQUIRE_MESSAGE` that the
   error's code is `ErrorCode::NotSupported`, with the image's name and the error's detail; then go on to the next
   format.
4. Call `PlanUpload`; `REQUIRE_MESSAGE` that it gave a plan, the message the image's name and the error's detail.
5. Check the plan: if it has not as many regions as levels, that is what is wrong. Otherwise, for each region k until
   something is wrong: the level's extent is `MipExtent` of `ExtentOf` the image at level k, and the level's bytes
   `LevelBytes` of it times the [[layers]] (keep them, for the comparison). The region is wrong if it is not the whole
   level (its mip level k, the format's aspect, first [[layer]] 0, every [[layer]], that extent, row length and image
   height 0); or if its offset is past `totalBytes`, or its level's bytes are more than what is left after the offset;
   or if `CopyRegionProblems` finds a problem, or the 07978 rule of Step 8 is broken.
6. If something is wrong, it is a problem, named with the image and what was wrong; go on to the next format, without
   copying.
7. Make the image with `Image::Create`, and `REQUIRE_MESSAGE` it. Make the input buffer of `totalBytes` with
   `FRG::Test::MakeBuffer`, usage `VK_BUFFER_USAGE_TRANSFER_SRC_BIT`, `MemoryUsage::HostVisible`; the output buffer of
   the same size, usage `VK_BUFFER_USAGE_TRANSFER_DST_BIT`, `MemoryUsage::HostCached`.
8. Make `totalBytes` random bytes from a `std::mt19937` (mine seeded `54u`); copy them into the input's
   `MappedData()`; zero the output's; `REQUIRE` the input's `Flush()`.
9. In one `FRG::Test::Run`: `TransitionImage`, through the format's aspect (`AspectFromFormat`, the same aspect the
   plan's regions carry), from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`;
   `vkCmdCopyBufferToImage` from the input with the plan's regions; `TransitionImage`, through the same aspect, to
   `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`; `vkCmdCopyImageToBuffer` into the output with the same
   regions; `RecordHostReadBarrier` with `VK_PIPELINE_STAGE_2_COPY_BIT` and `VK_ACCESS_2_TRANSFER_WRITE_BIT`.
10. `REQUIRE` the output's `Invalidate()`. For each level, compare the output with the random bytes at the region's
    offset, for that level's bytes only (`std::memcmp`); a level that differs is a problem, named. Count the format as
    made.
11. After the loop: one `CHECK_MESSAGE` that there are no problems, naming how many and the first; a `MESSAGE` saying
    how many of the 11 were made; a `CHECK` that at least 4 were (idea 6 gives the reason for 4).

@rules
a GPU test: `FRG_REQUIRE_GPU()`, a `FRG::Test::ValidationWatch`, the kit in a block, `FRG_CHECK_NO_VALIDATION_ERRORS` after it | `judge.txt` names one world, this GPU, and no "needs" line, so the test must pass there; the watch made first and checked last is GpuSupport.hpp's rule ("A GPU test makes one first, and checks it last"), and here the validation layer is the judge of the copies: an error it reports during the test fails it. No planted bug causes a validation error. On bugs 02 and 03 the test fails on its own plan checks: the formats whose plan is wrong are not copied (one on bug 02, two on bug 03), and the others are, with no error from the layer. On bugs 04 and 05 every plan is wrong, so nothing is copied ("made >= 4u", got 0 >= 4). On bug 01 it passes, watch and all. That run (this lesson's renders/perbug.out) loaded the validation layer 1.4.357: its first line is what `vulkaninfo --summary` found, "VK_LAYER_KHRONOS_validation Khronos Validation Layer 1.4.357", and no test of it said the layer was not installed. The one line naming a VUID in any bug's run is bug 01's 07975, in the message of Step 8's CPU test, not the layer's. That no planted bug sets the watch off means the watch is checked only by reading it here; the rule on the aspect, below, shows the layer stopping a mistake.
a format `CheckImageSupport` refuses, with `ErrorCode::NotSupported`, is left out, not failed; any other error it gives fails the test (`REQUIRE_MESSAGE`, by name) | the specification promises image features for only a few formats (Lesson 50, Step 4), and this GPU cannot make `R8G8B8_UNORM` an image at all (Lesson 50, Step 1; the run above): a test that failed there would fail the correct code under the judge. So on the course's GPU no 3-byte image is made, and the 3-byte case is checked by the CPU sweep only; on a GPU that makes it, the sample copies it too. Any other error is not a refusal: the header gives `VulkanCallFailed` "when a query fails", and a format left out for that would hide the failure as an answer. No planted bug makes a query fail: that part is checked only by reading it.
the plan must exist (`REQUIRE_MESSAGE`, by name), and is checked before anything reaches the GPU: as many regions as levels; each region the whole of its level (its `mipLevel`, the format's aspect, every [[layer]] from 0, `MipExtent`'s extent, `bufferRowLength` and `bufferImageHeight` 0); each level's bytes, `LevelBytes` × [[layers]], from its offset, ending inside `totalBytes`; and no copy rule broken (`CopyRegionProblems`, and 07978 as in Step 8); a plan that fails is a problem, and is not copied | the buffers must hold every byte the regions reach (VUID-vkCmdCopyBufferToImage-pRegions-00171, VUID-vkCmdCopyImageToBuffer-pRegions-00183): a plan whose `totalBytes` is short (bugs 03 and 05) would have the GPU read and write past both buffers, and the comparison read past the bytes kept. What a driver does with a copy that breaks a rule is undefined, so the GPU only ever gets a plan the CPU checks pass. Rows of 0 mean "tightly packed according to the imageExtent" (the specification, `VkBufferImageCopy`), which is what `LevelBytes` counts. This test fails on bugs 02 to 05, after a CPU test (Step 12's table).
the input buffer has usage `TRANSFER_SRC`, the output `TRANSFER_DST` | VUID-vkCmdCopyBufferToImage-srcBuffer-00174 and VUID-vkCmdCopyImageToBuffer-dstBuffer-00191. Under the judge the correct code must pass with no validation error; no planted bug changes a usage.
the input is flushed after the CPU writes it, and the output invalidated before the CPU reads it | host-visible memory, host-cached or not, need not be coherent: there, the bytes written by the CPU reach the GPU only after a flush, and the GPU's writes reach the CPU only after an invalidate (Lesson 16). The course's GPU has only coherent memory (Lesson 16, Step 5), so leaving them out passes here: checked only by reading it. The test is for every GPU.
each copy finds its image in a layout it allows: `TRANSFER_DST_OPTIMAL` for the copy in, `TRANSFER_SRC_OPTIMAL` for the copy out, with a transition before each | VUID-vkCmdCopyBufferToImage-dstImageLayout-01396 and VUID-vkCmdCopyImageToBuffer-srcImageLayout-01397 allow those, `GENERAL`, or `SHARED_PRESENT_KHR`, and the layout named must be the image's when the copy runs (VUID-vkCmdCopyBufferToImage-dstImageLayout-00180, VUID-vkCmdCopyImageToBuffer-srcImageLayout-00189). The image's old contents do not matter, so its first layout may be `UNDEFINED`. The transition between the copies is also the barrier that makes the first copy's writes visible to the second: from `TRANSFER_DST_OPTIMAL` its source half is the transfer stage's writes, and into `TRANSFER_SRC_OPTIMAL` its destination half the transfer stage's reads (Lesson 26, Step 13's table, recorded by Step 14's `TransitionImage`). No planted bug changes a layout: checked only by reading it.
each transition names the format's aspect, `AspectFromFormat(format)`, the one the plan's regions carry | a barrier's `aspectMask` must be the format's: `COLOR` for a single-plane color format (VUID-VkImageMemoryBarrier2-image-09241), `DEPTH` for a depth-only one (-10749, new in 1.4.357's registry, not in 1.3.275's), `STENCIL` for a stencil-only one (-10750, the same). A barrier through `COLOR` on `D16_UNORM` [[moves]] no depth texel out of `UNDEFINED`, and the copy then finds its image in the wrong layout. Run here, with both transitions given `VK_IMAGE_ASPECT_COLOR_BIT` and everything else as mine, on the correct code under validation layer 1.4.357 (this lesson's renders/perbug.out): the layer stopped the submission of `D16_UNORM`, the first of the two in the sample, with "expects VkImage ... (subresource: aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT, mipLevel = 3, arrayLayer = 1) to be in layout VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED", and the test failed on the correct code. The VUID that message names is the layer's own, VUID-vkCmdDraw-None-09600 (a draw's descriptor rule, though no draw is recorded); the run does not show whether the layer also reported 10749 when the barrier was recorded, because the failed submission ends the test before the watch is read.
the CPU reads the output only after a host read barrier for the copy's writes, the wait for the submission, and the invalidate | the barrier makes the copy's writes visible to the host (Lesson 26, Step 15); `FRG::Test::Run` waits for the GPU to finish; the invalidate is for memory that is not coherent (the rule above). On the course's GPU the CPU gets the GPU's writes with the barrier or without it (Lesson 26, Step 6), so leaving it out passes here: checked only by reading it.
each level's bytes are compared at its offset, that level's bytes only | the padding between levels is not copied, so the output keeps zeros there while the input has random bytes: compared whole, the buffers differ wherever a plan has padding, and the correct code would fail under the judge. The sample has such a plan: `S8_UINT`'s level 0 is 13 × 7 × 2 = 182 bytes, level 1 starts at 184 (a multiple of 4, by 07978), and the random bytes at 182 and 183 are 240 and 109, not 0. Worked out on the CPU, from the header's rule and `std::mt19937`'s numbers with seed 54, in this lesson's renders/padding.out; a whole-buffer comparison was not run as a test.

@checks On every bug this test catches (02, 03, 04 and 05), a CPU test above it in your file fails first, and the judge names only the first (Step 12). It is there for what no planted bug does, a CPU test whose reading of the rules is wrong.

@hint
`CheckImageSupport(physical, desc)` (Lesson 50) returns a `Result<void>`, which converts to false when it holds an
error; `GetError().Code()` then says which, `ErrorCode::NotSupported` when the device cannot make the image.
`FRG::Test::MakeBuffer(kit, size, usage, MemoryUsage::HostVisible)` (or `HostCached`) gives a mapped buffer, `MappedData()`
its bytes; `Flush()` and `Invalidate()` (Lesson 16, Step 13) return a `Result<void>`. `TransitionImage(cb, image, aspect, oldLayout, newLayout)` and
`RecordHostReadBarrier` (`VK_PIPELINE_STAGE_2_COPY_BIT`, `VK_ACCESS_2_TRANSFER_WRITE_BIT`) are Lesson 26, Steps 14 and
15; the aspect is `AspectFromFormat(format)`, not `VK_IMAGE_ASPECT_COLOR_BIT`, or the layer stops `D16_UNORM`'s copy (the rules); `FRG::Test::Run(kit, record)` records, submits and waits. The trap: a level's bytes are compared with `memcmp` at the
region's offset, for that level's bytes only.

@pseudo
test "A sample of formats goes to the GPU and back ...":
    FRG_REQUIRE_GPU(); watch; in a block:
        kit = MakeKit(); made = 0, bad = 0, first = ""
        for each of the eleven formats:
            desc = Shape(format, 13, 7, 2, the whole chain)
            support = CheckImageSupport(physical, desc)
            if support is an error:
                REQUIRE_MESSAGE its code == NotSupported, by name
                next format
            plan = PlanUpload(desc); REQUIRE_MESSAGE plan, by name
            f = FindFormat(format); aspect = AspectFromFormat(format)
            wrong = "<n> regions" if not mipLevels of them, else ""
            for each region k while wrong is "":
                want = MipExtent(ExtentOf(desc), k)
                levelBytes[k] = LevelBytes(f, want) * layers
                not the whole level  -> wrong = "region k is not ..."
                offset > total or levelBytes[k] > total - offset
                                     -> wrong = "level k ends past ..."
                a copy rule broken   -> wrong = "region k breaks ..."
            if wrong: a problem (named); next format
            image = Image::Create(...); REQUIRE_MESSAGE
            in  = MakeBuffer(totalBytes, TRANSFER_SRC, HostVisible)
            out = MakeBuffer(totalBytes, TRANSFER_DST, HostCached)
            bytes = totalBytes random bytes, mt19937(54)
            copy bytes into in; zero out; REQUIRE in.Flush()
            Run(kit, record:
                TransitionImage(aspect) UNDEFINED -> TRANSFER_DST_OPTIMAL
                vkCmdCopyBufferToImage(in -> image, the regions)
                TransitionImage(aspect) TRANSFER_DST -> TRANSFER_SRC_OPTIMAL
                vkCmdCopyImageToBuffer(image -> out, the regions)
                RecordHostReadBarrier(COPY, TRANSFER_WRITE))
            REQUIRE out.Invalidate()
            for each level k: memcmp out and bytes at its offset,
                levelBytes[k] long; different -> a problem (named)
            made += 1
        CHECK_MESSAGE bad == 0: "<bad> problems; the first: <first>"
        MESSAGE "<made> of 11 formats made and copied on this GPU"
        CHECK made >= 4
    FRG_CHECK_NO_VALIDATION_ERRORS(watch)

@mine

@seen

# Run the judge

## Step 12 · Run the judge {quick}

```
REM Linux: ./JudgeTests.sh 54
JudgeTests.bat 54
```

@tests
PlanUpload keeps every region to the copy rules, for every format | the alignment rules; fails on bugs 01 and 02, and is the first to fail on both
PlanUpload's levels follow one another, and the total is ImageBytes | the bytes; fails on bugs 01, 02, 03 and 05, and is the first to fail on 03 and 05
PlanUpload's extents are each level's, down to 1 x 1, for thin images too | the extents, the aspect and the first [[layer]]; fails on bug 04, the first to fail on it
A sample of formats goes to the GPU and back unchanged, every level | the GPU and the validation layer agree; fails on bugs 02, 03, 04 and 05, never the first

The judge names, for each bug, only the first test in your file that fails on it, so a bug that several tests catch
is credited to one of them. The table lists every test that fails on each bug, from a run with my tests (this lesson's renders/perbug.out): JudgeTests
leaves each bug's own results in `testing/54-sweeps-and-edge-cases/build/bin/`, as `01-this.txt` to `05-this.txt`
(the bug, then the world). The GPU test is never named, because on every bug it catches a CPU test fails first; it is
there for what no planted bug does, a CPU test whose reading of the rules is wrong.

**Done when** the judge says PASS. The GPU test makes the formats this GPU can make: 10 of the 11 here (Step 11); on
another GPU, fewer or more. JudgeTests was run here on Linux; on Windows, `JudgeTests.bat` has been run only on a course whose framework was still empty, where it stops before your tests (10 November).

@box At work
Format and size sweeps are how drivers are tested: the Vulkan conformance suite's copy tests run over the formats and
lists of sizes, each case with a name of its own, so a failure says which. The questions to ask of a sweep: what are its
axes, why is each value there, and how long does it take?
@end

# Where this shows up next

- [Lesson 55](lesson:55) begins compute in earnest; Lesson 72, the testing track's next, tests what races and hazards
  do.
