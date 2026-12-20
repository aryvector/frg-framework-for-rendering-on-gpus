lesson: 72
title: Testing: stress and hazards
emoji: 🧨
kind: Testing
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then four steps of tests, each judged.
shape: 4

# Warm-up

One fixit from Lesson 71, about ten minutes. A colleague's race detector says the subject has a race, and the
subject has its barrier. Before you open a hint, say which of the detector's reads nothing orders before a write.

@fixit 71a

# Before you start

@outcome
Tests with many counts, many runs and the validation layer: every count around a group's edge and many runs of one
object. And the layer's synchronization checks (they report two reads or writes that nothing orders), once and with
the work recorded twice in one command buffer. You write four tests of `PrefixSum`, a small piece of GPU code given to
you that works out running totals in two compute passes. First, measured on the course's GPU: what six planted bugs do
to the sums, run after run, and what the layer says about each. Then the judge runs your tests on the correct code,
with the validation layer and without it, and on eleven planted bugs.

**Time:** about two hours. Ten minutes of warm-up, thirty of reading with measurements, then four steps of tests, each
judged.

@figure route

@labels

# Part 1 · The problem

## Step 1 · The subject: running totals in two passes {background}

**What it is for.** A running total, the inclusive prefix sum of [Lesson 58](lesson:58#step-4), Step 4, replaces each
value with the sum of it and every value before it:

| Values | 3 | 1 | 4 |
|---|---|---|---|
| Running totals | 3 | 4 | 8 |

A GPU uses it to find where each of many results goes in one array: at the sum of the counts before it.

**Where it sits.** `PrefixSum` works it out in two compute passes, because no group of one dispatch can wait for
another ([Lesson 58](lesson:58#step-6), Step 6). Pass 1: each group of 64 values works out its own running totals in
shared memory (memory one group's invocations share, [Lesson 57](lesson:57#step-1), Step 1). It writes them to the
output, and the group's total to a small buffer, `totals`. Pass 2: each group adds the totals of the groups before
it.

@figure passes

**One count, by numbers.** 130 values, each 1, are three groups: 64, 64 and 2 values. Pass 1 gives each group its own
running totals, 1 to 64, 1 to 64, and 1, 2, and writes each group's total, 64, 64 and 2, to the buffer `totals`. Pass
2 adds 0 to group 0, 64 to group 1 and 128 to group 2. The sum at place 64, the first of group 1, is 1 + 64 = 65;
the last, at 129, is 2 + 128 = 130.

The sums are 32-bit unsigned numbers that wrap past 2^32 - 1, as `uint32_t` does on the CPU. So the right answer is
exact and quick to work out on the CPU, and a test can check every sum.

Between the passes sits a barrier ([Lesson 26](lesson:26#step-2), Step 2), a command between two others that makes the
second wait for the first. It says which stages must finish, whose writes are made visible, and which stages wait.
Read `subject\PrefixSum.hpp`: it says which barriers `Record` puts between the passes and after them, and that it can
be recorded more than once into one command buffer.

## Step 2 · Measured: each bug, fifty runs {background}

A program, `renders/measure72.cpp`, records the same two passes, from the same GLSL and with the same barriers, in
plain Vulkan. It sums the same 1000 values, each from 0 to 999, 50 times in one new device, and checks every run
against the sums worked out on the CPU. It ran with the validation layer 1.4.357 on lavapipe (Lesson 02: Vulkan run on
the CPU), with the layer's synchronization checks on, except where a line says "without the layer". Those checks
are synchronization validation, the part of the layer that Lesson 26 turns on: it tracks every read and write and
reports a **hazard** where nothing orders two of them. The program's messenger returns `VK_FALSE`, so a call the
layer reports still reaches the driver, and the sums show what the driver did with it. It also turns off the layer's
limit on how often one message is repeated, so every error is counted. The correct code, then bugs 01 to 05:

@terminal renders/make.out 1-32

Three kinds of result:

- Bugs 03 and 05 are wrong in every run. Bug 03 leaves out one [[barrier]] of the scan in shared memory, the one
  between a step's reads and its writes. Its first wrong sum is at 8, the first value of the second subgroup of 8
  ([Lesson 57](lesson:57#step-4), Step 4: lavapipe runs a group as subgroups of 8). Bug 05 rounds the count of groups
  down: 1000 values are 15 full groups and 40, and the 40 are never summed.
- Bug 04 is right once, then wrong. Its pass 1 adds each group's total to what the buffer of totals held, rather than
  writing over it. The buffer starts at 0, so the first run is right; the second adds its totals to the first run's.
- Bugs 01 and 02 are right in every run, with the layer and without it. Only the layer saw them.

## Step 3 · A hazard, and why the sums are right anyway {background}

Pass 2 reads the totals and the sums that pass 1 wrote, so `PrefixSum` records a barrier from the compute stage's
writes to the compute stage's reads and writes between them. Bug 01 records none. Bug 02 records one that makes the
fragment shader stage wait, and no dispatch runs in that stage.

For both bugs the layer reported `SYNC-HAZARD-READ-AFTER-WRITE` on `totals` and `SYNC-HAZARD-WRITE-AFTER-WRITE` on
`out`: 100 errors in 50 runs, each at pass 2's `vkCmdDispatch`, while the command buffer was being recorded. The
program names its buffers and its two pipelines, so each message names them. Bug 01's message for `totals`, whole
(`renders/words.out`):

@terminal renders/words.out 1-4

A read by a compute shader, after a write by a compute shader, with no barrier that covers it. Bug 02's message for
`totals`:

@terminal renders/words.out 9-12

A barrier was there, and it made the write visible to the fragment stage only.

@figure hazard

And the sums were right, 50 runs of 50. What fits is that lavapipe ran pass 1 to its end before it began pass 2. The
specification does not promise that: "The order of execution of commands with respect to the host and other commands
on the device has few implicit guarantees, and needs to be explicitly specified" (Vulkan-Docs 1.4.357, the chapter
"Synchronization and Cache Control"). A GPU that starts pass 2 while pass 1 is still writing may read totals that are
not there yet, in some runs and not others. The layer checks the barriers against what the specification allows, not
against what this GPU happens to do: that is why a test asks it.

@details Deeper: what the layer does not see
Three earlier lessons measured it. [Lesson 26](lesson:26#step-6), Step 6: a missing barrier before the CPU reads.
[Lesson 68](lesson:68#step-3), Step 3: layer 1.4.357 sees no hazard in a shader's reads and writes unless the setting
`syncval_shader_accesses_heuristic` is on, which the tests' kit and `renders/measure72.cpp` turn on.
[Lesson 70](lesson:70#step-3), Step 3: the next frame's write that waits for nothing.
@end

## Step 4 · Measured: recorded twice in one command buffer {background}

`PrefixSum` promises it can be recorded more than once into one command buffer. Then the second recording's pass 1
writes the sums and the totals again, after the first recording's pass 2 read the totals and wrote the sums. Only the
barrier at the end of a recording orders the two. Bug 06's barrier there is to the host only:

@terminal renders/make.out 33-43

Once a submission, the layer reported nothing on bug 06, and it needs nothing more there, because each run is waited
for before the next is submitted. Recorded twice, the layer reported `SYNC-HAZARD-WRITE-AFTER-WRITE` on
`out`, which the first pass 2 wrote, and `SYNC-HAZARD-WRITE-AFTER-READ` on `totals`, which the first pass 2 read, each
at the second pass 1's `vkCmdDispatch`. Its message for `totals`:

@terminal renders/words.out 21-25

The one barrier between them held back only the host, not the second pass 1. The sums were right again, on this GPU,
with the reported calls let through.

@figure twice

## Step 5 · What one plain test misses {background}

The judge runs every test in two worlds: this GPU as it is, and this GPU with the validation layer hidden. One plain
test: a new `PrefixSum`, one run of 1000 random values, every sum checked, the synchronization checks off; the other
three tests empty. Judged (`renders/narrow-MyTests.cpp`; the script that judged it is not in your copy):

@terminal renders/narrow.out 9-43

It finds the two bugs that are wrong in every run: 03, whose first wrong sum is at 8, and 05, because 1000 is not a
multiple of 64. It misses the other nine. Bug 04 needs a second run of the same object. Bugs 01 and 02 need the layer,
and bug 06 the layer and two recordings in one command buffer. Bugs 07 to 11 are the five Step 6 describes. And two of
the empty tests are 2 problems on the correct code: without the layer they pass, where a test that asks the layer must
say it was skipped.

## Step 6 · Four kinds of stress {background}

The four tests of this lesson, and what each is there to catch:

- Every count from 1 to 193, then 4096, each on a new `PrefixSum`: the counts around a group's edge, 63, 64 and 65,
  128 and 129, and the capacity, 64 full groups.
- One `PrefixSum`, 100 runs, two lists of values in turn: whatever a run leaves behind for the next, and a race that
  shows in some runs and not others. [Lesson 71](lesson:71#step-1)'s detector ran 200 trials in each group for the
  same reason.
- The layer's synchronization checks on, one run: the barriers between the passes.
- The layer on, the work recorded twice in one command buffer: the barrier at the end, which one recording never needs.

Five more planted bugs break what one run with the right count does not touch, each the promise of one test (their
code is in `planted\`, to read after the judge has named them). Bug 07 keeps the larger of the old and the new value
at each place of the input. Bugs 08 and 09 break what `Run` promises for 4097 values and for none, bugs 10 and 11 what
`Record` promises for a count of 0 and of 1001: a refusal.

Which test fails on which bug, every test of this lesson's answer run on every bug, each in a process of its own as the
judge runs them, with the layer there (`renders/matrix.out`):

@figure matrix

Bugs 03 and 05 fail every test, because every test checks the sums. Bugs 07 to 11 fail one test each, the one that
checks what they break. The judge names only the first test that catches a bug; this table has every test that fails
on each.

# Part 2 · Where the code goes

## Step 7 · Your file, and the judge as shipped {background}

Everything is in `testing\72-stress-and-hazards\`:

| File | What it is |
|---|---|
| `subject\PrefixSum.hpp` | `PrefixSum` and what it promises: your tests check those promises. Read it |
| `subject\PrefixSum.cpp`, `PrefixSumSpirv.hpp` | the code and its two shaders, with each shader's GLSL above it. Given; you do not change them |
| `MyTests.cpp` | yours: four tests, each with its title, why it matters, a hint, and an empty body |
| `judge.txt`, `planted\` | two worlds and eleven bugs. Read them after the judge has named them |

Keep the titles and the suite `TEST_SUITE("L72")`: the judge runs that suite and finds the tests by their titles.
Every test here is a GPU test, with the frame of [Lesson 52](lesson:52#step-7), Step 7. `FRG_REQUIRE_GPU()` skips the
test where there is no GPU at all. A `FRG::Test::ValidationWatch` counts the validation errors from where it is made,
and `FRG_CHECK_NO_VALIDATION_ERRORS` fails the test if there were any. `FRG::Test::MakeKit()` gives a kit, your device,
allocator and command pool, held by a `std::unique_ptr`, in a block of its own for the reason [Lesson
52](lesson:52#step-7), Step 7 gives:

```
FRG_TEST("title", "why", "hint")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        // the test's work, with *kit
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
```

Inside, `CHECK_MESSAGE(condition, message)` records a failure with its message and goes on; `REQUIRE_MESSAGE` ends the
test where it fails. `PrefixSum` calls your framework, so the judge runs only once `TestEngine.bat 69` has passed. As
shipped, every test is empty. From the course folder:

```
JudgeTests.bat 72
```

@terminal sim/step-0.txt 7-39

With the layer, nothing to object to on the correct code. Without it, the two tests that should ask the layer pass
where they should say they were skipped: 2 problems. And no bug is caught.

# Part 3 · Write the tests

## Step 8 · Every count, each on its own {think sim=8}

"The sums are right for every count up to 193, and at the capacity" sweeps the counts. `PrefixSum::Create` takes the
kit and a capacity and returns a `Result` holding a `PrefixSum`, or an error; `Run` takes the values and returns a
`Result` holding their sums:

```
Result<PrefixSum> prefix = PrefixSum::Create(*kit, 4096u);      // prefix: a PrefixSum for up to 4096 values
std::vector<uint32_t> values = {3u, 1u, 4u};
Result<std::vector<uint32_t>> got = prefix->Run(values);        // got: 3, 4, 8
std::vector<uint32_t> big = {4294967295u, 2u};
Result<std::vector<uint32_t>> wrapped = prefix->Run(big);       // wrapped: 4294967295, 1
Result<std::vector<uint32_t>> none = prefix->Run({});           // none: a success, holding no sums
std::vector<uint32_t> tooMany(4097u, 1u);
Result<std::vector<uint32_t>> refused = prefix->Run(tooMany);   // refused: an error, InvalidArgument
```

**The contract.** For every count from 1 to 193 and 4096, each on a new `PrefixSum` of capacity 4096, the test fails
unless every sum of random 32-bit values equals its running total worked out in `uint32_t`. It fails once, with how
many counts were wrong and the first by its count. Then one more `PrefixSum` of 4096 must refuse 4097 values with
`InvalidArgument`, and give a success holding no sums for no values.

Further cases, random values, each count on a new `PrefixSum`:

| Version | 8 values | 9 values | 64 values | 65 values |
|---|---|---|---|---|
| correct | right | right | right | right |
| bug 03, the scan's [[barrier]] left out | right | the first wrong sum at 8 | the first wrong at 8 | the first wrong at 8 |
| bug 05, the groups rounded down | all 0 | all 0 | right | the sum at 64 is 0 |

At the ends: bug 08 gives a success holding 4096 sums for 4097 values, and bug 09 gives an error, `InvalidArgument`,
for no values.

@byhand
Q: The test sweeps only 64, 128, 192 and 4096. Which of bugs 03 and 05 still fails it?
A: Bug 03 only. Bug 05 drops the last, part-filled group, and a multiple of 64 has none: its sums at those four counts are right. Run here, this lesson's test on bug 05 said "190 of 194 counts summed wrong" (`renders/matrix-kept/05.out`): the four that pass are these four.
Q: The sweep from 1 to 8 only. Which of the two does it catch?
A: Bug 05 only: its sums for 1 to 8 values are all 0. Bug 03's first wrong sum is at place 8, which only a count of 9 or more has; on bug 03 this lesson's test said "the first, 9 values: at 8" (`renders/matrix-kept/03.out`).
Q: All the counts run on one `PrefixSum`, made once. What does a wrong count then no longer tell you?
A: Whether that count is wrong, or an earlier run left something behind. On bug 04, a run of 65 values after a run of 64 on the same object is wrong at 64; on a new object it is right. Step 9's test asks the second question.
Q: The test reads `refused.GetError().Code()` without first checking that `refused` is an error. On which bug is that wrong?
A: Bug 08. Its `Run` of 4097 values returns a success, and reading the error of a `Result` that holds a value is a bug ([Lesson 10](lesson:10)). Check `!refused` first, in the same condition.

**Also required.**

- `FRG_REQUIRE_GPU()` first, and no other skip: `judge.txt` names only Steps 10 and 11's tests as needing something, and
  any other test that skips on a device is a problem for the judge.
- A `Create` or a `Run` that fails stops the test (`REQUIRE_MESSAGE`, with the error's detail): there are no sums to
  read. No planted bug makes one of the sweep's fail: checked only by reading.
- Where two lists of sums differ in size, say so before comparing them place by place: reading past the end of a
  `std::vector` is undefined. No planted bug returns a list of the wrong length: checked only by reading.
- The count 4096: no planted bug is wrong only there, so it is checked only by reading.

**Write** the test in `MyTests.cpp`. Steps 9 to 11 check sums too: write what they share above the suite. One trap
the compiler shows you: doctest refuses `CHECK_MESSAGE(a && b, ...)`, and MSVC 19.51 stops with
`error C2338: static assertion failed: 'Expression Too Complex Please Rewrite As Binary Comparison!'`.
In parentheses, `CHECK_MESSAGE((a && b), ...)` compiles.

@details Need a reminder? Random numbers that repeat, and messages built with <<
`std::mt19937 random(7u);` (header `<random>`) makes a generator from the seed 7; each `random()` gives its next 32-bit
number, the same sequence for that seed with every compiler. `std::ostringstream` (header `<sstream>`) builds a string
with `<<`, as `std::cout` prints one; `.str()` gives it.
@end

@nudge
All four tests make random values and compare the sums with the right ones. Which small functions, above the suite
in an unnamed namespace, would they all use?

@nudge
194 failed checks say less than one. What do you count in the loop, what do you keep, and what does the one check
after the loop say?

@nudge
Why must the 194 runs each have a `PrefixSum` of their own, when one would be quicker?

@mine

@seen The 2 problems the judge still counts on the correct code are Steps 10 and 11's empty tests, passing in the
world without the validation layer.

## Step 9 · One PrefixSum, many runs {quick sim=9}

"One PrefixSum, run 100 times, is right every time" keeps one object. The header says a `PrefixSum`'s three buffers are
made when it is, filled with 0, and used again by every run, so whatever one run leaves in them meets the next:

```
Result<PrefixSum> prefix = PrefixSum::Create(*kit, 1000u);      // one PrefixSum, kept for every run
std::vector<uint32_t> twos(65u, 2u), ones(65u, 1u);
Result<std::vector<uint32_t>> first = prefix->Run(twos);        // first: 2, 4, 6 ... 130
Result<std::vector<uint32_t>> second = prefix->Run(ones);       // second: 1, 2, 3 ... 65: nothing of the first left
```

**The contract.** One `PrefixSum` of capacity 1000, made once, runs 100 times on two lists of 1000 random values in
turn; the test fails unless every run's sums are right. It fails once, with how many runs were wrong and the first by
its number.

Further cases, the same calls:

| Version | `first` | `second` | `second`, had `first` been a run of `ones` too |
|---|---|---|---|
| bug 04, totals added to the old ones | right | the sum at 64 is 193, for 65 | the sum at 64 is 129, for 65 |
| bug 07, the input keeps the larger value | right | 2, 4, 6 ... 130: the twos kept | right |

A new `PrefixSum` for each run sees only the first column, and catches neither. With one list in every run, bug 07
goes through: the larger value is always the list's own. Run here on bug 04 and on bug 07, this lesson's test said
"99 of 100 runs summed wrong; the first, run 2" (`renders/matrix-kept/04.out`, `07.out`).

**Also required.** Each `Run` that fails stops the test, naming the run (no planted bug makes one fail: checked only
by reading). A hundred runs give a race a hundred chances; no planted bug needs more than two, so the hundred is
checked only by reading.

**Write** the test.

@mine

@seen The 2 problems are still Steps 10 and 11's empty tests, passing in the world without the validation layer.

## Step 10 · Ask the layer {quick sim=10}

"With synchronization validation, one run reports no hazard" asks the only witness of bugs 01 and 02.
`FRG::Test::MakeKit` takes three things: a change to the device (`{}`, none), device addresses (`false`, not needed),
and synchronization validation, off unless asked for. `FRG::Test::ValidationLayerAvailable()` says whether the loader
lists `VK_LAYER_KHRONOS_validation`:

```
bool layer = FRG::Test::ValidationLayerAvailable();             // layer: true here: the Vulkan SDK installs it
auto watched = FRG::Test::MakeKit({}, false, true);             // watched: a kit whose layer checks every barrier too
Result<PrefixSum> prefix = PrefixSum::Create(*watched, 1000u);
std::vector<uint32_t> values(1000u, 1u);
Result<std::vector<uint32_t>> got = prefix->Run(values);        // got: 1, 2, 3 ... 1000; no validation error
```

**The contract.** Where the layer is installed, one run of 1000 random values on a kit with synchronization validation
must give the right sums and no validation error. Where it is not, the test is
recorded as skipped, with its reason ([Lesson 52](lesson:52#step-1), Step 1: `FRG_REQUIRE_GPU_SUPPORT`).

Further cases, the same calls, under the tests' messenger, which stops every call the layer reports:

| Version | `got` | Validation errors |
|---|---|---|
| bug 01, no barrier between the passes | 1 to 64, then each group starts again from 1 | 2 |
| bug 02, the barrier at the fragment stage | the same as bug 01 | 2 |
| bug 01, on `MakeKit()` with no synchronization validation | 1, 2, 3 ... 1000 | 0 |

The call the layer reported is pass 2's `vkCmdDispatch`; the tests' messenger stopped it, so each group kept pass 1's
own totals. With the reported calls let through, every sum was right (Step 2).

**Also required.** `FRG_REQUIRE_GPU()`, then `FRG_REQUIRE_GPU_SUPPORT` on `FRG::Test::ValidationLayerAvailable()`
with a reason, before the watch and the kit. In the judge's world without the layer this test must skip; a pass there
is the problem "passed where there is nothing for it to check". The reason's words are checked only by reading.

**Write** the test.

@mine

@seen The 1 problem the judge still counts on the correct code is Step 11's empty test, passing in the world without
the validation layer.

## Step 11 · Recorded twice {think sim=11}

"Recorded twice in one command buffer, no hazard and the sums right" tests the promise of Step 4. `Run` makes a command
buffer of its own for each call, so two recordings in one need its parts:

- `Write` copies the values into the input buffer.
- `Record` records both passes and their barriers and returns a `Result<void>`.
- `Read` gives the sums once the submission's fence has signalled.

`FRG::Test::Run` ([Lesson 54](lesson:54#step-11), Step 11) hands a function of yours a command buffer, then submits it
and waits for its fence:

```
Result<PrefixSum> prefix = PrefixSum::Create(*kit, 1000u);
std::vector<uint32_t> values = {3u, 1u, 4u};
prefix->Write(values);                                          // the input buffer starts 3, 1, 4
FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
    Result<void> once = prefix->Record(cb, 3u);                 // once: a success
    Result<void> again = prefix->Record(cb, 3u);                // again: a success, recorded after the first
});                                                             // submitted, and its fence waited for
std::vector<uint32_t> sums = prefix->Read(3u);                  // sums: 3, 4, 8
FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
    Result<void> zero = prefix->Record(cb, 0u);                 // zero: an error, InvalidArgument
    Result<void> above = prefix->Record(cb, 1001u);             // above: an error, InvalidArgument
});
```

**The contract.** On a kit with synchronization validation, skipped as in Step 10 where the layer is not installed:
1000 random values written once, `Record` twice into one command buffer, one submission. The test fails unless both
recordings succeed, the sums read after it are right, and no validation error is reported. Then `Record` of a count of
0, and of 1001 on a capacity of 1000, must each give `InvalidArgument`.

Further cases, 1000 values of 1 and a count of 1000, under the tests' messenger:

| Version | Once a submission (`Run`, twice) | Twice in one command buffer |
|---|---|---|
| correct | 1, 2, 3 ... 1000; 0 errors | 1, 2, 3 ... 1000; 0 errors |
| bug 06, the last barrier to the host only | 1, 2, 3 ... 1000; 0 errors | 2 errors; the sum at 64 is 129, for 65 |

Bug 06's 2 errors are at the second pass 1's dispatch, which the messenger stopped; the second pass 2 then added the
totals before each group a second time. Bug 10 returns a success for a count of 0, and bug 11 for 1001.

@byhand
Q: Why `Write`, `Record` and `Read`, and not `Run` twice?
A: Two `Run`s are two submissions, each waited for before the next: the table's first column, where bug 06 is right with no error.
Q: What if the two refusals were asked of `VK_NULL_HANDLE`, not of a command buffer that is recording?
A: The correct code still refuses both: it checks the count before its first command, and run here, `Record(VK_NULL_HANDLE, 0u)` and `Record(VK_NULL_HANDLE, 1001u)` each gave `InvalidArgument`. Bug 10 goes on to record into the null handle, starting with `vkCmdBindDescriptorSets` (checked only by reading `planted\10.cpp`); the Deeper box below has what that call does, run.
Q: Bug 04 adds each group's total to what the buffer of totals held. Does this test catch it too?
A: Yes: the second recording adds its totals to the first's, and the sums are wrong from 64 on (`renders/matrix-kept/04.out`). The judge names Step 9's test for bug 04, the first in your file that fails.

@details Deeper: a null command buffer, run
A program that calls `vkCmdBindDescriptorSets` with `VK_NULL_HANDLE` as its command buffer was run here
(`renders/nullcb.out`). The Vulkan loader 1.4.357 wrote, after its prefix `[Vulkan Loader] ERROR:`, the message
`vkCmdBindDescriptorSets: Invalid commandBuffer [VUID-vkCmdBindDescriptorSets-commandBuffer-parameter]`, and the
program ended in that call, with exit code 3221226505 (0xC0000409, the exit code of a fast fail). The judge counts only
a test that fails, not one that crashes, as catching a bug: checked only by reading `tools\judge\Judge.cpp`.
@end

**Also required.** Each `Record` of 1000 must succeed (`REQUIRE_MESSAGE`): a `Record` that failed recorded nothing,
and the run would check nothing. No planted bug makes one fail: checked only by reading.

**Write** the test.

@nudge
`FRG::Test::Run` takes a function of one `VkCommandBuffer`. Where do the two `Record` calls go, and what must the
function be able to reach?

@nudge
After the first `FRG::Test::Run` returns, which of `PrefixSum`'s functions gives the sums, and how many?

@mine

@seen

# Run the judge

## Step 12 · Run the judge {quick}

```
JudgeTests.bat 72
```

@tests
The sums are right for every count up to 193, and at the capacity | the counts and the refusals; bugs 03, 05, 08, 09
One PrefixSum, run 100 times, is right every time | many runs; bugs 04, 07
With synchronization validation, one run reports no hazard | the layer; bugs 01, 02
Recorded twice in one command buffer, no hazard and the sums right | twice, and the refusals; bugs 06, 10, 11

The bugs in the last column are those the judge names each test for: the first test in your file that fails on them.
Step 6's table has every test each bug fails.

**Done when** the judge says PASS. That a GPU which overlaps the passes gets the sums of bugs 01, 02 and 06 wrong was
not measured: lavapipe is the only GPU here.

@box At work
Stress tests in real code have these four shapes:

- many runs of one object, to catch state carried between runs;
- inputs at the edges of every size the code divides by;
- the validation layer with its synchronization checks, in the test suite and not only on a developer's machine;
- the work recorded the ways the code promises it can be, back to back and twice over.

Here three of them each caught bugs no other test did: the edge counts bugs 08 and 09,
many runs bug 07, two recordings in one command buffer bugs 06, 10 and 11 (`renders/matrix.out`).
@end

# Where this shows up next

- [Lesson 73](lesson:73) is an engine lesson again: sparse resources, in the framework's GpuMemory module.
