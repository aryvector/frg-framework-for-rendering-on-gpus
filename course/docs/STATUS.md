# Status

**24 December 2026.** The course runs on Linux too. Every script has a `.sh` twin, and every page shows each reader
their own system's commands and outputs. The Linux runs were made on CachyOS with GCC 16.2, validation layer 1.4.370 and
Mesa 26.3's lavapipe; Lessons 76 and 79, and a part of 107, on an AMD Radeon RX 9070 XT.

**3 December 2026.** From this date the course is tested on Windows 11 (MSVC 19.51, lavapipe). This page
keeps what was checked since then; the record before then is kept with the maintainers' files.

What exists, what does not. Checked by running things, not by memory.

## LESSONS 142 TO 154 ON WINDOWS, 19 December: EVERY LESSON DONE

Lessons 142 to 154 show runs made on Windows 11 with MSVC 19.51 and the Vulkan SDK 1.4.357 on lavapipe, as Lessons 01
to 141 below, their fixits and shipped files included, and are in the fourth shape (the app lessons 142, 143, 146,
147, 148, 150, 152, 153 and 154 in the mixed shape: a shader step that holds the idea is a "Work it out" step). Each
lesson was redone by one agent and reviewed by another that did not write it; every finding was fixed and
re-checked. With them, all 154 lessons are redone.

Checked 19 December, each run here:
- traces: 13 of 13 lessons hold every check; page code blocks against the traces: 13 of 13;
- answer lines outside the held parts: 0;
- shipped files (`lessons/renders/142` to `154`, 447 files): no trace program, no answer; two empty `words.out` (the
  layer said nothing) kept on purpose; the lines the answer-line scan flags are the app lessons' `variants/*.patch`,
  generic measuring-program lines and cited shader lines, each judged so;
- fixits 141a to 154a: each broken version fails and each fixed version passes; their outputs are runs made here;
- pictures on pages 142 to 154: 133, 132 identical, every channel of every pixel, to a render made here, and one
  capture made here whose timing bars differ by a pixel from a later run's;
- pages: `tools/check_pages.py` all ok; 13916 links and anchors, 0 broken; terms (146), navigation (223 pages), site
  index and reviews (39 of 39) rebuilt and checked;
- `VerifyWindows.bat --references` on a fresh copy of the course (28 minutes, lavapipe): exit 0. Its report against
  the run for Lessons 132 to 141, times and line numbers aside, differs in one line only, the Windows build
  (10.0.26200.9711 then, 10.0.26200.10251 now: a Windows update): the engine's tests against the reference engine
  1305 of 1305 (7 GPU tests skipped); the reference apps 100 of 102 pass all five stages (the two failures Lesson
  76's apps, which need sparse binding; the report's own summary line, "105 of 107", counts five more checks).

## LESSONS 132 TO 141 ON WINDOWS, 18 December

Lessons 132 to 141 show runs made on Windows 11 with MSVC 19.51 and the Vulkan SDK 1.4.357 on lavapipe, as Lessons 01
to 131 below, their fixits and shipped files included, and are in the fourth shape (the app lessons 132, 135, 136,
137, 140 and 141 in the mixed shape: a shader step that holds the idea is a "Work it out" step). Each lesson was
redone by one agent and reviewed by another that did not write it; every finding was fixed and re-checked. Lessons 142
to 154 are not redone yet.

Checked 18 December, each run here:
- traces: 10 of 10 lessons hold every check; page code blocks against the traces: 10 of 10;
- answer lines outside the held parts: 0;
- shipped files (`lessons/renders/132` to `141`, 311 files): no trace program, no answer; three empty `words.out` (the
  layer said nothing) kept on purpose; the lines the answer-line scan flags are the app lessons' `variants/*.patch`
  and shader lines, each judged so;
- fixits 131a to 141a: each broken version fails and each fixed version passes; their outputs are runs made here;
- pictures on pages 132 to 141: 93, all identical, every channel of every pixel, to a render made here;
- pages: `tools/check_pages.py` all ok; 13860 links and anchors, 0 broken; terms (146), navigation (223 pages), site
  index and reviews (39 of 39) rebuilt and checked;
- `VerifyWindows.bat --references` on a fresh copy of the course (31 minutes, lavapipe): exit 0. Its report against
  the run for Lessons 122 to 131, times and line numbers aside, does not differ: the engine's tests against the
  reference engine 1305 of 1305, the reference apps 100 of 102 (the two failures Lesson 76's apps, which need sparse
  binding).

