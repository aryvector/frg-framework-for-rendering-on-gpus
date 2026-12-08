lesson: 60
title: Command pools per thread
emoji: 🧵
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each checked.

# Warm-up

One fixit from Lesson 59, about ten minutes. A colleague's clear is recorded once and submitted every frame, and the
second frame stops: before you open a hint, say what state their command buffer is in after the first frame completes.

@fixit 59a

# Before you start

@outcome
Recording on several threads at once, without two of them ever touching one command pool. Why a pool belongs to one
thread at a time, and to one frame in flight; how many pools that makes and which one a recording uses; and a check of
a planned set of recordings before any thread starts. Measured first, on the course's GPU: what the validation layer
says when two threads record from one pool and when each has its own, a pool reset while a buffer from it is pending,
what two threads buy on a machine with two hardware threads, and one pool reset against a thousand buffer resets. The
framework gains three functions in `CommandPoolSet.cpp`, in its Commands module: the plan's check, the pools of a
`CommandPoolSet`, and the reset of one frame's pools. 14 tests, 4 of which need a GPU.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A pool belongs to one thread at a time {background}

A command buffer is recorded into memory its pool owns, so recording into a buffer uses its pool. Vulkan requires the
host's use of a command pool to be externally synchronized: two threads must never use one pool at the same time,
whichever of its buffers each one records. Two threads, each resetting and recording a buffer 200 times, first both
from one pool, then each from a pool of its own (`renders/measure60.cpp`, run by `renders/make.sh`; what it printed is
in `renders/make.out`, and the layer's words in `renders/words.out`). It was measured with validation layer 1.4.357 on
lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318). The outputs print no version: `make.sh` takes the layer from the
maintainer machine's 1.4.357 SDK.

@terminal renders/make.out 1-6

With one pool, the layer's thread checks reported the same error 10090 times in this run: "object of type VkCommandPool
is simultaneously used" by two threads (the layer's words; `renders/words.out` has the whole message).

Left as it comes, the layer reports any one message at most 10 times, so `measure60.cpp` turns that limit off to count
every report.

The count changes from run to run, because it is how often the two threads happened to overlap. The same case five
more times, each in a new process (`renders/repeat.sh`, which prints what stays the same from run to run, not the
counts themselves):

@terminal renders/repeat.out 1-3

With a pool each (the last two lines of the first box), the layer reported no error.

`measure60.cpp`'s messenger lets a reported call go on (it returns `VK_FALSE`), so with one pool every racing call
reached the driver, and the program did not crash: a race that does no visible harm on one run is still a race, and
the layer is what sees it.

## Step 2 · A pool for each thread, and for each frame in flight {background}

