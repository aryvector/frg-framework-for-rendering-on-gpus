lesson: 71
title: Finding a race on purpose
emoji: 🔎
kind: Shader
time: about three hours: ten minutes of warm-up, forty of reading with measurements, then thirteen steps over two apps, each run both ways.

# Warm-up

One fixit from Lesson 70, about ten minutes. A colleague's second submission makes the layer report a hazard: before
you open a hint, say at which stage a dispatch reads what it reads.

@fixit 70a

# Before you start

@outcome
Two apps of yours, each with a race you can put in on purpose, and a way to see it. App A draws a harbour at dusk and
exposes it with a light meter, a sum over the whole picture in a tree; its option `--mistake` leaves out one of four
barriers. Three of them stand between dispatches, and when one is missing the validation layer reports it while the
picture, on the course's GPU, stays right; the fourth is inside the tree, and when it is missing the picture goes wrong
while the layer says nothing. App B draws four rings of lanterns: in each ring, 64 lanes pass values through shared
memory 200 times, and a detector counts every wrong read, lantern by lantern; its `--mistake` leaves one `barrier()`
out of the shader, and the race lights up the lanterns where the course's GPU's subgroups meet. Measured first: the
detector against a subject that is right and against one with its race, a hundred runs of each, and with each of the
detector's own likely mistakes; then both apps with every race put in on purpose.

**Time:** about three hours: ten minutes of warm-up, forty of reading with measurements, then thirteen steps over two apps,
each run both ways.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A detector {background}

The subject is Lesson 57's pattern at its smallest: every lane writes a value into shared memory, then reads its
neighbour's. Its race is a missing [[barrier]] between the write and the read: without one, a lane may read its neighbour's cell
before the neighbour has written it. Lesson 57 measured a race like it showing in some runs and not others. A detector
gives it many chances, and counts:

@figure trial

Two hundred trials in each group; each value a lane publishes is its lane's number plus the trial's, so a read of the
neighbour's cell from the trial before is a wrong value, not merely an old one. Each wrong read adds 1 to the group's count with `atomicAdd`.

## Step 2 · Measured: the subject right, and with its race {background}

Five devices, twenty runs on each, eight groups a run: the detector against the subject as it should be, then without the
subject's [[barrier]] (`renders/measure71.cpp`, run by `renders/make.sh`; everything it printed is in
`renders/make.out`):

@terminal renders/make.out 1-5

Right, nothing in 800 groups. With the race, every group of every run counted 1400 wrong reads: 7 a trial, the same
in each. Which lanes read wrong, counted lane by lane in the same race (case 8):

@terminal renders/make.out 16-17

Lanes 7, 15, 23, 31, 39, 47 and 55, once a trial each, in every group. Each is the last lane of a subgroup of 8 (Lesson
57, Step 4: this GPU runs a group as subgroups of 8), and each reads the first cell of the next subgroup. What fits:
the subgroups run one after another, so each of those 7 reads comes before the next subgroup has written. Lane 63's
neighbour is lane 0, whose subgroup has written already, and every other lane's neighbour is in its own subgroup.

With the stamp, on this GPU, the race showed the same way in every run. Unstamped (Step 3), or on another GPU, it may
show in some runs and not others, which is what the trials are for: each one is another chance for the race to show.

## Step 3 · Measured: a value that does not say when it was written {background}

The same race, every value the lane's number alone, `lane`, the same in every trial:

@terminal renders/make.out 6-7

@figure stamp

Once a cell has been written, it holds the same value in every trial, so a read of it before this trial's write finds
the right value anyway. Only a read before the cell's very first write can differ, in the first trial, and that showed
in 2 of 100 runs. Where, in the same race run again
(case 9):

@terminal renders/make.out 18-21

The first two runs of the process's first device, group 0, the same 7 lanes as in Step 2, once each. In the other 98
runs, even the first trial's reads found the right value. What fits: shared memory still held the lane numbers an
earlier run had left in it, and unstamped, those are the right values. Lesson 57, Step 5 measured shared memory
holding an earlier dispatch's values. The stamp is what turns "read too early" into "read a wrong value".

## Step 4 · Measured: the detector's own mistakes {background}

A plain increment for the count; the detector's [[barrier]] at the end of a trial left out, against the subject right;
and a race whose wrong reads come eight at once, each lane reading the cell 8 lanes on, counted both ways:

@terminal renders/make.out 8-15

Against the first race, the plain increment counted all 1400. Against the second, whose wrong reads come from the 8
lanes of a subgroup at once (Lesson 57, Step 4: this GPU runs a group as subgroups of 8), it counted 1400 of 11200,
exactly one in 8. What fits: the 8 lanes of a subgroup each read the count, added 1, and wrote the same number back.
A plain count is right only when no two lanes add at once, which is not something a detector can promise itself.

Without its own [[barrier]] at the end of a trial, the detector counted 199 wrong reads in every group, against a subject
that is right. What fits: a lane publishes the next trial's value before its neighbour has read this trial's, in
every trial but the last, 199 of 200. A detector
with a race of its own reports a race that is not there.

## Step 5 · Two detectors: the layer and the picture {background}

