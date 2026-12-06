lesson: 94
title: Render target management
emoji: 🖼️
kind: Engine
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each tested.

# Warm-up

One fixit from Lesson 93, about ten minutes. A colleague's batcher gets every count right and every range one count
late. Before you open a hint, say what the batcher's `start[m]` holds when the commands are written.

@fixit 93a

# Before you start

@outcome
Images a frame draws into and reads back: sized from the output, made with every use they will have, and sharing memory
when their passes do not meet. Measured first, on the course's GPU: a frame of two passes at an odd size, its target
rounded up and down, read with `texelFetch` and with a sampler; the target made without one of its uses, and handed over
without its barrier; the memory a deferred frame's targets need, and what an image finds in memory another image wrote.
Then `RenderTargets.cpp`: sizes, usage, a plan for sharing memory, and its check.

**Time:** about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Targets {background}

A render target is an image one pass draws into and a later pass reads. Three things decide it before it is made. Its
size: usually the output's, or a fraction of it, half for an effect that can be blurry, so it follows the window. Its
usage: every way the frame will use it, drawn into as a colour attachment and then sampled, each a bit of
`VkImageUsageFlags` given when the image is made. And its memory: a target is needed only from its first pass to its
last, and two targets whose passes do not meet can live in the same memory, one after the other. That memory is a
slot: one piece of memory that targets whose lives do not meet take in turn, as large as the largest of them.
[Lesson 65](lesson:65#step-5), Step 5 gave each resource of a render graph a slot by its life in the same way; here
each target has its own bytes, and one may need what it held the frame before.

@figure frame

## Step 2 · Measured: half of an odd size {background}

The frame of the figure: pass 1 draws into the target at half the output, each texel writing its own place as its
colour; pass 2 draws the 127 by 127 output, each pixel reading texel (x / 2, y / 2) with `texelFetch`. The target
rounded up to 64, rounded down to 63; the output at 128; and the target read with a sampler instead, coordinates from 0
to 1, nearest, clamped (`renders/measure94.cpp`, run by `renders/make.sh`; what it printed is in `renders/make.out`,
and the specification's words for each rule the layer reported in `renders/words.out`). Every case of Steps 2 to 4 was
measured with the validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318): "this GPU" below
is that one, and "the layer" that layer.

@terminal renders/make.out 1-24

Rounded up, every pixel read its own texel. Rounded down, the last column and the last row asked for texel 63, one past
the last of the 63 texels (0 to 62): 253 pixels black, 127 + 127 less the corner they share, and the layer said
nothing: none of its checks that were on looks at which texel a shader asks for. Black is what this GPU returned for a
texel that is not there; without the robustness features Vulkan does not define what such a read returns
([Lesson 78](lesson:78#step-3), Step 3 measured the same for `imageLoad`). At 128 both
roundings give 64, and the mistake is not there: it comes and goes as a window is resized one pixel at a time.

With the sampler, nothing was black, and 7104 pixels read a texel one off. Coordinates from 0 to 1 spread the 63 texels
over the 127 pixels: a texel 127 / 63 pixels wide, where `texelFetch` makes it 2, so the picture was stretched by 127 to
126, one part in 126. The left half still lands on its own texels; from column 64 on, every second column is a texel
short, and from row 64 on, every second row: 32 columns and 32 rows, and 127 × 127 less 95 × 95 is 7104. `texelFetch`
reads the texel at the address it is given, so a target the wrong size shows as a texel that is not there instead of
as a picture slightly stretched.

## Step 3 · Measured: usage and the hand-over {background}

The same frame, the target made with `COLOR_ATTACHMENT` only; then made right, but with no barrier and no change of
layout between the passes; then that with the layer's synchronization validation, and with its setting
`syncval_shader_accesses_heuristic`, without which layer 1.4.357 does not count what a shader reads through a
descriptor (the framework sets it too, [Lesson 37](lesson:37#step-14), Step 14; the end of this step shows the case
without it). This program's messenger lets a call the layer reports go on to the driver; the tests' messenger stops it
instead:

@terminal renders/make.out 25-44

Without `SAMPLED`, the layer reported `VUID-VkWriteDescriptorSet-descriptorType-00337` at the descriptor write, far from
where the image was made, and then the program crashed: the process was killed by signal 11, a segmentation fault. A
use left out of the usage is found late.

Without the hand-over, the picture was right, every pixel. The layer reported one rule broken,
`VUID-vkCmdDraw-imageLayout-00344`: "If an image descriptor is accessed by a shader, the VkImageLayout must match the
subresource accessible from the VkImageView as defined by the image layout matching rules". The descriptor said
`SHADER_READ_ONLY_OPTIMAL`, and the image was still in `COLOR_ATTACHMENT_OPTIMAL`, the layout pass 1 drew it in.
Synchronization validation reported the read of pass 1's writes with nothing between them: the fragment shader's sampled
read after the colour attachment's write. The picture cannot show any of it; the layer can.

Case 7 again with synchronization validation on and the setting left out, run with a copy of the program that prints
the layer's version first (`renders/m94v.cpp`; its output, `renders/m94v.out`, starts with
`layer VK_LAYER_KHRONOS_validation 1.4.357`):

@terminal renders/m94v.out 13-17

The layout rule is reported, and no hazard: without the setting, this layer does not see the shader's read.

## Step 4 · Measured: the memory targets need, and sharing it {background}

A 1920 by 1080 deferred frame's six targets, the occlusion at half, each with the passes it is used in and the bytes
this GPU asked for, and what they take when targets whose lives do not meet share memory, two ways; then two images bound to one
allocation, the first cleared to red, the second read:

@terminal renders/make.out 45-57

66873600 bytes, one target each. The albedo and the normal are done after pass 1 and the lighting starts in pass 2:
the lighting can share with either. Taken into the first free slot, the albedo's, grown from 8294400 bytes to the
lighting's 16588800, the frame takes 58579200; into the slot nearest its size, the normal's, 50284800. The framework's plan
takes the first free slot (Step 9 says why), and this frame shows what that can cost: 8294400 bytes. The history is different: it
loads, in pass 3, what it wrote the frame before. An image bound to memory another image wrote found that image's
contents there, every pixel, on this GPU; the specification promises nothing better, since "writes via one alias make
the contents of memory partially or completely undefined to the other alias". Either way, if the history shared, next
frame it would read what its sharer wrote over it.

@figure slots

## Step 5 · What the framework decides {background}

- **Sizes**: absolute, or relative to the output, times a scale, rounded as asked and never below 1; the product taken
  in `float`, the scale's own type. A resize recreates only the targets whose extent changes.
- **Usage**: one bit for every use; no use at all, or both kinds of attachment, reported.
- **The plan**: targets in order of first use; each into the first slot whose last occupant is done before it starts,
  the slot grown to the larger; a target that loads its contents alone in a slot for good. Each slot is memory of its
  own, an allocation of `slotBytes`, every occupant bound at its offset 0 (as this lesson's GPU test does), of a memory
  type all its occupants accept. Slots packed one after another into one allocation would each need an offset that is
  a multiple of their images' alignment, which the plan does not track.
- **Its check**: a slot for every target, large enough for each; no two of one slot live in one pass; no loading target
  sharing; each said with its numbers.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/FrameGraph/RenderTargets.cpp` (new) | sizes; usage; the plan; its check | 7 to 10 |

Start the file as frg/src/README.md shows: the FrameGraph module's `Pch.hpp` first (it already has `<cmath>`,
`<algorithm>` and `<numeric>`, which Steps 7 to 10 use), then `<FrameGraph/RenderTargets.hpp>`; the definitions inside
the module's namespace, `FRG::FrameGraph`. This file names nothing from another module (only the standard library and
Vulkan's types), so it needs no `using namespace` line.

`FrameGraph/RenderTargets.hpp` is given, with `TargetSize`, `TargetUse`, `TargetLifetime` and `AliasPlan`, and the
messages the checks give. Run `TestEngine.bat 94` (Linux: `./TestEngine.sh 94`) before writing anything. All 16 tests wait:

@terminal sim/step-0.txt 3-50

# Part 3 · Build it

## Step 7 · Sizes {think} `VkExtent2D ResolveExtent(const TargetSize& size, VkExtent2D output) noexcept;   std::vector<uint32_t> TargetsToRecreate(const std::vector<TargetSize>& sizes, VkExtent2D oldOutput, VkExtent2D newOutput);`

@job
`ResolveExtent` gives the extent a target has for an output's extent: an absolute target is its own `width` and
`height`; a relative one is each axis of `output` times its `scale`, rounded the way its `rounding` asks, and never
below 1. `TargetsToRecreate` is given every target's size and the output's old and new extents, and returns the numbers
of the targets whose extent changes: the only ones a resize must make again. Both go in the new file
`frg/src/FrameGraph/RenderTargets.cpp`.

@idea
1. **An absolute target first.** It is its own width and height, and the output is not looked at: a shadow map of 2048
   stays 2048 when the window changes.
2. **A relative target, one axis at a time: a product.** Its width is the output's width times the scale, its height
   the output's height times the scale, each on its own. The product is taken in `float`, the scale's own type: 0.1f
   is a little over a tenth, and worked in `double` that little becomes a whole pixel once rounded up (1920 times it
   is 192.0000029 in `double`, which rounds up to 193).
3. **Then a rounding, as asked.** `Up` is the ceiling and `Down` the floor: the next whole number each way, not the
   nearest. Half of an odd size is not whole, and Step 2's reader divides by 2, so it wants `Up`: rounded down, it
   reads a texel that is not there, at some window sizes and not at others (the figure).
4. **Never below 1.** A tiny scale of a tiny window rounds to 0, and an image cannot be 0 pixels wide: after rounding,
   each axis is at least 1. One small function, for one axis, the scale and the rounding, does stations 2 to 4 and
   serves both axes. `ResolveExtent` is declared `noexcept` in the header, and its definition says the same: arithmetic
   on numbers cannot throw.
5. **A resize compares extents, not outputs.** `TargetsToRecreate` resolves each target's extent for the old output
   and for the new, with `ResolveExtent` (this step), and lists the targets whose width or height changed. The output
   can change and leave a target's extent where it was: at half, 127 and 128 both give 64, and recreating that target
   would throw away a right image for nothing.

@figure frame

@plan
1. In `RenderTargets.cpp`, inside an unnamed namespace, write a function for one axis. Given the output's size on that
   axis, the scale and the rounding, multiply the size, made a `float`, by the scale.
2. Round that product with `std::ceil` when the rounding is `Up`, and with `std::floor` when it is `Down`.
3. If the rounded value is below `1.0f`, return `1u`; otherwise return it as a whole number.
4. `ResolveExtent`, `noexcept` as the header declares it: if the size's mode is `Absolute`, return its own width and
   height; otherwise return the axis function of the output's width and of the output's height, each with the size's
   scale and rounding.
5. `TargetsToRecreate`: for each target, by number, resolve its extent for the old output and for the new one; if the
   widths differ or the heights differ, add its number to the list. Return the list.

@rules
`Absolute`: its own width and height, whatever the output | a shadow map of 2048 stays 2048 when the window changes: the test asks for 2048 by 1024 with an output of 640 by 480, and expects 2048 by 1024. Scaling it as a relative target is caught (`renders/mutations.out`, "7 extent: absolute scaled").
relative: each axis on its own, the output's axis made a `float` times the scale, the product in `float` | 0.1f is a little over a tenth: 1920 times it in `double` is 192.0000029, which rounds up to 193, and 1080 times it 108.0000016, which rounds up to 109; in `float` they are 192 and 108. The test expects 192 by 108 at 0.1f of 1920 by 1080, and 640 at a third of 1920. Each axis on its own: half of 127 by 40, rounded up, is 64 by 20 (a test). The product in `double`, and the height made from the width, are both caught ("7 extent: in double", "7 extent: height from width").
`Up` is the ceiling and `Down` the floor: the next whole number, not the nearest | Step 2: a reader that divides wants `Up`; rounded down, the last column and row read past the target: 253 pixels black on this GPU, and nothing defined on another. The test expects 63 and 64 for half of 127, 64 both ways for half of 128, and for a quarter of 125, 31.25, 32 up and 31 down: rounded to the nearest, 31.25 would give 31 for `Up` too. Always rounding down, and `Up` as the nearest, are both caught ("7 extent: always down", "7 extent: up as round").
never below 1 on either axis, after rounding | a window 1 pixel high at a small scale rounds to 0, and an image cannot have 0 pixels: its width and height "must be greater than 0" (`VUID-VkImageCreateInfo-extent-00944` and `-00945`). The test asks for 0.01 of 50 by 1, rounded down, and expects 1 by 1. Leaving the floor of 1 out is caught ("7 extent: no floor of 1").
`TargetsToRecreate`: the number of each target, in the order of `sizes`, whose width or height differs between its extent for the old output and for the new | only a real change: at half, 127 and 128 both give 64, and recreating that target throws away a right image for nothing. The test expects, of a half target, a full one and an absolute one: only the full one from 127 to 128, the half and the full from 128 to 130 and from 128 by 128 to 128 by 130 (the height alone changes), and none for no change. Comparing the widths only, and recreating every relative target, are both caught ("7 recreate: width only", "7 recreate: every relative").

@checks

@hint
`std::ceil` and `std::floor` work on the `float`; compare the rounded value with `1.0f` before turning it into a
`uint32_t`. A small function in an unnamed namespace, for one axis, the scale and the rounding, serves both axes. The
types are inside `TargetSize`: `TargetSize::Mode` and `TargetSize::Rounding`.

@pseudo
Scaled(size, scale, rounding):              (unnamed namespace)
    exact = float(size) * scale             (in float)
    rounded = ceil(exact) if rounding is Up, else floor(exact)
    return 1 if rounded < 1, else rounded as a uint32_t

ResolveExtent(size, output):
    if size.mode is Absolute: return { size.width, size.height }
    return { Scaled(output.width, size.scale, size.rounding),
             Scaled(output.height, size.scale, size.rounding) }

TargetsToRecreate(sizes, oldOutput, newOutput):
    for each target i:
        before = ResolveExtent(sizes[i], oldOutput)
        after  = ResolveExtent(sizes[i], newOutput)
        if before and after differ in width or in height: add i
    return the numbers

@mine

@seen

## Step 8 · Usage {quick} `VkImageUsageFlags RequiredUsage(const std::vector<TargetUse>& uses) noexcept;   std::vector<std::string> ValidateUses(const std::vector<TargetUse>& uses);`

@job
`RequiredUsage` turns the list of ways a frame uses a target into the `VkImageUsageFlags` its image is made with.
`ValidateUses` says, in lines of text, what in such a list cannot belong to one image: no use at all, or both kinds of
attachment.

@idea
1. **One bit for every use.** The usage is a union (Step 1): each way the frame will use the target adds its bit, and
   nothing else does. A use named twice adds the same bit again, which changes nothing; no use at all leaves 0. The
   mistake is always a missing bit, and the validation layer reports it far from where the image was made (Step 3: at
   the descriptor write; the measuring program's messenger let the write go on, and the program crashed).
2. **Which bit for which use.** Colour attachment, depth-stencil attachment, sampled, storage; and for `CopySource`
   the transfer source bit: a copy reads the target, so the target is the copy's source, not its destination.
   `RequiredUsage` is declared `noexcept` in the header: ORing bits cannot throw.
3. **Two questions about the list as a whole.** Is it empty? An image's usage must not be 0. Does it hold both
   `ColourWrite` and `DepthWrite`? An image has one format, and a format is a colour format or a depth format. Each
   question that fails is one line; a list that passes both gives none.

@plan
1. In `RenderTargets.cpp`, `RequiredUsage`, `noexcept` as the header declares it: start the flags at `0u`. For each
   use, OR in its bit: `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT` for `ColourWrite`,
   `VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT` for `DepthWrite`, `VK_IMAGE_USAGE_SAMPLED_BIT` for `Sampled`,
   `VK_IMAGE_USAGE_STORAGE_BIT` for `Storage`, `VK_IMAGE_USAGE_TRANSFER_SRC_BIT` for `CopySource`. Return the flags.
2. `ValidateUses`: start an empty list of lines. If the list of uses is empty, add
   `"no use: an image's usage cannot be 0"`.
3. If the uses hold both `ColourWrite` and `DepthWrite`, add
   `"written as both a colour and a depth attachment: a format is one or the other"`.
4. Return the lines.

@rules
each use ORs in its bit: `ColourWrite` `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT`, `DepthWrite` `VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT`, `Sampled` `VK_IMAGE_USAGE_SAMPLED_BIT`, `Storage` `VK_IMAGE_USAGE_STORAGE_BIT`, `CopySource` `VK_IMAGE_USAGE_TRANSFER_SRC_BIT` | Step 3: a target made without `SAMPLED` was reported by the validation layer at the descriptor write (`VUID-VkWriteDescriptorSet-descriptorType-00337`); the measuring program's messenger let the write go on, and the program crashed. A copy's source is `TRANSFER_SRC`, not `TRANSFER_DST`: the test expects it for `CopySource`. The sampled bit left out, and `TRANSFER_DST` for a copy, are both caught (`renders/mutations.out`, "8 usage: sampled missing", "8 usage: copy as dst").
a use named twice is one bit, and no use is 0 | the test gives `Storage` twice and expects `STORAGE` alone, and an empty list 0. The bit added instead of ORed in is caught ("8 usage: Storage added, not ORed").
no use: `no use: an image's usage cannot be 0` | an image of usage 0 cannot be made: usage "must not be 0" (`VUID-VkImageCreateInfo-usage-requiredbitmask`). Not checking it is caught ("8 uses: empty").
`ColourWrite` and `DepthWrite` both: `written as both a colour and a depth attachment: a format is one or the other` | a format is a colour format or a depth format. Not checking it is caught ("8 uses: both").
each problem its own line, and none for a list that breaks neither rule | the test compares the whole list returned with the expected one, word for word, and expects nothing for a colour attachment that is sampled. Reporting either kind of attachment alone is caught ("8 uses: either attachment reported").

@checks

@hint
A `switch` over the use, one `case` a bit, ORed into a `VkImageUsageFlags` that starts at 0. `std::find` says whether
the list holds a use.

@pseudo
RequiredUsage(uses):
    flags = 0
    for each use, OR in its bit:
        ColourWrite -> COLOR_ATTACHMENT
        DepthWrite  -> DEPTH_STENCIL_ATTACHMENT
        Sampled     -> SAMPLED
        Storage     -> STORAGE
        CopySource  -> TRANSFER_SRC
    return flags

ValidateUses(uses):
    if uses is empty: add "no use: an image's usage cannot be 0"
    if uses holds both ColourWrite and DepthWrite:
        add "written as both a colour and a depth attachment:
             a format is one or the other"      (one line of text)
    return the lines

@mine

@seen

## Step 9 · The plan {think} `AliasPlan PlanAliases(const std::vector<TargetLifetime>& targets);`

@job
`PlanAliases` decides which targets share memory. Each target comes with its life in the frame, `firstPass` to
`lastPass` (both included), its `bytes`, and whether it loads what it held the frame before. The `AliasPlan` it returns
gives each target a slot (`slotOf`, one entry per target, in the targets' own order), each slot its size (`slotBytes`)
and the frame its total (`totalBytes`). Two targets share a slot only when no pass uses both, and a target that loads
its contents never shares.

@idea
1. **Lesson 65's slots again, now with sizes.** `AssignMemorySlots` ([Lesson 65](lesson:65#step-12), Step 12) took a render
   graph's resources by first use and gave each the lowest-numbered slot it could share, or a new slot. The plan does
   the same with targets, and a slot here has a size: that of its largest occupant. Lesson 65 compared a resource
   with every resource of a slot; this plan keeps one number for a slot, the pass it is busy until, which is enough
   only while the targets come by first use (station 2).
2. **In order of first use.** The targets' numbers are sorted by first pass, ties kept in the order given (a stable
   sort). The order matters because what a slot is busy until only grows: a target used late but placed early would
   close its slot to every target used before it, each of those would open a new slot, and memory would be wasted.
3. **The first slot free by then.** A slot is free for a target when its last occupant's last pass comes strictly
   before the target's first pass: a target whose last pass is the other's first is live with it in that pass. The
   first free slot, in the order the slots were opened, not the one nearest in size: the same lives then give the same
   slots whatever the sizes, so a resize changes the bytes and not the plan (Step 4 shows what this can cost). With
   none free, a new slot, after the others.
4. **A target that loads its contents is alone, for good.** It always opens a new slot, and the slot is marked so that
   no later target takes it: what it loads is what it held last frame, and an image bound to memory another image
   wrote finds that image's contents there (Step 4).
5. **Record, by the target's own number.** The slot is now busy until the target's last pass, and grows to the larger
   of its size and the target's bytes. The target's slot is written at the target's own number, not its place in the
   sorted order: the plan is read target by target. At the end, the total is the slots' sizes, summed. The figure is
   Step 4's frame, placed this way.

@figure slots

@plan
1. In `RenderTargets.cpp`, `PlanAliases`: make an `AliasPlan` whose slot list has one `0u` for each target.
2. Make a list of the targets' numbers, 0 upwards (`std::iota` fills it), and sort it by each target's first pass
   with `std::stable_sort`, so that targets with the same first pass keep the order given.
3. Beside the plan's slot sizes, keep two lists with one entry per slot: the pass the slot is busy until, and whether a
   loading target owns it.
4. For each number in the sorted list: if that target does not load its previous contents, look through the slots in
   order for the first one that no loading target owns and whose busy-until pass is below the target's first pass.
5. If no slot was found, or the target loads, open a new slot: busy until `0u`, owned when the target loads, and `0u`
   bytes in the plan's slot sizes.
6. Set the slot's busy-until pass to the target's last pass, and its bytes to the larger of its bytes and the
   target's. Write the slot's number into the plan's slot list at the target's own number.
7. After every target, add the slots' bytes up into the plan's total, and return the plan.

@rules
the targets in order of `firstPass`, those with the same `firstPass` in the order given: a stable sort of their numbers | a slot's busy-until only grows: a target used last, placed first, would close its slot to every target used before it, and each would take a new slot. Memory wasted, never two live together. The test lists a target of passes 2 to 3 before one of 0 to 1 and expects both in slot 0; and targets of passes 2 to 2, 0 to 2 and 0 to 1 in slots 1, 0 and 1. No sort, and ties in the reverse of the order given, are both caught (`renders/mutations.out`, "9 plan: no sort", "9 plan: ties in reverse").
a slot is free for a target when its last occupant's `lastPass` is below the target's `firstPass`, strictly | a target's last pass the other's first: both live in that pass, one read while the other is written. The test of passes 0 to 2 and 2 to 3 expects two slots. "At or below" is caught ("9 plan: same pass shares").
the first free slot, in the order the slots were opened; none free: a new slot, after the others | the same lives give the same slots whatever the sizes, so a resize changes the bytes and not the plan. It is not always the least memory (Step 4: 50284800 bytes with the slot nearest in size), and finding the least is a packing problem the plan does not try. The test of Step 4's frame expects slots 0, 1, 2, 3, 0 and 4, and 58579200 bytes; it checks the plan with `ValidateAliases` too, so it waits until Step 10. The last free slot instead of the first is caught by that test and by two of Step 10's ("9 plan: the last free slot"): none of the tests that run at Step 9 fails with it, so this mistake shows only when Step 10 is written.
a target that loads its previous contents always opens a new slot, and no later target takes that slot | Step 4: an image found every pixel another image wrote in its memory. The test gives a loading target in pass 0 and others in passes 1 and 2, and expects those two to share a slot that is not the loading target's: 2 slots. A later target taking the loading target's slot is caught by that test ("9 plan: own slot reused"). A loading target that takes a free slot is caught too ("9 plan: loader shares"), but only by the test of Step 4's frame and three of Step 10's: in this test the loading target comes first, when there is no slot to take, so that mistake shows only when Step 10 is written.
a slot's size is the largest of its occupants' `bytes` | each occupant is bound to the slot's memory from its start: the slot must hold the largest. The test shares a slot between 100 and 300 bytes and expects 300. A slot left at its first occupant's size is caught ("9 plan: slot not grown").
`totalBytes` is the slots' sizes, summed | the memory the frame's targets take: 300 in that test, 58579200 for Step 4's frame. A total left at 0 is caught ("9 plan: total not summed").
`slotOf[i]` is the slot of target i, the target's own number, not its place in the sorted order | the plan is read target by target: Step 10's check, and the GPU test, which binds target k at the start of slot `slotOf[k]`'s memory. Written at the place in the sorted order, it is caught by the test of targets out of order ("9 plan: slot by place in the order").

@checks

@hint
`std::iota` fills a vector with 0, 1, 2 and on; `std::stable_sort` with a comparison of the targets' `firstPass` keeps
ties in the order given. Two vectors beside `plan.slotBytes`, one entry per slot, hold what the search needs: the pass
the slot is busy until, and whether a loading target owns it. A new slot starts at 0 bytes and busy until 0, and is then
filled like any other.

@pseudo
plan.slotOf = one 0 per target
order = 0, 1, 2, ..., stable-sorted by targets[i].firstPass
busyUntil = [], own = []                    (one entry per slot)
for each i in order, t = targets[i]:
    slot = none
    if not t.loadsPreviousContents:
        slot = the first s with not own[s]
               and busyUntil[s] < t.firstPass
    if slot is none:
        open a slot: busyUntil 0, own = t.loadsPreviousContents,
                     plan.slotBytes gets 0; slot = the new one
    busyUntil[slot] = t.lastPass
    plan.slotBytes[slot] = max(plan.slotBytes[slot], t.bytes)
    plan.slotOf[i] = slot
plan.totalBytes = plan.slotBytes, summed
return plan

@mine

@seen

## Step 10 · Its check {think} `std::vector<std::string> ValidateAliases(const std::vector<TargetLifetime>& targets, const AliasPlan& plan);`

@job
`ValidateAliases` checks a plan against the targets it is for, whoever made it: a plan made for another frame, or edited
by hand, must not be trusted to bind memory. It returns one line for each problem, in the order the rules below give,
and nothing for a safe plan. It must not read past `slotBytes`, whatever `slotOf` says.

@idea
1. **Can the plan be read at all?** First, one placement per target: a plan made for another frame cannot be read
   target by target, so a wrong number of placements is the only line. Then each target's slot must exist: slot 5 of
   a plan of 5 slots is one past the last, as much as slot 7 is.
2. **The bytes.** Each target's slot at least as large as the target, or its writes run past the memory bound to it;
   and the total the slots' sum, since the total is what the frame is said to take. The total is compared even when a
   slot number was past the slots. After it, if one was, nothing more: the lives are compared within slots, and that
   slot does not exist.
3. **The lives, within each slot.** No two targets of one slot may meet in a pass. Two meet when the larger of their
   first passes is at or below the smaller of their last passes, and that larger first pass is the first pass both
   are live in: the line names it, since it is where to look, and the pair, since it is what to move.
4. **A loading target alone, even as the first occupant.** At the start of a frame a slot holds what its last
   occupant wrote the frame before, so a loading target with any other target in its slot finds the wrong contents.
   Each other target of its slot is a line.

@plan
1. In `RenderTargets.cpp`, `ValidateAliases`: start an empty list of lines. If the plan's slot list does not have one
   entry per target, add the "the plan places" line and return the list.
2. Keep a flag, every target placed, true at first. For each target, by number: if its slot is at or past the number
   of slots, add the "is in slot" line and clear the flag; otherwise, if its slot holds fewer bytes than the target
   needs, add the "holds ... bytes" line.
3. Add up the slots' bytes; if the sum is not the plan's total, add the "the plan's total" line.
4. If the flag is clear, return the list.
5. For each pair of targets, a, and b after it, in one slot: take the larger of their first passes and the smaller of
   their last passes (`std::max`, `std::min`). If the first is at or below the second, add the "share slot" line, with
   the first as the pass.
6. For each target that loads its previous contents, and each other target in its slot, in the order of their
   numbers: add the "loads what it held last frame" line.
7. Return the lines.

@rules
the lines come in the order below | the tests compare the whole list returned with an exact list of lines: every word, and the order. The lines sorted before they are returned is caught (`renders/mutations.out`, "10 check: lines sorted").
`slotOf` not one per target: `the plan places N targets, the frame has M`, and nothing more | a plan made for another frame cannot be read target by target. The test drops the last placement and expects that line alone. Not checking it is caught ("10 check: length").
each target, in order: a slot at or past the number of slots, `target I is in slot S, the plan has K`; otherwise a slot smaller than the target, `slot S holds B bytes, target I needs N` | slot 5 of a plan of 5 is one past the last, as much as slot 7 is, and the test tries both. A slot sized for its first occupant would let the next write past the memory bound to it: the test shrinks slot 0 to 8294400 bytes and expects "slot 0 holds 8294400 bytes, target 4 needs 16588800". Not checking the slot number, checking only past it, and not checking the size are each caught ("10 check: slot number", "10 check: slot number off by one", "10 check: slot size").
then the slots' sizes, summed, against `totalBytes`: `the plan's total is T bytes, its slots add to S` | the total is what the frame is said to take (Step 4's 58579200); in that test it is no longer the sum, and the test expects "the plan's total is 58579200 bytes, its slots add to 50284800" after the slot's line. Not checking it is caught ("10 check: total").
after a target placed past the slots, the total is still compared, and after it nothing more | the lives are compared within slots, and that slot does not exist. In the tests the target out of range is alone in its slot, so nothing more would be said either way, and no test has a wrong total together with a slot out of range: both are checked only by reading it. Going on after it passes every test ("10 check: no stop after a target past the slots (passes)").
each pair of targets a and b, a before b, the pairs in order of a, then of b, in one slot and live in one pass: `targets A and B share slot S and are both live in pass P`, P the first pass both are live in | two targets of one slot in one pass write over each other; the pass is where to look, and the pair is what to move. They meet when the larger `firstPass` is at or below the smaller `lastPass`, and P is that larger `firstPass`. The test puts target 3 (passes 1 to 2) into slot 0, with targets 0 (0 to 1) and 4 (2 to 3), and expects pass 1 for targets 0 and 3, then pass 2 for targets 3 and 4. Those two lines come out in the same order either way the loops are nested, so the order of pairs is checked only by reading it. "Below" for "at or below" is caught ("10 check: overlap off by one").
after every pair, each target that loads its contents, with each other target of its slot in the order of their numbers: `target A loads what it held last frame, and slot S holds target B too` | a loading target, even as the slot's first occupant, finds at the start of a frame what the slot's last occupant wrote the frame before. The test puts the history, target 5, into slot 0 and expects the pair line for targets 4 and 5, then the history's line with target 0 and with target 4. Not reporting it is caught ("10 check: loader").
a safe plan gives no line | Step 4's frame's plan validates cleanly (a test), and the GPU test checks its own plan before it binds an image. Targets that follow one another in a slot reported as meeting is caught ("10 check: neighbours reported").

@checks

@hint
Keep a flag, every target placed, while checking the slot numbers; the total is compared whatever the flag says, and
only then does the flag end the check. Two loops, `a` and `b` from `a + 1`, find the pairs; `std::max` of the first
passes and `std::min` of the last passes bound the passes both are live in.

@pseudo
(a message split over two lines is one line of text)
if slotOf.size() != targets.size():
    return just "the plan places {slotOf.size()} targets,
                 the frame has {targets.size()}"
placed = true
for each target i, s = slotOf[i]:
    if s >= slotBytes.size():
        add "target {i} is in slot {s}, the plan has {slotBytes.size()}"
        placed = false
    else if slotBytes[s] < targets[i].bytes:
        add "slot {s} holds {slotBytes[s]} bytes,
             target {i} needs {targets[i].bytes}"
sum = slotBytes, summed
if sum != totalBytes:
    add "the plan's total is {totalBytes} bytes, its slots add to {sum}"
if not placed: return the lines
for each pair a < b with slotOf[a] == slotOf[b]:
    from = max(a's firstPass, b's); to = min(a's lastPass, b's)
    if from <= to:
        add "targets {a} and {b} share slot {slotOf[a]}
             and are both live in pass {from}"
for each target a that loads its previous contents:
    for each other target b, in order, with slotOf[b] == slotOf[a]:
        add "target {a} loads what it held last frame,
             and slot {slotOf[a]} holds target {b} too"
return the lines

@mine

@seen

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 94)
TestEngine.bat 94
REM this lesson and every one before it
TestEngine.bat 94 upto
```

@tests
Half of an odd size rounds the way it is asked | Up and Down are ceil and floor, below a half too
A scale not exact in binary still gives the size it means | the product is taken in float
A relative target is never smaller than one pixel | the floor of 1
An absolute target is its own size, whatever the output | the output is not used for it
Only the targets whose size changes are recreated | both axes compared, before and after
Usage is every way the target is used | one bit per use
A target with no use, or both kinds of attachment, is reported | the two rules on uses
Targets whose lives do not meet share one slot, grown to the larger | sharing, and the slot's size
Targets used in one pass never share | strictly before, not at
A target that loads its contents gets a slot no other target takes | a loading target alone, for good
The engine's plan for Lesson 94's deferred frame takes 58579200 bytes, not 66873600 | Step 4's frame, slot by slot
Targets out of order are placed by first use | the sort, stable
A plan that is the wrong length, or points past its slots, is reported | each slot number checked, to the last
A slot smaller than a target, or a total that is not the slots' sum, is reported | the bytes checked
Targets of one slot live in one pass, and a loading target that shares, are reported | the lives checked
On the GPU: images placed by the plan in [[shared memory]] each keep what they hold while they are live | the plan binds real images

**Done when** all 16 pass, and `TestEngine.bat 94 upto` passes too. One needs a GPU; elsewhere it is skipped, and says
so.

The maintainer made 33 small changes to the reference implementation's code for this lesson, one at a time, and ran
these tests on each (`renders/mutations.py`; its output, `renders/mutations.out`, 20 tests in each run: the 16 here and
the 4 of TestCraft.cpp, linked into every run). Each of the 32 changes that breaks a rule the tests can see was caught
by at least one test. The one marked "(passes)" was not, and Step 10 says so where its rule is: the check going on
after a target placed past the slots, which in every test is alone in its slot, so nothing more would be said either
way.

@box At work
A renderer with a render graph ([Lesson 65](lesson:65) and [Lesson 66](lesson:66)) has what the plan needs: every target's first and last pass, from
the order of its passes. It makes the plan when the passes or the output's size change, binds each target where the
plan puts it, and has each target's first use clear it or write every pixel: what it finds there is another target's.
A renderer with many targets may also pack its slots into one allocation, each at an offset that suits its images'
alignment, and choose slots by size as well as by life: Step 4's frame shows what that can save.
@end

# Where this shows up next

- [Lesson 95](lesson:95) is the visibility buffer.
