lesson: 72
title: Testing: stress and hazards
emoji: 🧨
kind: Testing
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then four steps of tests, each judged.

# Warm-up

One fixit from Lesson 71, about ten minutes. A colleague's race detector says the subject has a race, and the
subject has its barrier. Before you open a hint, say which of the detector's reads nothing orders before a write.

@fixit 71a

# Before you start

@outcome
Tests that push on what a single run cannot show: the same work run many times on one object, the counts around a
group's edge, and the validation layer's synchronization checks, once and with the work recorded twice in one command
buffer. In this lesson you write four tests of `PrefixSum`, a small piece of GPU code given to you that works out
running totals in two compute passes. Measured first, on the course's GPU: what six planted bugs do to the sums, run
after run, and what the layer says about each; then what one plain test lets through. Then the judge runs your tests
on the correct code, with the validation layer and without it, and on eleven planted bugs.

**Time:** about two hours: ten minutes of warm-up, thirty of reading with measurements, then four steps of tests, each
judged.

@figure route

@labels

# Part 1 · The problem

## Step 1 · The subject: running totals in two passes {background}

`PrefixSum` takes a list of numbers and gives, at each place, the sum of every value up to and including it: for 3, 1,
4, it gives 3, 4, 8. The GPU does it in two passes. Pass 1: each group of 64 works out its own running totals in shared
memory, writes them, and writes its group's total to a small buffer, one total a group. Pass 2: each group adds the
totals of the groups before it.

@figure passes

The sums are 32-bit unsigned numbers, and wrap past 2^32 - 1, as `uint32_t` does on the CPU. That makes the right
answer exact and easy to work out on the CPU, so a test can check every sum. Read `subject/PrefixSum.hpp`: it says
which barriers `Record` puts between the passes and after them, and that it can be recorded more than once into one
command buffer.

## Step 2 · Measured: each bug, fifty runs {background}

The same 1000 values, each from 0 to 999, summed 50 times in one new device, with the validation layer's
synchronization checks on except where a line says "without the layer", each run checked against the sums worked out
on the CPU (`renders/measure72.cpp`, run by `renders/make.sh`; what it printed is in `renders/make.out`, and the
layer's words in `renders/words.out`). Measured with validation layer 1.4.357 on lavapipe (its device name is
llvmpipe: a software GPU, which runs on the CPU; Vulkan 1.4.318).

This program is not `PrefixSum` itself, and it differs from the tests in three ways:

- It records the same two passes, from the same GLSL, with the same barriers, but in plain Vulkan, and on values from
  0 to 999, where the tests use full 32-bit values.
- Its messenger returns `VK_FALSE`: a call the layer reports goes on to the driver, so that the sums show what the
  driver did with it. The tests' messenger returns `VK_TRUE`, which stops such a call in the layer (Step 3 says what
  that changes).
- It turns off the layer's limit of 10 reports for one kind of message, so that every error is counted.

The correct code, then bugs 01 to 05:

@terminal renders/make.out 1-32

Three kinds of result. Bugs 03 and 05 are wrong in every run: any test that checks the sums finds them, if it gives
them the counts they need. Bug 03 leaves out one [[barrier]] of the scan, the one between a step's reads and its writes;
its first wrong sum is at 8, the first value of the second subgroup of 8 (Lesson 57, Step 4: this GPU runs a group as
subgroups of 8). Bug 05 rounds the count of groups down: 1000 values are 15 groups and 40, and the 40 are never summed.
A count that is a multiple of 64 would hide it.

Bug 04 is right once, then wrong. Pass 1 adds each group's total to what the buffer of totals held, rather than
writing over it. The buffer starts at 0, so the first run is right; the second adds its totals to the first run's.
At 64, the first value of group 1, the sum came out as 63024 where 31752 belongs: what fits is group 0's total counted
twice. A test that makes a new `PrefixSum` for each run never sees it.

Bugs 01 and 02 are right in every run, with the layer (its reported calls let through) and without it (cases 4 and
6). Only the layer saw them.

## Step 3 · A hazard, and why the sums are right anyway {background}

