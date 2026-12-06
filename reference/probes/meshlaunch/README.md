# The mesh-launch probe (Lesson 90b)

Lesson 90b's meadow launches 81920 task workgroups, one per plot. On the learner's AMD Radeon RX 9070 XT under Windows
(driver version 8389024, 24 November), the capture showed no plot past about number 16384: the map ended at plot
row 50, and 16384 / 320 = 51.2. The probe then measured it exactly: workgroups 0 to 16383 ran (below). The driver
reports 4294967295 workgroups on the X axis, so the app launched them all on one row (81920 x 1 x 1). Vulkan promises
at least 65535 per axis.

This probe launches the same 81920 task workgroups in several shapes and counts which ones ran:
- one row;
- two, five, ten and 256 rows;
- one column;
- the same 81920 in five or ten draws;
- single rows of 16384, 16385, 32768 and 65535.

Each task workgroup sets its number's bit in a buffer, then launches one mesh workgroup, which sets the same bit in a
second half. Nothing is drawn: the rasterizer discards everything. A shape whose counts are complete ends in "all ran".
Otherwise the report lists the runs of numbers that did run.

Run on Windows, from this folder:

    ProbeMeshLaunch.bat C:\path\to\gpud-course

It needs the course folder only for `frg\FindCompiler.bat`. The report is saved as `meshlaunch_report.txt`.
Run on Linux: `bash probe.sh`.

## The learner's run (24 November)

`report-rx9070xt-24nov.txt`: the AMD Radeon RX 9070 XT, "AMD proprietary driver, 26.10.1 (LLPC)", driverVersion
8389024, validation layer on, 0 validation errors.
- 81920 x 1 x 1: task and mesh workgroups 0 to 16383 ran; none after.
- Every other shape ran all its workgroups. That includes single rows of 16384, 16385, 32768 and 65535.
- 81920 - 65536 = 16384. The driver behaves as if it kept only the low 16 bits of the X count.
- Vulkan requires at least 65535 on each axis (the Required Limits table: `maxTaskWorkGroupCount`, (65535,65535,65535),
  min). So app 90b now caps its X axis at 65535 before `SplitGroupCount`: on this GPU the launch is 40960 x 2
  (Lesson 90, Step 17). Not yet run there.

## Checked here

- Lavapipe (llvmpipe, Mesa 25.2.8, Vulkan 1.4.318), with validation layer 1.4.357. Every shape within its limits ran
  every workgroup, with 0 validation errors (`report-lavapipe.txt`). The first shape is skipped there: lavapipe reports
  65536 per axis.
- Negative control: a copy whose task shader skips workgroup 20000. Every shape reported "SOME DID NOT RUN", listing
  "0 to 19999, 20001 to 81919".
- `probe.cpp` compiles against the Windows headers with MinGW's g++ (`-fsyntax-only`).

## Not checked here

`ProbeMeshLaunch.bat` ran on the learner's Windows PC on 24 November (the report above). The report does not say
which compiler built it there. It has run on no other hardware GPU.
