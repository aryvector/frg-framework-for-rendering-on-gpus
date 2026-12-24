lesson: 80
title: Timestamp queries
emoji: ⏱
kind: Engine
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then five steps, each tested.
shape: 4

# Warm-up

One fixit from Lesson 79, about ten minutes. A colleague's message carries everything `vkAllocateMemory` takes for an
import, and your {os|`ImportMemoryWin32`|`ImportMemoryFd`} refuses it, between two devices on the same GPU. Before you open a hint, say what
an {os|`OPAQUE_WIN32`|`OPAQUE_FD`} import is checked against that `vkAllocateMemory` never sees.

@fixit 79a

# Before you start

@outcome
How long the GPU took for a piece of work, measured on the GPU itself: a timestamp written before the work and one
after it, read back once the work has run. Measured first, on the course's GPU; then `Timestamps.cpp`: ticks to
nanoseconds, the device's timer, a timer of regions, a read that never waits, and the numbers that cannot be real.

**Time:** about two hours. Ten minutes of warm-up, thirty-five of reading with measurements, then five steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A clock on the GPU {background}

**What it is for.** A frame is slow, and the question is which part of it. A clock on the CPU around a submission
measures the submission, the wait and the work together. A profiler wants the work alone, pass by pass: the shadow
pass took 2 ms, the lighting 5. The GPU can say, because it has a counter of its own it can write down.

**Where it sits.** Three new words, one at a time.

A **timestamp** is the value of the GPU's counter at one moment, written by a command, `vkCmdWriteTimestamp2`,
recorded in a command buffer like any other. It is written when the GPU runs that command, not when you record it.

