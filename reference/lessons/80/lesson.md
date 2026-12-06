lesson: 80
title: Timestamp queries
emoji: ⏱
kind: Engine
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then five steps, each tested.

# Warm-up

One fixit from Lesson 79, about ten minutes. A colleague's message carries everything `vkAllocateMemory` takes for an
import, and your `ImportMemoryFd` refuses it, between two devices on the same GPU. Before you open a hint, say what an
`OPAQUE_FD` import is checked against that `vkAllocateMemory` never sees.

@fixit 79a

# Before you start

@outcome
How long the GPU took for a piece of work, measured on the GPU itself: a timestamp written before the work and one
after it, both read back once the work has run. Measured first, on the course's GPU: its timer, one dispatch timed
again and again, what a read before the work is done returns, a time read in 32 bits, the stage a timestamp is written
at, a query written without a reset, and two dispatches with nothing between them. Then `Timestamps.cpp`: ticks to
nanoseconds across a wrap, the device's timer, a timer of regions, a read that never asks to wait, and the numbers
that cannot be real.

**Time:** about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then five steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A clock on the GPU {background}

A CPU clock around a submission measures the submission, the wait and the work together. The GPU has a counter of its
own, and a command, `vkCmdWriteTimestamp2`, that writes it into a query. The specification: "it defines an execution
dependency on commands that were submitted before it", and "The synchronization scope is limited to operations on the
[[pipeline]] stage specified by stage". In plain words: the timestamp waits for the commands before it, but only for
what they do at the stage named. So the counter is written once the work before it has finished that stage, or later
("Implementations may write the timestamp at any stage that is logically later than stage"). Two such
queries around some work give the work's time on the GPU, in ticks. [Lesson 77](lesson:77)'s measurements, in its
Steps 2 to 4, timed each run between two of them, written with `vkCmdWriteTimestamp`, Vulkan 1.0's form; this lesson
measures each part and builds them into a timer of the framework's.

Two stages matter here, and the specification's page for `VkPipelineStageFlagBits2` says what each means as a
timestamp's stage, which is in the first synchronization scope (the first scope: the earlier work that is waited
for): `VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT` is "equivalent to
VK_PIPELINE_STAGE_2_NONE in the first scope", so a timestamp there waits for nothing before it, and
`VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT` "is equivalent to VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT with VkAccessFlags2 set
to 0 when specified in the first synchronization scope", so a timestamp there waits for all the work before it.
A note on the same page says "The TOP and BOTTOM [[pipeline]] stages are legacy, and applications should prefer
VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT and VK_PIPELINE_STAGE_2_NONE" (Vulkan-Docs 1.4.357). They are still valid, and
they still mean what is quoted above; the framework's header names them for `Begin` and `End`, so this lesson uses them.
`vkCmdWriteTimestamp2` is Vulkan 1.3's command and needs the `synchronization2` feature
(`VUID-vkCmdWriteTimestamp2-synchronization2-03858`), which the framework's `DeviceBuilder` turns on unless told not to
(`SetSynchronization2`): a program that turns it off for another reason breaks that rule at its first timestamp.

@figure regions

Three numbers turn ticks into time. The device's `timestampPeriod`: nanoseconds a tick. The queue family's
`timestampValidBits`: how many bits of the counter count, past which "the timestamp value must wrap back to zero". And
the queries themselves, kept in a query pool, each reset before it is written and read with `vkGetQueryPoolResults`
once its command has run.

## Step 2 · Measured: the timer, and one dispatch ten times {background}

The course's GPU, then a dispatch of 262144 invocations, each running a thousand steps of a multiply and an add on its
own float, timed ten times, then with fewer and more steps an invocation (the maintainer's measurement,
`renders/measure80.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`, and the layer's
words for each report in `renders/words.out`). It was measured on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318)
with validation layer 1.4.357. The program's own messenger returns `VK_FALSE`: the layer reports, and the call goes on.

@terminal renders/make.out 1-15

A tick is a nanosecond here, and all 64 bits count. The same dispatch took 179.73 to 263.16 ms, the slowest 1.46 times
the fastest, with nothing in the program changed; the other nine runs took 179.73 to 198.17 ms. The last line `make.sh` wrote is the machine's load average before
the measurement and after it, its own work counted in the second:

@terminal renders/make.out 49-49

This run, on 23 November 2026, had no other measurement or build running beside it. Lavapipe, the course's GPU, runs
its work on those 2 cores, which the machine's other programs share, so a run can be stretched by work that is not its
own; what made the one run of 263.16 ms slower was not found. How much a GPU of its own varies was not measured here: this machine has none.
A single time says little; an average over many says more (Step 11). More steps took more time, 45.72 ms to 100.44 to
179.23 to 363.12: each doubling of the steps took 1.8 to 2.2 times as long, and eight times the steps 7.9 times as
long. The timestamps measured the work.

## Step 3 · Measured: reading before the work is done, and in 32 bits {background}

The same dispatch with more work, its two timestamps read at once after `vkQueueSubmit`, without
`VK_QUERY_RESULT_WAIT_BIT`; then a region read in 32 bits as well as 64:

@terminal renders/make.out 16-32

The specification: "If VK_QUERY_RESULT_WAIT_BIT is not set, vkGetQueryPoolResults may return VK_NOT_READY if there
are queries in the unavailable state." May: the course's GPU did not. It waited until the work was done, 952 ms with
the validation layer and 950 ms without it, and returned the times. A program cannot count on that: another GPU may
return `VK_NOT_READY` at once, and then the values it wrote are not times.

