# App 71b: rings of lanterns

Lesson 71, finding a race on purpose. Four rings of 64 lanterns, one ring a workgroup and one lantern a lane: in each
of 200 trials every lane publishes a value into shared memory and reads its neighbour's, and a detector counts every
read that is wrong. A lantern turns red for each wrong read its lane made. The app has an option, `--mistake`, that
leaves one `barrier()` out of the shader: run with it, the rings must show the race. It also uses two older lessons:
[57](../../lessons/57-workgroups-and-shared-memory.html) (shared memory is a group's own, and `barrier()` is what
every invocation of the group must reach) and [62](../../lessons/62-subgroups-as-a-technique.html) (each subgroup sums
its lanes' counts in one operation and adds them with one atomic; the picture shows which subgroup each lane ran in).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Lanterns>(argc, argv)`.
- `Source/Lanterns.hpp` and `Source/Lanterns.cpp`: the class `Apps::Lanterns`, derived from `FRG::Framework::App`,
  named `"Lanterns"` (the log and the capture take that name): its option, its Setup, its frames and its Cleanup.
- `Source/Shaders/detector.comp` and `Source/Shaders/rings.comp`: the detector's shader and the picture's.

## What it counts

- `Source/Shaders/detector.comp`: local size 64 along x, one lane a lantern; 4 groups, one a ring. Extensions
  `GL_KHR_shader_subgroup_basic` and `GL_KHR_shader_subgroup_arithmetic`, required.
- Set 0, binding 0, a `writeonly` std430 buffer, the **record**: `uint wrong[256]` (lane l of group g at g × 64 + l),
  `uint subgroup[256]` (the same places), `uint total[4]` (one a group): 2064 bytes.
- Shared memory: `uint cell[64]`, the subject's, one a lane; `uint total`, the detector's count.
- Group 3 is the **control**: its subject adds 1000 to every value it publishes, so every read it makes is wrong, on
  any GPU. Groups 0, 1 and 2 run the subject as it is.
- Each lane, in order:
  1. lane 0 sets `total` to 0; `barrier()`, reached by every lane.
  2. `wrong = 0`, a variable of the lane's own. For each trial t from 0 to 199: the **subject** publishes,
     `cell[lane] = lane + t` (+ 1000 in the control); `barrier()`, the subject's; the **detector** reads the
     neighbour's cell, `other = (lane + 1) % 64`, and adds 1 to `wrong` when it is not `other + t`; `barrier()`, the
     detector's own, so that no lane publishes the next trial's value before every lane has read this one's.
  3. `sum = subgroupAdd(wrong)`; in `if (subgroupElect())`, `atomicAdd(total, sum)`; `barrier()`, so that every
     subgroup has added before lane 0 reads the total.
  4. Each lane writes its `wrong` and its `gl_SubgroupID` into the record; lane 0 writes `total`.
- Each of the three `barrier()` calls of steps 2 and 3 sits inside its own `#ifndef`: `DROP_SUBJECT_BARRIER`,
  `DROP_DETECTOR_BARRIER`, `DROP_TOTAL_BARRIER`. The shader as written has all three.
- Setup asks the device first (`VkPhysicalDeviceSubgroupProperties`, through `vkGetPhysicalDeviceProperties2`): its
  compute stage must have the subgroup operations basic and arithmetic, or the app stops, `NotSupported`; it logs the
  subgroup size, `subgroups of N lanes`.

## What it draws

- **picture**: an image of the app's own, 512 x 512, `R8G8B8A8_UNORM`, storage and transfer source, written by
  `Source/Shaders/rings.comp` (groups of 16 x 16, one invocation a pixel; set 0, binding 0 the record, `readonly`;
  binding 1 the picture, `rgba8`, `writeonly`), blitted over the whole target (`VK_FILTER_LINEAR`).
- Ring g is the 256 x 256 square at (256 × (g % 2), 256 × (g / 2)), centred in it. From the centre, with `d` the
  pixel's centre less the ring's centre (y down) and `r = |d|`: the lane is the turn `atan(d.x, -d.y) / 2π`, taken from
  0 to 1, times 64 (lane 0 at the top, the lanes going round clockwise).
- Colours are stored bytes (the picture is `UNORM`): the night `141A2E` everywhere else;
  - the **lanterns**, 64 ≤ r < 110, except a dark gap where the turn's fraction of a lantern is 0.08 or less: green
    `3CC88C` when the lane read nothing wrong, otherwise `mix(803020, FF3B30, wrong / 200)`;
  - the **subgroup band**, 52 ≤ r < 60: `8A93A8` for an even `gl_SubgroupID`, `4A5268` for an odd one;
  - the **middle**, r < 44: for rings 0 to 2, green `3CC88C` when the group's total is 0, red `FF3B30` otherwise; for the
    control, gold `F2C14E` when its total is exactly 64 × 200 = 12800, purple `9B4DCA` otherwise.
- One frame: the detector's dispatch (4 groups); a barrier from its shader storage writes to the compute shader's storage
  reads; the picture from `UNDEFINED` to `GENERAL`; the rings' dispatch (32 x 32 groups); the picture to
  `TRANSFER_SRC_OPTIMAL`; the target to `TRANSFER_DST_OPTIMAL`, the blit, the target to its final layout; a barrier from
  the detector's writes to the host's reads; one `Submit`.
- **The report**: the record is in host-visible memory (`HostCached`). After the last frame (`Cleanup`, the device
  idle), the app reads it and logs one line a ring: `ring 0, the subject: 0 wrong reads, by 0 lanes`, and, when 1 to
  16 lanes read wrong, their numbers after a colon.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--mistake NAME` | the one `barrier()` to leave out of the detector's shader: `none`, `subject`, `detector` or `total`: the shader is compiled with `DROP_SUBJECT_BARRIER`, `DROP_DETECTOR_BARRIER` or `DROP_TOTAL_BARRIER` defined | `none` |

## The checks (`expected.spec`)

Stage 3, the detector's shader:

- The subject and the detector wait at their barriers
- The count is added to atomically
- Each subgroup adds its lanes' counts in one operation
- One lane of each subgroup adds its sum

Stage 5, the picture, with every barrier in place:

- Ring 0 reads nothing wrong
- The detector reports no race that is not there
- Ring 1 counts nothing
- The control's every read is wrong
- The control counts every read: 12800

Every check reads something that does not depend on the size of your GPU's subgroups: measured here at 8 lanes and
at 4, every check passed at both. A lane's count is its own, every lane is in exactly one subgroup, and each subgroup
adds once, so the totals are the same at any size.

## Running it, both ways

```
RunApps.bat 71b
```

`RunApps` runs the app as it is: all five stages must pass. Then put each race in on purpose, one run each, from the
course's folder:

```
Apps\71b\Build\app.exe --mistake subject
shadertool.bat --check-image Apps\71b\Output\Lanterns_frame0000.png --spec Apps\71b\expected.spec
```

The report is at the end of what the app prints, and in
`Apps/71b/Output/Lanterns.log`; the last line, `Finished: ok, exit code 0`, gives the exit code, which is 0 in all of
these runs: the validation layer does not see a race inside a group (the lesson's Step 5). In these runs the race is what you want to see: a red lantern, a red
or purple middle, a check that `shadertool` says FAILED. What each run gave on this course's GPU (subgroups of 8),
three times each, the same every time:

| `--mistake` | The report, rings 0 to 2 | The control, ring 3 | `shadertool` |
|---|---|---|---|
| `none` | 0 wrong reads, by 0 lanes | 12800 wrong reads, by 64 lanes | 5 of 5 passing |
| `subject` | 1400 wrong reads, by 7 lanes: 7 15 23 31 39 47 55 | 12800 | 3 of 5 passing: "Ring 0 reads nothing wrong" and "Ring 1 counts nothing" FAILED |
| `detector` | 199 wrong reads, by 1 lane: 63 | 12800 | 3 of 5 passing: "The detector reports no race that is not there" and "Ring 1 counts nothing" FAILED |
| `total` | 0 wrong reads, by 0 lanes | 1600 wrong reads, by 64 lanes | 4 of 5 passing: "The control counts every read: 12800" FAILED |

On another GPU a race may show in other lanes (with subgroups made 4 wide here, the subject's race showed at 15 lanes,
3000 wrong reads a ring), in some runs and not others, or not at all; the control does not depend on the GPU.