## LESSONS 122 TO 131 ON WINDOWS, 18 December

Lessons 122 to 131 show runs made on Windows 11 with MSVC 19.51 and the Vulkan SDK 1.4.357 on lavapipe, as Lessons 01
to 121 below, their fixits and shipped files included, and are in the fourth shape (the app lessons 122, 125, 126,
127, 130 and 131 in the mixed shape: a shader step that holds the idea is a "Work it out" step). Each lesson was
redone by one agent and reviewed by another that did not write it; every finding was fixed and re-checked. Lessons 132
to 154 are not redone yet.

Checked 18 December, each run here:
- traces: 10 of 10 lessons hold every check; page code blocks against the traces: 10 of 10;
- answer lines outside the held parts: 0;
- shipped files (`lessons/renders/122` to `131`, 414 files): no trace program, no answer; three empty `words.out` (the
  layer said nothing) kept on purpose; the lines the answer-line scan flags are the app lessons' `variants/*.patch`
  and generic set-up lines in `measureNN.cpp`, each judged so;
- fixits 121a to 131a: each broken version fails and each fixed version passes; their outputs are runs made here;
- pictures on pages 122 to 131: 108, all identical, every channel of every pixel, to a render made here;
- pages: `tools/check_pages.py` all ok; 13918 links and anchors, 0 broken; terms (146), navigation (223 pages), site
  index and reviews (39 of 39) rebuilt and checked;
- `VerifyWindows.bat --references` on a fresh copy of the course (28 minutes, lavapipe): exit 0. Its report against
  the run for Lessons 112 to 121, times and line numbers aside, does not differ: the engine's tests against the
  reference engine 1305 of 1305, the reference apps 100 of 102 (the two failures Lesson 76's apps, which need sparse
  binding).

## LESSONS 112 TO 121 ON WINDOWS, 17 December

Lessons 112 to 121 show runs made on Windows 11 with MSVC 19.51 and the Vulkan SDK 1.4.357 on lavapipe, as Lessons 01
to 111 below, their fixits and shipped files included, and are in the fourth shape (the app lessons 112, 115, 116,
117, 120 and 121 in the mixed shape: a shader step that holds the idea is a "Work it out" step). Each lesson was
redone by one agent and reviewed by another that did not write it; every finding was fixed and re-checked. Lessons 122
to 154 are not redone yet.

Checked 17 December, each run here:
- traces: 10 of 10 lessons hold every check; page code blocks against the traces: 10 of 10;
- answer lines outside the held parts: 0;
- shipped files (`lessons/renders/112` to `121`, 424 files): no trace program, no answer; one empty `words.out` (the
  layer said nothing) kept on purpose; the lines the answer-line scan flags are the app lessons' `variants/*.patch`,
  generic set-up lines in `measureNN.cpp` and one output line of Lesson 113's kept test runs, each judged so;
- fixits 111a to 121a: each broken version fails and each fixed version passes; their outputs are runs made here;
- pictures on pages 112 to 121: 99, all identical, every channel of every pixel, to a render made here;
- pages: `tools/check_pages.py` all ok; 13905 links and anchors, 0 broken; terms (146), navigation (223 pages), site
  index and reviews (39 of 39) rebuilt and checked;
- `VerifyWindows.bat --references` on a fresh copy of the course (30 minutes, lavapipe): exit 0. Its report against
  the run for Lessons 102 to 111, times and line numbers aside, does not differ: the engine's tests against the
  reference engine 1305 of 1305, the reference apps 105 of 107 (the two failures Lesson 76's apps, which need sparse
  binding).

## LESSONS 102 TO 111 ON WINDOWS, 17 December

Lessons 102 to 111 show runs made on Windows 11 with MSVC 19.51 and the Vulkan SDK 1.4.357 on lavapipe, as Lessons 01
to 101 below, their fixits and shipped files included, and are in the fourth shape (the app lessons 102, 103, 105,
107 and 111 in the mixed shape: a shader step that holds the idea is a "Work it out" step). Each lesson was redone
by one agent and reviewed by another that did not write it; every finding was fixed and re-checked. Lessons 112 to
154 are not redone yet.

Checked 17 December, each run here:
- traces: 10 of 10 lessons hold every check; page code blocks against the traces: 10 of 10;
- answer lines outside the held parts: 0;
- shipped files (`lessons/renders/102` to `111`, 275 files): no trace program, no answer; two empty `words.out` (the
  layer said nothing) kept on purpose; the lines the answer-line scan flags are the app lessons' `variants/*.patch`
  and generic set-up lines in `measureNN.cpp`, each judged so;
