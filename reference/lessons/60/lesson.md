lesson: 60
title: Command pools per thread
emoji: 🧵
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each checked.
shape: 4

# Warm-up

One fixit from Lesson 59, about ten minutes. A colleague's clear is recorded once and submitted every frame, and the
second frame stops: before you open a hint, say what state their command buffer is in after the first frame completes.

@fixit 59a

# Before you start

@outcome
Recording on several threads at once, each thread with command pools of its own: one for each frame in flight. First
measured on the course's GPU: two threads on one pool, a pool reset too early, what more threads buy. Your FRG gains
three functions in `CommandPoolSet.cpp`: a check of a plan of recordings, the pools, and one frame's reset; 14 tests,
4 of which need a GPU.

**Time:** about two hours. Ten minutes of warm-up, forty of reading with measurements, then three steps, each checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A pool belongs to one thread at a time {background}

**What it is for.** A big frame is thousands of commands, and recording them is work for the CPU. Split over several
*threads*, paths through the program that the CPU runs side by side, it takes less time. [Lesson 61](lesson:61) does it.

**Where it sits.** A command buffer comes from a command pool ([Lesson 15](lesson:15#step-4), Step 4), which owns the
memory its commands are written into. Vulkan requires a pool's use to be *externally synchronized*: Vulkan does not
guard it, so two threads must never use one pool at once, whichever of its buffers each records.

**By numbers.** Two threads each reset and record a buffer 200 times, both buffers from one pool, then each from its
own pool. `renders/make.py` runs `renders/measure60.cpp` on the course's GPU, lavapipe (llvmpipe, a GPU in software),
with validation layer 1.4.357. Its first line says this machine runs 12 threads at once.

@terminal renders/make.out 1-6

One pool: {os|6726 reports|5619 reports} of "object of type VkCommandPool is simultaneously used" (`renders/words.out`; the program lifts
the layer's limit of 10 reports a message). A pool each: none. The program's messenger answers `VK_FALSE`, as FRG's
does ([Lesson 10](lesson:10#step-24), Step 24), so every racing call reached the driver, and nothing crashed. The
count is how often the threads happened to overlap; five more runs, each a new process (`renders/repeat.py`):

@terminal renders/repeat.out 1-3

## Step 2 · A pool for each thread, and for each frame in flight {background}

A frame is *in flight* from its submission until the GPU has finished it ([Lesson 37](lesson:37#step-1), Step 1).
With two in flight, the CPU records frame 1 while the GPU may still run frame 0, each frame in a *frame slot* of its
own ([Lesson 36](lesson:36#step-4), Step 4). Frame 0's buffers are *pending* meanwhile, submitted and not complete
([Lesson 59](lesson:59#step-4), Step 4), and a pool must not be reset while a buffer of it is pending (Step 3). So each
thread needs a pool for each slot:

@figure frames

So the count of pools is threads times slots. `CommandPoolSet`, given, holds the two counts. `Count()` is their
product, and `IndexFor(thread, frame)` numbers the pools slot by slot:

@figure grid

In the grid's set, `IndexFor(2, 1)` is (1 % 2) × 3 + 2 % 3 = 5. It wraps the frame's number with the `%` of
`FrameRing::SlotFor` ([Lesson 37](lesson:37#step-8), Step 8): frame 7 is slot 1, so `IndexFor(1, 7)` is 4. A count of
0 is taken as 1.

## Step 3 · Measured: a pool reset, too early and on time {background}

`vkResetCommandPool` resets a pool whole: every buffer it gave out is *initial* again, ready to be begun. Two cases.
First, a reset while one of the pool's buffers is pending. A timeline wait keeps it pending: its submission waits for a
value the host gives only later ([Lesson 59](lesson:59#step-7), Step 7). Second, a buffer begun again after its pool's
reset. Its pool was made without `RESET_COMMAND_BUFFER`:

@terminal renders/make.out 7-12

The first broke VUID 00040, "All VkCommandBuffer objects allocated from commandPool must not be in the pending state"
(layer 1.4.357, `renders/words.out`); the `VK_FALSE` messenger let it reach the driver, which returned `VK_SUCCESS`.
The tests' messenger (`tests/GpuDevice.hpp`) answers `VK_TRUE`, and the layer stops the call: Step 10 shows the
result. The second is allowed, because a buffer in the initial state may be begun without the flag. A reset of one
buffer alone (00046) and a begin on a buffer that is not initial (00050) need it: [Lesson 59](lesson:59#step-6), Step 6
measured both. So this lesson's pools have no flag, and their buffers are reset only with the whole pool.

## Step 4 · Measured: what more threads buy {background}

A fill is `vkCmdFillBuffer`, which writes one 4-byte word over a range of a buffer
([Lesson 15](lesson:15#step-16), Step 16). Four buffers of 400000 fills each, recorded on one, two and four threads, a
pool for each buffer, without the validation layer, so that its checks do not enter the timing:

@terminal renders/make.out 13-16

Each number is the median of five wall-clock timings: the time a clock on the wall would show, from before the threads
start until the last one has finished. The median is the middle one of the five, sorted. {os|Two threads took 58 % of one
thread's time, four 39 % (arithmetic): recording spreads over threads, though not as well as a perfect split, 50 and
25 %.|Two threads took 52 % of one
thread's time, four 26 % (arithmetic): recording spreads over threads, here almost as well as a perfect split, 50 and
25 %.}

@details Deeper: two more runs
{os||On Windows, }`renders/make.run2.out` and `make.run3.out`, the same program run again: two threads took 55 and 58 % of one thread's
time, four 37 and 31 % (arithmetic on their medians). The machine runs 12 threads at once, more than the four used.
@end

## Step 5 · Measured: one reset or a thousand {background}

A thousand buffers of 1000 fills each, reset one by one, then recorded again and reset by one `vkResetCommandPool`:

@terminal renders/make.out 17-18

The two took about the same time: {os|45.69 ms for the pool's one reset against 45.23 one by one, medians of five. In two
more runs (below)|0.21 ms for the pool's one reset against 0.19 one by one, medians of five. In two
more runs on Windows (below)} the pool's reset was 1 % to 3.4 % slower, so on this driver it is no faster. The pool timed here had
`RESET_COMMAND_BUFFER`, which the resets one by one need. A frame's pools are reset whole for two other reasons: it
takes one call for each pool, and such pools can be made without that flag.

@details Deeper: the two more runs
{os|In|On Windows, in} `renders/make.run2.out` and `make.run3.out` the pool reset took 47.15 ms against 45.61, and 42.73 against 42.29:
between 1 % and 3.4 % longer each time (arithmetic).
@end

## Step 6 · Checking a plan before anyone records {background}

A renderer that hands recordings to threads first decides which thread records what, for which slot, from which
pool: a list of `PlannedRecording`, given in `CommandPoolSet.hpp`, each `{thread, frame, pool}`, `frame` being the
slot. Two entries on one pool conflict when their threads differ (they may record at once, Step 1), and when only their
slots differ (both slots are in flight, Step 2). One thread and one slot is no conflict: one follows the other.
`RecordingIsSafe`, given, is the first rule for one pair; Step 8 checks every pair of a plan.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Commands/CommandPoolSet.cpp` (new) | `ValidateRecordingPlan`, `CreateCommandPools`, `ResetFramePools` | 8 to 10 |

The file starts as `frg/src/README.md` shows: the module's `Pch.hpp`, then `Commands/CommandPoolSet.hpp`. Its
functions go inside `namespace FRG::Commands`, with a `using namespace` line for each other module they use:
`FRG::Core` (`Result`, `Error`) and `FRG::Devices` (`Device`).

`CommandPoolSet.hpp` is given, with `CommandPoolSet`, `RecordingIsSafe` and `PlannedRecording`. Run
`TestEngine.bat 60` from the `frg` folder before writing anything. Six tests pass already, on what the header gives;
eight wait:

@terminal sim/step-0.txt 4-39

# Part 3 · Build it

## Step 8 · The plan, checked {think sim=8} `std::vector<std::string> ValidateRecordingPlan(const std::vector<PlannedRecording>& plan);`

The check of Step 6, run on a whole plan before any thread starts: one message for each pair of entries that breaks a
rule, so the plan can be fixed where it was made. No Vulkan: it compares numbers. The plan of the test "Every
conflicting pair is reported, and one thread in one frame is none":

```
std::vector<PlannedRecording> plan = {
    {0u, 0u, 1u},    // {thread, frame slot, pool}: thread 0, slot 0, pool 1
    {0u, 0u, 1u},    // the same thread and slot: it records after the first
    {2u, 0u, 1u},    // thread 2, the same pool: it may record while either of the two does
    {0u, 1u, 4u},
    {1u, 1u, 5u}};
std::vector<std::string> m = ValidateRecordingPlan(plan);
    // 2 messages, both "pool 1 is recorded from two threads; a command pool is not internally synchronised":
    // one for entries 0 and 2, one for entries 1 and 2
```

@figure plan_pairs

**The contract.** One message for each pair of entries that conflicts on one pool, the header's text, for two threads
or for one thread on two slots. A safe plan gives none.

Further cases, from the tests, then this page's own:

| Plan | Messages |
|---|---|
| `{0, 0, 0}`, `{1, 0, 0}` | 1: "pool 0 is recorded from two threads; a command pool is not internally synchronised" |
| `{0, 0, 3}`, `{0, 1, 3}` | 1: "pool 3 is reused across frames; the earlier frame may still be executing" |
| each (thread, slot) of `CommandPoolSet{4, 2}` with its `IndexFor` pool: 8 entries | none |
| `{0, 0, 2}`, `{1, 1, 2}`: threads and slots both differ | 1, the two-threads one (only this page's check) |
| an empty plan | none (only this page's check) |

@byhand
Q: A version that compares each entry only with the next one. How many messages for `plan`?
A: 1, from entries 1 and 2. Entries 0 and 2 are never compared; the test expects 2.
Q: A version with a plain `else` where it asks about the slots, so one thread on one slot is reported too. `plan`?
A: 3 messages: entries 0 and 1, one thread and one slot, add one across frames.
Q: A version that never compares the pools. How many for the 8-entry plan of the third further case?
A: 28, one for every pair: 4 across frames (each thread's two entries) and 24 from two threads. The test expects none.
Q: A version that asks about the slots with an `if` of its own, not an `else if`. The fourth further case?
A: 2 messages, two threads and then across frames. No test has such a pair: checked only by reading.

**Also required.** Each message is the header's text word for word; the tests look for "pool 0" and "two threads",
"pool 3" and "across frames".

**Write** `ValidateRecordingPlan`, in the new `CommandPoolSet.cpp`.

@details Need a reminder? A number in a string
`std::to_string(7u)` is the text `"7"`. `std::string("pool ") + std::to_string(7u)` is `"pool 7"`: `+` joins a
`std::string` with another string or a literal. `messages.push_back(text)` adds one to a `std::vector<std::string>`.
@end

@nudge
A conflict belongs to a pair of entries, and the two may be far apart in the list. How do two loops visit every pair
once, and never an entry with itself?

@nudge
For a pair on one pool, which question comes first, so that a pair whose threads differ gets only that message?

@mine

@seen Four tests more: the plan's three rules, and a safe plan that gives nothing.

## Step 9 · The pools {quick sim=9} `Core::Result<std::vector<CommandPool>> CreateCommandPools(const Devices::Device& device, const CommandPoolSet& set, uint32_t queueFamily);`

Every pool a `CommandPoolSet` describes, each made with Lesson 59's `CommandPoolBuilder` ([Step 14](lesson:59#step-14)
there), which starts with `RESET_COMMAND_BUFFER` on. `TRANSIENT` tells the driver that a pool's buffers live a short
time, here one frame. This lesson's GPU traces run under the tests' messenger: a call the layer reports is stopped.

```
CommandPoolSet set{3u, 2u};                                     // Count() 6
uint32_t family = device.GraphicsQueue().FamilyIndex();         // 0: this GPU's only family
Result<std::vector<CommandPool>> pools = CreateCommandPools(device, set, family);
    // success: 6 pools, six different handles, and each hands out a buffer
CommandPool& mine = (*pools)[set.IndexFor(2u, 1u)];             // thread 2, slot 1: pool 5
VkCommandBuffer cb = mine.AllocatePrimary().Value();            // a primary buffer of pool 5
VkResult alone = vkResetCommandBuffer(cb, 0u);
    // VK_ERROR_VALIDATION_FAILED_EXT: the layer reports VUID-vkResetCommandBuffer-commandBuffer-00046
```

**The contract.** `set.Count()` pools, pool i at index i, each for `queueFamily`, `TRANSIENT`, without
`RESET_COMMAND_BUFFER`. The first pool that cannot be made ends it: its error is returned, and no pool is made after it.

Further cases:

| Call | Result |
|---|---|
| `CommandPoolSet{1, 1}` | 1 pool |
| `CommandPoolSet{0, 0}` | 1 pool: 0 is taken as 1 (only this page's check) |
| two threads record 200 buffers each, at once, from the pools `IndexFor(0, 0)` and `IndexFor(1, 0)` of a `CommandPoolSet{2, 2}`, then all 400 run | every fill lands, and the layer reports nothing |
| `CommandPoolSet{3, 2}`, family 7, which this GPU does not have | `VulkanCallFailed`: the layer reports VUID-vkCreateCommandPool-queueFamilyIndex-01937 for the first pool, and no other pool is tried (only this page's check) |

@byhand
Q: A version whose loop runs to `set.Threads()`. How many pools does `set` get?
A: 3, and `IndexFor(2, 1)` is 5: past the vector's end. The tests require `Count()` pools before they index one.
Q: A version whose pools keep `RESET_COMMAND_BUFFER`. What is `alone`?
A: `VK_SUCCESS`, and the layer reports nothing: the pool lets a buffer be reset alone. The test "The pools are reset
whole" fails.
Q: A version that skips a pool it cannot make and goes on. The family-7 case?
A: Success, with an empty vector: all six failed, each reported. No test makes a pool fail: checked only by reading.
Q: A version that never sets the pools' family. The family-7 case?
A: Success: six pools of family 0, the description's default. The tests pass family 0, so none of them sees it.

**Also required.** `TRANSIENT`: Vulkan gives no way to read a pool's flags back, and nothing reports a pool made
without it, so this is checked only by reading.

**Write** `CreateCommandPools`.

@details Need a reminder? A move-only value into a vector
A `CommandPool` owns its Vulkan handle, so it can be moved but not copied. `v.reserve(n)` makes room for n at once, so
`v` never moves what it holds as it grows; `v.push_back(std::move(x))` moves `x` in. Taking a value out of a
`Result<T>` is [Lesson 10](lesson:10#step-13), Step 13.
@end

@nudge
`CommandPoolBuilder` has `SetQueueFamily`, `SetTransient` and `SetResettable`, then `Build`. Which of them does the
contract need, and with which argument?

@nudge
`IndexFor` gives every (thread, slot) its own index from 0 to `Count()` − 1, and the pools are all alike. What loop
puts a real pool at every index?

@nudge
When a `Build` fails, what does the caller need back, and what happens to the pools already in the vector?

@mine

@seen Three tests more: the pools are made, are not resettable one buffer at a time, and serve two threads at once.

## Step 10 · A frame's pools, reset {quick sim=10} `Core::Result<void> ResetFramePools(std::vector<CommandPool>& pools, const CommandPoolSet& set, uint32_t frame);`

Once a frame's fence has signalled, its slot's pools, one for each thread, are reset whole with Lesson 15's
`CommandPool::Reset` ([Step 13](lesson:15#step-13) there), which calls `vkResetCommandPool` and returns a
`Result<void>`. The other slot's pools are left alone: their frame may still be running. Four pools of a
`CommandPoolSet{2, 2}`:

```
CommandPoolSet set{2u, 2u};                        // slot 0: pools 0 and 1; slot 1: pools 2 and 3
std::vector<CommandPool> pools = CreateCommandPools(device, set, family).Value();
// one buffer from each pool, a fill recorded into it; all four run, and the fence has signalled
Result<void> other = ResetFramePools(pools, CommandPoolSet{1u, 2u}, 0u);
    // InvalidArgument, "4 pools for a set of 2: they were made for another set"; no pool reset
Result<void> r = ResetFramePools(pools, set, 2u);   // success: frame 2 is slot 0, so pools 0 and 1 are reset
    // their buffers are initial, and can be begun; pools 2 and 3 are untouched: their buffers still executable
```

**The contract.** A vector whose size is not `set.Count()`: `InvalidArgument`, and nothing is reset. Otherwise each
thread's pool for the frame's slot is reset, in thread order; the first failure is returned, and ends it.

The fence is the caller's to wait for: `ResetFramePools` cannot see one.

Further cases:

| Call | Result |
|---|---|
| frame 3, while a buffer of pool 0 is pending | success: slot 1's pools, 2 and 3, are reset, and pool 0 is left alone (only this page's check) |
| frame 0, while a buffer of pool 0 is pending (a timeline wait holds it, as in Step 3) | `VulkanCallFailed`: the layer reports 00040 and stops the reset; pool 1 is not reached, so a buffer recorded from it is still executable (only this page's check) |

@byhand
Q: A version that resets only thread 0's pool. What does a begin of thread 1's slot-0 buffer give after `r`?
A: `VK_ERROR_VALIDATION_FAILED_EXT`, with the layer's VUID-vkBeginCommandBuffer-commandBuffer-00050: the buffer is
still executable, and its pool has no `RESET_COMMAND_BUFFER`. The test stops there.
Q: A version that resets both slots. What happens when slot 1's two buffers are submitted again?
A: The layer reports VUID-vkQueueSubmit2-commandBuffer-03874: they are initial, with nothing recorded. The submission
is stopped, and their fills never run.
Q: A version without the size check. What is `other`?
A: Success: the set of 2 names pools 0 and 1, both inside the four, and pool 0 is reset. The test catches it.
Q: A version that goes on past a failed reset. The pending case?
A: Success, though pool 0 was not reset: only the layer's report says so. Pool 1 is reset, and its buffer can be begun
again. No test makes a reset fail: checked only by reading.

**Write** `ResetFramePools`.

@details Need a reminder? Returning a failure, and success
`return Error(ErrorCode::InvalidArgument, text);` returns a failed `Result` ([Lesson 10](lesson:10#step-2), Step 2).
A `Result<void>` that failed can be returned as it is; `return {};` returns success.
@end

@nudge
Which pools make up one slot's row of Step 2's grid, and which call names each of them from the frame given?

@nudge
What must be checked before the first reset, so that a refused call changes nothing?

@mine

@seen All 14.

# Run the tests

## Step 11 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 60
TestEngine.bat 60 upto
```

@tests
The pool count is threads times frames, not threads plus frames | given
Distinct thread and frame pairs get distinct pools | given
The same pair always gets the same pool | given
Frame numbers beyond the ring wrap | given
Zero threads or zero frames is treated as one | given
Two threads sharing a pool is rejected | given
A plan with a cross-thread conflict is reported | the first rule
A plan reusing a pool across frames is reported separately | the second rule
Every conflicting pair is reported, and one thread in one frame is none | every pair
A correct plan produces nothing | no false alarm
CreateCommandPools makes a pool for each thread and frame, and each hands out buffers | `Count()` pools
The pools are reset whole, never a buffer alone | no `RESET_COMMAND_BUFFER`
Two threads record at once into their own pools, and their buffers run together | Step 1, done right
ResetFramePools resets one frame's pools, and leaves the other frame's | one row

**Done when** all 14 pass, and `TestEngine.bat 60 upto` passes too. Four need a GPU; on a machine without one they are
skipped, and say so. Two of them are skipped when the validation layer is not installed: they see what they check
through its reports.

@details Deeper: how the tests themselves were tested
16 wrong versions of the reference engine's code for this lesson, each one mistake against a rule of Steps 8 to 10,
were run through `TestEngine.bat 60` (`renders/mutations.py`, `renders/mutations.out`; each run's whole output is in
`renders/mutations_kept/`). 11 fail at least one of the 14 tests, and none crashed the run. The 5 that pass all 14 are
the ones the steps say no test can see:

- a pair breaking both rules given two messages (Step 8);
- pools made without `TRANSIENT`, pools that ignore `queueFamily`, and a pool that cannot be made skipped (Step 9);
- a failed reset skipped (Step 10).
@end

@box At work
A common shape is a job system: the frame is split into jobs, and each records into a buffer from its thread's pool
for that frame. In debug builds, a plan check like this one catches a job handed to the wrong thread before it races.
The layer sees a race only when the threads happen to overlap while it is on.
@end

# Where this shows up next

- [Lesson 61](lesson:61) records parts of one frame on several threads into secondary command buffers, each from its
  thread's own pool, and runs them from one primary buffer.
