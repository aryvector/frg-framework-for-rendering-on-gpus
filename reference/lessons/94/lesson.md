lesson: 94
title: Render target management
emoji: 🖼️
kind: Engine
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each tested.
shape: 4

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
Then `RenderTargets.cpp`: sizes, usage, a plan for sharing memory, and its check. 16 tests, one of which needs a GPU.

**Time:** about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Targets {background}

**What it is for.** Many frames are drawn in more than one pass. [Lesson 65](lesson:65#step-1), Step 1, called a
*pass* one piece of a frame's work: one pass draws the scene's colours into an image, and a later pass reads that image
to work out the picture on the screen. An image one pass draws into and a later pass reads is a **render target**, or
a *target* for short.

**Where it sits.** The frame ends in the *output*, the image the window shows. A target sits between passes, and three
things about it are decided before it is made.

- Its **size**: the output's, or a fraction of it (half, for an effect that can be blurry). A shadow map keeps its
  own size, whatever the window.
- Its **usage**: one bit of `VkImageUsageFlags` for each way the frame will use it, given when the image is made, as
  [Lesson 26](lesson:26#step-19), Step 19, gave `VK_IMAGE_USAGE_SAMPLED_BIT` to a texture. A target drawn into and then
  read needs two: `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT` and `VK_IMAGE_USAGE_SAMPLED_BIT`.
- Its **memory**. [Lesson 65](lesson:65#step-5), Step 5, let two resources whose *lives* (first pass to last) do not
  meet use the same memory in turn, a *slot*, as if every resource were one size. Here a slot must be as large as the
  largest target in it, and some targets need at the start of a frame what they held at the end of the last.

**One target, by numbers.** The albedo of a deferred frame (each object's own colour, before any light, written by the
first pass and read by the lighting), at 1920 by 1080:

| Decision | For the albedo |
|---|---|
| size | the output's: 1920 by 1080 |
| usage | `COLOR_ATTACHMENT` (pass 0 draws into it) and `SAMPLED` (pass 1 reads it) |
| life | passes 0 to 1 |
| bytes | 8294400, as the course's GPU asked for them (Step 4): 1920 × 1080 × 4, four bytes a pixel |

From pass 2 on, those bytes are free for another target. Steps 2 to 4 measure what goes wrong with each decision.

## Step 2 · Measured: half of an odd size {background}

A frame of two passes, numbered from 0 as in Step 1. Pass 0 draws into the target at half the output, each *texel*
(one pixel of an image a shader reads) writing its own place as its colour. Pass 1 draws the 127 by 127 output, each
pixel (x, y) reading texel (x / 2, y / 2) with `texelFetch`, which reads the texel at the whole-number address it is
given. Half of 127 is 63.5: the target rounded up is 64 texels wide, rounded down 63. Then the output at 128, and the
target read with a *sampler* instead ([Lesson 26](lesson:26#step-10), Step 10: an object that says how a shader reads
an image), at coordinates from 0 to 1: *nearest*, the one texel a coordinate lies in ([Lesson 28](lesson:28#step-1),
Step 1), and *clamped*, a coordinate past the edge reading the edge texel ([Lesson 27](lesson:27#step-4), Step 4).

A program of the course's maintainers (not in your copy) printed `renders/make.out`; the specification's words for each
rule the layer reported are in `renders/words.out`. It ran on the course's GPU, lavapipe (llvmpipe, a GPU in software;
Vulkan 1.4.318), with the SDK's validation layer 1.4.357, "the layer" below.

@terminal renders/make.out 1-24

@figure frame

Rounded up, every pixel read its own texel. Rounded down, the last column and row asked for texel 63, one past the last
of 0 to 62: 253 pixels black (127 + 127 less the corner they share), and the layer said nothing. Without the robustness
features Vulkan does not define what such a read returns; this GPU returned black ([Lesson 78](lesson:78#step-3),
Step 3, measured the same for `imageLoad`). At 128 both roundings give 64: the mistake comes and goes as a window is
resized one pixel at a time.

With the sampler nothing was black, and 7104 pixels read a texel one off: the picture was stretched, not cut.

@details Deeper: why 7104 with the sampler
Coordinates from 0 to 1 spread the 63 texels over the 127 pixels: each texel 127 / 63 pixels wide, where `texelFetch`
made it 2. The left half still lands on its own texels; from column 64 on, every second column is a texel short, and
from row 64 on, every second row: 32 columns and 32 rows, and 127 × 127 less 95 × 95 is 7104.
@end

## Step 3 · Measured: usage and the hand-over {background}

The same frame, three ways:

- the target made with `COLOR_ATTACHMENT` only;
- made right, but with no *hand-over* between the passes: no barrier ([Lesson 26](lesson:26#step-2), Step 2: it makes
  one command wait for another and [[moves]] an image to its next layout);
- that again with *synchronization validation* on: the part of the layer, off unless asked for, that reports two
  accesses nothing orders.

Pass 1 finds the target through a *descriptor* ([Lesson 17](lesson:17#step-7), Step 7): a small record that tells a
shader which image it reads, here with the layout the image is in. This program's messenger lets a call the layer
reports go on to the driver; the tests' messenger stops it instead:

@terminal renders/make.out 25-44

Without `SAMPLED`, the layer reported `VUID-VkWriteDescriptorSet-descriptorType-00337` at the descriptor write, far from
where the image was made, and then the program crashed with exception 0xC0000005, an access violation: the program
touched memory it does not own. A use left out of the usage is found late.

Without the hand-over, the picture was right on this GPU, every pixel. The layer reported one rule broken,
`VUID-vkCmdDraw-imageLayout-00344`: "If an image descriptor is accessed by a shader, the VkImageLayout must match the
subresource accessible from the VkImageView as defined by the image layout matching rules". The descriptor said
`SHADER_READ_ONLY_OPTIMAL`, and the image was still in `COLOR_ATTACHMENT_OPTIMAL`, the layout pass 0 drew it in.
Synchronization validation reported the fragment shader's sampled read after the colour attachment's write, with
nothing between them.

@details Deeper: synchronization validation without its setting
Case 7 turns on one more setting of the layer, `syncval_shader_accesses_heuristic`. Without it, layer 1.4.357 does not
count what a shader reads through a descriptor. The framework turns it on too ([Lesson 37](lesson:37#step-14),
Step 14). Case 7 again without it, from a copy of the program that prints the layer's version first
(`renders/m94v.out`):

@terminal renders/m94v.out 1-1

@terminal renders/m94v.out 13-17

The layout rule is still reported, and no hazard: without the setting, this layer does not see the shader's read.
@end

## Step 4 · Measured: the memory targets need, and sharing it {background}

A 1920 by 1080 deferred frame's six targets, the occlusion at half size: for each, the passes it is used in and the
bytes this GPU asked for. Then what they take when targets whose lives do not meet share memory, two ways. Last, two
images bound to one allocation, the first cleared to red, the second read:

@terminal renders/make.out 45-57

@figure slots

One target each, the frame takes 66873600 bytes. The albedo and the normal are done after pass 1, and the lighting
starts in pass 2: the lighting can share with either. Put into the first free slot, the albedo's, which grows from
8294400 bytes to the lighting's 16588800, the frame takes 58579200. Put into the slot nearest its size, the normal's,
50284800. The framework's plan takes the first free slot (Step 9 says why), and this frame shows what that can cost:
8294400 bytes.

The history loads in pass 3 what it wrote the frame before. In case 9, an image bound to memory another image wrote
found that image's contents there, every pixel; the specification (1.4.357) promises nothing better ("writes via one
alias make the contents of memory partially or completely undefined to the other alias"). So if the history shared its
slot, next frame it would read what its sharer wrote.

## Step 5 · What the framework decides {background}

Steps 7 to 10 write the framework's choice for each decision of Steps 2 to 4, and a check of a plan. One choice they
leave to the code that binds the memory. Each slot is memory of its own, an allocation of the slot's size, with every
target in it bound at offset 0, as this lesson's GPU test does. Slots packed one after another into one allocation would
each need an offset that is a multiple of their images' alignment, which the plan does not track.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/FrameGraph/RenderTargets.cpp` (new) | sizes; usage; the plan; its check | 7 to 10 |

The file starts as `frg/src/README.md` shows: the FrameGraph module's `Pch.hpp` (it already has `<cmath>`,
`<algorithm>` and `<numeric>`, which Steps 7 to 10 use), then `<FrameGraph/RenderTargets.hpp>`. Its functions go inside
the module's namespace, `FRG::FrameGraph`. They use nothing from another module, so the file needs no
`using namespace` line.

`FrameGraph/RenderTargets.hpp` is given, with `TargetSize`, `TargetUse`, `TargetLifetime` and `AliasPlan`, and the
messages the checks give. Run `TestEngine.bat 94` from the `frg` folder before writing anything. All 16 tests wait:

@terminal sim/step-0.txt 4-52

# Part 3 · Build it

## Step 7 · Sizes {think sim=7} `VkExtent2D ResolveExtent(const TargetSize& size, VkExtent2D output) noexcept;   std::vector<uint32_t> TargetsToRecreate(const std::vector<TargetSize>& sizes, VkExtent2D oldOutput, VkExtent2D newOutput);`

`ResolveExtent` gives a target's extent for an output's extent. A `TargetSize` holds a `mode`, `Absolute` or
`RelativeToOutput`; for an absolute target its `width` and `height`; for a relative one its `scale` and its `rounding`,
`Up` or `Down`. `TargetsToRecreate` says which targets a resize must make again.

```
TargetSize half;                                     // half: relative to the output, scale 1, rounding Up
half.scale = 0.5f;                                   // half: half the output on each axis
VkExtent2D up = ResolveExtent(half, {127u, 40u});    // up: 64 by 20: 63.5 rounded up, and 20
half.rounding = TargetSize::Rounding::Down;          // half: rounding Down
VkExtent2D down = ResolveExtent(half, {127u, 40u});  // down: 63 by 20: Step 2's target, a texel short
TargetSize shadow;
shadow.mode = TargetSize::Mode::Absolute;            // shadow: its own size, whatever the output
shadow.width = 2048u;                                // shadow: 2048 wide
shadow.height = 1024u;                               // shadow: 1024 high
VkExtent2D s = ResolveExtent(shadow, {640u, 480u});  // s: 2048 by 1024
```

**The contract.** An absolute target is its own width and height. A relative one is each [[axis]] of the output
times the scale, the product in `float`, rounded up for `Up` and down for `Down` to a whole number, and never below
1: an image of 0 pixels cannot be made ("`extent.width` must be greater than `0`", and the same for the height:
`VUID-VkImageCreateInfo-extent-00944` and `-00945`).

@details Need a reminder? std::ceil and std::floor
`std::ceil(x)` (`<cmath>`) is the smallest whole number at or above `x`, and `std::floor(x)` the largest at or below:
`std::ceil(2.25f)` is `3.0f`, `std::floor(2.25f)` is `2.0f`. Both give back a `float` for a `float`; `uint32_t(3.0f)`
is `3u`.
@end

Further cases, each a test's:

| The size | The output | The extent | Why |
|---|---|---|---|
| half, `Up` or `Down` | 128 by 128 | 64 by 64 | 64.0 is whole: the two roundings agree |
| a quarter, `Up` | 125 by 125 | 32 by 32 | 31.25 rounded up: the next whole number, not the nearest |
| a quarter, `Down` | 125 by 125 | 31 by 31 | 31.25 rounded down |
| 0.1f, `Up` | 1920 by 1080 | 192 by 108 | the product in `float`: By hand, first question |
| a third, `Up` | 1920 by 1080 | 640 wide | a third is not exact in binary, but in `float` 1920 times it is 640.0 |
| 0.01f, `Down` | 50 by 1 | 1 by 1 | 0.5 and 0.01 round down to 0, and an [[axis]] is never below 1 |

`TargetsToRecreate` takes every target's size and the output's old and new extents. It gives the numbers, in the order
of the sizes, of the targets whose extent changes: only those must be made again.

```
TargetSize half;
half.scale = 0.5f;                                   // half: half the output, rounding Up
TargetSize full;                                     // full: the output's own size
std::vector<TargetSize> sizes = {half, full, shadow};                             // targets 0, 1 and 2
std::vector<uint32_t> a = TargetsToRecreate(sizes, {127u, 127u}, {128u, 128u});   // a: 1: half is 64 both times
std::vector<uint32_t> b = TargetsToRecreate(sizes, {128u, 128u}, {130u, 130u});   // b: 0, 1: half goes 64 to 65
std::vector<uint32_t> c = TargetsToRecreate(sizes, {128u, 128u}, {128u, 130u});   // c: 0, 1: the heights change
```

**The contract.** A target is listed when its width or its height for the new output differs from that for the old.
The same output twice lists none; the absolute target is never listed.

@byhand
Q: 0.1f of 1920, with the product worked in `double` and then rounded up?
A: 193. `0.1f` is a little over a tenth, 0.100000001490116; 1920 times it in `double` is 192.0000029, whose ceiling is 193. In `float` the product rounds to exactly 192.0. "A scale not exact in binary still gives the size it means" fails (`renders/mutations.out`, "7 extent: in double").
Q: A version that rounds `Up` to the nearest whole number with `std::round`. Which row of the table comes out wrong?
A: The quarter, `Up`: 31, not 32. Half of 127 still gives 64, since `std::round` takes 63.5 away from 0. "Half of an odd size rounds the way it is asked" fails ("7 extent: up as round").
Q: A version of `TargetsToRecreate` that compares only the widths. What is `c`?
A: Empty: the widths are 64 and 128 both times. The half target would keep its 64 rows while the output grows to 130, and "Only the targets whose size changes are recreated" fails ("7 recreate: width only").

**Also required.** `ResolveExtent` is declared `noexcept` in the header, a promise that it throws nothing, and the
definition says it again. cl refuses a definition without it (MSVC 19.51):
`error C2382: 'FRG::FrameGraph::ResolveExtent': redefinition; different exception specifications`.

**Write** `ResolveExtent` and `TargetsToRecreate`, in the new file.

@nudge
Half of 127 is 63.5. In which type is the product taken, and which way does each rounding take it?

@nudge
0.01 of a 1 pixel high window rounds down to 0. What must happen before the [[axis]] is returned?

@nudge
For `TargetsToRecreate`, you already have the function that gives a target's extent for an output. What do you compare?

@mine

@seen Five pass now: the sizes. The other eleven wait for Steps 8 to 10.

## Step 8 · Usage {quick sim=8} `VkImageUsageFlags RequiredUsage(const std::vector<TargetUse>& uses) noexcept;   std::vector<std::string> ValidateUses(const std::vector<TargetUse>& uses);`

`RequiredUsage` turns the list of ways a frame uses a target into the `VkImageUsageFlags` its image is made with.
`ValidateUses` says, one line of text a problem, what in such a list cannot belong to one image.

```
VkImageUsageFlags drawn = RequiredUsage({TargetUse::ColourWrite, TargetUse::Sampled});
                                                     // drawn: COLOR_ATTACHMENT | SAMPLED: Step 3's target, made right
VkImageUsageFlags none = RequiredUsage({});          // none: 0
std::vector<std::string> both = ValidateUses({TargetUse::ColourWrite, TargetUse::DepthWrite});
            // both: "written as both a colour and a depth attachment: a format is one or the other"
```

**The contract.** Each use's bit, below, is ORed in (`|`, bitwise or: a bit set in either value is set in the
result); a use named twice changes nothing, and no use gives 0. `ValidateUses` gives `no use: an image's usage cannot
be 0` for an empty list, `written as both a colour and a depth attachment: a format is one or the other` for a list
with both kinds of attachment, else none.

| `TargetUse` | Its bit | What the frame does |
|---|---|---|
| `ColourWrite` | `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT` | draws colours into it |
| `DepthWrite` | `VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT` | writes depth into it |
| `Sampled` | `VK_IMAGE_USAGE_SAMPLED_BIT` | a shader reads it, through a sampler or with `texelFetch` |
| `Storage` | `VK_IMAGE_USAGE_STORAGE_BIT` | a shader reads or writes it as a storage image |
| `CopySource` | `VK_IMAGE_USAGE_TRANSFER_SRC_BIT` | a copy reads it: it is the copy's source, not its destination |

Further cases, each a test's: `{Storage, Storage}` gives `VK_IMAGE_USAGE_STORAGE_BIT` alone; `{DepthWrite, Sampled,
CopySource}` gives those three bits. An empty list is reported because an image's "`usage` must not be `0`"
(`VUID-VkImageCreateInfo-usage-requiredbitmask`); both attachments because a format is a colour format or a depth
format, never both. `{ColourWrite, Sampled}` gives no line.

@byhand
Q: A version that adds each bit with `+=` instead of ORing it in. What does `{Storage, Storage}` give?
A: 16, which is `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT`: the storage bit is 8, and 8 + 8 is 16. "Usage is every way the target is used" fails ("8 usage: Storage added, not ORed").

**Also required.** `noexcept` on `RequiredUsage`'s definition, as the header declares it. The two lines word for word:
the test compares the whole list.

**Write** `RequiredUsage` and `ValidateUses`.

@details Need a reminder? std::find
`std::find(v.begin(), v.end(), x)` (`<algorithm>`) gives the place of the first element equal to `x`, or `v.end()`
when there is none: `std::find(v.begin(), v.end(), x) != v.end()` asks "does `v` hold `x`?".
@end

@mine

@seen Seven pass now. The nine that need `PlanAliases` wait for Step 9.

## Step 9 · The plan {think sim=9} `AliasPlan PlanAliases(const std::vector<TargetLifetime>& targets);`

`PlanAliases` decides which targets share memory. Each target comes as a `TargetLifetime`: its life, `firstPass` to
`lastPass` (both included), its `bytes`, and `loadsPreviousContents`, whether it reads at its start what it held the
frame before. The `AliasPlan` gives each target a slot, `slotOf` (one entry per target, in the targets' own order),
each slot its size, `slotBytes`, and the frame its `totalBytes`.

```
std::vector<TargetLifetime> frame = {
    {.firstPass = 0u, .lastPass = 1u, .bytes = 100u},   // target 0: passes 0 to 1
    {.firstPass = 2u, .lastPass = 3u, .bytes = 300u},   // target 1: passes 2 to 3
};
AliasPlan p = PlanAliases(frame);   // p.slotOf: 0, 0; p.slotBytes: 300; p.totalBytes: 300
```

Step 4's frame, placed by first use. A slot is *busy until* the last pass of the last target put in it:

| Target | Passes | Bytes | Slots it may take | Goes into | Slot sizes after |
|---|---|---|---|---|---|
| 0 albedo | 0 to 1 | 8294400 | none yet | new slot 0 | 8294400 |
| 1 normal | 0 to 1 | 16588800 | none: slot 0 busy until 1 | new slot 1 | 8294400, 16588800 |
| 2 depth | 0 to 3 | 8294400 | none | new slot 2 | ..., 8294400 |
| 3 occlusion | 1 to 2 | 518400 | none: slots 0 and 1 busy until 1, not before 1 | new slot 3 | ..., 518400 |
| 4 lighting | 2 to 3 | 16588800 | 0 and 1, busy until 1 | slot 0, the first | 16588800, 16588800, ... |
| 5 history | 3, loads | 16588800 | none: it loads | new slot 4, its own | ..., 16588800 |

The total: 16588800 + 16588800 + 8294400 + 518400 + 16588800 = 58579200, Step 4's.

**The contract.** The targets are taken in order of `firstPass`, those with the same `firstPass` in the order given.
Each goes into the first slot, in the order the slots were opened, whose last target's `lastPass` is before its
`firstPass`, strictly, and that no loading target owns; with none, into a new slot. A loading target always opens a new
slot, and no later target takes it. A slot's size is its largest target's bytes; the total is the slots' sizes, summed.

Why the first free slot, not the one nearest in size: the same lives then give the same slots whatever the sizes, so a
resize changes the bytes and not the plan.

Further cases, each a test's:

| Targets (passes) | `slotOf` | Why |
|---|---|---|
| 0 to 2, 2 to 3 | 0, 1 | both live in pass 2: one is read while the other is written |
| 0, loads; 1; 2 | 0, 1, 1 | the loading target keeps slot 0; the other two take turns in slot 1 |
| 2 to 3, 0 to 1 | 0, 0 | taken by first use: target 1 first, into slot 0; target 0 after it |
| 2, 0 to 2, 0 to 1 | 1, 0, 1 | the order is 1, 2, 0: target 1 opens slot 0, target 2 slot 1, target 0 joins target 2 |

@details Need a reminder? std::iota and std::stable_sort
`std::iota(v.begin(), v.end(), 0u)` (`<numeric>`) fills `v` with 0, 1, 2 and on. `std::stable_sort(v.begin(), v.end(),
less)` (`<algorithm>`) sorts `v` by the lambda `less(a, b)`, "does `a` come before `b`?", and keeps elements that tie
in the order they had: sorting `{"bb", "a", "cc"}` by length gives `{"a", "bb", "cc"}`.
@end

@details Need a reminder? Designated initialisers
`{.firstPass = 0u, .lastPass = 1u, .bytes = 100u}` (C++20) makes a `TargetLifetime` by naming its members, in the
order the struct declares them. A member left out keeps its default from the header: here `loadsPreviousContents`,
`false`.
@end

@byhand
Q: A version with no sort, taking the targets in the order given. What is `slotOf` for the third row, 2 to 3 then 0 to 1?
A: 0, 1. Target 0 opens slot 0, busy until 3; target 1, first used in pass 0, finds no slot free before pass 0, and opens slot 1. Memory wasted, never two live together. "Targets out of order are placed by first use" fails ("9 plan: no sort").
Q: A version that lets a target into a slot busy until its first pass, not only before it. The first row?
A: 0, 0: both in slot 0, live together in pass 2. "Targets used in one pass never share" fails ("9 plan: same pass shares").
Q: A version that takes the last free slot, not the first. Where does Step 4's lighting go, and which test fails?
A: Into slot 1, the normal's, and the frame takes 50284800 bytes: a plan that is safe, and smaller. The test of Step 4's frame fails, and two of Step 10's; all three wait for `ValidateAliases`, so no test that runs at this step fails, and the mistake shows only once Step 10 is written ("9 plan: the last free slot").
Q: A version that writes each slot at the target's place in the sorted order, not at its own number. The fourth row?
A: 0, 1, 1: target 1's slot written first, at place 0. "Targets out of order are placed by first use" fails ("9 plan: slot by place in the order").

**Write** `PlanAliases`.

@nudge
A slot needs three facts kept beside it while targets are placed. Its size is one; which two decide whether it is free?

@nudge
Which `TargetLifetime` should go first, and how do you visit them in that order without losing their own numbers?

@nudge
A loading target opens a slot. What must stop every later target from taking that slot?

@mine

@seen Eleven pass now. The five that need `ValidateAliases`, Step 4's frame and the GPU test among them, wait for
Step 10.

## Step 10 · Its check {think sim=10} `std::vector<std::string> ValidateAliases(const std::vector<TargetLifetime>& targets, const AliasPlan& plan);`

`ValidateAliases` checks a plan against the targets it is for, whoever made it: a plan made for another frame, or
edited by hand, must not be trusted to bind memory. It gives one line a problem, and nothing for a safe plan.

```
std::vector<TargetLifetime> frame = {
    {.firstPass = 0u, .lastPass = 1u, .bytes = 100u},   // target 0: passes 0 to 1
    {.firstPass = 1u, .lastPass = 2u, .bytes = 100u},   // target 1: passes 1 to 2
};
AliasPlan p = PlanAliases(frame);                          // p.slotOf: 0, 1; two slots of 100; total 200
std::vector<std::string> safe = ValidateAliases(frame, p); // safe: empty
p.slotOf[1] = 0u;                                          // p: both targets in slot 0
std::vector<std::string> bad = ValidateAliases(frame, p);
                    // bad: "targets 0 and 1 share slot 0 and are both live in pass 1"
```

**The contract.** The lines come in this order, in these words. A wrong number of placements is the only line. A slot
past the plan's slots ends the check once the total has been compared. It must not read past `slotBytes`.

| Order | The problem | Its line |
|---|---|---|
| 1 | `slotOf` has not one entry per target | `the plan places N targets, the frame has M` |
| 2 | each target, in order: its slot at or past the number of slots | `target I is in slot S, the plan has K` |
| 2 | otherwise its slot smaller than the target | `slot S holds B bytes, target I needs N` |
| 3 | the slots' sizes, summed, not `totalBytes` | `the plan's total is T bytes, its slots add to S` |
| 4 | each pair, a before b, in one slot and live in one pass | `targets A and B share slot S and are both live in pass P` |
| 5 | each loading target, with each other target of its slot, in order | `target A loads what it held last frame, and slot S holds target B too` |

Two targets meet when the larger of their first passes is at or below the smaller of their last passes; P is that
larger first pass, the first pass both are live in. A loading target is reported even as its slot's first target,
and whether the lives meet or not (By hand, second question, says why).

Further cases, each a test's, on Step 4's plan (slots 0, 1, 2, 3, 0, 4):

| The change | The lines |
|---|---|
| the last placement dropped | `the plan places 5 targets, the frame has 6` |
| target 2 into slot 7 | `target 2 is in slot 7, the plan has 5` |
| target 2 into slot 5, one past the last | `target 2 is in slot 5, the plan has 5` |
| slot 0 shrunk to 8294400 bytes | `slot 0 holds 8294400 bytes, target 4 needs 16588800`, then `the plan's total is 58579200 bytes, its slots add to 50284800` |
| the occlusion, 3, into slot 0 | `targets 0 and 3 share slot 0 and are both live in pass 1`, then `targets 3 and 4 share slot 0 and are both live in pass 2` |
| the history, 5, into slot 0 | `targets 4 and 5 share slot 0 and are both live in pass 3`, then `target 5 loads what it held last frame, and slot 0 holds target 0 too`, then the same for target 4 |

Step 4's plan itself gives no line.

@details Need a reminder? std::max, std::min and std::to_string
`std::max(a, b)` and `std::min(a, b)` (`<algorithm>`) give the larger and the smaller of two values of one type:
`std::max(1u, 2u)` is `2u`. `std::to_string(7u)` (`<string>`) is the text `"7"`.
@end

@byhand
Q: In the slot-7 row, target 2 is the depth, live in passes 0 to 3 beside the other five targets. Why no line about them?
A: Its slot does not exist, so there is no slot to compare lives in: after the total, the check stops (a stop checked only by reading: Also required, below).
Q: The history row: the history (pass 3) and the albedo (passes 0 to 1) never meet. Why is target 0 named?
A: The history reads, in pass 3, what it held last frame. The albedo writes slot 0 in pass 0 of this frame, before that read, so what the history finds is not its own. Any other target in its slot writes over it, whether their lives meet or not.
Q: A version that reports a pair only when the larger first pass is below the smaller last pass. The occlusion row?
A: No line at all: targets 0 and 3 meet only in pass 1, where 1 is not below 1; 3 and 4 only in pass 2. "Targets of one slot live in one pass, and a loading target that shares, are reported" fails ("10 check: overlap off by one").
Q: A version that counts a slot as past the slots only when its number is above the number of slots. The slot-5 row?
A: Slot 5 passes as a slot, and the check reads `slotBytes[5]`, one past the end of the list: undefined behaviour. "A plan that is the wrong length, or points past its slots, is reported" fails ("10 check: slot number off by one").

**Also required.** After a slot past the slots, the total is still compared, and then nothing more. No test has a
wrong total beside such a slot, and in the tests that target is alone in its slot, so nothing more would be said
either way: this is checked only by reading your code ("10 check: no stop after a target past the slots (passes)"
passes every test).

**Write** `ValidateAliases`.

@nudge
While checking each target's slot, how will you remember, after the total, that a slot was past the end?

@nudge
For each pair, which two numbers bound the passes both targets are live in?

@nudge
A loading target with any other target in its slot is a line. Which loop finds the others, and in what order?

@mine

@seen All 16.

# Run the tests

## Step 11 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 94
TestEngine.bat 94 upto
```

@tests
Half of an odd size rounds the way it is asked | Up and Down are ceil and floor, below a half too
A scale not exact in binary still gives the size it means | the product is taken in float
A relative target is never smaller than one pixel | the floor of 1
An absolute target is its own size, whatever the output | the output is not used for it
Only the targets whose size changes are recreated | both [[axes]] compared, before and after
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

**Done when** all 16 pass, and `TestEngine.bat 94 upto` passes too. The GPU test needs a GPU; without one it is
skipped, and says so.

@details Deeper: how the tests themselves were tested
33 wrong versions of the course's reference engine's code for this lesson, each one mistake against a rule of
Steps 7 to 10, were run through `TestEngine.bat 94` (`renders/mutations.py`; its output, `renders/mutations.out`).
32 fail at least one test. The one marked "(passes)" passes all 16: the check going on after a target placed past
the slots, which Step 10 calls checked only by reading.
@end

@box At work
A renderer with a render graph ([Lesson 65](lesson:65), [Lesson 66](lesson:66)) knows every target's first and last
pass. It plans again when the passes or the output's size change, and each target's first use clears it or writes every
pixel: what it finds there is another target's. A renderer can also pack slots into one allocation, at offsets that suit
the images' alignment, and choose slots by size as well as by life.
@end

# Where this shows up next

- [Lesson 95](lesson:95), the visibility buffer, opens with this lesson's fixit: a colleague's memory packer that saves
  more memory than the plan.
- [Lesson 98](lesson:98) plans a whole frame's memory with `PlanAliases`, from Lesson 65's lives.
- [Lesson 147](lesson:147) sizes its targets with `ResolveExtent` and makes them with `RequiredUsage`.