Without `VK_QUERY_RESULT_64_BIT`, "results and availability or status values are written as an array of 32-bit
values". On this GPU those were the low 32 bits of the counter. The specification lets a value too big for its result
type "either wrap or saturate": another GPU may give 4294967295 for every value past it, and then no arithmetic
recovers the time. One exception, in the 1.4.357 specification: "If the maintenance7 feature is enabled, for an
unsigned integer query, the 32-bit result value must be equal to the 32 least significant bits of the equivalent
64-bit result value." The measurement did not enable that feature. A 32-bit read of a counter with more than 32 valid
bits is a time only where it wraps, as here. At 1 ns a tick the low 32 bits go round every 4.29 seconds, so a region
of a fifth of a second crosses their top only now and then: the program runs the region until one does, and here the
twelfth run did. Its end, 80342899, is below
its begin, 4195587382:

@figure wrap

Taken modulo 2^32, the difference is the region's time, the same as the 64-bit values give. So the difference of two
timestamps is taken modulo 2 to the power of the valid bits: masked, subtracted, and masked again.

## Step 4 · Measured: stages, resets, and queries never written {background}

A heavy dispatch, then two timestamps, at `TOP_OF_PIPE` and at `ALL_COMMANDS`, then a light one; timestamps written
into a pool that was never reset; four queries reset and only two written; two dispatches with no barrier between
them:

@terminal renders/make.out 33-48

- **The stage, measured.** The timestamp at `TOP_OF_PIPE`, which waits for nothing, was written at the end of the
  heavy dispatch, 0.10 ms before the one at `ALL_COMMANDS`, which waits for it. On the course's GPU these commands ran
  one after another; on a GPU that overlaps them, a `TOP_OF_PIPE` stamp may be written while earlier work is still
  running (Step 1: it waits for nothing).
- **The stage, chosen.** That is the choice for a region's begin, and it has a cost. At `TOP_OF_PIPE` the begin holds
  nothing up, so the timer does not make the GPU run its work one piece after another; but on an overlapping GPU the
  region may begin early, and count the end of the work before it. At `ALL_COMMANDS` the begin would wait for that
  work: exact, at the price of the overlap. The framework takes the first, and ends each region at `BOTTOM_OF_PIPE`,
  which waits for the work before it, as `ALL_COMMANDS` does (Step 1). The course's GPU cannot show the difference:
  here the two stamps were 0.10 ms apart.
- **No reset.** Written into a new pool whose queries were never reset, the two timestamps drew two reports of
  `VUID-vkCmdWriteTimestamp2-None-03864` from the layer (1.4.357), "All queries used by the command must be
  unavailable" (`renders/words.out`). The layer's whole message for it, from a run of the tests, is in
  `renders/keep/reset_half.txt`: "query not reset. After query pool creation, each query must be reset (with
  vkCmdResetQueryPool or vkResetQueryPool) before it is used." A query is reset before its first write and before
  every later one; fixit 80a shows the second.
- **Never written.** Queries 2 and 3, reset but never written: `VK_NOT_READY`, availability 0, and their values left
  as they were, 7 and 7. The availability is what tells a time from whatever was in memory.
- **Two dispatches.** The second began when the first ended. On this GPU, two regions in one command buffer did not
  overlap, so their times add up; on a GPU that runs dispatches together, they may overlap, and their sum is more than
  the time they took. `RegionsAreDisjoint`, given in the header, tells from four raw timestamps whether two regions
  overlapped; this lesson's `Read` returns times, not the raw timestamps, so a program that wants to ask reads the
  four values itself.

## Step 5 · What the framework decides {background}

- **Ticks to nanoseconds, modulo the valid bits.** Step 3: a region can cross the top of the counter.
- **The timer from the queue family it runs on.** The valid bits belong to a family, and 0 means it writes none.
- **A timer of regions.** Region r is queries 2r and 2r + 1: `Begin` at `TOP_OF_PIPE`, `End` at `BOTTOM_OF_PIPE`
  (Step 4), and one `Reset` of every query, recorded before they are written.
- **Read without waiting, with availability.** A region with either query unavailable has no time yet: reset and not
  written, or written by work that has not run. A wait for a query nobody writes has no promised end (not seen as a
  hang here: on the course's GPU a read asked to wait for such a query returned all the same, `renders/mutations.out`,
  "read: waits (passes)"); the availability answers instead, on every GPU. One thing it cannot answer: a query written
  in an earlier frame stays available, with that frame's value, until the new reset has run (Step 10).