The value goes into a **query**: one slot the GPU writes a result into, for the CPU to read later. Queries come in a
**query pool**, a Vulkan object (a handle, as in [Lesson 01](lesson:1#step-2), Step 2) that holds a fixed number of
queries of one type, numbered from 0. This lesson's type is `VK_QUERY_TYPE_TIMESTAMP`; [Lesson 81](lesson:81) has
others.

A query has two states that matter here. **Reset**, by the command `vkCmdResetQueryPool`, it is *unavailable*: it has
no value yet. Written, and its command run, it is *available*: its value is real. A query is reset before every write,
its first one too.

**One region, by numbers.** A region is two timestamps around some work. Say the counter reads 5000 at the first and
5400 at the second:

| In the command buffer | Query | Once the GPU has run it |
|---|---|---|
| reset queries 0 and 1 | 0, 1 | both unavailable |
| a timestamp | 0 | available, 5000 |
| the work | | |
| a timestamp | 1 | available, 5400 |
| read on the CPU, after the submission has finished | 0, 1 | 5400 − 5000 = 400 **ticks** |

A **tick** is one step of the counter. How long a tick is belongs to the device: its `timestampPeriod`, in
nanoseconds a tick. With a period of 2.5, the 400 ticks are 1000 ns.

**When "once" is.** A timestamp waits for the commands before it, but only at the stage it names, as a barrier waits
for the stages it names ([Lesson 26](lesson:26#step-2), Step 2). At `VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT` it waits for
nothing; at `VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT`, for all the work before it.

@figure regions

@details Deeper: the specification's words on the stage
`vkCmdWriteTimestamp2` "defines an execution dependency on commands that were submitted before it", and "The
synchronization scope is limited to operations on the [[pipeline]] stage specified by stage". It may come later
("Implementations may write the timestamp at any stage that is logically later than stage"), never earlier. As a
timestamp's stage, `TOP_OF_PIPE` is "equivalent to VK_PIPELINE_STAGE_2_NONE in the first scope" (the first scope: the
earlier work that is waited for). `BOTTOM_OF_PIPE` "is equivalent to VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT with
VkAccessFlags2 set to 0 when specified in the first synchronization scope". A note on the same page says "The TOP and
BOTTOM [[pipeline]] stages are legacy, and applications should prefer VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT and
VK_PIPELINE_STAGE_2_NONE" (Vulkan-Docs 1.4.357); they are still valid, and the framework's header names them.
`vkCmdWriteTimestamp2` is Vulkan 1.3's command and needs the `synchronization2` feature, which the framework's
`DeviceBuilder` turns on unless told not to. [Lesson 77](lesson:77)'s measurements used `vkCmdWriteTimestamp`, Vulkan
1.0's form.
@end

## Step 2 · Measured: the timer, and one dispatch ten times {background}

The timer of the course's GPU, then a compute dispatch of 262144 invocations, each running a thousand steps of
arithmetic on its own float. Timed ten times between a `TOP_OF_PIPE` and a `BOTTOM_OF_PIPE` timestamp, then with
fewer and more steps (`renders/measure80.cpp`, run by `renders/make.py`; its output is `renders/make.out`, the layer's
words `renders/words.out`). It ran on lavapipe (llvmpipe (LLVM 21.1.7, 256 bits), a GPU in software;
Vulkan 1.4.318) with validation layer 1.4.357, built with MSVC 19.51; its own messenger returns `VK_FALSE`, so a
reported call goes on.

@terminal renders/make.out 1-15

Two more words, read off line 3. **timestampValidBits** is how many bits of the counter count, given for each queue
family ([Lesson 06](lesson:6#step-2), Step 2: a group of the GPU's queues that do the same kinds of work). Past its top
"the timestamp value must wrap back to zero". Here a tick is a nanosecond, and all 64 bits count.
`timestampComputeAndGraphics 1` on line 2 is the device's promise that every graphics and compute queue writes
timestamps of at least 36 bits; the framework reads each family's own bits instead. After each case, `the layer:`
lists what validation layer 1.4.357 reported during it, or `nothing`.

The same dispatch took {os|24.00 to 40.57 ms, the slowest 1.7 times|35.42 to 41.00 ms, the slowest 1.2 times} the fastest, with nothing in the program changed. Why
was not looked into; lavapipe runs on the machine's 12 logical processors (the last line of `make.out`), which every
other program on it shares. A single time says little; an average says more (Step 11). More steps took more time,
{os|6.01 ms to 11.92 to 23.57 to 47.28: each doubling took 1.98 to 2.01|9.13 ms to 18.29 to 35.59 to 70.70: each doubling took 1.95 to 2.00} times as long.

## Step 3 · Measured: reading before the work is done, and in 32 bits {background}

The same dispatch with more work, its two timestamps read at once after `vkQueueSubmit`, without
`VK_QUERY_RESULT_WAIT_BIT`; then a region read in 32 bits as well as 64:

@terminal renders/make.out 16-32

The specification: "If VK_QUERY_RESULT_WAIT_BIT is not set, vkGetQueryPoolResults may return VK_NOT_READY if there
are queries in the unavailable state." The course's GPU did not: it waited until the work was done, {os|128 ms with
the validation layer and 133 ms without it|183 ms with
the validation layer and without it}, and returned the times. A program cannot count on that: another GPU may
return `VK_NOT_READY` at once, and then the values it wrote are not times.

Without `VK_QUERY_RESULT_64_BIT`, results are 32 bits. On this GPU they were the low 32 bits of the counter; another GPU
may give 4294967295 for every value past it, and then no arithmetic recovers the time. So the framework reads 64 bits.

@details Deeper: 32-bit results in the specification
"results and availability or status values are written as an array of 32-bit values"; a value too big for its result
type may "either wrap or saturate". One exception, in the 1.4.357 specification: "If the maintenance7 feature is
enabled, for an unsigned integer query, the 32-bit result value must be equal to the 32 least significant bits of the
equivalent 64-bit result value." The measurement did not enable that feature.
@end

At 1 ns a tick the low 32 bits go round every 4.29 seconds, so a region of about {os|24|36} ms crosses their top about once in
{os|178|118} runs (arithmetic). The program runs the region until one does; here the {os|3rd|117th} did. Its end, {os|8657320|10888521}, is below its
begin, {os|4279490216:|4269397814. The figure shows the same on Windows, with that run's numbers:}

@figure wrap

Taken **modulo** 2^32, the difference is the region's time, the same as the 64-bit values give. Modulo 2^32 means:
add 2^32 until the number is not negative, {os|8657320 − 4279490216 + 4294967296 = 24134400|10888521 − 4269397814 + 4294967296 = 36458003}. So the difference of two
timestamps is taken modulo 2 to the power of the valid bits.

## Step 4 · Measured: stages, resets, queries never written, a first dispatch {background}

- A heavy dispatch, then two timestamps, at `TOP_OF_PIPE` and at `ALL_COMMANDS`, then a light one.
- Timestamps written into a pool that was never reset.
- Four queries reset and only two written.
- Two dispatches with nothing between them.
- The first dispatch of a new pipeline.

@terminal renders/make.out 33-52

- **The stage.** The timestamp at `TOP_OF_PIPE`, which waits for nothing, was written at the end of the heavy dispatch,
  {os|0.06|0.03} ms before the one at `ALL_COMMANDS`: the course's GPU ran these commands one after another. The framework begins
  each region at `TOP_OF_PIPE`, which holds nothing up, and ends it at `BOTTOM_OF_PIPE`, which waits for the work.
- **No reset.** Written into a new pool whose queries were never reset, the two timestamps drew two reports of
  `VUID-vkCmdWriteTimestamp2-None-03864` from the layer (1.4.357), "All queries used by the command must be
  unavailable" (`renders/words.out`).
- **Never written.** Queries 2 and 3, reset but never written: `VK_NOT_READY`, availability 0, and their values left
  as they were, 7 and 7 (the program put 7 there before the read). The availability tells a time from whatever was in
  memory.
- **Two dispatches.** The second began as the first ended, at {os|31.85|39.93} ms (to two decimals): here regions in one
  command buffer did not overlap, so their times add up.
- **The first dispatch of a pipeline.** One group around a pipeline's first dispatch took {os|5.85|3.77} ms; the same group
  dispatched again, 0.03 ms, and 65,535 groups between the two, {os|1.66|2.09} ms. In the second submission one group took
  {os|0.04|0.02} ms. The first region held some {os|5.8 ms more (arithmetic: 5.85 − 0.03)|3.7 ms more (arithmetic: 3.77 − 0.03)} that lavapipe spent once, at the
  pipeline's first dispatch; on what was not looked into. So the test that compares two regions (Step 12) dispatches
  its pipeline once, untimed, before them.

@details Deeper: the stage chosen, and regions that overlap
On a GPU that overlaps its work, a `TOP_OF_PIPE` begin may be written while earlier work is still running, so the
region counts the end of that work too. A begin at `ALL_COMMANDS` would wait for it: exact, at the price of the
overlap. The framework takes the first. On such a GPU two regions may overlap, and their sum is more than the time
they took; `RegionsAreDisjoint`, given in the header, tells from four raw timestamps whether two regions overlapped.
The layer's whole message for a query not reset, from a run of the tests, is in `renders/keep/reset_half.txt`; fixit
80a shows the same rule for a query written again.
@end

## Step 5 · What the framework decides {background}

| The decision | Why | Step |
|---|---|---|
| ticks to nanoseconds, modulo the valid bits | a region can cross the counter's top (Step 3) | 7 |
| the timer of the queue family that writes | each family has its own valid bits (Step 2) | 8 |
| region r is queries 2r and 2r + 1, all reset first | a query is reset before every write (Step 4) | 9 |
| a read that never waits, with availability | a query never written stays unavailable (Step 4) | 10 |
| impossible times reported, an average shown | one time says little (Step 2) | 11 |

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Profiling/Timestamps.cpp` (new) | ticks; the device's timer; the timer of regions; reading it; the numbers | 7 to 11 |

The file starts as `frg/src/README.md` shows: the module's `Pch.hpp` (which brings `FRG_ASSERT`, [Lesson
05](lesson:5#step-18), Step 18), then its own header, `Profiling/Timestamps.hpp`, and `Devices/Device.hpp` for the
`Device` that `Create` takes. Its functions go inside the module's namespace, `FRG::Profiling`, with a `using
namespace` line above it for each other module they use: `FRG::Core` (for `Result`, `Error` and `UniqueHandle`) and
`FRG::Devices` (for `Device`).

`Timestamps.hpp` is given, with `TimestampProperties`, `GpuTimer`, `TimedRegion` and `RegionsAreDisjoint`. Run
`TestEngine.bat 80` from the `frg` folder before writing anything. All 14 tests wait:

@terminal sim/step-0.txt 4-35

# Part 3 · Build it

## Step 7 · Ticks to nanoseconds {quick sim=7} `double ElapsedNanoseconds(uint64_t begin, uint64_t end, const TimestampProperties& props) noexcept;`

`ElapsedNanoseconds` turns a region's two raw timestamps into the nanoseconds between them, with the device's timer:
`TimestampProperties`, given, holds `period` (nanoseconds a tick, default 1) and `validBits` (default 64). No Vulkan
call, nothing to fail.

One new thing: a **mask**, a number whose low n bits are 1 and the rest 0. `x & mask` keeps the low n bits of `x`. For
n = 32 the mask is `0xFFFFFFFF`, 4294967295; for n = 64 it is all 64 bits, `~0ull`.

```
TimestampProperties props;                                    // period 1 ns a tick, validBits 64: the defaults
props.validBits = 32u;                                        // a counter of 32 bits: after 4294967295 comes 0
double a = ElapsedNanoseconds(100u, 350u, props);             // a: 250
double b = ElapsedNanoseconds(4294967290u, 4u, props);        // b: 10: 6 ticks to reach 0, then 4 more
double c = ElapsedNanoseconds(0x100000064u, 0x2000000C8u, props);   // c: 100: only the low 32 bits, 100 and 200, count
props.period = 2.5f;                                          // a tick of 2.5 ns
double d = ElapsedNanoseconds(100u, 500u, props);             // d: 1000: 400 ticks
```

**The contract.** Both timestamps are masked to `validBits`, the end minus the begin is taken modulo 2 to the power of
`validBits`, and that many ticks times `period` is the result. `validBits` of 64 or more is the mask of all 64 bits.

Four more cases, each a test's:

| `validBits` | Begin | End | Result | Why |
|---|---|---|---|---|
| 36 | 68719476635 (2^36 − 101) | 50 | 151 | 100 ticks to the top, 1 to 0, 50 more |
| 32 | 0 | `0xF0000000` | 4026531840 | the top bit of the 32 counts too |
| 64 | 2^64 − 10 | 5 | 15 | the mask of all 64 bits |
| 32 | 4207474416 | 111043540 | 198536420 | 87492879 ticks to the top, 1 to 0, 111043540 more |

@byhand
Q: The difference not masked again: `(end & mask) - (begin & mask)` and no more. What is `b`?
A: 18446744069414584330, about 1.8 × 10^19: unsigned subtraction in C++ wraps at 64 bits, not at the counter's 32. The test of a wrap fails ("elapsed: wrap not masked" in `renders/mutations.out`).
Q: A mask one bit short, the low `validBits - 1` bits. Which of `a`, `b`, `c` and the table's four rows comes out wrong?
A: Only the table's second row: 1879048192 where 4026531840 was expected. The difference is then taken modulo 2^31, not 2^32, which loses only a result of 2^31 or more: 4026531840 is one; every other result here is below 2^31, or on the 64-bit path.
Q: {os|Step 3's region|The region in Step 3's figure}, read in 32 bits: begin 4279490216, end 8657320. What does `ElapsedNanoseconds` give with `validBits` 32?
A: 24134400, the 64-bit values' difference: 2642929609087400 − 2642929584953000.

**Also required.**

- Both timestamps masked before the subtraction, as the header says. Masking only the difference gives the same number
  for every pair (`renders/maskcheck.out`), so that is checked only by reading.
- The mask from a 64-bit 1, and the 64-bit mask written out: C++ leaves an `int` 1 shifted by 32 or more, and any
  shift by 64, undefined. MSVC 19.51 warns of the first in TestEngine's output, `warning C4334: '<<': result of
  32-bit shift implicitly converted to 64 bits (was 64-bit shift intended?)` (`renders/keep/elapsed_a_32_bit_1.txt`).
- The product in `double`: a `float` holds whole numbers exactly only up to 2^24, 16777216, so in `float` the
  table's fourth row comes out 198536416, and the test of a wrap fails. `noexcept`, as in the header.

**Write** `ElapsedNanoseconds`, in the new `Timestamps.cpp`.

@details Need a reminder? Shifts and masks on 64 bits
`1ull` is a 1 of type `unsigned long long`, 64 bits wide here; `1ull << n` shifts it n places, for n from 0 to 63.
`x & m` keeps the bits set in both. `~0ull` has all 64 bits set. Unsigned arithmetic wraps: `0ull - 1ull` is
18446744073709551615.
@end

@nudge
In 32 bits, 4 minus 4294967290 is below zero. What does unsigned 64-bit subtraction give instead, and what brings it
back to the counter's 32 bits?

@nudge
For which `validBits` can the mask not come from a shift?

@mine

@seen The three tests of the arithmetic. The rest still wait for the functions of Steps 8 to 11.

## Step 8 · The device's timer {quick sim=8} `Core::Result<TimestampProperties> QueryTimestampProperties(VkPhysicalDevice physical, uint32_t queueFamily);`

`QueryTimestampProperties` reads the two numbers Step 7 takes, for the queue family a program will time on. They come
from two places:

- **The period is the device's**, one of its limits: `vkGetPhysicalDeviceProperties` fills a
  `VkPhysicalDeviceProperties`, whose `limits.timestampPeriod` it is.
- **The valid bits are each family's**, because each family has its own counter:
  `vkGetPhysicalDeviceQueueFamilyProperties` lists the families, each a `VkQueueFamilyProperties` with its
  `timestampValidBits`. Like every list Vulkan hands out, it is asked for twice: once with a null array for the count,
  then with an array of that count to fill.

The answer is a `Result<TimestampProperties>` ([Lesson 10](lesson:10#step-2), Step 2): the timer, or an `Error` with
its code and its detail. With `device` an FRG device on the course's GPU:

```
Result<TimestampProperties> t = QueryTimestampProperties(device.PhysicalHandle(), 0u);
                                                  // t: a value: period 1, validBits 64: the course's GPU's family 0
Result<TimestampProperties> none = QueryTimestampProperties(device.PhysicalHandle(), 1u);
                                                  // none: InvalidArgument, "queue family 1 does not exist"
```

**The contract.** A family not below the count of families: `InvalidArgument`, "queue family N does not exist",
checked before the list is indexed. A family whose `timestampValidBits` is 0: `FeatureUnsupported`, "queue family N
writes no timestamps". Otherwise the device's `timestampPeriod` and the family's `timestampValidBits`.

One more case: a family of 0 valid bits writes no timestamps (`VUID-vkCmdWriteTimestamp2-timestampValidBits-03863`).
The course's GPU has one family, with 64 bits, so no run here reaches that branch.

@byhand
Q: The valid bits always taken as 64, whatever the family says. What do the tests say on the course's GPU?
A: They pass: its family has 64 ("props: bits always 64 (passes)" in `renders/mutations.out`). The same holds for the period always taken as 1. Both are checked only on a GPU with another timer.

**Also required.** The words of the two errors: the tests check only the codes. The refusal of 0 bits: no family here
has 0 ("props: zero bits accepted (passes)"). Both checked only by reading. Five later tests ask your function whether
the queue writes timestamps, and are skipped, saying so, when it refuses.

**Write** `QueryTimestampProperties`.

@details Need a reminder? std::to_string
`std::to_string(5u)` is the `std::string` "5" (`<string>`). `"queue family " + std::to_string(n)` joins a C string
and a `std::string` into a new `std::string`.
@end

@mine

@seen Four of the 14: the timer's own test now runs too.

## Step 9 · A timer of regions {think sim=9} `static Core::Result<GpuTimer> Create(const Devices::Device& device, uint32_t regions, const TimestampProperties& props);   void Reset(VkCommandBuffer cmd) const;   void Begin(VkCommandBuffer cmd, uint32_t region) const;   void End(VkCommandBuffer cmd, uint32_t region) const;   VkQueryPool Handle() const noexcept;   uint32_t Regions() const noexcept;   void operator()(VkQueryPool handle) const noexcept;`

A `GpuTimer` owns one timestamp query pool with room for a number of regions, each a stretch of GPU work to time.
Region r is queries 2r, its begin, and 2r + 1, its end: a query's place in the pool comes from its region's number,
so nothing else is kept.

Four things it is built from, each met before:

- **The pool's owner.** A `UniqueHandle` ([Lesson 01](lesson:1#step-5), Step 5) calls its deleter once, when the timer
  goes, if it holds a pool. Destroying a pool takes the device's handle (`Device::Handle()`, [Lesson
  10](lesson:10#step-28), Step 28), which the deleter, `PoolDeleter`, keeps in its member `owner`.
- **A private constructor.** Only `Create`, a member, makes a timer, and fills its four members (the pool, the device's
  handle, the regions, the properties) after its checks.
- **A bug, asserted.** `FRG_ASSERT(condition, message)` ([Lesson 05](lesson:5#step-18), Step 18) reports a broken
  condition through the handler set; a test's handler counts it and lets the program go on.
- **Running commands.** `ImmediateSubmit` ([Lesson 15](lesson:15#step-16), Step 16) records, submits and waits.
  `vkCmdFillBuffer` writes one 32-bit value over a buffer: the work to time.

With `t` Step 8's timer, `pool` a command pool and `buffer` a buffer of 4 MiB:

```
Result<GpuTimer> made = GpuTimer::Create(device, 2u, *t);
                                                  // made: a timer of 2 regions: a pool of 4 timestamp queries
GpuTimer timer = std::move(made).Value();         // timer.Regions(): 2; timer.Handle(): the pool, not null
Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
    timer.Reset(cb);                              // queries 0 to 3: reset, when this command runs
    timer.Begin(cb, 0u);                          // query 0: the counter, at TOP_OF_PIPE
    vkCmdFillBuffer(cb, buffer.Handle(), 0u, VK_WHOLE_SIZE, 0u);   // the work: 4 MiB of zeros
    timer.End(cb, 0u);                            // query 1: the counter, once the fill is done
});                                               // ran: success; queries 0 and 1 available, 2 and 3 not
```

**The contract.** `Create`: 0 regions is `InvalidArgument`, "a timer of 0 regions"; otherwise a pool of
`2 * regions` timestamp queries. `Reset` resets them all; `Begin` writes query `2 * region`, `End` `2 * region + 1`.

More cases: Vulkan forbids a pool of 0 queries, hence the refusal. A failed `vkCreateQueryPool` is `VulkanCallFailed`
with "vkCreateQueryPool" and its result. `Create` keeps the pool, the device's handle, the regions and the
properties. `Reset` is one `vkCmdResetQueryPool`; `Begin` and `End` are each one `vkCmdWriteTimestamp2`, at
`TOP_OF_PIPE` and at `BOTTOM_OF_PIPE` (Step 4). For a region not below `Regions()`, each asserts "a region past the
timer's last" and records nothing. `Handle()` gives the pool, `Regions()` the number of regions; the deleter calls
`vkDestroyQueryPool` only when it holds both a pool and a device.

@byhand
Q: `timer.Begin(cb, 2u)`, recorded after `timer.Reset(cb)` on this timer of 2 regions. What happens?
A: One assertion, "a region past the timer's last", and nothing is recorded: the layer, which checks each command as it is recorded, says nothing.
Q: The same with a `Begin` that does not check the region.
A: No assertion; the timestamp goes to query 4 of a pool of 4, and the layer (1.4.357) reports `VUID-vkCmdWriteTimestamp2-query-04903`, "query (4) is not lower than the number of queries (4)". The test of a region past the last, with a timer of 3, fails with the same words for query 6 ("begin: no check"; `renders/keep/begin_no_check.txt`).
Q: `GpuTimer::Create(device, 0u, *t)`?
A: `InvalidArgument`, "a timer of 0 regions".
Q: Region 1, begun and ended after a reset. Which queries are available once it has run?
A: 2 and 3; 0 and 1 are not.

**Also required.**

- Checked only by reading, because every test passes without them here: the two stages, the properties kept, the
  failure of `vkCreateQueryPool` returned, and the deleter's device check (`renders/mutations.out`, the "(passes)"
  lines). Here the commands ran one after another (Step 4); the timer of the course's GPU is the defaults'.
- `noexcept` on the deleter's call operator, `Handle` and `Regions`, as in the header: MSVC 19.51 refuses a definition
  without it, "error C2382: 'Timer::Regions': redefinition; different exception specifications" (a small class of the
  same shape).

**Write** `PoolDeleter`'s call operator, `Create`, `Handle`, `Regions`, `Reset`, `Begin` and `End`.

@nudge
Which members does a timer need later, in `Read`, that `Create` must fill now?

@nudge
Under a handler that lets the program go on, what must `Begin` do after the assertion?

@mine

@seen Six of the 14: the test of two queries a region, and the one of a region past the last.

## Step 10 · Reading the times {think sim=10} `Core::Result<std::vector<std::optional<double>>> Read() const;`

`Read` returns one entry for each region: its time in nanoseconds, or nothing when one of its two queries is not
available. It never asks Vulkan to wait: a wait for a query nobody writes has no promised end, and a program that
reads last frame's times should not stall this frame for them.

New: what `vkGetQueryPoolResults` writes. Asked with `VK_QUERY_RESULT_64_BIT`, every number is 64 bits (Step 3: a
32-bit result may wrap or saturate). Asked with `VK_QUERY_RESULT_WITH_AVAILABILITY_BIT`, it writes after each query's
value a second number, its availability: not 0 when the query is available. So each query is two 64-bit words, 16
bytes, and a region four:

| Word | 4k | 4k + 1 | 4k + 2 | 4k + 3 |
|---|---|---|---|---|
| Region k's | begin | its availability | end | its availability |

Without `VK_QUERY_RESULT_WAIT_BIT`, the call may return `VK_NOT_READY` when some query is unavailable (Step 3): an
answer, not an error. Either way, the availability words say which queries have a value. With `timer` Step 9's, just
run:

```
Result<std::vector<std::optional<double>>> times = timer.Read();
                                         // times: 2 entries: [0] the fill's time, above 0 ns; [1] nothing
ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) { timer.Reset(cb); });
times = timer.Read();                    // times: 2 entries, both nothing: every query reset, none written
```

**The contract.** One `vkGetQueryPoolResults` of all `2 * regions` queries, `64_BIT` and `WITH_AVAILABILITY`, a
stride of 16. Region k: `ElapsedNanoseconds` (Step 7) of words 4k and 4k + 2, if words 4k + 1 and 4k + 3 are not 0.

More cases: no `WAIT`. `VK_SUCCESS` and `VK_NOT_READY` are both answers; any other result is `VulkanCallFailed` with
"vkGetQueryPoolResults" and the result. The time uses the timer's own properties.

Call it only once a submission that reset the timer has finished, as the tests do.

@details Deeper: the two limits on when to read
**After a reset has run.** In a new pool "each query is in an uninitialized state and must be reset before it is
used", and `VUID-vkGetQueryPoolResults-None-09401` says "All queries used by the command must not be uninitialized".
No run here tried it. **After the frame's fence, for a timer used again.** A query written in an earlier frame stays
available, with that frame's value, "until ... the vkCmdResetQueryPool command executes on a queue". Before that, "a
stale value could be returned from a previous use of the query".
@end

@byhand
Q: Region 0 written whole, region 1 begun and never ended. What does `Read` give?
A: A time for region 0, nothing for region 1: its end's availability is 0. A version that looks only at the begin's availability gives region 1 a number, read from a query never written. One that looks at neither does the same ("read: availability of begin only", "read: availability ignored").
Q: `VK_NOT_READY` treated as an error. What does the first `Read` above give?
A: `VulkanCallFailed`: region 1's queries are unavailable, so the call returns `VK_NOT_READY`. Two tests fail ("read: not ready an error").
Q: The begin and the end swapped in the call of `ElapsedNanoseconds`. What is region 0's time?
A: About 1.8 × 10^19 ns: the end minus the begin, the wrong way round, wraps at 64 bits. Both regions come out near 2^64, the longer one lower, so the test that compares one group with 65,535 fails ("read: begin and end swapped" in `renders/mutations.out`).
Q: Which word is the availability of region 1's end?
A: Word 7: 4 × 1 + 3.

**Also required.** No `VK_QUERY_RESULT_WAIT_BIT`, checked only by reading. On the course's GPU a read asked to wait
for a query never written returned anyway. So a read that waits passes every test here ("read: waits (passes)";
`renders/keep/read_waits_passes.txt`). One entry a region, no more: one too many is caught
("read: one entry too many").

**Write** `Read`.

@details Need a reminder? std::optional
A `std::optional<double>` holds a `double` or nothing. `std::vector<std::optional<double>> v(3)` holds three that are
empty; `v[1] = 2.5` gives one a value. `v[1].has_value()` says whether it has one.
@end

@nudge
How big must the vector of words be for all `2 * regions` queries, and what stride tells Vulkan where each query's
words start?

@nudge
Which two of region k's four words decide whether it has a time?

@mine

@seen Nine of the 14: the three GPU tests of reading now run too. The five left wait for Step 11.

## Step 11 · The numbers {quick sim=11} `std::vector<std::string> ValidateTimings(const std::vector<TimedRegion>& regions, double frameNanoseconds);   double SmoothedEstimate(std::optional<double> previous, double sample, double alpha) noexcept;`

Two small things a profiler needs once it has times. `ValidateTimings` lists the regions of a frame whose times
cannot be real: at or below 0, or longer than their frame. The first is most likely a query never written, read as
whatever was there; the second, a wrap mishandled. `SmoothedEstimate` blends each new sample into a running average,
so a profiler can show a steady number from times that jump from frame to frame (Step 2).

One new word: an **exponential [[moving]] average**. Each new sample [[moves]] the average `alpha` of the way towards
itself. With an `alpha` below 1, old samples fade but never weigh nothing; an `alpha` of 1 replaces the average. A
small `alpha` is steadier, and slower to follow a real change. `TimedRegion`, given, is `{name, nanoseconds}`.

```
std::vector<TimedRegion> frame = {{"shadow", 2'000'000.0}, {"sky", 0.0}, {"lights", 20'000'000.0}};
std::vector<std::string> p = ValidateTimings(frame, 16'000'000.0);
                               // p: "sky: not a duration; the query was probably never written",
                               //    "lights: longer than the frame containing it; suspect a counter wrap"
double s = SmoothedEstimate(std::nullopt, 8.0, 0.1);          // s: 8: the first sample, as it is
s = SmoothedEstimate(s, 18.0, 0.1);                           // s: 9: a tenth of the way from 8 to 18
```

**The contract.** For each region in order:

- at or below 0 ns, "NAME: not a duration; the query was probably never written";
- otherwise, longer than the frame, "NAME: longer than the frame containing it; suspect a counter wrap";
- otherwise nothing.

`SmoothedEstimate`: with no `previous`, the sample; otherwise `previous + alpha * (sample - previous)`.

Two more cases: an empty list gives an empty list; a region at or below 0 is not also compared with the frame. (A
time of exactly 0 can be real work shorter than a tick: hence "probably".)

@byhand
Q: `>=` in place of `>`, against the frame. What does `ValidateTimings({{"gbuffer", 16'000'000.0}}, 16'000'000.0)` give?
A: "gbuffer: longer than the frame containing it; suspect a counter wrap", where the right code gives nothing: a region exactly as long as its frame is plausible. The test of plausible timings fails ("timings: frame itself too long").
Q: `< 0.0` in place of `<= 0.0`. What is `p` above?
A: One line, the lights': the sky's 0 passes as a time.
Q: The first sample blended with 0, as `alpha * sample`. What is the first `s`?
A: 0.8, a tenth of the first frame's time.
Q: `SmoothedEstimate(8.0, 18.0, 1.0)`?
A: 18: an `alpha` of 1 replaces the average.

**Also required.** The two messages whole, as the contract gives them: the tests compare both strings, with `-5` and
`0`. `noexcept` on `SmoothedEstimate`, as in the header.

**Write** `ValidateTimings` and `SmoothedEstimate`.

@details Need a reminder? std::optional as a condition
`if (previous)` is true when the `std::optional` holds a value; `*previous` is that value. `std::nullopt` is one that
holds nothing.
@end

@mine

@seen All 14.

# Run the tests

## Step 12 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 80
TestEngine.bat 80 upto
```

@tests
The timer is the device's period and the family's valid bits | the timer
A difference of ticks is scaled by the period | the period
An end past the top of the counter still gives the time between | the wrap
Bits above validBits are ignored | the mask
A timer is two queries a region | the pool
A region past the last is a bug, and nothing is recorded for it | past the last
A region times the work between its begin and its end | a region
A region not written reads as nothing, and the read does not wait for it | not written
Reset makes every region unavailable again | reset
A region longer than its frame is reported | too long
A region of no time, or less, is reported | not a time
Plausible timings produce nothing | nothing
The first sample is taken as it is | first
Later samples are blended | blended

**Done when** all 14 pass, and `TestEngine.bat 80 upto` passes too. Run with the lesson's answer, the first said:

@terminal sim/final.txt 4-7

and the second "857 of 857 passing", with 7 GPU tests of earlier lessons skipped on the course's GPU, each saying why.
Six of this lesson's tests need a GPU; on a GPU whose queue writes no timestamps, five are skipped, and say so.

@details Deeper: how the GPU tests record
Four of the six record commands. Each records its command buffer once without submitting it first (the test of a
region past the last never submits it). So a timer that asserts, or writes past its pool, fails the test there, with
the layer's words. The tests' messenger returns `VK_TRUE`, so the layer also stops each call
it reports, and the GPU is never handed a write past the pool.
@end

@details Deeper: how the tests themselves were tested
34 wrong versions of the reference engine's code for this lesson, each one mistake against a rule of Steps 7 to 11,
were run through `TestEngine.bat 80` (`renders/mutations.py`, `renders/mutations.out`). 25 are caught, and {os|none
crashed the run|one crashed the run: with the family not checked (Step 8), the read past the end of the list of families stops the program in GCC's `std::vector`}. The nine marked "(passes)" pass, each a rule the steps call checked only by reading:

- a family of 0 bits accepted;
- the bits always 64;
- the period always 1;
- the properties not kept;
- a begin at `BOTTOM_OF_PIPE`;
- an end at `TOP_OF_PIPE`;
- a read that waits;
- a failed `vkCreateQueryPool` not returned;
- a deleter without its device check.

Two of the 25 are shifts C++ leaves undefined, a 32-bit 1 and a shift by 64: they were caught as MSVC 19.51 built them
(`renders/keep/elapsed_a_32_bit_1.txt`, `renders/keep/elapsed_64_bits_shifted_too.txt`), which another compiler may
not. The kept runs' log lines name `Reference.cpp`, the file the reference engine's code was in; in your own run they
name your own files.
@end

@box At work
A profiler overlay in a renderer is this lesson's timer, one region a pass, read a frame or two late so it never waits.
Each frame's command buffer resets and writes its own pool, and the times shown are averages. Vendors' profilers go
further, with each draw's time and the hardware's own counters; the timestamps are what a program can measure for
itself, on any GPU whose queue writes timestamps.
@end

# Where this shows up next

- [Lesson 81](lesson:81) is occlusion and pipeline statistics queries.