Pass 2 reads the totals and the sums that pass 1 wrote. Between them goes a [[barrier]] from the compute stage's
writes to the compute stage's reads and writes. Bug 01 records no barrier there; bug 02 records one that waits at the
fragment shader stage, which no dispatch runs in, so nothing in pass 2 waits for it. For both, the layer (1.4.357)
reported `SYNC-HAZARD-READ-AFTER-WRITE` on `totals` and `SYNC-HAZARD-WRITE-AFTER-WRITE` on `out`, 100 errors in 50
runs, each at pass 2's `vkCmdDispatch`, while the command buffer was being recorded (the program names its two
pipelines, and each message names the one bound at the dispatch it is about: `VkPipeline 0x...[pass 2]`). On `totals`, pass 2 reads what
pass 1 wrote. On `out`, pass 2 reads the sums pass 1 wrote and writes them back with the totals added, and the layer
named the write. Bug 01's message for `totals`, as it came (`renders/words.out`; a handle's value, which may differ
from run to run, is shown as `0x...`): `Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer 0x...[totals], which
was previously written by another vkCmdDispatch command`, and then `No sufficient synchronization is present to ensure that a read
(VK_ACCESS_2_SHADER_STORAGE_READ_BIT) at VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT does not conflict with a prior write
(VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT) at the same stage.` A read by a compute shader, after a write by a compute
shader, with no barrier that covers it. Bug 02's message has the same read and the same write, and then `The current
synchronization allows VK_ACCESS_2_SHADER_READ_BIT|VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT accesses at
VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, but to prevent this hazard, it must allow VK_ACCESS_2_SHADER_STORAGE_READ_BIT
accesses at VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT.` A barrier was there, and it made the write visible to the
fragment stage only, where no dispatch runs.

@figure hazard

And the sums were right, 50 runs of 50. What fits is that the course's GPU, the CPU device of Lesson 06, ran pass 1
to its end before it began pass 2. The specification does not promise that: "The order of execution of commands with
respect to the host and other commands on the device has few implicit guarantees, and needs to be explicitly
specified" (Vulkan-Docs 1.4.357, the chapter "Synchronization and Cache Control"). A GPU that starts pass 2 while pass 1 is still writing reads totals that are not
there yet, in some runs and not others. The layer checks the barriers against what the specification allows, not
against what this GPU happens to do, and that is why a test asks it.

Under the tests it went otherwise. The tests' messenger stops every call the layer reports, in the layer, so the
driver never gets it (`frg/tests/GpuDevice.hpp`). Run here, the test of Step 10, which asks the layer, failed twice
over on each of bugs 01 and 02: the layer's 2 errors, and the sums, wrong from 64 (the first value of group 1) on: 936
of 1000 wrong (`renders/matrix.sh` run with `KEEP`, its outputs in `renders/matrix-kept/`). With the reported calls let
through, the same bugs left every sum right (Step 2); which call the tests' messenger stopped, and how that changed
the sums, was not traced here. Without the synchronization checks nothing is reported: the tests of Steps 8 and 9,
whose kit runs the validation layer without them, pass on both bugs (Step 6's table).

What the layer does not see is measured too: Lesson 26, Step 6 (a missing barrier before the host reads), Lesson 68,
Step 4 (layer 1.4.357 sees no hazard in a shader's reads and writes unless the setting
`syncval_shader_accesses_heuristic` is on, which the tests' kit and `renders/measure72.cpp` turn on) and Lesson 70,
Step 3 (the next frame's write that waits for nothing). A test that asks the layer finds what the layer finds, and no
more.

## Step 4 · Measured: recorded twice in one command buffer {background}

`PrefixSum` promises it can be recorded more than once into one command buffer. Then the second recording's pass 1
writes the sums and the totals again, after the first recording's pass 2 read the totals and wrote the sums: only the
barrier at the end of a recording orders the two. Correct, and with bug 06, whose barrier at the end is to the host only:

@terminal renders/make.out 33-43

Once a submission, the layer reported nothing on bug 06, and the specification asks for nothing more there: each run
is waited for before the next is submitted. Recorded twice, the layer
(1.4.357) reported `SYNC-HAZARD-WRITE-AFTER-WRITE` on `out`, which the first pass 2 wrote, and
`SYNC-HAZARD-WRITE-AFTER-READ` on `totals`, which the first pass 2 read, each at the second pass 1's `vkCmdDispatch`
(the messages name `VkPipeline 0x...[pass 1]`, and the first pass 1 has no dispatch before it).
Its message for `totals` (`renders/words.out`): `Shader stage VK_SHADER_STAGE_COMPUTE_BIT writes to VkBuffer
0x...[totals], which was previously read by another vkCmdDispatch command`, and then `The current
synchronization defines the destination stage mask as VK_PIPELINE_STAGE_2_HOST_BIT, but to prevent this hazard, it
must include VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT.` The one barrier between them held back only the host, not the
second pass 1. The sums were right again, on this GPU, with the reported calls let through.

@figure twice

## Step 5 · What one plain test misses {background}

One test: a new `PrefixSum`, one run of 1000 random values, every sum checked, the synchronization checks off. The
other three tests empty. Judged (`renders/narrow.sh`, `renders/narrow-MyTests.cpp`, `renders/narrow.txt`):

@terminal renders/narrow.txt 14-42

It finds the two bugs that are wrong in every run: 03, whose first wrong sum in Step 2 was at 8, which a run of 1000
reaches, and 05, because 1000 is not a multiple of 64. It misses the other nine: bug 04 needs a second run of the same
object; bugs 01 and 02 need the layer, and bug 06 needs the layer and two recordings in one command buffer; bugs 07 to
11 are the five Step 6 describes. And two of the empty tests, the two that should ask the layer, are 2 problems on the
correct code: in the judge's world without the validation layer they pass, where a test that asks the layer must say
it was skipped. A plain test is not wrong; it is one run, of one count, with nobody watching the barriers.

## Step 6 · Four kinds of stress {background}

Each of the four tests of this lesson pushes in one direction, and each is there for something the others miss:

- every count from 1 to 193, then 4096, each on a new `PrefixSum`: the counts around a group's edge, 63, 64 and 65,
  128 and 129, and the capacity, 64 full groups. A new object for each count, so that a wrong sum is that count's own.
- one `PrefixSum`, 100 runs, two lists of values in turn: whatever a run leaves behind for the next, and a race that
  shows in some runs and not others. Lesson 71 ran its subject 200 times a group for the same reason.
- the layer's synchronization checks on, one run: the barriers between the passes, checked against what the
  specification allows.
- the layer on, the work recorded twice in one command buffer: the barrier at the end, which a single recording never
  needs.

Steps 2 to 4 measured six planted bugs. Five more break what one run with the right count does not touch, each the
promise of one test (their code is in `planted/`, to read after the judge has named them). Bug 07 keeps the larger of
the old and the new value at each place of the input, so only a second run of one object, with other values, shows
it. Bugs 08 and 09 break what `Run` promises for 4097 values and for none, bugs 10 and 11 what `Record` promises for a
count of 0 and of 1001: a refusal. And the judge runs your tests in a second world, this GPU without the validation
layer, where the two tests that ask the layer must say they were skipped.

Which test fails on which bug, every test run on every bug, with the layer there (`renders/matrix.sh`,
`renders/matrix.txt`; each test in a process of its own, as the judge runs them):

@figure matrix

Bugs 03 and 05 fail every test, because every test checks the sums. Bugs 07 to 11 fail one test each, the one that
checks what they break. The judge names only the first test that catches a bug, so it is this table that shows each
test's own reach.

# Part 2 · Where the code goes

## Step 7 · Your file, and the judge as shipped {background}

Everything is in `testing/72-stress-and-hazards/`:

- `subject/PrefixSum.hpp`: what `PrefixSum` promises, and its barriers. Read it. `PrefixSum.cpp` and
  `PrefixSumSpirv.hpp`: the code and its two shaders, with the GLSL above each.
- `MyTests.cpp`: yours. Four tests, each with its title, why it matters, and a hint, and an empty body.
- `judge.txt` and `planted/`: two worlds, this GPU with the validation layer and without it, and eleven bugs. Read
  them after the judge has named them.

As shipped, every test is empty, so every test passes, in both worlds, and the judge says what that misses:

```
REM Linux: ./JudgeTests.sh 72
JudgeTests.bat 72
```

@terminal sim/step-0.txt 6-38

With the layer, nothing to object to on the correct code. Without it, the two tests that should ask the layer pass
where they should say they were skipped: 2 problems. And no bug caught.

# Part 3 · Write the tests

## Step 8 · Every count, each on its own {think}

@job
The first test, "The sums are right for every count up to 193, and at the capacity", in `MyTests.cpp`: `PrefixSum` run
on every count from 1 to 193 and on 4096, each count on a `PrefixSum` of its own, every sum checked against the right
answer; then the two promises `Run` makes at the ends of its range, a refusal above the capacity and no sums for no
values. Before the suite, in an unnamed namespace, three [[helpers]] the other three tests use too: `Values(count, seed)`,
a list of random values; `RunningTotals(values)`, the right answer worked out on the CPU; and `FirstDifference(got,
want)`, which says where two lists of sums part, or nothing when they agree. When sums are wrong, the test fails with
how many counts were wrong, and names the first.

@idea
1. **The frame of a GPU test.** It is the frame of [Lesson 52, Step 8](lesson:52#step-8), where you first used each
   part. `FRG_REQUIRE_GPU()` (`frg/tests/GpuSupport.hpp`) records the test as skipped, and returns, where there is no
   GPU at all; under the judge there always is one, so this test runs in both of the judge's worlds. Then a
   `FRG::Test::ValidationWatch` counts the
   validation errors from the moment it is made; `FRG::Test::MakeKit()` (`frg/tests/GpuKit.hpp`) gives a kit, your
   device with an allocator and a command pool, in a `std::unique_ptr`; and the kit lives in a block that ends before
   `FRG_CHECK_NO_VALIDATION_ERRORS`, so that the errors the device's destruction reports are counted too. The plain
   kit, with no synchronization checks: this test asks about the sums, and the barriers are Steps 10 and 11's question.
2. **Values that cannot agree by chance.** Random 32-bit values, from a `std::mt19937` seeded with a number you choose.
   Their running totals pass 2^32 and wrap, so the wrapping the header promises is checked too; a value of 0, which
   would hide a value left out, comes once in 2^32; and a fixed seed gives the same list in every run, so a failure can
   be run again.
3. **The right answer, exact.** The header: each sum is in 32-bit unsigned arithmetic, and wraps as `uint32_t` does on
   the CPU. So a running total in `uint32_t` on the CPU is the very arithmetic the shaders do, and every sum is
   compared with no tolerance at all: an exact answer ([Lesson 53, Step 1](lesson:53#step-1)).
4. **Where two lists part.** One helper compares the GPU's sums with the right ones: nothing when they agree;
   otherwise the first place they differ, both values there, and how many places differ. The sizes come first:
   comparing place by place past the end of the shorter list would read outside it. The other three tests use these
   three [[helpers]] too, which is why they go above the suite.
5. **The counts, each on its own object.** Every count from 1 to 193, then 4096 (Step 6 says why each).
   `PrefixSum::Create` (the subject's header) gives a `PrefixSum` for up to a capacity of values, in a `Result`, or an
   error; its `Run` gives the sums of a list in a `Result`, or an error. A new `PrefixSum` for each count: a sweep that
   reuses one object mixes two questions, "is this count right?" and "did an earlier run leave something behind?".
   This test asks the first; Step 9's asks the second.
6. **Keep going, count, name the first.** A sweep that stops at the first wrong count hides whether one count is wrong
   or all of them, and one that only counts them hides which ([Lesson 54, Step 6](lesson:54#step-6)). A `Create` or a
   `Run` that failed is another matter: there are no sums to read, so the test stops there, with the error's detail.
7. **The two ends of `Run`'s range.** The header promises a refusal, `InvalidArgument`, for more values than the
   capacity, and no sums for no values. One more `PrefixSum` of 4096 is asked both; an error's code is read only when
   it is an error.

@plan
1. Above the suite, in an unnamed namespace, write `Values`: given a count and a seed, a `std::vector` of that many
   `uint32_t`, each the next number of a `std::mt19937` seeded with the seed.
2. `RunningTotals`: given the values, a list as long, whose place i holds the sum of the values up to and including
   place i, added in a `uint32_t` that starts at `0u`.
3. `FirstDifference`: given the sums got and the sums wanted. If their sizes differ, return a message naming both
   sizes. Otherwise go through the places, counting those that differ and keeping the first. If none differs, return
   `""`; otherwise a message naming the first place, the value got there, the value wanted there, and how many places
   of how many differ (a `std::ostringstream` builds it).
4. In the first test: `FRG_REQUIRE_GPU()`, then a `FRG::Test::ValidationWatch`. Open a block, and in it make the plain
   kit with `FRG::Test::MakeKit()`.
5. A list of the counts, 1 to 193, then 4096; a count of wrong counts, from 0, and a string for the first.
6. For each count: make a `PrefixSum` with `PrefixSum::Create`, given the kit and `4096u`, and `REQUIRE_MESSAGE` that it
   was made, the message the error's detail. Make the count's values with `Values`, the count serving as the seed too.
   Call `Run` with them, and `REQUIRE_MESSAGE` that it gave sums, the message the count and the error's detail. Ask
   `FirstDifference` about the sums and `RunningTotals` of the values; if it says anything, count the count as wrong,
   and if it is the first, keep the count and what `FirstDifference` said.
7. After the loop, one `CHECK_MESSAGE` that no count was wrong; its message: how many of the 194 counts were, and the
   first.
8. Make one more `PrefixSum` of `4096u`, and require it. Run it on 4097 values: `CHECK_MESSAGE` that the result is an
   error and that its code is `ErrorCode::InvalidArgument`, the code read only when it is an error. Run it on no
   values: `CHECK_MESSAGE` that the result is a success holding no sums.
9. Close the block; then `FRG_CHECK_NO_VALIDATION_ERRORS` with the watch.

@rules
the title as shipped, the test in `TEST_SUITE("L72")` | the judge runs the suite `L72` (judge.txt), so a test outside it is not run and catches nothing. It reports each test by its title, and finds the two that need the layer by theirs (Steps 10 and 11); the first lines of `MyTests.cpp` ask you to keep them all. This test's title is looked up by no line of judge.txt: keeping it is checked only by reading it.
`FRG_REQUIRE_GPU()` first | without a device the test is recorded as skipped, rather than failing for a reason that is not `PrefixSum`'s. With a device it must run, in both worlds: judge.txt's `needs:` lines name only Steps 10 and 11's tests, and any other test that skips on a device is a problem ("skipped ... here it checks nothing", the judge).
the right answer is each running total in `uint32_t`, compared exactly | the header: the sums are 32-bit unsigned, and wrap past 2^32 - 1 as `uint32_t` does on the CPU, so the right answer is exact and needs no tolerance (Lesson 53, Step 1). The judge catches bugs 03 and 05 with this comparison (What you see now). Run here, the test's output on each is kept: "186 of 194 counts summed wrong; the first, 9 values: at 8" on bug 03 (`renders/matrix-kept/03.out`), and "190 of 194 counts summed wrong; the first, 1 values: at 0" on bug 05 (`05.out`).
every count from 1 to 193, then 4096 | bug 05 drops the last, part-filled group, so a count that is a multiple of 64 hides it (Step 2); bug 03's first wrong sum, in Step 2's run of 1000, was at 8. 193 is three groups and one value of a fourth. 4096 is the capacity this test gives each `PrefixSum`: 64 full groups, the most its `Run` takes. The kept outputs fit: on bug 03 the first wrong count is 9, so the 8 counts that pass are 1 to 8; on bug 05, 4 counts pass, and 64, 128, 192 and 4096 are the four multiples of 64 among the 194. No planted bug is wrong at 4096 alone: that count is checked only by reading it.
a failed `Create` or `Run` stops the test (`REQUIRE_MESSAGE`), with the error's detail | there are no sums to read: reading the value of a `Result` that holds an error is a bug (`Core/Result.hpp`), and a crash on the correct code is a problem ("a test must fail, never crash", the judge). No planted bug makes a `Create` or a `Run` of the sweep fail: checked only by reading it.
`FirstDifference` compares the sizes before the places | comparing past the end of the shorter list reads outside a `std::vector`, which C++ leaves undefined. No planted bug returns a list of the wrong length: checked only by reading it.
then, on one more `PrefixSum` of 4096: 4097 values are refused with `ErrorCode::InvalidArgument`, the code read only when it is an error | what `Run` promises (the header); and `GetError` of a `Result` that holds a value is undefined (`Core/Result.hpp`). Bug 08 sums the first 4096 instead; the judge catches it with this test (What you see now), and no other test asks. The check that failed on it, run here, is this one: "4097 values for a capacity of 4096 must be refused" (`renders/matrix-kept/08.out`).
and no values give a success holding no sums | the header: "none for no values". Bug 09 returns `Record`'s refusal of a count of 0 instead, an error where an empty answer belongs; the judge catches it with this test (What you see now), and no other test asks. The check that failed on it, run here, is this one: "no values must give no sums" (`renders/matrix-kept/09.out`).
a `ValidationWatch` made before the kit, the kit in a block of its own, `FRG_CHECK_NO_VALIDATION_ERRORS(watch)` after the block | `frg/tests/GpuSupport.hpp`: "A GPU test makes one first, and checks it last"; after the block it sees what the device's destruction reports too. Each bug this test catches breaks a sum or a promise, which the checks above see: the watch here is checked only by reading it.

@checks The 2 problems the judge still counts on the correct code are Steps 10 and 11's empty tests, passing in the world without the validation layer, where they should be skipped.

@hint
`std::mt19937` (in `<random>`) gives a 32-bit number each call. `PrefixSum::Create` and `Run` return a `Result`:
test it, then `->` or `*` for the value, `GetError().Detail()` and `GetError().Code()` for the error. `FRG::Test::MakeKit()`
gives the kit, and `*kit` is what `Create` takes. A `std::ostringstream` builds the message. One trap the compiler
shows you: doctest refuses `CHECK_MESSAGE(a && b, ...)` ("Expression Too Complex"); put the condition in parentheses,
`CHECK_MESSAGE((a && b), ...)`.

@pseudo
before the suite, in an unnamed namespace:
    Values(count, seed):
        random = a std::mt19937 seeded with seed
        count values, each the next number random gives
    RunningTotals(values):
        sum = 0, a uint32_t; each total: sum += value, then the sum
    FirstDifference(got, want):
        sizes differ: "N sums for M values"
        count the places that differ, and remember the first
        none: ""
        else: "at FIRST, GOT for WANT; WRONG of N wrong"

test "The sums are right for every count up to 193, and at the capacity":
    FRG_REQUIRE_GPU()
    watch = a ValidationWatch
    in a scope of its own:
        kit = FRG::Test::MakeKit()
        counts = 1, 2, ... 193, then 4096
        for each count:
            sum = PrefixSum::Create(*kit, 4096); REQUIRE it
            values = Values(count, count)
            got = sum->Run(values); REQUIRE it, naming the count
            difference = FirstDifference(got, RunningTotals(values))
            if not empty: wrong += 1
                and the first time: first = "COUNT values: " + difference
        CHECK_MESSAGE wrong == 0: "WRONG of 194 counts ...; the first, ..."
        sum = one more PrefixSum::Create(*kit, 4096); REQUIRE it
        sum->Run(4097 values): CHECK an error, code InvalidArgument
        sum->Run(no values):   CHECK a success, with no sums
    FRG_CHECK_NO_VALIDATION_ERRORS(watch)

@mine

@seen

## Step 9 · One PrefixSum, many runs {quick}

@job
The second test, "One PrefixSum, run 100 times, is right every time": one `PrefixSum` of capacity 1000, run a hundred
times, on two lists of 1000 random values in turn, every run's sums checked. Step 8's three [[helpers]] do the work. When
runs are wrong, the test fails with how many runs were wrong, and names the first.

@idea
1. **The same frame.** As in Step 8: `FRG_REQUIRE_GPU()`, a watch, the plain kit from `FRG::Test::MakeKit()` in a block
   of its own, and the watch's check after the block.
2. **One object, kept.** The header: a `PrefixSum`'s three buffers are made when it is, filled with 0, and used again
   by every run, so whatever a run leaves in them meets the next run. Step 8 gave each count a new object, so it can
   never see that, by design. This test turns that one choice round: `PrefixSum::Create` once, with a capacity of
   1000, for every run.
3. **Two lists, in turn.** A mistake that mixes the old input with the new gives the right answer whenever the two are
   the same. So `Values` (Step 8) makes two lists of 1000 from two seeds, and `RunningTotals` (Step 8) works out their
   right answers, once, before any run; the runs take the two lists in turn.
4. **A hundred runs.** A race that shows in some runs and not others gets a hundred chances. On this GPU, Step 2's runs
   went from right to wrong only where a run left something behind for the next (bug 04); on another GPU, a race may
   differ from run to run too.
5. **Every run checked; count, and name the first.** `Run` gives the sums, or an error that stops the test, naming the
   run. `FirstDifference` (Step 8) says where a run's sums part from its list's totals. Count the wrong runs and keep
   the first by its number: one check at the end then says whether only the second run was wrong, or every run from
   the second on.

@plan
1. `FRG_REQUIRE_GPU()`, then a `FRG::Test::ValidationWatch`; in a block, the plain kit from `FRG::Test::MakeKit()`.
2. One `PrefixSum`, from `PrefixSum::Create` with the kit and `1000u`; `REQUIRE_MESSAGE` that it was made, the message
   the error's detail.
3. Two lists, in an array of two: `Values` of 1000 with seed 1, and of 1000 with seed 2. Their `RunningTotals`, in
   another array of two.
4. A count of wrong runs, from 0, and a string for the first. For each run from 1 to 100: the run's remainder after
   dividing by 2 picks the list. Call `Run` with that list, and `REQUIRE_MESSAGE` that it gave sums, the message naming
   the run and the error's detail. Ask `FirstDifference` about the sums and that list's totals; if it says anything,
   count the run as wrong, and if it is the first, keep the run's number and what it said.
5. After the loop, one `CHECK_MESSAGE` that no run was wrong; its message: how many of the 100 were, and the first.
6. Close the block; then `FRG_CHECK_NO_VALIDATION_ERRORS` with the watch.

@rules
the title as shipped; `FRG_REQUIRE_GPU()` first; a watch made before the kit, the plain kit in a block of its own, the watch's check after it | as in Step 8, for the same reasons, and checked as there.
one `PrefixSum`, made once, for all the runs | Step 2: bug 04 is right in an object's first run and wrong from its second; bug 07 too needs a second run of the same object. The judge catches both with this test (What you see now); a new object for each run catches neither. Run here, on each of them: "99 of 100 runs summed wrong; the first, run 2" (`renders/matrix-kept/04.out`, `07.out`). Bug 04 also fails Step 11's test (Step 6's table); bug 07 fails only this one.
two different lists, in turn (mine: 1000 values each, from seeds 1 and 2) | bug 07 keeps the larger of the old and the new value at each place of the input: with the same list in every run, the larger is always the list's own value, and every sum comes out right.
100 runs | the title promises them, and a race that shows in some runs and not others gets a hundred chances (Step 6). No planted bug needs more than two runs: the hundred is checked only by reading it.
a failed `Run` stops the test (`REQUIRE_MESSAGE`), naming the run | as in Step 8: there are no sums to read. No planted bug makes a run of 1000 values fail: checked only by reading it.

@checks The 2 problems the judge still counts on the correct code are still Steps 10 and 11's empty tests, passing in the world without the validation layer.

@hint
Two arrays of two, `lists[2]` and `totals[2]`, worked out once before the loop, make the choice of list one index:
`run % 2`. Everything else is Step 8's: `PrefixSum::Create`, `Run`, `FirstDifference`.

@pseudo
test "One PrefixSum, run 100 times, is right every time":
    FRG_REQUIRE_GPU()
    watch = a ValidationWatch
    in a scope of its own:
        kit = FRG::Test::MakeKit()
        sum = PrefixSum::Create(*kit, 1000); REQUIRE it
        lists  = Values(1000, 1), Values(1000, 2)
        totals = RunningTotals of each
        for run = 1 to 100:
            k = run % 2                       (the two lists in turn)
            got = sum->Run(lists[k]); REQUIRE it, naming the run
            difference = FirstDifference(got, totals[k])
            if not empty: wrong += 1
                and the first time: first = "run RUN: " + difference
        CHECK_MESSAGE wrong == 0: "WRONG of 100 runs ...; the first, ..."
    FRG_CHECK_NO_VALIDATION_ERRORS(watch)

@mine

@seen

## Step 10 · Ask the layer {quick}

@job
The third test, "With synchronization validation, one run reports no hazard": one run of 1000 values on a kit made with
the validation layer's synchronization checks on; the sums right, and no validation error while it runs, the device's
destruction included. Where the validation layer is not installed, the test says it was skipped,
and why.

@idea
1. **Nothing in the sums to find, without the layer.** Bugs 01 and 02 leave every sum right on this GPU when nothing
   stops their calls (Step 2), so a test without the layer's synchronization checks cannot catch them. Their only
   witness is that check, which judges the barriers against what the specification allows, not against what this GPU
   happens to do (Step 3).
2. **Ask whether the witness is there.** `FRG::Test::ValidationLayerAvailable()` (`frg/tests/GpuSupport.hpp`) says,
   true or false, whether the loader lists `VK_LAYER_KHRONOS_validation`. Where it does not, the same test would pass
   while checking nothing, and a pass that proves nothing must be a skip ([Lesson 52, Step 1](lesson:52#step-1)):
   `FRG_REQUIRE_GPU_SUPPORT` records the test as skipped, with a reason printed beside it, and returns.
3. **Switch the witness on.** `FRG::Test::MakeKit` takes three things: a change to the device (none here), device
   addresses (not needed), and synchronization validation, which is off unless asked for
   ([Lesson 26](lesson:26)). The third, on, makes a kit whose layer checks every barrier.
4. **One ordinary run.** The hazard is in every recording (Step 3), so one run of 1000 values is enough: `Values`
   (Step 8) with a seed of its own, `Run`, and the sums compared with `FirstDifference` (Step 8), because a run with
   wrong sums is no clean run either.
5. **Silence, counted.** Each hazard comes as a validation error (a SYNC-HAZARD error counts as one:
   `frg/tests/GpuDevice.hpp` says so where it makes the kit's device). The watch, made before the kit, counts them; its
   check, after the kit's block, sees them all, the device's destruction included. On bugs 01 and 02 it failed, run
   here, and so did the check of the sums, under the tests, which stop every call the layer reports (Step 3). With
   the reported calls let through, the sums were right (Step 2): the layer is the witness.

@plan
1. `FRG_REQUIRE_GPU()`; then `FRG_REQUIRE_GPU_SUPPORT`, its condition `FRG::Test::ValidationLayerAvailable()`, its
   reason a sentence that says what is missing and what that means (mine:
   `"the validation layer is not installed: nothing checks the barriers"`).
2. A `FRG::Test::ValidationWatch`; in a block, a kit from `FRG::Test::MakeKit`, given no change to the device, `false`
   for device addresses and `true` for synchronization validation.
3. One `PrefixSum`, from `PrefixSum::Create` with the kit and `1000u`, required as in Step 8.
4. The values: `Values` of 1000 with seed 3. Call `Run` with them, and require the sums as in Step 8. `CHECK_MESSAGE`
   that `FirstDifference` of the sums and `RunningTotals` of the values says nothing; the message is what it said.
5. Close the block; then `FRG_CHECK_NO_VALIDATION_ERRORS` with the watch.

@rules
the title as shipped | judge.txt names this test, by its title, as needing `VK_LAYER_KHRONOS_validation`; renamed, the judge reports `MyTests.cpp has no test named "..."`.
`FRG_REQUIRE_GPU()`, then `FRG_REQUIRE_GPU_SUPPORT`, asked whether `FRG::Test::ValidationLayerAvailable()` and given a reason, before the watch and the kit | with no layer nothing checks the barriers: a pass there would say nothing, so the test says it was skipped, and why (Lesson 52, Step 1). The judge's second world hides the layer, and there this test must skip; a pass there is the problem "passed where there is nothing for it to check". Where the layer is installed it must run and pass. What you see now: the judge's problems on the correct code go from 2 to 1. The reason is printed after "right to skip:"; its words are checked only by reading them.
the kit comes from `FRG::Test::MakeKit` with its third argument, synchronization validation, `true` | that argument turns the synchronization checks on (the first is a change to the device, none here; the second is device addresses, not needed here). They are off unless asked for (Lesson 26); without them, Step 3's hazards are not looked for. The judge catches bugs 01 and 02 with this test (What you see now); Steps 8 and 9's tests, on the plain kit, pass on both (Step 6's table).
a watch made before the kit, the kit in a block of its own, `FRG_CHECK_NO_VALIDATION_ERRORS(watch)` after it | each hazard is a validation error (`frg/tests/GpuDevice.hpp`); on bugs 01 and 02 this check failed with the layer's 2 errors (`renders/matrix-kept/01.out`, `02.out`). The sums failed too there, under the tests, which stop every call the layer reports (Step 3); with the reported calls let through the sums were right (Step 2), so the hazard is what this test exists to see.
one run of 1000 random values (mine: from seed 3), its sums checked too | Step 3: the hazard is in every recording, so one is enough. A run with wrong sums is no clean run: bugs 03 and 05 fail this test as well (Step 6's table), though the judge names Step 8's test for them, the first in your file that fails.

@checks The 1 problem the judge still counts on the correct code is Step 11's empty test, passing in the world without the validation layer.

@hint
`FRG::Test::ValidationLayerAvailable()` asks the loader whether `VK_LAYER_KHRONOS_validation` is installed.
`FRG_REQUIRE_GPU_SUPPORT(condition, reason)` records the skip, with its reason, and returns. `MakeKit`'s three
parameters are a device tweak (`{}` for none), device addresses, and synchronization validation. The rest is Step 8's.

@pseudo
test "With synchronization validation, one run reports no hazard":
    FRG_REQUIRE_GPU()
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(),
                            the reason)
    watch = a ValidationWatch
    in a scope of its own:
        kit = FRG::Test::MakeKit({}, false, true)  (sync checks on)
        sum = PrefixSum::Create(*kit, 1000); REQUIRE it
        values = Values(1000, 3)
        got = sum->Run(values); REQUIRE it
        CHECK_MESSAGE FirstDifference(got, RunningTotals(values)) is ""
    FRG_CHECK_NO_VALIDATION_ERRORS(watch)       (the hazards, if any)

@mine

@seen

## Step 11 · Recorded twice {think}

@job
The fourth test, "Recorded twice in one command buffer, no hazard and the sums right": on a kit with the synchronization
checks on, 1000 values written once, both passes recorded twice into one command buffer, submitted once; the sums
after it must be right, and the layer silent. Then the two refusals `Record` promises: a count of 0, and a count one
above the capacity. Skipped, with its reason, where the validation layer is not installed.

@idea
1. **The same skip, watch and kit as Step 10.** Step 4's hazard is a synchronization check's to see, so this test too
   asks whether the layer is there, skips with its reason where it is not, and makes its kit with the checks on.
2. **The promise being tested.** The header: `Record` can be recorded more than once into one command buffer. The
   barrier at the end of a recording has two jobs: to the host's reads, which every `Run` needs, and to the compute
   stage, which orders a second recording after the first. Only a test that records twice asks the second job to be
   done (Step 4 and its figure).
3. **The parts `Run` is made of.** `Run` makes a command buffer of its own for each call, so two recordings in one
   need its parts (the header): `Write` copies the values into the input buffer, from the host; `Record` puts both
   passes and their barriers into a command buffer and gives success, or gives an error and records nothing; `Read`
   gives the first sums, once the fence of the submission has signalled. `FRG::Test::Run` (`frg/tests/GpuKit.hpp`; you
   used it in [Lesson 54, Step 11](lesson:54#step-11)) returns nothing: it
   hands a function of yours a command buffer, then submits it and waits for its fence; a failure there is a failed
   `REQUIRE`.
4. **The same sums, twice.** Both recordings sum the same values, so the second must leave the same sums as the first:
   any other sum is the second recording meeting what the first left.
5. **The refusals, asked of a real command buffer.** The header: a count of 0, or one above the capacity, gives
   `InvalidArgument`, and nothing is recorded. A second `FRG::Test::Run`, after the sums are read, asks both of a
   command buffer that is recording: a bug that records a refused count anyway records it there, returns success, and
   the check fails. The rules say what goes wrong with a null handle instead.
6. **The watch's check last.** It counts every hazard of both submissions. On bug 06 it failed, run here, and the
   check of the sums with it, under the tests, which stop every call the layer reports (Step 3). With the reported
   calls let through, bug 06's sums were right (Step 4): the layer is the witness.

@plan
1. As in Step 10: `FRG_REQUIRE_GPU()`, the same `FRG_REQUIRE_GPU_SUPPORT`, a watch, and in a block the kit with
   synchronization validation.
2. One `PrefixSum` of `1000u`, required. The values: `Values` of 1000 with seed 4. Hand them to `Write`.
3. Call `FRG::Test::Run` with the kit and a lambda that takes the command buffer and, twice, calls `Record` with it and
   `1000u`, and `REQUIRE_MESSAGE` that it recorded, the message the error's detail.
4. After it, `CHECK_MESSAGE` that `FirstDifference` of `Read` of 1000 and the values' `RunningTotals` says nothing; the
   message is what it said.
5. Call `FRG::Test::Run` again, with a lambda that calls `Record` with its command buffer and `0u`, then with `1001u`,
   and for each `CHECK_MESSAGE` that it is an error whose code is `ErrorCode::InvalidArgument`, the code read only when
   it is an error.
6. Close the block; then `FRG_CHECK_NO_VALIDATION_ERRORS` with the watch.

@rules
the title as shipped; the same `FRG_REQUIRE_GPU()`, skip, watch and kit as Step 10 | judge.txt names this test too as needing the layer: Step 4's hazard is a synchronization check's to see, and in the world without the layer this test must skip. What you see now: the last problem on the correct code goes.
`Write`, `Record`, `Read`, not `Run` | `Run` makes its own command buffer: two recordings in one need the parts.
one `PrefixSum` of 1000; 1000 random values written once (mine: from seed 4); one `FRG::Test::Run` whose recording calls `Record` twice with a count of `1000u`, each result required | Step 4: only the barrier at the end of a recording orders the second recording's pass 1 after the first recording's pass 2. Bug 06's barrier there is to the host only; once a submission the layer reported nothing, and recorded twice the layer (1.4.357) reported `SYNC-HAZARD-WRITE-AFTER-WRITE` on `out` and `SYNC-HAZARD-WRITE-AFTER-READ` on `totals`. The judge catches it with this test (What you see now). A `Record` that failed recorded nothing, and the run would check nothing; no planted bug makes a `Record` of 1000 fail, so that `REQUIRE` is checked only by reading it.
then `Read` of `1000u` sums, against the running totals | the header: `Read` is called after the fence of the submission `Record` was in, and `FRG::Test::Run` returns after it. Both recordings sum the same values, so the second must leave the same sums: bug 04, whose pass 1 adds each group's total to what the buffer of totals held, fails here too (Step 6's table), though the judge names Step 9's test for it, the first in your file that fails.
`Record` of a count of `0u`, and of `1001u`, each refused with `ErrorCode::InvalidArgument`, the code read only when it is an error | the header promises the refusal, and that nothing is recorded: a test checks the refusal it promises. Bugs 10 and 11 record them; the judge catches both with this test (What you see now), and no other test asks. The checks that failed, run here: "a count of 0 must be refused" on bug 10 (`renders/matrix-kept/10.out`), and "1001 for a capacity of 1000 must be refused" on bug 11 (`11.out`).
the refusals asked in a second `FRG::Test::Run`, of a real command buffer that is recording, after the sums are read | a bug that records a refused count anyway (bugs 10 and 11) then records it into that command buffer, returns success, and the check fails. Asked of `VK_NULL_HANDLE` instead, the correct code still refuses, without touching it, but bugs 10 and 11 go on to record into the null handle, and that stops the program: a program that makes `Record`'s first command, `vkCmdBindDescriptorSets`, with `VK_NULL_HANDLE` was compiled and run here (`renders/nullcb.sh`, `renders/nullcb.out`), and the Vulkan loader (1.4.357, Linux) printed `vkCmdBindDescriptorSets: Invalid commandBuffer [VUID-vkCmdBindDescriptorSets-commandBuffer-parameter]` and aborted it (exit code 134). A test that dies is `CRASHED`, and the judge counts only a `FAILED` test as catching a bug, so both would go not caught (what Windows' loader does was not run). And the sums checked are then those of the two recordings and nothing else.
the watch's check after the kit is gone | as in Step 10: it sees every hazard of both submissions. On bug 06 it failed with the layer's 2 errors, and the sums failed with it, wrong from 64, 936 of 1000 (`renders/matrix-kept/06.out`), under the tests, which stop every call the layer reports; how that changed the sums was not traced here. With the reported calls let through, bug 06's sums were right (Step 4), so the layer is what finds it.

@checks

@hint
`FRG::Test::Run(*kit, record)` hands `record` a command buffer, then submits it and waits for its fence; a lambda
`[&](VkCommandBuffer cb) { ... }` can call `sum->Record(cb, ...)`. `Write` takes the values as a span, and a
`std::vector` converts. `Read(count)` returns the sums as a `std::vector<uint32_t>`, ready for `FirstDifference`.

@pseudo
test "Recorded twice in one command buffer, no hazard and the sums right":
    FRG_REQUIRE_GPU(); the same FRG_REQUIRE_GPU_SUPPORT as Step 10
    watch = a ValidationWatch
    in a scope of its own:
        kit = FRG::Test::MakeKit({}, false, true)
        sum = PrefixSum::Create(*kit, 1000); REQUIRE it
        values = Values(1000, 4)
        sum->Write(values)
        FRG::Test::Run(*kit, with cb:
            twice: sum->Record(cb, 1000); REQUIRE it)
        CHECK_MESSAGE FirstDifference(sum->Read(1000),
                                      RunningTotals(values)) is ""
        FRG::Test::Run(*kit, with cb:
            sum->Record(cb, 0):    CHECK an error, code InvalidArgument
            sum->Record(cb, 1001): CHECK an error, code InvalidArgument)
    FRG_CHECK_NO_VALIDATION_ERRORS(watch)

@mine

@seen

# Run the judge

## Step 12 · Run the judge {quick}

```
REM Linux: ./JudgeTests.sh 72
JudgeTests.bat 72
```

@tests
The sums are right for every count up to 193, and at the capacity | the counts and the refusals; bugs 03, 05, 08, 09
One PrefixSum, run 100 times, is right every time | many runs; bugs 04, 07
With synchronization validation, one run reports no hazard | the layer; bugs 01, 02
Recorded twice in one command buffer, no hazard and the sums right | twice, and the refusals; bugs 06, 10, 11

**Done when** the judge says PASS. On the course's GPU, bugs 01, 02 and 06 leave the sums right when nothing stops their
calls (Steps 2 and 4): the layer is what
finds them, and the tests skip where it is not installed. The judge checks that skip in its second world, where the
Vulkan loader hides the layer from your tests; a loader older than 1.3.234 cannot, and the judge then says so. That
nothing orders the passes without the barrier is the specification's word (Step 3); that a GPU which overlaps them
gets the sums wrong follows from it, and was not measured: no such GPU was available here. JudgeTests was run here on
Linux, with the Vulkan loader and the validation layer 1.4.357 and lavapipe (Vulkan 1.4.318), on 21 November; on Windows, `JudgeTests.bat` has been run only on a course whose framework was still empty, where it stops before your
tests (10 November).

@box At work
Stress tests in real code have these four shapes: many runs of one object, to catch state carried between runs; inputs
at the edges of every size the code divides by; the validation layer with its synchronization checks, in the test
suite and not only on a developer's machine; and the work recorded the ways the code promises it can be, back to back
and twice over. A hazard the layer reports is a bug on some GPU even when every result is right on this one.
@end

# Where this shows up next

- [Lesson 73](lesson:73) is an engine lesson again: sparse resources, in the framework's GpuMemory module.
