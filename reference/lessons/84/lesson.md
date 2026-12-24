lesson: 84
title: Conditional rendering
emoji: 🚦
kind: Engine
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps, each tested.
shape: 4

# Warm-up

One fixit from Lesson 83, about ten minutes. A colleague's mesh pool gives its first two meshes the right vertices,
and its third mesh vertices past the end of the pool. Before you open a hint, say what `firstIndex` counts and what
`vertexOffset` counts.

@fixit 83a

# Before you start

@outcome
Commands the GPU runs or skips by a value in a buffer, read when they run: `VK_EXT_conditional_rendering`. With the
value written on the GPU from an occlusion query, an object is drawn only if its box was seen, and the CPU never waits
for the answer.

**Time:** about two hours. Ten minutes of warm-up, thirty-five of reading with measurements, then four steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A condition read on the GPU {background}

**What it is for.** Lesson 81's culling with queries reads each box's count on the CPU, so it decides a frame or two
late ([Lesson 81](lesson:81#step-9), Step 9). An occlusion query counts the samples that pass the depth test between
its begin and its end ([Lesson 81](lesson:81#step-2), Step 2): a box with a count of 0 was hidden. Conditional
rendering [[moves]] the decision to the GPU, in the same command buffer: the box is drawn in a query, and the object
after it is drawn only if the box passed a sample.

**Where it sits.** Two commands mark a stretch of a command buffer. `vkCmdBeginConditionalRenderingEXT` names a buffer
and an offset in it; `vkCmdEndConditionalRenderingEXT` ends the stretch. The 32-bit value at that offset is the
{{predicate|predicate|predicates|The 32-bit value in a buffer that conditional rendering reads on the GPU: not 0 runs the commands inside the condition, 0 skips them.}}.
The commands between the two run only if the predicate is not 0; with the flag
`VK_CONDITIONAL_RENDERING_INVERTED_BIT_EXT` on the begin, only if it is 0.

@figure condition

The predicate is read on the GPU when the commands run, not when they are recorded. So the GPU can write it earlier in
the same command buffer: before the begin, and left alone until the end. (Specification quotes and
VUIDs on this page are Vulkan 1.4.357's, `renders/spec-1.4.357.txt`.)

@details Deeper: a predicate that changes inside the condition
"If the value of the predicate in buffer memory changes while conditional rendering is active, the rendering commands
may be discarded in an implementation-dependent way. Some implementations may latch the value of the predicate upon
beginning conditional rendering while others may read it before every rendering command." Not measured here.
@end

## Step 2 · Measured: draws inside a condition {background}

The triangle of [Lesson 83](lesson:83#step-2), Step 2, in each quadrant of a 64 by 64 target. Draws 0 and 1 always
run. Draws 2 and 3 sit inside a condition on a buffer's first 32 bits. The program is plain Vulkan, not in your copy:
`renders/make.out` is its run, on validation layer 1.4.357 and the course's GPU, lavapipe (a software GPU), and
`renders/words.out` the layer's words for each rule it reported. Its callback returns `VK_FALSE`, so every reported
call goes on:

@terminal renders/make.out 1-16

A predicate of 1 ran the two draws, 0 skipped them, and 0 inverted ran them again. A predicate of 256, whose lowest byte
is 0, ran them: the whole 32-bit value is tested, not a byte or a bit of it. Case 1 is what the device supports: the
condition itself (`conditionalRendering`), and not `inheritedConditionalRendering`, the condition of a primary command
buffer reaching into a secondary one it runs.

## Step 3 · Measured: other commands inside a condition of 0 {background}

A dispatch that writes 7, a fill of 9, and, inside the rendering, a clear of the colour attachment to draw 2's colour,
each inside a condition of 0:

@terminal renders/make.out 17-21

The dispatch was skipped: its word is still 0. The fill ran. The clear, a `vkCmdClearAttachments`, was skipped. The
specification names exactly these, "drawing commands, dispatching commands, and clearing attachments with
vkCmdClearAttachments", and "Other rendering commands remain unaffected".
So work that must happen whatever the predicate says goes outside the condition, or is a transfer such as the fill.

## Step 4 · Measured: a predicate from an occlusion query {background}

### The query's count as the predicate

An occluder, top-left. A box in an occlusion query, top-left behind the occluder or top-right in the open. The
rendering ended. The query's count copied into the predicate with `vkCmdCopyQueryPoolResults`, waiting on the GPU for
the count. A barrier, or none. The rendering begun again. The object, bottom-left, inside a condition on the
predicate. A barrier makes later commands wait for earlier ones ([Lesson 26](lesson:26#step-2), Step 2): here the
condition's read waits for the copy's write.

@figure from_query

@terminal renders/make.out 22-37

The box behind the occluder passed 0 samples, and the object was skipped. In the open the box passed 338, and the
object was drawn. Without the barrier (case 9) the course's GPU drew the same, and the layer said nothing with
synchronization validation on. As in [Lesson 82](lesson:82#step-4), Step 4, its silence is no proof, so the barrier
stays.

### The predicate's place

Then three predicates that each break one rule of the predicate's place:

@terminal renders/make.out 38-47

The layer (1.4.357) reported each rule, and with the calls let through each condition was begun anyway. At an offset
of 2 the draws were skipped; through the storage buffer they ran. At 16 in 16 bytes they {os|ran in this run, and in four
of five runs of that case alone|were skipped in this run, where on Windows they ran in
four of five runs of that case alone} (`renders/case12.out`): the GPU read whatever lay past the buffer's end.

### Case 8 with one thing wrong

Then case 8, the box in the open with a barrier, three more times, each with one thing wrong. The object was drawn
each time:

- **The copy's usage** (case 13). The predicate made with the conditional rendering usage alone; a copy into it needs
  `TRANSFER_DST` too (the VUID ending 00825).
- **The feature** (case 14). A device made with the extension but not its `conditionalRendering` feature has the two
  commands, but its barrier may not name the condition's stage (03931).
- **A query never begun** (case 15). The box drawn with no query around it (08752): the copy wrote nothing, and the
  predicate kept its fill bytes, `0xEE`, which are not 0.

@details Deeper: the run of cases 13 to 15, and the rules' words
@terminal renders/make.out 48-63

01983: "offset must be less than the size of buffer by at least 32 bits". 08752: "All queries used by the command must
have been made available by prior executed commands". 00825: "dstBuffer must have been created with the
`VK_BUFFER_USAGE_TRANSFER_DST_BIT` usage flag set". 03931: "If the conditionalRendering feature is not enabled,
dstStageMask must not contain `VK_PIPELINE_STAGE_2_CONDITIONAL_RENDERING_BIT_EXT`". In case 15 the layer's own words
came before the rule (`renders/case15.out`): "vkCmdCopyQueryPoolResults(): Requesting a copy from query to buffer on
VkQueryPool 0xf000000000f query 0: waiting on a query that has been reset and not issued yet." (The handle number is
this run's.)
@end

Under the tests, whose callback returns `VK_TRUE`, the layer stops each call it reports, and it is not made at all.

@details Deeper: cases 10 to 15 with the calls stopped, as under the tests
The same program, its callback returning `VK_TRUE` (`renders/stop.out`):

@terminal renders/stop.out 38-72

- **Cases 10 to 12.** The begin was stopped, so no condition was begun. The end then had no condition to end, and was
  reported too (the VUIDs ending 01985 and 01986). All four draws ran.
- **Case 13.** The copy was stopped: the predicate kept its `0xEE` bytes, so the object was drawn. The rest of the
  command buffer ran, and `vkQueueSubmit` returned `VK_SUCCESS`.
- **Case 14.** The barrier was stopped; the picture is case 8's.
- **Case 15.** 08752 is checked when the command buffer is submitted. The layer refused the whole `vkQueueSubmit`,
  which returned `VK_ERROR_VALIDATION_FAILED_EXT`, and nothing in the command buffer ran, not even the occluder. The
  program fills the buffer it reads the picture back into with 0 before each submit, so 0 pixels in every quadrant
  means nothing was drawn.
@end

## Step 5 · What the framework decides {background}

Ask the device first (Step 7), check the predicate's place before the begin (Step 8), load the two commands
(Step 9), and make a query's answer a predicate in one call (Step 10).

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Commands/ConditionalRendering.cpp` (new) | every function of this lesson | 7 to 10 |

The file starts as `frg/src/README.md` shows: the Commands module's `Pch.hpp` first, then its own header,
`Commands/ConditionalRendering.hpp`, and `Devices/Device.hpp` for `Device`. Its functions go inside the module's
namespace, `FRG::Commands`, with a `using namespace` line above it for each other module they use: `FRG::Core` (for
`Result` and `Error`) and `FRG::Devices` (for `Device`).

`ConditionalRendering.hpp` is given, with `ConditionalSupport` and the class `ConditionalRendering`. Run
`TestEngine.bat 84` from the `frg` folder before writing anything. All 8 tests wait, each for the first function it
needs:

@terminal sim/step-0.txt 4-23

# Part 3 · Build it

## Step 7 · What the device supports {quick sim=7} `ConditionalSupport QueryConditionalRendering(VkPhysicalDevice physical);   bool Executes(uint32_t predicate, bool inverted) noexcept;`

`QueryConditionalRendering` asks a GPU the question of Step 2's case 1, into the given `ConditionalSupport`:
`extension`, then the two features, each false to start with. `Executes` is Step 1's rule as a function. What the query
is built from, each met in [Lesson 78](lesson:78#step-7), Step 7:

- **The device's extensions.** `vkEnumerateDeviceExtensionProperties` lists them in two calls: once with a null array
  for the count, then with an array of that count to fill.
- **The `pNext` chain, for reading.** One call of `vkGetPhysicalDeviceFeatures2` fills a `VkPhysicalDeviceFeatures2`
  and the `VkPhysicalDeviceConditionalRenderingFeaturesEXT` on its `pNext`, each naming itself in its `sType`
  ([Lesson 06](lesson:6#step-5), Step 5). Hand the second, the extension's, to Vulkan only on a device that has the
  extension.
- **A `VkBool32`.** Each feature comes back as `VK_TRUE` or `VK_FALSE`; the support holds a `bool`.

With `device` an FRG device on the course's GPU:

```
ConditionalSupport s = QueryConditionalRendering(device.PhysicalHandle());
                                              // s: extension true, conditionalRendering true,
                                              //   inheritedConditionalRendering false, as in Step 2's case 1
bool a = Executes(256u, false);               // a: true: the whole 32 bits, 0x00000100, are not 0
bool b = Executes(0u, true);                  // b: true: 0, inverted
bool c = Executes(1u, true);                  // c: false: not 0, inverted
```

**The contract.** `extension` is true exactly when the device lists `VK_EXT_conditional_rendering`; with it, each
feature is the device's own, read from its own member; without it, both stay false. `Executes` is true for a predicate
that is not 0, and the flag turns that answer round. Neither can fail.

Further cases: `Executes(1u, false)` and `Executes(0xFFFFFFFFu, false)` are true; `Executes(0u, false)` is false.

@byhand
Q: A version of `Executes` that tests only the predicate's lowest bit. What is `a`?
A: false: 256 is 0x00000100, and its lowest bit is 0. "Commands run on a predicate that is not 0, or inverted, on 0" fails (`renders/mutations.out`, "7 executes: low bit only").
Q: A version that leaves `inverted` out. What are `b` and `c`?
A: `b` false and `c` true, both turned round. The same test fails ("7 executes: inverted ignored").
Q: A version that reads `inheritedConditionalRendering` from the structure's `conditionalRendering` member. What is `s.inheritedConditionalRendering`?
A: true, where the GPU says false. "The support is what Vulkan reports for it" asks Vulkan itself and fails ("7 support: inherited from the other").
Q: The features structure made without its `sType`. What is `s.conditionalRendering`?
A: false: Vulkan does not know the structure on the chain, so nothing fills it. The same test fails, and the layer said nothing of it. The two draw tests ask your support too, and are skipped, saying "the GPU lacks conditional rendering": "5 of 6 passing" ("7 support: feature structure without its sType").

**Also required.** No validation error: the support test fails on any, such as a `VkPhysicalDeviceFeatures2` without
its `sType` (`VUID-VkPhysicalDeviceFeatures2-sType-sType`; "7 support: features2 without its sType", in
`renders/keep/`). The extension's structure only on a device with the extension is checked only by reading: the
course's GPU has it ("7 support: features asked without the extension (passes)").

**Write** `QueryConditionalRendering` and `Executes`, the first functions of `ConditionalRendering.cpp`.

@details Need a reminder? Finding a name in a list of C strings
`std::strcmp(a, b)` (`<cstring>`) is 0 when two C strings are equal. An extension's name is a C string in
`VkExtensionProperties::extensionName`, and `VK_EXT_CONDITIONAL_RENDERING_EXTENSION_NAME` is the name as a C string.
@end

@mine

@seen Two pass now: the support and `Executes`.

## Step 8 · The predicate's place {quick sim=8} `std::vector<std::string> ValidatePredicate(VkBufferUsageFlags usage, VkDeviceSize bufferSize, VkDeviceSize offset, bool writtenByCopy = false);`

`ValidatePredicate` is Step 4's rules of a predicate's place as a check, run before the begin: a buffer made with
`usage`, of `bufferSize` bytes, the predicate at `offset`. `writtenByCopy` says the caller will also copy a query's
count into it with Step 10's function. Each problem is one string that ends with the VUID the layer gives the rule, in
parentheses, so its reader can look the rule up:

| The rule | It ends with |
|---|---|
| the usage has `VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT` | `(VUID-VkConditionalRenderingBeginInfoEXT-buffer-01982)` |
| the offset is a multiple of 4 | `(VUID-VkConditionalRenderingBeginInfoEXT-offset-01984)` |
| 4 bytes fit from the offset to the buffer's end | `(VUID-VkConditionalRenderingBeginInfoEXT-offset-01983)` |
| with `writtenByCopy`: the usage has `VK_BUFFER_USAGE_TRANSFER_DST_BIT` | `(VUID-vkCmdCopyQueryPoolResults-dstBuffer-00825)` |

```
const VkBufferUsageFlags both = VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
std::vector<std::string> last = ValidatePredicate(both, 16u, 12u);
                                              // last: empty: bytes 12 to 15, the last 4 of 16
std::vector<std::string> odd = ValidatePredicate(both, 16u, 2u);
                                              // odd: 1 problem, "an offset of 2, not a multiple of 4 "
                                              //   "(VUID-VkConditionalRenderingBeginInfoEXT-offset-01984)"
std::vector<std::string> all = ValidatePredicate(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 16u, 18u, true);
                                              // all: 4 problems, ending 01982, 01984, 01983 and 00825
```

**The contract.** Every rule is checked, and one problem is added for each one broken; an empty list means nothing is
wrong. The words before the VUID are yours: what is wrong, with its numbers.

Further cases, in a buffer of 16 bytes:

| Usage | Offset | `writtenByCopy` | Problems |
|---|---|---|---|
| both | 0 | no | none |
| a storage buffer's only | 0 | no | 01982 |
| both | 16 | no | 01983 |
| both | 13 | no | 01984 and 01983 |
| both | 100 | no | 01983 |
| conditional rendering only | 0 | no | none |
| conditional rendering only | 0 | yes | 00825 |
| both | 0 | yes | none |

16 minus 100 on unsigned 64-bit numbers is no negative number: it wraps round to 18446744073709551532.

@byhand
Q: A version that stops at the first problem it finds. What is `all`?
A: One problem, the 01982. "A buffer made without the usage, a misaligned offset and one past the end are reported" expects 3 at an offset of 18, and fails ("8 predicate: stops at the first problem").
Q: A version whose room test is `bufferSize - offset < 4u` alone. Which row of the table changes?
A: The row with 100: no problem, where 01983 is due. The same test fails ("8 predicate: room without the past-the-end test").
Q: A version whose room test asks for more than 4 bytes, `<= 4u`. What is `last`?
A: One problem, 01983, for a place that is right. "A predicate in the right place has no problem" fails ("8 predicate: end strict").
Q: A version that checks `TRANSFER_DST` without asking `writtenByCopy`. Which row changes?
A: Conditional rendering only, offset 0, no copy: 00825 where there should be nothing. "A predicate a copy writes needs TRANSFER_DST usage too" fails ("8 predicate: copy usage always checked").

**Also required.** The tests look only for the VUIDs: a 01984 message without its offset passes every test
("8 predicate: no numbers in the text (passes)"), so the contract's numbers are checked only by reading.

**Write** `ValidatePredicate`.

@details Need a reminder? Testing one bit of a set of flags
`flags & bit` keeps only that bit: it is 0 when the bit is not set. `std::to_string(13u)` is the text "13".
@end

@mine

@seen Five pass now.

## Step 9 · The commands {quick sim=9} `static Core::Result<ConditionalRendering> Load(const Devices::Device& device);   void Begin(VkCommandBuffer cmd, VkBuffer buffer, VkDeviceSize offset, bool inverted = false) const;   void End(VkCommandBuffer cmd) const;`

`ConditionalRendering::Load` finds the extension's two commands on a device. `Begin` and `End` record them. What they
are built from:

- **Commands the loader does not hand out.** An extension's command is asked of the device by name, as
  `DeviceFunctions::Load` does ([Lesson 10](lesson:10#step-38), Step 38). `vkGetDeviceProcAddr`, given the `VkDevice`
  (`Handle()`), returns a generic function pointer to cast to the command's type, or null on a device made without the
  extension. The class keeps the two, `begin_` and `end_`, null until `Load` fills them.
- **A failure with its reason.** `Result<T>` holds a value or an `Error` ([Lesson 10](lesson:10#step-1), Step 1).
- **The begin's structure.** A `VkConditionalRenderingBeginInfoEXT` holds its `sType`, the buffer, the offset and the
  flags, `VK_CONDITIONAL_RENDERING_INVERTED_BIT_EXT` or 0. The end takes only the command buffer.

From `Test84Conditional.cpp`: `kit`, a device made with the extension and its feature; `plain`, one made without the
extension (the test's `gpu`); `predicate`, 8 bytes the CPU writes, with the conditional rendering usage.
`DrawAndCount(kit, before, inside)` records `before`, then `inside` within a rendering of a 64 by 64 target, and
returns each square's pixels (`inside`'s second parameter is for Step 10). `vkCmdDraw(cmd, 6u, 1u, 0u, i)` draws
square `i`, 8 by 8 pixels in a colour of its own, in row `i / 4` and column `i % 4` of 16-pixel cells.

```
Result<ConditionalRendering> none = ConditionalRendering::Load(plain->gpu.device);
                                              // none: an error, FeatureUnsupported
Result<ConditionalRendering> c = ConditionalRendering::Load(kit->gpu.device);
                                              // c: a value, holding both commands
const uint32_t values[2] = {0u, 1u};
std::memcpy(predicate.MappedData(), values, 8u);   // the predicate: 0 at offset 0, 1 at offset 4
std::vector<uint32_t> px = DrawAndCount(*kit, [](VkCommandBuffer) {}, [&](VkCommandBuffer cmd, const std::function<void()>&) {
    vkCmdDraw(cmd, 6u, 1u, 0u, 0u);               // square 0: no condition
    c->Begin(cmd, predicate.Handle(), 0u);        // a condition on the 0
    vkCmdDraw(cmd, 6u, 1u, 0u, 1u);               // square 1
    c->End(cmd);
    c->Begin(cmd, predicate.Handle(), 4u);        // a condition on the 1
    vkCmdDraw(cmd, 6u, 1u, 0u, 2u);               // square 2
    c->End(cmd);
    c->Begin(cmd, predicate.Handle(), 0u, true);  // a condition on the 0, inverted
    vkCmdDraw(cmd, 6u, 1u, 0u, 3u);               // square 3
    c->End(cmd);
});                                               // px, squares 0 to 3: 64, 0, 64, 64 pixels
```

**The contract.** `Load` gives `FeatureUnsupported` when either command is null, and the loaded object otherwise.
`Begin` records the begin of `buffer` at `offset`, with the inverted flag only when `inverted`; `End` records the end.

One further case: `Begin` or `End` on a `ConditionalRendering` that `Load` did not make, its pointers null. Each
first checks its pointer, reports the bug with `FRG_ASSERT` ([Lesson 05](lesson:5#step-18), Step 18) and returns, so
with a handler that returns, as a test's does, the program goes on.

@byhand
Q: A version of `Begin` that always records the flags as 0. What is `px`?
A: 64, 0, 64, 0: square 3's condition is on the 0, no longer inverted. "Draws inside a condition run as the predicate says, and those outside always" fails ("9 begin: inverted ignored").
Q: A version of `Begin` that always records offset 0. What is `px`?
A: 64, 0, 0, 64: square 2's condition reads the 0 too. The same test fails ("9 begin: offset 0").
Q: A version of `Load` that never checks the pointers. What is `none`?
A: A value, whose two pointers are null. "A device made without the extension has no commands to load" fails ("9 load: no check").
Q: A version of `End` that records nothing. What happens to the test's command buffer?
A: The command buffer ends with a condition still active. Layer 1.4.357 reports "vkEndCommandBuffer(): Ending command buffer with active conditional rendering." (`VUID-vkEndCommandBuffer-None-01978`), and, at the next begin, "vkCmdBeginConditionalRenderingEXT(): Conditional rendering is already active." (01980). Under the tests' messenger `vkEndCommandBuffer` fails, so nothing runs, and both draw tests fail with "the commands did not run: vkEndCommandBuffer(buffer)" ("9 end: records nothing"; `renders/keep/9_end_records_nothing.txt`).

**Also required**, checked only by reading:

- `Load` checks both pointers, though on the course's GPU a device without the extension had neither command
  (`renders/make.out`, case 16; "9 load: only begin checked (passes)").
- The `return` after each `FRG_ASSERT`, as no test calls `Begin` or `End` on an object `Load` did not make ("9 begin:
  no null guard (passes)", "9 end: no null guard (passes)").

**Write** `ConditionalRendering::Load`, `Begin` and `End`.

@details Need a reminder? Casting a function pointer
`reinterpret_cast<int (*)(int)>(p)` gives a generic function pointer `p` the type of a function that takes an `int` and
returns one, so it can be called as one. Vulkan's header names each command's type `PFN_` and the command's name.
@end

@mine

@seen Seven pass now.

## Step 10 · A query's answer as a predicate {think sim=10} `void RecordPredicateFromOcclusion(VkCommandBuffer cmd, VkQueryPool pool, uint32_t query, VkBuffer predicate, VkDeviceSize offset);`

`RecordPredicateFromOcclusion` is Step 4's figure in one call: it records, outside any rendering, the copy of query
`query` of `pool` into `predicate` at `offset`, and the barrier from that copy to the condition's read. It returns
nothing: it only records. What it is built from:

- **The copy on the GPU.** `vkCmdCopyQueryPoolResults` copies query results into a buffer, without the CPU in between
  ([Lesson 81](lesson:81#step-11), Step 11): the pool, the first query and how many, the buffer and its offset, the
  stride between results, and flags. The flags decide each result's size and whether the copy waits, on the GPU, for
  the count.
- **The barrier.** The condition reads what the copy wrote, so the read must wait for the write: one
  `VkMemoryBarrier2` in a `VkDependencyInfo`, recorded with `vkCmdPipelineBarrier2`, the shape of Lesson 26's
  `RecordHostReadBarrier` ([Lesson 26](lesson:26#step-15), Step 15). Its source is the copy's stage and its write; its
  destination is the condition's stage and its read.

Step 9's `kit`, `c` and `DrawAndCount(kit, before, inside)` again; `pool` an occlusion query pool of 2 queries, and
`predicate` 8 bytes made with both usages. `inside` is now given `again`, which begins the rendering once more,
keeping its pixels:

```
std::memset(predicate.MappedData(), 0xEE, 8u);  // the predicate: 8 bytes of 0xEE
std::vector<uint32_t> px = DrawAndCount(*kit,
    [&](VkCommandBuffer cmd) { vkCmdResetQueryPool(cmd, pool, 0u, 2u); },
    [&](VkCommandBuffer cmd, const std::function<void()>& again) {
        vkCmdBeginQuery(cmd, pool, 0u, 0u);
        vkCmdDraw(cmd, 6u, 1u, 0u, 0u);           // box 0, square 0: in the target
        vkCmdEndQuery(cmd, pool, 0u);
        vkCmdBeginQuery(cmd, pool, 1u, 0u);
        vkCmdDraw(cmd, 6u, 1u, 0u, 16u);          // box 1, square 16: below the target
        vkCmdEndQuery(cmd, pool, 1u);
        vkCmdEndRendering(cmd);
        RecordPredicateFromOcclusion(cmd, pool, 0u, predicate.Handle(), 0u);
        RecordPredicateFromOcclusion(cmd, pool, 1u, predicate.Handle(), 4u);
        again();                                  // the rendering begun again, keeping its pixels
        c->Begin(cmd, predicate.Handle(), 0u);
        vkCmdDraw(cmd, 6u, 1u, 0u, 5u);           // box 0's object, square 5
        c->End(cmd);
        c->Begin(cmd, predicate.Handle(), 4u);
        vkCmdDraw(cmd, 6u, 1u, 0u, 6u);           // box 1's object, square 6
        c->End(cmd);
    });                                           // px[5]: 64 pixels; px[6]: 0
uint32_t written[2];
std::memcpy(written, predicate.MappedData(), 8u);  // written: 64 and 0, each box's samples
```

**The contract.** One copy of query `query` into `predicate` at `offset`: one 32-bit result, the copy waiting on the
GPU for the count. Then the one barrier above. Draws begun after it, inside a condition on that predicate, run only if
the query's draws passed a sample.

Three rules are the caller's, as the header says: Step 4's cases 13 to 15 (00825, 03931, 08752). The call also goes
outside any rendering (`VUID-vkCmdCopyQueryPoolResults-renderpass`), checked only by reading: no case here records it
inside one.

@byhand
Q: A version that copies to offset 0 every time. What are `written`, `px[5]` and `px[6]`?
A: `written` is 0 and 4008636142: box 1's 0 overwrote box 0's 64, and offset 4 keeps its `0xEE` bytes, 0xEEEEEEEE. So `px[5]` is 0 and `px[6]` is 64, the wrong way round. "A predicate written from an occlusion query decides a draw with no CPU read" fails ("10 copy: offset 0").
Q: A version that copies 64-bit results. What are `written`, `px[5]` and `px[6]`?
A: The right ones, `written` 64 and 0, `px[5]` 64 and `px[6]` 0: box 0's 64-bit result writes 64 and then 0 over offset 4. But layer 1.4.357 reports the second copy, "vkCmdCopyQueryPoolResults(): dstOffset (4) is not a multiple of 8." (`VUID-vkCmdCopyQueryPoolResults-flags-00823`), and the test fails on any validation error. The same test fails ("10 copy: 64-bit").
Q: A version that leaves out `VK_QUERY_RESULT_WAIT_BIT`. What can `written[0]` be?
A: 64 or 4008636142. Without the flag, a copy of a count that is not ready yet writes nothing. So `written[0]` keeps the four `0xEE` bytes, 0xEEEEEEEE, and "A predicate written from an occlusion query decides a draw with no CPU read" fails on `written[0] == 64u`. If the count is ready when the copy runs, it is 64 and every test passes. Here it was 4008636142 in all 10 runs of that change alone (`renders/nowait.out`, `renders/keep_nowait/`). But whether the count is ready in time is the GPU's timing, which no test controls, so the flag is the rule.

**Also required.** The barrier is checked only by reading (Step 4, case 9; "10 copy: no barrier (passes)").

**Write** `RecordPredicateFromOcclusion`.

@details Need a reminder? A barrier on its own
`VkMemoryBarrier2 b{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};` names a source stage and access and a destination stage and
access. `VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};` carries it: `d.memoryBarrierCount = 1u;
d.pMemoryBarriers = &b;`. `vkCmdPipelineBarrier2(cmd, &d)` records it.
@end

@nudge
Which of the copy's eight arguments decides how many bytes each result takes, and whether the copy waits? Without
`VK_QUERY_RESULT_64_BIT` each result is 32 bits, the predicate's size.

@nudge
The condition reads at the start of the stretch, at the stage the barrier names. The source side is the copy's,
`VK_PIPELINE_STAGE_2_COPY_BIT` and `VK_ACCESS_2_TRANSFER_WRITE_BIT`. Which stage and which access, each named for
conditional rendering, are on the other side?

@mine

@seen All 8. The last test runs Steps 7, 9 and 10 together.

# Run the tests

## Step 11 · Run the tests {quick}

From the `frg` folder: this lesson's tests, then this lesson's and every one before it.

```
cd frg
TestEngine.bat 84
TestEngine.bat 84 upto
```

@tests
The support is what Vulkan reports for it | support
Commands run on a predicate that is not 0, or inverted, on 0 | when
A predicate in the right place has no problem | right
A buffer made without the usage, a misaligned offset and one past the end are reported | the rules
A predicate a copy writes needs TRANSFER_DST usage too | 00825
A device made without the extension has no commands to load | no extension
Draws inside a condition run as the predicate says, and those outside always | on the GPU
A predicate written from an occlusion query decides a draw with no CPU read | from a query

**Done when** all 8 pass, and `TestEngine.bat 84 upto` passes too. Four need a GPU, and the last two one with
conditional rendering; elsewhere they are skipped, and say so.

@details Deeper: how the tests themselves were tested
28 wrong versions of the [[reference]] engine's code for this lesson, each one mistake against a rule of Steps 7 to
10, were run through `TestEngine.bat 84` (`renders/mutations.py`, `renders/mutations.out`; each run's whole output
is in `renders/keep/`). 22 fail at least one test. Four of them break the support and show "5 of 6 passing": the
first test fails, and the two draw tests, told the GPU lacks conditional rendering, are skipped. The 6 marked
"(passes)" pass all 8. Each breaks a rule the steps call "checked only by reading":

- the features asked without the extension (Step 7);
- the numbers in a message (Step 8);
- `Load` checking only the begin, and the `return` of each guard (Step 9);
- the barrier (Step 10).

"10 copy: no wait (timing)" failed in this run and in all 10 runs of it
alone (`renders/nowait.out`); it is marked (timing) because whether it fails is the GPU's timing (Step 10). The kept
runs' log lines name `Reference.cpp`, the file the reference engine's code was in; in your own run they name your
own files.
@end

@box At work
GPU occlusion culling often ends this way: each object's box is drawn in a query, the answers are copied into
predicates on the GPU, and each object's draw sits inside a condition on its own. The GPU skips what was hidden in the
same frame. Lesson 86 tests objects against a depth pyramid, and
uses this lesson's predicate on its queries.
@end

# Where this shows up next

- [Lesson 85](lesson:85) is compute frustum culling.