- fixits 101a to 111a: each broken version fails and each fixed version passes; their outputs are runs made here;
- pictures on pages 102 to 111: 39, all identical, every channel of every pixel, to a render made here;
- pages: `tools/check_pages.py` all ok; 13928 links and anchors, 0 broken; terms (146), navigation (223 pages), site
  index and reviews (39 of 39) rebuilt and checked;
- `VerifyWindows.bat --references` on a fresh copy of the course (29 minutes, lavapipe): exit 0. Its report against
  the run for Lessons 91 to 101, times and line numbers aside, differs only where Lesson 109's code changed (one code
  suggestion fewer, 253 to 252, and a header line moved): the engine's tests against the reference engine 1305 of
  1305, the reference apps 105 of 107 (the two failures Lesson 76's apps, which need sparse binding).

## LESSONS 91 TO 101 ON WINDOWS, 16 December

Lessons 91 to 101 show runs made on Windows 11 with MSVC 19.51 and the Vulkan SDK 1.4.357 on lavapipe, as Lessons 01
to 90 below, their fixits and shipped files included, and are in the fourth shape (the app lessons 95, 96 and 97 in
the mixed shape: a shader step that holds the lesson's idea is a "Work it out" step). Each lesson was redone by one
agent and reviewed by another that did not write it; every finding was fixed and re-checked. Lessons 102 to 154 are
not redone yet.

Checked 16 December, each run here:
- traces: 11 of 11 lessons hold every check; page code blocks against the traces: 11 of 11;
- answer lines outside the held parts: 0;
- shipped files (`lessons/renders/91` to `101`, 335 files): no trace program, no answer; three empty `words.out` (the
  layer said nothing) kept on purpose; the lines the answer-line scan flags are the app lessons' `variants/*.patch`
  and generic set-up lines in `measureNN.cpp`, each judged so;
- fixits 90a to 101a: each broken version fails and each fixed version passes; their outputs are runs made here;
- pictures on pages 91 to 101: 29, all identical, every channel of every pixel, to a render made here;
- pages: `tools/check_pages.py` all ok; 14022 links and anchors, 0 broken; terms (144), navigation (223 pages), site
  index and reviews (39 of 39) rebuilt and checked;
- `VerifyWindows.bat --references` on a fresh copy of the course (31 minutes, lavapipe): exit 0. Its report against
  the run for Lessons 81 to 90, times aside, differs in no line: the engine's tests against the reference engine
  1305 of 1305, the reference apps 105 of 107 (the two failures Lesson 76's apps, which need sparse binding).

## LESSONS 81 TO 90 ON WINDOWS, 15 December

Lessons 81 to 90 show runs made on Windows 11 with MSVC 19.51 and the Vulkan SDK 1.4.357 on lavapipe, as Lessons 01
to 80 below, their fixits and shipped files included, and are in the fourth shape (the app lessons 83, 85, 86 and 90
in the mixed shape: a shader step that holds the lesson's idea is a "Work it out" step). Each lesson was redone by one
agent and reviewed by another that did not write it; every finding was fixed and re-checked. Lessons 91 to 154 are
not redone yet.

Checked 15 December, each run here:
- traces: 10 of 10 lessons hold every check; page code blocks against the traces: 10 of 10;
- answer lines outside the held parts: 0;
- shipped files (`lessons/renders/81` to `90`, 353 files): no trace program, no answer, none empty; the lines the
  answer-line scan flags are the app lessons' `variants/*.patch` and generic set-up lines in `measureNN.cpp`, each
  judged so;
- fixits 80a to 90a: each broken version fails and each fixed version passes; their outputs are runs made here;
- pictures on pages 81 to 90: 37, all identical, every channel of every pixel, to a render made here;
- pages: `tools/check_pages.py` all ok; 13979 links and anchors, 0 broken; terms (140), navigation (223 pages), site
  index and reviews (39 of 39) rebuilt and checked;
- `VerifyWindows.bat --references` on a fresh copy of the course (28 minutes, lavapipe): exit 0. Its report against
  the run for Lessons 76 to 80, times aside, differs in no line: the engine's tests against the reference engine
  1305 of 1305, the reference apps 105 of 107 (the two failures Lesson 76's apps, which need sparse binding).

## LESSONS 76 TO 80 ON WINDOWS, 14 December

Lessons 76 to 80 show runs made on Windows 11 with MSVC 19.51 and the Vulkan SDK 1.4.357, as Lessons 01 to 75 below,
their fixits and shipped files included, and are in the fourth shape. Lessons 77, 78 and 80 ran on lavapipe; Lessons
76 and 79 on an AMD Radeon RX 9070 XT (driver 26.10.1), the learner's choice: lavapipe has no sparse binding (76's
apps) and no external memory (79). Each lesson was redone by one agent and reviewed by another that did not write it;
every finding was fixed and re-checked. Lessons 81 to 154 are not redone yet. Lesson 80's test "A region times the
work between its begin and its end" now records the work once, untimed, before it times it.

Checked 14 December, each run here:
- traces: 5 of 5 lessons hold every check (79's on the RX 9070 XT); page code blocks against the traces: 5 of 5;
- answer lines outside the held parts: 0;
- shipped files (`lessons/renders/76` to `80`, 121 files): no trace program, no answer, none empty; the lines the
  answer-line scan flags are generic set-up lines in `measureNN.cpp`, each judged so;
- fixits 75a to 80a: each broken version fails and each fixed version passes; their outputs are runs made here;
- pictures on pages 76 to 80: 12, all identical, every channel of every pixel, to a render made here;
- pages: `tools/check_pages.py` all ok; 14084 links and anchors, 0 broken; terms (138), navigation (223 pages), site
  index and reviews (39 of 39) rebuilt and checked;
- `VerifyWindows.bat --references` on a fresh copy of the course (14 December, 27 minutes, lavapipe): exit 0; TestEngine
  1305 of 1305, reference apps 105 of 107 (76a and 76b need sparse binding); on the RX 9070 XT both apps pass, and
  Lesson 79's 15 tests pass (one skipped by design: a file descriptor import, not tested on Windows).

## LESSONS 71 TO 75 ON WINDOWS, 13 December

Lessons 71 to 75 show runs made on Windows 11 with MSVC 19.51, the Vulkan SDK 1.4.357 and lavapipe, as Lessons 01 to
70 below, their fixits and shipped files included, and are in the fourth shape. Each lesson was redone by one agent
and reviewed by another that did not write it; every finding was fixed and re-checked. Lessons 76 to 154 are not
redone yet. Lesson 73: the course's GPU cannot bind sparse memory, so three of its 19 tests are skipped here.

Checked 13 December, each run here:
- traces: 5 of 5 lessons hold every check; page code blocks against the traces: 5 of 5;
- answer lines outside the held parts: 0;
- shipped files (`lessons/renders/71` to `75`, 140 files): no trace program and no answer; 71's `words.out` is empty
  by design; the lines the answer-line scan flags are the wrong versions of the apps' code (`variants/*.patch`, 71,
  75), generic set-up lines in `measureNN.cpp` and the test frame lines of 72's `narrow-MyTests.cpp`, each judged so;
- fixits 70a to 75a: each broken version fails and each fixed version passes; their outputs are runs made here;
- pictures on pages 71 to 75: 20, all identical, every channel of every pixel, to a render made here;
- pages: `tools/check_pages.py` all ok; 14089 links and anchors, 0 broken; terms (135), navigation (223 pages), site
  index and reviews (39 of 39) rebuilt and checked;
- `VerifyWindows.bat --references` on a fresh copy of the course (13 December, 27 minutes): its report the same, line
  for line, as the run for Lessons 61 to 70, times aside.
Not checked here: a hardware GPU.

## LESSONS 61 TO 70 ON WINDOWS, 8 December

Lessons 61 to 70 show runs made on Windows 11 with MSVC 19.51, the Vulkan SDK 1.4.357 and lavapipe, as Lessons 01 to
60 below, their fixits and shipped files included, and are in the fourth shape. Each lesson was redone by one agent
and reviewed by another that did not write it; every finding was fixed and re-checked. Lessons 71 to 154 are not
redone yet.

Checked 8 December, each run here:
- traces: 10 of 10 lessons hold every check; page code blocks against the traces: 10 of 10;
- answer lines outside the held parts: 0, but for Lesson 62's one line `if (subgroupElect())`, the idiom Step 3
  teaches, counted once in each of four steps;
- shipped files (`lessons/renders/61` to `70`, 413 files): no trace program and no answer; the lines the answer-line
  scan flags are the wrong versions of the apps' code (`variants/*.patch`, 62, 63, 64, 68, 70), a bare
  `vkEndCommandBuffer(cb);` and other generic set-up lines in `measureNN.cpp`, and a print loop in `graph65.cpp`,
  each judged so;
- fixits 61a to 70a: each broken version fails and each fixed version passes; their outputs are runs made here;
- pictures on pages 61 to 70: 37; 36 identical, every channel of every pixel, to a render made here, and
  `62b-step-22.png` (1 apart in 768 pixels) replaced by that render;
- pages: `tools/check_pages.py` all ok; 14118 links and anchors, 0 broken; terms (131), navigation (223 pages), site
  index and reviews (39 of 39) rebuilt and checked;
- `VerifyWindows.bat --references` on a fresh copy of the course (8 December, 26 minutes): its report the same, line
  for line, as the run for Lessons 51 to 60, times aside.
Not checked here: a hardware GPU.

## LESSONS 51 TO 60 ON WINDOWS, 8 December

Lessons 51 to 60 show runs made on Windows 11 with MSVC 19.51, the Vulkan SDK 1.4.357 and lavapipe, as Lessons 01 to
50 below, their fixits and shipped files included, and are in the fourth shape. In the app Lessons 56, 57 and 58 every
build step, the shader's included, is in that shape (a trace of the arithmetic on the CPU), not "Work it out". Each
lesson was redone by one agent and reviewed by another that did not write it; every finding was fixed and re-checked.
Lessons 61 to 154 are not redone yet.

Checked 8 December, each run here:
- traces: 10 of 10 lessons hold every check; page code blocks against the traces: 10 of 10;
- answer lines outside the held parts: 0 in every lesson;
- shipped files (`lessons/renders/51` to `60`, 206 files): no trace program and no answer; the lines the answer-line
  scan flags are the wrong versions of the app lessons' code (`variants/*.patch`, 56 to 58) and a bare
  `vkEndCommandBuffer(cb);` in 56 to 58's `measureNN.cpp`, each judged so;
- pictures on pages 51 to 60: 25 (the app lessons' step pictures), each identical, every channel of every pixel, to a
  render made here;
- pages: `tools/check_pages.py` all ok; 14119 links and anchors, 0 broken; terms (131), navigation (223 pages), site
  index and reviews (39 of 39) rebuilt and checked;
- `VerifyWindows.bat --references` on a fresh copy of the course (8 December, 26 minutes): its report the same, line
  for line, as the run for Lessons 41 to 50, times aside, but for one clang-tidy warning in `Compressed.hpp`, now one
  line lower (a comment above it was rewrapped).
Not checked here: a hardware GPU.

## LESSONS 41 TO 50 ON WINDOWS, 7 December

Lessons 41 to 50 show runs made on Windows 11 with MSVC 19.51, the Vulkan SDK 1.4.357 and lavapipe, as Lessons 01 to
40 below, their fixits and shipped files included, and are in the fourth shape (the shader Lessons 43, 44 and 46 keep
their "Work it out" part). Each lesson was redone by one agent and reviewed by another that did not write it; every
finding was fixed and re-checked. Lessons 51 to 154 are not redone yet.

Checked 7 December, each run here:
- traces: 10 of 10 lessons hold every check; page code blocks against the traces: 10 of 10;
- answer lines outside the held parts: 0 in every engine lesson (41, 42, 45, 47, 48, 49, 50);
- shipped files (`lessons/renders/41` to `50`, 60 files): no trace program and no answer; the lines the answer-line
  scan flags in 43, 46 and 50 are given constants or a bare declaration, each judged so;
- pictures on pages 41 to 50: 8, each identical to a render made here;
- fixits 41a to 50a: each broken version fails, each fixed version passes;
- pages: `tools/check_pages.py` all ok; 13996 links and anchors, 0 broken; terms, navigation, site index and reviews
  rebuilt and checked;
- `VerifyWindows.bat --references` on a fresh copy of the course (7 December, 27 minutes): its report the same, line
  for line, as the run for Lessons 01 to 40, times aside.
Not checked here: a hardware GPU.

## LESSONS 21 TO 40 ON WINDOWS, 4 December

Lessons 21 to 40 show runs made on Windows 11 with MSVC 19.51, the Vulkan SDK 1.4.357 and lavapipe, as Lessons 01 to
20 below, their fixits and shipped files included; Lessons 30 to 40 were rewritten in the fourth shape at the same
time. Each lesson was redone by one agent and reviewed by another that did not write it; every finding was fixed and
re-checked. Lessons 41 to 154 are not redone yet.

Checked 4 December, each run here:
- traces: 19 of 20 lessons hold every check; in Lesson 29 one check fails: it checks Lesson 31's old wording, which
  Lesson 31's rewrite changed (page 29's sentence about Lesson 31 still holds);
- page code blocks against the traces: 20 of 20;
- answer lines outside the held parts: 0 in every engine lesson (21 to 26, 30, 31, 32, 36, 37);
- shipped files (`lessons/renders/21` to `40`): no trace program and no answer; the lines the answer-line scan flags
  in 22, 29, 30 and 33 to 40 are lines the page gives, an enum label or a common line, each judged so;
- pictures on pages 21 to 40: 57, each compared over every pixel with a render made 4 December; 56 identical,
  `33-sphere-seam-T.png` one pixel one step of red apart;
- pages: `tools/check_pages.py` all ok; 13967 links and anchors, 0 broken; terms, navigation, site index and reviews
  rebuilt and checked;
- `VerifyWindows.bat --references` on a fresh copy of the course (4 December, 26 minutes): each of its 27 tests as
  expected, its report the same, line for line, as the run for Lessons 01 to 20 below, times aside.
Not checked here: a hardware GPU.

## LESSONS 01 TO 20 ON WINDOWS, 3 and 4 December

Lessons 01 to 20 show runs made on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK
1.4.357 and lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`: every output measured again, every command a Windows
command, their fixits and shipped files included. Each lesson was redone by one agent and reviewed by another that did
not write it; every finding was fixed and re-checked. Lessons 21 to 40 followed (above).

Checked 3 and 4 December, each run here:
- traces: 20 of 20 lessons hold every check; page code blocks against the traces: 20 of 20;
- answer lines outside the held parts: 0 in every engine lesson (01, 05, 06, 10, 11, 15, 16, 17);
- shipped files (`lessons/renders/01` to `20`): no trace program and no answer; the lines the answer-line scan flags in
  03, 04, 10, 11, 14, 19 and 20 are lines the page gives outside the held parts, a colleague's shader the page gives
  whole, or plain Vulkan set-up, each judged so by the lesson's reviewer;
- pictures on pages 01 to 20: each compared with a fresh render, all identical;
- pages: `tools/check_pages.py` all ok; 14034 links and anchors, 0 broken; terms, navigation, site index and reviews
  rebuilt and checked;
- `VerifyWindows.bat --references` on a fresh copy of the course (4 December, 32 minutes): each of its 27 tests as
  expected. In test 22: the engine's tests against the reference engine 1304 of 1305, 7 skipped, the one failure
  Lesson 80's timing test (section 2 of `VERIFY.md`); the exerciser, all areas passed; the reference apps, 100 of 102
  through all five stages, the two failures Lesson 76's apps (lavapipe has no sparse binding). Every spec: 42 of 42
  checks. Review.bat on the reference engine: 253 suggestions.
Not checked here: a hardware GPU.

## TWO EARLIER WINDOWS RUNS, 8 AND 10 NOVEMBER, ON AN AMD RADEON RX 9070 XT

Kept here because Lesson 153 cites them: the cooperative-matrix check on a GPU that has cooperative matrices.

**The first Windows run of the second edition, 8 November** (VerifyWindows.bat on the shipped zip; Windows 10.0.26200,
MSVC 14.44 from Build Tools 2022, Vulkan SDK 1.4.357, AMD Radeon RX 9070 XT): tests 1 to 21 and 23 as expected —
TestEngine.bat's messages on an empty engine (lesson 01's 9 functions, a shader lesson, a non-number, 21, 8 upto,
bonus), RunApps.bat 62, the course helper and server, shadertool 4 of 4 and its window with hot reload, the
frame-debugger practice with 0 validation messages, and Lesson 153's cooperative-matrix check "ALL PASSED,
cooperative path included" (validation errors: 0). Tests 22 and 24 need the maintainer bundle and were skipped.
The coverage section found FixIt.bat and JudgeTests.bat run by no test: tests 25 (FixIt.bat 01a) and 26
(JudgeTests.bat 52) were added after this run and have not been run on Windows yet; test 21's and 24's expected
texts were corrected (VerifyCoopMat had been built with MSVC; the spec checks are 25, Lesson 33 having two).

**The fifth Windows run, 10 November** (the zip with the decal test's fix; same machine, SDK and compiler): every step as
expected. The engine's tests against the reference engine 1227 of 1227, 8 skipped for features this GPU lacks or
has, the decal test among those passing; test 22 56 of 56; the 25 spec checks; the cooperative-matrix check, its
cooperative path included; the window test with every line it asks for, in order (this time "reloaded" came twice
after the first edit, where the fourth run printed it once).