A thread needs a pool of its own, and more than one: with two frames in flight ([Lesson 37](lesson:37#step-1), Step 1),
frame 1 is recorded while frame 0 may still be running. Frame 0's pool cannot be reset for frame 1 while a buffer from it
is pending, so each frame slot needs its own pool too. (The framework's own loop keeps one frame in flight unless an app
asks for more, [Lesson 37](lesson:37#step-19), Step 19: it resets each slot's buffer, never the pool, so one pool
serves its slots; a renderer that keeps two, with Lesson 37's `FrameRing`, needs what follows.)

@figure frames

So the count is threads times frames in flight, not their sum. `CommandPoolSet`, given in `CommandPoolSet.hpp`, holds
the two numbers and says which pool a recording uses:

@figure grid

`IndexFor` takes the frame's number, not its slot, and wraps it, the same `%` as `FrameRing::SlotFor`
([Lesson 37](lesson:37#step-8), Step 8), on a 32-bit frame number where `SlotFor` takes a 64-bit one; and a count of 0
threads or frames is taken as 1.

## Step 3 · Measured: a pool reset, too early and on time {background}

A pool is reset whole, with `vkResetCommandPool`: every buffer it gave out is initial again. Reset while one of them is
pending, kept so by a timeline wait as in [Lesson 59](lesson:59#step-5), Step 5; and a buffer begun again after its
pool was reset, the pool made without `RESET_COMMAND_BUFFER`:

@terminal renders/make.out 7-12

The first is VUID 00040: "All VkCommandBuffer objects allocated from commandPool must not be in the pending state"
(the specification's words, as layer 1.4.357 quoted them: `renders/words.out`), and the driver returned `VK_SUCCESS`.
It was given the call because `measure60.cpp`'s messenger lets a reported call go on (it returns `VK_FALSE`).

The tests' messenger returns `VK_TRUE`, which stops a reported call: the call returns `VK_ERROR_VALIDATION_FAILED`
and does nothing. For `vkResetCommandPool` that was not measured here; Step 10's rules show it for a begin and a
submit.

The second is allowed with no flag at all: the buffer is initial after its pool's reset.
[Lesson 59](lesson:59#step-6), Step 6 measured the other way, a buffer reset alone: that needs the flag. A pool reset
once a frame needs none, so this lesson's pools are made without it, and nothing resets one of their buffers alone.

## Step 4 · Measured: what two threads buy {background}

Four buffers of 400000 fills each, recorded on one thread, two and four, each buffer from a pool of its own, without the
validation layer, which would add its own work to every command:

@terminal renders/make.out 13-16

Two threads took 30 ms against one thread's 60, 50 % of the time, on a machine with two hardware threads (Step 1,
line 1); four threads did no better than two. Recording is work for the CPU, and it spreads over as many threads as
the machine can run at once, and no further. These are one machine's numbers, and the medians of five runs (wall-clock
time, measured on 23 November 2026 with nothing else running on the machine): another machine, with more hardware
threads, can go further.

## Step 5 · Measured: one reset or a thousand {background}

A thousand buffers of 1000 fills each, reset one by one, then recorded again and reset by one `vkResetCommandPool`:

@terminal renders/make.out 17-18

On this driver, the one pool reset took longer than the thousand buffer resets: 25.74 ms against 14.98, each the
median of this run's five wall-clock timings (the five themselves are not printed). The pool timed here was made with
`RESET_COMMAND_BUFFER`, as it has to be for its buffers to be reset one by one; this lesson's pools are made without
it. So the reason to reset a frame's pools whole is not speed, measured here: it is one call a pool, and pools without
`RESET_COMMAND_BUFFER`. Whether a pool reset is faster on another driver is that driver's to say; `CommandPool::Reset`
([Lesson 15](lesson:15#step-13), Step 13) makes no promise about it.

## Step 6 · Checking a plan before anyone records {background}

A renderer that hands recordings to threads decides, before any of them starts, which thread records what, for which
frame slot, from which pool. That plan, a list of `PlannedRecording`, can be checked: two entries that name one pool
conflict when their threads differ, because the two may run at once (Step 1), and when only their frame slots differ,
because two slots are in flight together (Step 2). Two entries of one thread and one slot do not: they follow one
another on that thread. `RecordingIsSafe`, given, is the first rule for one pair; `ValidateRecordingPlan` checks every
pair of a plan and says which rule each conflict breaks.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Commands/CommandPoolSet.cpp` (new) | `ValidateRecordingPlan`, `CreateCommandPools`, `ResetFramePools` | 8 to 10 |

The file starts as frg/src/README.md shows: the module's `Pch.hpp`, then its own header, `Commands/CommandPoolSet.hpp`.
Its three functions go inside the module's namespace, `FRG::Commands`, with a `using namespace` line above it for each
other module they use: `FRG::Core` (for `Result` and `Error`) and `FRG::Devices` (for `Device`).

`CommandPoolSet.hpp` is given, with `CommandPoolSet`, `RecordingIsSafe` and `PlannedRecording`. Run `TestEngine.bat 60`
(Linux: `./TestEngine.sh 60`) before writing anything. Six tests pass already, the ones of what the header gives; eight
wait, for three functions:

@terminal sim/step-0.txt 3-38

Ten of the tests need no GPU; four need one.

# Part 3 · Build it

## Step 8 · The plan, checked {think} `std::vector<std::string> ValidateRecordingPlan(const std::vector<PlannedRecording>& plan);`

@job
Given a plan, the list of `PlannedRecording` a renderer made before any thread starts (Step 6), return one message for
every pair of entries that would break a pool's rules, and nothing for a plan that is safe. The messages say which pool
and which rule, so the plan can be fixed where it was made. It goes in the new file `CommandPoolSet.cpp`. No Vulkan
call, and nothing can fail: it compares numbers.

@idea
1. **Every pair, once.** A conflict belongs to a pair of entries, not to one entry, and the two can be anywhere in the
   list, far apart. So the check looks at every pair: an outer loop over the entries, and an inner loop over the
   entries after the outer one. Starting the inner loop after the outer one gives each pair once, and never pairs an
   entry with itself.
2. **Different pools: nothing.** Two recordings from two pools cannot race, whatever their threads and slots. Most
   pairs of a good plan stop here.
3. **One pool, two threads: the first rule.** The two threads may record at the same time, and a pool is used by one
   thread at a time (Step 1). That is broken whatever the two frame slots are, so the threads are asked first, and a
   pair that breaks it gets that message only.
4. **One pool, one thread, two slots: the second rule.** The two slots are in flight together, so the earlier slot's
   buffers may be pending when the later one records (Step 2).
5. **One pool, one thread, one slot: nothing.** Those recordings follow one another on that thread, so nothing can
   overlap.
6. **A message that names the pool.** Each message starts "pool P", P being the pool's number, then says which rule;
   the header, `CommandPoolSet.hpp`, gives both texts word for word. The list of messages is the answer: empty for a
   safe plan.

The first figure is stations 2 to 5 for one pair:

@figure plan_flow

The test "Every conflicting pair is reported" gives a plan of five entries; drawn as its pairs, it shows why the answer
is exactly two messages:

@figure plan_pairs

@plan
1. In `CommandPoolSet.cpp`, inside `FRG::Commands`: start an empty list of messages.
2. Go through the plan's entries by index; for each, go through every entry after it. Each time, the two entries are
   one pair.
3. If the two name different pools, go on to the next pair.
4. Otherwise, if their threads differ, add a message made of `"pool "`, the pool's number (with `std::to_string`), and
   `" is recorded from two threads; a command pool is not internally synchronised"`.
5. Otherwise, if their frame slots differ, add `"pool "`, the pool's number, and
   `" is reused across frames; the earlier frame may still be executing"`.
6. When every pair has been seen, return the list.

@rules
every pair of entries is looked at, once, not only neighbours | the header: "Every pair of entries that share a pool", one message per conflicting pair. The five-entry test expects exactly 2 messages, from entries 0 and 2 and entries 1 and 2; a check of neighbours only finds one of them, and is caught (renders/mutations.out, "plan: neighbours only"; that run's output, "got: 1 == 2", is renders/mutations_kept/plan_neighbours_only.txt).
two entries on different pools give nothing, so a correct plan gives an empty list | the header: "none for a correct plan"; a check that fires on correct input teaches people to ignore it. The correct-plan test (four threads, two slots, eight pools) expects an empty list. Pools not compared at all is caught (renders/mutations.out, "plan: pools not compared").
one pool, two threads: "pool P is recorded from two threads; a command pool is not internally synchronised" | the header's text; Step 1: the two may record at once. The test gives `{0, 0, 0}` and `{1, 0, 0}` and expects one message that contains `pool 0` and `two threads`. The message left out is caught (renders/mutations.out, "plan: two threads not reported").
one pool, one thread, two frame slots: "pool P is reused across frames; the earlier frame may still be executing" | the header's text; Step 2: two slots are in flight together. The test gives `{0, 0, 3}` and `{0, 1, 3}` and expects one message that contains `pool 3` and `across frames`. The message left out is caught (renders/mutations.out, "plan: two frames not reported").
one pool, one thread, one slot: nothing | the header: "Same thread and slot: no conflict". In the five-entry test, entries 0 and 1 are such a pair; reporting it makes 3 messages, not 2, and is caught (renders/mutations.out, "plan: one thread, one slot reported"; that run's output, "got: 3 == 2", is renders/mutations_kept/plan_one_thread_one_slot_reported.txt).
a pair whose threads differ gets the two-threads message only, whatever its slots | the header gives the across-frames message to "Same thread, different frame slots" only. No test gives one pool to a pair whose threads and slots both differ, so both messages for such a pair pass every test (renders/mutations.out, "plan: both rules for one pair (passes)"): checked only by reading it.

@checks

@hint
Two nested loops over indices, the inner one starting one past the outer. `std::to_string` turns the pool's number
into text for "pool P". The three questions are an early `continue` and an `if` / `else if`. The header,
`CommandPoolSet.hpp`, gives both message texts word for word.

@pseudo
messages = empty list
for every i in the plan:
    for every j after i:
        a = plan[i], b = plan[j]
        if a.pool != b.pool: next pair
        if a.thread != b.thread:
            add "pool P is recorded from two threads;
                 a command pool is not internally synchronised"
        else if a.frame != b.frame:
            add "pool P is reused across frames;
                 the earlier frame may still be executing"
return messages
    (each message is one line; P is a.pool as a number)

@mine

@seen

## Step 9 · The pools {quick} `Core::Result<std::vector<CommandPool>> CreateCommandPools(const Devices::Device& device, const CommandPoolSet& set, uint32_t queueFamily);`

@job
Make every pool a `CommandPoolSet` describes: `set.Count()` of them, for the queue family given, in the order
`IndexFor` numbers them, so that the pool `IndexFor(thread, frame)` names is the one at that index. Return them as a
vector, or the first error if one cannot be made.

@idea
1. **As many pools as the grid has cells.** `Count()` is threads times frame slots (Step 2), and `IndexFor` gives
   every (thread, slot) pair its own index, from 0 to `Count()` − 1. The pools are all alike, so no pool has a place of
   its own: what `IndexFor` needs is that every index it can return holds a real, separate pool. One loop over the
   indices, pool i made at index i, does it; no loop over threads and frames is needed.
2. **Each pool from the builder.** `CommandPoolBuilder` ([Lesson 59](lesson:59#step-14), Step 14) describes a pool
   setting by setting, and its `Build` gives a `Result<CommandPool>`: the pool, or the error that stopped it. How each
   pool is set follows from how it is used, in the next three stations.
3. **For the queue family given.** A buffer can be submitted only to a queue of the family its pool was made for, and
   the caller knows which queue its buffers go to.
4. **Transient.** The buffers are recorded each frame and thrown away; the flag tells the driver so, which it may use
   when it finds memory for them.
5. **Not resettable.** The pools are reset whole once a frame (Step 3), so none of their buffers is reset alone, and
   none needs `RESET_COMMAND_BUFFER`. A pool's description starts with that flag on (Lesson 59, Step 14), so it must be
   switched off, not just left alone.
6. **Moved into the vector.** A `CommandPool` cannot be copied, only moved: it owns its Vulkan handle. `Value()` of a
   `Result` that is being moved from ([Lesson 10](lesson:10#step-13), Step 13) hands the pool over. Reserving the
   vector's room first means it never moves the pools it already holds.
7. **The first failure ends it.** A pool that cannot be made is returned as its error, at once. The pools made before
   it are in the vector, and the vector destroys them as the function returns: each `CommandPool` destroys its own pool.

@plan
1. In `CommandPoolSet.cpp`, `CreateCommandPools`: make an empty vector of pools, with room reserved for the set's
   `Count()`.
2. For each index from `0u` up to the set's `Count()`: make a `CommandPoolBuilder`, give it the queue family, turn
   transient on and resettable off, and `Build()` it with the device.
3. If the build failed, return its error.
4. Otherwise move the pool onto the end of the vector.
5. After the loop, return the vector.

@rules
`set.Count()` pools, pool i at index i | the header: "The set.Count() pools of set ... in IndexFor's order"; a renderer finds its pool with `IndexFor`, and must find a real one there. The test makes a `CommandPoolSet{3, 2}` and requires 6 pools, each with a handle, no two handles the same, and each able to hand out a primary buffer. A pool for each thread only is caught by three tests (renders/mutations.out, "create: a pool for each thread only").
not `RESET_COMMAND_BUFFER` | the header: "not RESET_COMMAND_BUFFER, because ResetFramePools resets a pool whole". The test "The pools are reset whole" resets one buffer on its own and expects exactly 1 validation error, `VUID-vkResetCommandBuffer-commandBuffer-00046`; from a resettable pool there is none (the maintainer's run, layer 1.4.357 on lavapipe: "0 validation errors for a buffer reset alone; 1 expected", renders/mutations_kept/create_pools_left_resettable.txt). Pools left resettable are caught (renders/mutations.out, "create: pools left resettable").
each pool for `queueFamily` | the header: "Each pool is for queueFamily"; a buffer must come from a pool made for the family of the queue it is submitted to (`VUID-vkQueueSubmit2-commandBuffer-03878`). Every test passes the graphics queue's family, which is family 0, the course's GPU's only one ([Lesson 59](lesson:59#step-1), Step 1), and family 0 is also a pool description's default, so pools that ignore the argument pass every test (renders/mutations.out, "create: family ignored (passes)"): checked only by reading it.
`TRANSIENT` | the header: "TRANSIENT, as buffers recorded each frame are". Vulkan gives no way to read a pool's flags back, and nothing reports a pool made without it, so pools made without it pass every test (renders/mutations.out, "create: not transient (passes)"): checked only by reading it.
the first failure is returned at once, and no pool is made after it | the header: "The first failure is returned, and no pool is made after it". No test makes a pool fail to be made, so a failure skipped passes every test (renders/mutations.out, "create: a failure skipped (passes)"): checked only by reading it.

@checks "The pools are reset whole" needs the validation layer: without it nothing reports the reset, and the test is reported as skipped.

@hint
`CommandPoolBuilder` (Lesson 59, Step 14) chains `SetQueueFamily`, `SetTransient` and `SetResettable`, and its `Build`
returns a `Result<CommandPool>`. A `CommandPool` cannot be copied, only moved: put it into the vector with
`std::move(result).Value()` (Lesson 10, Step 13). `reserve` the vector's room first.

@pseudo
pools = empty vector, room for set.Count()
for i from 0 to set.Count() - 1:          (IndexFor's order)
    pool = CommandPoolBuilder()
               .SetQueueFamily(queueFamily)
               .SetTransient(true)
               .SetResettable(false)
               .Build(device)
    on failure: return its error
    move the pool to the end of pools
return pools

@mine

@seen Three things here no test can see. `SetTransient(true)`: Vulkan gives no way to read a pool's flags back, and
nothing reports a pool made without it. `queueFamily`: every test passes the graphics queue's family, which is
family 0, the course's GPU's only one (Lesson 59, Step 1), and family 0 is also `CommandPoolDesc`'s default, so pools
that ignore the argument pass too. And a failed build skipped instead of returned: no test makes a pool fail to be
made. All three are still what the header asks for. The three GPU tests that index more than one pool first require
`set.Count()` of them, so a set of the wrong size fails there, with the counts, instead of reading past the vector's
end.

## Step 10 · A frame's pools, reset {quick} `Core::Result<void> ResetFramePools(std::vector<CommandPool>& pools, const CommandPoolSet& set, uint32_t frame);`

@job
Once a frame's fence has signalled, reset that frame slot's pools, one for each thread, so every buffer from them is
initial again and can be begun. The other slot's pools are left alone: their frame may still be running. `frame` is
the frame's number, not its slot. A vector whose size is not the set's `Count()` is refused, before anything is reset:
it was made for another set. Otherwise the first reset that fails is returned at once, and the pools after it are not
reset.

@idea
1. **First: were these pools made for this set?** `IndexFor` knows only the set; it cannot know whether the vector it
   indexes is the one `CreateCommandPools` (Step 9) made for it. A vector of another size would be indexed past its
   end, or the wrong frame's pools would be reset. So the size is compared with `Count()` before anything is reset, and
   a refused call changes nothing. The refusal is an `Error` with the code `InvalidArgument`
   ([Lesson 10](lesson:10)), returned as the function's result.
2. **One row of the grid.** One frame slot is one row of Step 2's grid: the pool of every thread for that slot. A loop
   over the threads, 0 up to `Threads()`, walks the row; `IndexFor(thread, frame)` names each pool, and it turns a frame
   number into its slot itself (the same `%` as `FrameRing::SlotFor`, [Lesson 37](lesson:37#step-8), Step 8), so the
   frame is passed as it was given.
3. **Each pool reset whole.** `CommandPool::Reset` ([Lesson 15](lesson:15#step-13), Step 13) resets the pool with
   `vkResetCommandPool`, which returns every buffer it gave out to initial (Step 3), and gives back a `Result<void>`:
   success, or the error. The first error is returned at once; the pools after it are not reset.
4. **Called at the right time, by the caller.** A pool with a pending buffer must not be reset
   (`VUID-vkResetCommandPool-commandPool-00040`, Step 3), so this is called once that frame's fence has signalled, and
   before its threads record. The function cannot see a fence: the header names this as the caller's duty.

@plan
1. In `ResetFramePools`: if the vector's size is not the set's `Count()`, return an `Error` with
   `ErrorCode::InvalidArgument` and a text that gives both counts.
2. For each thread from `0u` up to the set's `Threads()`: take the pool at the set's `IndexFor()` of that thread and
   the frame given, and `Reset()` it.
3. If a reset failed, return its result.
4. After the loop, return success.

@rules
`pools.size()` not `set.Count()` is `InvalidArgument`, with no pool reset | the header: "pools.size() other than set.Count() is InvalidArgument, and no pool is reset: the pools were made for another set". The test gives the 4 pools of a `CommandPoolSet{2, 2}` with a `CommandPoolSet{1, 2}` and requires a failure whose code is `InvalidArgument`; the text is not checked; mine, as my code builds it for that call (no run prints it), is "4 pools for a set of 2: they were made for another set". No check at all is caught (renders/mutations.out, "reset: no size check"). That nothing is reset before the refusal is checked only by reading it.
one reset for each thread below `set.Threads()`: the pool at `set.IndexFor(thread, frame)`, the frame as given | the header: "the pool IndexFor(thread, frame) of every thread is reset". The test resets frame 2 of a `CommandPoolSet{2, 2}` (slot 0) and then begins both threads' slot 0 buffers again. A buffer from a pool without `RESET_COMMAND_BUFFER` must be initial to be begun (`VUID-vkBeginCommandBuffer-commandBuffer-00050`). Only thread 0's pool reset, and no pool reset, are each caught: in each run, layer 1.4.357 reported 00050 for the begin of a buffer whose pool was not reset, the tests' messenger (it returns `VK_TRUE`) stopped the begin, which returned `VK_ERROR_VALIDATION_FAILED`, and the test stopped there (renders/mutations.out, "reset: thread 0 only", "reset: nothing reset"; the two runs' output is renders/mutations_kept/reset_thread_0_only.txt and reset_nothing_reset.txt).
only this slot's pools | the header: "Resets the pools of one frame slot"; Step 2: the other slot may be in flight, its pools holding pending buffers. In the test, frame 1's buffers are run again after the reset and must still write 12 and 13. Reset too, they would be initial, and an initial buffer cannot be submitted (`VUID-vkQueueSubmit2-commandBuffer-03874`: "pending or executable state"). Both slots reset is caught (renders/mutations.out, "reset: both frames reset"): in that run, layer 1.4.357 reported 03874 for both of frame 1's buffers ("is unrecorded and contains no commands"), the tests' messenger stopped the submit, which returned `VK_ERROR_VALIDATION_FAILED`, and the test stopped there (renders/mutations_kept/reset_both_frames_reset.txt).
each with `CommandPool::Reset`; the first failure is returned, and the pools after it are not reset | the header's words. No test makes a reset fail, so a failure skipped passes every test (renders/mutations.out, "reset: a failure skipped (passes)"): checked only by reading it.

@checks This test needs the validation layer: without it nothing would report a begin without a reset, and the test is reported as skipped.

@hint
`Error(ErrorCode::InvalidArgument, text)` makes the refusal, with `std::to_string` for the two counts.
`set.Threads()` is how many threads; `CommandPool::Reset()` returns a `Result<void>` you can return as it is when it
failed. `return {};` is success.

@pseudo
if pools.size() != set.Count():
    return Error(InvalidArgument,
        "N pools for a set of M: they were made for another set")
for every thread below set.Threads():
    reset = pools[set.IndexFor(thread, frame)].Reset()
    on failure: return it
return success

@mine

@seen The size check is tested with four pools made for a `CommandPoolSet{2, 2}`, given with a `CommandPoolSet{1, 2}`.
Every index that set names is inside the four, so a `ResetFramePools` without the check resets a pool and fails the
test; it does not read past the vector and crash the run.

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 60)
TestEngine.bat 60
REM this lesson and every one before it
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
CreateCommandPools makes a pool for each thread and frame, and each hands out buffers | Count() pools
The pools are reset whole, never a buffer alone | no `RESET_COMMAND_BUFFER`
Two threads record at once into their own pools, and their buffers run together | Step 1, done right
ResetFramePools resets one frame's pools, and leaves the other frame's | one row

**Done when** all 14 pass, and `TestEngine.bat 60 upto` passes too. Four need a GPU; on a machine without one they are
skipped, and say so. Two of them are skipped when the validation layer is not installed: they see what they check
through the layer's reports.

The maintainer's `renders/mutations.py` makes 16 small changes to the reference's code for this lesson, at least one
for each rule of Steps 8 to 10; `renders/mutations.out` shows which tests fail for each (its counts are of 18: the 4
tests of TestCraft are linked in with this lesson's 14), and `renders/mutations_kept/` holds each run's whole output.
11 were caught by a test that failed, and none crashed the run. The five not caught are the five the rules say no test
can see: a pair breaking both rules given two messages (Step 8); pools made without `TRANSIENT`, made for family 0
whatever `queueFamily` says, and a failure to make one skipped (Step 9); and a failed reset skipped (Step 10).

@box At work
One common shape for recording on many threads is a job system: the frame is split into jobs, and each job records
into a buffer from its own thread's pool for that frame. A plan check like this one, run in debug builds, catches a job
handed to the wrong thread before it races. The validation layer's thread checks catch the race itself, but only when
the threads happen to overlap while it is on: Step 1's count changed from run to run.
@end

# Where this shows up next

- [Lesson 61](lesson:61) records parts of one frame on several threads into secondary command buffers, each from its
  thread's own pool, and runs them from one primary buffer.
