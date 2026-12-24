lesson: 71
title: Finding a race on purpose
emoji: 🔎
kind: Shader
shape: 4
time: about three hours: ten minutes of warm-up, thirty of reading with measurements, then thirteen steps over two apps, each run both ways.

# Warm-up

One fixit from Lesson 70, about ten minutes. A colleague's second submission makes the layer report a hazard: before
you open a hint, say at which stage a dispatch reads what it reads.

@fixit 70a

# Before you start

@outcome
Two apps of yours, each with a race you can put in on purpose, and a way to see it. App A draws a harbour at dusk and
exposes it with a light meter, a sum over the whole picture in a tree. Its option `--mistake` leaves out one of four
barriers: the validation layer sees three of them, and only the picture sees the fourth. App B draws four rings of
lanterns, each lantern a lane that reads its neighbour's value 200 times and counts every wrong read. Its `--mistake`
leaves a `barrier()` out of the shader, and the race lights up the lanterns where the GPU's subgroups meet.

**Time:** about three hours. Ten minutes of warm-up, thirty of reading with measurements, then thirteen steps over two
apps, each run both ways.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A detector {background}

**What it is for.** A race inside one workgroup is easy to miss: it may show in some runs and not others, and the
validation layer cannot see it (Step 5). A **detector** is a shader that gives the race many chances and counts each one
it catches.