- **Check the numbers.** A region at or below 0, or longer than its frame, is not a time. And one frame's time is
  noisy (Step 2): an average is what a profiler shows.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Profiling/Timestamps.cpp` (new) | ticks; the device's timer; the timer of regions; reading it; the numbers | 7 to 11 |

The file starts as frg/src/README.md shows: the module's `Pch.hpp`, then its own header, `Profiling/Timestamps.hpp`,
and `Devices/Device.hpp` for the `Device` that `Create` takes. `FRG_ASSERT` needs nothing more: it comes with
`Pch.hpp` ([Lesson 05](lesson:5#step-5), Step 5). Its functions go inside
the module's namespace, `FRG::Profiling`, with a `using namespace` line above it for each other module they use:
`FRG::Core` (for `Result`, `Error` and `UniqueHandle`) and `FRG::Devices` (for `Device`).

`Timestamps.hpp` is given, with `TimestampProperties`, `GpuTimer`, `TimedRegion` and `RegionsAreDisjoint`. Run
`TestEngine.bat 80` (Linux: `./TestEngine.sh 80`) before writing anything. All 14 tests wait:

@terminal sim/step-0.txt 3-32

# Part 3 · Build it

## Step 7 · Ticks to nanoseconds {quick} `double ElapsedNanoseconds(uint64_t begin, uint64_t end, const TimestampProperties& props) noexcept;`

@job
`ElapsedNanoseconds` turns two raw timestamps, a region's begin and its end, into the nanoseconds between them, using
the device's timer (`TimestampProperties`: the period, nanoseconds a tick, and the counter's valid bits). It must give
the right time even when the counter wrapped past its top between the two, and ignore any bits above the valid ones. It
goes in the new `Timestamps.cpp`, in `frg/src/Profiling/`. No Vulkan call, nothing to fail.

@idea
1. **The counter has its own top.** A timestamp is a number of `validBits` bits that counts up and wraps back to zero
   past its top (Step 1: "the timestamp value must wrap back to zero"). Bits above the valid ones are not the counter.
   In a value the GPU wrote they are zero (the specification, on `timestampValidBits`: "Bits outside the valid range
   are guaranteed to be zeros"), but the function is handed any two numbers, and the header has each cut down to its
   valid bits first, with a mask: a number whose low `validBits` bits are set.
2. **A time is a distance forward, around the circle.** Step 3's figure: an end that wrapped is below its begin, and
   the time is the distance forward from the begin to the end, taken modulo 2 to the power of the valid bits.
   Unsigned subtraction in C++ already wraps, but at 64 bits, not at the counter's own top; masking the difference
   again brings it to the counter's wrap. This last mask is the one that does the work: a subtraction modulo 2^64, cut
   to its low bits, is the subtraction modulo 2 to the power of those bits, whatever was above them in the two
   numbers. So station 1's two masks change no result; they are there because the header asks for them, and they keep
   every number of the calculation inside the counter.
3. **Building the mask.** The low n bits are a 1 shifted left by n, minus 1. Two traps in C++: the 1 must be 64 bits
   wide, as an `int` 1 shifted by 32 or more is undefined (and a GPU's counter is never that short: "The valid range
   for the count is 36 to 64 bits, or a value of 0", the specification on `timestampValidBits`); and a shift by 64
   is undefined too, so a counter of 64 valid bits gets the mask of all 64 bits, written out.
4. **Ticks to nanoseconds, last.** The difference is in ticks, the device's unit. The period, nanoseconds a tick, turns
   it into nanoseconds; it is a `float`, so both numbers become `double` before they are multiplied.
5. **Nothing to fail.** Integer arithmetic and one multiplication: the header declares the function `noexcept`, and
   the definition says the same.

@plan
1. In `Timestamps.cpp`, `ElapsedNanoseconds`: make the mask. When the properties' `validBits` is `64u` or more, it is
   all 64 bits; otherwise it is a 64-bit 1 shifted left by `validBits`, minus 1.
2. Mask the begin and the end, subtract the masked begin from the masked end, and mask the difference again.
3. Return the difference as a `double`, times the properties' period as a `double`.

@rules
both timestamps are masked to the valid bits before the subtraction | the header: both timestamps are masked to the properties' `validBits`. Only the valid bits are the counter. Masking the difference alone gives the same number for every begin and end (station 2; tried on 600,000 random pairs, `renders/maskcheck.py` and `renders/maskcheck.out`), so no test can tell these two masks left out: checked only by reading it. What the test of bits above the valid ones catches is no mask at all: it gives a begin and an end with different bits above the low 32, and expects 100 (`renders/mutations.out`, "elapsed: no mask").
the difference is masked again | the header: "the difference taken modulo 2^validBits, so an end that wrapped past the top of the counter still gives the time between". The tests: in 32 bits, 4207474416 to 111043540 is 198536420; in 36 bits, 100 below the top to 50 is 151. The difference left unmasked is caught ("elapsed: wrap not masked").
the mask holds every valid bit, the top one too, and is built from a 64-bit 1 | C++: an `int` 1 shifted by 32 or more is undefined. The test of 0 to `0xF0000000` in 32 bits expects 4026531840, and the 36-bit test needs bits above 32. A mask one bit short is caught ("elapsed: mask one bit short"). A 32-bit 1 is undefined, so its run shows only what g++ at -O0 on x86-64 made of it (`renders/mutations.py`): here every time in 32 and 36 bits came out wrong, 0, 7, 0 and 0 where 198536420, 151, 4026531840 and 100 were expected, and two tests failed ("elapsed: a 32-bit 1"; `renders/keep/elapsed_a_32_bit_1.txt`).
64 valid bits (or more) is the mask of all 64 bits, written out | C++: a shift by 64 is undefined too. The test: 9 below the top of 64 bits to 5 is 15. The shift used for 64 as well is undefined; as g++ at -O0 on x86-64 built it, every 64-bit time came out 0, which is what a mask of 0 gives, and three tests failed ("elapsed: 64 bits shifted too"; `renders/keep/elapsed_64_bits_shifted_too.txt`).
the masked difference times the period, as a `double` | the header: "then multiplied by the period". A tick is the device's unit, not a nanosecond: with a period of 2.5, the test expects 400 ticks to be 1000 ns. The period left out is caught ("elapsed: period ignored").

@checks

@hint
`~0ull` is all 64 bits. With `validBits` below 64, `(1ull << validBits) - 1ull` is the low `validBits` bits. The
period is a `float`: turn both it and the difference into `double` before multiplying. The definition keeps the
header's `noexcept`.

@pseudo
mask = all 64 bits                           if props.validBits >= 64
       (a 64-bit 1 shifted left by validBits) - 1     otherwise
delta = ((end AND mask) - (begin AND mask)) AND mask
return delta as a double, times props.period as a double

@mine

@seen

## Step 8 · The device's timer {quick} `Core::Result<TimestampProperties> QueryTimestampProperties(VkPhysicalDevice physical, uint32_t queueFamily);`

@job
`QueryTimestampProperties` reads the timer that Step 7's arithmetic needs, for the queue family a program will time
on: the device's `timestampPeriod` and the family's `timestampValidBits`. It fails with `InvalidArgument` for a family
the device does not have, and with `FeatureUnsupported` for a family whose queues write no timestamps.

@idea
1. **Two numbers from two places.** The period is the device's, one of its limits, which
   `vkGetPhysicalDeviceProperties` gives. The valid bits belong to each queue family, because each family has its own
   counter; `vkGetPhysicalDeviceQueueFamilyProperties` gives them. So the timer is always asked for one family: the
   one whose queue will write the timestamps.
2. **The list of families, asked for twice.** As with every list Vulkan hands out: once for how many there are, then
   again with room for them all.
3. **A family that does not exist is the caller's mistake.** The index is checked against the count before the list is
   read (reading past its end is undefined), and refused as `InvalidArgument`.
4. **0 valid bits: that queue writes no timestamps.** Vulkan forbids writing one on it, and a timer there would never
   read anything, so it is refused as `FeatureUnsupported`. Later tests ask this function whether the queue can time,
   and are skipped when it refuses.
5. **A value or an error.** Both come back in a `Result<TimestampProperties>` ([Lesson 10](lesson:10)): the timer, or
   the `Error` with its code and its detail.

@plan
1. In `Timestamps.cpp`, `QueryTimestampProperties`: ask `vkGetPhysicalDeviceQueueFamilyProperties` for the number of
   queue families, then for the list of them.
2. If the family asked for is not below that number, return `InvalidArgument` with `"queue family "`, its number and
   `" does not exist"`.
3. If that family's `timestampValidBits` is `0u`, return `FeatureUnsupported` with `"queue family "`, its number and
   `" writes no timestamps"`.
4. Read the device's properties with `vkGetPhysicalDeviceProperties`, and return a `TimestampProperties` of their
   limits' `timestampPeriod` and the family's `timestampValidBits`.

@rules
the period is `limits.timestampPeriod` of `vkGetPhysicalDeviceProperties`, and the valid bits the family's `timestampValidBits` | the header: "the device's period and the family's valid bits". A timer must be read with the valid bits of the queue that wrote it. The test asks Vulkan for both itself and compares. The course's GPU's timer is 1 ns a tick and 64 bits, the defaults of `TimestampProperties`, so the bits always taken as 64, or the period always as 1, pass every test here (`renders/mutations.out`, "props: bits always 64 (passes)", "props: period 1 (passes)"): checked only on a GPU with another timer.
a family not below the count of families is `InvalidArgument` | the header: "InvalidArgument for a family the device does not have". The test asks for the family one past the last and expects the code; the check left out is caught ("props: family not checked").
a family of 0 valid bits is `FeatureUnsupported` | the header: "FeatureUnsupported when the family's timestampValidBits is 0: its queues write no timestamps"; the specification forbids writing one there (`VUID-vkCmdWriteTimestamp2-timestampValidBits-03863`, "The command pool's queue family must support a non-zero timestampValidBits"). The course's GPU has 64 valid bits on its family, so the test expects success, and a family of 0 bits accepted passes every test here ("props: zero bits accepted (passes)"): checked only on a GPU without them, and by reading it.

@checks Five later tests ask your `QueryTimestampProperties` whether the queue writes timestamps, and are skipped, saying so, when it refuses: a wrong refusal here shows as skips there.

@hint
`vkGetPhysicalDeviceQueueFamilyProperties` is called twice, for the count and then for the list. Check the index
against the count before you read the list. `std::to_string` writes N.

@pseudo
families = vkGetPhysicalDeviceQueueFamilyProperties:
           the count, then the list
if queueFamily >= the count:
    return Error(InvalidArgument,
                 "queue family " + N + " does not exist")
if families[queueFamily].timestampValidBits == 0:
    return Error(FeatureUnsupported,
                 "queue family " + N + " writes no timestamps")
properties = vkGetPhysicalDeviceProperties(physical)
return { period    = properties.limits.timestampPeriod,
         validBits = families[queueFamily].timestampValidBits }

@mine

@seen

## Step 9 · A timer of regions {think} `static Core::Result<GpuTimer> Create(const Devices::Device& device, uint32_t regions, const TimestampProperties& props);   void Reset(VkCommandBuffer cmd) const;   void Begin(VkCommandBuffer cmd, uint32_t region) const;   void End(VkCommandBuffer cmd, uint32_t region) const;   VkQueryPool Handle() const noexcept;   uint32_t Regions() const noexcept;   void operator()(VkQueryPool handle) const noexcept;`

@job
A `GpuTimer` owns one timestamp query pool with room for a number of regions, each a stretch of GPU work to time.
`Create` makes it for `regions` regions, keeping the timer of Step 8 to read it with. Three commands are recorded into
a command buffer: `Reset`, which makes every query ready to be written again, then, around each piece of work,
`Begin` and `End` of its region. Their small companions: the pool's deleter, `Handle` and `Regions`. A region past the
last is a bug: `Begin` and `End` assert, and record nothing.

@idea
1. **A region is two queries, numbered by the region.** Region r is queries 2r, its begin, and 2r + 1, its end: a
   query's place in the pool is its region's number, so nothing else need be kept. The pool holds two timestamp
   queries a region. A timer of 0 regions is a mistake, not a pool, and Vulkan forbids a pool of 0 queries.
2. **The pool looks after itself.** A `UniqueHandle` ([Lesson 01](lesson:1#step-5), Step 5) holds the pool with a
   deleter, and calls the deleter once, when the timer goes, if it holds a pool. Destroying a pool needs the device,
   so the deleter holds the device's handle, which `Device::Handle()` ([Lesson 10](lesson:10#step-28), Step 28)
   gives. A deleter made without a device must not call Vulkan at all.
3. **What the timer keeps.** The pool; the device's handle, which `Read` (Step 10) needs; the number of regions, which
   `Begin` and `End` check against; and the properties, which `Read` turns ticks into nanoseconds with (Step 7).
   `Create` is a member of the class, so it may use the class's private default constructor and fill those four.
4. **One reset of everything, first.** A query must be reset before every write, its first one too: Step 4 measured
   the layer reporting a write without one. One `vkCmdResetQueryPool` of the whole pool, recorded before the regions,
   resets them all.
5. **Two stages, for Step 4's reasons.** The begin at `TOP_OF_PIPE`, which waits for nothing and so holds nothing up;
   the end at `BOTTOM_OF_PIPE`, which waits for all the work before it. Step 1's figure is a region drawn that way.
6. **A region past the last is a bug.** Its timestamp would go past the end of the pool. `FRG_ASSERT`
   ([Lesson 05](lesson:5#step-18), Step 18) reports it; under a handler that lets the program go on, as a test's
   does, the function must still return without recording anything.

@plan
1. In `Timestamps.cpp`, the pool's deleter, `PoolDeleter`'s call operator: destroy the pool with `vkDestroyQueryPool`
   only when both the pool and the deleter's device are not null. Its definition keeps the header's `noexcept`.
2. `Create`: with `0u` regions, return `InvalidArgument` with `"a timer of 0 regions"`.
3. Fill a `VkQueryPoolCreateInfo` of `VK_QUERY_TYPE_TIMESTAMP` with two queries a region, and make the pool with
   `vkCreateQueryPool`. If that fails, return `VulkanCallFailed` with `"vkCreateQueryPool"` and its result.
4. Make an empty `GpuTimer`. Give its pool a `UniqueHandle` of the new pool and a `PoolDeleter` holding the device's
   `Handle()`; store the device's handle, the number of regions and the properties; return the timer.
5. `Handle()` returns the pool's handle, and `Regions()` the number of regions. Both definitions keep the header's
   `noexcept`.
6. `Reset()`: record `vkCmdResetQueryPool` of every query of the pool, from `0u`, two a region.
7. `Begin()`: assert with `FRG_ASSERT` that the region is below the number of regions, with the message
   `"a region past the timer's last"`; if it is not below, return. Otherwise record `vkCmdWriteTimestamp2` at
   `VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT` into the query numbered twice the region.
8. `End()`: the same assertion and return; then record `vkCmdWriteTimestamp2` at
   `VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT` into the query after the begin's.

@rules
`Create` with 0 regions is `InvalidArgument` | the header: "InvalidArgument for 0 regions"; the specification forbids a pool of 0 queries (`VUID-VkQueryPoolCreateInfo-queryCount-02763`). The test expects the code; 0 accepted is caught (`renders/mutations.out`, "create: zero accepted").
the pool is of `VK_QUERY_TYPE_TIMESTAMP` and holds `2 * regions` queries; a failed `vkCreateQueryPool` is `VulkanCallFailed` | the header: a timestamp query pool of `2 * regions` queries, and "VulkanCallFailed with vkCreateQueryPool's VkResult". A pool of one query a region and one more fails four GPU tests ("create: one query a region"): the layer (1.4.357) counted three errors in the test of a region past the last and two in each of the other three, and the last of them, the one a test prints, was each time a timestamp written past the pool, `VUID-vkCmdWriteTimestamp2-query-04903` (the earlier ones are not printed; a reset of `2 * regions` queries goes past such a pool as well). Those three stopped at the recording that is never submitted, saying the timer was not run (`renders/keep/create_one_query_a_region.txt`). No test makes the creation fail, so a failure not returned passes every test ("create: a failure not returned (passes)"): checked only by reading it.
the timer keeps the pool, the device's handle, the number of regions and the properties; `Handle` and `Regions` return the first and the third | the tests check `Regions()` as soon as a timer is made, and that `Handle()` is not null; the regions not kept are caught by five tests ("create: regions not kept"). The properties not kept pass every test on the course's GPU, whose timer is the defaults' (1 ns, 64 bits) ("create: props not kept (passes)"): checked only by reading it.
the deleter calls `vkDestroyQueryPool` only when it has both a device and a pool | the specification: `vkDestroyQueryPool` needs a valid device (`VUID-vkDestroyQueryPool-device-parameter`); a null pool would be allowed (`VUID-vkDestroyQueryPool-queryPool-parameter`), but then there is nothing to destroy. No test makes a deleter without a device, so the device not checked passes every test ("deleter: no device check (passes)"): checked only by reading it.
`Reset` records one `vkCmdResetQueryPool` of all `2 * regions` queries | the header: `Reset` records the reset of every query, before any of them is written. The test of a reset reads every region as nothing after it; half the queries reset is caught by three tests ("reset: half").
`Begin` writes query `2 * region` at `VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT` | the header: `Begin` records the region's first timestamp, at `TOP_OF_PIPE`, region r being "the time between query 2r, written by Begin, and query 2r + 1". The wrong query is caught ("begin: wrong query"). The course's GPU ran these commands one after another (Step 4), so a begin at `BOTTOM_OF_PIPE` passes every test ("begin: at bottom of pipe (passes)"): the stage is checked only by reading it.
`End` writes query `2 * region + 1` at `VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT` | the header: `End` records the region's second timestamp, at `BOTTOM_OF_PIPE`. The wrong query is caught ("end: same query as begin+0"); an end at `TOP_OF_PIPE` passes every test on the course's GPU, for the same reason ("end: at top of pipe (passes)"): checked only by reading it.
a region not below `Regions()`: `FRG_ASSERT`, then return without recording, in `Begin` and in `End` alike | the header: "A region past the last: FRG_ASSERT, and nothing recorded (under a handler that lets the program go on, as a test's does)". Vulkan would write past the pool (`VUID-vkCmdWriteTimestamp2-query-04903`). The test counts the assertions, one for `Begin(3)` and one for `End(3)` of a timer of 3, none for region 2, and the layer watches. Each check left out is caught ("begin: no check", "end: recorded past the last"), and in each run the layer (1.4.357) reported the write past the pool, `VUID-vkCmdWriteTimestamp2-query-04903`: "query (6) is not lower than the number of queries (6)" for the begin, query (7) for the end (`renders/keep/begin_no_check.txt`, `renders/keep/end_recorded_past_the_last.txt`).

@checks The test of a region past the last records into a command buffer it never submits, so a write past the pool is reported by the layer and never run by the GPU (the tests' messenger returns `VK_TRUE`, so the layer also stops the reported call: it is not even recorded).

@hint
`Create` is a member, so it may use `GpuTimer`'s private default constructor; the pool goes into `pool_` as a
`UniqueHandle<VkQueryPool, PoolDeleter>` given the pool and a `PoolDeleter` holding the device's handle. The structure
is `VkQueryPoolCreateInfo`; the commands `vkCmdResetQueryPool` and `vkCmdWriteTimestamp2`. `FRG_ASSERT` takes the
condition and a message. The deleter's call operator, `Handle` and `Regions` are declared `noexcept` in the header,
and a definition without it does not compile: write it on all three.

@pseudo
PoolDeleter(handle):
    if handle and owner: vkDestroyQueryPool(owner, handle)

Create(device, regions, props):
    if regions == 0:
        return Error(InvalidArgument, "a timer of 0 regions")
    info = VkQueryPoolCreateInfo: sType, queryType = TIMESTAMP,
           queryCount = 2 * regions
    result = vkCreateQueryPool(device, &info, ..., &pool)
    on failure: return Error(VulkanCallFailed, "vkCreateQueryPool", result)
    timer.pool_ = pool, owned, its deleter holding the device's handle
    timer: device_ = the device's handle, regions_, props_
    return timer

Handle  = the pool's handle
Regions = regions_
Reset(cmd) = vkCmdResetQueryPool(cmd, pool, 0, 2 * regions_)
Begin(cmd, region):
    FRG_ASSERT(region < regions_, "a region past the timer's last")
    if region >= regions_: return
    vkCmdWriteTimestamp2(cmd, TOP_OF_PIPE, pool, 2 * region)
End(cmd, region):
    the same assertion and return
    vkCmdWriteTimestamp2(cmd, BOTTOM_OF_PIPE, pool, 2 * region + 1)

@mine

@seen

## Step 10 · Reading the times {think} `Core::Result<std::vector<std::optional<double>>> Read() const;`

@job
`Read` returns one entry for each region: its time in nanoseconds, or nothing when one of its two queries is not
available: reset and never written, or written by work that has not run yet. It never asks Vulkan to wait. It fails
with `VulkanCallFailed` only when reading the results is an error; a result that says some queries are not ready is
not one.

When to call it has two limits, both the specification's, and the tests keep both by reading only after the
submission has finished:

- **After a reset has run.** In a new pool "each query is in an uninitialized state and must be reset before it is
  used", and `VUID-vkGetQueryPoolResults-None-09401` says "All queries used by the command must not be uninitialized".
  So `Read` on a timer whose first `Reset` has not run yet is not "nothing": it breaks that rule. No run here tried it.
- **After the frame's fence, for a timer used again.** A query written in an earlier frame stays available, with that
  frame's value, "until ... the vkCmdResetQueryPool command executes on a queue"; before that, "a stale value could
  be returned from a previous use of the query". A `Read` between submitting a frame and its reset running returns
  the frame before's times, not nothing. Read once the fence of the frame that wrote the times has signalled.

@idea
1. **Never ask to wait.** A wait for a query nobody writes has no promised end (Step 5), and a program that reads last
   frame's times should not stall this frame for them. So the read does not ask Vulkan to wait.
2. **Each value with its availability.** Asked for it, Vulkan writes after each query's value a second number, its
   availability, which is not 0 when the query is available: when the value is real. Step 4 measured a query never
   written keeping whatever was in memory; the availability is what tells the two apart.
3. **64 bits each, four words a region.** A 32-bit result can wrap or saturate (Step 3), so every number is read in
   64 bits. Each query is then two 64-bit words, 16 bytes: region k's begin is word 4k, its availability word 4k + 1,
   its end word 4k + 2, and that availability word 4k + 3. One call reads the whole pool into four words a region.
4. **Not ready is an answer.** `vkGetQueryPoolResults` may return `VK_NOT_READY` when some queries are not available
   yet (Step 3: may, and the course's GPU once waited and returned `VK_SUCCESS` instead). It is an answer, not an
   error, and the availability words say the same either way. Any other result than that and `VK_SUCCESS` is an error.
5. **Region by region.** A region has a time only when both its queries are available, and then `ElapsedNanoseconds`
   (Step 7) of its two values, with the properties the timer kept, is that time. Otherwise its entry holds nothing: a
   `std::optional` with no value. One entry a region, in order.

The figure is that read.

@figure read_flow

@plan
1. In `Timestamps.cpp`, `Read()`: make a vector of 64-bit words, four a region.
2. Call `vkGetQueryPoolResults` with the device's handle the timer kept, its pool, every query from `0u`, the vector's
   size in bytes and its data, a stride of two 64-bit words, and the flags `VK_QUERY_RESULT_64_BIT` and
   `VK_QUERY_RESULT_WITH_AVAILABILITY_BIT`.
3. If the result is neither `VK_SUCCESS` nor `VK_NOT_READY`, return `VulkanCallFailed` with `"vkGetQueryPoolResults"`
   and the result.
4. Make a vector of one empty `std::optional` a region. For each region, if the availability words of its begin and
   of its end are both not `0u`, set its entry to `ElapsedNanoseconds()` of the two values, with the timer's
   properties.
5. Return the vector.

@rules
one `vkGetQueryPoolResults` of all `2 * regions` queries, with `VK_QUERY_RESULT_64_BIT` and `VK_QUERY_RESULT_WITH_AVAILABILITY_BIT`, and without `VK_QUERY_RESULT_WAIT_BIT` | the header: "Read with VK_QUERY_RESULT_WITH_AVAILABILITY_BIT and without VK_QUERY_RESULT_WAIT_BIT, so it never asks to wait for a query that may never be written". The specification promises no end to a wait for a query reset and never written. On the course's GPU such a wait returned all the same (Step 5), so a read that waits passes every test here (`renders/mutations.out`, "read: waits (passes)"; `renders/keep/read_waits_passes.txt`, 18 of 18 passing: this lesson's 14 tests and the 4 of `TestCraft.cpp`, which the run compiles too): checked only by reading it.
the results are 64-bit words, each query its value then its availability, so 16 bytes a query: region k's begin is word 4k, its availability word 4k + 1, its end word 4k + 2, and that availability word 4k + 3 | the specification: with `WITH_AVAILABILITY`, the last number written for each query is its availability, not 0 when the query is available; the stride is the room for the two. A begin and an end swapped give a wrong time, and the test of a region's time fails ("read: begin and end swapped").
`VK_SUCCESS` and `VK_NOT_READY` are both answers; any other result is `VulkanCallFailed` | the header: "VulkanCallFailed with vkGetQueryPoolResults' VkResult when it is an error (VK_NOT_READY is not one)". The tests read regions never written, and a timer just reset, and expect a result, not an error; `VK_NOT_READY` called an error is caught by two tests ("read: not ready an error").
a region has a time only when both its queries are available, and the time is `ElapsedNanoseconds` (Step 7) of its two values with the timer's properties | the header: "nullopt for a region either of whose two queries is not available". The test reads a region written in full, a region never touched and a region begun and never ended, and expects a time for the first only. The begin's availability alone, and none, are caught ("read: availability of begin only", "read: availability ignored").
the result has one entry per region | the header: "Each region's nanoseconds". The tests check its size, then each entry; one entry too many is caught by two tests ("read: one entry too many").

@checks Each of these tests records its command buffer once without submitting it, then for real. A timer that asserts, or writes past its pool, fails the test at the first recording, saying it was not run, with the layer's words, before anything is submitted (the tests' messenger returns `VK_TRUE`, so the layer also stops the reported call and the GPU is never handed it). A mistake the layer sees only at submission passes the first recording and fails the test at the submission instead: with half the queries reset, the layer (1.4.357) reported the queries not reset (`VUID-vkCmdWriteTimestamp2-None-03864`), and three tests failed with "the commands did not run" (`renders/keep/reset_half.txt`).

@hint
A `std::vector<uint64_t>` of `4 * regions_` words is the buffer; `vkGetQueryPoolResults` takes its size in bytes and a
stride of `2 * sizeof(uint64_t)`. The device handle is the one `Create` kept. An availability word is not 0 when the
query is available.

@pseudo
words = 4 * regions_ numbers of 64 bits:
        for each query, its value and then its availability
result = vkGetQueryPoolResults(device_, pool, 0, 2 * regions_,
             the size of words in bytes, words, stride 16 bytes,
             64_BIT | WITH_AVAILABILITY)
if result is neither VK_SUCCESS nor VK_NOT_READY:
    return Error(VulkanCallFailed, "vkGetQueryPoolResults", result)
times = regions_ entries, each nothing
for each region k:
    begin = words[4k],     its availability words[4k + 1]
    end   = words[4k + 2], its availability words[4k + 3]
    if both availabilities are not 0:
        times[k] = ElapsedNanoseconds(begin, end, props_)
return times

@mine

@seen

## Step 11 · The numbers {quick} `std::vector<std::string> ValidateTimings(const std::vector<TimedRegion>& regions, double frameNanoseconds);   double SmoothedEstimate(std::optional<double> previous, double sample, double alpha) noexcept;`

@job
Two small things a profiler needs once it has times. `ValidateTimings` lists the regions of a frame whose times
cannot be real: one at or below 0, or one longer than the frame they are in. An empty list means every time is
plausible. `SmoothedEstimate` blends each new sample into a running average, so that a profiler can show a steady
number from times that jump from frame to frame.

@idea
1. **A region's time has bounds.** A region inside a frame takes some time and no longer than the whole frame.
   Outside that, the number is most likely a mistake, not slow work, and each side has its likely cause: at or below
   0, a query never written, read as whatever was there; longer than the frame, a wrap mishandled. Two things to know
   about the first. A time of exactly 0 can also be real work shorter than one tick, which is why the message says
   "probably". And this lesson's `Read` already gives nothing, not a number, for a query never written (Step 10): the
   cause named is that of a read that ignores availability.
2. **One problem a region, every region.** A region at or below 0 is already wrong, and is not compared with the frame
   as well. Every region is checked, in the order given, so the list says all that is wrong at once.
3. **An average that follows, slowly.** One frame's time is noisy (Step 2: the same dispatch varied from run to run).
   An exponential [[moving]] average: each new sample [[moves]] the average part of the way towards itself, `alpha`
   of the way. For an `alpha` below 1, old samples fade but never weigh nothing; an `alpha` of 1 replaces the average
   (no smoothing). A small `alpha` is steadier, and slower to follow a real change.
4. **The first sample, as it is.** With no average yet there is nothing to blend with, and starting from 0 would show
   the first frames far too fast. A `std::optional` says whether there is an average yet; the header declares this
   function `noexcept`: arithmetic cannot fail.

@plan
1. In `Timestamps.cpp`, `ValidateTimings`: start an empty list of problems. For each region, in order: if its
   nanoseconds are `0.0` or less, add its name followed by
   `": not a duration; the query was probably never written"`; otherwise, if they are more than the frame's, add its
   name followed by `": longer than the frame containing it; suspect a counter wrap"`. Return the list.
2. `SmoothedEstimate`: with no previous value, return the sample. Otherwise return the previous value plus `alpha`
   times the sample's difference from the previous value.

@rules
a region at or below 0 ns is `NAME: not a duration; the query was probably never written` | the header: "A region at or below 0 ns". An end at or before its begin is not a duration. The test gives -5 and 0, and compares both strings whole; 0 allowed is caught (`renders/mutations.out`, "timings: zero allowed").
otherwise, a region longer than the frame is `NAME: longer than the frame containing it; suspect a counter wrap` | the header: "A region longer than the frame". A region inside a frame cannot outlast it. The test compares the string whole; the check left out is caught ("timings: long not checked").
a region exactly as long as the frame is no problem, and the problems come in the order of the regions | "longer", not "as long": the test of plausible timings has a region of 16,000,000 ns in a frame of 16,000,000, and expects nothing; the test of no time reads `"bad: ..."` first and `"empty: ..."` second. A region as long as the frame reported is caught ("timings: frame itself too long").
with no `previous`, the average is the sample | the header: the sample itself when there is no previous one. The test expects 5 from nothing and 5; a first sample blended with 0 is caught ("smooth: first from zero").
otherwise it is `previous + alpha * (sample - previous)` | the header gives the formula. The tests go from 10 towards 20 with an `alpha` of 0.1 and of 1, and expect 11 and 20; the weights swapped are caught ("smooth: weights swapped").

@checks

@hint
`if` and `else if`: a region that is not a duration is not checked against the frame. `std::optional` tests as a `bool`,
and `*previous` is its value. The definition keeps the header's `noexcept`.

@pseudo
ValidateTimings(regions, frameNanoseconds):
    problems = an empty list
    for each region, in order:
        if region.nanoseconds <= 0:
            add region.name + ": not a duration; the query was"
                            + " probably never written"
        else if region.nanoseconds > frameNanoseconds:
            add region.name + ": longer than the frame containing it;"
                            + " suspect a counter wrap"
    return problems

SmoothedEstimate(previous, sample, alpha):
    if there is no previous: return sample
    return previous + alpha * (sample - previous)

@mine

@seen

# Run the tests

## Step 12 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 80)
TestEngine.bat 80
REM this lesson and every one before it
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

**Done when** all 14 pass, and `TestEngine.bat 80 upto` passes too. Six need a GPU, and five of those a queue that
writes timestamps; elsewhere they are skipped, and say so. The GPU tests record each command buffer once without
submitting it first: a timer that asserts, or writes past its pool, fails the test there, with the layer's words,
before anything is submitted. The tests' messenger returns `VK_TRUE`, so the layer also stops each call it reports,
and the GPU is never handed a write past the pool.

Of 34 small changes to the reference code for this lesson, 25 were caught by a test that failed, and none crashed the
run (the maintainer's `renders/mutations.py` and `renders/mutations.out`). The nine missed cannot be seen on the
course's GPU, whose timer is 1 ns a tick and 64 bits, and which ran these commands one after another, or by its tests:
a family of 0 bits accepted, the bits always taken as 64, the period always taken as 1, the properties not kept by the
timer (the defaults are 1 and 64), the begin written at `BOTTOM_OF_PIPE` and the end at `TOP_OF_PIPE` (Step 4: here a
`TOP_OF_PIPE` stamp after work was written only once the work was done), a read that waits (on the course's GPU a read
asked to wait for a query never written returned all the same), and two that no test can provoke: a failed
`vkCreateQueryPool` not returned, and a deleter that destroys without a device. Two of the 25 are shifts C++ leaves
undefined, a 32-bit 1 and a shift by 64: they were caught as g++ at -O0 on x86-64 built them (`renders/mutations.py`),
which another compiler may not.

@box At work
A profiler overlay in a renderer is this lesson's timer, one region a pass, read a frame or two late so it never waits:
each frame's command buffer resets and writes its own pool, and the times shown are averages. Vendors' profilers go
further, with each draw's time and the hardware's own counters; the timestamps are what a program can measure for
itself, on any GPU.
@end

# Where this shows up next

- [Lesson 81](lesson:81) is occlusion and pipeline statistics queries.