The detector of Steps 1 to 4 looks for a race between the invocations of one group, in shared memory. A race between
two dispatches is another kind: one dispatch writes, the next reads what it wrote, and no barrier of the command buffer
stands between them. The validation layer's synchronization checks are a detector of that kind ([Lesson
68](lesson:68#step-4), Step 4), and `RunApps` runs them at its fourth stage. App A has barriers of both kinds: three
between its four dispatches, and one inside the tree of its light meter. Its option `--mistake` leaves out one of the
four:

@figure frame_a

Each of the four left out, three runs each, made as you will make them: the finished App A started with the option, and
its picture then checked against `Apps/71a/expected.spec` (`renders/repeat.sh`; everything it printed is in
`renders/repeat.out`). First every barrier in place, then the first of the three between dispatches:

@terminal renders/repeat.out 1-28

Every barrier in place: exit code 0, no report, four of four checks. Without the barrier "scene": exit code 1, which
is the framework's answer to an error from the layer, and the same report in all three runs. Yet the picture is the same
picture, byte for byte (the same checksum in all six runs), and passes every check. The reports are validation layer
1.4.357's, on lavapipe. Your framework's messenger lets each reported call go on (it returns `VK_FALSE`), so the
dispatch is still recorded and runs, and the run fails at its end, on the count of errors. On the course's GPU one dispatch
runs to its end before the next begins: Lesson 68, Step 3 measured a read after a missing barrier finding the right
values every time. Another GPU may start the meter while the scene is still being written; the layer checks what the
command buffer allows by the specification, not what this GPU happens to do.

**Reading a report.** The layer's words have four parts, and together they name the barrier that is missing:

1. **Where it was found:** `vkCmdDispatch()`, the second command of the pair, the one that reads.
2. **What kind:** `READ_AFTER_WRITE`, a read after a write with nothing ordering the two.
3. **What was touched, and by whom:** the image, by its view and its place in the set, "descriptor binding 0 ... from
   descriptor set 0", which in App A is the hdr image; and the pipeline that read it, by its name, `[meter]`. Buffers
   are named the same way, `VkBuffer ...[tiles]`: the names App A gives its objects are what make a report readable.
4. **The two accesses, and their stages:** a read, `SHADER_STORAGE_READ` at `COMPUTE_SHADER`, after a write,
   `SHADER_STORAGE_WRITE` at the same stage. These are the barrier's four masks, read off: the source side is the
   earlier write's stage and access, the destination side this read's (Lesson 68, Step 1).

The other two barriers between dispatches, left out:

@terminal renders/repeat.out 29-47

@terminal renders/repeat.out 58-76

Without "tiles", two reports at the second level's dispatch, both `WRITE_AFTER_WRITE`: on the tiles and on the mean.
The second level only reads the tiles and only writes the mean, but the meter is one shader for both levels: its code
stores to the tiles (level 0) and to the mean (level 1), and loads the tiles (level 1), chosen at run time by the push
constant. The layer reads the instructions, not the push constant, so it counts every meter dispatch as reading the
tiles and writing both buffers ([Lesson 68](lesson:68#step-4), Step 4, its case 12). That is why App A's barrier
"tiles" makes the first level's writes visible to writes as well as to reads. Without "mean", the exposure reads the
mean and the tiles with nothing after the second level's writes, which by that reading include the tiles too: two
`READ_AFTER_WRITE`, at the exposure's dispatch, `[expose]`. Each report names the buffer, the second and third runs
reported the same (lines 48 to 57 and 77 to 86), and the picture again passed every check, byte for byte the same.

The fourth, the barrier at the end of each round of the meter's tree, is of the other kind:

@terminal renders/repeat.out 87-95

Exit code 0, no report, and three of the picture's four checks failed, the same way in all three runs. The fourth, the
last tile's square, came out 92 where it should be 90 (`renders/tree_model.out`, below): inside the check's tolerance
of 2.

@image 71a-reference.png,71a-mistake-tree.png Left, App A with every barrier in place. Right, the same app with the barrier at the end of each round of the meter's tree left out: the layer reported nothing, and the picture is too dark, its inset of the meter's tiles almost flat, grey.

The layer reads the command buffer: which dispatch reads and writes which image or buffer, and which barriers stand
between them. What the invocations of one group do among themselves, in shared memory, is not in the command buffer,
and the layer says nothing about it. Here the picture saw what the layer could not. Why the sum came out wrong, and
the same every run, is what [Lesson 58](lesson:58#step-3), Step 3 measured for its tree without the [[barrier]] in the
loop, "about half of each sum, the same in every run" for 64 values; what fits, for App A's 256:

@figure tree_race

Worked out again from App A's README, in numpy, with the scene stored as half floats as hdr stores it, both ways: the
whole tree, and the 48 entries the figure leaves lane 0, at both levels (`renders/tree_model.py`; it printed
`renders/tree_model.out`):

@terminal renders/tree_model.out

The sky's pixel exact and every square of the inset within 1 of the picture, both ways: the reading fits the picture
the race made, level by level. It also shows the README's scene is the one App A draws.

So each detector is blind where the other sees. A race put in on purpose is how to know which of them sees a race:
App A has four, one at a time, and each was seen here, by the layer or by the picture, but never by both.

## Step 6 · Measured: what each mistake looks like {background}

App B's races are all of the second kind, inside a group, and its picture is Step 1's detector, drawn: four rings of 64
lanterns, one ring a group and one lantern a lane, each lantern green when its lane read nothing wrong in 200 trials
and red when it did. Rings 0 to 2 run the subject; ring 3 is a **control**, whose subject publishes a wrong value on
purpose, so every read it makes is wrong on any GPU, race or none: a run in which the detector must count everything.
App B's `--mistake` leaves out one `barrier()` of the shader: the subject's, the detector's own, or the one before the
count is read. Each, with App B's report of what it counted:

@image 71b-reference.png,71b-mistake-subject.png,71b-mistake-detector.png,71b-mistake-total.png Every barrier in place; without the subject's barrier; without the detector's own; without the barrier before the count is read. The middle of each ring is its count: green for none, red for some; gold in the control when it counted all 12800 reads, purple when not.

@terminal renders/repeat.out 117-123

@terminal renders/repeat.out 138-144

@terminal renders/repeat.out 159-165

Without the subject's barrier, 7 lanterns a ring, 1400 wrong reads, the lanes of Step 2: 7, 15, 23, 31, 39, 47, 55. The
grey band inside the lanterns shows which subgroup each lane ran in, `gl_SubgroupID`, and every red lantern is the last
lane of a band: the race shows where the course's GPU's subgroups meet. Without the detector's own barrier, lane 63, 199
times in each ring: the race that is not there, of Step 4. Without the barrier before the count is read, every lantern
is right and the control's count is 1600, not 12800: 8 lanes' worth of 200, one subgroup's. What fits, as in Step 2:
the first subgroup reads the count before the others have added theirs. Each of the three made the same report and the
same picture, byte for byte, in three runs (`renders/repeat.out`, lines 96 to 179).

Then each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every
line of what was said is in `renders/appvariants.out`). A run marked "with `--mistake`" is the race put in on purpose,
made with that mistake in the code. Every run is `RunApps`' five stages, with the reference framework
(`frgtools/refapp.sh`); the `--mistake` rows add the option to the app's command line, which `RunApps` itself never
does (Step 7):

| Run | Lesson | The change | Where the run stops | The checks that fail |
|---|---|---|---|---|
| `--mistake scene` | 71 | the barrier "scene" left out | stage 4 | a `READ_AFTER_WRITE` |
| `--mistake tiles` | 71 | the barrier "tiles" left out | stage 4 | two `WRITE_AFTER_WRITE` |
| `--mistake mean` | 71 | the barrier "mean" left out | stage 4 | two `READ_AFTER_WRITE` |
| `--mistake tree` | 71 | the tree's barrier left out | stage 5, 1 of 4 | the exposure, the first tile, the sun's glow |
| a01, with `--mistake tree` | 71 | the define asked for as `DROP_TREE_BARRIERS`, a name the shader never tests | passes, 4 of 4 | none: the race was never put in |
| a02 | 71 | the test of `--mistake` turned round for "scene": left out unless asked for | stage 4 | a `READ_AFTER_WRITE`, with no option given |
| a10 | 68 | "scene" waits at `FRAGMENT_SHADER` | stage 4 | a `READ_AFTER_WRITE` |
| a11 | 68 | "tiles" makes the writes visible to reads only | stage 4 | two `WRITE_AFTER_WRITE` |
| a12 | 68 | "mean" with no source access | stage 4 | two `READ_AFTER_WRITE` |
| a13 | 68 | the picture blitted from `GENERAL` | stage 4 | a layout error and a `READ_AFTER_WRITE` at the blit |
| a14 | 68 | "tiles" from `ALL_COMMANDS` and `MEMORY_WRITE` to `ALL_COMMANDS` and both memory accesses | passes, 4 of 4 | none: right, and wider than it must be |
| a20 | 58 | the tree's barrier inside the `if` | passes, 4 of 4 | none: Step 10 |
| a21 | 58 | the tree from stride 64 | stage 5, 0 of 4 | all four |
| a22 | 58 | each invocation's 2 by 2 pixels not spread over the tile | stage 5, 2 of 4 | the sun's glow, the last tile |
| a23 | 58 | the mean over the 256 tiles, not the pixels | stage 5, 0 of 4 | all four |
| a24 | 58 | 255 groups at level 0 | stage 5, 3 of 4 | the last tile |
| a25 | 58 | no barrier after the values go into shared memory | stage 5, 0 of 4 | all four |
| a26 | 58 | no barrier in the meter at all | stage 3 | "The meter's tree waits at its barriers" |
| a27 | 58 | the tiles declared `float sum[256]` | stage 4 | a validation error, making the meter's shader module |
| `--mistake subject` | 71 | the subject's barrier left out | stage 5, 3 of 5 | ring 0, ring 1 |
| `--mistake detector` | 71 | the detector's own barrier left out | stage 5, 3 of 5 | no race that is not there, ring 1 |
| `--mistake total` | 71 | the barrier before the count is read left out | stage 5, 4 of 5 | the control's 12800 |
| b01 | 71 | the detector reads the lane's own cell | passes, 5 of 5 | none |
| b01, with `--mistake subject` | 71 | the same, and the subject's race | passes, 5 of 5 | none: the race is not seen |
| b02 | 71 | the values not stamped with the trial | passes, 5 of 5 | none |
| b02, with `--mistake subject` | 71 | the same, and the subject's race | stage 5, 3 of 5 | ring 0, the control's 12800: 7 wrong reads in ring 0, none in rings 1 and 2 |
| b03 | 71 | the count added to with a plain `+=` | stage 3 | "The count is added to atomically" |
| b04 | 71 | the detector compares with what the subject publishes, offset and all | stage 5, 3 of 5 | the control's two |
| b10 | 57 | the cells declared without `shared` | stage 5, 1 of 5 | four: all but the control's lantern |
| b11 | 57 | one group dispatched, not four | stage 5, 3 of 5 | the control's two |
| b12 | 57 | the count never set to 0 | passes, 5 of 5 | none |
| b13 | 57 | the reset's barrier inside `if (lane == 0u)` | passes, 5 of 5 | none |
| b14 | 57 | a group of 32 lanes | stage 5, 3 of 5 | ring 1, the control's 12800 |
| b15 | 57 | no `barrier()` in the detector at all | stage 3 | "The subject and the detector wait at their barriers" |
| b20 | 62 | every lane adds its subgroup's sum | stage 3 | "One lane of each subgroup adds its sum" |
| b21 | 62 | `subgroupInclusiveAdd` for `subgroupAdd` | stage 5, 4 of 5 | the control's 12800 |
| b22 | 62 | no `subgroupAdd`: the chosen lane adds its own count only | stage 3 | "Each subgroup adds its lanes' counts in one operation" |
| b23 | 62 | the device never asked about its subgroups | passes, 5 of 5 | none: Step 14 |
| b30 | 26 | no barrier from the detector's writes to the host's read | passes, 5 of 5 | none: Step 20 |

The lessons are those each mistake belongs to: this lesson's (71), and the older ones the apps use.

Every check of both apps fails for at least one mistake aimed at it, and each older lesson's mistakes are caught: by a
check of the picture, at stage 3, or at stage 4, where the layer reports every barrier between dispatches that was
missing or wrong here (a02, a10 to a13). Nine mistakes pass every stage, in ten runs (b01 is run twice), and each is a
lesson of its own:

- **Right, but more than needed:** a14 waits for everything; correct, and on a GPU that runs work side by side, slower.
- **Undefined behaviour this GPU runs right:** a20 and b13, a `barrier()` that only some invocations reach. Lesson
  57, Step 3 quoted the rule; the specification leaves what happens undefined.
- **True here, not promised:** b12, a count never set to 0, started at 0 because shared memory held 0 (Lesson 57, Step
  5 measured it holding other values); b23 and b30, because this GPU has every subgroup operation and memory the CPU
  sees as soon as it is written ([Lesson 16](lesson:16#step-5), Step 5).
- **A detector that cannot see:** a01 is the injection broken, b01 and b02 the detector. With every barrier in place
  all three pass, as a working app does, so `RunApps` cannot tell them apart. Only the run with the race put in on
  purpose can: there a01 and b01 still pass, where App A and App B fail, and b02 counts 7 wrong reads where App B
  counts 1400, its other 1393 reads of a value one trial old finding a number equal to the right one (Step 3).

That last group is this lesson. A race detector, or a race put in to test one, is checked both ways: it must find the
race put in, and find none where there is none. `RunApps` makes the run with none; the runs with a race are yours
(Step 21).

# Part 2 · Where the code goes

## Step 7 · Two apps: six files and five {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/71a/Source/` (new) | `main.cpp`, `LightMeter.hpp`, `LightMeter.cpp`, `Shaders/meter.comp`, `Shaders/scene.comp`, `Shaders/expose.comp` | 8 to 13 |
| `Apps/71b/Source/` (new) | `main.cpp`, `Lanterns.hpp`, `Lanterns.cpp`, `Shaders/detector.comp`, `Shaders/rings.comp` | 14 to 20 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its option, its checks) and
`expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21), as Lesson 56's two are: `Setup` makes what every frame
uses, `ExecuteIteration` records and submits one frame, and `main.cpp` runs the class. Each app also uses two older
lessons, where it needs them:

- App A uses [Lesson 68](lesson:68) (a barrier between two dispatches, each of its four masks right, and what the
  layer's synchronization checks say when one is missing) and [Lesson 58](lesson:58) (a tree in shared memory, in two
  levels, a [[barrier]] at the end of every round).
- App B uses [Lesson 57](lesson:57) (shared memory is one group's, and `barrier()` is reached by every invocation of
  the group or by none) and [Lesson 62](lesson:62) (each subgroup sums its lanes' counts in one operation, and one lane
  of it adds the sum with one atomic).

Each app also has an option of its own, `--mistake`, which names one barrier to leave out. `RunApps` never passes it:
`RunApps 71` runs both apps as they are, App A and then App B, each through the five stages of [Lesson
56](lesson:56#step-6), Step 6, and every stage must pass. The second run of each, with a race put in on purpose, is
yours to make: start the app built in `Apps/71a/Build` (Windows: `Apps\71a\Build\app.exe --mistake tree`; Linux:
`Apps/71a/Build/app --mistake tree`). It writes its log and its picture into `Apps/71a/Output`, and the course's
`shadertool` checks that picture against the app's checks, as `RunApps` does at stage 5:

```
shadertool.bat --check-image Apps\71a\Output\LightMeter_frame0000.png --spec Apps\71a\expected.spec
```

(Linux: `./shadertool.sh` and `/`). Step 21 says which runs to make. Run `RunApps.bat 71a` (Linux: `./RunApps.sh 71a`)
before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, its option, and the night {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `LightMeter.hpp` and `LightMeter.cpp`. The class
`Apps::LightMeter` has one option of its own, `--mistake`, whose value is one of five names, `none` by default, read
into a member before `Setup`. `Setup` makes the device; each frame clears the whole target to the night, `1B2033`, and
leaves it in the layout the framework expects. A name not among the five stops the run before `Setup`, with the
parser's sentence and exit code 2; a device that cannot be made, or a submission that fails, comes back as an error.

@idea
1. **The class, and one line of `main`.** As in Lesson 56: `main.cpp` hands the class to `FRG::Framework::Run`, which
   makes it, reads the command line, calls `Setup` once and `ExecuteIteration` once a frame.
2. **An option with a fixed set of values.** `AddChoiceOption` (`Framework/App.hpp`) ties `--mistake` to a member,
   through a table of names and values written in the constructor. The values are an `enum class`, `Mistake`, one for
   each barrier that may be left out and `None`. Underneath it is your parser's `AddChoice` ([Lesson
   10](lesson:10#step-8), Step 8, whose own example is an option named `mistake`): a name not in the table is refused
   before `Setup`. The default is `none`, the app as it must be, since `RunApps` passes no option.
3. **`Setup` as named steps.** `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs a list of named steps and stops
   at the first that fails. The first makes the device from a `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step
   16) that asks for `ComputeOperations()`: all four of App A's passes are dispatches.
4. **A frame that clears.** The target starts every frame in `UNDEFINED`; `TransitionImage` ([Lesson
   26](lesson:26#step-14), Step 14) [[moves]] it to `TRANSFER_DST_OPTIMAL`, a layout a clear may write in;
   `vkCmdClearColorImage` writes the night; the last [[move]] leaves it in `FinalLayout()`; one `Submit`.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `LightMeter.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::LightMeter`.
2. `LightMeter.hpp`: the class `LightMeter`, final, in the namespace `Apps`, derived from `FRG::Framework::App`: a
   constructor, `Setup` and `ExecuteIteration`; a public enum class `Mistake` with `None`, `Scene`, `Tiles`, `Mean` and
   `Tree`; a member `mistake_`, `Mistake::None`.
3. `LightMeter.cpp`: the constructor passes `"LightMeter"` and a one-line brief to `App`, then calls
   `AddChoiceOption()` with the name `"mistake"`, a line of help, a table of the five names (`"none"`, `"scene"`,
   `"tiles"`, `"mean"`, `"tree"`) with their values, the member, and the default `"none"`.
4. `Setup`: return `RunSteps` of one step, `"device"`: make a `DeviceFeatureSet`, call its `ComputeOperations()`, and
   return `CreateDevice` given the set, moved in.
5. `ExecuteIteration`: begin the frame's command buffer, for one submission; move the target from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with `TransitionImage`; clear it with
   `vkCmdClearColorImage` to `Colour::FromHex()` of `0x1B2033`, as a clear colour, over its one level and one layer.
6. Move it to the target's `FinalLayout()`; end the command buffer; return what the frame's `Submit` returns.

@rules
the class `Apps::LightMeter`, in `Source/LightMeter.hpp` and `Source/LightMeter.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README's "Files" asks for these names. The name given to `App`, `"LightMeter"`, also names the log and the capture, `LightMeter_frame0000.png`, which Step 7's `shadertool` command reads.
the option `--mistake`, with the five names `none`, `scene`, `tiles`, `mean` and `tree`, default `none` | the README. `RunApps` runs the app without it: the default must be the app with every barrier in place. The other four are Step 21's runs.
a name not among the five refused before `Setup` | `AddChoiceOption` (`Framework/App.hpp`). Measured: `--mistake nothing` ends the run with exit code 2 and "InvalidArgument: --mistake must be one of none, scene, tiles, mean or tree, got "nothing"", and `--help` lists the five (`renders/options.sh`, `renders/options.out`).
a device with `ComputeOperations()` | every pass is a compute dispatch: the set asks that the queue family can also dispatch (`Devices/DeviceFeatureSet.hpp`). The frame is submitted to the graphics family's queue (`Frame::Submit`), which the blit of Step 12 needs.
the target moved to `TRANSFER_DST_OPTIMAL` before the clear | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (Vulkan 1.4.357, `VUID-vkCmdClearColorImage-imageLayout-01394`); the framework starts every frame with the target in `UNDEFINED`.
the target left in `FinalLayout()`; one `Submit` a frame | the framework reads the target from that layout after the frame, and "ExecuteIteration must Submit exactly once" (`Framework/App.hpp`).

@checks Stage 3 first looks for `Source/Shaders/meter.comp`, which Step 10 writes: no check is read until then.

@hint
Lesson 56's App A, Step 8, is this step's device and clear, with another name and colour. The option is new:
`AddChoiceOption` in `Framework/App.hpp` takes a `ChoiceTable<Mistake>`, a vector of pairs of a name and a value,
which can be written in place as a braced list of `{"none", Mistake::None}` and the rest. The trap: `DeviceFeatureSet` cannot be copied, so make it, call
`ComputeOperations()` on it, then `std::move` it in.

@pseudo
main(argc, argv): return Run<Apps::LightMeter>(argc, argv)

enum class Mistake { None, Scene, Tiles, Mean, Tree };   mistake_ = None

LightMeter(): App("LightMeter", "A harbour at dusk, exposed by ...")
    AddChoiceOption("mistake", "The one barrier to leave out ...",
        { "none": None, "scene": Scene, "tiles": Tiles, "mean": Mean,
          "tree": Tree }, mistake_, "none")

Setup: return RunSteps("Setup", { "device": features; ComputeOperations()
                                  return CreateDevice(move(features)) })

ExecuteIteration(frame): begin cb
    target: UNDEFINED -> TRANSFER_DST; clear to FromHex(0x1B2033)
    target: TRANSFER_DST -> FinalLayout(); end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 10 writes.

## Step 9 · The images, the buffers, and their set {quick}

@job
Three more steps of `Setup`. `"images"` makes the scene's image, hdr: 512 by 512, `R16G16B16A16_SFLOAT`, storage; and
the picture: 512 by 512, `R8G8B8A8_UNORM`, storage and transfer source. `"buffers"` makes the tiles, a storage buffer
of 256 `float`s, and the mean, a storage buffer of one `float`. `"set"` makes one set layout of four bindings for the
compute stage, a pool for one set, the set, and writes the four into it. Each object is named. A failure comes back as
it was.

@idea
1. **Light needs a format that holds more than 1.** The scene is light, and the sun is 40 where the night sky is
   0.01: `R16G16B16A16_SFLOAT`, half floats, which the shaders see as `rgba16f`. A `UNORM` image would store every
   value above 1 as 1, and the meter would measure another picture.
2. **The picture is what is shown.** `R8G8B8A8_UNORM`, written by the exposure and blitted onto the target, for the
   reason Lesson 56, Step 3 gave: with a window the target has no storage usage ([Lesson 37](lesson:37#step-16),
   Step 16). So storage, for the shader, and transfer source, for the blit.
3. **Two buffers only the GPU touches.** The meter writes each tile's sum, then the mean; the exposure reads both.
   `BufferBuilder` ([Lesson 15](lesson:15#step-10), Step 10) with storage usage, in the memory it chooses by default.
4. **One set for the three pipelines.** Every pass binds the same set, and each shader declares the bindings it uses:
   `DescriptorSetLayoutBuilder` and `DescriptorAllocatorBuilder` ([Lesson 30](lesson:30#step-11), Steps 11 and 18),
   `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Step 11). The two images are written in `GENERAL`, the layout a storage image is
   used in.
5. **Names, for the reports.** `SetDebugName` on each builder: the layer's reports name the buffers by them, as Step 5
   showed (`[tiles]`, `[mean]`).

@plan
1. `LightMeter.hpp`: members `hdr_` and `picture_` (an `std::optional` of `Resources::Image`), `tiles_` and `mean_`
   (of `Resources::Buffer`), `setLayout_` and `sets_` (of `Descriptors::DescriptorSetLayout` and
   `Descriptors::DescriptorAllocator`), `set_` (a `VkDescriptorSet`); the functions `MakeImages`, `MakeBuffers` and
   `MakeSet`.
2. `Setup`: three more steps after `"device"`: `"images"`, `"buffers"` and `"set"`.
3. `MakeImages`: `ImageBuilder` with extent 512 by 512, `VK_FORMAT_R16G16B16A16_SFLOAT`, usage
   `VK_IMAGE_USAGE_STORAGE_BIT`, the name `"hdr"`, built into `hdr_`; on failure, return it. Then the picture:
   `VK_FORMAT_R8G8B8A8_UNORM`, usage storage and `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`, the name `"picture"`, into
   `picture_`.
4. `MakeBuffers`: `BufferBuilder` with the size of 256 floats, usage `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, the name
   `"tiles"`, into `tiles_`; then the size of one float, the same usage, `"mean"`, into `mean_`.
5. `MakeSet`: a set layout of four bindings, all `VK_SHADER_STAGE_COMPUTE_BIT`: 0 `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`,
   1 and 2 `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`, 3 `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`; an allocator of one set a pool,
   two storage images and two storage buffers a set; a set allocated; each failure returned.
6. `DescriptorWriter`: `WriteImage` at 0 with the hdr image's `View()`, no sampler, `VK_IMAGE_LAYOUT_GENERAL`, storage
   image; `WriteBuffer` at 1 with the tiles and at 2 with the mean, offset 0, `VK_WHOLE_SIZE`, storage buffer;
   `WriteImage` at 3 with the picture; `Update` the set.

@rules
hdr: 512 by 512, `VK_FORMAT_R16G16B16A16_SFLOAT`, storage | the shaders' `rgba16f`; values above 1 kept. 512 by 512 is the picture the meter's 16 by 16 tiles of 32 by 32 cover exactly.
the picture: 512 by 512, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer source | Vulkan 1.4.357: the exposure stores to it ("the imageView member of each element of pImageInfo must have been created with the VK_IMAGE_USAGE_STORAGE_BIT usage flag set", `VUID-VkWriteDescriptorSet-descriptorType-00339`), and the blit reads it ("srcImage must have been created with the VK_IMAGE_USAGE_TRANSFER_SRC_BIT usage flag set", `VUID-vkCmdBlitImage-srcImage-00219`).
the tiles: 256 floats; the mean: one float; both storage buffers | one sum a tile, then one mean; Vulkan 1.4.357: "the buffer member of each element of pBufferInfo must have been created with the VK_BUFFER_USAGE_STORAGE_BUFFER_BIT usage flag set" (`VUID-VkWriteDescriptorSet-descriptorType-00331`).
the set: 0 a storage image, 1 and 2 storage buffers, 3 a storage image, compute stage | what the three shaders declare (Steps 10 and 11). Vulkan 1.4.357: "If a resource variable is declared in a shader and layout is not VK_NULL_HANDLE, the corresponding descriptor set in layout must match the shader stage" (`VUID-VkComputePipelineCreateInfo-layout-07988`), and "... must match the descriptor type" (`VUID-VkComputePipelineCreateInfo-layout-07990`).
the images written with `VK_IMAGE_LAYOUT_GENERAL` | the layout each is in while a dispatch uses it (Step 12).
the names `"hdr"`, `"picture"`, `"tiles"` and `"mean"` | the layer's reports name what they are about by them (Step 5). Checked only by reading it.

@checks Still stage 3: the shader the spec names is Step 10's.

@hint
Lesson 56's App A made its card the same way (its Step 9), and its set (its Step 11). `BufferBuilder` is in
`Resources/Buffer.hpp`, beside `HostBuffer`; its `SetSize` takes bytes: `256 * sizeof(float)`. One allocator for one set
needs room for what the set holds: two of each type here.

@pseudo
MakeImages:
    hdr_ = ImageBuilder: 512 x 512, R16G16B16A16_SFLOAT, STORAGE, "hdr"
    picture_ = ImageBuilder: 512 x 512, R8G8B8A8_UNORM,
               STORAGE | TRANSFER_SRC, "picture"            (each failure)
MakeBuffers:
    tiles_ = BufferBuilder: 256 * sizeof(float), STORAGE_BUFFER, "tiles"
    mean_  = BufferBuilder: sizeof(float), STORAGE_BUFFER, "mean"
MakeSet:
    setLayout_ = 0 STORAGE_IMAGE, 1 STORAGE_BUFFER, 2 STORAGE_BUFFER,
                 3 STORAGE_IMAGE, all COMPUTE
    sets_ = 1 set a pool, 2 STORAGE_IMAGE, 2 STORAGE_BUFFER a set
    set_ = sets_.Allocate(setLayout_)
    write: 0 hdr view GENERAL, 1 tiles, 2 mean, 3 picture view GENERAL

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, so the new steps first run at Step
10.

## Step 10 · The meter's shader, and its pipeline {think}

@job
`Source/Shaders/meter.comp`, new: the light meter, a tree in shared memory in two levels, in one shader. Level 0 sums
`log(0.0001 + luminance)` over each tile of 32 by 32 pixels, one group a tile, and writes the tile's sum; level 1 sums
the 256 tiles' sums in one group and writes their mean over the picture's pixels. A push constant says which level. And
a `Setup` step `"pipelines"` that builds its pipeline, compiled with the define `DROP_TREE_BARRIER` when `--mistake
tree` was asked for. The frame does not dispatch it yet (Step 13).

@idea
1. **What a meter sums.** The exposure (Step 13) brings the picture's typical brightness to mid-grey. Its arithmetic
   mean would be the sun's: one pixel of 40 outweighs a thousand of 0.01. The mean of the logarithms, the geometric
   mean once `exp` is taken, weighs every pixel by how many times brighter it is; the 0.0001 keeps the logarithm of
   black finite. Luminance is light weighed by the eye: `0.2126 r + 0.7152 g + 0.0722 b`.
2. **Two levels.** A group's `barrier()` holds that group only ([Lesson 57](lesson:57#step-3), Step 3), so a sum over
   many groups has two levels ([Lesson 58](lesson:58#step-6), Step 6). Level 0: 256 groups, one a tile, each invocation
   2 by 2 pixels, so 256 invocations cover a tile's 1024. Level 1: one group, one invocation a tile. Between the two, a
   barrier of the command buffer (Step 13).
3. **The tree.** Each invocation puts its value into its entry of a shared array of 256 floats, then a `barrier()`.
   Then rounds of stride 128, 64, down to 1: the invocations below the stride add the entry a stride on to their own,
   and every invocation of the group then waits at a `barrier()`, outside the `if`, before the next round reads what
   this one wrote ([Lesson 58](lesson:58#step-2), Steps 2 and 3). Invocation 0 ends with the sum.
4. **One shader, two levels.** A push constant, `level`, says where the values come from (the picture, or the tiles)
   and where the sum goes (the group's tile, or the mean, divided by 512 by 512). The pipeline declares its range with
   `AddPushConstantRange` ([Lesson 21](lesson:21#step-20), Step 20); Step 13 records the value.
5. **A barrier that can be taken out.** The round's `barrier()` sits inside `#ifndef DROP_TREE_BARRIER`. The shader as
   written always has it, and that is what stage 3 compiles and checks. `SetShader` takes defines with the file
   ([Lesson 21](lesson:21#step-25), Step 25), each one a macro of the compiler ([Lesson 21](lesson:21#step-9), Step 9),
   so the app compiles the shader without that one `barrier()` only when `--mistake tree` asks for it.

@figure levels

@plan
1. GLSL version 450; local size 256 along x. Set 0: binding 0, `rgba16f`, `readonly`, an `image2D`, the hdr image;
   binding 1, a std430 buffer `Tiles` holding a runtime array of floats, `sum`; binding 2, a std430 buffer `Mean`
   holding one float, `logMean`; a push-constant block holding one `uint`, `level`. A shared array of 256 floats.
2. A function `LogLuminance` of a pixel: `imageLoad()` its light, take the `dot()` with the three weights, add 0.0001,
   return the `log()`.
3. `main`: the lane is the local invocation [[id]]'s x, the group the workgroup [[id]]'s x. At level 0, the tile's corner
   is 32 times (the group modulo 16, the group divided by 16); the pixel is the corner plus 2 times (the lane modulo 16,
   the lane divided by 16); the value is the sum of `LogLuminance` of it and of its neighbours one to the right, one
   down, and one both. At level 1 the value is the tiles' entry at the lane.
4. Store the value into the shared array at the lane; `barrier()`.
5. For the stride from 128, halved each round while above 0: if the lane is below the stride, add the entry at the
   lane plus the stride to the lane's own; then `barrier()`, inside a test that `DROP_TREE_BARRIER` is not defined.
6. If the lane is 0: at level 0, write the shared entry 0 into the tiles at the group; at level 1, write it divided by
   512 times 512 into the mean.
7. In the C++: the member `meter_` (an `std::optional` of `Pipelines::Pipeline`), the function `MakePipelines` and the
   `Setup` step `"pipelines"`. In it, a vector of `Shaders::ShaderDefine`, holding `DROP_TREE_BARRIER` with the value
   `"1"` only when the member is `Mistake::Tree`.
8. `ComputePipelineBuilder`: `SetShader` of `ShaderPath()` of `"Shaders/meter.comp"` and the defines;
   `AddDescriptorSetLayout` of the set layout; `AddPushConstantRange` for the compute stage, offset 0, the size of a
   `uint32_t`; `SetDebugName` of `"meter"`; built into `meter_`, a failure returned. If the member is not
   `Mistake::None`, log a line at Info saying a barrier is left out on purpose. Return success.

@rules
the file `Source/Shaders/meter.comp`, local size 256 | the spec's `shader` line names it for stage 3; one group is a tile's 256 invocations at level 0, and the 256 tiles at level 1.
binding 1 a runtime array, `float sum[]`, not `float sum[256]` | measured: declared `float sum[256]`, the same type as the shared `float part[256]`, this machine's compiler (libshaderc1 2023.8, `renders/sized_array.out`) gave both one type, with the buffer's array stride, and the layer (1.4.357) reported an error making the module: "All variables must have valid explicit [[layout]] decorations" (`VUID-StandaloneSpirv-None-10684`, in the 1.4.357 specification; not in 1.3.275's). Your framework's messenger lets the call go on, so the app runs to its end, and then fails on that error: stage 4 stops (run a27; the layer's words are in `renders/sized_array.out`). Another shaderc may keep the two types apart; `float sum[]` is right with any.
`log(0.0001 + dot(light, (0.2126, 0.7152, 0.0722)))` | the README's meter: every check of the picture reads a number that rests on it.
at level 0, invocation i of group g reads the 2 by 2 pixels at `32 × (g % 16, g / 16) + 2 × (i % 16, i / 16)` | the 256 invocations cover the tile's 1024 pixels, each once. Measured: without the 2, each tile measures the quarter at its corner, its pixels read up to four times, and the two checks of the brighter tiles fail; the night's corner is so even that its own square still passes (run a22).
a `barrier()` after the values go into shared memory | the first round reads entries other invocations wrote. Measured: without it, the first round adds entries other invocations have not written yet, and all four checks of the picture fail (run a25).
each round ends with a `barrier()`, outside the `if`, around which `#ifndef DROP_TREE_BARRIER` stands, and nothing else | stage 3's "The meter's tree waits at its barriers" looks for `OpControlBarrier`. Measured: without the round's barrier, three of the four checks of the picture fail, and the layer says nothing (Step 5, run `--mistake tree`); inside the `if`, where only the invocations that add reach it, which is undefined behaviour ([Lesson 57](lesson:57#step-3), Step 3), every stage passes (run a20): this GPU runs it right, as Lesson 58, Step 3 measured for its tree. Checked only by reading it.
the stride from 128 down to 1 | 128 is half of 256. Measured: from 64, the upper half of the entries is never added, and all four checks of the picture fail (run a21).
level 1 divides by 512 × 512, the picture's pixels | the mean of the logarithm over the whole picture. Measured: divided by 256, the tiles, the mean is a thousand times too far below 0, the exposure enormous, the picture and the inset white, and all four checks fail (run a23).
the define `DROP_TREE_BARRIER` given only with `--mistake tree`, spelt as the shader tests it | measured: given as `DROP_TREE_BARRIERS`, the shader keeps its barrier, and the run with `--mistake tree` passes every check: the race was never put in (run a01).

@checks The shader passes stage 3, and the app runs. Nothing dispatches the meter yet, and the target is still the night, so every check of the picture fails.

@hint
Lesson 58's App A has the same tree, with `max` where this one adds (its Step 12). `gl_LocalInvocationID.x` is the lane
and `gl_WorkGroupID.x` the group. A push constant block is `layout(push_constant) uniform Level { uint level; } meter;`.
The trap is the buffer's array: write `float sum[];`.

@pseudo
#version 450
layout: local size x 256
binding 0: rgba16f readonly image2D hdr
binding 1: std430 buffer Tiles { float sum[]; } tiles
binding 2: std430 buffer Mean { float logMean; } mean
push_constant: uint level
shared float part[256]

LogLuminance(p): return log(1e-4 + dot(imageLoad(hdr, p).rgb, weights))

main: lane = local id x; group = workgroup id x
    if level == 0: p = 32 * (group % 16, group / 16) + 2 * (lane % 16,
                       lane / 16); value = LogLuminance of p, p + (1, 0),
                       p + (0, 1), p + (1, 1), added
    else: value = tiles.sum[lane]
    part[lane] = value; barrier()
    for stride = 128; stride > 0; stride /= 2:
        if lane < stride: part[lane] += part[lane + stride]
        #ifndef DROP_TREE_BARRIER: barrier()
    if lane == 0: level 0: tiles.sum[group] = part[0]
                  level 1: mean.logMean = part[0] / (512 * 512)

MakePipelines:
    defines = mistake_ == Tree ? { DROP_TREE_BARRIER = "1" } : none
    meter_ = ComputePipelineBuilder:
             SetShader(ShaderPath("Shaders/meter.comp"), defines),
             set layout, push range COMPUTE 0..4, name "meter"
    if mistake_ != None: log "a race on purpose: ..."

@mine

@seen

## Step 11 · Two shaders: the scene and the exposure {think}

@job
Two more shaders, `Source/Shaders/scene.comp` and `Source/Shaders/expose.comp`, and their pipelines, built in `Setup`
beside the meter's. The scene writes the harbour at dusk in light into hdr, one invocation a pixel. The exposure, in a
first form, scales the light by a fixed exposure of 1, squeezes it into 0 to 1, encodes it and stores it into the
picture. Nothing dispatches them yet: Step 12 records the frame. A shader that does not compile stops `Setup` with the
compiler's message.

@idea
1. **A scene worth measuring.** A sky from night at the top to the sun's glow at the horizon, a sun of 40, a row of
   houses with lit windows, the sea with the sun's path on it: light from under 0.01 to 40, the range a meter is for.
   Every number is the README's.
2. **The exposure, the last step to the screen.** `1 - exp(-exposure × light)` takes any light, however bright, to
   below 1, and brightens the dark in proportion; then the sRGB curve ([Lesson 46](lesson:46#step-2), Step 2),
   because the picture is `UNORM` and stores the numbers it is given. Until the meter measures (Step 13), the exposure
   is 1, and the picture will be darker than it should be.
3. **Each shader declares only what it uses.** Both bind the one set of Step 9: the scene binding 0, `writeonly`; the
   exposure binding 0, `readonly`, and binding 3, `writeonly`. The set layout holds all four bindings, and each
   pipeline is built with it.
4. **Built in `Setup`.** `ComputePipelineBuilder` compiles each shader when the app starts ([Lesson 21](lesson:21#step-9),
   Step 9), so a mistake in either shows before the first frame, in the log, and stage 4 stops.

@plan
1. `scene.comp`: GLSL version 450; local size 16 by 16; binding 0, `rgba16f`, `writeonly`, `image2D`, hdr. A function
   `Hash` of a `uint`, as the README writes it. In `main`, the pixel from the global invocation [[id]], its centre the
   pixel plus 0.5, and the light by the README's rules for the sky, the sun, the houses and the sea; `imageStore()` it
   with alpha 1.
2. `expose.comp`, first form: local size 16 by 16; binding 0, `rgba16f`, `readonly`, hdr; binding 3, `rgba8`,
   `writeonly`, the picture. A function `Encode`, the sRGB curve on three channels. In `main`: the exposure is 1; the
   light is `imageLoad()` of hdr at the pixel; store `Encode` of 1 less `exp()` of minus the exposure times the light,
   alpha 1.
3. `LightMeter.hpp`: members `scene_` and `expose_` (an `std::optional` of `Pipelines::Pipeline`).
4. `MakePipelines`: before the meter's, the scene's pipeline from `"Shaders/scene.comp"`, the set layout, the name
   `"scene"`; after it, the exposure's from `"Shaders/expose.comp"`, `"expose"`; each failure returned.

@rules
the scene's numbers: the README's, and its hash | the checks' expected colours come from this scene; another scene is another picture, and other numbers. `renders/tree_model.py` works the scene out again from the README alone and gets App A's picture (Step 5).
`1 - exp(-exposure × light)`, then the sRGB curve | the README's; the picture is `UNORM` and stores what it is given.
the scene's binding 0 `rgba16f`, the exposure's 0 `rgba16f` and 3 `rgba8`, as Step 9's set says | each shader's bindings must be in the pipeline's set layout, for its stage (`VUID-VkComputePipelineCreateInfo-layout-07988`) and of the type it declares (`VUID-VkComputePipelineCreateInfo-layout-07990`).

@checks Nothing new: the pipelines are built, and the frame still only clears.

@hint
`scene.comp` is the README's description, line by line. Its `Hash` is the last five operations of the hash in App 62b's
README (`h ^= h >> 16; h *= 0x7feb352d;` and the three after), here on one `uint`. `imageLoad` of an `rgba16f` image
gives a `vec4`.

@pseudo
scene.comp: binding 0 rgba16f writeonly image2D hdr; local size 16 x 16
    p = global id .xy; c = vec2(p) + 0.5
    the sky, the sun, the houses (above row 330); the sea (below)
    imageStore(hdr, p, vec4(light, 1))
expose.comp: binding 0 rgba16f readonly hdr; binding 3 rgba8 writeonly
    exposure = 1.0                                  (until Step 13)
    shown = 1 - exp(-exposure * imageLoad(hdr, p).rgb)
    imageStore(picture, p, vec4(Encode(shown), 1))
MakePipelines: scene_ = ComputePipelineBuilder: "Shaders/scene.comp",
                   set layout, "scene"                (then the meter's)
               expose_ = ... "Shaders/expose.comp", set layout, "expose"

@mine

@seen Still the night: the two pipelines are built in `Setup`, and nothing dispatches them yet.

## Step 12 · The frame: the scene, a barrier, the exposure, the picture on the target {think}

@job
The frame that uses the two shaders: both images to `GENERAL`; the scene's dispatch; the barrier "scene", unless
`--mistake scene`; the exposure's dispatch; the picture to `TRANSFER_SRC_OPTIMAL`; the target to
`TRANSFER_DST_OPTIMAL`; the picture blitted over all of it, in place of the clear; the target to its final layout.

@idea
1. **Every image in the layout its user expects.** A dispatch reads and writes hdr and the picture in `GENERAL`, the
   layout their descriptors name (Step 9). Both start every frame from `UNDEFINED`: the scene writes every pixel of
   hdr, and the exposure every pixel of the picture.
2. **The barrier "scene".** The exposure reads what the scene wrote, with another dispatch: a barrier of the command
   buffer between them, the scene's storage writes made available, at the compute stage, and visible to the next
   dispatch's storage reads, at the compute stage ([Lesson 68](lesson:68#step-1), Step 1; `RecordMemoryBarrier`,
   [Lesson 26](lesson:26#step-25), Step 25). It is recorded only when `--mistake` is not `scene`.
3. **The picture onto the target.** `TransitionImage` [[moves]] the picture to `TRANSFER_SRC_OPTIMAL`, and its barrier
   waits for the exposure's stores; the blit takes the picture's 512 by 512 onto the whole target, with
   `VK_FILTER_LINEAR`: at the default size each pixel is copied as it is.

@plan
1. `ExecuteIteration`, after beginning: move hdr and the picture from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_GENERAL`. `Bind()` the scene's pipeline, `vkCmdBindDescriptorSets` at
   `VK_PIPELINE_BIND_POINT_COMPUTE` with its `Layout()`, set 0, and `vkCmdDispatch` of 32 by 32 by 1 (a constant, 16,
   the two shaders' local size).
2. If the member is not `Mistake::Scene`: `RecordMemoryBarrier` from `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and
   `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`.
3. The exposure: bind its pipeline and the set, dispatch 32 by 32 by 1; move the picture from `GENERAL` to
   `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`.
4. The target, as before, to `TRANSFER_DST_OPTIMAL`; in place of the clear, one `VkImageBlit`, colour aspect, mip 0,
   layer 0, one layer on both sides, the source from 0, 0, 0 to 512, 512, 1, the destination from 0, 0, 0 to the
   target's width and height and 1; `vkCmdBlitImage` from the picture in `TRANSFER_SRC_OPTIMAL` to the target in
   `TRANSFER_DST_OPTIMAL`, `VK_FILTER_LINEAR`. Then the move to `FinalLayout()` and the submit, as they are.

@rules
hdr and the picture in `GENERAL` while a dispatch uses them | the layout their descriptors name (Step 9).
the barrier "scene": compute shader, shader storage write, to compute shader, shader storage read; left out only for `--mistake scene` | the exposure, and from Step 13 the meter, reads what the scene wrote. Measured: left out, the layer reports a `READ_AFTER_WRITE` and stage 4 stops (Step 5); waiting at `FRAGMENT_SHADER`, a stage no dispatch runs at, the same report, ending "it must allow these accesses at VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT" (run a10).
the picture to `TRANSFER_SRC_OPTIMAL` after the exposure, before the blit | the blit names that layout for its source, and the move's barrier makes the blit wait for the exposure's stores. Measured: left in `GENERAL`, stage 4 stops on two errors at the blit: the image is not in the layout the blit names, and a `READ_AFTER_WRITE` hazard, since nothing made the blit wait for the exposure (run a13).
the blit: the picture's 512 by 512 onto the whole target, `VK_FILTER_LINEAR` | the checks read the picture at the default 512 by 512, where each pixel is copied as it is.

@checks

@hint
The blit is Lesson 56's App A's (its Step 12) with the destination stretched to the target: `TargetWidth()` and
`TargetHeight()`. The order of the frame is Step 13's figure, without the meter.

@pseudo
ExecuteIteration: begin; hdr, picture: UNDEFINED -> GENERAL
    scene_.Bind; bind set; vkCmdDispatch(32, 32, 1)
    if mistake_ != Scene: RecordMemoryBarrier(COMPUTE, STORAGE_WRITE,
                                              COMPUTE, STORAGE_READ)
    expose_.Bind; bind set; vkCmdDispatch(32, 32, 1)
    picture: GENERAL -> TRANSFER_SRC
    target: UNDEFINED -> TRANSFER_DST; blit picture onto all of it, LINEAR
    target -> FinalLayout(); end; Submit

@mine

@seen The harbour, exposed at 1: darker than it will be, and with no inset yet, so every check of the picture still
fails.

## Step 13 · The meter in the frame: two more barriers {think}

@job
The meter's two dispatches go into the frame between the barrier "scene" and the exposure: level 0, 256 groups; the
barrier "tiles", unless `--mistake tiles`; level 1, one group; the barrier "mean", unless `--mistake mean`. And
`expose.comp` in its last form: the exposure is 0.18 over the meter's geometric mean, and the inset shows the meter's
tiles, each the tile's own mean luminance, exposed as the picture is.

@idea
1. **Level 0, after the scene.** The meter's pipeline and the set bound, the push constant 0 recorded with
   `vkCmdPushConstants`, 256 groups: one sum a tile.
2. **The barrier "tiles".** Level 1 reads the tiles level 0 wrote. Its source side is level 0's storage writes; its
   destination side is level 1's storage reads, and its storage writes too: the meter's one shader stores to the tiles
   and to the mean, each level choosing by the push constant, and the layer reads the instructions, not the push
   constant, so it counts level 1 as writing both (Step 5; [Lesson 68](lesson:68#step-4), Step 4, its case 12).
3. **Level 1, and the barrier "mean".** The push constant 1, one group; then the mean's writes made visible to the
   exposure's reads. The exposure reads hdr too, which the scene wrote three dispatches before: the barrier "scene"
   already made those writes visible to the compute stage's reads after it, and the exposure is one of them. The layer
   agrees: App A as it is runs with no report (Step 5).
4. **Mid-grey.** The exposure is `0.18 / exp(mean)`: the picture's geometric mean luminance comes out at 0.18, a
   photographer's mid-grey, whatever the scene's light.
5. **The meter made visible.** The inset, in the bottom right corner, is 16 by 16 squares of 6 pixels, each the grey
   of its tile's own mean luminance, `exp(sum / 1024)`, exposed and encoded as the picture is: the scene as the meter
   sees it. A check can then read a tile's sum, which is not otherwise in the picture.

@figure frame_a

@plan
1. In `ExecuteIteration`, after the barrier "scene": `Bind()` the meter's pipeline; bind the set at the compute bind
   point; a `uint32_t` level of 0, given with `vkCmdPushConstants` for the compute stage, offset 0, its size; dispatch
   256 by 1 by 1.
2. If the member is not `Mistake::Tiles`: `RecordMemoryBarrier` from `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and both
   `VK_ACCESS_2_SHADER_STORAGE_READ_BIT` and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`.
3. The level 1, `vkCmdPushConstants` again; dispatch 1 by 1 by 1. If the member is not `Mistake::Mean`: the barrier
   from the compute stage's storage writes to its storage reads.
4. `expose.comp`: bindings 1 and 2, the same blocks as the meter's, `readonly` here; constants `kKey` 0.18, `kInset` (400, 400)
   and `kSquare` 6. The exposure is `kKey` over `exp()` of the mean.
5. After the light is loaded: the pixel's place in the inset is the pixel less `kInset`. If it is within 2 pixels
   outside the 96 by 96 inset or inside it, the light is black, the frame; if inside, the tile is that place divided
   by `kSquare`, and the light is a grey of `exp()` of the tiles' entry at the tile's y times 16 plus its x, over 1024.

@rules
level 0 after the barrier "scene", 256 groups; level 1 one group | one group a tile, then one for the tiles. Measured: 255 groups at level 0, tile 255 is never summed: its square is 241 where it should be 90, and only "The last tile is measured" fails (run a24).
the push constant recorded before each dispatch, for the compute stage, offset 0, 4 bytes | a dispatch reads the push constants recorded before it, within the range its pipeline's [[layout]] declares (Step 10). Level 1 needs its own 1 recorded before its dispatch.
the barrier "tiles": compute storage write to compute storage read and write; left out only for `--mistake tiles` | level 1 reads the tiles; by the layer's reading of the meter's instructions, which store to both, it writes the tiles and the mean as well. Measured: left out, two `WRITE_AFTER_WRITE` reports and stage 4 stops (Step 5); with the read alone, the same two reports, ending "it must allow VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT accesses" (run a11); with `ALL_COMMANDS` and `MEMORY_WRITE` to `ALL_COMMANDS` and `MEMORY_READ` and `MEMORY_WRITE`, every stage passes (run a14): right, and wider than it must be, which Lesson 66's `BarrierIsOverbroad` finds; here, checked only by reading it.
the barrier "mean": compute storage write to compute storage read; left out only for `--mistake mean` | the exposure reads the mean and the tiles. Measured: left out, two `READ_AFTER_WRITE` reports (Step 5); with no source access, the stages wait but no write is made available, and the same two reports (run a12).
the exposure `0.18 / exp(mean)` | "The exposure comes from the whole picture's mean" reads the sky at (100, 40): 46, 50, 90.
the inset: (400, 400), 16 by 16 squares of 6, a black frame of 2; square (x, y) the grey `exp(tiles[y × 16 + x] / 1024)`, exposed and encoded | the three checks of the tiles read squares (0, 0), (8, 6) and (15, 15) at their centres: 52, 209 and 90.

@checks

@hint
`vkCmdPushConstants` takes the pipeline's `Layout()`, the stage, an offset, a size and a pointer: a local `uint32_t`
set to 0, then to 1, works for both. In GLSL, `all(greaterThanEqual(a, b))` asks "every component of a is at least
b's", and `lessThan` likewise.

@pseudo
after the barrier "scene":
    meter_.Bind; bind set; level = 0
    vkCmdPushConstants(.., 4 bytes, &level)
    vkCmdDispatch(256, 1, 1)
    if mistake_ != Tiles: RecordMemoryBarrier(COMPUTE, STORAGE_WRITE,
                              COMPUTE, STORAGE_READ | STORAGE_WRITE)
    level = 1; vkCmdPushConstants(...); vkCmdDispatch(1, 1, 1)
    if mistake_ != Mean: RecordMemoryBarrier(COMPUTE, STORAGE_WRITE,
                                             COMPUTE, STORAGE_READ)
    (Step 12: the exposure, the picture onto the target)
expose.comp:
    exposure = 0.18 / exp(mean.logMean)
    q = p - (400, 400)
    if q within (-2, -2) .. (97, 97): light = black
        if q within (0, 0) .. (95, 95): t = q / 6
            light = vec3(exp(tiles.sum[t.y * 16 + t.x] / 1024))

@mine

@seen

## Step 14 · App B: the app, its option, and the subgroups asked {think}

@job
App B's three C++ files, in a first form that runs: `main.cpp`, `Lanterns.hpp`, `Lanterns.cpp`, the class
`Apps::Lanterns`. Its option `--mistake` is one of `none`, `subject`, `detector` and `total`, `none` by default.
`Setup` makes the device, then asks it about its subgroups: its compute shaders must have the subgroup operations basic
and arithmetic, or the app stops, `NotSupported`; it logs the subgroup size. Each frame clears the target to the night,
`141A2E`, and leaves it in its final layout.

@idea
1. **The same shape as App A.** One line of `main`, a class derived from `App`, an option chosen from a table (Step
   8), `Setup` as `RunSteps` with the device first, a frame of one command buffer and one `Submit`.
2. **Ask before you use.** The detector will sum with `subgroupAdd` and choose a lane with `subgroupElect`. Arithmetic
   is one of the optional kinds of subgroup operation ([Lesson 62](lesson:62#step-1), Step 1), so the app asks first.
   The device answers in `VkPhysicalDeviceSubgroupProperties`, chained behind `VkPhysicalDeviceProperties2` and filled
   by `vkGetPhysicalDeviceProperties2`: the stages that have subgroup operations, which operations, and the subgroup
   size ([Lesson 62](lesson:62#step-10), Step 10). `SubgroupOps::FromMask` turns the operations' mask into flags that
   can be asked whether they contain both.
3. **Log the size.** On the course's GPU it is 8 ([Lesson 62](lesson:62#step-1), Step 1), and Step 6 showed the race following it: the log line is the first
   thing to read when a picture of yours differs from this page's.

@plan
1. `main.cpp` runs `Apps::Lanterns`, as App A's runs `Apps::LightMeter`.
2. `Lanterns.hpp`: the class `Lanterns`, final, in the namespace `Apps`, derived from `FRG::Framework::App`: a
   constructor, `Setup`, `ExecuteIteration`; a public enum class `Mistake` with `None`, `Subject`, `Detector` and
   `Total`; the member `mistake_`, `Mistake::None`.
3. `Lanterns.cpp`: the constructor passes `"Lanterns"` and a brief, and calls `AddChoiceOption()` with `"mistake"`, a
   line of help, the four names and values, the member and the default `"none"`.
4. `Setup`: `RunSteps` with `"device"`, as App A's, then `"subgroups"`: a `VkPhysicalDeviceSubgroupProperties` and a
   `VkPhysicalDeviceProperties2`, each with its sType, the second's `pNext` pointing at the first; call
   `vkGetPhysicalDeviceProperties2` with the device's `PhysicalHandle()`.
5. If the compute stage is not among the supported stages, or `SubgroupOps::FromMask()` of the supported operations
   does not contain both `SubgroupOp::Basic` and `SubgroupOp::Arithmetic`, return `Failed` with
   `ErrorCode::NotSupported` and a sentence. Otherwise log the subgroup size at Info and return success.
6. `ExecuteIteration`: begin; the target to `TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage` to `Colour::FromHex()` of
   `0x141A2E`; the target to `FinalLayout()`; end; `Submit`.

@rules
the class `Apps::Lanterns` in `Lanterns.hpp` and `Lanterns.cpp` | the names in the README's "Files"; `RunApps` builds every `.cpp` of `Source/`. `"Lanterns"` also names the log and the capture, `Lanterns_frame0000.png`.
the option `--mistake`: `none`, `subject`, `detector`, `total`, default `none` | `RunApps` runs the app without it: the default is the app with every barrier. The others are Step 21's runs.
compute shaders with the subgroup operations basic and arithmetic, asked before anything uses them | a shader that uses an operation the device lacks is not a valid shader for it. The course's GPU has all eight kinds ([Lesson 62](lesson:62#step-10), Step 10), so no run here takes the other way: measured, without the question, every stage passes (run b23). Checked only by reading it.
the target's layouts, the clear, one `Submit` | as App A's (Step 8).

@checks Stage 3 waits for `Source/Shaders/detector.comp`, which Step 15 writes.

@hint
Lesson 62's App A asked the same question, with a second structure besides (its Step 10). `SubgroupOps` and
`SubgroupOp` are in `Devices/PhysicalDevice.hpp`. A step written in place as a lambda that returns `Failed(...)` on
one path and `Ok()` on another needs both to be `Result<void>`, which they are.

@pseudo
main: return Run<Apps::Lanterns>(argc, argv)
enum class Mistake { None, Subject, Detector, Total };   mistake_ = None
Lanterns(): App("Lanterns", ...); AddChoiceOption("mistake", ...,
    { "none": None, "subject": Subject, "detector": Detector,
      "total": Total }, mistake_, "none")
Setup: RunSteps("Setup", {
    "device":    as App A's
    "subgroups": subgroups = VkPhysicalDeviceSubgroupProperties{sType}
                 properties = VkPhysicalDeviceProperties2{sType,
                                                  pNext = &subgroups}
                 vkGetPhysicalDeviceProperties2(PhysicalHandle(),
                                                &properties)
                 if no COMPUTE in supportedStages, or not FromMask(
                    supportedOperations).Contains(Basic | Arithmetic):
                     return Failed(NotSupported, "...")
                 log "subgroups of <subgroupSize> lanes"; return Ok() })
ExecuteIteration: as App A's Step 8, the night 0x141A2E

@mine

@seen Stopped at stage 3: the spec names `Shaders/detector.comp`, which Step 15 writes.

## Step 15 · The detector's shader: the subject and the detector {think}

@job
`Source/Shaders/detector.comp`, new, in a first form: 64 lanes a group, 4 groups, one a ring. In each of 200 trials
every lane publishes its number plus the trial's into its cell of shared memory (the subject), waits at the subject's
`barrier()`, reads its neighbour's cell and counts, in a variable of its own, every read that is not the neighbour's
number plus the trial's (the detector), and waits at the detector's own `barrier()`. Group 3 is the control: its
subject adds 1000 to every value it publishes. After the trials each lane writes its count and its subgroup into the
record, a buffer at set 0, binding 0.

@idea
1. **Step 1's detector, drawn.** The trials, the stamp and the neighbour are Part 1's (Steps 1 to 3). Each lane keeps
   its own count, in a variable no other lane touches: no race, and no atomic, until the counts are added up (Step 17).
2. **A control.** A detector that counts nothing may be working, or blind. Group 3's subject publishes a wrong value on
   purpose: every one of its 64 lanes' 200 reads is wrong on any GPU, race or none, so its count must be 12800. That
   is the run that does not need a race to show.
3. **Each barrier in its own `#ifndef`.** The subject's barrier inside `#ifndef DROP_SUBJECT_BARRIER`, the detector's
   inside `#ifndef DROP_DETECTOR_BARRIER`, as App A's tree (Step 10). The shader as written has both; Step 16 makes
   the app compile it with the define `--mistake` names.
4. **The record.** What the rings will draw (Step 18), in one buffer: each lane's count and `gl_SubgroupID`, 256 of
   each, and each group's total, 4, which Step 17 fills. `writeonly`: the detector only writes it.
5. **Every invocation reaches every barrier.** The loop runs 200 times in every lane, and no lane returns early: each
   `barrier()` is reached by the whole group ([Lesson 57](lesson:57#step-3), Step 3).

@figure detector_b

@plan
1. `detector.comp`: GLSL version 450, the extension `GL_KHR_shader_subgroup_basic` required; local size 64. Set 0,
   binding 0: a `writeonly` std430 buffer `Record` with `uint` arrays `wrong` of 256, `subgroup` of 256 and `total`
   of 4. Constants: 64 lanes, 200 trials, the control 3, the wrong value 1000. A shared array `cell` of 64 `uint`s.
2. `main`: the lane, the group; the offset is 1000 in the control group and 0 in the others.
3. A count, 0. For each trial: the lane's cell gets the lane plus the trial plus the offset; `barrier()`, inside a test
   that `DROP_SUBJECT_BARRIER` is not defined; the neighbour is the lane plus 1, modulo 64; if its cell is not the
   neighbour plus the trial, add 1 to the count; `barrier()`, inside a test that `DROP_DETECTOR_BARRIER` is not
   defined.
4. Write the count into `wrong` and `gl_SubgroupID` into `subgroup`, both at the group times 64 plus the lane.

@rules
the file `Source/Shaders/detector.comp`, local size 64, 4 groups | the spec's `shader` line; one lane a lantern, one group a ring. Measured: with a group of 32, lane 31 reads cell 32, which no lane writes: 200 wrong reads a ring, the control counts 6400, and two checks fail (run b14).
the cells `shared`, 64 `uint`s | the subject's values pass between lanes through them: shared memory is the group's ([Lesson 57](lesson:57#step-1), Step 1). Measured: declared without `shared`, each invocation has an array of its own, and the neighbour's cell it reads is one it never wrote: 12799 wrong reads in every ring, and four checks fail (run b10).
the publish: lane plus trial plus 1000 in group 3, plus 0 elsewhere | the stamp makes a read too early a wrong value (Step 3), and the control's 1000 makes every read wrong. Measured: not stamped, every check passes with every barrier in place; with the subject's race, ring 0 counts 7 wrong reads where the stamped detector counts 1400, and rings 1 and 2 none (runs b02): Step 3's blindness, in this app.
the read: cell (lane + 1) % 64, compared with (lane + 1) + trial | the neighbour's right value, whatever the subject published. Measured: compared with what the subject publishes, offset and all, the control counts nothing and its two checks fail (run b04); reading the lane's own cell, every check passes, and passes again with the subject's race, where the right detector fails two (runs b01): a detector that cannot see a race, which only the second run can tell, and only on a GPU where the race shows.
the subject's `barrier()` after the publish, and the detector's at the end of the trial, each in its own `#ifndef` | stage 3's "The subject and the detector wait at their barriers" looks for `OpControlBarrier`. Measured: without the detector's, lane 63 counts 199 in every ring and "The detector reports no race that is not there" fails (Step 6, run `--mistake detector`).
the count a variable of the lane's own | no other lane writes it: no race, and no atomic needed for it.
`gl_SubgroupID` written for each lane | the rings draw it (Step 16): no check reads it, since it differs from GPU to GPU.


@checks Stage 3 stops: the count is not added up yet, so three of its four checks fail (Step 17 adds them).

@hint
`gl_SubgroupID` needs `#extension GL_KHR_shader_subgroup_basic : require`. `barrier()` is Lesson 57's; the loop's two
of them are the subject's and the detector's, in that order.

@pseudo
#version 450, GL_KHR_shader_subgroup_basic; local size x 64
binding 0: writeonly std430 buffer Record { uint wrong[256];
           uint subgroup[256]; uint total[4]; } record
shared uint cell[64]
main: lane, group; offset = group == 3 ? 1000 : 0
    wrong = 0
    for trial in 0 .. 199:
        cell[lane] = lane + trial + offset
        #ifndef DROP_SUBJECT_BARRIER: barrier()
        other = (lane + 1) % 64
        if cell[other] != other + trial: wrong += 1
        #ifndef DROP_DETECTOR_BARRIER: barrier()
    record.wrong[group * 64 + lane] = wrong
    record.subgroup[group * 64 + lane] = gl_SubgroupID

@mine

@seen

## Step 16 · The detector's record, pipeline and dispatch {think}

@job
The C++ side of the detector: the record's buffer, a set of one binding, the detector's pipeline, compiled with the
define `--mistake` names, if any, and its dispatch, 4 groups, in each frame. A failure to make any of them comes back
as it was.

@idea
1. **One struct, laid out twice.** The C++ `Record` is the shader's block: two arrays of 256 `uint32_t` and one of 4,
   2064 bytes, as std430 lays out arrays of `uint` (4 bytes apart). Sized from the same counts, 4 groups of 64 lanes.
2. **A buffer and a set**, as App A's (Step 9): `BufferBuilder` with storage usage, a set layout of one storage
   buffer, an allocator, the set, the buffer written into it.
3. **The define `--mistake` names.** `SetShader` takes defines with the file ([Lesson 21](lesson:21#step-25), Step 25):
   `DROP_SUBJECT_BARRIER`, `DROP_DETECTOR_BARRIER` or `DROP_TOTAL_BARRIER` (Step 17's), at most one, logged so the run
   says it was asked for.
4. **One dispatch a frame**, before the target is touched: 4 groups of 64, one a ring.

@plan
1. `Lanterns.cpp`: in the unnamed namespace, the counts of groups and lanes, 4 and 64, and a struct `Record`, the
   shader's block: two arrays of 256 `uint32_t` and one of 4.
2. `Lanterns.hpp`: members `record_` (an `std::optional` of `Resources::Buffer`), `setLayout_`, `sets_`, `set_` and
   `detector_`, as App A's; the functions `MakeResources`, `MakeSet` and `MakePipelines`.
3. `MakeResources`: `BufferBuilder`, the size of `Record`, storage usage, the name `"record"`, into `record_`.
   `MakeSet`: a set layout with binding 0 a storage buffer for the compute stage; an allocator of one set, one storage
   buffer; the set; the buffer written at 0, offset 0, the size of `Record`.
4. `MakePipelines`: a vector of `Shaders::ShaderDefine`, with `DROP_SUBJECT_BARRIER`, `DROP_DETECTOR_BARRIER` or
   `DROP_TOTAL_BARRIER`, value `"1"`, for `Subject`, `Detector` and `Total`, none for `None`; if it is not empty, log
   the define's name. `ComputePipelineBuilder` from `"Shaders/detector.comp"` with the defines, the set layout, the
   name `"detector"`, into `detector_`.
5. `Setup`: the steps `"resources"`, `"set"` and `"pipelines"`. `ExecuteIteration`, after beginning: bind the
   detector's pipeline and the set, and `vkCmdDispatch` of 4 by 1 by 1.

@rules
the record: `wrong[256]`, `subgroup[256]`, `total[4]`, `uint`, std430; the C++ `Record` the same | the rings read the same block; 2064 bytes on both sides.
the set: binding 0, a storage buffer, compute stage | what the detector declares, for its stage and of its type (`VUID-VkComputePipelineCreateInfo-layout-07988` and `VUID-VkComputePipelineCreateInfo-layout-07990`); the buffer made with storage usage (`VUID-VkWriteDescriptorSet-descriptorType-00331`).
one define at most, the one `--mistake` names, spelt as the shader tests it | a misspelt define leaves the barrier in, and the run with `--mistake` passes: the race was never put in (App A's run a01).
4 groups | one a ring. Measured: one group, rings 1 to 3 are drawn from entries of the record nothing wrote, which read 0 here, and the control's two checks fail (run b11).

@checks Still stage 3: the shader's count is Step 17's.

@hint
The `switch` over `mistake_` with one `push_back` a case is the plainest way to choose the define. The struct's arrays
can be sized from the constants: `uint32_t wrong[kGroups * kLanes];`.

@pseudo
Record { uint32_t wrong[4 * 64]; subgroup[4 * 64]; total[4]; }
MakeResources: record_ = BufferBuilder: sizeof(Record), STORAGE_BUFFER,
               "record"
MakeSet: binding 0 STORAGE_BUFFER, COMPUTE; 1 set; written with record_
MakePipelines:
    switch mistake_: Subject -> DROP_SUBJECT_BARRIER = "1"; Detector,
                     Total likewise; None -> none
    if any: log "a race on purpose: ... built with <name>"
    detector_ = ComputePipelineBuilder: "Shaders/detector.comp",
                defines, set layout, "detector"
ExecuteIteration, after begin: detector_.Bind; set; vkCmdDispatch(4, 1, 1)

@mine

@seen

## Step 17 · The count: a subgroup's sum, and one atomic each {think}

@job
`detector.comp`, its count. A shared `uint`, the group's total, set to 0 by lane 0 before the trials, with a
`barrier()` every lane reaches. After the trials, each subgroup sums its lanes' counts with `subgroupAdd`, and the one
lane `subgroupElect` chooses adds that sum to the total with `atomicAdd`; then a `barrier()`, inside `#ifndef
DROP_TOTAL_BARRIER`, before lane 0 writes the total into the record.

@idea
1. **A count that starts at 0.** Shared memory holds whatever was there ([Lesson 57](lesson:57#step-5), Step 5), and
   Vulkan does not promise 0: lane 0 sets the total, and a `barrier()` that every lane reaches makes the 0 seen before
   any lane adds to it.
2. **A subgroup's sum in one operation.** `subgroupAdd(wrong)` gives every lane of the subgroup the sum of its lanes'
   counts ([Lesson 62](lesson:62#step-3), Step 3), taken where every lane is, outside any `if`.
3. **One lane adds it, atomically.** Every lane holds the same sum: if every lane added it, the total would be the
   subgroup's size times too large. `subgroupElect()` is true in one lane of the subgroup; that lane adds with
   `atomicAdd`, because lanes of different subgroups may add at once, and a plain add can lose one of them (Step 4
   measured exactly that). One atomic a subgroup ([Lesson 62](lesson:62#step-6), Step 6), and the total is the same
   whatever the subgroups' size.
4. **Every add before the read.** Lane 0 reads the total after a `barrier()`, which every subgroup reaches only after
   its add. In its own `#ifndef`: `--mistake total` leaves it out.

@plan
1. The extension `GL_KHR_shader_subgroup_arithmetic`, required; a shared `uint`, `total`.
2. At the start of `main`, after the offset: if the lane is 0, set the total to 0; then `barrier()`, outside the `if`.
3. After the loop: the sum is `subgroupAdd()` of the count; if `subgroupElect()`, `atomicAdd()` the sum to the total;
   then `barrier()`, inside a test that `DROP_TOTAL_BARRIER` is not defined.
4. After the two writes of each lane: if the lane is 0, write the total into the record's `total` at the group.

@rules
lane 0 sets the total to 0, then a `barrier()` outside the `if` | shared memory does not start at 0, and every invocation of the group must reach the same `barrier()`. Measured: never set, every stage passes here, shared memory having held 0 (run b12), which Vulkan does not promise; with the `barrier()` inside the `if`, undefined behaviour, every stage passes too (run b13). Both checked only by reading them.
`subgroupAdd` of the lane's count, outside any `if` | stage 3's "Each subgroup adds its lanes' counts in one operation" looks for `OpGroupNonUniformIAdd`. Measured: `subgroupInclusiveAdd` in its place, the elected lane, the first, holds only its own count, and the control's total is 1600: "The control counts every read: 12800" fails (run b21).
inside `if (subgroupElect())`, `atomicAdd` of the sum to the total | stage 3 looks for `OpGroupNonUniformElect` and `OpAtomicIAdd`. Measured: every lane adding, stage 3 stops, with no `OpGroupNonUniformElect` (run b20); a plain `+=`, stage 3 stops, with no `OpAtomicIAdd` (run b03).
a `barrier()` after the adds, before lane 0 reads the total, in its own `#ifndef` | measured: without it, the control's total is 1600, one subgroup's, and "The control counts every read: 12800" fails (Step 6, run `--mistake total`).
lane 0 writes the total into the record at the group | the rings read it (Step 18).

@checks Stage 3 passes, and the app runs. Nothing reads the record yet, and the target is the night, so every check of the picture fails.

@hint
`subgroupAdd` and `subgroupElect` are Lesson 62's App B's counting, there into a buffer and here into shared memory;
`atomicAdd` works on a shared `uint` as on a buffer's.

@pseudo
#extension GL_KHR_shader_subgroup_arithmetic : require
shared uint total
main: ... offset
    if lane == 0: total = 0
    barrier()
    (Step 15: the 200 trials, wrong)
    sum = subgroupAdd(wrong)
    if subgroupElect(): atomicAdd(total, sum)
    #ifndef DROP_TOTAL_BARRIER: barrier()
    (Step 15: wrong and gl_SubgroupID into the record)
    if lane == 0: record.total[group] = total

@mine

@seen

## Step 18 · The rings' shader, its picture and its pipeline {think}

@job
`Source/Shaders/rings.comp`, new: one invocation a pixel of the picture, 512 by 512, `R8G8B8A8_UNORM`, which it draws
from the record: four rings of 64 lanterns, the subgroup band inside them and each ring's count in the middle. On the
C++ side, in `Setup`: the picture, its binding in the set, and the rings' pipeline. The frame is Step 19's.

@idea
1. **From a pixel to a lantern.** The picture is 2 by 2 squares of 256, one a ring: the square says the group. From the
   ring's centre, the distance says which band the pixel is in, and the angle which lane: `atan` of the pixel's offset,
   measured from straight up and clockwise, as a fraction of a turn, times 64.
2. **The colours say the counts.** A lantern is green when its lane read nothing wrong, and red, brighter the more it
   read wrong, out of 200. The band is two greys by `gl_SubgroupID`, so the subgroups show. The middle is the group's
   total: green for 0 or red in rings 0 to 2; gold for exactly 12800, purple otherwise, in the control.
3. **The set grows a binding.** The picture is binding 1, a storage image, written in `GENERAL`, as App A's (Step 9);
   both pipelines use the one set layout, each shader declaring what it uses.

@figure ring

@plan
1. `rings.comp`: local size 16 by 16; binding 0 the record, `readonly`, the same block; binding 1 the picture, `rgba8`,
   `writeonly`. Constants: 64 lanes, 200 trials, the control 3, pi. A function `Hex` that turns a `uint` of three bytes
   into a colour from 0 to 1.
2. `main`: the group is the pixel's y divided by 256 times 2, plus its x divided by 256. The offset is the pixel modulo
   256, plus 0.5, less 128 on both axes; the distance its `length()`; the turn the `fract()` of `atan()` of the offset's
   x and minus its y, over two pi, plus 1; the lane is the turn times 64, at most 63.
3. The colour is the night, `0x141A2E`. If the distance is at least 64 and below 110, and the fraction of the turn
   times 64 is above 0.08: green `0x3CC88C` when the lane's count is 0, else `mix()` of `0x803020` and `0xFF3B30` by
   the count, at most 200, over 200. Else if it is at least 52 and below 60: `0x8A93A8` for an even subgroup,
   `0x4A5268` for an odd one. Else if it is below 44: for the control, `0xF2C14E` when the total is 64 times 200, else
   `0x9B4DCA`; for the others, `0x3CC88C` when the total is 0, else `0xFF3B30`. `imageStore()` it, alpha 1.
4. `Lanterns.hpp`: members `picture_` (an `std::optional` of `Resources::Image`) and `rings_` (of
   `Pipelines::Pipeline`). `MakeResources`: the picture, 512 by 512, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer
   source, `"picture"`. `MakeSet`: binding 1, a storage image, in the set layout, the allocator and the writer, in
   `GENERAL`. `MakePipelines`: the rings' pipeline from `"Shaders/rings.comp"`, `"rings"`.

@rules
ring g in the square at (256 × (g % 2), 256 × (g / 2)), lane by the turn from straight up, clockwise, lanterns between 64 and 110 pixels out | the checks read lanterns at the angle (L + 0.5) / 64 of a turn, 87 pixels out: ring 0's lane 7 at (186, 64), ring 2's lane 63 at (124, 297), the control's lane 31 at (388, 471).
the colours as stored bytes, through `Hex` | the picture is `UNORM` and stores what it is given; the checks read 60, 200, 140 for green, 255, 59, 48 for a full red, 242, 193, 78 for gold.
the middles: rings 0 to 2 green for a total of 0; the control gold for exactly 12800 | "Ring 1 counts nothing" and "The control counts every read: 12800" read them at (384, 128) and (384, 384).
the picture: storage and transfer source; binding 1 a storage image | the rings store to it (`VUID-VkWriteDescriptorSet-descriptorType-00339`) and the blit reads it (`VUID-vkCmdBlitImage-srcImage-00219`).

@checks Nothing new: the rings' pipeline is built, and the frame does not dispatch it yet.

@hint
`atan(y, x)` in GLSL is the angle of (x, y); with `atan(d.x, -d.y)` the angle is measured from straight up (y grows
down in the picture) and grows clockwise. `fract(t + 1.0)` keeps a negative fraction of a turn between 0 and 1.

@pseudo
group = (p.y / 256) * 2 + p.x / 256
d = vec2(p % 256) + 0.5 - 128; r = length(d)
turn = fract(atan(d.x, -d.y) / (2 * pi) + 1)
lane = min(uint(turn * 64), 63)
i = group * 64 + lane; colour = night
if 64 <= r < 110 and fract(turn * 64) > 0.08:
    colour = wrong[i] == 0 ? green
             : mix(dark red, red, min(wrong[i], 200) / 200)
else if 52 <= r < 60: colour = subgroup[i] even ? light grey : dark grey
else if r < 44: control: total == 12800 ? gold : purple
                others:  total == 0 ? green : red
imageStore(picture, p, vec4(colour, 1))
C++: picture_ = ImageBuilder: 512 x 512, R8G8B8A8_UNORM, STORAGE |
                TRANSFER_SRC, "picture"; set: binding 1 STORAGE_IMAGE
     rings_ = ComputePipelineBuilder: "Shaders/rings.comp", "rings"

@mine

@seen Still the night: the rings' pipeline is built, and nothing dispatches it yet.

## Step 19 · The frame: the rings, and the picture on the target {think}

@job
The frame, all of it: after the detector's dispatch, a barrier from its writes to the rings' reads, the picture to
`GENERAL`, the rings' dispatch, the picture to `TRANSFER_SRC_OPTIMAL`, and the picture blitted over the whole target
in place of the clear.

@idea
1. **A barrier between two dispatches.** The rings read what the detector wrote: the compute stage's storage writes to
   its storage reads, as App A's barrier "scene" (Step 12).
2. **The picture onto the target.** As App A's (Step 12): `GENERAL` for the dispatch, `TRANSFER_SRC_OPTIMAL` for the
   blit, then the blit over the whole target.

@plan
1. `ExecuteIteration`, after the detector's dispatch: `RecordMemoryBarrier` from the compute stage's
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to its `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`; the picture from `UNDEFINED`
   to `GENERAL`; the rings' pipeline and the set bound; `vkCmdDispatch` of 32 by 32 by 1; the picture to
   `TRANSFER_SRC_OPTIMAL`.
2. The target, in place of the clear: App A's blit (Step 12), the picture's 512 by 512 onto all of it.

@rules
the barrier from the detector's storage writes to the rings' storage reads | the rings read the record the detector wrote, in another dispatch. No run here leaves it out, so what stage 4's synchronization checks would say of it was not measured: checked only by reading it.
the picture's layouts and the blit | as App A's (Step 12), for the same reasons.

@checks

@hint
Step 12's frame, with the detector and the rings where App A has the scene and the exposure.

@pseudo
after the detector's dispatch:
    RecordMemoryBarrier(COMPUTE, STORAGE_WRITE, COMPUTE, STORAGE_READ)
    picture: UNDEFINED -> GENERAL
    rings_.Bind; set; vkCmdDispatch(32, 32, 1)
    picture: GENERAL -> TRANSFER_SRC; (App A's blit onto the target)

@mine

@seen All five stages pass: the subject's rings are green, the control is red with its gold middle.

## Step 20 · The report {quick}

@job
App B's last part: after the last frame, the app reads the record on the CPU and logs one line a ring, its total, how
many lanes read wrong, and, when there are 1 to 16 of them, their numbers. The record's buffer goes into host-visible
memory; each frame ends with a barrier that makes the detector's writes available to the CPU; `Cleanup` reads it.

@idea
1. **The picture shows which lanes; the report says how many.** Step 6's numbers, 1400 by lanes 7 to 55, came from
   this report. Next to the picture, it is the detector's answer in words.
2. **Memory the CPU can read.** `SetMemory` of `HostCached` ([Lesson 11](lesson:11#step-5), Step 5): memory the CPU
   reads back well, which the allocator maps once, when it is made.
3. **The chain of a read-back.** A barrier from the detector's writes to the host's reads, recorded in the frame
   (`RecordHostReadBarrier`, [Lesson 26](lesson:26#step-15), Step 15); the framework's wait on the frame's fence; then
   `Invalidate`, for memory that is not coherent ([Lesson 16](lesson:16#step-4), Step 4). Only then is the read right.
4. **After the frames.** `Cleanup` runs once, after the last frame, with the device idle (`Framework/App.hpp`): the
   record then holds the last frame's counts.

@plan
1. `Lanterns.hpp`: `Cleanup`, an override.
2. `MakeResources`: the record's builder also gets `SetMemory()` of `GpuMemory::MemoryUsage::HostCached`.
3. `ExecuteIteration`, before ending the command buffer: `RecordHostReadBarrier` from
   `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`.
4. `Cleanup`: if there is no record, or its `MappedData()` is null, return success. `Invalidate()` it, returning a
   failure; read the mapped bytes as a `Record`.
5. For each of the 4 groups: count the lanes whose `wrong` is not 0, and gather their numbers; log at Info "ring", the
   group, ", the subject: " or, for the last, ", the control: ", the total, " wrong reads, by ", the count of lanes,
   " lane" or " lanes", and, for 1 to 16 lanes, a colon and their numbers, each after a space. Return success.

@rules
the record in `HostCached` memory | the CPU reads it through its mapping. On the course's GPU every memory type is host-visible and coherent ([Lesson 16](lesson:16#step-5), Step 5), so no run here can show the memory chosen wrong: checked only by reading it.
the host-read barrier after the detector's writes, in every frame; `Invalidate` before the read | Lesson 16's chain for a read-back. Measured: without the barrier every stage passes and the report is the same (run b30): the layer does not check the host's reads, and this GPU's memory is coherent. Checked only by reading it.
the report's words: `ring 0, the subject: 1400 wrong reads, by 7 lanes: 7 15 23 31 39 47 55` | Step 6 quotes them; no check reads the log.

@checks

@hint
`Resources::RecordHostReadBarrier` is in `Resources/Image.hpp`. In `Cleanup`, `static_cast<const Record*>` of
`MappedData()` gives the struct; `std::to_string` makes a lane's number text.

@pseudo
MakeResources: ... .SetMemory(HostCached) ... "record"
ExecuteIteration, before end:
    RecordHostReadBarrier(cb, COMPUTE, STORAGE_WRITE)
Cleanup:
    if no record_ or record_.MappedData() is null: return Ok()
    record_.Invalidate()                                (failure: return it)
    record = MappedData() as const Record*
    for group in 0 .. 3:
        lanes = the lanes with record.wrong[group * 64 + lane] != 0
        log "ring <g>, the subject: <total> wrong reads, by <n> lanes"
            ("the control" for group 3; ": 7 15 ..." when 1 to 16 lanes)
    return Ok()

@mine

@seen All five stages, as at Step 19. The log, `Output/RunApps/Lanterns.log`, now holds the report: 0 wrong reads in
each of rings 0 to 2, 12800 in the control.

# Run it

## Step 21 · Run it, both ways {quick}

```
REM Linux: ./RunApps.sh 71
RunApps.bat 71
```

**Done when** both apps pass all five stages, and then each race you put in on purpose shows. `RunApps` makes the
first run only. The second is yours, one run for each value of `--mistake`, each started as Step 7 says:

| Run | Exit code | What shows on the course's GPU | `shadertool` | Step |
|---|---|---|---|---|
| `Apps/71a/Build/app --mistake scene` | 1 | the layer's `READ_AFTER_WRITE` on the hdr image's view at the meter's dispatch | 4 of 4 passing | 5 |
| `... --mistake tiles` | 1 | two `WRITE_AFTER_WRITE`, `[tiles]` and `[mean]` | 4 of 4 passing | 5 |
| `... --mistake mean` | 1 | two `READ_AFTER_WRITE`, `[mean]` and `[tiles]` | 4 of 4 passing | 5 |
| `... --mistake tree` | 0 | no report | 1 of 4 passing | 5 |
| `Apps/71b/Build/app --mistake subject` | 0 | 1400 wrong reads a ring, lanes 7 to 55, each the last of a subgroup | 3 of 5 passing | 6 |
| `... --mistake detector` | 0 | 199 a ring, lane 63: a race that is not there | 3 of 5 passing | 6 |
| `... --mistake total` | 0 | the control's total 1600, not 12800 | 4 of 5 passing | 6 |

The exit code is in the last line each run prints, `Finished: ok, exit code 0` or `Finished: FAILED, exit code 1`;
`shadertool` is the command of Step 7, on the picture each run writes. Here the sense of every result is turned round:
a report, a FAILED check, "1 of 4 passing", is what you want to see. It is the race showing. A run that comes out
"4 of 4" or "5 of 5" with no report has not shown its race (App A's first three show theirs in the report, not the
picture). Both READMEs hold the same table.

Read each report, and each picture with `shadertool`, against Steps 5 and 6 (`renders/repeat.out` holds every one of
these runs, three times each). Then put nothing back: the option did the leaving out, and the code is as it was.

On your GPU, with the same layer (1.4.357 here) and the setting your framework turns on ([Lesson 37](lesson:37#step-14),
Step 14), App A's first three runs should give the same reports: the layer reads the command buffer, not the GPU.
Another layer version may report otherwise ([Lesson 68](lesson:68#step-4), Step 4). Its
pictures may not stay right: on a GPU that runs dispatches side by side, a read after a missing barrier can find old
values, sometimes. The last four runs depend on the GPU: without a `barrier()`, a lane's write and another lane's read
are a data race, which "Applications must ensure" never happens (the specification's memory model, "Data Race", Vulkan
1.4.357), and what such a read finds is up to the GPU. Here each race showed the same way in every run, which fits the course's GPU
running a group as subgroups of 8, one after another until a barrier (Step 6); with its subgroups made 4 wide
(`renders/width4.sh`):

@terminal renders/width4.out 1-30

At 4 lanes, every check still passes with every barrier in place, in both apps. The races [[moved]] with the subgroups:
App B's subject race shows at 15 lanes, 3, 7 and on to 59, the last of each subgroup of 4, 3000 wrong reads a ring; App
A's tree race made all four of its checks fail, the last tile too. A GPU that runs the group another way may let the write come first every time, and then there is no wrong read to
count. If a race does not show on yours, App B's control still does: its 12800 needs no race, so it shows that the
counting works. It cannot show that your detector reads its neighbour: a detector that reads its own cell passes every
check with every barrier in place, and passes again with the subject's race, where yours must fail (Step 6, runs b01).
On a GPU where the race does not show, nothing in these runs tells your detector from that one: read that line yourself
against Step 15's rule, the neighbour is the next lane.

`RunApps` was run here on Linux, with the course's GPU (lavapipe) and the course's reference framework in place of
yours (What you see now, at each step), and so were the runs with `--mistake`. None was run on Windows or on a hardware
GPU, and no window was opened: this machine has no display. The framework's `--headless_surface` runs the window path
on a surface with no screen; both finished apps on it, three frames each, each capture checked against its
`expected.spec` (`renders/window.sh`):

@terminal renders/window.out 1-14

@box At work
Stress tests are detectors of this kind: the same work run many times, with values that say which run wrote them, and
a count kept by something that cannot race with itself. Every such tool is checked both ways before it is trusted: it
must find a race put in on purpose, and must find none where there is none. A switch that puts a known race in, as
`--mistake` does, is how a team checks its detectors still see: the layer's synchronization checks for the races
between commands, a stress test for the races inside a shader, each blind where the other sees.
@end

# Where this shows up next

- [Lesson 72](lesson:72) is testing: stress and hazards: tests that run GPU work many times, at the edges of its
  sizes, and with the validation layer's synchronization checks on.