**Where it sits.** The race it looks for is Lesson 57's. Each lane (one invocation of the group) writes a value into its
own cell of shared memory, memory that only the invocations of one group share ([Lesson 57](lesson:57#step-1), Step
1). Then each lane reads its neighbour's cell. A `barrier()` between the write and the read makes every lane wait until
all have written ([Lesson 57](lesson:57#step-3), Step 3). This write, barrier and read is the **subject**: the code
under test. Without its barrier, a lane may read its neighbour's cell before the neighbour has written it.

@figure trial

One **trial** is one publish and one read. The detector runs 200 trials in each group. Each value a lane publishes is
its lane number plus the trial's number: the value is **stamped** with the trial.

**One read, by numbers.** Lane 7 reads lane 8's cell in trial 5. The right value is 8 + 5 = 13. If lane 8 has not
published yet, its cell still holds trial 4's value, 12: a wrong value, so the detector adds 1 to the group's count.
It adds with `atomicAdd`, an atomic add ([Lesson 57](lesson:57#step-8), Step 8), because many lanes may add at once.

## Step 2 · Measured: the subject right, and with its race {background}

The detector in plain Vulkan, against the subject as it should be, then without the subject's barrier. Five devices,
twenty runs on each, eight groups a run (`renders/measure71.cpp`, built and run by `renders/make.py`; what it printed
is `renders/make.out`):

@terminal renders/make.out 1-5

Right, nothing in 800 groups. With the race, every group of every run counted 1400 wrong reads: 7 a trial. Which lanes,
counted lane by lane (case 8):

@terminal renders/make.out 16-17

Lanes 7, 15, 23, 31, 39, 47 and 55, once a trial each. The course's GPU runs a group as subgroups of 8 lanes ([Lesson
57](lesson:57#step-4), Step 4). Each of these lanes is the last of a subgroup, and its neighbour is the first of the
next. What fits: the subgroups run one after another, so the next subgroup has not written yet when these 7 read.
Lane 63's neighbour, lane 0, is in the first subgroup, which has written already.

## Step 3 · Measured: a value that does not say when it was written {background}

The same race, every value the lane's number alone, the same in every trial:

@terminal renders/make.out 6-7

@figure stamp

A cell keeps the same value from trial to trial, so a read made too early still finds the right number. Only a read
before the cell's very first write can be wrong. {os|Here that showed in 16 of 100 runs, 7 wrong reads in each group that
counted. Case 9 (lines 18 to 79) is the same program run again, lane by lane. 14 of 100 runs counted: every device's
first run, in all 8 groups, always the same 7 lanes once each. 86 runs counted nothing. What fits: in a later run,
shared memory mostly still held the lane numbers an earlier run left there.|Here that showed in 31 of 100 runs, with at most 7 wrong reads in a group.
Case 9 (lines 18 to 61) is the same program run again, lane by lane. 33 of 100 runs counted, each in one to three of
its 8 groups, the same 7 lanes once each (twice without lane 31). 67 runs counted nothing. What fits: in most runs,
shared memory still held the lane numbers an earlier run left there.} Unstamped, those are the right values
([Lesson 57](lesson:57#step-5), Step 5 measured shared memory holding an earlier dispatch's values).

## Step 4 · Measured: the detector's own mistakes {background}

- A plain increment in place of `atomicAdd`.
- The detector's barrier at the end of a trial left out, against the subject right.
- A race whose wrong reads come eight at once (each lane reading the cell 8 lanes on), counted both ways:

@terminal renders/make.out 8-15

The plain increment counted all 1400 of the first race, but 1400 of the second race's 11200: one in 8. In the second
race all 8 lanes of a subgroup read wrong together. What fits: each read the count, added 1, and wrote the same number
back. A plain count is right only when no two lanes add at once.

Without its own barrier, the detector counted 199 in every group against a subject that is right. What fits: a lane
publishes the next trial's value before its neighbour has read this trial's, in every trial but the last. A detector
with a race of its own reports a race that is not there.

## Step 5 · Two detectors: the layer and the picture {background}

A race between two dispatches is another kind: one dispatch writes, the next reads, and no barrier of the command buffer
stands between them. The validation layer's synchronization validation finds those ([Lesson 26](lesson:26#step-2),
Step 2): where two accesses to one resource, one of them a write, have nothing ordering them, it reports a **hazard**.
`RunApps` runs it at stage 4. App A has three barriers between its four dispatches, and one inside the tree of its
meter. Its option `--mistake` leaves one out:

@figure frame_a

Each left out, three runs each, as you will make them: the finished App A started with the option, then its picture
checked against `Apps/71a/expected.spec` (every run in `renders/repeat.out`). Every barrier,
then the barrier "scene" left out:

@terminal renders/repeat.out 1-28

Without "scene": exit code 1, the same report in all three runs, yet the same picture byte for byte (the same checksum
in all six runs) passing every check. The report is validation layer 1.4.357's. Your framework's messenger lets each
reported call go on (it returns `VK_FALSE`), so the dispatch runs, and the run fails at its end on the count of errors.
On the course's GPU a dispatch read what the one before it wrote even with no barrier between them ([Lesson
68](lesson:68#step-3), Step 3 measured it), so the picture stays right. The layer checks what the specification allows,
not what this GPU happens to do.

**Reading a report.** Its four parts together name the missing barrier:

- where it was found, `vkCmdDispatch()`, the command that reads;
- what kind, `READ_AFTER_WRITE`;
- what was touched and by whom, the image at descriptor binding 0 (App A's hdr image) and the pipeline `[meter]`, by
  the names App A gives them;
- the two accesses, a storage read after a storage write, both at `COMPUTE_SHADER`.

Those last two are the barrier's four masks, read off ([Lesson 68](lesson:68#step-1), Step 1).

The other two barriers between dispatches, left out:

@terminal renders/repeat.out 29-47

@terminal renders/repeat.out 58-76

Without "tiles", two `WRITE_AFTER_WRITE` at the meter's second level, on the tiles and on the mean. Without "mean", two
`READ_AFTER_WRITE` at the exposure. The meter is one shader for both levels, and its code stores to both buffers. The
layer reads the instructions, not the push constant that picks a level. So it counts every meter dispatch as writing
both ([Lesson 68](lesson:68#step-4), Step 4). The pictures again passed every check.

The fourth, the barrier at the end of each round of the meter's tree, is inside a group:

@terminal renders/repeat.out 87-95

@image 71a-reference.png,71a-mistake-tree.png Left, App A with every barrier in place. Right, the barrier at the end of each round of the tree left out: the layer reported nothing, and the picture is too dark, its inset of the meter's tiles almost flat grey.

Exit code 0, no report, and three of the four checks failed, the same way in all three runs. The layer reads the
command buffer; what one group's invocations do among themselves in shared memory is not in it. Why the sum came out
wrong, and the same every run:

@figure tree_race

Worked out again from App A's README in numpy, both ways (the whole tree, and the 48 entries the figure leaves lane
0), in `renders/tree_model.py`:

@terminal renders/tree_model.out

Every square of the inset within 1 of the picture, both ways. So each detector is blind where the other sees: App A has
four races, and each was seen here by the layer or by the picture, never by both.

## Step 6 · Measured: what each mistake looks like {background}

App B is Step 1's detector, drawn: four rings of 64 lanterns, one ring a group and one lantern a lane. Green means the
lane read nothing wrong in 200 trials, red that it did. Rings 0 to 2 run the subject. Ring 3 is a **control**: its
subject publishes a wrong value on purpose, so every read it makes is wrong on any GPU, and the detector must count all
12800. App B's `--mistake` leaves out one `barrier()`: the subject's, the detector's own, or the one before the count
is read.

@image 71b-reference.png,71b-mistake-subject.png,71b-mistake-detector.png,71b-mistake-total.png Every barrier in place; without the subject's barrier; without the detector's own; without the barrier before the count is read. The middle of each ring is its count: green for none, red for some; gold in the control when it counted all 12800 reads, purple when not.

@terminal renders/repeat.out 117-123

@terminal renders/repeat.out 138-144

@terminal renders/repeat.out 159-165

Without the subject's barrier, Step 2's 7 lanes. The grey band inside the lanterns shows each lane's subgroup, and every
red lantern is the last lane of a band. Without the detector's own, lane 63, 199 times: Step 4's race that is not
there. Without the barrier before the count is read, the control's count is 1600, one subgroup's worth. What fits: the
count was read before the other subgroups had added theirs. Each made the same report and picture in three runs
(`renders/repeat.out`, lines 96 to 179).

Then each finished app changed one way at a time and run as `RunApps` runs it, with the course's reference framework
in place of yours (`renders/variants/*.patch`; what each run printed is `renders/appvariants.out`). Every check of both
apps fails for at least one mistake aimed at it. {os|Nine|Ten} mistakes pass every stage, in {os|ten|eleven} runs (b01 is run twice):

- **Right, but other than asked:** a14 waits for everything; a27 declares the tiles as `float sum[256]`, where the
  README writes `float sum[]`, and the buffer holds exactly 256. The SDK's shaderc accepts it
  (`renders/sized_array.out`); another shader compiler may refuse it.
- **Undefined behaviour this GPU runs right:** a20 and b13, a `barrier()` only some invocations reach ([Lesson
  57](lesson:57#step-3), Step 3).{os|| And b12, a count never set to 0: in this run it held 0 already.}
- **True here, not promised:** b23 and b30, because this GPU has every subgroup operation, and memory the CPU sees as
  soon as it is written ([Lesson 16](lesson:16#step-5), Step 5).
- **A detector that cannot see:** a01 is the injection broken, b01 and b02 the detector. With every barrier in place
  they pass, as a working app does. Only the run with the race put in can tell them apart. There a01 and b01 still
  pass, and b02 counted 7 wrong reads a ring in this run where App B counts 1400 (Step 3's blindness; undefined
  behaviour, so another run may differ).

A race detector, or a race put in to test one, is checked both ways: it must find the
race put in, and find none where there is none. `RunApps` makes the run with none; the runs with a race are yours.

@details Deeper: all 41 runs
| Run | Lesson | The change | Where the run stops | What fails |
|---|---|---|---|---|
| `--mistake scene` | 71 | the barrier "scene" left out | stage 4 | a `READ_AFTER_WRITE` |
| `--mistake tiles` | 71 | the barrier "tiles" left out | stage 4 | two `WRITE_AFTER_WRITE` |
| `--mistake mean` | 71 | the barrier "mean" left out | stage 4 | two `READ_AFTER_WRITE` |
| `--mistake tree` | 71 | the tree's barrier left out | stage 5, 1 of 4 | the exposure, the first tile, the sun's glow |
| a01, with `--mistake tree` | 71 | the define asked for as `DROP_TREE_BARRIERS` | passes, 4 of 4 | none: the race was never put in |
| a02 | 71 | the test of `--mistake` turned round for "scene" | stage 4 | a `READ_AFTER_WRITE`, with no option given |
| a10 | 68 | "scene" waits at `FRAGMENT_SHADER` | stage 4 | a `READ_AFTER_WRITE` |
| a11 | 68 | "tiles" makes the writes visible to reads only | stage 4 | two `WRITE_AFTER_WRITE` |
| a12 | 68 | "mean" with no source access | stage 4 | two `READ_AFTER_WRITE` |
| a13 | 68 | the picture blitted from `GENERAL` | stage 4 | a layout error and a `READ_AFTER_WRITE` at the blit |
| a14 | 68 | "tiles" from `ALL_COMMANDS` and `MEMORY_WRITE` to `ALL_COMMANDS` and both memory accesses | passes, 4 of 4 | none |
| a20 | 58 | the tree's barrier inside the `if` | passes, 4 of 4 | none |
| a21 | 58 | the tree from stride 64 | stage 5, 0 of 4 | all four |
| a22 | 58 | each invocation's 2 by 2 pixels not spread over the tile | stage 5, 2 of 4 | the sun's glow, the last tile |
| a23 | 58 | the mean over the 256 tiles, not the pixels | stage 5, 0 of 4 | all four |
| a24 | 58 | 255 groups at level 0 | stage 5, 3 of 4 | the last tile |
| a25 | 58 | no barrier after the values go into shared memory | stage 5, 0 of 4 | all four |
| a26 | 58 | no barrier in the meter at all | stage 3 | "The meter's tree waits at its barriers" |
| a27 | 58 | the tiles declared `float sum[256]` | passes, 4 of 4 | none |
| `--mistake subject` | 71 | the subject's barrier left out | stage 5, 3 of 5 | ring 0, ring 1 |
| `--mistake detector` | 71 | the detector's own barrier left out | stage 5, 3 of 5 | no race that is not there, ring 1 |
| `--mistake total` | 71 | the barrier before the count is read left out | stage 5, 4 of 5 | the control's 12800 |
| b01 | 71 | the detector reads the lane's own cell | passes, 5 of 5 | none |
| b01, with `--mistake subject` | 71 | the same, and the subject's race | passes, 5 of 5 | none: the race is not seen |
| b02 | 71 | the values not stamped with the trial | passes, 5 of 5 | none |
| b02, with `--mistake subject` | 71 | the same, and the subject's race | stage 5, {os|3|2} of 5 | ring 0, ring 1: 7 wrong reads in each of rings 0 to 2{os||; the control's 12800, 12793 here} |
| b03 | 71 | the count added to with a plain `+=` | stage 3 | "The count is added to atomically" |
| b04 | 71 | the detector compares with what the subject publishes, offset and all | stage 5, 3 of 5 | the control's two |
| b10 | 57 | the cells declared without `shared` | stage 5, 1 of 5 | four: all but the control's lantern |
| b11 | 57 | one group dispatched, not four | stage 5, 3 of 5 | the control's two |
| b12 | 57 | the count never set to 0 | {os|stage 5, 3 of 5|passes, 5 of 5} | {os|ring 1, the control's 12800|none} |
| b13 | 57 | the reset's barrier inside `if (lane == 0u)` | passes, 5 of 5 | none |
| b14 | 57 | a group of 32 lanes | stage 5, 3 of 5 | ring 1, the control's 12800 |
| b15 | 57 | no `barrier()` in the detector at all | stage 3 | "The subject and the detector wait at their barriers" |
| b20 | 62 | every lane adds its subgroup's sum | stage 3 | "One lane of each subgroup adds its sum" |
| b21 | 62 | `subgroupInclusiveAdd` for `subgroupAdd` | stage 5, 4 of 5 | the control's 12800 |
| b22 | 62 | no `subgroupAdd`: the chosen lane adds its own count only | stage 3 | "Each subgroup adds its lanes' counts in one operation" |
| b23 | 62 | the device never asked about its subgroups | passes, 5 of 5 | none |
| b30 | 26 | no barrier from the detector's writes to the host's read | passes, 5 of 5 | none |

The lessons are those each mistake belongs to: this one (71), and the older ones the apps use. The `--mistake` rows
add the option to the app's command line, which `RunApps` itself never does. The two reference runs, each app as it
is, pass every stage and make the other two of the 41.
@end

# Part 2 · Where the code goes

## Step 7 · Two apps: six files and five {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/71a/Source/` (new) | `main.cpp`, `LightMeter.hpp`, `LightMeter.cpp`, `Shaders/meter.comp`, `Shaders/scene.comp`, `Shaders/expose.comp` | 8 to 13 |
| `Apps/71b/Source/` (new) | `main.cpp`, `Lanterns.hpp`, `Lanterns.cpp`, `Shaders/detector.comp`, `Shaders/rings.comp` | 14 to 20 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its option, its checks), and
`expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21). As in [Lesson 56](lesson:56#step-8)'s two apps, `Setup`
makes what every frame uses, `ExecuteIteration` records and submits one frame, and `main.cpp` runs the class. App A
also uses [Lesson 68](lesson:68) (a barrier between dispatches, each of its four masks right) and [Lesson 58](lesson:58)
(a tree in shared memory). App B also uses [Lesson 57](lesson:57) (shared memory and `barrier()`) and [Lesson
62](lesson:62) (a subgroup's sum in one operation).

`RunApps.bat 71` runs both apps as they are, App A then App B, each through the five stages of [Lesson
56](lesson:56#step-6), Step 6; it never passes `--mistake`. The runs with a race are yours: from the course folder,
`Apps\71a\Build\app.exe --mistake tree` starts the app `RunApps` built. It writes its log and its picture into
`Apps\71a\Output`, and the course's `shadertool` checks the picture as `RunApps` does at stage 5:

```
shadertool.bat --check-image Apps\71a\Output\LightMeter_frame0000.png --spec Apps\71a\expected.spec
```

Step 21 says which runs to make. Run `RunApps.bat 71a` before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, its option, and the night {think sim=8}

App A's first form runs and clears the target to the night, `1B2033`, which it keeps until Step 12 puts the picture
there. The colour, as the code will give it:

```
Colour night = Colour::FromHex(0x1B2033);        // night: r 0.106, g 0.125, b 0.200: each byte over 255
VkClearColorValue clear = night.AsClearColor();  // clear.float32: 0.106, 0.125, 0.200, 1
```

One new thing: an option whose value comes from a fixed list. `AddChoiceOption` (`Framework/App.hpp`) ties `--mistake`
to a member through a table of names and values, written in the constructor. Underneath it is your parser's `AddChoice`
([Lesson 10](lesson:10#step-8), Step 8, whose own example is an option named `mistake`): a name not in the table is
refused before `Setup`.

**The contract.** The class `Apps::LightMeter` has a public `enum class Mistake` (`None`, `Scene`, `Tiles`, `Mean`,
`Tree`) and the option `--mistake`, one of `none`, `scene`, `tiles`, `mean`, `tree`, default `none`. `Setup` makes, in
one named step `"device"`, a device for compute; each frame clears the target to `1B2033`, leaves it in `FinalLayout()`
and submits once.

`RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and stops at the first that fails. A
`DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) with `ComputeOperations()` asks that the queue family can
dispatch: all four of App A's passes are dispatches. A clear writes only in `TRANSFER_DST_OPTIMAL`, `GENERAL` or
`SHARED_PRESENT_KHR` (`VUID-vkCmdClearColorImage-imageLayout-01394`), so the target [[moves]] there first, from
`UNDEFINED`, with `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14).

@byhand
Q: `--mistake nothing`?
A: The run ends before `Setup`, exit code 2, with "InvalidArgument: --mistake must be one of none, scene, tiles, mean or tree, got "nothing"" (`renders/options.out`). `--help` lists the five names and the default.
Q: The default `scene` in place of `none`?
A: `RunApps` passes no option, so its run would leave the barrier "scene" out. Run a02 has the same effect by another mistake, and stops at stage 4 (Step 6). The default must be the app with every barrier.

**Also required.** `main.cpp` only runs the class; the name given to `App`, `"LightMeter"`, also names the capture,
`LightMeter_frame0000.png`, which Step 7's command reads. Both checked only by reading.

**Write** `main.cpp`, `LightMeter.hpp` and `LightMeter.cpp`.

@details Need a reminder? A table written in place
`ChoiceTable<Mistake>` is a `std::vector` of pairs, each a name and a value. A braced list makes one in place: each
inner `{...}` is one pair, and the outer braces hold them all, so the table can be an argument with no variable of its
own.
@end

@nudge
`DeviceFeatureSet` cannot be copied. In which order do you make it, ask for `ComputeOperations()`, and hand it to
`CreateDevice`?

@nudge
Which two layouts does the target pass through between `UNDEFINED` and `FinalLayout()`?

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 10 writes.

## Step 9 · The images, the buffers, and their set {quick sim=9}

Three more steps of `Setup`: `"images"`, `"buffers"` and `"set"`. The scene is light, and the sun is 40 where the night
sky is 0.01, so it needs a format that holds more than 1:

```
uint32_t tiles = (512 / 32) * (512 / 32);        // 256: one sum a tile of 32 x 32 pixels
size_t tileBytes = tiles * sizeof(float);        // 1024: the tiles' buffer
float sun = 40.0f;                               // the sun's light, as the scene writes it
float inHdr = Half(sun);                         // 40: a half float keeps it
float inUnorm = std::min(sun, 1.0f);             // 1: what an R8G8B8A8_UNORM image would keep
```

`Half(x)` stands for what an `R16G16B16A16_SFLOAT` image stores: half floats, which the shaders see as `rgba16f`.

**The contract.** `"images"` makes hdr (512 by 512, `R16G16B16A16_SFLOAT`, storage) and the picture (512 by 512,
`R8G8B8A8_UNORM`, storage and transfer source). `"buffers"` makes the tiles (256 floats) and the mean (one float), both
storage buffers. `"set"` makes one set: binding 0 a storage image (hdr), 1 and 2 storage buffers (tiles, mean), 3 a
storage image (the picture), all for the compute stage, the images written in `GENERAL`. Each object is named.

The picture is what the target shows, blitted there, as in [Lesson 56](lesson:56#step-3), Step 3: with a window the
target has no storage usage. `BufferBuilder` ([Lesson 15](lesson:15#step-10), Step 10), the set layout and allocator
builders ([Lesson 30](lesson:30#step-11), Steps 11 and 18) and `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Step
11) are as you wrote them. The names, `"hdr"`, `"picture"`, `"tiles"` and `"mean"`, are what the layer's reports call
these objects (Step 5); checked only by reading.

**Write** `MakeImages`, `MakeBuffers`, `MakeSet` and their three steps.

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app.

## Step 10 · The meter's shader, and its pipeline {think sim=10}

`meter.comp` is the light meter. It sums the logarithm of each pixel's luminance (light weighed by the eye, `0.2126 r +
0.7152 g + 0.0722 b`) over the whole picture. A plain mean would be the sun's: one pixel of 40 outweighs a thousand of
0.01, which add up to 10. The mean of the logarithms, once `exp` is taken, is the geometric mean, which weighs each
pixel by how many times brighter it is. The 0.0001 keeps the logarithm of black finite. One group's `barrier()` holds
that group only, so the sum has two levels ([Lesson 58](lesson:58#step-6), Step 6). Level 0: 256
groups, one a tile, each invocation 2 by 2 pixels. Level 1: one group, one invocation a tile. A push constant, `level`,
says which. Each group sums in a tree ([Lesson 58](lesson:58#step-2), Steps 2 and 3): each round, the invocations below
the stride add the entry a stride on to their own, then all wait at a `barrier()`. One invocation of level 0, and a
tree of 256 entries of 1, on the CPU:

```
uint32_t group = 17, lane = 18;                  // level 0: tile 17, invocation 18
int cornerX = 32 * (group % 16), cornerY = 32 * (group / 16);   // 32, 32: tile 17's top-left pixel
int x = cornerX + 2 * (lane % 16), y = cornerY + 2 * (lane / 16);   // 36, 34: the first of its 2 x 2 pixels
float grey = 0.2126f * 0.5f + 0.7152f * 0.5f + 0.0722f * 0.5f;   // 0.5: a grey pixel of 0.5, weighed by the eye
float value = std::log(0.0001f + grey);          // -0.693: what that pixel adds to the tile's sum
float part[256];
for (float& p : part) p = 1.0f;                  // every entry 1
for (uint32_t stride = 128; stride > 0; stride /= 2)   // 8 rounds: 128, 64, 32, 16, 8, 4, 2, 1
    for (uint32_t i = 0; i < stride; ++i) part[i] += part[i + stride];
float sum = part[0];                             // 256: entry 0 holds the sum of all 256
```

@figure levels

**The contract.** At level 0, group g's invocation i sums the 2 by 2 pixels from `32 × (g % 16, g / 16) + 2 × (i % 16,
i / 16)`, and the tree writes the group's sum to `tiles.sum[g]`. At level 1, invocation i reads `tiles.sum[i]`, and the
tree's sum, over 512 × 512, goes to `mean.logMean`. A `barrier()` follows the values into shared memory, and one ends
every round, outside the `if`, inside `#ifndef DROP_TREE_BARRIER`. The `Setup` step `"pipelines"` builds the meter's
pipeline with that define only for `--mistake tree`.

`SetShader` takes defines with the file ([Lesson 21](lesson:21#step-25), Step 25), each a macro of the compiler. So the
shader as written always has its barrier, which stage 3 checks, and the app compiles it without that one barrier only
when asked. The pipeline declares the push constant's range with `AddPushConstantRange` ([Lesson 21](lesson:21#step-20),
Step 20): compute stage, offset 0, 4 bytes.

@byhand
Q: The tree starts at stride 64?
A: With every entry 1, entry 0 ends at 128: entries 128 to 255 are never added. In App A all four checks fail (run a21).
Q: Each invocation reads at `corner + (i % 16, i / 16)`, without the 2?
A: Each tile measures the quarter at its corner, its pixels read up to four times. Two checks fail, the sun's glow and the last tile (run a22); the night's corner is even enough that its square passes.
Q: Level 1 divides by 256, the tiles?
A: The mean is a thousand times too far below 0, the exposure enormous, the picture white, and all four checks fail (run a23).
Q: No `barrier()` after the values go into shared memory?
A: The first round adds entries other invocations have not written yet: all four checks failed in this run (run a25). Undefined behaviour, so another run may differ.
Q: The round's barrier inside the `if`, where only the adding invocations reach it?
A: Undefined behaviour ([Lesson 57](lesson:57#step-3), Step 3), and every stage passes here (run a20). Checked only by reading.
Q: The C++ asks for `DROP_TREE_BARRIERS`?
A: The shader tests another name and keeps its barrier: `--mistake tree` then passes every check (run a01). The race was never put in.

**Also required.** `meter.comp` as the README gives it:

- version 450, local size 256;
- binding 0 an `rgba16f readonly image2D`;
- bindings 1 and 2 std430 buffers `Tiles { float sum[]; }` and `Mean { float logMean; }`;
- the push constant block of one `uint`;
- a shared array of 256 floats.

At stage 3, "The meter's tree waits at its barriers" looks for `OpControlBarrier`; the picture checks the rest. After
the pipeline, a line at Info when `--mistake` is not `none`.

**Write** `meter.comp`, `MakePipelines` with the meter's pipeline, and the step `"pipelines"`.

@details Need a reminder? A vector that may stay empty
A `std::vector` declared with no initial value starts empty. `scores.push_back({"ada", 3})` adds one element to a
vector of pairs, built in place from the braced pair. A function handed an empty vector sees no element at all.
@end

@nudge
`gl_LocalInvocationID.x` is the lane and `gl_WorkGroupID.x` the group. Which of the two picks the tile, and which the
pixels inside it?

@nudge
Every invocation of the group must reach each `barrier()`. Where in the loop does the round's barrier go, so that the
ones with nothing to add reach it too?

@mine

@seen

## Step 11 · Two shaders: the scene and the exposure {think sim=11}

`scene.comp` writes the harbour at dusk into hdr, in light: a sky from night to the sun's glow, a sun of 40, houses with
lit windows, the sea with the sun's path on it. Every number is the README's. `expose.comp` turns light into the
picture: `1 - exp(-exposure × light)` takes any light below 1, then the sRGB curve ([Lesson 46](lesson:46#step-2),
Step 2), because the picture is `UNORM` and stores the numbers it is given. Until the meter measures (Step 13), the
exposure is 1. One pixel:

```
float light = 0.05f;                             // a pixel of the dusk sky, in light
float shown = 1.0f - std::exp(-1.0f * light);    // 0.0488: exposure 1, squeezed below 1
float encoded = Encode(shown);                   // 0.245: the sRGB curve
long stored = Stored(encoded);                   // 62: the byte the picture keeps
float sun = 1.0f - std::exp(-1.0f * 40.0f);      // 1: the sun comes out white
```

`Encode` is `expose.comp`'s curve and `Stored(x)` the byte a `UNORM` channel keeps (value × 255, rounded).

**The contract.** Two more pipelines in `"pipelines"`, `"scene"` before the meter's and `"expose"` after it, each with
the set layout. `scene.comp`: local size 16 by 16, binding 0 `rgba16f writeonly`, one invocation a pixel, alpha 1.
`expose.comp`: binding 0 `rgba16f readonly` and binding 3 `rgba8 writeonly`, exposure 1.

Each shader declares only the bindings it uses; each must be in the pipeline's set layout, for its stage and of its
type (`VUID-VkComputePipelineCreateInfo-layout-07988` and `-07990`). `ComputePipelineBuilder` compiles each when the app
starts ([Lesson 21](lesson:21#step-9), Step 9), so a shader that does not compile stops `Setup` with the compiler's
message, before the first frame.

@byhand
Q: The light 0.001, at exposure 1?
A: `shown` is 0.0010, below 0.0031308, so the curve's straight part: 0.0129, stored as 3.
Q: Why not store the light itself, clamped to 1?
A: Everything from 1 to 40 would be the same white: the sun, its glow and the lit windows. The curve keeps them apart.

**Also required.** `scene.comp`'s `Hash` as the README writes it: the last five operations of the hash in App 62b's
README, on one `uint`. Only the picture checks the scene.

**Write** `scene.comp`, `expose.comp` in its first form, and their two pipelines.

@nudge
`imageLoad` of an `rgba16f` image gives a `vec4`. Which three of its components are the light?

@nudge
The curve has two parts. Which GLSL function picks between two values for each component by a `bvec3`?

@mine

@seen Still the night: the pipelines are built in `Setup`, and nothing dispatches them yet.

## Step 12 · The frame: the scene, a barrier, the exposure, the picture on the target {think sim=12}

The frame that uses the two shaders: both images to `GENERAL`, the scene's dispatch, the barrier "scene", the exposure's
dispatch, and the picture blitted over the whole target in place of the clear.

```
uint32_t groups = 512 / 16;                      // 32: groups each way, of 16 x 16 invocations
uint32_t invocations = groups * groups * 16 * 16;   // 262144: one a pixel of 512 x 512
```

**The contract.**

- hdr and the picture [[move]] from `UNDEFINED` to `GENERAL`;
- the scene dispatches 32 by 32 groups;
- the barrier "scene", compute storage write to compute storage read, unless `--mistake scene`;
- the exposure dispatches 32 by 32;
- the picture [[moves]] to `TRANSFER_SRC_OPTIMAL`;
- the blit puts its 512 by 512 over the whole target, `VK_FILTER_LINEAR`.

The exposure reads what the scene wrote, in another dispatch: a barrier of the command buffer between them. It is
`RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25) with the scene's storage writes as the source and the
next dispatch's storage reads as the destination. Both are at the compute stage ([Lesson 68](lesson:68#step-1),
Step 1). Both images start every frame in `UNDEFINED`: the scene writes every pixel of hdr, and the exposure every
pixel of the picture.

@byhand
Q: The barrier "scene" waiting at `FRAGMENT_SHADER`?
A: Stage 4 stops on the same `READ_AFTER_WRITE` (validation layer 1.4.357), whose last line is now "The current synchronization allows VK_ACCESS_2_SHADER_STORAGE_READ_BIT accesses at VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, but to prevent this hazard, it must allow these accesses at VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT." (run a10): no dispatch runs at that stage.
Q: The picture blitted from `GENERAL`, with no move to `TRANSFER_SRC_OPTIMAL`?
A: Stage 4, two errors at the blit. The first: "vkCmdBlitImage(): srcImage Cannot use VkImage [...][picture] (layer 0, mip 0) with specific layout VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL that doesn't match the previous known layout VK_IMAGE_LAYOUT_GENERAL." The second is a `READ_AFTER_WRITE`, since nothing made the blit wait for the exposure (run a13).
Q: The test of `--mistake` turned round, `== Mistake::Scene`?
A: The barrier is left out unless asked for, so `RunApps`' own run stops at stage 4 (run a02).

**Write** the frame: the two dispatches, the barrier and the blit.

@nudge
The blit's destination is the whole target. Which two of your framework's functions give its size?

@nudge
Which move of the picture makes the blit wait for the exposure's stores?

@mine

@seen The harbour, exposed at 1: darker than it will be, and with no inset yet, so every check of the picture still
fails.

## Step 13 · The meter in the frame: two more barriers {think sim=13}

The meter's two dispatches go between the barrier "scene" and the exposure, and `expose.comp` takes its last form. The
exposure brings the picture's geometric mean to 0.18, a photographer's mid-grey. An inset in the bottom right shows the
meter's 256 tiles, 16 by 16 squares of 6 pixels, each the grey of its tile's own mean, `exp(sum / 1024)`. The mean for
App A's scene is the numpy run's (`renders/tree_model.out`):

```
float logMean = -2.4737f;                        // the meter's mean of log luminance for App A's scene
float exposure = 0.18f / std::exp(logMean);      // 2.136: the geometric mean, 0.0843, brought to 0.18
int qx = 451 - 400, qy = 439 - 400;              // 51, 39: pixel (451, 439) inside the inset
int tx = qx / 6, ty = qy / 6;                    // 8, 6: its square, one tile
int entry = ty * 16 + tx;                        // 104: the entry of the tiles it shows
```

**The contract.** After the barrier "scene":

- the meter bound, push constant 0, 256 groups;
- the barrier "tiles", compute storage write to compute storage read and write, unless `--mistake tiles`;
- push constant 1, one group;
- the barrier "mean", compute storage write to compute storage read, unless `--mistake mean`.

The exposure is `0.18 / exp(logMean)`; inside 2 pixels around the inset at (400, 400) the light is black, and inside it
square (x, y) shows tile `y × 16 + x`.

A dispatch reads the push constants recorded before it (`vkCmdPushConstants`, for the compute stage, offset 0, 4
bytes), so level 1 needs its own 1 recorded before its dispatch. The barrier "tiles" also makes the writes visible to
writes: the layer counts level 1 as writing the tiles and the mean (Step 5). The exposure also reads hdr, which the
barrier "scene" already made visible to every compute read after it.

@figure frame_a

@byhand
Q: Level 0 dispatched as 255 groups?
A: Tile 255 is never summed. Its square, (15, 15) at pixel (493, 493), is 241 where it should be 90, and only "The last tile is measured" fails (run a24).
Q: The barrier "tiles" to storage reads only?
A: The same two reports as without it (validation layer 1.4.357), the last now ending "The current synchronization allows VK_ACCESS_2_SHADER_STORAGE_READ_BIT accesses at VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, but to prevent this hazard, it must allow VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT accesses at VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT." (run a11).
Q: The barrier "mean" with no source access?
A: The stages wait, but no write is made available: the same two `READ_AFTER_WRITE` as without it (run a12).
Q: The barrier "tiles" from `ALL_COMMANDS` and `MEMORY_WRITE` to `ALL_COMMANDS` and both memory accesses?
A: Every stage passes (run a14): right, and wider than it must be. Checked only by reading.
Q: Pixel (398, 398)?
A: 2 pixels outside the squares, in the frame: black.

**Write** the meter's two dispatches with their barriers, and `expose.comp`'s last form.

@details Need a reminder? A pointer to a local
`vkCmdPushConstants` takes a pointer to the bytes, here the address of a local variable, and copies them into the
command buffer when it is called. Changing the variable afterwards changes nothing already recorded.
@end

@nudge
In GLSL, `all(greaterThanEqual(a, b))` asks whether every component of `a` is at least `b`'s. How do you ask whether a
pixel is inside the inset?

@nudge
Which of the meter's two dispatches needs a barrier that makes writes visible to writes, and why?

@mine

@seen

## Step 14 · App B: the app, its option, and the subgroups asked {think sim=14}

App B starts as App A did:

- one line of `main`;
- a class `Apps::Lanterns`;
- an option `--mistake` (`none`, `subject`, `detector`, `total`);
- `Setup` as named steps with the device first;
- a frame that clears the target to the night, `141A2E`.

App B has one more step. The detector will sum with `subgroupAdd` and choose a lane with `subgroupElect`, and
arithmetic is an optional kind of subgroup operation ([Lesson 62](lesson:62#step-1), Step 1), so the app asks first:

```
uint32_t supported = 0x6FF;                      // lavapipe's supportedOperations: basic, arithmetic and eight more
SubgroupOps ops = SubgroupOps::FromMask(supported);
bool enough = ops.Contains(SubgroupOp::Basic | SubgroupOp::Arithmetic);   // true: Setup goes on
SubgroupOps basic = SubgroupOps::FromMask(VK_SUBGROUP_FEATURE_BASIC_BIT);   // a GPU with basic only
bool refused = !basic.Contains(SubgroupOp::Basic | SubgroupOp::Arithmetic);  // true: Setup stops, NotSupported
```

**The contract.** `Setup`'s step `"subgroups"` asks the device; if its compute stage lacks subgroup operations, or they
lack basic or arithmetic, it returns `Failed` with `ErrorCode::NotSupported`; otherwise it logs "subgroups of N lanes"
at Info. Each frame clears to `141A2E`, as App A's Step 8.

The device answers in `VkPhysicalDeviceSubgroupProperties`, chained behind `VkPhysicalDeviceProperties2` through its
`pNext` and filled by `vkGetPhysicalDeviceProperties2` ([Lesson 62](lesson:62#step-10), Step 10): the stages that have
subgroup operations, which operations, and the size. `SubgroupOps` (`Devices/PhysicalDevice.hpp`) turns the mask into
flags that can be asked whether they contain both.

@byhand
Q: The device never asked?
A: Every stage passes here (run b23): the course's GPU has every kind ([Lesson 62](lesson:62#step-10), Step 10). Checked only by reading.
Q: What does the log line say here?
A: "subgroups of 8 lanes" (the finished app, in `renders/window.out`). Step 6's race follows the subgroups.

**Write** `main.cpp`, `Lanterns.hpp`, `Lanterns.cpp` with the steps `"device"` and `"subgroups"`, and the clear.

@details Need a reminder? A lambda that returns on two paths
A step written in place as a lambda that returns `Failed(...)` on one path and `Ok()` on another needs one return type
for both. Both are `Result<void>` here, so the lambda's type is worked out from them.
@end

@nudge
Which of the two structures do you hand to `vkGetPhysicalDeviceProperties2`, and how does it find the other?

@nudge
`supportedStages` is a mask of shader stages. How do you ask whether the compute stage is in it?

@mine

@seen Stopped at stage 3: the spec names `Shaders/detector.comp`, which Step 15 writes.

## Step 15 · The detector's shader: the subject and the detector {think sim=15}

`detector.comp` is Step 1's detector: 64 lanes a group, 4 groups, one a ring. The arithmetic of one lane's read, and the
control's, on the CPU:

```
uint32_t lane = 7, trial = 5;                    // a lane of ring 0, a subject ring
uint32_t published = lane + trial + 0;           // 12: lane 7's cell in trial 5
uint32_t other = (lane + 1) % 64;                // 8: its neighbour
uint32_t right = other + trial;                  // 13: lane 8's value for trial 5
uint32_t early = other + (trial - 1);            // 12: lane 8's cell still from trial 4: a wrong read
uint32_t control = other + trial + 1000;         // 1013: what the control's lane 8 publishes: wrong on any GPU
uint32_t last = (63 + 1) % 64;                   // 0: lane 63's neighbour is lane 0
```

@figure detector_b

**The contract.** In each of 200 trials every lane publishes lane + trial (+ 1000 in the control, group 3) into its
cell of a `shared uint cell[64]`. Each lane reads cell `other = (lane + 1) % 64`, and counts a wrong read when it is
not `other + trial`. The subject's `barrier()` sits inside `#ifndef DROP_SUBJECT_BARRIER` and the detector's own inside
`#ifndef DROP_DETECTOR_BARRIER`. Then each lane writes its count to `record.wrong` and `gl_SubgroupID` to
`record.subgroup`, both at group × 64 + lane.

Each lane's count is a variable no other lane touches: no race, and no atomic, until Step 17 adds them up. The loop
runs 200 times in every lane, and no lane returns early, so every `barrier()` is reached by the whole group. The record
is one `writeonly` std430 buffer at binding 0: `uint wrong[256]`, `uint subgroup[256]`, `uint total[4]`.

@byhand
Q: The cells declared without `shared`?
A: Each invocation has an array of its own, and the neighbour's cell it reads is one it never wrote: 12799 wrong reads in every ring, and four checks fail (run b10).
Q: A group of 32 lanes?
A: Lane 31 reads cell 32, which no lane writes: 200 wrong reads a ring, 6400 in the control, and two checks fail (run b14).
Q: The detector compares with what the subject publishes, offset and all?
A: The control counts nothing, and its two checks fail (run b04).
Q: The detector reads the lane's own cell?
A: Every check passes, and passes again with the subject's race put in (runs b01): a detector that cannot see.
Q: The values not stamped?
A: Every check passes; with the subject's race, 7 wrong reads a ring in this run where the stamped detector counts 1400 (runs b02). Step 3's blindness; undefined behaviour, so another run may differ.

**Also required.** `#extension GL_KHR_shader_subgroup_basic : require`, for `gl_SubgroupID`. Stage 3's "The subject
and the detector wait at their barriers" looks for `OpControlBarrier`.

**Write** `detector.comp` in its first form.

@nudge
The subject publishes with the offset. Does the detector compare with the offset too?

@nudge
Which two `barrier()` calls does a trial need, and what must each one finish before the next part starts?

@mine

@seen Stage 3 stops: the count is not added up yet, so three of its four checks fail. Step 17 adds them.

## Step 16 · The detector's record, pipeline and dispatch {think sim=16}

The C++ side of the detector: the record's buffer, a set of one binding, the detector's pipeline, and its dispatch in
every frame. The C++ struct must be the shader's block, byte for byte:

```
struct Record { uint32_t wrong[4 * 64]; uint32_t subgroup[4 * 64]; uint32_t total[4]; };
size_t bytes = sizeof(Record);                   // 2064: 516 uints, 4 bytes each
size_t totalAt = offsetof(Record, total);        // 2048: where the shader's total[0] is, in std430 too
```

**The contract.** `"resources"` makes the record, a storage buffer of `sizeof(Record)` named `"record"`. `"set"` makes
binding 0, a storage buffer for the compute stage, and writes the record into it. `"pipelines"` builds `"detector"`
from `detector.comp` with the define `--mistake` names (`DROP_SUBJECT_BARRIER`, `DROP_DETECTOR_BARRIER` or
`DROP_TOTAL_BARRIER`), logging its name. Each frame dispatches 4 groups.

std430 lays out an array of `uint` 4 bytes apart, as C++ does `uint32_t`, so the two agree. The buffer and set are made
as App A's (Step 9).

@byhand
Q: One group dispatched, not four?
A: Rings 1 to 3 are drawn from entries nothing wrote, which read 0 here: the control counts nothing, and its two checks fail (run b11).

**Write** `MakeResources`, `MakeSet`, `MakePipelines`, their steps, and the dispatch.

@details Need a reminder? An array sized from constants
`float row[kWidth * kHeight];` is sized when the program is compiled, from two `constexpr` constants. Change a
constant and every array sized from it changes with it, so a struct of such arrays cannot drift from the counts.
@end

@nudge
A `switch` over `mistake_` with one `push_back` a case is one way to choose the define. Which case adds none?

@nudge
How many descriptors of which type does the allocator need for this one set?

@mine

@seen

## Step 17 · The count: a subgroup's sum, and one atomic each {think sim=17}

The group's count, in shared memory. Every lane of a subgroup gets the subgroup's sum from `subgroupAdd` ([Lesson
62](lesson:62#step-3), Step 3); the one lane `subgroupElect()` chooses adds it to the total with `atomicAdd` ([Lesson
62](lesson:62#step-6), Step 6). Ring 0 with the subject's race, on the course's GPU:

```
uint32_t wrong[64] = {};                         // ring 0's counts with the subject's race
for (uint32_t l = 7; l < 56; l += 8) wrong[l] = 200;   // lanes 7, 15, ..., 55: 200 each
uint32_t total = 0;
for (uint32_t sg = 0; sg < 8; ++sg)              // 8 subgroups of 8 lanes on the course's GPU
{
    uint32_t sum = 0;
    for (uint32_t l = 0; l < 8; ++l) sum += wrong[sg * 8 + l];   // subgroupAdd: 200, but 0 in subgroup 7
    total += sum;                                // one add a subgroup, by the lane subgroupElect chose
}
// total: 1400
```

**The contract.** The group's count is a `shared uint total`, set to 0 by lane 0 before any lane adds. After the trials
each subgroup sums its lanes' counts with `subgroupAdd`, and the one lane `subgroupElect()` chooses adds that sum with
`atomicAdd`. Once every subgroup has added (a `barrier()` inside `#ifndef DROP_TOTAL_BARRIER`), lane 0 writes the total
to `record.total[group]`.

Shared memory starts with whatever was there ([Lesson 57](lesson:57#step-5), Step 5), hence the 0 and the barrier
every lane reaches before anyone adds. Lanes of different subgroups may add at once, and a plain add can lose one
(Step 4). Lane 0 reads the total only after a barrier every subgroup reaches after its add.

@byhand
Q: The count never set to 0?
A: {os|Here it started with what shared memory held: totals such as 1911658048 in ring 1, and two checks fail (run b12). Another run gives other numbers.|It starts with what shared memory held. In this run that was 0, and every stage passes (run b12). In the Windows run the totals were numbers such as 1911658048 in ring 1, and two checks failed. So a run that passes does not show the count is reset.}
Q: The reset's barrier inside `if (lane == 0u)`?
A: Undefined behaviour, and every stage passes here (run b13). Checked only by reading.
Q: `subgroupInclusiveAdd` in place of `subgroupAdd`?
A: The chosen lane, the first, holds only its own running total: the control's total is 1600, and "The control counts every read: 12800" fails (run b21).
Q: Every lane adds its subgroup's sum?
A: Stage 3 stops: "One lane of each subgroup adds its sum" finds no `OpGroupNonUniformElect` (run b20). Had it run, the total would be 8 times too large: in the control, 12800 from each subgroup (arithmetic).
Q: A plain `+=`?
A: Stage 3 stops: "The count is added to atomically" finds no `OpAtomicIAdd` (run b03).

**Also required.** `#extension GL_KHR_shader_subgroup_arithmetic : require`. Stage 3 also looks for
`OpGroupNonUniformIAdd` (b22: without `subgroupAdd` it stops there).

**Write** the count in `detector.comp`.

@nudge
`subgroupAdd` must be reached by every lane of the subgroup. Where does it go relative to the test of `subgroupElect()`?

@nudge
Which `barrier()` makes the reset to 0 seen before any lane adds, and why must it be outside `if (lane == 0u)`?

@mine

@seen Stage 3 passes, and the app runs; nothing draws the record yet, so every check of the picture fails.

## Step 18 · The rings' shader, its picture and its pipeline {think sim=18}

`rings.comp` draws the record: one invocation a pixel of a 512 by 512 picture, 2 by 2 squares of 256, one a ring. From
the ring's centre the distance says the band, and the angle, measured from straight up and clockwise as a fraction of a
turn, times 64, says the lane:

```
int px = 186, py = 64;                           // a pixel of the picture
uint32_t group = (py / 256) * 2 + px / 256;      // 0: the top-left square, ring 0
float dx = px % 256 + 0.5f - 128, dy = py % 256 + 0.5f - 128;   // 58.5, -63.5: from the ring's centre, y down
float r = std::sqrt(dx * dx + dy * dy);          // 86.3: between 64 and 110, a lantern
float turn = std::fmod(std::atan2(dx, -dy) / (2 * 3.14159265f) + 1, 1.0f);   // 0.1185: of a turn from straight up
uint32_t lane = std::min(uint32_t(turn * 64), 63u);   // 7: ring 0's lane 7
Colour green = Colour::FromHex(0x3CC88C);        // 60, 200, 140 stored: lane 7 read nothing wrong
```

@figure ring

**The contract.** Lanterns between 64 and 110 pixels out, where the turn's fraction of a lane is above 0.08: green
`3CC88C` for 0 wrong reads, else `mix` of `803020` and `FF3B30` by the count over 200. The band, 52 to 60 out: `8A93A8`
for an even subgroup, `4A5268` for an odd one. The middle, inside 44: the control gold `F2C14E` for exactly 12800, else
purple `9B4DCA`; the other rings green for 0, else red `FF3B30`. Elsewhere the night. In the C++: the picture (512 by
512, `R8G8B8A8_UNORM`, storage and transfer source), binding 1 a storage image in the set, and the pipeline `"rings"`.

GLSL's `atan(y, x)` is the C++ `atan2`, and `fract(t + 1.0)` the `fmod` above. Colours are written as stored bytes,
through a `Hex` function, because the picture is `UNORM` and stores what it is given.

@byhand
Q: Which lantern is pixel (388, 471)?
A: The control's lane 31, between 64 and 110 out: a check reads it, red when it read wrong.
Q: What colour is (384, 384) with every barrier in place?
A: Gold, 242, 193, 78: the control's middle, inside 44, for its 12800.

**Write** `rings.comp`, the picture, its binding, and the pipeline.

@nudge
`atan(d.x, -d.y)`: why the minus, when y grows down in the picture?

@nudge
A negative fraction of a turn comes out of `atan`. What does adding 1 and taking `fract` do to it?

@mine

@seen Still the night: the rings' pipeline is built, and nothing dispatches it yet.

## Step 19 · The frame: the rings, and the picture on the target {quick sim=19}

App B's frame ends as App A's does (Step 12), with the rings where App A has the exposure and a barrier like App A's
barrier "scene" before them. No run here leaves that barrier out, so what stage 4 would say of it is checked only by
reading.

**The contract.** After the detector's dispatch, a barrier from compute storage writes to compute storage reads. Then:

- the picture from `UNDEFINED` to `GENERAL`;
- the rings' 32 by 32 groups;
- the picture to `TRANSFER_SRC_OPTIMAL`;
- the blit of its 512 by 512 over the whole target, `VK_FILTER_LINEAR`.

**Write** the rest of the frame.

@mine

@seen All five stages pass: the subject's rings are green, the control is red with its gold middle.

## Step 20 · The report {think sim=20}

After the last frame, App B reads the record on the CPU and logs one line a ring: its total, how many lanes read wrong,
and their numbers when 1 to 16 did. Step 6's numbers came from this report:

```
uint32_t readers = 7;                            // ring 0 with the subject's race: lanes 7, 15, ..., 55
bool named = readers > 0 && readers <= 16;       // true: the line ends with the 7 lanes' numbers
uint32_t control = 64;                           // the control: every lane read wrong
bool namedToo = control > 0 && control <= 16;    // false: 64 lanes are counted, not named
```

**The contract.** The record is in `HostCached` memory. Each frame ends with `RecordHostReadBarrier` from the compute
stage's storage writes. `Cleanup` returns at once if no record is mapped, else calls `Invalidate()` and logs
"ring G, the subject: T wrong reads, by N lanes: ..." (or "the control" for ring 3; "lane" for one).

`SetMemory(HostCached)` ([Lesson 11](lesson:11#step-5), Step 5) gives memory the CPU reads back well, mapped once when
it is made. A read-back is a chain ([Lesson 16](lesson:16#step-4), Step 4):

- a barrier from the GPU's writes to the host's reads (`RecordHostReadBarrier`, [Lesson 26](lesson:26#step-15), Step
  15);
- the wait for the frame's fence, which the framework makes;
- then `Invalidate`, for memory that is not coherent.

`Cleanup` runs once after the last frame, with the device idle (`Framework/App.hpp`).

@byhand
Q: No host-read barrier?
A: Every stage passes and the report is the same (run b30): the layer does not check the host's reads, and on the course's GPU every memory type is host-visible and coherent ([Lesson 16](lesson:16#step-5), Step 5). Checked only by reading.
Q: The report with every barrier in place?
A: "ring 0, the subject: 0 wrong reads, by 0 lanes" for rings 0 to 2, and "ring 3, the control: 12800 wrong reads, by 64 lanes" (`renders/window.out`).

**Write** the memory, the barrier and `Cleanup`.

@details Need a reminder? From the mapping to the struct
`MappedData()` returns a `void*`, an address with no type. `static_cast<const T*>(p)` reads the bytes at `p` as a
`T`; through that pointer each member is then what the shader wrote at its offset.
@end

@nudge
In what order do the barrier, the fence and `Invalidate` have to come for the CPU to read the GPU's writes?

@mine

@seen All five stages, as at Step 19. The log, `Output/RunApps/Lanterns.log`, now holds the report.

# Run it

## Step 21 · Run it, both ways {quick}

```
RunApps.bat 71
```

**Done when** both apps pass all five stages, and then each race you put in on purpose shows. `RunApps` makes the first
run. The second is yours, one run for each value of `--mistake`, each started and checked as Step 7 says:

| Run | Exit code | What shows on the course's GPU | `shadertool` | Step |
|---|---|---|---|---|
| `Apps\71a\Build\app.exe --mistake scene` | 1 | the layer's `READ_AFTER_WRITE` on the hdr image's view at the meter's dispatch | 4 of 4 passing | 5 |
| `... --mistake tiles` | 1 | two `WRITE_AFTER_WRITE`, `[tiles]` and `[mean]` | 4 of 4 passing | 5 |
| `... --mistake mean` | 1 | two `READ_AFTER_WRITE`, `[mean]` and `[tiles]` | 4 of 4 passing | 5 |
| `... --mistake tree` | 0 | no report | 1 of 4 passing | 5 |
| `Apps\71b\Build\app.exe --mistake subject` | 0 | 1400 wrong reads a ring, lanes 7 to 55, each the last of a subgroup | 3 of 5 passing | 6 |
| `... --mistake detector` | 0 | 199 a ring, lane 63: a race that is not there | 3 of 5 passing | 6 |
| `... --mistake total` | 0 | the control's total 1600, not 12800 | 4 of 5 passing | 6 |

The exit code is in the last line each run prints, `Finished: ok, exit code 0` or `Finished: FAILED, exit code 1`. Here
a report, a FAILED check or "1 of 4 passing" is the race showing, which is what you want. A run that comes out "4 of 4"
or "5 of 5" with no report has not shown its race (App A's first three show theirs in the report, not the picture). Both
READMEs hold the same table. Then put nothing back: the option did the leaving out.

In a window, the commands are `RunApps.bat 71a window` and `RunApps.bat 71b window`. Both finished apps ran that way
here, three frames each, and each capture was checked against its spec (`renders/window.out`):

@terminal renders/window.out 1-15

On your GPU, with the same layer and the setting your framework turns on ([Lesson 37](lesson:37#step-14), Step 14), App
A's first three runs should give the same reports. That is because the layer reads the command buffer, not the GPU.
The last four depend on the GPU. Without a `barrier()`, a lane's write and another lane's read are a data race, which
"Applications must ensure" never happens (the specification's memory model, Vulkan 1.4.357). What such a read finds is
up to the GPU. Here each race showed the same way in every run, which fits subgroups of 8 run one after another. With
the subgroups of the course's GPU made 4 wide, by its own setting `LP_NATIVE_VECTOR_WIDTH=128` ([Lesson 62](lesson:62#step-6), Step 6;
`set LP_NATIVE_VECTOR_WIDTH=128` in the command window before the runs), the same runs gave (`renders/width4.out`):

@terminal renders/width4.out 1-30

Every check still passes with every barrier in place. The races [[moved]] with the subgroups: App B's subject race at
15 lanes, 3, 7 and on to 59, 3000 wrong reads a ring; App A's tree race failed all four checks. A GPU that runs the
group another way may let the write come first every time. If a race does not show on yours, App B's control still
shows the counting works. But a detector that reads its own cell passes both runs there (runs b01). So read that
line yourself against Step 15's rule: the neighbour is the next lane.

None of these runs was made on a hardware GPU: `RunApps` and the `--mistake` runs here used the course's GPU (lavapipe)
and reference framework in place of yours.

@box At work
Stress tests are detectors of this kind: the same work run many times, with values that say which run wrote them, and
a count kept by something that cannot race with itself. Every such tool is checked both ways before it is trusted: it
must find a race put in on purpose, and find none where there is none. A switch that puts a known race in, as
`--mistake` does, is how a team checks its detectors still see. The layer's synchronization checks are for the races
between commands, a stress test for the races inside a shader: each is blind where the other sees.
@end

# Where this shows up next

- [Lesson 72](lesson:72) is testing: stress and hazards. Its tests run GPU work many times, at the edges of its
  sizes, and with the validation layer's synchronization checks on.
