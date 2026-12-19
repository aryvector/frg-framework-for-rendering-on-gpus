# Status

**3 December 2026.** Linux was dropped: the course is tested on Windows 11 (MSVC 19.51, lavapipe) only.

What exists, what does not. Checked by running things, not by memory.

**Lesson numbers.** On 3 November 2026 new lessons were added and every lesson renumbered so the numbers follow the
reading order. The entries below that were written before then use the old numbers; `RENUMBERING.md` maps old to new.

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

## THE FOURTH SHAPE, LESSONS 01 TO 29, 29 November

Lessons 01 to 29 are rewritten in the fourth shape; Lessons 30 to 154 keep the third edition's pages (below) until each
is converted. In the engine lessons (01, 05, 06, 10, 11, 15, 16, 17, 21 to 26) an idea is opened before it is built,
and a build step is a trace, the contract, further cases, "By hand" questions and "When you are stuck", with no line of
the answer outside the held parts. The shader lessons (02 to 04, 07 to 09, 12 to 14, 18 to 20, 27 to 29) keep their
guided steps (02 to 08) or "Work it out" (09 on), with nothing said twice and detail in closed "Deeper" boxes. Each of
the 29 had an independent review, every finding fixed and re-checked.

Checked 29 November on Linux (lavapipe, Vulkan SDK 1.4.357), each run here:
- traces (every code block on the page run, or listed with the reason it cannot be): 29 of 29 lessons hold every
  check. The checks in 14, 27 and 28 that quote Lessons 13 and 26 were brought up to those lessons' new wording,
  each first run against it, then the three traces rerun: 186, 58982 and 764 checks held;
- page code blocks against the traces: 29 of 29; answer lines outside the held parts: 0 in every engine lesson;
- pages: `tools/check_pages.sh` all ok; every link and anchor on every page resolves.
- term links on pages 01 to 29: each read in its passage; nine that attached a word used in another sense
  ("helpers", "view", "surface", "buffer", on Lessons 15, 16, 21 and 23) are kept plain, and those four pages rebuilt;
Not checked here: MSVC's wording, any Windows run, a hardware GPU, MoltenVK.

## THE THIRD EDITION, 12 November — LEARN BY DOING, AND THE FINAL CHECK

Entries further down this file are older, and say what was true on their own dates.

What changed (11 and 12 November):
- **Module layout.** The engine's 84 headers are in 12 module folders, `frg/include/<Module>/X.hpp`, included as
  `<Module/X.hpp>`; implementations go in `frg/src/<Module>/X.cpp`, each starting with `#include "Pch.hpp"`.
- **Engine and testing lessons** (79): every build step is the job, the idea, a figure where there is logic to
  picture, the rules (each with its reason), what the tests check; then a hint, the pseudocode and the maintainer's code,
  each behind press-and-hold; then what you see. No line of the answer outside the held parts.
- **Shader lessons** (24): 02 to 08 keep their guided steps and end with "Your turn", a new shader judged by its own
  spec; from 09 on, Part 3 is "Work it out": questions answered with a number, checked on the page, then a shader asked
  for with no lines given. Every spec in `shader-specs/` (41) has its answer checked.
- **App lessons** (51): from-scratch assignments. You write `main.cpp` and every shader; RunApps judges them in five
  stages. The reference apps are not in the course.
- **Reviews** rebuilt from the fixits and numeric questions: 27 chapter reviews and 12 surprise recalls.

The final check, 12 November, on Linux (lavapipe), each run here:
- engine tests against the reference engine: 1250 of 1250 passing;
- fixits: 155 verified, 0 faults; the testing lessons' judges: 5 of 5;
- shader specs: 42 of 42 checks pass (every spec, against the lesson's current answer);
- reference apps through RunApps: 56 of 56, all five stages;
- headers standalone: 97 headers, 0 warning or error lines; the learner build reaches "Not implemented yet" from an
  empty `frg/src`; lesson order: 74 lessons, 1278 functions placed, 0 faults;
- `VerifyLinux.sh`: all 16 steps ran;
- pages: `tools/check_pages.sh` all ok (prose, diagrams, navigation, site index, reviews, engine names, object layer,
  layout); 231 pages at 390 px: none wider, no script errors.
- Every lesson had an independent review. The last four (150, 152, 153, 154) were reviewed on 12 November; what each
  review found and what was done about it is in the maintainer's notes.

Not checked: nothing changed since 11 November has run on Windows. The `.bat` twins of the changed scripts
(TestEngine, RunApps, FixIt, the verifiers) follow the Linux ones, but only a Windows run can show they work.
`VerifyWindows.bat` is how to find out.

## THE REVIEW PAGES, REBUILT FROM THE FIXITS, 12 November

The review pages had been made on 27 September from the first edition's practice questions, which no lesson has any
more; `tools/make_reviews.py --check` crashed on it. It now builds them from what the lessons give today (plan,
sections 2 and 3): the fixits, copied as their warm-up shows them, and the shader lessons' questions answered with a
number. 27 chapter reviews, one after each complete chapter: every fixit the chapter's warm-ups showed (so a warm-up
skipped comes back), any fixit of its lessons that no warm-up shows (01c and 154a, rendered from the bundle as a
warm-up would render them), every question of its shader lessons in the lesson's order, and one older fixit from
before the chapter before. 12 surprise recall pages, two a part: a fixit from each of the lessons 3, 8, 15, 30 and 60
back, a distance with no fixit skipped. In all 155 fixits and 108 questions. On a review page a fixit's hints open by
press-and-hold, one after another (a warm-up's open with a click); a question's box checks the answer as on its
lesson. A page with no items is not made. Checked 12 November: `make_reviews.py --check`, navigation and the site
index; three pages driven in headless Chromium at 390 px (every question right and wrong, every hold, every link, no
sideways scroll, no console errors) and the other 36 opened and checked the same way except the answers and holds.

## THE SECOND EDITION, 8 November — EVERY LESSON REWRITTEN, REVIEWED ONCE, AND RE-VERIFIED

Every lesson is in the second-edition format: a fixit warm-up, step-by-step building with "What you write", "Why",
a figure where there is logic, "What you see now" (from a real run of each step) and "Compare with mine". New lessons:
87, 100, 101, 104, 108, 109 and the testing lesson 113. The current numbers of any lesson (tests, mutations caught,
measurements) are the ones on its page; entries further down this file are older and some of their numbers are not.

**Reviewed.** Every lesson had one independent review by an agent that did not write it, and every finding was fixed or
answered with evidence. A second full review was planned and then not run, by the course owner's choice (8 November,
to save usage); a handful of specific corrections were made in the final pass instead (Lessons 58, 114, 117).

**Verified on this machine (Linux, lavapipe), 9 November, after the last change.** With validation layer 1.3.275:
- the engine's tests against the reference engine, two full runs: 1248 of 1248 each, no crash;
- every fixit: 155 of 155 (the shipped code fails, the fix passes); every testing lesson's judge: 5 of 5; every
  fixit's and judge's output the same as the run before the 1.4.357 fixes, but for times and handles;
- the shader-lesson spec checks: 25 of 25; the reference apps and the engine exerciser through RunApps: 56 of 56;
- every page rebuilt: all signatures found, 0 navigation faults, 0 diagram collisions, 0 prose faults, no page
  wider than a 390-pixel phone screen; every measurement file a page names is shipped under lessons/renders/.
With validation layer 1.4.357 (see "Layer 1.4.357, measured here" below): the engine's tests 1248 of 1248; every fixit 155 of 155;
every judge 5 of 5; the reference apps 55 of 56, the 56th being the engine's tests, whose one failure then (Lesson
128) is fixed and passes; that apps run was not repeated.
VerifyLinux.sh was last run on 8 November: all 16 steps as expected (its step 5 then changed to Lesson 2, as
VerifyWindows.bat has it; that command was run on its own).

**Not verified here.** Any GPU but lavapipe; timings, which depend on the machine.

**The first Windows run of the second edition, 8 November** (VerifyWindows.bat on the shipped zip; Windows 10.0.26200,
MSVC 14.44 from Build Tools 2022, Vulkan SDK 1.4.357, AMD Radeon RX 9070 XT): tests 1 to 21 and 23 as expected —
TestEngine.bat's messages on an empty engine (lesson 01's 9 functions, a shader lesson, a non-number, 21, 8 upto,
bonus), RunApps.bat 62, the course helper and server, shadertool 4 of 4 and its window with hot reload, the
frame-debugger practice with 0 validation messages, and Lesson 153's cooperative-matrix check "ALL PASSED,
cooperative path included" (validation errors: 0). Tests 22 and 24 need the maintainer bundle and were skipped.
The coverage section found FixIt.bat and JudgeTests.bat run by no test: tests 25 (FixIt.bat 01a) and 26
(JudgeTests.bat 52) were added after this run and have not been run on Windows yet; test 21's and 24's expected
texts were corrected (VerifyCoopMat had been built with MSVC; the spec checks are 25, Lesson 33 having two).

**The second Windows run, 9 November, with the maintainer references** (the engine's tests and the reference apps on
the RX 9070 XT, validation layer from SDK 1.4.357): the spec checks 25 of 25, the exerciser and the three TestEngine
fault checks passed, 54 of 56 reference apps; then three things lavapipe had hidden, all fixed here and waiting for
the next Windows run:
- the engine's tests stopped after 121 of 1233 with a crash in Lesson 108, right after the layer reported a dispatch
  with no pipeline that the test only recorded. A driver need not survive a call the layer reports, recorded or not,
  so every GPU test's setup (frg/tests/GpuDevice.hpp) now has a messenger that returns VK_TRUE for an error: the layer
  then skips the call (measured: Lesson 108, cases 11 and 12). The suite here: 1247 of 1247 with it;
- Lesson 108's name test read the name in the layer's text; the 1.4.357 layer keeps it only in the report's objects,
  which the test now checks;
- Lesson 76's app refused a mip tail; the RX 9070 XT puts level 2 on in one, so the app now binds the tail whole (that
  path cannot run on lavapipe, which has no tail).
Also measured there: fixit 01a counts 17 uploads with MSVC (14 with GCC); the 1.4.357 layer calls VK_LAYER_ENABLES
deprecated (Lesson 109 quotes it). Known since: forgetting the wait in Lesson 15's ImmediateSubmit crashes the run
(on lavapipe too, with or without the new messenger).

**The third Windows run, 9 November** (the same machine and SDK): no crash; the engine's tests 1216 of 1226 (8 skipped
for features this GPU lacks), the reference apps 55 of 56 (the 56th is that engine run), Lesson 76's app passing on the
RX 9070 XT. The ten failures, each fixed here:
- four ray tracing tests (Lessons 114, 118, 124, 134): an acceleration structure's instances must start at a multiple
  of 16 bytes (VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715), and the tests' allocator had put them at an
  address ending 0x...6cc; such buffers now get a memory block of their own (frg/tests/GpuKit.hpp);
- Lesson 149: 0 / 0 came out finite, as Vulkan allows without SignedZeroInfNanPreserve; the shader now writes NaN and
  infinity as their bits;
- Lesson 15: the name test read the layer's text; it now reads the report's objects, as Lesson 108's does;
- Lesson 25: the depth bias for D32_SFLOAT differed from r = 2^(e - 23); the specification's "bits in the mantissa"
  may be read as 24, and the test accepts r and r halved (a wrong guess: see the fourth run, below);
- Lesson 50: the depth formats reported two storage-without-format bits as buffer features; the test checks the
  features a buffer of those formats can use;
- Lesson 109's two GPU tests: see the next paragraph.

**The fourth Windows run, 9 November** (the zip of 9 November with the 1.4.357 fixes; same machine, SDK and
compiler): every step as expected but one GPU test, 1226 of 1227 passing, 8 skipped: test 22 counted 55 of 56, the 56th
being that suite (the 51 apps, the exerciser and the three TestEngine checks passed); the 25 spec checks passed; the
window test showed every line it asks for. The one failure, Lesson 25's
"A depth bias lets a decal win over the wall it lies on", now printed its offset: the decal 0.030011 in front of the wall
at pixel (5, 3), where DepthBias gives 0.030000. r at that depth is 2^-24, far under the test's 10^-5, so the third
run's r-halved guess could not have been the cause; it is taken out. The decal's corners were off the subpixel grid;
snapping them to steps of 1/256 and taking the depth from the snapped corners gives 0.0300108 (worked out in a script,
not measured on that GPU). The test's decal now has its corners on the grid of 1/16, which no GPU's snapping moves, and
Lesson 25's Steps 7 and 8 say so.

**The fifth Windows run, 10 November** (the zip with that fix; same machine, SDK and compiler): every step as
expected. The engine's tests against the reference engine 1227 of 1227, 8 skipped for features this GPU lacks or
has, the decal test among those passing; test 22 56 of 56; the 25 spec checks; the cooperative-matrix check, its
cooperative path included; the window test with every line it asks for, in order (this time "reloaded" came twice
after the first edit, where the fourth run printed it once).

**After the fifth run, 10 November** (none of it run on Windows yet):
- Review.bat finds clang-tidy on PATH, in `C:\Program Files\LLVM\bin` (the LLVM installer cannot add itself to a
  PATH over 1024 characters), or in Visual Studio's "C++ Clang tools for Windows"; runs it file by file; prints a count
  and what the named checks mean, as Review.sh does. VerifyWindows has a test 27 that runs it on the reference engine
  in test 22's scratch copy (Review.sh there with clang-tidy 18: 121 suggestions). Test 17's Expect lines never reached
  the report (an unclosed quote put the redirection inside it); fixed, and a scan of every batch file finds no other.
- Lesson 101's last GPU test makes its device with each of depthClamp, alphaToOne, tessellationShader and
  geometryShader the GPU offers, so the RX 9070 XT, which lacks alphaToOne, runs it; with all four forced off it passes
  on lavapipe with both layers. Lesson 92's skip names the feature missing. Mutations of both unchanged.
- Lesson 79's four OPAQUE_FD tests stay skipped on Windows: the engine's sharing is file descriptors only
  (ExportMemoryFd, ImportMemoryFd); Windows needs Win32 handles, a change to Lesson 79 itself.
- Every page that quotes layer 1.3.275's messages (21) says so, and how 1.4.357's differ; so do both setup guides.
  WINDOWS-SETUP has a clang-tidy section; TODO.md rewritten.
- Engine tests 1248 of 1248 on lavapipe with layers 1.3.275 and 1.4.357.

**The sixth Windows run, 11 November** (the zip of 10 November): every step as expected. The engine's tests 1228 of
1228, 7 skipped (Lesson 101's now runs); test 22 56 of 56; 25 spec checks; test 17's Expect lines in the report; test
27 found clang-tidy on PATH and reviewed the reference engine: 3378 suggestions, 3178 of them in the Vulkan SDK's own
headers, 49 in the engine's, 151 in refimpl.cpp.

**After the sixth run, 11 November** (none of it run on Windows yet):
- Review.bat and Review.sh pass the SDK's headers with -isystem, as system headers, so clang-tidy reviews the
  engine's code and not Vulkan's. VerifyWindows test 27 says what to expect.
- Lesson 79 shares memory on Windows: ExportedMemory has win32Handle; AllocateExportable takes the handle type
  (OPAQUE_FD by default); ValidateMemoryImport holds OPAQUE_WIN32 and OPAQUE_WIN32_KMT to the same rules, with VUID
  01743; ExportMemoryWin32 and ImportMemoryWin32, whose import leaves the handle the caller's (the specification:
  "does not transfer ownership"), answer FeatureUnsupported off Windows. Its four sharing tests run through the
  system's handle type; on Windows three run, the pipe test staying Linux's. Two new tests: the Windows rules, and the
  calls off Windows. 16 tests. The Windows half of the engine and the tests was compiled with MinGW here, not run.
  Mutations: 31 of 35 caught, none crashed; the one Windows-only mutation (AllocateExportable always OPAQUE_FD) can be
  caught only on Windows. Lesson 79's page has a Step 11 for it.
- 55 pages that said RunApps.bat or JudgeTests.bat had not been run on Windows say what was run (the reference apps
  passed all five stages on Linux on 9 November and on Windows on 10 November; JudgeTests.bat only on an empty engine);
  Lesson 153 quotes the cooperative-matrix check's Windows result.
- The shader-lesson pilot: Lesson 04 ends with "Your turn", a ring judged by shader-specs/lesson04-ring.spec (13
  checks); Lesson 09's Part 3 is the model whole, six questions checked on the page, and the shader with its edge cases
  named and no lines given. Every mistake either answer names was measured (lessons/04/turn and lessons/09/turn:
  variants.py, variants.out). The maintainer's spec checks are 26 (the ring added): 26 of 26 here.
- Engine tests 1250 of 1250 on lavapipe with layers 1.3.275 and 1.4.357; fixits 79a and 80a on both.

**Layer 1.4.357, measured here, 9 November.** The validation layer of the Vulkan SDK 1.4.357 was built from its
source (Vulkan-ValidationLayers, tag vulkan-sdk-1.4.357.0) and the whole engine suite run with it on lavapipe
(VK_LAYER_PATH): 1244 of 1247. All three failures were real, and are fixed:
- Lesson 109 was built on layer 1.3.275's text, which carries a message's ID in brackets; 1.4.357's does not, its IDs
  changed (VVL-DEBUG-PRINTF, BestPractices-...), it runs debug printf with GPU-assisted validation (VUID 02968 is gone
  from its specification), and its status message is a list. Every measurement was run again with 1.4.357
  (renders/make357.out), the page says what each version did, and the engine gained a LayerListener that hands on
  each message's ID from pMessageIdName, which both versions give; PrintfText reads both layouts. 7 tests, each
  passing on both versions;
- Lesson 92's mesh draw counted clipping primitives in a statistics query, which a mesh draw forbids
  (VUID-vkCmdDrawMeshTasksEXT-pipelineStatistics-07076, in 1.3.275's specification too; that layer does not check
  it). The mesh draw's triangles are now counted by a VK_QUERY_TYPE_MESH_PRIMITIVES_GENERATED_EXT query; the counts
  are the same, 8192, and both layers report nothing.
Also found with 1.4.357: Lesson 113's reference test matched a VUID by 1.3.275's brackets; it now matches the end of
the link to the rule, which both versions write, and accepts the VUID 1.4.357's specification gave the stride rule
of its own (queryCount-12254 and -12255; 1.3.275 had it in flags-00822 and -00823). Its judge passes on both
versions.
Then every fixit and judge with 1.4.357: synchronization validation in 1.4.357 tracks a shader's reads and writes
through its descriptors only with its setting syncval_shader_accesses_heuristic on (off unless set; 1.3.275 always
tracks them), so fixits 68a and 70a passed their broken code and Lesson 72's judge missed three planted bugs. The
course now turns that setting on wherever it turns synchronization validation on: the tests (frg/tests/GpuDevice.hpp,
Test36Swapchain.cpp) and fixits 26a, 66a, 67a, 68a and 70a chain a VkLayerSettingsCreateInfoEXT, and RunApps sets
VK_KHRONOS_VALIDATION_SYNCVAL_SHADER_ACCESSES_HEURISTIC=true; 1.3.275 gave the same output with either. Lessons 26
and 109 say so. With it on, the setting's check (which its manifest warns "can produce false-positives") reported
Lesson 128's GPU test: two frames writing different words of one buffer, a range it takes whole; each frame now
writes a buffer of its own. Nothing here is run on Windows yet.

**Found and fixed in the final pass, course-wide:**
- the test reporter counted a test whose only failure was FAIL or FAIL_CHECK as passing (frg/tests/TestMain.cpp);
- START-HERE left out the five testing lessons ("154 of 149 lessons"); 24 pages scrolled sideways on a phone;
- 21 fixit pages now say what the reference engine's file name (Reference.cpp) in their output means.

**Known limits, each stated on its page:** plausible mistakes that no check sees on this GPU, each named on its page
(among them Lessons 73, 76, 84, 103, 125, 131, 147, 148, 152 and 154; several are missing barriers that neither
lavapipe nor the layer shows);
three tests that catch a learner's division by zero or empty list by crashing, as the last test of their lesson
(89, 92, 139); one plausible mistake that hangs the run (144); a check in Lesson 106 that relies on how x86-64
shifts by 32; Lesson 153's shader assumes one subgroup per workgroup, which Vulkan does not promise; Lesson 77's
timings are from 6 November and were not re-timed on a quiet machine.

## LESSON 01 REDONE, 3 November — A TRIAL OF THE NEW LESSON FORMAT

Lesson 01's page rewritten in small steps (14 bites, each with a chip: basics, quick, or think it through), an outcome box
at the top, nine diagrams (state diagram, translation units, three flowcharts), answers in dropdowns, and the long design
discussion moved to "Going deeper". Fixed two faults of the old page: it said the observers were given (they are not), and
it gave Reset's order two ways. Checked: the page's own answers pass the real lesson 01 tests 12 of 12, and adding them one
step at a time gives exactly the "still missing" counts the page says (9, 8, 6, 5, 4, 3, 2, 1). Page checks 7 of 7; 233 pages,
0 structural problems. Four names allowed in tools/api_names_allow.txt (Setup, ExecuteIteration, Cleanup, OwnedBuffer), each
with its reason. Other lessons unchanged until the learner has seen this one.

## THE FINAL CHECK, 16 October — FROM THE SHIPPED ZIPS, ON A FRESH MACHINE

Both zips restored into an empty workspace, the toolchain installed fresh (lavapipe, Mesa 25.2.8, LLVM 20.1.2; validation layer; glslang,
shaderc). Results: the engine suite **768 of 768** (755 in "upto" plus the 13 harder problems), none skipped; the reference harness **11 of
11**, its "every lesson on this GPU" step 755 of 755, as on the RX 9070 XT; **147 of 147** lesson specs; the learner build reaching "Not
implemented yet" and the lesson-order walk **855 functions placed, 0 faults**; **233 pages, 0 structural problems**; the object-layer guard
**0 and 0**. **Found and fixed**: the search index (assets/site-search.js) was out of date in the shipped zip — the last packaging regenerated
STATUS.html but not the index, so search missed the third Windows run's note; a stray shader-specs/.frg_check.png from 19 September (clean.sh
does not cover that folder); Python __pycache__ folders under tools/, now excluded from packaging.

## THE THIRD WINDOWS RUN, 28 September — 755 OF 755 ON THE RX 9070 XT

24 of 24; test 22 "every lesson on this GPU: passed - 755 of 755" (740 + the guard's 15, compiled by MSVC, none skipped); 11 of 11; 147 of 147.
The guard's effect shows in the empty-engine counts: test 19's "and N more" rose from 660 to 695 — exactly the 35 functions no test had
called, now asked of a learner and checked — and test 17's (lessons up to 20) from 319 to 330, those among them in Lessons 15 and 20.
**Item 6 is closed on both machines.**

## ITEM 6 CLOSED: THE OBJECT-LAYER GUARD, 0 AND 0, 28 September

**tools/check_object_layer.py is a step of tools/check_pages.sh** ("object layer"): all 431 public functions of the 18 object-layer headers are
called by a test and named on a page or commented. **The 35 untested**: 15 new tests in nine lesson files — a pure "the remaining setters land in
the description" test per builder (values other than the defaults, so a setter that stores nothing cannot pass), and small GPU checks
(CommandPool::Handle, CommandPoolBuilder::Build, ShaderModule::Stage and Spirv, SemaphoreBuilder::Build, AddDescriptorSetLayout with a real
layout, SetCache with a real cache); AddLayoutFromReflection checked against real shaders' push-constant ranges (16 bytes, fragment; 4, compute).
**The 64 untaught**: a ///< comment on each declaration — what it does, its default where read from the description struct (and none claimed where
not verified), when to change it; SetAspect's says a depth format's view takes its aspect from the format, after checking the reference's
MakeImageViewCreateInfo does. **The guard itself broken on purpose** (a scratch copy with one test and one comment removed): it named exactly
StagingRing::Capacity and InUse, and SetPreTransform, exit 1. Suite **768 of 768**; learner build and lesson order clean; 7 of 7 page checks.

## THE SECOND WINDOWS RUN, 28 September — THE WHOLE SUITE ON A REAL GPU: 740 OF 740

24 of 24 tests; test 22: 11 of 11, and **"TestEngine, every lesson on this GPU: passed - 740 of 740 passing"** — none skipped, on the RX 9070
XT with the validation layer on. **MSVC compiled every GPU test file first time** (they had only ever met g++). So Item 6's GPU tests pass
against the reference on a real driver: several memory types, pools a driver really refuses, the swapchain in a real window. **What it does not
show**: that the mutations are caught there — they have only run on Linux. Lesson 30's page had claimed the Windows run "checks" Lesson 31's
semaphore bug; it only confirms the correct loop. Reworded to say exactly that.

## THE USER'S WINDOWS RUN, 28 September — ALL 24 TESTS PASSED; AND WHAT IT HAD NOT YET RUN

Every test passed on the RX 9070 XT (MSVC 14.44, SDK 1.4.357): scripts, the course helper, shadertool's window and hot reload, the
cooperative-matrix check, the exerciser's twelve areas, all ten reference apps, all 147 spec checks. **But reading the harness showed the
engine's own test suite had never run there**: the "sanitize passes the correct engine" step runs TestEngine 5 only — Lesson 05, which has no
GPU tests. So Item 6's GPU tests (Lessons 10 to 90) had met only lavapipe. **Added to both harnesses** (VerifyReferenceApps.bat,
run_reference_apps.sh): "TestEngine, every lesson on this GPU" — TestEngine 122 upto against the reference engine, passing only with exit 0 and
no "skipped: no Vulkan device" (a device is present, so a skip is a failure of the check); on failure the failing tests and the log's path.
Linux: **740 of 740** (the 13 harder problems are not in "upto"). VerifyWindows test 22's text says what to expect. **Not yet run with MSVC**:
the GPU test files are new since the last Windows run — a compile error there is possible and would show in this step.

## ITEM 6 — THE CLOSING STEP, IN PROGRESS, 28 September

**Reference apps rerun with the counting allocator: 10 of 10** (the three TestEngine checks, the exerciser's twelve areas, Lessons 73, 90, 105,
123, 124, 125; 689 s) — no app relied on pools handing out more than they hold. **tools/check_object_layer.py**, the guard: every public
function in the 18 object-layer headers (those docs/OBJECT-LAYER-PLAN.md lists; 431 functions) must be (T) called by a test — measured from
the undefined symbols of every test file compiled against the course's own headers, as a learner's build compiles them; inline functions by
their name in the test sources; ABI tags stripped; Create counted through its builder's Build, which the contracts define as Create(desc_) —
and (D) named on a lesson page or commented where declared. **First run: 35 untested, 64 untaught — all real, after two tool fixes.**
Untested: builder setters no test touches (AddFlags, AddExtensionStruct, SetDebugName, SetDepth, SetMultisampleState, SetLayout, ...), a few
accessors (ShaderModule::Stage and Spirv, CommandPool::Handle, StagingRing::Capacity and InUse), SemaphoreBuilder::Build, CommandPoolBuilder::Build,
DescriptorWriter::WriteBuffers. Untaught: setters and accessors with no comment (SetMagFilter, SetTiling, SetClipped, Allocation::IsValid,
Queue::FamilyIndex, InstanceBuilder's and DeviceBuilder's setters, ...). **Next**: one pure test per builder that every setter lands in Desc(),
small GPU checks for the accessors and the two Builds; an accurate comment on each untaught declaration; the guard into tools/check_pages.sh;
then the user's Windows run.

## ITEM 6 — LESSON 90 DONE: the ray tracing pipeline builder — ALL FOURTEEN LESSONS DONE, 28 September

**Three GPU tests** in Test90RtPipelineBuilder.cpp (Lesson 90 now 18), shaders embedded (Test90Spirv.hpp), acceleration structures built raw
with Lesson 85's pure helpers, a minimal shader binding table by hand (Lesson 94's PlanSbt comes later): a pipeline with three distinct group
handles, binding at the ray tracing point; **rays traced through one triangle — red at the centre, blue at the corner**; Build refusing a
recursion depth above the device's and a closest-hit shader in a general group. Suite **753 of 753**. **4 mutations, all caught.** **Found**:
the test's default descriptor allocator could not hold an acceleration structure — the allocator's counting (Lessons 25-26) refusing a set its
pools cannot hold, correctly; the refusal now **names the short type and the counts** ("it needs 1 acceleration structure (a pool holds 0) -
raise it with SetDescriptorsPerSet"), from a local name function (vk_enum_string_helper.h is not in every install). **Lesson 90's page had no
Run the tests section and no Done when at all** — added, in the course's shape. Taught: "Building it, and tracing"; item 5.
**Left: the closing guards (every public engine function tested and taught), a full rerun of the reference apps (the allocator now counts —
any app relying on default pool sizes would show it), and the user's Windows run.**

## ITEM 6 — LESSON 30 DONE: surfaces, the swapchain, the frame loop, 28 September

**Five GPU tests** in Test30Swapchain.cpp (Lesson 30 now 21); suite **750 of 750**. A
SurfaceRig makes the instance with the surface extensions, the platform surface — **a real Win32 window on Windows (user32 linked by
#pragma comment in the test file alone, TestEngine.bat untouched), a headless surface elsewhere** — Surface::Adopt, a presenting device and an
allocator; no platform surface extension, an honest skip. Tests: a surface adopted and destroyed cleanly, binary semaphores; a swapchain within
the surface's limits; frames acquired, drawn and presented, the drawn green read back from the image; frame slots rotating over 12 frames,
never the same slot twice running; Recreate at 96 x 72 and frames going on. **6 mutations: 5 caught; the sixth — Lesson 31's render-finished
semaphore per slot instead of per image — passes on the test machine, measured: a headless surface presents instantly, so the moment the bug
needs never comes**; the lesson says so, and the Windows run is where it can show. No reference bugs. Taught: "The frame loop, for real" (a
diagram of the hand-overs), three items (9 now), Done when 21. **Next: Lesson 90, the ray tracing pipeline builder.**

## ITEM 6 — LESSONS 41 AND 45 DONE: compute pipelines, timelines, submission, command-buffer states, 28 September

**Six GPU tests** (Lesson 41: two, now 12; Lesson 45: four, now 21); suite **745 of 745**. Compute: an engine-built pipeline binding at the
compute point and filling 256 values; a specialization constant (3) and a push constant (100) both arriving — i x 3 + 100 checked. Timelines:
created at 5, raised from the host, a short wait a Timeout logged by no one; the GPU raising one through SubmitBuilder; **a GPU wait holding a
fill back — measured, not done after 50 ms while the counter sat at 0, done at once after the host signalled 10**; a CommandBuffer's state
following a real submission, a Begin while Pending refused. **10 mutations, all caught.** One made a test **hang** after failing — the
host signal never landed, and destroying the device waited forever for the GPU work behind it; the test now releases that work with a raw
vkSignalSemaphore on the way out, however it fails. No reference bugs this pair. **Next: Lesson 30 (the swapchain), alone.**

## ITEM 6 — LESSONS 36 AND 40 DONE: the bindless table, pipeline caching, 28 September

**Five GPU tests** (Lesson 36: two, now 9; Lesson 40: three, now 11); suite **739 of 739**. The bindless table judged by a compute shader
reading elements 0, 1 and 2 of a fresh table holding red, green and blue (RawCompute.hpp now takes several set layouts); a full table refusing,
a removed index given out again. The cache saved, loaded (Info line with path and bytes) and built through; the saved blob's header checked
against this device with InspectCache; a missing and a foreign file each a Warning, never an error. **8 mutations, all 8 caught.** One test
mistake of mine, caught at once: the expected header left headerSize 0 (BadHeaderSize). **Measured and taught**: lavapipe's saved cache is
**exactly 32 bytes, the header alone** (vendor 0x10005, device 0) — that driver caches no pipelines, so the tests check that caching works,
not that it is faster; the lesson says so. Taught: "The table on the GPU" and "A cache on disk"; items 36: 3, 40: 4. **Next: 41 + 45.**

## ITEM 6 — LESSONS 25 AND 26 DONE: descriptors, 28 September

**Seven GPU tests** (Lesson 25: five, now 16; Lesson 26: two, now 14), judged by a compute shader writing 256 values through the set — a raw
compute pipeline (**tests/RawCompute.hpp**, embedded SPIR-V), since the engine's compute pipelines are Lesson 41's; Lesson 25 writes its sets
raw, since DescriptorWriter is 26's. Suite **734 of 734**. **Found, the largest this turn**: the reference **DescriptorAllocator opened a new
pool only when the driver refused**, and **lavapipe refuses nothing — measured, a pool of maxSets 2 gave four sets, and one with room for two
descriptors gave four sets needing four; the layer silent**. So every set came from the first pool: invalid, reported by nothing, and the
test that should have caught it passed because the driver forgave it. Now the allocator counts sets and descriptors per pool itself (header:
setsInPool_, usedInPool_, PoolCount(); ROADMAP updated), the driver's refusal kept as a second net; tests assert exact pool counts (7 sets,
pools of 2 → 4 pools; six two-buffer sets, pools of 10 buffers → 2; resets keep 3). **The sampler test moved from Lesson 21 lands here**:
a 2 x 1 black-white texture sampled at u = 0.5 — nearest one texel's whole value, linear 0.5 within a hundredth. **6 mutations, all caught**.
Taught: "Layouts and pools on the GPU" (the allocator's story, measured) and "Writes the shader can see"; items 25: 5, 26: 3. **Next: 36 + 40.**

## ITEM 6 — LESSON 21 DONE: images, layouts, samplers, 28 September

**Six GPU tests** in Test21Images.cpp (Lesson 21: 23), each checked by what the GPU copies back: an image with its memory and view, cleared and
read; TransitionImage changing the layout the GPU sees (colour and depth aspects; a depth image then used as an attachment); a full 16 x 16 mip
chain, the 1 x 1 level written and read; a wrapped image used after its wrapper is gone; moves returning memory once; samplers, anisotropy on a
device with samplerAnisotropy switched on through VkPhysicalDeviceFeatures2. **tests/GpuKit.hpp**: the heap kit (device, allocator, pool) and
Run/Words helpers, shared from here on. Suite **727 of 727**; lesson order **697 placed, 0 faults**. **8 mutations, all 8 caught** (anisotropy by
the existing pure test). **Found**: the reference **Image::Create made a view whatever the usage** — a transfer-only image cannot have one
(VUID-VkImageViewCreateInfo-image-04441); the contract now says a view only when the usage allows, View() null otherwise, Wrap likewise; ROADMAP
table updated. **Moved**: "a sampler samples as its settings say" goes to Lesson 26, where binding a sampler to a shader is the subject.
**Measured and taught**: lavapipe supports samplerAnisotropy up to 16; a 16 x 16 texture has five mip levels. Lesson 21 teaches it: "Images and
samplers, for real" (a diagram of an upload's layouts); four items (9 now); Done when 23, six on the GPU. **Next: Lesson 25.**

## ITEM 6 — LESSON 20 DONE, 28 September

**Ten GPU tests** in Test20Pipeline.cpp (Lesson 20: 43), judged by the pixels drawn into a raw 16 x 16 RGBA8 image (the engine's Image is Lesson
21's) and read back through a Lesson 15 buffer: a pipeline from SPIR-V drawing the pushed colour, Pipeline's handle, layout and bind point; vertex
input placing a triangle in one corner only; the reflected vertex layout drawing the same; culling by front face; the depth test keeping the
nearer surface though the far is drawn last; alpha blending half red over blue; a specialization constant; modules from words and from a .spv
file; bad SPIR-V and a vertex-less pipeline refused; a GLSL file compiled at run time (only where shaderc is). The shaders are embedded SPIR-V
(**Test20Spirv.hpp**, as Lesson 16's are), so no test needs a compiler to run. Suite **721 of 721**. **Found**: the reference
**ShaderModule::Create passed words that are not SPIR-V to the driver** (VUID-VkShaderModuleCreateInfo-pCode-08737); the contract now requires
the magic-number check, the reference does it, ROADMAP's table records it. **Nine mutations**: 8 caught by the intended tests (push constants
dropped from the layout; validation skipped; the SPIR-V check removed; Bind at the wrong bind point; reflected inputs at offset 0; specialization
dropped; the depth format missing from the rendering info; modules destroyed before the pipeline is created); the ninth — every reflected input
read as vec3 — draws identically with these shaders (a vec2 read as three floats only fetches a component the shader ignores), so it is recorded
as equivalent, not missed. **The reflected-layout test was strengthened first**: with one vertex input, offset 0 is always right, so it now
uses two, interleaved (Test20Spirv.hpp gained twoinputs.vert and colour.frag). **Measured and taught**: a two-stage pipeline from embedded
SPIR-V built in 0.6 to 0.8 ms; from GLSL files, 108.5 ms compiling the vertex shader, 69.0 the fragment, 181.8 ms in all — the build time is
the compiling (Lesson 40's cue). **Lesson 20 teaches it**: "From a description to a pipeline that draws" (a diagram of Build's steps and their
errors) and "What the pictures prove"; three items (8 now); Done when 43, ten on the GPU. Lesson order 675 placed, 0 faults. A template name in
these notes had broken STATUS.html's structure (unquoted `<...>` read as a tag); quoted. **Next: Lesson 21.**

## ITEM 6 — LESSON 15 DONE: the first work sent to the GPU, 28 September

**Ten GPU tests** in Test15Buffer.cpp (Lesson 15 now 21); suite **710 of 710**; lesson order **644 placed, 0 faults**. Fences (created as asked,
waited on, reset; a wait that runs out is ErrorCode::Timeout and logs nothing); command pools (primary and secondary — a secondary really recorded
and executed from a primary); Queue::Submit with a fence, by hand; ImmediateSubmit returning only once the work has run; buffers (memory bound,
Write bounds-checked, the GPU copying back exactly what the CPU wrote); StageUpload into device-local memory, checked by a GPU copy back; device
addresses; moves returning memory exactly once. Every wait bounded. **15 mutations**: 13 caught by the intended tests; StageUpload unchecked
crashes (the crash names the test; the hint explains); **ImmediateSubmit never freeing its command buffer cannot be caught by any test** —
Vulkan has no way to count a pool's command buffers (bounded: destroying the pool frees them).

**Found and fixed**: (1) **the reference Buffer::DeviceAddress asked Vulkan for the address of a buffer made without SHADER_DEVICE_ADDRESS** —
invalid (VUID-VkBufferDeviceAddressInfo-buffer-02601); Buffer.hpp gains usage_ (ROADMAP table updated). (2) **MissingReport placed
`Result<std::vector<VkCommandBuffer> >::operator bool` in no header** — the owner was looked up with its template arguments on; 135 lesson-order
faults, all this one symbol; fixed. (3) My test helper moved the Device after making a pool from it: vkAllocateCommandBuffers: Invalid device —
now taught ("objects remember the device they came from"). (4) A fence test that could hang forever on the very bug it tests: every wait bounded.
(5) The test program's output unbuffered before main, so a killed hang keeps its FAILED line; the queue test runs before anything that could hang.
**Measured and taught**: an ImmediateSubmit round trip, 0.012 ms on lavapipe — the "GPU" is the CPU, so waiting costs nothing there, and the
lesson says why it still does not belong in a frame; a copying move and three destructions left 18,446,744,073,709,549,056 bytes "in use" — a
negative number wrapped around, invisible to Vulkan. **Lesson 15 teaches it**: "Making the GPU do something" (a diagram of the round trip) and
"A buffer, for real"; five items (8 now). **For the guards step**: the walk accepts functions from headers no lesson claims (Sync.hpp,
Command.hpp) — the guard must give every object-layer header a teaching lesson, split headers included.

**Two headers the plan had missed** (a scan of every reference function that calls Vulkan: 17 headers, 15 in the plan): Extensions.hpp —
a Lesson 10 test now compares EnumerateInstanceExtensions and EnumerateInstanceLayers with the loader's own lists (Lesson 10: 63 tests, 24 on
the GPU; suite 711 of 711) — and ShaderModule.hpp, Lesson 20's. **Next: Lesson 20.**

## ITEM 6 — LESSON 11 DONE: the allocator on real memory, 28 September

**Nine GPU tests** in Test11Allocator.cpp (Lesson 11 now 21: the free list's 12, and these); suite **700 of 700**; lesson order **596 placed,
0 faults**. The key test binds a real VkBuffer at the allocation's offset, so the validation layer checks alignment, range and memory type at
once; others: blocks shared, aligned, never overlapping; an oversized allocation's own block and its Warning; freed neighbours merged and
reused; trimming; the destructor freeing every block (checked after the device is gone); device-address memory really allocated with the
flag (binding a device-address buffer is the check); a moved allocator; no type fits, an error. A shared helper, **tests/GpuDevice.hpp**
(MakeGpu: the learner's instance and device, optional builder tweak), serves every lesson from here on. **14 mutations, all 14 caught** by
the intended tests. **The validation check now explains errors reported at destruction** ("something made from the device was still alive
when the device was destroyed: a leak, not a mistake in this test's main step"), for every GPU test. **Measured, and taught**: lavapipe
allows 4,294,967,295 allocations (the specification promises 4096 — so one-allocation-per-buffer cannot fail on the test machine, and a test's
wording was corrected to say so); a 1000-byte storage buffer aligned to 64 lands at 64 after a 3-byte allocation, the 61 bytes kept free;
a destructor that frees nothing reports VUID-vkDestroyDevice-device-05137 once per block; a copying move gave 12 errors. **Lesson 11 teaches
it**: "The allocator, on real memory" with a diagram of that measured layout, sub-sections on giving memory back and on why the allocator
cannot be defaulted; three items (7 now); Done when 21, nine on the GPU.

## ITEM 6 — THE DEVICE DONE (Lesson 10), 28 September

**Twelve device GPU tests** in Test10Creation.cpp, and **one more instance test**; Lesson 10 now **62 tests, 23 on the GPU** (39 and 23 skipped
with FRG_TEST_NO_GPU=1); suite **691 of 691**; lesson order **577 functions placed, 0 faults**. Tests hold on any GPU: where the answer depends on
the hardware they ask raw Vulkan (which formats, which memory type, which feature is missing — found by scanning the GPU's own Vulkan 1.2 list),
and "features enabled" *uses* one (a timeline semaphore, which the layer rejects on a device created without the feature). **23 mutations**
(the instance's nine, twelve for the device, two new): **20 caught by exactly the intended test**; one crashes by nature (the dangling callback)
and names its test; **two cannot be caught on lavapipe, measured**: it has **one memory type** (flags 0xF), so FindMemoryType's first and last fit
coincide, and **identical colour and depth sample counts** (0x5), so reading colour alone gives the same answer — on hardware with more, the same
tests separate them (a check asking for no particular properties must return type 0).

**Found and fixed**: (1) **the engine was deaf during vkDestroyInstance** — a device never destroyed is reported there, after the lasting
messenger is gone; measured, that leak counted zero. Instance::Create now also chains a VkDebugUtilsMessengerCreateInfoEXT into pNext (safe:
callback_ outlives the instance); measured after: reported as VUID-vkDestroyInstance-instance-00629, counted. Contract, ROADMAP table, lesson,
and a test ("Something left alive when the instance goes is still reported") updated. (2) **The reference's DeviceBuilder::Build never logged
the "Selected ..." line its contract requires** — no test checked logging; one does now, capturing the log through a MemorySink ("Build says
which GPU it chose, and why"), proven by a mutation. (3) My device-deleter test checked before the instance was gone; fixed. **Lesson 10
teaches it**: "Creating the device, step by step", a diagram of seven steps and four failures, sub-sections on what the device can find for
you and on the report that almost got lost; two items (13 now); the instance's step 6 now "two messengers, really". Measured on the test
machine: llvmpipe, a cpu, reports Vulkan 1.4 against the instance's 1.3; 161 device extensions; one queue family; lacks 3 of 48 Vulkan 1.2
features; D32_SFLOAT; 4 samples. **Next: Lesson 11, the memory allocator.**

## ITEM 6 — THE INSTANCE DONE (Lessons 05 and 10), 28 September

**Ten GPU tests** for creating the instance, in **Test10Creation.cpp** — not Lesson 05: `Instance::Create` returns a Result and checks every call
with FRG_CHECK, both Lesson 10's, so a Lesson 05 learner cannot write it (the lesson-order walk: 14 faults with the tests in 05; 0 in 10).
Reference: suite **678 of 678**; Lesson 10 **49 of 49**, or 39 and 10 skipped with FRG_TEST_NO_GPU=1. **Nine mutations** of the reference
(no messenger; optional extensions as required; only the first missing name; the callback's user data a local copy; the desired version
reported; layers unchecked; the minimum unchecked; the messenger's deleter doing nothing; devices counted, never fetched): eight caught by exactly
the intended test with a plain message; the ninth — a dangling user data pointer — crashes, and the crash names its test. Hints rewritten from
what the mutations showed. **Lesson 10 teaches it**: a long section, "Creating the instance, step by step", with a diagram of the seven steps and
their four failures, and three sub-sections — what the layer does and does not do (measured: the layer reported a queue priority of 2.0, and the
driver created the device anyway), the two lifetimes that matter, what the instance can tell you — every number measured (loader 1.3.275, 18
extensions, 4 layers, desired 1.4 negotiated to 1.3); two new implementation items (now 11); "Done when" 49; a stale sentence about upgrading
Lesson 05 from optional replaced. Lesson 05 points ahead.

**Bugs found on the way, all fixed**: (1) **MissingReport told learners to write Instance::Create in src/Device.cpp** — `class Instance;` in
Device.hpp, a forward declaration, claimed the class; definitions now claim first. (2) **The reporter never showed CHECK_MESSAGE or INFO text** —
doctest delivers them as active contexts; every explanation in the suite had been silent. (3) On Linux a crash never named its test; it does now.
(4) **Instance.hpp's callback_ was declared last**, so freed before the messenger and instance — a messenger never destroyed made vkDestroyInstance
call it; declared first now (ROADMAP's header table updated). (5) check_lesson_order linked no Vulkan: 357 false faults. (6) The reference's
Info line said "1 extensions". Printers for ApiVersion (Lesson 10's file — it calls Lesson 05's functions) and Result (shared; a template).

## ITEM 6 — FOUND WHILE PLANNING THE GPU TESTS: a teaching gap, not only a test gap (28 September)

Placing each object-layer function's tests in the lesson that teaches it found that **140 public functions in the object-layer headers are named on
no lesson page**. Many are plain setters and accessors their header comments explain (SetMipLevels, Extent, IsValid). Some are core and cannot be
guessed: ImmediateSubmit and TransitionImage (nearly every app uses them), Swapchain::BeginFrame and Recreate, timeline semaphores, FindMemoryType,
Surface::Adopt, Queue::Submit. **Sync.hpp and Command.hpp have no teaching lesson at all** (no test file is named after them), so by the course's own
rule no test could ever require their functions — a learner doing the app lessons would write them untaught and unchecked. Item 6 therefore covers,
per function: a teaching lesson, a mention (or a header comment, for plain setters), and GPU tests there. Plan agreed with the user before starting.

**The user's go (28 September)**, with one change: the new teaching sections are to be **longer and explained clearly** — the course's usual shape:
a concrete picture first, then the idea, then the detail, a diagram where it helps, every number measured. **Step 1 done**: every public
object-layer function placed — **docs/OBJECT-LAYER-PLAN.md**, 414 functions in 14 lessons (5, 6, 11, 15, 20, 21, 25, 26, 30, 36, 40, 41, 45, 90),
each marked named on its page, commented in its header, or neither; the "neither" counts are a first pass, to be confirmed by reading each
function when its lesson is done. **Infrastructure done**: tests/GpuSupport.hpp — FRG_REQUIRE_GPU (whether a device exists is asked with plain
Vulkan, never the learner's code; no device → skipped, never passed), a ValidationWatch and FRG_CHECK_NO_VALIDATION_ERRORS (a test the layer
objected to fails, quoting the error), FRG_TEST_NO_GPU=1 to force the skip path; the reporter counts skipped tests apart and says so after the
unchanged "N of M passing." line. Suite 668 of 668 (-Werror) with it in. **Next: lesson by lesson, from 05.**

## WINDOWS, 27 SEPTEMBER 18:36 — ITEMS 1 TO 5 VERIFIED ON BOTH PLATFORMS

**Test 24: 147 of 147 on the user's RX 9070 XT** — every lesson's spec on real hardware, all 43 measuring programs built with MSVC, Lesson 103's fix
confirmed. **Test 22: 10 of 10. Test 23 passes.** (The broken edit's compile error appears twice: the test's three quick writes changed the file's
time twice, and shadertool refused the broken shader both times, then reloaded the fix — correct.) **verify_all_specs.sh retired**, as planned once
the C++ verifier passed on Windows; verify_specs.sh is the Linux verifier from now on. **Left: item 6, GPU tests for every engine part in TestEngine.**

## WINDOWS, 27 SEPTEMBER 18:23 — 146 of 147 on real hardware; the one failure was a bug lavapipe cannot show

**Test 22: 10 of 10** — the exerciser, six apps, and all three TestEngine checks (the crash now reported by the reporter as a crash). **Test 23**
complete, its result line in the report. Tests 13 and 20 show their Expect lines for the first time. **Test 24: 146 of 147 — every lesson's spec
on the user's RX 9070 XT but one**, all 43 measuring programs built with MSVC. **The one: Lesson 103's measuring program** sized its descriptor pool
for one set and allocated two, unchecked. **Measured on lavapipe: VK_SUCCESS both times, validation silent**; the AMD driver refused the second, and
the null set failed validation as RequiredHandle. The specification allows both. Fixed (the pool sized for both sets; every allocation checked);
Lesson 103 passes again on Linux. **Lesson 25 now teaches it**, as a measured note: success is not proof there was room — size pools from the layouts,
check every result, and test on more than one driver, because such a bug cannot fail on the driver that forgives it.

## WINDOWS, 27 SEPTEMBER 17:58 — tests 22 to 24's first run, and what it found

**Passed on the user's RX 9070 XT**: tests 1 to 21 as designed; test 22's exerciser and six apps, and two of its three TestEngine checks; **test 23
entirely** — shadertool's window, frames presented, hot reload, a broken edit kept out, a fix reloaded; **test 24: 103 of 147 checks, every one it
could run** — every shadertool render and method check, **the first time any spec but Lesson 02's ran on real hardware**. Four faults, all fixed:
(1) **test 24's other 44**: my verify_specs built each program with `/Fo:"...\obj_x\"` — a backslash before a closing quote escapes it, and cl read
the rest of the line as the path; it now names the object file. (2) **test 23's first result line** never reached the report: `echo ... exit code
%STEPRC%>>` became `0>>`, a redirection of stream 0. A scan of every batch file found **the same trap in tests 13 and 20's Expect lines, missing
from every report so far**; those and three lines ending in a variable now redirect first. (3) **Test 22's crash check**: on Windows doctest
catches an access violation and the run goes on, so the crash came out as an ordinary failure — **with that test's hint, which could only mislead**.
The reporter now tells a crash from a failure (doctest's is_crash) and gives the sanitize command instead of the hint; the Windows check looks for
its words. Linux unchanged (the signal still ends the run; TestEngine says so). Suite 668 of 668 (-Werror); learner build unchanged.

## 28 SEPTEMBER, LATER STILL — item 2: every lesson's spec on any machine, from one verifier

**verify_specs.cpp + spec_checks.txt** (bundle) replace the Linux-only verify_all_specs.sh (bash, g++, Python with PIL) — nothing new to install on
Windows. **spec_checks.txt**: the 147 checks as steps (dir, glsl, spirv-val, build, exec, st, check, image, raw2png, join, count, capture, guard,
report125) — translated from the bash verifier by a script, the irregular steps by hand; **its 147 check names identical to the bash verifier's**,
checked name by name. **verify_specs.cpp** builds the measuring programs with g++ or cl, compiles the reference engine once (not 43 times), reads PNGs
with the course's stb_image and writes them with WritePng.hpp, and **refuses an image or raw file not written during this run** — a program that
failed to build can no longer pass on last run's picture, which the bash verifier allowed. **Linux: 147 of 147, in 173 s (the bash verifier: 800 s).**
Its first full run found **m100/build100.cpp missing from the bundle** (present only in my working folder, so restoring from the bundle had lost
Lesson 100's measuring program); restored, and every other input and every local #include checked present. A scan of the 43 programs for g++-only
constructs found none. **VerifySpecs.bat** (FindCompiler, the SDK's tools on PATH, cl) and **VerifyWindows test 24** run it on the user's GPU —
the first time any spec but Lesson 02's runs on real hardware, and the first MSVC build of 42 of the 43 programs. verify_specs.sh is the Linux twin;
verify_all_specs.sh stays as a known-good comparison until the C++ verifier has passed on Windows.

## 28 SEPTEMBER, LATER — items 3, 4 and 5 of the user's list done; item 2 in progress; item 6 (GPU tests) last

**Found by the rename's checks** (none caused by the rename): the interface tests had been failing since the reference engine gained its object layer — its
Lesson 94 build linked no Vulkan, so nothing was recorded — **and I reported them passing**: my summary counted lines containing "passing", so "12 of 16"
counted. verify_engine.sh and the spec verifier's choose104 line had the same missing -lvulkan. All fixed; checks now require every "N of M" to be full:
interface 66 of 66, verify_engine 668 of 668, spec verifier 147 of 147. **TestEngine never linked Vulkan** (.sh or .bat): a learner's Lesson 05 instance
would have been reported as vkCreateInstance "not implemented yet" — both scripts link it now.

**Item 3 — TestEngine's crash report and sanitize mode**: fault switches in the reference's PlanExtensions (FRG_REFERENCE_CRASH, FRG_REFERENCE_OVERFLOW),
compiled in only when a maintainer's build defines them (CL on Windows, CXX on Linux); three checks in both harnesses — a crash reported as a crash, sanitize
finding the overflow, sanitize passing the correct engine. **My first version of the checks looked for the bare word "AddressSanitizer"**, which the sanitize
banner itself prints: the clean check failed, and on Windows the overflow check would have passed with nothing caught. Now they look for a report's own line
("ERROR: AddressSanitizer", "runtime error:"). Linux harness: **10 of 10** (the three checks, the exerciser, six apps).

**Item 4 — shadertool's window mode, run for the first time**, on a virtual X screen (Xvfb) with lavapipe: a window, frames presented, a clean exit; hot
reload of a valid edit, a broken edit reported and kept out ("keeping previous shader"), a fix reloaded. **It found shadertool's status lines lost** when its
stdout was a file and the run was stopped: fully buffered; now unbuffered (line buffering would not do — MSVC treats it as full). **VerifyWindows test 23**
does the same on the user's machine (ping for delays — timeout refuses redirected input; a helper batch file for the background run).

**Item 5 — notes brought up to date**: docs/TODO.md rewritten to the current state; **ROADMAP.md now states that its promise not to revise implemented headers
was broken on 28 September**, with every header change, why, and what an existing implementation must do; the two OPEN headings here closed.

**Item 2 — every lesson's spec on a real GPU**: the user did not answer the Python question, so the verifier becomes a C++ program with a manifest (nothing
new to install). Survey: 369 lines; 58 shadertool render checks, 49 method checks, 51 image checks, 43 measuring programs (g++ only so far), 42 identical
raw-to-PNG conversions, 3 panel joins, 1 file count, 1 report check.

## RENAMED — RunTests is now TestEngine (28 September, the user's choice)

`frg/RunTests.bat` and `frg/RunTests.sh` are `frg/TestEngine.bat` and `frg/TestEngine.sh`: 352 mentions in 120 files — lessons, READMEs, docs,
VerifyWindows, VerifyLinux, RunApps, the course helper, course-ui.js, the editor tasks, and two maintainer scripts in the bundle. **This file keeps
the old name in its dated entries below**: they record what was true when they were written.

## WINDOWS REPORT — 27 September (the user's machine: Windows 10.0.26200, VS Build Tools 2022, MSVC 14.44, Vulkan SDK 1.4.357)

VerifyWindows: all 20 tests as designed — including FindCompiler's errorlevel trap (test 2), the octal trap (test 18) and the practice
program's validation (test 20, 0 messages), none of which could be tested here. **Three faults in Lesson 124's kit, all mine**:
(1) VerifyCoopMat.bat required an "x64 Native Tools" prompt and exited at once without one — `cl` is not on PATH in a plain terminal, as
the report's `where cl` shows — and did not pause, so a double-clicked window closed before it could be read. It now finds the compiler
through frg\FindCompiler.bat like build.bat, returns to its folder afterwards, saves coopmat_report.txt, and waits for a key (--no-pause
for scripts). (2) clean.bat removes every .spv as build output, which would have deleted the kit's shipped SPIR-V (its dry run listed
them); the kit now compiles its shaders on every run with the SDK's glslangValidator and checks them with spirv-val, and clean.bat also
removes the kit's exe, obj and logs but keeps the report. (3) VerifyWindows did not run the kit ("NOT covered"); it is now test 21, and
the progress lines read /21. None of the new batch code has run on Windows: all four edited .bat files are CRLF throughout (checked).
**Still waiting on**: the cooperative path's first run — the user's next VerifyWindows report, test 21, or coopmat_report.txt.

## PART 6 COMPLETE — 28 September

Lessons 105 to 125, maths days M21 to M24, four chapter reviews and two surprise recalls. Final runs: engine 662 of 662 (0 warnings), lesson
order 50 lessons and 535 functions with 0 faults, learner build passing, spec verifier 147 of 147, interface 66 of 66, 231 pages with 0
structural problems, reading order 192. The user will now verify on their machine: **`docs/VERIFY.md`** is the checklist — Lesson 124's
cooperative path first. **The reference-app question below was asked when Part 6 finished, as promised.**

## VERIFIED — Lesson 124's cooperative path, on an AMD Radeon RX 9070 XT (27 September, VerifyWindows test 21)

`ALL PASSED, cooperative path included`, 0 validation errors, after the maintenance4 fix: the cooperative path 1.04e-7 from the CPU, every
layout value exact, 2.4e-7 from the portable path; built with MSVC 14.44, SDK 1.4.357. One vendor only — NVIDIA and Intel list their own
shapes and have not run it.

## RESOLVED — THE ENGINE'S VULKAN-OBJECT LAYER HAD NEVER BEEN IMPLEMENTED OR TESTED (found 28 September, by the first reference app)

**Resolved 28 September**: the object layer is implemented in the reference engine and verified — the exerciser's twelve areas and six
representative lesson apps, on lavapipe and on an AMD RX 9070 XT with MSVC (see VERIFIED ON WINDOWS below). Still to come, and tracked in
docs/TODO.md: GPU tests for it in TestEngine. The entries below are the history, as written at the time.

The user chose reference apps for Part 6 (then maybe all). Building the first, Lesson 105's, found three things in order:

1. **Fixed — RunApps could not load shaders.** RunTests links shaderc and defines FRG_HAS_SHADERC; RunApps did not, so an app's
   `LoadShaderCode("shader.comp")` returned NotSupported. RunApps.sh and RunApps.bat now link it as RunTests does (Windows: the SDK's
   Bin on PATH for the DLL).
2. **Fixed — nothing could write the required PNG.** Every app README demands `--out <file.png>`; no engine function or lesson wrote one.
   Given now as apps/common/WritePng.hpp (the practice program's writer; an independent decoder read back every pixel exactly);
   apps/README.md explains loading shaders and writing images.
3. **Open — the reference engine has no object layer.** Linking the app: `Instance::Create`, `DeviceBuilder::Build`, `BufferBuilder::Build`,
   `ImageBuilder::Build`, `CommandPool::Create`, `Fence::Create`, the descriptor and compute-pipeline builders, `ImmediateSubmit`,
   `TransitionImage`, `MemoryAllocator::Create`, `ShaderModule::Create` — none exists in refimpl.cpp. A declaration scan finds about 140
   such functions (173 names, less about 32 templates and constexpr functions the reference headers define). **The engine tests never
   create a Vulkan object**: tests 05 and 06 check planning logic and builder setters, never Build(). So the 662 passing tests verify the
   engine's pure logic, not its Vulkan objects; every app lesson from 42 depends on objects nobody has implemented. Earlier summaries that
   called the engine "verified" overstated it. **Waiting on the user's decision** on how to close it.

The harness exists: bundle `run_reference_apps.sh` and `VerifyReferenceApps.bat`, `reference_apps/common/RtApp.hpp`, `reference_apps/lesson105/`;
VerifyWindows `--references` (test 22). Lesson 105's app compiles against the headers; it fails at stage 2, the link, for the reason above. **Confirmed on Windows** (27 September, VerifyWindows --reference, test 22): the harness works there — scratch copy, reference
engine installed, real RunApps.bat — and stage 1 shows the reference engine compiling with MSVC for the first time; stage 2 fails on the
same 35 unresolved externals, MSVC's list matching g++'s. The user's answer: verify it properly — implement the object layer, and add
device tests so learners' object code is checked (option a). They had asked for exactly this kind of end-to-end check at the start.

**Progress on the object layer** (refimpl.cpp, section "THE OBJECT LAYER"): **Instance** done — Create (loader version negotiated, extensions
and layers planned, validation as optional layer + debug-utils, caller's structs linked, messenger last), accessors, deleters, InstanceBuilder::Build;
EnumerateInstanceExtensions and EnumerateInstanceLayers (also missing). Checked on lavapipe: the contract's Info line; a deliberate misuse gives
counted, logged "Validation Error" lines (what RunApps stage 4 greps); a missing required extension names every one missing. Engine suite still
662 of 662 from a fresh -Werror build. **Two cautions learned**: (1) the declaration scan over-reports — `FRG::Core::Log::AddSink` and `Dispatch` exist
in a nested namespace it did not model; (2) a failed build left the previous test binary in place and it ran, printing a stale "662 of 662" —
test runs now delete the binary first. **Design gap**: InstanceDesc::debugCallback needs storage that outlives the messenger and Instance has no
member for it; the reference keeps such callbacks in a program-lifetime registry. **Next**: Device (selection, features, queue), MemoryAllocator,
Buffer, Image, CommandPool + ImmediateSubmit, Fence, descriptors, ComputePipelineBuilder, ShaderModule, TransitionImage — the rest of Lesson 105's
35 unresolved externals — then device tests, then Lesson 105 through the harness.

**Progress, continued.** **Device** done: DescribePhysicalDevice (also missing), Queue::Submit and WaitIdle (also missing), Device::Create (support
checked before enabling: a lacking feature is FeatureUnsupported, not a vague vkCreateDevice failure; only asked-for structures chained, gated on the
version; caller's structures via FeatureChain), accessors, FindMemoryType, FindSupportedFormat, FindSupportedDepthFormat, MaxUsableSampleCount,
DeviceBuilder::Build (select the best suitable device by ScoreDevice; every rejection's reason in the error). **Memory** done: MemoryAllocator (first
fit with alignment, blocks of the configured size or larger for large allocations with a Warning, persistent mapping for host-visible blocks,
merge-on-free, Stats, TrimEmptyBlocks keeping indices stable), Buffer, Image, their builders, TransitionImage (ComputeBarrierMasks; full barrier
if invalid). Checked on lavapipe: the contract lines; four buffers share one block; write and read back; a device address; a moved-from buffer
owns nothing; after freeing all, one 64 MiB free range; **0 validation errors including teardown**. Engine suite 662 of 662 (fresh -Werror);
learner build and lesson order unchanged (50 lessons, 535 functions, 0 faults).

**Course header changes (learner-facing), each a design gap a learner would have hit:** Instance gains `callback_` (the messenger's user data
needs storage that outlives it); Device gains `properties_` (Properties() returns a reference to nothing otherwise); MemoryAllocator gains a
real destructor and moves (defaulted, it could never free its VkDeviceMemory, and validation reports each block at device destruction —
RunApps would fail every correct app); Buffer and Image gain real destructors and moves (defaulted, they could never return memory, and a
defaulted move copies the allocation so both objects would free it), Buffer gains `device_` (DeviceAddress needs a VkDevice), Image gains
`borrowed_` (IsBorrowed; UniqueHandle keeps its deleter private). A local test setup error: /tmp/ref5 held stale header copies that shadowed
the course's — synced the way verify_engine.sh assembles them. **Next**: CommandPool, ImmediateSubmit, Fence; descriptors; ComputePipelineBuilder
and Pipeline; ShaderModule — then Lesson 105 through the harness, then device tests.

**MILESTONE — Lesson 105's reference app passes all five stages of the real RunApps.sh** (28 September, Linux, lavapipe): the first
end-to-end RunApps success since 20 September, and the first ever against an engine built through its own API. The run: validation on and
silent; the shader compiled at run time through shaderc (the RunApps fix); the furnace half exactly FurnaceRadiance (worst difference 0);
the image passes the lesson's spec. Written for it: CommandPool (Create, AllocatePrimary x2, AllocateSecondary, Reset), Fence (Create, Wait
mapping success / Timeout / device lost apart, Reset), ImmediateSubmit (frees its buffer on every path), DescriptorSetLayout and its builder
(via the tested AssembleDescriptorSetLayout), DescriptorAllocator (pools made on demand; a full pool moves on; a fresh pool that cannot hold one
set fails at once instead of making pool after pool), ShaderModule (from code, from files), Pipeline, ComputePipelineBuilder (GLSL through
LoadShaderCode; a layout or module it did not make is never destroyed). The first draft of the allocator's retry loop had dead code and hid
the fresh-pool case — rewritten. Engine suite 662 of 662 (fresh -Werror); learner build and lesson order unchanged.
**More course header changes:** `ErrorCode::Timeout` (Fence::Wait's contract says a timeout is neither success nor an error, and no code
existed for it; in both Result.hpp — the course's stub and the bundle's completed version — and NameOf); `Fence::device_` (Wait and Reset need
the device; the same UniqueHandle-deleter gap as Buffer). **Next**: Lessons 106 to 125's reference apps (most need nothing new — they share
105's structure; 118 to 125 add storage buffers and more passes), then device tests for learners, then the user's Windows run.

**Windows, 27 September (VerifyWindows --reference, test 22): Lesson 105's reference app passes all five stages** — the first MSVC build of the
object layer, and the first end-to-end RunApps pass on Windows. **The user then chose one engine-exerciser program instead of an app per lesson**
(plus about six representative lesson apps later). **The exerciser** (bundle reference_apps/exerciser/main.cpp): areas that use every part of the
object layer and check results, counting validation errors per area; exit 0 only if all pass. Four areas so far — instance and device; memory,
buffers, images (a device-local buffer's Write must agree with IsHostVisible, since lavapipe's memory is all CPU-visible); commands and
synchronisation (fence timeout is Timeout, timeline signal/value/wait, a real SubmitBuilder submission); descriptors, compute and readback (five
sets over pools of two; a dispatch writes 64 values, each checked). All pass on lavapipe, 0 validation errors. **Synchronisation written**:
Fence::IsSignalled, FenceBuilder::Build, Semaphore, SemaphoreBuilder::Build, TimelineSemaphore (Create, Value, WaitFor, Signal), SubmitBuilder::Submit;
TimelineSemaphore gains `device_` (header change, the same UniqueHandle gap). **The declaration scan undercounts too**: declarations spanning several
lines (TimelineSemaphore::Create, WaitFor) are invisible to it — after removing its false alarms it listed 48 missing, and the real number is higher.
The exerciser's link errors are the true list from here. Still to write: the CommandBuffer wrapper and CommandPoolBuilder, Sampler, PipelineCache,
DescriptorWriter, layouts from reflection, GraphicsPipelineBuilder::Build, BindlessTable, RtPipelineBuilder::Build, Swapchain (Windows only: needs a window).

**Exerciser, seven areas, all passing on lavapipe with 0 validation errors** (28 September). New areas: **graphics** (a pipeline from .vert and
.frag files draws a triangle into a 64 x 64 image with dynamic rendering; the centre is the fragment shader's red, two corners keep the clear
blue); **sampler** (a 2 x 2 texture uploaded through a staging buffer is sampled texel by texel in a compute shader and matches); **command
buffer states, cache, writer** (illegal Begin and End refused; a missing cache file starts empty with a Warning; a cache saved and reloaded is
accepted; DescriptorWriter wires a real dispatch). Written: Sampler and SamplerBuilder::Build, GraphicsPipelineBuilder::Build (validate, modules
per stage, AssembleGraphicsPipeline, the contract's log lines), CommandBuffer (every change gated by IsLegalTransition), CommandPoolBuilder::Build,
PipelineCache (Create, FromFile — never refuses to start; InspectCache decides — SaveToFile), DescriptorWriter::Update, and two SetCache overloads the
scan never reported (found by the exerciser's link). **Header change**: `PipelineCache::device_` (the UniqueHandle-deleter gap again). **A mistake of
mine, corrected by the engine's contract**: MarkComplete first returned the buffer to Executable, as general Vulkan does; the engine's tested
IsLegalTransition says Pending to Initial — each buffer begun afresh — and my test had made the same assumption. Both now follow the contract.
Engine suite 662 of 662 (fresh -Werror); learner build and lesson order unchanged. Still to write: layouts from reflection (3), BindlessTable (5),
RtPipelineBuilder::Build, Swapchain (12, Windows only). Then about six representative lesson apps.

**Reflection and bindless — and a stub found in a tested function** (28 September). **ReflectSpirv was a stub**: it validated the stream and
returned an empty interface for every module, and all eleven lesson-16 tests passed because they tested only malformed input, stream walking and
interface matching on hand-built results. A learner's stub would have passed too, and everything built on reflection received nothing. The
exerciser's reflection area found it. **Fixed three ways**: a real reader in the reference (entry point and stage, LocalSize and LocalSizeId, names,
decorations, member offsets and matrix strides, array strides, types, constants; descriptors by storage class with array counts and types, push
block size as the furthest member end, stage interface without built-ins); **six new lesson-16 tests** (668 now) reading three real modules
embedded as words in tests/Test16Modules.hpp (lesson 16 precedes shader compiling); **ReflectSpirv's contract completed** in the header — it had
named Uniform but not StorageBuffer or UniformConstant, and said nothing about types, counts, push size or local size. Nine broken readers, each
caught by exactly its test; every hint written from what the mutation run showed. **Also written**: DescriptorSetLayoutBuilder::AddFromReflection
(merging a binding two stages reflect), AddLayoutFromReflection on both pipeline builders (push ranges merged across stages — the comment promised
set layouts too, which a builder without a device cannot make; the comment now says so), BindlessTable, and three builder overloads taking engine
objects (a sweep found them: SetShader and AddShader taking a ShaderModule, GraphicsPipelineBuilder::AddDescriptorSetLayout taking a layout).
**Header changes**: DeviceFeatures::descriptorIndexing and DeviceBuilder::SetDescriptorIndexing (a bindless table cannot work without these
features, and a learner could not chain them: they share the Vulkan 1.2 structure the engine already chains, and FeatureChain refuses a type
twice); BindlessTable gains Layout(), layout_ and device_ (no layout meant no pipeline could use the table, and a set may not be updated once its
layout is gone). **Exerciser: nine areas, all passing, 0 validation errors.** Engine suite 668 of 668 (fresh -Werror; one misleading-indentation
error in my first draft caught by it); learner build and lesson order unchanged. Still to write: RtPipelineBuilder::Build, Swapchain (Windows only).

**Ray tracing pipeline** (28 September): RtPipelineBuilder::Build written (Validate against the device's maxRayRecursionDepth; a module per stage as
the graphics builder makes them; groups passed as given; vkCreateRayTracingPipelinesKHR loaded from the device; the contract's Info line). Lavapipe
offers VK_KHR_ray_tracing_pipeline, so it was tested fully here: **the exerciser's tenth area traces real rays** — a ray generation shader over 32 x 32
pixels at one triangle, a shader binding table laid out by PlanSbt and filled by FillSbt with the device's real handle sizes and alignments; the centre
is the closest-hit red, the corners the miss blue; 0 validation errors. **Ten areas, all passing.** Engine suite 668 of 668 (fresh -Werror); learner
build and lesson order unchanged (my first run of it had a 200 s limit and was cut off; with the usual 285 s it passes). **Next: the swapchain**, the
last of the object layer. The engine takes a surface from outside (Surface::Adopt), so the exerciser will make one with a plain Win32 window and
vkCreateWin32SurfaceKHR — no extra library — and on Linux, with no display, report the area as skipped. Then the six representative lesson apps.

**THE OBJECT LAYER IS COMPLETE** (28 September). **The swapchain**: lavapipe offers VK_EXT_headless_surface, so it was tested here after all — the
exerciser's eleventh area makes a headless surface (a plain Win32 window on Windows, no extra library), presents six frames cleared to green, reads one
back (green, exactly), recreates at 96 x 72 (confirmed), presents three more; 0 validation errors. Written: Surface (Adopt, Handle), Swapchain (Create,
a shared private Build for Create and Recreate, BeginFrame, EndFrame, Recreate, accessors, destructor), SwapchainBuilder::Build. **Header changes, each a
wall for a learner**: Swapchain::Create and SwapchainBuilder::Build take a MemoryAllocator& (the depth image needs one, as any image does; lesson 30's
example updated in tools/catalogue/part2.cpp and the page); the depth image `std::optional<Image>` (Image has no public default, so Swapchain could not be
constructed); each frame slot's raw VkCommandPool now a CommandPool (the raw handle was never destroyed); a real destructor that waits for the device
(destroying a fence or semaphore in use is an error); members Recreate needs — allocator_, surface_, desc_ — and a private Build. **BeginFrame's
contract corrected**: it said wait, reset the fence, acquire — reset before an acquire that fails and the fence is never signalled again, so the next
BeginFrame hangs on the first resize; now the fence is reset after a successful acquire. **The scan, once it joined declarations spread over several
lines, found four more**: StageUpload, Semaphore::CreateTimeline and WaitValue (Semaphore gains device_, the same gap), GraphicsPipelineBuilder::
AddVertexLayoutFromReflection (its rule — float inputs packed tightly in location order — now written in its comment). Written and exercised: an
upload through staging read back word for word, an oversized one refused (my first test of that checked a flag it never read; fixed, and against an
engine without the size check the program now fails — by crashing, the copy running past the buffer); timeline waits and a binary WaitValue refused;
a vertex layout reflected to R32G32 at 0 and R32G32B32 at 8, stride 20. **Exerciser: eleven areas, all passing, 0 validation errors.** Engine suite
668 of 668 (fresh -Werror); learner build and lesson order unchanged. Next: the six representative lesson apps.

**Windows, 27 September 15:23 (VerifyWindows --reference)**: all 22 tests as designed; test 22 — the first MSVC build of the whole new object layer —
the exerciser's areas all passed on the AMD RX 9070 XT, and Lesson 105 passed. The report could not show whether the swapchain area ran in a real
window or was skipped, because the harness printed only a summary on success: **both harnesses now print every area's line**, SKIPPED included.

**Representative lesson apps — one per shape: 105 (ray queries, done), 73 (graphics, two passes), 90 (ray tracing pipeline), 123 (multi-pass compute),
124 (two alternative shaders), 125 (a reference pass).** **Lesson 73 passes all five stages**, the image matching the spec's exact pixels. It found:
(1) **no way to read a PNG** — Lessons 73 and 77 hand one out, nothing in the course read one: `apps/common/ReadPng.hpp` given (stb_image, which shadertool
already ships; static, PNG only), apps/README.md explains, both READMEs point to it; (2) **Lesson 72 said to enable geometryShader but not how** through
the engine (DeviceFeatures has no field): now it says — a VkPhysicalDeviceFeatures2 via AddExtensionStruct — and Lessons 73 and 74, whose given shaders
read gl_PrimitiveID, remind; (3) two mistakes in my own app, both caught by RunApps' validation stage: that feature not carried forward from Lesson 72, and
a sampler for the R32_UINT id target left with a linear mipmap mode (VUID 04770). **Lesson 90 passes all five stages.** It found **the README naming API
the engine does not have** — AddStage (private), AddGeneral (AddGeneralGroup), Stages()/Groups()/MaxRecursionDepth() and a hand-made
vkCreateRayTracingPipelinesKHR, where the engine's Build validates and creates: README steps 2 and 3 and one line of the lesson page corrected. RtApp.hpp can
make a ray tracing pipeline device; Lesson 105 still passes with it. Remaining: 123, 124, 125.

**ALL SIX REPRESENTATIVE LESSON APPS PASS** (28 September; full Linux harness: the exerciser's twelve areas and Lessons 73, 90, 105, 123, 124, 125 —
7 of 7, 395 s). **Lesson 123** reproduces all eight published numbers exactly (four errors, four shadow windows); my session notes had three errors ten
times too large (0.101 for 0.0101) — the course was right. **Lesson 124** passes on the portable path here (2.38e-7, every layout value exact); on the
user's RX 9070 XT it will take the cooperative path through the engine. It found that **a learner could not build it through the engine**: (1) the
features it needs live in Vulkan's 1.1, 1.2 and 1.3 feature structures, which the engine chains itself, so a learner's own was refused as a duplicate —
**Device::Create now merges a caller's 1.1/1.2/1.3 structure into its own**, checking the merged requests against what the device offers (contract text
updated); (2) **no builder could take specialization constants or stage flags** — ShaderStageDesc gains `specialization` (a pointer to the caller's
Lesson 76 Specialization) and `flags`; GraphicsPipelineBuilder::SetSpecialization, ComputePipelineBuilder::SetSpecialization and AddStageFlags;
AssembleGraphicsPipeline (its assembly gains `specializations`), the compute and ray tracing builders all pass them through. This also unblocks
Lesson 76, whose README asked for pSpecializationInfo with no builder able to set it. A twelfth exerciser area proves both (a constant of 1 and 77
through compute; 200 through a fragment shader's colour; a device with the engine's and the caller's 1.2 and 1.3 structures). **Lesson 125** found
three things: (1) **RunApps.sh stopped correct apps after 60 s**; the capstone's references take a minute on lavapipe — the limit is now 300 s, still
catching hangs; (2) **an engine bug**: when validation objected to a submission the driver had accepted, ImmediateSubmit returned at once and freed
the command buffer and fence under the running GPU (VUIDs 01120, 00047) — it now waits first; (3) **a README gap**: every pass binds the output image,
so it must be GENERAL from the first submit, the references' included — step 4 now says so. Its three checks reproduce the published values exactly
(-0.05%, +0.00%, 0.124 / 0.046 / 0.0080). Engine suite 668 of 668 (fresh -Werror); learner build and lesson order unchanged.

**VERIFIED ON WINDOWS, 27 September 16:16 (AMD RX 9070 XT, MSVC 14.44, SDK 1.4.357)**: all 22 tests as designed; test 22 — **7 of 7**: the exerciser's
twelve areas listed and all PASS, **the swapchain area included, in a real Win32 window (not skipped)**; Lessons 73, 90, 105, 123, 124, 125 all five
stages. Lesson 124 on that GPU takes the cooperative path (the device lists the shape, test 21) and its own number check passed, so the engine's
feature merge and specialization setter work on hardware — though the report shows only the stage result, not the app's line naming the path.
**Still open**: device tests in the learners' suite (the user's option a — the object layer is now checked only by the exerciser and the six apps,
not by RunTests); and Lessons 42-104's own apps, which the six representative ones stand for rather than prove.

**The user's decision (28 September)**: no apps for Lessons 42-104 — the engine is proven by the exerciser and the six apps; what per-lesson apps would add
is checking each lesson's text, which **tools/check_api_names.py** now does for the commonest kind of text error. **Then GPU tests for every engine part,
thoroughly**, and RunTests renamed to something that says test suite (proposed: TestEngine).

**tools/check_api_names.py**: every engine name mentioned in an app README or a lesson page must exist in the headers and be public. It indexes the headers
with access specifiers (Lesson 90's AddStage exists, but private), and checks three kinds of mention — Class::Name, .Name(, and a code span that is one
PascalCase name. Other vocabularies are recognised by rule, not listed: SPIR-V instructions (Op...), extension names and built-ins (...KHR, ...EXT), the
course's own scripts. What remains is in **tools/api_names_allow.txt**, one entry per page and name, each with its reason, added only after reading the
mention in its page. The first run flagged 164; read one by one, **two were real**: Lesson 10 pointed back to Lesson 05's `SelectInstanceApiVersion`,
which no longer exists (rewritten around what Lesson 05 has: instance creation failing four ways that an optional would hide); and Lesson 16's walk-through
returned `Error::Malformed` and `Error::Truncated`, which look like engine names and are not (now `Error(ErrorCode::InvalidSpirv, ...)`). **Proved** on
Lesson 90's original text: all five wrong names flagged, AddStage as private; the correct AddTriangleHitGroup not. **tools/check_pages.sh** runs every page
check in one go — prose, diagrams, navigation, site index, reviews, engine names — and its first run caught a stale search index after the two edits.

## DECIDED — the reference-app question (asked when Part 6 was finished)

**Decided 28 September**: six representative lesson apps (73, 90, 105, 123, 124, 125) plus the engine exerciser, instead of one app per
lesson; the text of every lesson checked for engine names by tools/check_api_names.py. The entry below is the question as it was asked.

**No app lesson has a working reference app.** Asked on 26 September whether everything was verified, the answer was no:
for every app lesson, 42 to 111 and on, no `main.cpp` built against the engine exists, and `RunApps` has not been run for
them. `RunApps.sh` was verified once, on 20 September, against a reference app that is no longer in the bundle. The
measuring programs (raw Vulkan) prove each shader and spec; they do not prove that each README's steps can be done with the
engine API, or that `RunApps` accepts the result. Also unverified: real GPUs (only lavapipe has run anything — tolerances
such as Lesson 110's exact pixels are untested on NVIDIA, AMD or Intel), `RunApps.bat` end to end, and VerifyWindows test 20.
The user chose: finish Part 6 and around it first, then return to this. **When Part 6 is done, remind them, and ask:** close
the gap for Part 6 only (reference apps for 105 onward, run through RunApps), or backfill every app lesson from 42.

## Done and verified

| Thing | State | How it was checked |
|---|---|---|
| Engine headers | 22, complete for the whole roadmap | Each compiles standalone under `-Wall -Wextra`; three full programs written against them to find gaps |
| `shadertool` | Built and working | Executed under lavapipe with validation layers on, `--strict`, zero errors |
| Shader check harness | Working | Correct and incorrect shaders rendered; specs discriminate correctly |
| Test runner, build, run scripts | Working | Executed; missing-implementation and missing-suite paths both verified |
| Style guide | Written, and every header follows it | — |
| Lesson 01 · UniqueHandle | Complete: page, 12 tests, hints | Stubs fail 12, a private reference passes 12 |
| Shader specs 02, 03, 04 | Complete and verified | Correct shaders 4/4, 4/4, 6/6; wrong ones 1/4, 3/4, 4/6 |
| Shader lessons 02, 03, 04 | Rewritten as specs | — |

## Part 2

Started, not finished.

| | State |
|---|---|
| Lesson 21 · Images, layouts and barriers | Page, header, 10 tests. Verified. |
| Lesson 25 · Descriptors in practice | Page, header, 7 tests. Verified. |
| Headers | `BindlessTable.hpp` added; `Image.hpp` extended with barrier masks, mip counts and format aspects. |
| Lesson 22 · Texture coordinates | Spec written and verified. |
| shadertool texture support | **Built and verified.** Image load, staging upload, mip chain by blit, sampler, descriptor set. Rendered under lavapipe with validation layers on and `--strict`: zero errors. Nearest filtering reproduces the source texels exactly. |
| Lessons 23, 24 and the rest of the part | Not started. No longer blocked. |
| Everything else in Part 2 | Not started. |

### The tooling prerequisite, now resolved

Part 2 is about textures, and shadertool could not sample one. That has been
built: image loading through stb_image, a staging upload, a mip chain generated
by successive blits, a sampler, and a descriptor set bound at set 0, binding 0.
The spec format gained `texture`, `filter` and `nomips` on the render line.

Verified by rendering under lavapipe with validation layers enabled and
`--strict`, which turns any validation error into a non-zero exit: zero errors.
Nearest filtering reproduces the source texels exactly, which is the check that
proves the upload is correct rather than merely plausible.

Lesson 22's spec then discriminates properly. A shader that *computes* a
checkerboard rather than sampling one scores 5 of 6 — it fails only the
`OpImageSampleImplicitLod` requirement. The pixel checks alone would have passed
it, which is the argument for method checks in one line.

## Depth pass

Lesson 19 has been rewritten to the depth the course should hold throughout:
real disassembly rather than description, the SSA property explained as the
reason SPIR-V is readable, structured control flow and why the merge
instruction survives flattening, then the vendor layer — scalar versus vector
registers, and explicit memory waits as the visible form of latency hiding.

The other Part 1 shader lessons have not had this pass yet. Lessons 13, 14 and
18 are the next candidates, being the other measurement-and-reading ones.

Maths days likewise want more: more worked use cases tying each result to where
it is used, and larger problem sets.

## Checking your C++, not just your behaviour

Two layers. The `craft` test suite asserts type properties at compile time —
move-only where ownership is involved, noexcept moves, sizes. `Review.bat` runs
clang-tidy over `src/` with a configuration tuned to STYLE.md, reporting
unnecessary copies, missed moves, missing const, uninitialised members and
naming that does not match the guide.

Nothing in the review fails your tests. Each finding carries a reason, and
disagreeing with one is a legitimate outcome worth writing down.

## The windowed path, now executed

Previously listed as unverified. It has now been run under a virtual display
(Xvfb) on the software Vulkan driver: window creation, surface, swapchain
acquire and present, sixty frames, zero validation errors under `--strict`.

Doing so found that `--frames` was honoured only in headless mode, so the
windowed loop could only be ended by closing the window — which is why no
automated run had ever exercised it. The budget now applies to both.

Still genuinely unverified: every `.bat` script. This container has no Windows,
no cmd.exe and no wine, so they have been reviewed and translated from the
working shell versions but never executed.

## Found by the pre-Part-3 audit

The windowed path never loaded textures at all. Every texture and cubemap spec
had only ever been run headless, so nothing exercised it: a shader declaring a
sampler built a pipeline layout with no descriptor set and crashed at draw.

Fixed, and now covered in both modes. The general lesson is the one the
windowed `--frames` bug already gave: a path that is never exercised
accumulates defects silently, and the defects tend to be the kind that would
have prevented the exercise.

## Windows verification — read this before adding a .bat

Every `.bat` in this course was written on Linux. `VerifyWindows.bat` in the
course root is the single file that tests them all; the learner runs it once
and sends back `windows-report.txt`.

Two rules for later parts:

1. **Adding or changing a `.bat` means extending `VerifyWindows.bat`.** Add a
   numbered test with an "Expect:" line saying what correct output looks like,
   so a reader can tell a real failure from a machine difference.
2. **Section 9 of the report lists every `.bat` found on disk.** An uncovered
   script appears there automatically, so the omission is visible even if
   nobody remembers this note.

When a report comes back, record here: which constructs worked, which failed,
and the learner's Visual Studio and Vulkan SDK versions. A future session has
no memory of the conversation — this file is the only thing it reads.

### Results — run 1, 20 September 2026

**Machine:** Windows 11 (10.0.26200), AMD64, Visual Studio Build Tools 2022,
Vulkan SDK 1.4.357.0. `glslangValidator` and `cmake` on PATH. `clang-tidy`
not installed, so `Review.bat` cannot run there yet. `cl` not on PATH outside
a VS prompt, which is expected and is what `FindCompiler.bat` exists to solve.

**Verified working:** `CheckSetup.bat` — correctly found Build Tools 2022,
reported the C++ workload as installed, found `vulkan.h` under the SDK, and
ended with "ready to build with cl". Its `vswhere` logic and its call into
`FindCompiler.bat` both work.

**Bug found and fixed — file locking.** The first version of
`VerifyWindows.bat` redirected each `call` straight into the report:

    call frg\CheckSetup.bat>> "%REPORT%" 2>&1

That holds the report open for the duration of the call. `CheckSetup` calls
`FindCompiler`, which calls `vcvars64.bat`, which spawns processes that
inherit the handle and keep it open. Every write after that failed with "The
process cannot access the file because it is being used by another process",
so the report ended after test 1 while the console filled with errors.

The fix is to send each script's output to a temp file and append it with
`TYPE`, so the report is only opened briefly. **Do not redirect a CALL
directly into a long-lived log file on Windows** — this applies to any script
added later.

**Also found:** `build.bat` and `run.bat` existed and were not covered. Now
tests 9 and 10. This is exactly what the coverage section was for, except it
never ran because of the bug above.

### Results — run 2

**Verified working on Windows:**

- `CheckSetup.bat` — finds Build Tools 2022, reports the workload, finds the SDK
- `FindCompiler.bat` — `vswhere` and `vcvars64` both work; the `%errorlevel%`
  parse-time trap I was worried about is not present
- `RunTests.bat 1` — **builds with `cl` and links**, then prints the
  not-implemented list. The MSVC build line is correct
- `RunTests.bat 99` and `abc` — clear message, exit 2, no crash
- `Review.bat` — correctly reports clang-tidy absent, exit 1

**Bugs found and fixed:**

1. **CALL does not get its own working directory.** `RunTests.bat` starts with
   `cd /d "%~dp0"`, which left the shell in `frg\` after it returned — so
   `clean.bat` was "not recognized" and `frg\build.bat` resolved to nothing.
   Every test in `VerifyWindows.bat` now restores the folder first. Any script
   that calls another must assume the same.

2. **A shared temp file can stay locked.** Steps 2 and 3 reported step 1's
   output, because the write failed while a vcvars-spawned process still held
   the file and `TYPE` then printed stale content. Each step now writes to its
   own numbered file.

3. **MSVC symbols printed mangled.** The not-implemented list showed
   `?IsLegalTransition@frg@@YA_NW4RecordingState@1@0@Z` alongside the readable
   form. MSVC puts the readable signature in quotes and the mangled name in
   parentheses; the pattern captured everything up to "referenced". Now it
   prefers the quoted form, so the list reads like the Linux one.

### Results — run 3

Tests 1 to 3 pass cleanly: the working-directory and temp-file fixes both work.
`RunTests.bat list` prints correctly and attempts no build.

**Bug found — mine, introduced by the run-2 fix.** The MSVC symbol pattern used
`\"` to embed a double quote inside `powershell -Command "..."`. Backslash is
not an escape character in cmd, so the quote ended the powershell argument and
the line broke — silently, producing no output, no error, and a report that
just stopped at test 4.

The pattern now stops at the mangled name's opening bracket instead, so it
needs no literal quote at all.

**Rule for any future .bat:** never write `\"` inside a quoted cmd argument.
If a pattern needs a quote, restructure it so it does not.

Scanning every `.bat` for the same hazard turned up one other hit,
`clean.bat` line 48: `if not exist "%~1\"`. That one is a false positive —
a trailing backslash inside the quotes is the documented idiom for testing
that a path is a directory, and cmd parses it itself rather than passing it
to another program. Left alone deliberately; noted here so the next scan does
not "fix" working code.

### Results — run 4

**Everything from tests 1 to 8 now passes on Windows.** `CheckSetup`,
`FindCompiler`, `RunTests` in all four forms, `Review`, and `clean --dry-run`
which correctly listed two items and deleted nothing. The MSVC symbol
extraction works — the not-implemented list reads like the Linux one.

**Bugs found and fixed:**

1. `build.bat` reported `Cannot open source file: 'src\*.cpp'` when `src\` is
   empty, which is the normal starting state, not a broken build. It now says
   so and points at lesson 01.
2. `RunTests.bat abc` reported "Lesson abc is a shader lesson", because
   `if 1abc LSS 110` is a *string* comparison in cmd and happens to be true.
   Now rejected with a usage message. The shell version had the same gap and
   was silently starting a build; fixed for parity.
3. The coverage listing ran from whatever folder the last test left, so it
   only saw `frg\`. It restores the root first now.
4. MSVC expands `std::string` to its full template form, which made the
   not-implemented list hard to read. Collapsed rather than stripping template
   arguments wholesale.

### Results — run 5: all ten tests pass

Every `.bat` in the course now runs correctly on Windows 11 with Visual Studio
Build Tools 2022 and Vulkan SDK 1.4.357.0. `build.bat` and `run.bat` give the
right message for an empty `src\`, `RunTests.bat abc` is rejected with usage,
and the coverage listing sees all nine scripts.

**Last fix — MSVC lists every template instantiation separately.** The
not-implemented list had ~90 entries against Linux's ~45, because
`UniqueHandle` appeared once per deleter and `Result` once per `T`. Collapsing
the template arguments before `::` turns those back into one line per function
the learner actually writes. MSVC's anonymous-namespace form is
`` `anonymous namespace' `` with backticks, not GCC's `(anonymous namespace)`,
so both are stripped now.

**Windows verification is complete for the scripts as they stand.** Re-run
`VerifyWindows.bat` after any part that adds or changes one.

### Known machine notes

- `clang-tidy` is not installed on the learner's machine, so `Review.bat`
  correctly reports that and exits 1. Installing LLVM or Visual Studio's
  "C++ Clang tools for Windows" component would enable the code-review layer.
- `cl` is not on PATH outside a VS prompt, which is expected and is what
  `FindCompiler.bat` exists to solve. It works.

## apps/ and RunApps — the Part 3 shape

From Part 3 the exercises are applications, not library functions. Three tools
with three jobs:

- `shadertool` — a shader rendered by somebody else's engine. Parts 1 and 2 only.
- `frg/RunTests` — the engine library, function by function. Parts 1 and 2.
- `RunApps` — the learner's app running the learner's shader. Part 3 onward.

Each Part 3+ shader lesson gets `apps/lessonNN/` with a README (the assignment)
and an `expected.spec` (the checks). The learner writes `main.cpp` and the
shader. `RunApps` runs five stages and reports which failed.

**When writing a Part 3+ shader lesson:** create the app assignment, point the
lesson's "Run it" at `RunApps.bat NN`, and do not use shadertool. Engine lessons
keep `RunTests`; the library is still being built.

**Portability trap found writing lesson 47:** a spec that expects a raw
`subgroupAdd` count passes on one wave width and fails on another. Normalise by
`gl_SubgroupSize` so the expected value is the same everywhere.

## Reproduce-from-symptom assignments

The learner rejected "change this constant and watch it break" — correctly.
Setting an obviously wrong value teaches nothing.

What works instead: **give a bug report and a spec that passes only when the
reported failure is reproduced.** The learner writes an app that triggers the
condition. Working backwards from a symptom to a cause is the skill; reading a
fix is not.

`apps/lesson43/reproduce/` is the first one. Rules learned building it:

- **Measure the symptom before writing the spec.** My first version described a
  symmetric failure that does not occur, because the left halo's correct value
  is zero for that source pattern.
- **Do not claim a check discriminates unless it does.** I asserted that a
  check at column 64 would reject a both-halos reproduction. It does not — the
  two produce pixel-identical images.
- That turned out to be the better lesson: a symptom underdetermines its cause,
  so the assignment now asks for a *second* change producing the same picture.

**Not every lesson needs one.** Quality over coverage — a forced example is
worse than none.

## RunApps — verified end to end

RunApps was run end to end against a reference engine and app on 20 September.
All five stages execute, and each fails correctly in isolation. Three bugs were
found doing it, none of which the per-stage testing had shown:

1. **Stage 2's message was wrong.** It said "your app calls engine functions
   that are not implemented" for symbols unresolved *inside the engine*, which
   the app never referenced. Saying which would need the call graph, so it now
   says neither.
2. **Relative paths broke inside shadertool.** `shadertool.sh` changes to its
   own directory, so every path handed to it must be absolute. Same class as
   the Windows `CALL` working-directory bug.
3. **The exit code was always reported as 0.** `if ! cmd; then RC=$?` reads the
   status of the `if`, not of `cmd`. The app's real code never reached the
   message.

The lesson for future scripts: **a harness that has only been tested one stage
at a time has not been tested.** Every one of these needed the stages to run in
sequence with real inputs.

## RunApps.bat — NOT yet verified

`RunApps.sh` was run end to end. **`RunApps.bat` has never run**, on any
machine. It was brought to parity by inspection after the shell version was
tested, which found three gaps the shell version did not have:

- stage 1 never compiled the engine, only checked `frg\src` was non-empty, so
  an engine error surfaced as an app error;
- the app's exit code was not reported, only that it was non-zero;
- the output path was relative in stage 4 and absolute in stage 5.

**It cannot time out a hung app.** cmd has no way to kill a process after a
deadline. An earlier draft used `start /b /wait` to fake one; that construct
does not time out, and the comment claiming it did was worse than the missing
feature. The script now says plainly that a hang needs Ctrl-C.

Known false positives in the quoting scan: `if not exist "!DIR!\"` is the
directory-test idiom, and `/Fo:"...\\"` is MSVC's required trailing
separator. Neither should be "fixed".

Add it to the next `VerifyWindows.bat` run.

## Parts, not months

The course is organised in parts. A part is a body of material that hangs
together, not a calendar part, and parts are not all the same length.

Parts 1 to 3 are twenty lessons. **Part 4 is twenty-four**: four topics that
GPU-driven rendering genuinely needs — debugging work the CPU never issued,
measuring the CPU saving, GPU sorting after culling, and verifying results
against a CPU reference — would otherwise have been cut to protect a number.

Parts 5 and 6 should be sized the same way when they are written: by what the
material needs, not by what fits four weeks. Two candidates already visible are
acceleration structure memory, which is one lesson for something touching the
allocator, streaming and frame pacing at once, and debugging a path tracer,
which has no lesson at all.

**When writing later parts:** if a topic is being squeezed to fit, that is a
reason to lengthen the part rather than compress the topic.

## shadertool Part 4 support

Added and verified: `--indirect`, `--indirect-count`, `--targets`.

Two findings from building them, both worth a lesson:

- **`multiDrawIndirect` is a device feature.** Without it `drawCount` must be 0
  or 1, and a single `vkCmdDrawIndirect` cannot issue many draws. shadertool
  requests it and falls back to one call per draw, printing why — which is what
  a renderer has to do, and gives back the CPU cost indirect drawing removed.
- **Every colour attachment needs its own layout transition and its own blend
  state.** Missing either is a validation error that names the image or the
  attachment count rather than the thing you forgot.

`--mesh` and `--task` are wired and verified: a triangle emitted entirely by a
mesh shader renders correctly, with and without a task shader in front, and
the two outputs are pixel-identical.

A third finding, from the mesh path: **glslang emits `LocalSizeId` for mesh
and task shaders when targeting Vulkan 1.3, and `LocalSizeId` requires the
`maintenance4` feature.** Nothing in the shader source mentions either, so the
validation message is hard to act on. shadertool enables `maintenance4`
unconditionally; it is core in 1.3. Lesson 67 should warn about this.
Conservative rasterisation and fragment shading rate are NOT supported by the
test device, so lessons 77 and 78 cannot be spec-checked on it and will need
their app assignments designed around that.

## Every Part 4 lesson has an app

At the learner's request, Part 4 has more app assignments than Part 3: **all 24
lessons get one**. Engine lessons have two halves — `RunTests` checks the library
code against its contract, and `RunApps` checks that the library actually drives
a draw. By Part 4 the engine is mature enough that a new library piece is only
meaningful once it is used, and an indirect buffer that passes its tests but
never drives a draw has not really been checked.

That takes Part 4 from 15 app assignments to 24. Reproduce-from-symptom
assignments are still added only where the symptom is distinctive enough to be
worth reproducing — the rule from Part 3 stands.

## Correction: --indirect-count was not read

Shipped in one turn and caught in the next. `--indirect-count` created a count
buffer and the draw never read it: every indirect draw used `vkCmdDrawIndirect`
with the CPU's count. Validation was clean because nothing was wrong, only
unused — so a clean validation run did not show that a feature was missing.

It now uses `vkCmdDrawIndirectCount`, requires the `drawIndirectCount` feature,
and takes the GPU-side count as an argument. Verified by submitting room for four
draws with a GPU count of two and confirming only two appear.

Also fixed in the same pass: indirect draws with vertex-input geometry used the
non-indexed command. They now use `VkDrawIndexedIndirectCommand` with its
20-byte stride, verified pixel-identical to a direct indexed draw.

**Lesson for tooling:** test that a feature changes the output, not only that it
runs cleanly. A flag whose effect was never observed has not been tested.

## RunApps fails on synchronisation hazards

Added with Lesson 63, after measuring the compute-to-indirect barrier on the
course's own tooling. With the barrier removed:

- the image was byte-identical
- core validation (`--strict`) reported nothing
- **only synchronisation validation** reported it, as `SYNC-HAZARD-READ-AFTER-WRITE`
  on `vkCmdDrawIndirectCount`

So stage 4 now runs every app with `VK_LAYER_ENABLES` set to enable
synchronisation validation, and fails if the log contains `SYNC-HAZARD` — even
when the image is correct. It only works if the learner's app enables the
validation layers and prints their messages, which the Lesson 05 debug messenger
does. Verified end to end in `RunApps.sh`: a clean run passes, a logged hazard
fails at stage 4. **`RunApps.bat` has the same change and has not run on Windows.**

## shadertool: culling, and method checks on a compute pass

- `--cull <file.comp> --objects <n>` runs a compute pass that writes the indirect
  commands and count, then draws with `vkCmdDrawIndirectCount`. Barriers:
  transfer to compute for the count clear, compute to `DRAW_INDIRECT` for the read.
- A spec line `methods compute` makes the method checks apply to a compute shader
  whose effect is a draw made elsewhere. Such a spec is checked in two steps —
  `--methods-only` on the shader, `--check-image` on the render — and a plain
  `--check` says so rather than failing obscurely.

## shadertool: storage buffers in compute mode

`--buffer <file.bin>` binds the file's bytes as a storage buffer at compute
binding 1, with no layout imposed. Added for Lesson 65 so the course can show
a C++/std430 disagreement exactly as it happens: the same four records written
at a 96-byte stride draw four objects, and at 92 bytes draw one. Also added
`OpArrayLength` to the method checker.

Decoded from that experiment and used in the lesson: at the wrong stride the GPU
read a material of 1065353216 (the bits of 1.0f) and a radius of about 4.2e-45
(the integer 3 as a float), and saw three records where four were uploaded.

## RunApps shader selection: two bugs found and fixed

Found while adding `.mesh` support for Lesson 66. Both are in `RunApps.sh`; the
`.bat` loop goes in pattern order and had neither.

1. **`ls` cannot express a preference.** It sorts all its arguments together
   alphabetically, so `ls *.comp *.mesh *.frag` lists `.frag` before `.mesh`.
   The original `.comp`/`.frag` pair only worked because "comp" sorts first.
2. **`nullglob` plus a bare `ls` lists the current directory.** The script runs
   with `shopt -s nullglob`, so a pattern matching nothing expands to nothing,
   and `ls` with no arguments lists the working directory. With no `.comp` file,
   the selection picked `NOTEBOOK` — a directory — and glslang reported
   "Missing entry point". The original one-line version had a latent form of
   this: a folder with no shader at all would have picked `NOTEBOOK` instead of
   saying so.

The fix globs each kind in turn and tests each match with `-f`. **The first fix
was tested in a fresh shell without `nullglob` and passed; only the end-to-end
run exposed the second bug.** The final version was tested under the script's
own `shopt` and `set` lines, then end to end: mesh app correct, mesh shader
failing stage 3, wrong image failing stage 5, a Part 3 compute app, and an
empty folder.

**Lesson:** test a change in the environment it runs in, not a convenient one.

## shadertool: mesh dispatch and mesh method checks

- `--mesh-groups <x y z>` sets the `vkCmdDrawMeshTasksEXT` group count (was 1 1 1).
- A spec line `methods mesh` checks a mesh shader's methods, two-step like
  `methods compute`. Opcodes `OpEmitMeshTasksEXT` (5294) and
  `OpSetMeshOutputsEXT` (5295) added.

Measured for Lesson 66, on lavapipe:
- mesh limits: 256 vertices, 256 primitives, 32768 bytes of output memory,
  granularity **1** for both — so the lesson's granularity tests use synthetic
  limits, and the page says so.
- glslang: the same mesh shader compiled for Vulkan 1.2 uses `OpExecutionMode
  LocalSize`; for 1.3, `OpExecutionModeId LocalSizeId`, which needs
  `maintenance4`. The engine's `NeedsMaintenance4` returns false and true for
  those two real binaries.
- push-constant range with `VERTEX` instead of `MESH`: validation error
  `VUID-VkGraphicsPipelineCreateInfo-layout-07987` and an entirely black image.
- omitting `SetMeshOutputsEXT(0, 0)` before an early return: same image, no
  validation error, on this device. The lesson reports it as exactly that.

## Task shaders (Lesson 67)

- Spec line `methods task` checks a task shader's methods. `RunApps` now selects
  `.comp`, then `.task`, then `.mesh`, then `.frag` — the earliest stage that
  decides something — in both `.sh` and `.bat`. Tested under the script's own
  shell settings (the lesson from Lesson 66) and end to end: a correct task app,
  a task shader that never emits (stage 3), the missing-barrier image (stage 5),
  and Lesson 66's mesh-only app still selecting its mesh shader.

Measured on lavapipe:
- mesh shader using `gl_WorkGroupID.x` as the meshlet instead of the payload
  lookup: the four survivors vanish and meshlets 0-3 are drawn.
- task shader emitting 16 with 4 payload slots written: survivors drawn plus
  meshlet 0 — the unwritten slots read as zero on this device.
- no barrier between compaction and `EmitMeshTasksEXT`: meshlets 9 and 10 lost,
  in six of six runs. The device runs 16 invocations as two subgroups of 8; 9
  and 10 belong to the second. The lesson presents that as consistent with the
  count being read early, not as specified behaviour.

## Lesson 68 has an engine half

Listed as a shader lesson in the syllabus. It gained `frg/Meshlets.hpp` and 13
tests because cutting a mesh into meshlets is library code with exact
invariants. Mutation-tested: the sine-past-90° cone bug fails exactly the
wide-cone test; not resetting the vertex map between meshlets fails two.

The app half's fixture meshlets and cones are built by the **reference engine
code itself**, so the render checks the engine half end to end: the engine's
wrap bug changed one cutoff (1.000 to 0.500) and emptied exactly one cell.

`shadertool --mesh-buffer <file>`, repeatable, binds storage buffers for the task
and mesh stages at bindings 0, 1, 2 ... Verified by re-rendering Lessons 66 and
67 byte-identical.

**A README row corrected before shipping.** It first claimed a hardcoded meshlet
count would lose the last patch. Measured: a hardcoded 16 is right for this mesh
and the image is byte-identical — only the method check catches it. The row and
the spec's explanation now say that.

**A diagram corrected before shipping.** The first cone diagram drew the "150°"
edges at about 115°, the wide cone at about 70° per side, and a view arrow at
nearly right angles to the axis — a direction the test would not cull, beside a
caption saying it would. Redrawn from computed coordinates.

## Lesson 69: counting, not timing

**No timings from the course's device are used as evidence anywhere in Lesson
69**, and the lesson says so. Lavapipe is a CPU implementation; its times
describe a CPU. The lesson uses pipeline-statistics counts, which describe the
work drawn, and asks the learner to time both pipelines on their own GPU.

Tooling: `shadertool --stats` wraps the draw in a pipeline-statistics query
(classic and mesh paths); `--geometry-file` draws an arbitrary indexed mesh
through the classic pipeline. Lesson 66's render is byte-identical with `--stats`.

Engine half: `frg/MeshletStats.hpp`, 6 tests; counting stored copies as unique
vertices is mutation-tested (fails two).

Measured, 64 x 64 grid, 8,192 triangles, both pipelines:
- byte-identical images, 13,456 fragment invocations each
- classic: 24,576 indices, 5,737 vertex invocations (row order); 5,588 (tile order)
- meshlets: row order 135, duplication 2.03, fill 48.9%; tile order 92, 1.38, 71.8%
- 256 cubes cut per object: fill 9.7%; merged: 25.8%, because the vertex limit binds

**A fairness-check flaw found in my own design before shipping.** The first
colour was linear in position, and interpolating a linear function is exact at
any tessellation — so a far coarser mesh would have drawn the same image and
passed. The colour now has a curved per-vertex channel; a 16 x 16 grid then
differs in 13,088 of 16,384 pixels and fails three checks.

**An instrument anomaly, reported in the lesson.** On lavapipe, the mesh draw
reported 2,560 clipping primitives for 8,192 triangles. With one thread writing
all primitives (Lesson 66) the count is right; with 32 threads sharing the
writes it undercounts. The image and fragment count confirm every triangle was
drawn. The lesson uses this as "a counter is evidence only once checked".

The reference for the 256 x 128 side-by-side image is two 128 x 128 renders
placed side by side. The learner's app renders both into one image with two
viewports; that is equivalent because the viewport offset is a whole number of
pixels.

## Batch files are CRLF, shell scripts are LF

Found while adding a subroutine to `RunTests.bat`: **every `.bat` in the course
had been LF-only from the start.** Python's `read_text`/`write_text` would also
have converted any CRLF file to LF on edit, silently. cmd.exe has a known flaw
with LF-only batch files: `goto` and `call :label` can fail to find a label,
depending on where it falls in the file. Five of the batch files use labels
(`FindCompiler` 32 lines, `clean` 21, `CheckSetup` 11, `RunTests` 9, `build` 2).
The Windows runs passed — which means the labels happened to fall safely, not
that the files were safe.

All `.bat` files are now CRLF; all `.sh` files are LF. Packaging now checks
both, and checks block nesting in every batch file (an unescaped `)` inside an
`echo` within a block closes the block early). **When editing a `.bat` from
Python, read and write bytes, or normalise to CRLF afterwards.**

## RunTests: a crash is not a failure

Added with Lesson 70. Its inclusive-scan bug writes past the end of a vector;
the test binary then died with `munmap_chunk(): invalid pointer` — a message
pointing nowhere near the cause.

- `RunTests.sh N sanitize` builds with AddressSanitizer and UBSan, and reports
  "heap-buffer-overflow ... WRITE of size 4 ... in FRG::GpuDriven::GenerateInstancedDraws".
  All 307 reference tests pass under both sanitizers with zero reports.
- When the test process is killed by a signal (exit code 128 or more),
  `RunTests.sh` now says the tests crashed rather than failed, and prints the
  exact sanitize command. Tested: crash (exit 134 passed through), pass (0),
  ordinary failure (1, no crash message), `upto`, `list`, all lessons.
- `RunTests.bat` has the same: `/fsanitize=address` for MSVC (no UBSan; needs
  VS 2019 16.9 or later), and any exit code other than 0 or 1 reported as a
  crash. **Not yet run on Windows** — `VerifyWindows.bat` will exercise it.

## Lesson 70: a mistake no picture can show

Engine half: `frg/DrawGeneration.hpp`, 12 tests. Mutation-tested: an
element-by-element comparison fails the GPU-ordering test; an inclusive scan
crashes the plain test binary (see "a crash is not a failure") and is named
exactly under `sanitize`.

`shadertool --cull-instances`: the cull pass gets an instance list at binding 2,
bound for the vertex shader at set 0, binding 0; the post-dispatch barrier then
reaches the vertex stage as well as DRAW_INDIRECT. Lesson 63 re-renders
byte-identical.

Measured on the fixture (64 objects, 3 meshes, 32 visible):
- **inclusive prefix sum: pixel-identical to correct.** Commands and cursors
  shift together; the last range ends at slot 43 of a 64-slot buffer holding
  32. The image cannot catch it; the app's self-check (`CompareGeneratedDraws`
  against the CPU reference) reports all three commands differ.
- `firstInstance` all zero: triangle objects drawn as quads — red squares.
- no barrier after counting: nothing drawn, five runs of five.
- barrier to DRAW_INDIRECT only (not the vertex stage): identical image, core
  validation silent, `SYNC-HAZARD-READ-AFTER-WRITE` under synchronisation
  validation — which RunApps runs with.

The spec says in its header that the inclusive scan is deliberately beyond its
checks, and names what catches it.

## shadertool: two passes (Lesson 71, for all of week 3)

`--prepass <frag>` draws the geometry into intermediate targets (`--prepass-format`
per target: rgba8 rgba16f r32f r32ui rg32ui; `--prepass-scale`; `--prepass-round
up|down`), then the main shader runs full-screen and samples them at set 0,
bindings 0..n-1, through a nearest clamped sampler. The pipeline builder now takes
a per-attachment format list. Validation-clean for both roundings.

Measured for Lesson 71 (127 x 127, half resolution, `texelFetch(ivec2(fragCoord)/2)`):
- rounded down: last column and row black, 253 pixels, **no validation error**
- normalised sampling instead: no black edge — the clamp repeats texel 62, four
  levels too dark. The edge checks use tolerance 2 so this cannot pass
- no SAMPLED usage: `VUID-VkWriteDescriptorSet-descriptorType-00337`, then the
  tool crashed on lavapipe
- no hand-over barrier or layout change: **byte-identical image**, validation
  errors `imageLayout-00344` and `vkCmdDraw-None-08114`, and a synchronisation
  hazard

## RunApps: the shader under test, and every validation error

- Selection now prefers `shader.<ext>` (comp, task, mesh, frag) before falling
  back to any file of that kind. Lesson 71's app has `pass1.frag` and
  `shader.frag`; alphabetical order would have method-checked the wrong one.
  Tested under the script's own settings on six folder layouts, and end to end.
- **Stage 4 now fails on any `Validation Error`**, not only `SYNC-HAZARD`.
  Warnings (`Validation Performance Warning`, `Validation Warning`) do not fail
  it. Added because the missing hand-over drew a perfect picture. Tested: clean
  passes, an error fails and lists its VUID, a warning passes, a hazard still
  gets its own message. `RunApps.bat` has the same; **not yet run on Windows**.

## Lesson 72: the visibility buffer

Tooling: shadertool enables `geometryShader` when the device has it, and the
two-pass mode gained `--resolve-buffer` (storage buffers for the second pass,
after the sampled targets in set 0). Lesson 71 re-renders byte-identical.

Measured:
- **Reading `gl_PrimitiveID` in a fragment shader compiles to `OpCapability
  Geometry`**; without the `geometryShader` feature, validation rejects the
  module (`VUID-VkShaderModuleCreateInfo-pCode-08740`) — in a pipeline with no
  geometry shader.
- Visibility buffer against a forward render of the same perspective floor:
  12 of 2,772 floor pixels differ, all 12 beside a checker edge.
- No perspective correction: 955 differ.
- Writer omits the +1, reader subtracts it: only a hole where triangle 0 reads
  as empty. The flat floor hides the rest — extrapolating across the wrong
  triangle on one plane is nearly right. Reported as "a flat test hides a bug".

**A spec point corrected before shipping.** I typed the dark-cell check point
before the measurement returned; the guess failed even for the reference. The
measured point replaced it, and the forward reference now passes the spec 6 of 6.

## The start page and the docs pages were broken

Reported by you after Lesson 72. What was found, across all 95 pages:

- **START-HERE had no styles at all.** Its classes (`hero`, `big-title`,
  `progress-panel`, `map-row` …) were defined nowhere — lost when the pages
  moved to the shared stylesheet. The title rendered as plain text and the week
  lists ran together.
- **13 stray closing tags** on START-HERE, left when an earlier restructuring
  removed the part cards' opening `<div>`s. The first closed `<main>` early, so
  everything from Part 2 on rendered outside the content column.
- **Lessons 21 to 72 were all listed under Part 2**, because each lesson turn
  inserted its link after the previous one. Parts 3 and 4 had no lessons listed.
- **Stale text everywhere on it**: "six parts designed, one written", Part 2
  "started", Parts 3 and 4 "planned", "0 of 24 complete", "M1 to M8", "52 tests"
  (lessons 01, 05 and 06 have 43), `cd gpud` and a `gpud/hints/` folder that
  does not exist.
- **All eight docs pages had empty sidebars and their title two or three times.**
- **Three docs pages were stale** — ROADMAP, STATUS and SYLLABUS — because their
  Markdown was edited and the HTML never regenerated. TODO's Markdown itself
  still opened with "Finish Part 2".
- **The roadmap contradicted the syllabus**: it put mesh shaders and conservative
  rasterisation in Part 6 (they are Part 4), and total internal reflection in
  Part 5 week 3, which is about ray queries. **Refraction, total internal
  reflection and caustics are in no lesson at all** — open in `TODO.md`.
- The glossary had an empty sidebar. Lesson 32 had one unclosed `<p>`.

What changed:

- `tools/make_start_page.py` generates START-HERE from `docs/SYLLABUS.md` and
  the files on disk: titles from the lesson pages, every number counted. It runs
  after every lesson from now on; nothing on the page is hand-edited.
- `tools/make_docs.py` generates every docs page from its Markdown, with one
  title and a full sidebar. It runs after every docs edit.
- The start page's styles were written, using only theme variables, and without
  flex `gap` or grid so that the course's own renderer shows what a browser does.
- Progress keys are unchanged, so existing ticks survive; the tracker now covers
  every written lesson and maths day (84), not Part 1's 24.
- Packaging now fails on: mismatched tags on any page, a sidebar link to a
  missing heading, or a docs page older than its Markdown.

**One mistake of mine caught while fixing it:** the regenerated start page said
"Glossary — 0 terms". The glossary's cells carry inline styles and my pattern
assumed bare `<td>`. Fixed in the generator; the page now says 35.

## The prose was not teaching

Your review of Lessons 01 and 02, after Lesson 72. The complaints, and they were
right:

- The scenario assumed the reader already knew the system that was failing. "A
  validation error at shutdown: a buffer destroyed twice" means nothing to
  someone who has not yet learned what a handle is.
- Explanations stated conclusions instead of building to them. "One template is
  one place to be correct" is the last line of an argument the reader never saw.
- Numbers appeared unexplained: "lockstep with 31 (or 63) neighbors" never said
  where 32 or 64 comes from, who decides it, or how to find yours. `gl_SubgroupSize`
  appeared nowhere in the course at that point.
- "In one line: an empty wrapper that owns nothing" — a shape, not a purpose.
  **139 of these across all 72 lessons.**
- It read like notes, not like someone explaining.

The standard is now written down in `docs/STYLE.md` under "How a lesson is
written": the scenario starts where the reader already lives and explains the
thing before it breaks; explanations show the naive version failing first; every
number says where it comes from and how to find yours; no one-line summaries
standing in for explanation.

**Rewritten so far as the worked examples:**

- **Lesson 01** — new scenario built from a `FILE*` wrapper in a `std::vector`,
  which any C++ programmer has written, so the double-destroy arrives on its own.
  New build-up: what a handle is, what the obvious approach costs, the three
  possible answers to "what happens when I am copied", what moved-from must mean.
  The design notes now show the leaking move-assignment, the function-pointer and
  `std::function` alternatives and what each costs. All eight one-liners replaced
  with what the thing is for, what breaks without it, and what a reader might
  wrongly assume. 3,180 words to 6,573.
- **Lesson 02** — the subgroup section rewritten: why the hardware groups
  invocations at all, a table of real group sizes (Nvidia 32, GCN 64, RDNA 32 or
  64, Intel 8/16/32, mobile 4–16, this course's device 8, measured), the C++ and
  GLSL to query it, and why "31 neighbours" is 32 lanes minus you.

`tools/refresh_toc.py` rebuilds a page's sidebar from its headings, because
rewriting prose changes headings and the sidebar then points at sections that no
longer exist.

**Remaining: 131 one-line summaries across 70 lessons**, and every lesson's
scenario and explanations to bring to the standard, in order.

## The engine reference, reconstructed

The implementation the 319 engine tests are proven against lived in scratch space
and was lost to container resets. It is rebuilt and kept in the maintainer
bundle (not in the course, so the answers are not shipped), with a one-command
verifier: 319 of 319 pass, plain and under AddressSanitizer and UBSan.

- Replayed from the build transcripts in order: the file's creation, 26 appends,
  2 in-place `sed` edits and 1 Python edit. The Python edit was missed at first
  because it wrote through a variable; its absence failed exactly one test,
  Lesson 51's ALL_COMMANDS check, which is how it was found.
- Lessons 68 to 71, built in a conversation not yet saved as a transcript,
  restored from that conversation.
- Four template headers carry the learner's code in the header itself; their
  reference versions were rebuilt by inserting each recovered implementation at
  the course header's marker. **ApiVersion's four constexpr bodies were written
  fresh** — the originals left no trace — and the tests pin their behaviour.
- The course's own test code had one compiler warning: a test discarded a
  `[[nodiscard]]` result. The discard is deliberate and is now explicit, with a
  comment saying why. The test build is warning-free.

## The engine lessons' openings

Five Part 1 and Part 2 engine lessons opened with war stories (a bug report, a
customer, a colleague's machine) and five more opened inside a failure of a
system the reader had not built yet. Part 1's six are rewritten to the standard:
05, 06, 10, 15, 16, 20. Each starts from something a beginner has done — compiler
version flags, two GPUs in a laptop, `return false`, `memcpy`, two declarations
drifting apart, a config struct with rules — and reaches the failure from there.

Two factual problems in the old openings, fixed in the new: Lesson 15 said a
copy into a buffer without TRANSFER_DST gives "no validation error" (it does,
with validation on); Lesson 16's mechanism did not hold (an APPENDED field is
never read by the old shader; the failure needs a field inserted in the middle).
One false claim of mine was caught before shipping: the new Lesson 15 opening said
the lesson covers telling integrated and discrete memory apart, and it does not.

Still to rewrite: the openings of 21, 26, 30, 41 and 56, and every lesson's body
to the standard — the one-line summaries, 131 of them, among it.

## Claims that validation stays silent, measured

Rewriting the last five failure-first openings (21, 26, 30, 41, 56) found that
four of them said there was no validation message. Every claim in the course
that validation is silent — 21 of them — was then checked, and the doubtful ones
measured with standalone probes kept in the maintainer bundle:

| Where | Claim | Measured |
|---|---|---|
| Lesson 3, combination answer | wrong locations: "nothing illegal happened" | wrong — validation reports `08743` |
| Lesson 20, body and a test | depth test on, no depth format: no error | **right** — pipeline created, no message |
| Lesson 21, body (3 places) | missing ordering: "nothing illegal was done" | wrong — standard validation silent, synchronisation validation reports a hazard; pixels correct by luck |
| Lesson 26, body (2 places) | unwritten descriptor: "does not complain" | wrong — validation reports `08114`; this device crashed |
| Lesson 30, opening | clamp to maxImageCount: "no validation message" | wrong — validation names it; the driver returned success anyway |
| Lesson 41, opening | oversized workgroup: "no validation message" | wrong — reported at pipeline creation, naming the 1024 limit |

The rest were accurate and qualified — measured, "in a release build", or about
performance, which validation does not judge. All wrong ones are corrected with
what was measured.

All eleven failure-first engine openings are now rewritten: 05, 06, 10, 15, 16,
20, 21, 26, 30, 41, 56 (and 01 before them).

## Lesson 113 added; Lesson 73: deferred texturing

**Lesson 113, refraction, total internal reflection and caustics**, is added to
Part 6 week 2, beside next event estimation, as you decided. Part 6 now has 21
lessons and the course 125; everything after 112 renumbered, and nothing already
written referred to those numbers. The roadmap and TODO say so.

**Lesson 73**, the first Part 4 lesson written to the new standard from the
start. shadertool's two-pass mode gained `--resolve-texture` (a mipmapped,
linearly filtered texture after the resolve buffers); the other 44 specs pass
unchanged.

Fixture: sixteen tiles, each with its own texture coordinates 0 to 1, under a
camera looking down, textured with the 64 x 64 checker. Measured against a
forward render of the same floor:

| Resolve | pixels off by >8 | by >40 | largest |
|---|---|---|---|
| analytic derivatives, textureGrad | 0 | 0 | 6 |
| implicit derivatives, texture() | 780 | 565 | 128 |
| forced level 0, textureLod | 6,257 | 3,414 | 124 |

The implicit seams are exact olive (128, 128, 0), the one-texel mip, and appear
only on tile edges that cut through a 2 x 2 block.

**Two of my own errors caught before shipping.** The README's failure table had
a row claiming a missing derivative shows seams on one axis; measured, leaving
out the vertical difference makes the whole floor too sharp and produces no
seams at all — the row now says that. And the diagram quoted a rate of 0.015 per
pixel; the fixture's geometry gives about 0.017, which it now says.

## Lesson 74: bandwidth compared with a G-buffer

Counts, not times (Lesson 69's rule). shadertool's two-pass mode gained `--stats`
for the first pass; the other 45 specs pass unchanged.

Four overlapping rectangles, 13,456 covered pixels, both pipelines side by side:
the two images differ by at most 1 level (8-bit colour rounding in the G-buffer).

| | fragments shaded | G-buffer bytes | visibility bytes |
|---|---|---|---|
| back to front | 28,144 | 635,200 | 290,688 + fetches |
| front to back | 13,456 (every hidden one rejected early) | 400,192 | 173,184 + fetches |

Triangle fetches (60 bytes each: three indices, three positions) range from 480
bytes (each fetched once) to 807,360 (each pixel fetches afresh). Counted from a
readback of the visibility buffer, independent of any GPU: **1.4 distinct
triangles per 8 x 8 block** for the rectangles, **33.9** for Lesson 69's grid —
so the visibility buffer wins for the rectangles and the G-buffer for the grid.
The lesson says plainly what this cannot count: render-target compression and
finite caches.

Measured failures: a normal stored in an unsigned 8-bit target without remapping
(every covered pixel wrong, three layers black, no validation error); an id
mapped through the wrong draw order (layers swap colours).

**Two overclaims of mine narrowed before shipping**: the README said the
back-to-front count "must be 28,144 anywhere" and the block counts "must match
exactly". The specification lets implementations count fragments slightly
differently, and leaves ownership of an exactly-shared edge pixel to the
hardware; both now say "should", and why.

## Lesson 75: multi-pass orchestration

Engine header 40, `frg/FramePlan.hpp`: `LivePasses`, `PlanFrame`, `ValidateFrame`,
built on Lesson 50's lifetimes and Lesson 71's memory planner rather than
repeating them. 14 tests; 333 engine tests in all, plain and under sanitizers.
Eight realistic wrong implementations, all caught.

Measured on the GPU, with a frame executor that plans through the engine's own
reference and binds targets sharing a slot to the same `VkDeviceMemory`:

| Plan | Memory | Validation (incl. synchronisation) | Scene written out |
|---|---|---|---|
| correct | 4 slots, 262,144 bytes | 0 errors | the gradient disc |
| output ends at its last write | 3 slots, 196,608 bytes | 0 errors | the legend |

**Three of my own errors caught while building it.** The header's warning about
the order of the culling walk's two steps described the danger backwards; working
it through showed an in-place pass is what breaks, and a test now covers it. My
first `ValidateFrame` checked memory against the plan's own lifetimes and passed
the buggy plan above — it now derives them again, a test proves the difference,
and its messages name resource ids rather than a compacted list's indices. And the
page's first draft named Lesson 76 as conservative rasterisation; the syllabus
says pipeline variants, and the page now does too.

## Lesson 76: pipeline variants and permutations

Engine header 41, `frg/PipelineVariants.hpp`: rules between features, canonical
keys to a fixed point, the variants a scene actually uses, and specialization
data. 13 tests (346 in all); eight realistic wrong implementations, all caught.
shadertool gained `--spec-const id=value`; the checker gained OpSpecConstant*,
and its whole opcode and GLSL tables — 58 and 34 entries — were checked against
the grammar again, with a guard so that check cannot pass on an empty table.

Counted by the engine's own code: 256 keys, 144 valid, 81 distinct; a
twelve-material scene needs 6. Modelled with spirv-opt (the device cannot report
driver instructions, and the lesson says so): specialized variants 2 to 14
instructions with no branches, the runtime-flag version 28 with two.

Measured: bools packed one byte each — validation flagged only the last three
of eight entries, and the shader saw four features on that were off. Constant ids
numbered from 1 — no validation error at all; every variant wrong.

**Corrected before shipping**: the header claimed validation does not see the
packed-bool bug (it sees part of it); a field named `requires` (a C++20 keyword);
and the page's forward note called a shading rate a specialization constant
(it is pipeline state).

## Lesson 77: variable rate shading

The first lesson whose feature the course's device lacks. What is checked: the
rate decision, a compute shader writing Vulkan's encoding into a 16 x 16 R8_UINT
image — confirmed from the specification's own text, fetched from the
Vulkan-Docs repository, not from memory. What is not: the hardware applying the
rates, which the page and README state plainly. shadertool's compute mode gained
`--compute-format r8ui` and `--compute-input <png>`; every earlier spec passes.

The thresholds come from an error budget of two eight-bit levels and the
(s - 1) / 2 distance to a coarse fragment's centre. Emulated on the CPU: correct
rates, no pixel beyond 2 levels (the budget, reached exactly). Measured wrong
rules: neighbours compared across only — horizontal stripes coded 4 x 4, and
they vanish, 2,048 pixels up to 153 levels off; comparisons reaching into the
next tile — the flat edge tile refused its coarse rate; sizes encoded instead of
logarithms — 20, 10, 5, every tile wrong.

**Corrected before shipping**: a README row claimed a width/height swap would show
as "codes like 2 or 8"; this rule only produces square rates, for which a swap is
invisible. The row now describes the measured sizes-for-logarithms bug instead.

## Lesson 78: conservative rasterisation

Same approach as Lesson 77: the coverage test, in a compute shader, is checked;
the hardware mode is not, and the page says so. The reference was itself checked
against an independent method — clipping each triangle to each pixel square —
and matches it exactly: 163 pixels, none missed, none extra.

Measured on three triangles: centre coverage finds 83 of 163 pixels, the needle
in 7 of 38 and the spike in none of 29 — it disappears; edges without the
square's own axes add 19 pixels past the tips; "centre within half a pixel of
the edge" misses 14 along diagonals. At 8 x 8 tiles the needle touches 4 and the
centre rule finds none. The page's first draft said "almost none"; it now says
what was measured.

## Lesson 79: coverage and sample masks

shadertool gained `--samples 4`: a four-sample colour and depth, resolved into
the ordinary target; every earlier spec passes unchanged. Checked in the
specification's text, fetched from Vulkan-Docs: a written sample mask can only
clear coverage bits (measured: ANDing it with the covered samples changes
nothing), and reading SampleId or SamplePosition enables sample shading.

Measured, a blue plane behind green foliage whose alpha fades: coverage gives
exactly n/4 green over blue in each band; the count written as a mask made the
opaque centre see-through; darkening instead of covering lost the blue.

**Three errors of mine found while building it.** The lesson's own shader first
wrote gl_SampleMask on the foliage's path only, and the plane behind vanished —
now a taught rule: every path writes the mask. The first spec forbade OpKill,
but shadertool compiles for Vulkan 1.3, where discard is OpTerminateInvocation
(glslang up to 15.3; from 15.4 it is OpDemoteToHelperInvocation, glslang issue 4081):
the check could never fire, and approved discard. It then forbade all three forms (Apps/105a's spec now forbids
the two Vulkan 1.3 forms).
And the device's counters cannot separate per-pixel from per-sample shading
(5,375 and 8,982 against about 1,279 and 4,894 expected), so no cost multiplier
is quoted.

## Twenty headers pointed at pages that do not exist; Flags was untested

Following Lesson 79's reference to Flags found that 20 of 41 headers named a
design discussion under `lessons/engine/`, a layout the course no longer has.
Each now points at the lesson that teaches it, and packaging checks it.

Flags was worse: its header asks the learner to implement ten functions, Lesson
06's tests need it, and Lesson 06's page never mentioned it. Lesson 06 now has a
section on it, and six direct tests. Measured against eight wrong
implementations: the old tests caught 2, the new ones catch all 8.

## Lesson 80: scene update and dirty tracking — Part 4 week 4 complete

Engine header 42, `frg/SceneUpdate.hpp`: a stale bit per object per frame slot,
copy ranges merged across small gaps, and range validation checked against the
specification's own text (no two destination regions may write the same bytes).
12 tests, 364 in all, plain and under sanitizers; eight realistic wrong
implementations, all caught — one only after a test was added: a merged range
grown by one object's size, which drops the last changed object.

The lesson's scene: 1,000 objects, 37 changed; 22 ranges and 2,368 bytes exact,
8 ranges and 3,264 bytes merging gaps of one — against 64,000 for the whole scene.

Measured on the GPU with an executor planned by the engine's own tracker, six
frames, two in flight: per-slot tracking right every frame; clearing every slot
on upload wrong on frames 1 to 5 by 80 to 192 pixels — slot 1 never received the
first upload, so its objects vanished and sat at the origin — with no validation
error, and fewer bytes uploaded.

**Corrected before shipping**: the spec said object 0 never moves (it moves on
frames 0 and 3); a README row described the bug as objects "two pixels behind"
before the frames showed them missing entirely; another claimed a validation
layer reports overlapping regions, which was never measured; and a harder
problem's sum said 7,999 for 8,000.

## Lesson 81: debugging work the CPU never issued

A GPU-side validation pass over eight GPU-generated draw commands, reporting
per command and per rule into an 8 x 4 image. The reference's report matches the
rules worked out independently, command for command. Measured: shader printf
works on the course's device — four invocations printed, delivered through the
validation layer at submission.

Four wrong checkers, each measured: less-than at the list's end flags a legal
command; checking empty draws flags one that reads nothing; ids against the list
size flag five good commands; and comparing each command with the next only
reports none of the buffer's two overlaps — the dangerous kind, since a checker
that under-reports looks like good news.

## Lessons 82 and 83: measuring the CPU, sorting on the GPU

**Lesson 82**, engine header 43, `frg/CommandTally.hpp`: the command streams a
CPU-driven and a GPU-driven frame record, and their tally. 10 tests, 374 in all;
seven wrong implementations, all caught. Counted by the engine: sorted CPU-driven
frames record 30 commands at 12 objects and 24,006 at 12,000; GPU-driven, 11 at
every size. Recording time is CPU work, so the app times it on the learner's
machine; the course's device is not used as a stand-in. One test's arithmetic was
mine and wrong — 10 GPU-driven commands where there are 11 — and failed against
the reference before anything shipped. The app's image reuses Lesson 70's
verified checks, and says why.

**Lesson 83**: a stable GPU sort by rank, no atomics. 24 visible objects of 32 in
12 runs; the reference matches the order worked out independently, slot for slot.
Measured wrong sorts: mesh packed into 4 bits (13 of 24 slots wrong), ties not
broken (12 holes — objects that will not be drawn), culled objects counted (6 holes
and one written past the list), mesh first (20 wrong).

## Lesson 84: verifying GPU-driven results — Part 4's lessons complete

An order-independent check of a GPU-driven frame against a trusted reference:
each object counts its appearances in the GPU's instance list. The reference
verifier reports exactly the missing, extra and duplicated objects worked out by
hand, and nothing for the legal reordering. Measured wrong verifiers: "drawn or
not" misses the duplicate; "missing only" misses the extra; position by position
flags 23 of 32 objects, 21 wrongly.

All 24 of Part 4's lessons are now written. Its four maths days are not.

## M13 and M14: frustum and plane geometry, bounding volumes

Written to the new standard, every number computed before it was written: the
six planes extracted from a real Vulkan-convention projection; the unnormalised
far plane's normal of length 0.001, which keeps a radius-0.5 sphere unculled for
499.5 units past the far plane; a sphere found by search that passes all six
plane tests 1.075 outside the frustum; a pole whose bounding sphere is 1,311 times
its volume and whose turned box is 26 times; a centroid sphere 5.9 times the
smallest.

**Corrected before shipping**: a harder problem claimed the side planes could
accept a point behind the camera — they cannot (left and right together need
w >= |x|); it now asks why a sphere there gets through. The corner case's
distances were labelled with the wrong planes. And M13's diagram, drawn from
numbers, clipped the very sphere it existed to show; it was rendered, seen, and
rebuilt.

## M15 and M16 — Part 4 complete

Part 4 is finished: 24 lessons and 4 maths days.

**M15, spatial hierarchies**, measured on 1,024 boxes: with 39 per cent visible, a
median-split tree saves only 14 per cent by rejecting (883 tests) and most by
accepting inside subtrees (223); with 4 per cent visible, rejecting does it (139,
then 103). A tree grouped by list order costs 1,899 tests — worse than the flat 1,024.

**M16, sampling statistics for coverage**, measured over 3,000 random edges against
exact coverage: random samples follow the square-root law (0.199 to 0.098 from 4 to
16); fixed patterns beat it (4x4 grid, 0.032); Vulkan's rotated four-sample pattern —
its positions taken from the specification — is no more accurate on average than a
grid (0.099 against 0.096) but gives five levels instead of three to nearly vertical
and horizontal edges.

**Corrected before shipping**: a harder problem's answer said a 2x2 grid gives a
45-degree edge three coverage levels; computing the projections gives four.

## M3, M5 and M7 have their diagrams

Found missing by a count added while writing M13 and M14. Each now has a diagram of
its central idea, drawn from computed values: M3, the measured error of uniform
and importance sampling against the number of samples — both halving per
quadrupling, importance 2.5 times lower (worth 6.4 times the samples); M5, the
solid angle of each 10-degree band, 1.5 per cent of the hemisphere at the normal
and 17.4 at the horizon; M7, the sRGB curve spending 90 of 256 codes on the darkest
tenth of light, where linear storage spends 26.

Rendering them, not just writing them, found five layout faults — a diagram that
split a sentence from its formula, three clipped captions, a label on its own line
— and one wrong number: a caption said 0.095 where its bar, correctly, said 0.096.
All fixed and seen again.

## Part 5 begins — Lesson 85: acceleration structure basics

The course's device supports VK_KHR_acceleration_structure, VK_KHR_ray_query and
VK_KHR_ray_tracing_pipeline, so Part 5 is verified on real acceleration
structures, not emulated.

Engine header 44, `frg/AccelerationInputs.hpp`, every rule quoted from the
specification's text (fetched from Vulkan-Docs): maxVertex is the vertex count
minus one, primitiveCount the triangle count, the instance transform a 3x4
row-major matrix, the instance fields 24, 8, 24 and 8 bits. 12 tests, 386 in all;
nine wrong implementations, all caught. The header's in-class initialiser first
produced compiler warnings for every learner; it now value-initialises.

Measured with a real BLAS and TLAS traced by ray query: transforms converted put
three arrows where they belong; the first twelve floats copied as they lie piled
all three at the centre, turned the wrong ways, with no validation error. The
spec separates them 5 of 5 against 0 of 5.

**Corrected before shipping**: two README rows described GPU symptoms — stray
triangles, one instance reported as another — that were never produced; they now
say the tests catch those mistakes, which is what was measured.

## Lesson 86: BLAS and TLAS

Two bottom levels and four instances written out of custom-index order, traced
by ray query on the course's device. Measured: materials by instance id gave
every arrow another's colour; cull mask 0xFF hid an arrow under the glass; no
validation error for either. Sizes from the device's own query: a triangle about
104 bytes, an instance about 175; a mesh placed 100 times is 1.7 times larger
merged than instanced at 3 triangles, 15 times at 30, 95 times at 3,000.

**Caught within seconds**: typing the two new opcodes into the checker's table,
I entered 4480 and 4481 while the grammar, printed one line above, said 6019
and 6020 — two other instructions. The table's grammar check, added after the
review's findings, rejected them before any spec used them.

## Lesson 87: build, update, compaction

One step of animation traced three ways on the course's device. Without the
bottom-level refit, rays hit the old shape. Without the top-level update, the
moved instance stayed behind — and the refitted bottom level's new triangles
were not reached either, because the top level's per-instance boxes still
bounded the old shape. That rule — update the top level after any bottom level
changes, even if nothing moved — is the lesson's finding.

Also measured: compaction reclaimed nothing on this device (332,792 bytes before
and after, 3,200 triangles); the lesson says so, and claims nothing about other
GPUs. And refitting a structure built without ALLOW_UPDATE — forbidden by VUID
03667, read in the specification — gave the correct picture pixel for pixel and
no validation error. The lesson now says exactly that, where it had first only
told the learner to try it.

## Lesson 88: why build cost dominates

Planned as a measure of tree quality by counting what a ray query visits, and
changed before writing: a ray query hands the shader only triangles the ray
really intersects, never the boxes on the way, so tree quality is not visible
through it. The lesson counts what is: 3,072 candidate tests for 4,096 rays
through three overlapping non-opaque panels, set against a build's certain lower
bound — every triangle at least once. It says plainly that for this small
instanced scene the trace dominates, and when the build does.

Measured wrong shaders: the opaque flag counted nothing; confirming and stopping
at the first candidate counted at most one. A third candidate —
TerminateOnFirstHit — was dropped when measured: it acts on committed hits, and
a counting shader commits none, so it changed nothing. Checked, not asserted: an
opaque mesh traced with no flags also counts zero.

## Lesson 89: AS memory management — Part 5 week 1 complete

Engine header 45, `frg/AsMemory.hpp`: structures planned into one buffer at
multiples of 256 (VUID 03734) and scratch per build within one command (VUID
03704), both rules read in the specification's text. 11 tests, 397 in all,
plain and under sanitizers; eight wrong implementations, all caught.

Measured on real structures, three meshes built in one command into one buffer:
the planned layout traced correctly. Packed end to end, breaking 03734, it traced
the same picture pixel for pixel with no validation error. Sharing one scratch
region across the batched builds, breaking 03704, crashed the driver inside the
build — located by marking progress through the run — with no validation error
first. So the picture cannot catch either on this device; the engine's tests do,
and the app refuses a plan ValidateAsPlan rejects.

The page's diagram, drawn from the measured sizes, ran off its frame; rendered,
seen, rescaled and seen again.

## Lesson 90: the ray tracing pipeline builder

Engine header 46, `frg/RtPipelineBuilder.hpp`, its group rules read in the
specification (VUIDs 03474 to 03478, 03589). 12 tests, 409 in all, plain and under
sanitizers; eight wrong implementations, all caught. Two of the new tests first
held references into a temporary builder — reading freed memory, passing by luck;
the compiler's warning found them, and they were fixed before anything shipped.

Measured with a real ray tracing pipeline on the course's device: its picture
agrees with Lesson 85's ray query on all 4,096 pixels. Groups left at zero
(VUID 03475) traced the same picture with no validation error; the miss stage
under the ray generation flag failed pipeline creation with VK_ERROR_UNKNOWN and
no validation message. The engine's tests catch both.

**Tooling**: the spec format's `methods` line now accepts the six ray tracing
stages, and both harness scripts look for ray tracing shaders — including the
Windows fallback search, which an extension count showed had been missed at first.
Proved both ways: the real ray generation shader passes, one that never traces fails.

## Diagram audit — every diagram on every page

Asked whether every file had been verified, the honest answer included "not every
page has been looked at rendered". So every diagram was checked, and the faults
were many: text running past its frame on dozens of pages from Lesson 2 onwards,
labels spilling out of their boxes (8, 21), text colliding with text or boxes
(7, 15, 25, 33, 45, 47, M7), a caption reported fixed last session that was not
(M5), a strip whose last three slots were cut off (83).

The checker, now `tools/check_diagrams.py`, was itself wrong four times before it
was trusted, each time caught by a rendered picture contradicting it: it measured
only the start of long lines; it assumed left alignment where CSS centred text; it
had CSS precedence backwards (a class rule beats a font-size attribute, so some
"fixes" changed nothing on screen); and a group tag swallowed the text after it, so
the first text in every group went unchecked. It also rounded fractional sizes.
It now resolves sizes as the browser does and requires 10% to spare, because the
renderer drew text 5% wider than the font's metrics and learners' fonts differ.

The fixing was wrong twice too. Shrinking single lines left paragraphs in mixed
sizes; a global downward shift broke four diagrams (46, 47, 58, 62) by moving parts
of drawings beside the paragraph. Every changed diagram was restored from backup
when a method failed, and all 41 changed diagrams were finally viewed rendered.
Result: no text outside its frame, no collisions, on all 115 pages.

Not covered by this audit: the prose and facts of older lessons, and M1 to M12's
content. Known minor faults left: a few labels cross a line of their drawing
(Lessons 28 and 35). Embedded images in Lessons 77 to 90 do not render in the
course's own screenshot tool (it predates the SVG `href` attribute); they render in
current browsers.

## M1 to M12: content audit — every numerical claim recomputed

Every sentence in the first twelve maths days carrying a number or formula was
extracted and recomputed independently — in Python, and for floats in real single
precision with NumPy, not from memory. Most were right: every coordinate, cross
product, quaternion angle, rank argument, integral, sampler, derivative, kernel
size and sample count. Five were not:

- **M8 said `0.1f + 0.2f == 0.3f` is false. In single precision it is true** —
  both round to 0.3000000119; the famous failure is for doubles. The page now uses
  0.1f + 0.6f != 0.7f (0.700000048 against 0.699999988, measured) and explains that
  which comparisons fail depends on the precision. Its own exercise, printing the
  bit patterns, would have contradicted the text.
- **M11's diagram said naive summation of 0.0001, a million times, gives 99.99 —
  off by 0.01%. Measured in float32: 99.33, off by 0.67%**, 67 times worse.
- **M4 said sampling "at least" twice the highest frequency suffices, and that a
  wheel at 12 Hz filmed at 24 fps is "perfectly tracked".** At exactly twice, the
  samples are ambiguous — half a turn a frame looks the same both ways. It now says
  "more than twice", and derives the wheel: tracked at 6 Hz, ambiguous at 12, seen
  turning backwards at 4 revolutions a second at 20.
- **M3's motivation used invented numbers** — 99% of samples wasted, 90% hitting
  the light, "100× faster". Replaced by a derivation from a stated assumption (a
  light covering 1% of directions needs 9,900 uniform samples for 10% error) and by
  what is true of ideal importance sampling and measured on the page.
- **M8's FLT_EPSILON exercise** was right only for a halving search (which lands on
  2⁻²³, measured); the truly smallest float changing 1.0f + x is 5.96e-8. It now
  says which search, and explains the tie. Its worked answer at 2²⁴ ("spacing
  exactly 1.0 — hmm") now states the spacing on both sides and the tie to even.

Tightened, not wrong: M5's solid angle of the sun and moon (6.8 and 6.4 × 10⁻⁵ sr
from their angular diameters, where it said "roughly 6"); M4's MSAA question, which
now says coverage is tested four times while shading runs once.

Not covered: the maths days' qualitative claims were read only where they carried
a number or formula, and the older lessons' facts are still to audit.

## Older lessons: fact audit and prose, lessons 2 to 8

Every checkable claim recomputed or checked against a source, and every "In one
line" summary replaced (12 in these seven lessons; 119 remain, in 64 lessons from 9 to 72 —
counted per lesson, after a first tally of 18 turned out to be wrong).

Wrong, and corrected:
- **Lesson 3 said clip space runs −1 to +1 in z.** That is OpenGL's; Vulkan's
  visible depth is 0 to 1 — the convention Lesson 37 and M13 depend on.
- **Lesson 2 said doubles are 10 to 30 times slower on consumer GPUs.** NVIDIA's
  GeForce RTX 30 and 40 series run them at 1/64 the rate (RTX 4090: 82.6 TFLOPS
  single, 1.29 double, from published specifications). It also said integers are
  "slower on many GPUs" — addition and logic are not; division is, and now says so.
- **Lesson 2's check said an orange fill averages "a little under half" of white:
  0.5007, a hair over** — the checker's formula read, not assumed.
- **Lesson 4 told learners to add push constants to shadertool's source**; the tool
  already passes them.
- **Wrong cross-references from an older numbering**: Lesson 2's callback called it
  Lesson 1; Lessons 3, 7 and 8 credited the marching band, interpolation and the
  2×2 quad to the wrong lessons; "E06" and "M4" pointed at things that are not there.
- **Lesson 8** jumped from "every 32nd blade is wrong" to "strongly suggests a
  hardware-level issue"; a period of 32 is a clue, and the page now says what else
  produces it. "SPV_SampleRateShading" is not a name; `gl_DrawID` needs
  `shaderDrawParameters`, core since Vulkan 1.1, not "some Vulkan variants".

Made concrete: Lesson 2's warning that 128.0 "does not clamp politely" now says what
happens — an 8-bit target stores (1, 1, 0), yellow. Lesson 3's "mid-grey-green" is
rgb(128, 128, 0): olive.

## Older lessons: fact audit and prose, lessons 9 to 14

10 one-liners replaced; 109 remain (counted per lesson).

Wrong, and corrected:
- **Lesson 13's AMD register file and wave counts.** It said "256 KB per SIMD" and
  derived 32 waves at 32 registers a lane. AMD's GPUOpen documentation: a GCN compute
  unit has four SIMDs, each with a 64 KiB register file, each holding at most 10 waves.
  Per SIMD, 32 registers a lane gives 8 waves, 64 gives 4 (which an independent report
  of a real 64-register shader confirms), 128 gives 2 — the page's counts were four
  times too high. Its practice question now uses a real SIMD: 40 registers, 6 waves.
- **Lesson 13's two latency tables contradicted each other** (arithmetic "1 cycle"
  and "~4 cycles"). Both now agree and say plainly that such figures are rough orders
  of magnitude that vendors do not publish exactly.
- **Lesson 14 said half precision doubles ALU throughput on capable hardware.** The
  RTX 4090's published figures give half and single the same rate, 82.6 TFLOPS; the
  page now says it depends on the GPU, and where the gain is when it is not arithmetic.
- **Lesson 12 named Lessons 8 and 9 as the homes of register pressure and shared
  memory** (they are 13 and 43), and asserted an undocumented "8×4" fragment tiling.
- **Lesson 11 sent readers to Lesson 13 for device-local versus host-visible memory**;
  Lesson 15 teaches it (and Lesson 13 did the same, to Lesson 11).
- **Lesson 9**: "under 20 lines of GLSL" (the page's shader is 27 lines of code);
  shininess values for plastic, wax and metal with no source, replaced by what each
  exponent measurably does (the highlight halves 21° from its peak at 10, 12° at 32,
  6° at 128); its check said the sphere covers "about a sixth" of the frame — 18.5%,
  measured on the reference.
- **Stale cross-references** from an older numbering in Lessons 9, 12, 13 and 14
  ("L01", "L07", "L08", "M1", an "M2 compounding project" that does not exist).
- **Lesson 11**: maxMemoryAllocationCount "is commonly 4096" — it is the specification's
  guaranteed minimum; the page now says so.

## Older lessons: fact audit and prose, lessons 15 to 20

9 one-liners replaced (2 + 3 + 1 + 1 + 1 + 1); 100 remain, counted per lesson.

Wrong, and corrected:
- **Lesson 16 said a stage-interface mismatch is "legal Vulkan" that validation "may
  not catch".** It is a rule violation, and validation reports it — measured earlier as
  VUID-RuntimeSpirv-OpEntryPoint-08743 — when the layer runs and the stages are linked.
  It also contradicted Lesson 03, already corrected to say so.
- **Lesson 17's practice answer: "NVIDIA supports 16 viewports, AMD might support only
  8."** The specification's limits table: maxViewports is 1 without the multiViewport
  feature and at least 16 with it. The answer now names the missing feature.
- **Lesson 19's instruction counts**, "measured" as 72 and 80, do not reproduce:
  re-measured with the course's glslang, 74 branch-free and 77 with an if, without debug
  names. The table now says what was measured and why the numbers move; the conclusion —
  the branching version is longer and does less — holds. Its per-instruction cycle counts
  ("1 cycle", "~5 cycles", "200+") contradicted Lesson 13's corrected figures and are now
  described consistently, as rough orders of magnitude.
- **Lesson 18**: "10× faster" (no source) and "dividing by 32 is wrong on most
  hardware" (it is right on NVIDIA; wrong wherever the width is not 32).
- **Lesson 20**: "Part 4 generates dozens of permutations per material" — Lesson 76
  measured 256 combinations, 81 distinct pipelines, 6 needed for a 12-material scene.
- **Stale cross-references** in 17, 18 and 19 ("L01", "L05", "L07", "L08", "L09", "a
  later lesson", a "Lesson 02 scenario" that does not exist).

Checked and right: SPIR-V's five-word header and magic number; the 128-byte push-constant
minimum and 4096 allocation minimum (both in the specification's limits table);
shaderOutputViewportIndex and shaderOutputLayer as Vulkan 1.2 features.

## Navigation: five lessons unreachable by "next", now rebuilt from the syllabus

Found while auditing Lesson 24, whose "previous" link skipped Lesson 23. Every page's
links were then checked against the reading order: 18 were wrong. Lessons 23, 26, 28,
30 and 38 could not be reached by following "next"; Lessons 20 and 40 were dead ends;
maths days sat in inconsistent places (M5 between 25 and 26, M8 between 37 and 39).
The course had checked that links resolve, never that they lead to the right page.

`tools/navigation.py` now builds the reading order from the syllabus — each part's
lessons in sequence, maths day k closing week k — and rebuilds or checks every page's
links. Rewritten on 76 pages; proved by following "next" from Lesson 01 through all 106
pages, every "next" answered by the right "previous". It runs with every validation.

## Older lessons: fact audit and prose, lessons 21 to 26

8 one-liners replaced; 92 remain (counted per lesson).

Wrong, and corrected:
- **Lesson 26 contradicted itself**: it reported, correctly, that validation flags an
  unwritten descriptor (measured, VUID 08114), then said "Vulkan neither zeroes nor
  warns". It also said the result is "in practice black, or the previous frame's
  texture" — measured on the course's device, the dispatch crashed.
- **Lesson 24 said Part 3 generates mip chains with a compute shader** — no Part 3 lesson
  does; Lesson 64's depth pyramid is the real example, and the page now points there. It
  also sent readers to "Lesson 13 (bandwidth)"; bandwidth is Lesson 59.

Checked and right: 11 mip levels for 1920×1080; the 64 layout pairs; Lesson 22's
checkerboard geometry; Lesson 24's level 4 cancelling to rgb(128, 128, 0) and the 60/40
blend at 2.4; and Lesson 23's reported failure without the half-texel offset — re-measured,
pixel (30, 128) is exactly rgb(159, 96, 0) instead of rgb(104, 151, 0).

## Older lessons: fact audit and prose, lessons 27 to 32

11 one-liners replaced; 81 remain (counted per lesson).

Wrong, and corrected:
- **Lesson 32 said F0 is about 0.04 for "wood, plastic, skin, water".** F0 follows from
  the refractive index as ((n − 1)/(n + 1))²: 0.04 for glass and many plastics (n ≈ 1.5),
  0.028 for skin, 0.02 for water (n = 1.33). It called gold's F0 "near 0.9"; gold's is
  strongly coloured, so the page now says so rather than giving one number.
- **Lesson 31 said a 32-bit frame counter at 60 fps wraps in "about a year"** — 2³²
  frames is 829 days, about 2.3 years; corrected in three places. Its "shows up later"
  box pointed back to Lesson 30; it now points to Lesson 80, which depends on it.
- **Lesson 29's practice answer quoted rgb(255,255,247) against rgb(255,199,188)** for the
  highlight's shoulder — left from an earlier version of the lesson and contradicting the
  page's own figure. Re-rendered: rgb(255, 255, 255) against rgb(255, 220, 207), as the
  page states elsewhere. Its "140%" was a hypothetical written as a result; now plainly
  hypothetical.

Checked and right: Lesson 30's surface rules (maxImageCount 0 meaning no limit, the
0xFFFFFFFF extent sentinel, FIFO as the only guaranteed mode); Lesson 27's decode and
frame; Schlick's formula; Lesson 31's six tests and its N − slots rule.

## Older lessons: fact audit and prose, lessons 33 to 38

9 one-liners replaced; 72 remain (counted per lesson).

Wrong, and corrected — every figure below computed, not recalled:
- **Lesson 37 said depth reaches 90% of its range "by about five units"** (near 0.1,
  far 1000). It reaches 90% at about one unit, 98% by five. Its own check sat at 1.02
  units and read 230 of 255 — agreeing with the formula, not the text; the check's
  explanation said "about 5.6 units", now 1.
- **Lesson 37 said conventional float32 depth is "the worst of the four".** It is no
  better than 24-bit — identical steps beyond the first few units, 60 µm at 10 m and
  6 mm at 100 m — while reverse-Z float32 gives about 1 µm and 6 µm. Its z-fighting
  question now carries the numbers: a metre is ~17,000 steps of a 24-bit buffer at
  10 m, fewer than seven at 500 m. And the far end is 0.99912, one step of the 8-bit
  picture from 1 — not "pinned at 1 to within a float's ability".
- **Lesson 38 said blending sRGB-encoded values makes two half-white layers over black
  "brighter", 1.11, clipped** — mixing encoded and linear values. Done consistently, the
  encoded blend gives 0.75 encoded, only 0.52 in linear light: darker than the correct
  0.75 (shown as 0.88). Corrected in the approach and the answer.

Checked and right, by measurement: Lesson 33's shoulder without the normalisation
denominator (re-measured exactly rgb(255, 253, 243) against rgb(169, 122, 113)) and
Lesson 34's reflection sampled along the normal (exactly rgb(29, 27, 24) against
rgb(86, 104, 133)). Lesson 36's four descriptor-binding flags and the condition on
UPDATE_UNUSED_WHILE_PENDING; Lesson 35's seven tests.

## Older lessons: fact audit and prose, lessons 39 to 44

8 one-liners replaced; 64 remain (counted per lesson).

Wrong, and corrected — limits read from the specification's own tables:
- **Lessons 41 and 43, and a Lesson 41 test description, said 32 KB of shared memory is
  guaranteed.** Core Vulkan's Required Limits table: 16,384 bytes. 32 KB is the Roadmap
  2026 profile's requirement. (Reading the last matching row of the limits chapter first
  gave 32768 — the profile's table, not core; every row was then read with its heading.)
  Lesson 43's "8192 floats" is 4,096 under the guarantee.
- **Lesson 41 said the workgroup count limit is "often much smaller on z".** The minimum
  is 65535 on every axis. It said the specification guarantees only 128 invocations per
  group: true for Vulkan 1.0 to 1.3; Vulkan 1.4 raised it to 256.
- **Lesson 39 said blending encoded values "brightens here and darkens elsewhere"**, and
  repeated Lesson 38's 1.11. The sRGB curve is concave (its slope falls from 12.92 to
  12.70 at the knee), so the encoded blend can never be brighter — confirmed on a million
  random blends: never brighter, up to 72 of 255 codes darker. Lesson 38 carried the same
  sentence; both now say it always errs darker, and why.
- **Lesson 39's checks said pixel 1 of its ramp is on the curve's straight segment.** The
  segment ends a third of the way into pixel 0; pixel 1 is on the power curve. The values
  (18 against the 2.2 shortcut's 25) were right; the explanations now say why.
- **Lesson 40 repeated "dozens of pipelines per material" and "two thousand, which Part 4
  reaches easily"**; now Lesson 76's measured 81, and 2,048 as the count for eleven
  on/off features.
- **Lesson 44's heading "Halving, four times over"** over a diagram of three halvings.

Checked and right: Lesson 42's dispatch arithmetic; Lesson 43's bank conflicts and its
18×18 tile (324 entries, 68 second loads); Lesson 44's step counts.

## Older lessons: fact audit and prose, lessons 45 to 50

14 one-liners replaced; 50 remain (counted per lesson).

Wrong, and corrected:
- **Lesson 49 said a wave-level bitonic sort of 32 values takes log²(32) = 25 steps.**
  It is log₂n·(log₂n + 1)/2 = 15 — counted on a real bitonic network, checked to sort
  200 random inputs. The same passage, and a table row, said bitonic sorting is "the
  basis of GPU radix sort"; radix sort works by counting digits, not comparing, and the
  attribution is removed rather than replaced with another unsourced one.
- **Lesson 47 said subgroupBallot returns a uvec4 "precisely so it can hold 64 lanes".**
  A uvec4 is 128 bits — room for subgroups wider than 64. Its subgroup widths for
  "some mobile parts" (8 or 16) were unsourced; the page now lists what is known — NVIDIA
  32, GCN 64, RDNA 32 or 64, the course's device 8 — and says mobile varies further.
- **Lesson 45 cited "Lesson 45's timeline semaphores" from inside Lesson 45**, and no
  lesson teaches them; the sentence now says what they are (core since Vulkan 1.2).
- Lesson 46: "an 16-core machine".

Checked and right: Lesson 45's end-of-part milestone (it is real — the optional project
described at the top of frg/app/main.cpp) and its 12 tests; Lesson 46's pool counts;
Lesson 48's cluster and scan arithmetic; Lesson 49's survivor counts (3, 11 and 22);
Lesson 50's 28 pairs and FrameGraph's 2017 origin.

## Older lessons: fact audit and prose, lessons 51 to 56

15 one-liners replaced; 35 remain (counted per lesson).

Wrong, and corrected — every probability computed with M3's own formula:
- **Lesson 54 said a 1-in-50 race is missed "about two times in a million" across 200
  trials** — in its prose, its practice answer and its diagram. 0.98²⁰⁰ = 1.8%, about two
  in a hundred; missing it becomes negligible only near 2,000 trials. Its harder answer
  expected a detector to report clean at 5,000 trials and dirty at 7,000 for a 1-in-1000
  race — at 5,000 it is missed only 0.7% of the time, so single runs cannot show a
  threshold; the answer now says how to see the curve (about half the runs dirty at 693).
- **Lesson 53 said the round count where detection reaches 50% "is the per-round failure
  probability".** It gives it: p ≈ 0.69 / N, from 1 − (1 − p)ᴺ = ½.
- **Lesson 56 said loading mip 0 instead of mip 4 wastes "fifteen sixteenths" of the
  bytes** (twice). Mip 0 holds 256 times the texels of mip 4: 255 of every 256 bytes.
- **Lesson 55's "a gigabyte and a half"** for a 16k RGBA8 image with mips — 1.43 GB, and
  its own harder answer said 1.4.

Checked and right: Lesson 52's chain arithmetic (3/64 → 12, 5/64 → 20); GLSL's barrier()
covering shared memory; Lesson 53's once-every-3.3-seconds; Lesson 54's 82% and 6,904;
Lesson 55's page and tile sizes and nine tests; Lesson 56's mip 4, twelve levels and
eight tests.

## Older lessons: fact audit and prose, lessons 57 to 62

12 one-liners replaced; 23 remain (counted per lesson).

Wrong, and corrected:
- **Lesson 60 said "some mobile parts report 32 or 36 valid bits and wrap in seconds".**
  At a 1 ns period, 32 bits wraps every 4.3 seconds but 36 bits about once a minute
  (68.7 s) — as the lesson itself says elsewhere. The mobile attribution was unsourced;
  the page now gives the wrap times, which are arithmetic.
- **Lesson 59 put ridge points "between 10 and 80 FLOPs per byte"** — the RTX 4090's
  published figures (82.6 TFLOPS, 1,008 GB/s) put it at 82; now "10 to about 100",
  with that example. "Packing the row to 32 bytes makes the loop six times faster"
  now says what is known: 6.25 times less data, so up to that much faster when
  memory-bound.
- **Lesson 61 asserted the answer to a measuring exercise** ("one or two orders of
  magnitude"). It now says what to expect, to measure it, and points to Lesson 82's
  real count: 48,000 commands against 11 at 12,000 objects.

Checked and right: Lesson 57's alignment and truncation hazards; Lesson 58's
255-of-256 and 75% bias saving, consistent with the corrected Lesson 56; Lesson 59's
ridge of 40 and 62.5%; Lesson 60's nine tests; Lesson 61's 16- and 20-byte commands and
twelve tests; Lesson 62's instance ranges.

## Older lessons: fact audit and prose, lessons 63 to 68

14 one-liners replaced; 9 remain (counted per lesson). No factual errors found —
the first set of six so far. These lessons were written with measurement built in, and
every figure checked held:
Lesson 64's odd-size pyramid (30 → 15 → 7, dropping texel 14); Lesson 65's corruption
signatures (0x3F800000 = 1,065,353,216; the integer 3 as a float, 4.2e-45), its 368 / 96
= 3 records, 9.6 MB against 1.6 MB, and std140's fourfold float[8]; Lesson 66's opcode 331
and mode 38, 36,864 bytes against 32,768, and 131,070 against 65,536 groups; the device's
own maxTaskPayloadSize (16,384) and maxMeshOutputMemorySize (32,768), read with
vulkaninfo; Lesson 68's sin 150° = 0.5; test counts 10, 14 and 13.

## Older lessons: fact audit and prose, lessons 69 to 72 — the pass is complete

The last 9 one-liners replaced; none remain anywhere in the course, and
`tools/check_prose.py` now fails validation if one reappears. No factual errors in these
four: Lesson 69's duplication (8,582 / 4,225 = 2.03), fills (48.9%, 71.8%, 9.7%) and the
merged cubes' 25.8% (64 vertices hold 16 faces, 32 triangles); Lesson 71's 64 and its 253
black pixels; Lesson 72's seven bits for 124 triangles; test counts 6, 12 and 12.

**The whole pass, lessons 2 to 72 and maths days M1 to M12**: every checkable claim
recomputed, measured on the course's device, or checked against the specification's own
text and tables; all 131 one-line summaries replaced. Errors were found in most of the
early lessons and in none of the Part 4 lessons checked in the last two sets, which were
written under the rule that every number is measured or derived. The corrections are
listed set by set above. Along the way the audit also rebuilt the course's navigation
(five lessons had been unreachable by "next") and every diagram's layout, and both are now
guarded by tools that run with every validation.

## Lesson 91: ray generation and miss shaders

A perspective camera made by the ray generation shader, a sky miss shader coloured by ray
direction, and a closest-hit shader tracing a shadow ray with its own miss shader —
four stages, four groups, two miss records in the binding table, recursion depth 2.
Traced on the course's device. Four one-line mistakes, each measured, none reported by
validation: rays through pixel corners (3,021 of 4,096 pixels changed); launch y not
flipped (4,090: upside down); the shadow ray sent to miss index 0 (all 276 arrow pixels
dimmed to 57–66% — the sky shader wrote a colour into a one-float payload, which took the
sky's red component, 0.34 to 0.47); a shadow ray starting at distance 0 (no change here,
and taught as a rule for that reason).

The spec's five checks were proved both ways: the correct render passes all of them, and
each visible mistake fails exactly the check aimed at it. RunApps proved both ways too:
all five stages pass for the correct build; a ray generation shader that never traces
fails the method check; an upside-down image fails both sky checks. In the verifier:
78 of 78 checks pass.

## Lesson 92: closest-hit and any-hit shaders

A hit group of two: a closest-hit shader colouring each point by its barycentric weights
(vertex 0 red, 1 green, 2 blue) and an any-hit shader cutting stripes with
ignoreIntersectionEXT. Traced on the course's device: 276 arrow pixels uncut, 123 kept,
153 cut, every cut pixel showing exactly the sky's colour (the sky's formula, computed
per pixel, matched the rest of the image).

Measured, none reported by validation: the primary ray flagged opaque, the geometry left
opaque — TriangleMeshDesc's default, which every earlier lesson relied on — and
terminateRayEXT for the cut each produced the identical uncut picture, the same 153 pixels
wrong; the barycentric weights on the wrong vertices changed exactly the 123 kept pixels.

The checker gained OpIgnoreIntersectionKHR (4448) and OpTerminateRayKHR (4449), confirmed
against the SPIR-V grammar (69 opcodes checked, none wrong). The spec proved both ways;
RunApps with the any-hit shader as the stage under test for the first time: all five
stages pass correct, terminateRayEXT fails both method checks, opaque geometry fails the
stripe check. In the verifier: 80 of 80.

## Lesson 93: intersection shaders

Three exact spheres: a BLAS of three VkAabbPositionsKHR boxes (the engine's triangle
description does not cover boxes, so the executor builds this geometry directly), an
intersection shader solving the ray-sphere quadratic in object space and reporting the
nearer root with the normal as a hit attribute, and a procedural hit group. Traced on the
course's device: 672 sphere pixels.

Measured, none reported by validation: the far root kept every silhouette and lit the
spheres from behind (550 pixels changed, mean brightness 0.266 to 0.142); the hit attribute
never written left every sphere at exactly its base colour times the 0.25 ambient — the
unwritten normal read as zero on this device, undefined behaviour; boxes at 60% of the radius
clipped the spheres to 414 pixels; a triangles hit group on box geometry drew nothing. The
far root and the unwritten normal changed the same number of pixels but not the same pixels
(they agree on 3,915 of 4,096) — checked, not assumed from the count.

The checker gained OpReportIntersectionKHR (5334), confirmed against the grammar (70 checked,
none wrong). Spec and RunApps both proved both ways, with an intersection shader as the stage
under test for the first time. In the verifier: 82 of 82.

## Correction: the measuring tool missed validation messages (Lessons 85 to 94)

Found while measuring Lesson 94: the layer printed three VUIDs, and the executor's own
counter printed "validation errors 0" beside them. Every executor since Lesson 85 passed
its debug messenger only through VkInstanceCreateInfo's pNext — which covers instance
creation and destruction alone — so for everything after, the layer printed through its
default output and the counter never moved. Every executor now creates a persistent
messenger; every variant of Lessons 85 to 94 was re-run, with the counter and the
layer's printed VUIDs compared: they now agree in every case.

What the re-run changed:
- **Lesson 87**: refitting without ALLOW_UPDATE — reported, VUID 03667 (was "no error").
- **Lesson 89**: structures packed end to end — reported, VUID 03734, twice (was "no error").
- **Lesson 90**: zeroed groups — reported, VUIDs 03475, 03477, 03479; the miss stage under
  the ray generation flag — explained by the layer, VUID 00707 (both were "said nothing").
  Its theme, "forbidden, unreported, and working here", did not survive: the pictures were
  right, and the layer did object. The pages now teach that instead — the device would not
  have told you; the layer did.

What it confirmed: Lesson 85's copied transform, Lesson 86's variants, Lesson 87's two
skipped updates, Lesson 88's counting variants, Lesson 89's shared scratch (the driver
crashed with no message first), and every variant of Lessons 91, 92 and 93 — all silent.

## Lesson 94: the shader binding table

Engine header 47, frg/ShaderBindingTable.hpp — PlanSbt, ValidateSbt, HitRecordIndex,
FillSbt — its rules read from the specification's valid usage for vkCmdTraceRaysKHR
(04023; 03682/85/89/93; 03686/90/94; maxShaderGroupStride) and its record formula from the
specification's text. 12 tests, 421 in all, plain and under sanitizers; 8 of 8 wrong
implementations caught — after one test was found passing for the wrong reason (its bad
raygen size also overlapped the next region, so removing the rule it names changed
nothing) and was rewritten to isolate the rule. A test description's arithmetic was also
wrong ("end at 96"; 128) and was fixed before shipping.

Measured, with the corrected counter: every instance at record offset 0 — all arrows red,
silent; hit stride double the table's — the green arrow blue and the blue one gone to the
sky, its record past the 96 bytes written (VUID 04631); ray generation size unequal to its
stride (04023) and the table 16 bytes off its base alignment (03682, 03685, 03689) — the
picture exactly right, reported only by the layer. Spec and RunApps proved both ways. In the
verifier: 84 of 84.

## The course as a tool: OpenCourse, automatic progress, the Hub, Ctrl+K, VS Code

**OpenCourse** (`.bat` and `.sh`) serves the course on localhost only, through a small C++
helper, `tools/course/frgcourse` — one source for both platforms, built with CMake on first
use like shadertool — and opens the browser where you left off. Paths outside the course
folder are refused (tested, plain and percent-encoded).

**Progress records itself.** The test runner (per lesson, including `upto` runs), `shadertool
--check`, and `RunApps` (both platforms) each write one result file per check per lesson to
`progress/results/` — pass or fail, each failing check with expected against actual and its
file and line, and a snapshot of your code. A regression keeps the first-passed date, which is
what turns a lesson red instead of back to normal. Every path was tested passing then failing.

**One status rule** (`assets/status.js`, 15 unit tests) drives a panel on every lesson page
(green; red with its errors, VS Code links and the rerun command; or Mark complete), the Ctrl+K
tree, the map's ticks and **HUB.html** — every lesson's state and your code. Pages update live.
Theme: light by default, one choice for the whole site. **Ctrl+K** also searches every page
(the index is generated, `tools/make_site_index.py`, and loaded only when you search).

**VS Code**: `.vscode/` with tasks — Ctrl+Shift+B runs `frgcourse check <file>`, which works out
the lesson from the file you are editing and runs the right tool, then lists each failure as
`file:line: error:` for the Problems panel — settings, and recommended extensions.

**Linux as an equal**: `CheckSetup.sh` (proves each tool works: compiles, links, runs),
`VerifyLinux.sh` (the same fifteen steps as VerifyWindows.bat, now extended to fifteen),
`docs/LINUX-SETUP.md`; `tools/check_scripts.py` fails validation if any script lacks its
partner (11 pairs; FindCompiler.bat Windows-only by design).

Verified here: the whole Linux path, and the interface end to end (16 of 16, with records from
the real tools in a scratch folder). Found and fixed on the way: a verification run recorded
into real progress (recording is now off in every verifier); the server ignored
FRG_PROGRESS_DIR; a broken `if` in RunApps.sh (caught by bash -n); three lessons' titles lacked
their numbers; three old shadertool warnings — it now builds with none. Not verifiable here:
the Windows scripts, OpenCourse.bat and the helper built with MSVC — VerifyWindows.bat's new
steps 13 to 15 cover them.

## CheckSetup.bat crashed partway through (reported on Windows)

Not reproducible here, so fixed by reasoning, and hardened where the reasoning was not
certain. The likely cause: FindCompiler.bat ran Visual Studio's vcvars64.bat in the same
cmd session with its output redirected to a log. A syntax error inside vcvars — a known
failure when PATH holds quotes or parentheses — ends every batch file in the chain, and the
redirect hid the message: the check stopped after "setting up the Visual Studio
environment..." with no explanation. vcvars now runs in a child cmd and its environment is
copied back, so only the child can die, and on failure its log is printed. A certain
weakness fixed at the same time: vswhere was run through for /f, whose cmd /c quote handling
can strip the quotes from a path containing "(x86)"; it now writes to a file read with set /p.
CheckSetup.bat now waits for a key when double-clicked (not in VS Code, not when called).
RunTests.bat and build.bat call FindCompiler.bat, so they gain the same protection.

**Second report, and a fault in that fix.** The first fix ran vcvars as
`cmd /d /c ""<vcvars>" >log 2>&1 && set" >env.txt` — nested quotes around a path holding
"(x86)". On the learner's machine vcvars succeeded (its log ends "Environment initialized
for: 'x64'") but env.txt was never created, and the message then wrongly blamed the install.
Now the child runs a two-line helper written to TEMP — `@call "<vcvars>" >log 2>&1`, then
`@set >env.txt` — so nothing is quoted inside anything, and the environment is saved
whatever vcvars returns. If it still cannot be read back, the message says the course's
script is at fault and prints the helper and the log.

Writing that fix, a search for `:vcvars_child` matched inside `goto :vcvars_child` first,
and the replacement deleted the label and the whole :run_vcvarsall block — caught by
checking that every goto has its label, before it shipped. A duplicated :vcvars_failed
label was also found that way, after a check with a mis-escaped pattern had reported it
wrongly. tools/check_scripts.py now checks every batch file's labels on every validation:
each defined once, and every goto and call :label has its target.

## The Ctrl+K tree closed the branches you opened (reported)

Opening Part 2 while on a Part 1 lesson, it snapped shut within seconds. The page polls the
server every 3 s and re-rendered on any change — and the session, saved as you scroll, is
part of the same response, so something always "changed", and each re-render rebuilt the
tree with only the current part open. Now: only results and ticks count as a change; a
status change updates the tree's dots in place, never rebuilding it; and the branches you
open or close are remembered, across reopening the drawer and across pages. The Hub had the
same pattern — an arriving result closed any code viewer you had open — and keeps them open
now. Reproduced and proved fixed in 9 checks, now part of the maintainer's interface check
(40 checks in all).

## Hub filter, Engine titles, numbered top lines (requested)

The Hub had no page shell, so it sat against the left edge; it now has the shell and a
sidebar of parts, and renders aligned with every lesson (checked by rendering both). It gained
a filter — All, Engine, Shader, Maths, with counts (110, 39, 57, 16; the two engine-and-shader
lessons under both) — remembered between visits. Every engine lesson's heading and tab now
read "Engine: …"; every lesson's top line begins "Lesson NN · Part N · Week N · Session N" and
every maths day's "MK · Part N · Week N · Maths day"; twelve Part 1 lessons whose eyebrow named
no type now say Shader, and their tabs match the rest. tools/check_prose.py enforces all of it,
and on its first run found fourteen more pages in older formats, rebuilt from the syllabus.

## Harder problems: press and hold, a hint, then the answer (in progress)

Harder problems were never meant to be tested by RunTests (the bonus suite covers 7 of them);
their answers are the validation, so the answers are being rewritten to be checkable: Code
and Debug problems get pseudocode using the course's real names, why it works, and "check
yourself" with the expected result; Judgement and Design problems get the factors, with numbers,
and what would change the answer. Each gets a hint first.

Answers now open only when held (0.8 s): a click or a short press does nothing, so they cannot
be opened by accident. Rewritten problems open in two holds — the hint, then the full answer;
the rest, and "Check yourself" answers, in one. Mouse, touch and keyboard; the box becomes a
plain container so no browser draws a label; with no script the answers still open by click.
13 checks, in the maintainer's interface check.

Lesson 31 is the first rewritten, and it shows why: H1's answer never gave the answer (frame 2),
H2's was partly wrong (a third slot does not help a steadily GPU-bound frame; it absorbs spikes),
and H3 gained the latency figures. The count of rewritten answers is reported by
tools/check_prose.py on every validation.

Lessons 01, 05, 06 and 10 (17 of 333 with 31). Every figure measured or run, not recalled:
UniqueHandle is 16 bytes with a plain deleter, 8 with [[no_unique_address]] (GCC; MSVC ignores
the standard attribute and needs [[msvc::no_unique_address]]); PlanExtensions made 6 allocations
for this machine's 24 real instance extensions; the device table's four expected picks were run
through the reference SelectBestDevice; `Result<Buffer>` is 48 bytes and costs ~0.3 ns a call more
than bool + out-parameter when not inlined, nothing when inlined; Lesson 05's property-test
invariants were run against the reference, 1000 of 1000. Corrected: Lesson 01 H3 claimed
std::remove self-moves (it never does; std::swap(x, x), and so std::shuffle, does); Lesson 05 H1's
third invariant was a tautology (Ok() is defined as missingRequired.empty()).

Lessons 11, 15, 16, 20 and 21 (35 of 333). Measured: the FreeList stress test ends whole on 100
of 100 seeds; with the left-hand merge removed, 0 of 100 — after freeing everything, up to 358
pieces, the largest 1 MB, and LargestFree collapses to 1 MB within 3,000 operations (the old
answer called this a slow drift); ChooseUploadPath's 25 boundary cases follow offset + count <=
size, 10 accepted; 10,000 fuzzed SPIR-V mutants through the reference parser under ASan and UBSan
— 5,730 parsed, 4,270 errors, no crash; spec-constant opcodes and SpecId from the grammar; a
vector's data pointer moves at the second add (the old answer said the fourth); the reference
barrier masks reject exactly the 8 transitions to UNDEFINED. Corrected: Lesson 20 H2 listed a
zero-size viewport as a silent cause (validation reports it) and missed the commonest one —
front face against culling; Lesson 16 H3 blamed precision qualifiers; Lesson 21 H3 said transfer
queues exist on no integrated GPU; Lesson 11 H4 missed that the worst waste is allocations just
over half a block (49.8%).

Lessons 25, 26, 30 and 35 (47 of 333). Computed with the reference: 500 material sets need 2,000
image samplers and 500 uniform buffers, and an array of 4 makes it 3,500 (+1,500, not x4); five
fictional surfaces through the four swapchain choices, including the silent fall-back to UNORM
when no sRGB format exists. Measured on the course's device: 500 materials, per-frame binding
0.037 ms per material against 0.034 ms bindless — the old answer predicted per-material binding
would "dominate CPU time"; at this scale it does not, and the answer now says what bindless is
really for. From the specification: at least 500,000 update-after-bind sampled images where
descriptor indexing is supported. Corrected: Lesson 30 H2's explanation of the stretch had the
platforms confused (the real cause: VK_ERROR_OUT_OF_DATE_KHR is not guaranteed on resize).

Lessons 36 and 40 (53 of 333). Run with the reference: 10,000 random bindless updates over
50,000 slots (8,998 distinct) group into 7,345 writes — the old answer said "close to ten
thousand"; the prediction distinct x (1 - density) gives 7,379 — against 2,341 clustered and 1
dense. Measured on the course's device with Mesa's disk cache disabled: 20 pipelines, empty cache
8.6 ms, warm 8.6 ms, and the cache data is 32 bytes — only the header; this driver keeps no code in
the application's cache (the old answer promised "ten to one or more"). From the specification:
descriptorIndexing means the minimum set is supported, and enabling it does not enable them — so
Lesson 36 H2's likeliest cause is a sub-feature supported but not enabled, not one missing. Caught
before shipping: two function names in Lesson 40's code were not the course's API.

Lessons 41 and 45 (59 of 333). **A bug in the course's own reference, found by a harder problem.**
Lesson 41 H1's property test, run against the reference, passed a thousand random sizes — and the
edge case returned 0 groups for 4,294,967,295 items at 64: DispatchFor used (p + l - 1) / l,
which wraps in 32 bits. The reference now divides first; Lesson 41 gained a test ("Rounding up
does not overflow near the top of the range", 10 tests, 422 in all) that the naive formula fails;
the page's "all 9 pass" is now "all 10". Queue families run through the reference: a compute-only
card gives no graphics family, and a device listing transfer first finds graphics at 1.

Lessons 46 and 50 (66 of 333). Checked over every shape 1x1 to 16x4: striding by the wrong
dimension collides on 3 of 64 shapes, none square (the old answer said square shapes are where a
layout bug collides — the opposite; square and threads >= frames shapes hide it). A twelve-pass
deferred frame at 1920x1080: 114.9 MB separately, 73.3 MB peak, 1.57 to 1 — not the "large factor"
promised; moving the shadow pass leaves the peak unchanged, because the peak is Lighting's own
working set. Added: RELEASE_RESOURCES answers "reset keeps the peak forever" (CommandPool::Reset(true));
a shared VkQueue as a third cause of the 16-core corruption.

Lessons 51, 55, 56, 60, 61, 65, 66 and 68 (98 of 333). Measured or computed: a 16k texture with
mips is 1,365 MiB against 640 KiB resident — 2,185 to 1, and still 137 to 1 at 4k (the old answer
said "a few megabytes" and that the ratio collapses; what collapses is the absolute saving);
local memory against PCIe is 32x (4.0) or 16x (5.0), not "fifty"; the device's timestamps have 64
bits at 1 ns — 585 years to wrap. Simulated streaming: evicting 20% extra made a swaying camera
worse (11% more evictions, 12% more reloads; 22% fewer eviction frames) and changed nothing for a
forward camera — the old "10 to 25 per cent" was unsourced. Mesh limits on the device: the
primitive count binds at 128, before memory (341) — the old answer said memory binds first.
Meshlet cones on a UV sphere: index order 45.1° and 18.1% culled; two normal sorts no better
(43.5°/17.2%, 51.7°/15.4%) — on a sphere normal and position coincide; a 90° fold is culled from
14.7% of views, not "never" (the old answer), and a 140° fold from 3.1%.

Lessons 69 to 94: **all 141 engine harder problems rewritten.** Run with the reference: adding
"wind" gives 288 valid keys and 108 distinct pipelines, as the old answer said. Constructed:
best-fit uses 40 MB where first-fit needs 72 MB for the same frame. Corrected: Lesson 90 H3 still
said zeroed groups are tolerated "as the course's did" — the validation layer reports them.
Every function named in an answer was checked against the headers; eleven were not the course's
API (PlanFrame and ValidateFrame's real parameters, TakeUploads' maxGap, ValidateAsPlan's
batched flag, Validate's recursion depth, and helpers now marked as yours to write) and were
corrected before shipping.

Shader lessons 02 to 22 (39 problems; 180 of 333). Checked: glslang compiles an if to
OpBranchConditional, and mix, step and the ternary to no branch. Corrected: Lesson 03 H2 said
pow is undefined for x <= 0 and pow(0.0, 2.0) may be NaN — the specification makes it undefined for
x < 0 (and x = 0 with y <= 0), so the real hazard is a negative base; Lesson 09 H1 credited
half-Lambert to Half-Life 2 — Valve introduced it for the original Half-Life; Lesson 17 H1 said a
viewport array shares vertex work — only a geometry shader does; instancing runs the vertex
shader per face; Lesson 18 H2 said to contribute identity values from inactive lanes — inactive
lanes run nothing; they must stay active through the reduction; Lesson 19 H2 said spills look
like texture fetches; Lesson 22 H1's account of mip bleeding (a border protects only up to mip 1).
Lesson 13's staircase now has GCN's real steps.

Shader lessons 23 to 42 (36 problems; 216 of 333). Computed: Schlick against exact Fresnel for
water, glass, diamond, aluminium and gold — within 0.02 below 60 degrees for all, worst near 84
degrees for dielectrics and metals alike, largest for aluminium (0.092), smallest for gold (0.007):
"diverges for metals" was half right; Blinn-Phong's directional albedo with diffuse 0.8 and
specular 1 is 3.66 unnormalised at exponent 1, and 1.82 even with the (n+8)/8pi normalisation — the
"above 100%" the old answer promised now has its number; GGX's half-width at half maximum is 0.1
degrees at roughness 0.05 and 14 to 21 degrees at 0.6 to 0.7. Corrected: Lesson 34 H2 blamed a
REPEAT sampler for a cube-map seam — Vulkan filters cube maps seamlessly by default; the causes are
per-face prefiltering, or faces bound as a plain 2D array.

Shader lessons 43 to 59 (44 problems; 260 of 333). Run: the bitonic loop given in Lesson 49's
answer, simulated exactly, takes 15 steps and sorts 10,000 of 10,000 random inputs. Modelled: 400
objects' textures, full against mip-selected — 247 to 1 with distances spread evenly and 23 to 1
with many close, the nearest 10% holding 91% and 57% of the bytes (the old answer said "ten to
fifty"). Caught in my own new code before shipping: Lesson 44's hybrid reduction had the first
wave read one per-wave sum per lane, which drops sums when subgroups are 8 wide — it now loops.

Shader lessons 62 to 93 (73 problems): **all 333 harder problems now open in two holds — a hint,
then a full answer** with pseudocode for Code and Debug problems and the factors, with numbers,
for Judgement and Design. tools/check_prose.py now fails validation if any harder problem lacks
the format. Corrected in this last set: Lesson 74 H1 said the added G-buffer targets cost 12 bytes
per fragment — an RGBA8 and an RG16F target are 8.

Across the whole rewrite: every figure in an answer was computed, run against the course's
reference, measured on the course's device, or taken from the specification; every function
named was checked against the headers. The rewrite found one bug in the course's own reference
(DispatchFor's overflow, now fixed and tested) and corrected several dozen old answers — listed
lesson by lesson above.

## The first VerifyWindows report (25 September 2026)

What worked on Windows, first time: CheckSetup found Build Tools 2022 and cl; RunTests built
with cl and listed what is not implemented; the course helper built with MSVC; its server
answered; recording wrote a result; every message for a bad argument was clear.

What it found — the most serious bug the course has had:
- **RunTests (both platforms) listed its lessons and test files by hand, and the list stopped at
  lesson 71.** Lessons 75, 76, 80, 82, 85, 89, 90 and 94 — eight engine lessons — had tests on disk
  that RunTests never compiled or ran, so they could never pass or tick themselves. The course's own
  verification built the tests through its own file list, not through RunTests, which is why it was
  never seen. Both scripts now discover lessons from the test files present.
- **Including them exposed a second bug:** Lesson 85's tests used static_assert on AlignUp, a
  constexpr function the learner writes — so until lesson 85 was done, no lesson's tests could
  compile. Now a run-time check (the header's constexpr declaration already guarantees the rest).
- **tools/check_learner_build.sh** now builds the tests exactly as a learner on day one does — the
  course's headers, an empty frg/src — and fails validation unless the build reaches "Not
  implemented yet" and RunTests lists every lesson with a test file. It would have caught both.

Smaller: CheckSetup.bat exited 1 after succeeding (its last line's find decided the code);
FindCompiler.bat was silent when cl was already set up (it now names it); `operator<=>` printed
as `operator(` — a template-argument cleanup pattern also matched `<=>`; the no-tests message
called any unknown number a shader lesson (lesson 99 is not written yet; lesson 42 is an app
lesson) and, on Linux, suggested shadertool.bat. VerifyWindows claimed to cover shadertool and
never ran it, tested the server program rather than OpenCourse.bat, and snapshotted the whole
start page into the report; both verify scripts now have a sixteenth step running shadertool on
lesson 02, start the server through OpenCourse itself, and record a tiny file.

## Maths day M24: error analysis — Part 6 complete

Four parts: MSE = bias² + variance, with a box filter on a noisy step whose least error is at 13 taps (0.0372 exact; the first simulation
gave 0.0362 because it padded with noise-free values — the formula assumes every tap is noisy; padded with noise, 0.0372 ± 0.0001);
convergence and the error floor that bias sets; floating point — unit roundoff, γₙ, and Lesson 124's fp16 error recomputed on its own data
(1.665e-3, the GPU's figure; 1.7e-3 of Σ|terms| against a bound of 7.9e-3), and 8-bit rounding, random when values are spread, a fixed
bias when they are few (Lesson 121); tolerances from standard errors (Lesson 117's 0.38%; Lesson 125's 0.0013%). The chart's curves are
computed in the generator from the exact formulas; its axis clips the one-tap point (0.25 at 0.10), and the caption now says so.

## Lesson 125: the capstone — and Chapter 4 complete

Part 6's path tracer in one frame: Lesson 118's camera on Lesson 117's scene; RIS direct light with one shadow ray at every vertex;
cosine bounces carrying the albedo; roulette after the second bounce; 8 frames with variance; three à-trous passes by depth, normal and
variance. Four panels, including a reference converged at 2,048 paths. **Three checks, because no formula gives the multi-bounce answer**:
direct light alone converged against the CPU's exact values (−0.05%, rms 0.0077 — the noise of 256 paths and nothing more); references
with and without roulette (+0.00%); panels against the reference (0.124, 0.046, 0.0080). **The reference was first too noisy**: at 64 paths
its own noise (~0.016) was twice the denoised error, so the first comparison measured the reference; 2,048 paths now. The denoiser's honest
cost: the soft shadow beside the box 0.0939 against 0.0781 — 20% bright. **One mistake survived a tolerance set by feel**: roulette without
dividing by survival moved the mean −0.13%, inside 0.2%, while the references agree to ~0.003% by noise alone; tolerance now 0.03% (check
1's 0.2%, its noise ~0.034%). The verifier reads the program's report through check125.py (147 checks). Hints rewritten from measurements
(normals-up leaves the box's top unchanged and brightens the image; a missing albedo doubles the shadow). The page was first not written —
a diagram label 1 px too wide stopped the generator, as in Lesson 116 — and its eyebrow said "Capstone" (now Shader). **Chapter 4 complete**:
chapter-6-4 review; reading order 191. Remaining in Part 6: maths day M24.

## Lesson 124: cooperative matrices — the portable path verified, the cooperative path waiting

A convolution as a matrix product: A 8,192 × 16 fp16 (4 × 4 neighbourhoods), B 16 × 16 fp16 (blur, gradients, sharpen, and twelve columns
that each pick one value — a layout test needing exact equality), C fp32. `portable.comp` one element per invocation; `coopmat.comp` one 16 × 16
tile per subgroup. **Lavapipe has no cooperative matrices** (see OPEN above); the user chose two paths, the cooperative one verified on Windows.
Opcodes read from the installed SPIR-V header (type 4456, load 4457, store 4458, multiply-add 4459); the SPIR-V's capabilities read to set the
features (Float16, StorageBuffer16BitAccess, VulkanMemoryModel, CooperativeMatrixKHR). A standalone checker (raw Vulkan, no engine, for
Windows): portable path largest difference 2.4e-7, 0 of 98,304 layout values wrong. **The checker's first validation hookup was broken twice**:
it destroyed the device with live objects, and its error count used only the instance-creation messenger, so it printed "0" above a screen of
errors — fixed with a real messenger, full teardown, and the count printed after teardown; a planted leak then counted 2 and failed. Reading
missing SPIR-V gives exit 2 (the first test of that ran in a folder that had a stray .spv and proved nothing; rerun in an empty one). Portable
mistakes: B transposed and A misaligned fail the checker and the spec; **an fp16 accumulator fails the checker (1.7e-3) and passes the image
spec** — the picture cannot see it; the README makes the numeric check part of the assignment. shadertool gained the three opcodes.

## Lesson 123: the spatiotemporal filter

SVGF's essentials on Lesson 117's scene: 8 frames of one noisy estimate, a running mean and mean square (alpha = max(1/(n+1), 0.2)),
variance E[x²] − E[x]² prefiltered 3 × 3, à-trous passes guided by depth and by exp(−|Δc| / (4 √var)), the variance carried through each
pass as Σw²var/(Σw)². Still camera (reprojection is the identity) and no filtered-history feedback — both stated on the page. Error per pixel:
temporal 0.0438, + 3 by depth 0.0101, + 3 by variance 0.0077, + 5 by variance 0.0105; shadow window (exact 0.1459) 0.1496, 0.1584, 0.1501,
0.1550 — variance keeps the shadow depth blurred; five passes still lose to three. **The first spec was too loose**: two mistakes (guide
off, variance not propagated) were caught only by 0.002 in band C, and σ by the variance instead of its root was missed (C spread 0.0803
under 0.081). Band D shows the first two plainly (shadow 0.21), so it gained a shadow check; C's spread was tightened to 0.078 and D's
checked (good 0.0749 and 0.0728; the RNG is identical on every GPU): 5 of 5 caught, each by two or more checks. Hints from measurements
(the guide off reads 0.155 in C, not 0.158; a missing square makes the variance ~0, the same symptom as too strict a guide). The page's chart
embeds one measured row of the render across the shadow's edge; its legend first overlapped the lines and was moved below the axis.
Verifier 142 of 142; interface 66 of 66.

## Lesson 122: the denoiser pass

**Engine**: frg/Denoiser.hpp — ATrousStepWidth, ATrousWeight (B3 spline), DepthWeight (SVGF's gradient-scaled test, floored at 1e-4),
NormalWeight (max(0, n·n')^σ), ATrousIteration (CPU reference; taps outside skipped, divided by the weights used), PlanDenoiser (42 bytes
a pixel; 87,091,200 at 1080p). One pass's variance on independent noise derived and tested: 0.2734² = 0.0748. 8 tests; 10 of 10 mutations
caught. Engine 662 tests; lesson order 50 lessons, 535 functions, 0 faults.
**App**: Lesson 117's scene, one noisy RIS estimate a pixel, then à-trous passes on the GPU in one storage buffer; none, 5 blur, 5 guided,
2 guided. The GPU's filter equals the engine's ATrousIteration in every pixel (worst 0). Error per pixel 0.119, 0.069, 0.026, 0.017; near
the box's edge 0.143, 0.125, 0.039, 0.024; the box's top inside its edge (exact 0.416) 0.418, 0.291, 0.414, 0.420. The output first read the
wrong ping-pong image (five passes end in pong); fixed by passing the pass count. **Two guided passes beat five** — depth stops the blur at
the box, not at the floor's shadows — and **the full curve, measured for the page, puts the best at three** (0.034, 0.017, 0.0125, 0.017,
0.026 for 1 to 5): an answer that implied two was corrected. Hints set from measurements (no renormalisation is dark everywhere, not at the
band's edge; band D unguided is 0.389, barely short — band C's checks are the clear sign; the wrong output image shows as band B's spread
0.039). Verifier 140 of 140; interface 66 of 66.

## Lesson 121: ReSTIR for indirect light — Chapter 4 begins

A floor under a ceiling panel at 0.3 with known leaving radiance (0.16 / 0.48 by x); exact indirect light by quadrature, converged to six
digits at 300, 600 and 1,200 cells. Reservoirs of sample points (32 bytes). A plain bounce, temporal, spatial with the Jacobian, spatial
without it (a labelled mistake band). **Prototyped first, and the first prototype contradicted the plan**: with the panel at 1.0, leaving
the Jacobian out was unmeasurable (−0.5% ± 0.6%) and quieter; the lesson was redesigned around a low panel where J matters. Measured, 20
renders (Lesson 120's method): B −0.05%, C +0.39% (within noise), D −11.4% (z −138); errors 0.061, 0.021, 0.060, 0.025 — the Jacobian keeps
spatial reuse right and brings back all the noise; temporal reuse is right and quiet. **Band A — a plain bounce — showed −0.72%, z −10.7**,
and was tracked down: reference converged; CPU simulation of the estimator matched; GPU hit rate (7,763 vs 7,732) and visibility measured
fine; cause — the 8-bit image rounds A's only two values, 0.08 and 0.24, to 20 and 61 of 255, and two values never average their rounding
away (predicted 0.14991, measured 0.14992). The renderer is unbiased; the spec's range allows for it; the page teaches it. Hints set from
measurements: counts not summed makes B–D **black** here (the merged count starts at 0 — in Lesson 119 the same bug was too bright); the
Jacobian upside down is too bright, not noisier. Verifier 138 of 138; interface 66 of 66.

## Maths day M23: reservoir sampling

Closes Part 6's Chapter 3 (tools/pages/M23.py). Algorithm R proved by telescoping (3 of 10 kept 0.2985 to 0.3016 over 200,000 streams);
weighted reservoir sampling proved (weights 1, 1, 1, 1, 96 → 0.0098 … 0.9593); RIS proved unbiased in one line — given the candidates,
E[f(y) W] is plain Monte Carlo's average over them, so p̂ needs no normalising and must be positive wherever f is. **The combine's bias
given a number**: the first small example (receiver unable to use a light) came out exactly unbiased — the bias runs the other way. With
the neighbour unable to supply a light the receiver needs, pixel 2 averages exactly 3/2 against 2 (−25%; simulated 1.5013), and dividing
by Z — the reservoirs that could have produced the kept sample — restores exactly 2 (ReSTIR's unbiased combine). Algorithm R was first
attributed to Vitter; corrected to Waterman, via Knuth, analysed by Vitter (1985). **Chapter 3 of Part 6 is complete.**

## Lesson 120: reservoir validation — and Chapter 3 complete

**Engine**: frg/ReservoirValidation.hpp — ValidateReservoirs (five rules counted separately: not finite, negative, light out of range,
count over cap, W without count; each bad reservoir once; first bad index), EstimateBias (sample sd over n − 1, standard error, z,
significant beyond 3), RendersToDetect (⌈(3s/|bias|)²⌉, at least 2). Two floating-point traps, both found by testing: identical renders
average to the value plus a rounding crumb, so a "zero" standard error is ~1e-16 and z came out 1.41 from nothing — now a standard
error or bias within 1e-12 of the mean's size counts as 0; and bias 0.001 / spread 0.05 needs exactly 22,500 renders but computes
22,500.000000000007 (found by search). 7 tests; 10 of 10 mutations caught (the light-index off-by-one survived until a test at index
32 of 32 lights was added). Engine 654 tests; lesson order 49 lessons, 529 functions, 0 faults.
**App**: a harness around Lesson 119 with a seed push constant: six renders, reservoirs read back after each, a report image (|z| bars;
unhealthy fractions). Validation count cap 4 × (160 + 8) = 672, worked out rather than assumed. Measured: z −0.61, +1.21, +1.14,
−0.10; 0 of 147,456 unhealthy per band. Broken shaders: counts not summed — |z| 178 to 315, every reservoir healthy (the data sane, the
answer wrong); W's sign flipped — nearly all unhealthy, and band A's z −∞ because all six renders were the same black image. A page
figure ("50 MB") matched nothing computed; replaced with Lesson 116's 66 MB. A diagram said "six renders" over five dots; corrected.
Verifier 136 of 136; interface 66 of 66. **Chapter 3 complete**: reviews chapter-6-3 and recall-6b generated; reading order 184.
**Process**: the learner build and interface tests together overran the 300-second limit — run them as separate steps.

## Lesson 119: temporal and spatial reuse

Lesson 117's scene over 8 frames, one shadow ray per pixel per frame; three reservoir buffers (candidates, and two frames of results
used alternately); pass 0 fresh candidates + temporal combine (history capped at 160), pass 1 spatial combine (3 neighbours within 8
pixels, own band, other surfaces rejected) + one shadow ray. Error per pixel against exact: none 0.168, spatial 0.125, temporal 0.106,
both 0.094 — 1.8 times less, about three times less variance; at 32 frames temporal only 0.097 (the cap, and a visibility-blind
target, set the limit). **Bias measured, not assumed**: one render showed band D 1.2% high; six renders with different seeds put every
band within 0.3% of exact, within about one standard error — the simple spatial combine's bias is too small to measure here, and the
page says so. Mutations: counts not summed (0.85) and the other reservoir's weight without p̂ here (0.8) caught — the latter's hint
said "either direction" until measured; no shadow ray caught. **Rejecting neighbours on another surface made no measurable difference
in this scene** (0.121 against 0.125): not caught, and the README and page say why (every surface faces up and sees the same lights)
rather than pretend the spec tests it. A diagram label with a combining circumflex (p̂) rendered as "p"; spelled out.
Verifier 134 of 134; interface 66 of 66.

## Lesson 118: reprojection and its failures

Lesson 117's floor and box, checkered, a perspective camera moving 0.6 right between two frames (same view direction, so there is
parallax). Pass 0 writes frame 0's colour and depth to an R32G32 history image; pass 1 reprojects each pixel of frame 1 (Lesson 105's
CameraRay inverted) and classifies it: off-screen, disoccluded (stored depth off by more than 1% of the expected distance), valid.
The CPU classifies with exact visibility (a segment from frame 0's eye to the point, tested against the box): valid 12,496,
disoccluded 351, off-screen 3,537; the GPU's depth-buffer classes 12,482, 365, 3,537 — agreeing in 16,368 of 16,384 pixels, the
rest at edges. The error map (valid pixels, 4 × |history − truth|) is black except along checker edges, where the nearest old
pixel straddles the edge: 0.027. **The checker first used % 2 on negative integers — undefined in GLSL**; now & 1, in shader and
CPU. Five wrong versions, all caught; two hints wrong until measured (projecting with frame 1's camera turns nearly everything
disoccluded, 14,418, not "grey off-screen"; truncating instead of rounding rejects one valid pixel in six, 2,347 disoccluded, rather
than brightening the error map). A mutation script aborted mid-run and left a mutant shader in the measuring folder; the good one
was restored and checked byte-for-byte, and mutation loops now restore in a finally block. The page's side-view diagram was
checked by computing its sight lines: frame 1's first grazed the box's corner by 1.4 px; P moved to give 12 px of air.
Verifier 132 of 132; interface 66 of 66.

## Lesson 117: ReSTIR for direct light

A floor and a box lit by 32 point lights (0.09 to 1.40; one generated table pasted into the shader and the C++). Every pixel's exact
value — the sum over the lights, each hidden or not by the box — computed on the CPU with an analytic segment-box test; the camera
sees the box's top where the box is (the Python prototype first shaded the floor under it — caught by a darkest pixel of 0.0008).
Four shadow rays a pixel in every band: uniform, by power, RIS over 8, RIS over 32 (target: unshadowed contribution). Error per
pixel against exact: 0.194, 0.134, 0.088, 0.059 (and 0.051 at 128 candidates, measured for the page). Means unbiased. The box's top
0.4135 against 0.4122; the shadow beside it 0.1497 against 0.1459. **One mutation survived the first spec**: the weight added after
the keep test biases RIS by only 2% (C 0.2636, D 0.2621) — inside ranges set for noise. A band's mean averages 8,192 pixels and is
known to about 0.001, so the RIS bands' ranges were tightened to a few thousandths: caught. Four other wrong versions caught, each
hint measured (W without M white; weights p̂ not p̂/p black; no shadow ray 0.30, shadow gone; power sampling not normalised 0.017).
Verifier 130 of 130; interface 66 of 66.

## Lesson 116: reservoir storage — Chapter 3 begins

**Engine**: frg/Reservoir.hpp — UpdateReservoir (keep when u × Σw < w: a GPU's division may be 2.5 ulp off, a multiplication may
not), FinalizeReservoir (W = Σw / (M p̂), 0 when nothing kept), CombineReservoirs (weight p̂ × W × M, counts summed), ToGpu (16
bytes), PlanReservoirBuffers (two a frame, 64-bit sizes). Simulated first: selection 1:2:3:4 → 0.1..0.4; RIS on ∫ x² with p̂ = x,
8 candidates, spread 0.152 — more than 8 plain samples (0.105) but they evaluate f eight times; the fair comparison, one plain
sample, is 0.298; two reservoirs of 4 combined 0.1522 against one of 8 0.1523. RIS's limit with endless candidates derived and
simulated: √(1/72) = 0.118 (0.153, 0.1225, 0.1184 at 8, 64, 512). 7 tests; 10 of 10 mutations caught. Engine 647 tests; lesson
order 48 lessons, 526 functions, 0 faults.
**App**: four bands (one of four; RIS 8; one plain sample; 4 + 4 combined), random numbers in the engine's order: all 32,768
pixels within one step of the CPU's prediction (worst 1 — W's division), band A exact. **Two hints had the direction reversed
until measured**: counts not summed is too bright (0.889 — W four times too large), not too dark; the other's M missing from its
weight is too dark (0.084), not too bright; and W without M reads 0.97, not "2.7", because it clips. All corrected. The page's
diagram asserts the telescoping 1/10, 2/10, 3/10, 4/10 with exact fractions — and was first refused by the diagram helper (labels
wider than their boxes), which stopped the generator before the page was written: the checks that followed had passed on the old
state. Verifier 128 of 128.

## Maths day M22: variance reduction proved

Closes Part 6's Chapter 2 (tools/pages/M22.py). Four one-line proofs, each checked against two million samples: importance
sampling's variance ∫ f²/p − I² (uniform 3.509, cosine 0.548, p ∝ f exactly 0 — and p = (1 − cos θ)/π, valid and unbiased,
with infinite variance: its variance estimate drifted from 254 to 178 and one sample reached 10,849); MIS unbiased whenever the
weights sum to one, with Veach's guarantee for the balance heuristic; Russian roulette's added variance c²(1 − p)/p (0.111 to
9, measured exactly; Lesson 113's furnace path 0.200 predicted and matched); stratification by the law of total variance (jittered
4 × 4 on the quarter disc 0.0569; the within-cell variance alone predicts 0.0570; only the 7 cells the arc cuts contribute — the
diagram colours 8, 1 and 7, counted in its SVG). **Chapter 2 of Part 6 is complete**: six lessons, its review, a surprise recall,
and this maths day.

## Lesson 115: low-discrepancy sequences — and Chapter 2 complete

**Engine**: frg/LowDiscrepancy.hpp — ReverseBits, SobolDimension0/1, OwenScramble (Burley 2020: reverse, Laine-Karras with four
even constants, reverse), ScrambledSobol (Lesson 110's ToUnitFloat), IsStratified. The tests check properties, not just values:
every power-of-two prefix stratified in all grids, before and after scrambling; the scramble keeps top bits together and is
one-to-one. 7 tests; 9 of 9 mutations caught — after adding a regular 4 × 4 grid (stratified only as squares) and a Sobol set
with one point moved into its neighbour's sixteenth-wide column (one collision, in one grid), because "only the square grid" and
"one collision too many" had survived. Engine 640 tests; lesson order 47 lessons, 521 functions, 0 faults.
**App**: the quarter disc's area from 16 random, 16 unscrambled Sobol, 16 scrambled Sobol and 64 random points per pixel. All
integer arithmetic: all 32,768 pixels equal the CPU's prediction with the engine's functions. Errors 0.103, 0.027 (the same in
every pixel: 0.8125 against 0.7854), 0.058, 0.051 — sixteen scrambled Sobol points do the work of about fifty random ones.
**Hints measured, and three were wrong before measurement**: one missing reversal makes the 16 points collapse onto a single
point (every pixel 0 or 1, spread 0.41 — "random's 0.10" was predicted); dimension 1 halving v is unbiased and noisier than random
(0.785, spread 0.14 — "0.71 on the diagonal" was predicted; the dimensions are scrambled with different seeds); an odd constant
bunches the points into a corner (1.0 everywhere — unpredicted). Simulating the wrong mutant first (no reversals instead of one)
gave 0.079 and exposed the difference. shadertool gained OpBitReverse — and lost a duplicate OpBitwiseAnd added in Lesson 110.
Verifier 126 of 126. **Chapter 2 of Part 6 is complete**: reviews regenerated (chapter-6-2, and recall-6a after Lesson 111);
reading order 176 pages.

## Lesson 114: refraction, total internal reflection and caustics

A glass cube (index 1.5), intersected analytically so a CPU can follow the same rays; exact unpolarised Fresnel; each surface
reflects with probability F or refracts, weight kept at 1. Left: a uniform sky of 0.6 — a correct lossless dielectric is
invisible (a furnace for glass); right: a split sky (0.8 above the horizon, 0.1 below). The CPU reference follows both
branches at every surface and gives each pixel's exact expected value (and its variance). Measured: left half 0.6 in every
pixel; right half within four noise levels of exact in all 16,384 pixels (rms z 0.80); the chevron's rectangle 0.7561 against
0.7563. A cube, not a sphere: in a sphere, light that enters can always leave, so total internal reflection never happens;
in a cube, light entering the top meets every side at 48.2° or more and always reflects totally. Wrong versions measured,
all caught: paths killed at TIR (pixel (43, 61) 153 → 2; chevron 0.006), eta inverted (furnace unchanged; chevron 0.102),
weight × F on top of choosing with F (furnace darker by up to 41 levels; chevron 0.706), Fresnel ignored (furnace unchanged;
chevron 0.800). **Two check choices were wrong until measured**: a "dark band" pixel was below the horizon, where the
background is dark anyway — it could detect nothing; and the prototype's strongest TIR pixel did not map onto the full-size
render (61, 39 moved 8 levels; the measured strongest, 43, 61, moves 151). A page sentence called 23% "of the cube's pixels"
"blackened" — it is 23% of the half, changed; corrected. Caustics are taught on the page (NEE's shadow rays are blocked by
glass), not in the app. Verifier 124 of 124; interface 66 of 66.

## Lesson 113: Russian roulette

Lesson 105's furnace (emission 0.1, albedo 0.8) with no bounce limit: exact 0.5. Four bands, 16 paths a pixel: stop at 4
(0.3362 — bias, every pixel the same), stop at 64, roulette from the first bounce (survive 0.8, divide by 0.8), three sure
bounces then roulette. Simulated first, then measured; **rays per path counted on the GPU** with atomic counters in a storage
buffer: 5.00, 65.00, 5.02, 7.99. Means 0.3373, 0.4980 (0.49999 rounds to 127 of 255), 0.5025, 0.4995; spreads 0, 0, 0.1119,
0.0568. Efficiency (variance per path × rays): C 1.0, D 0.41 — D 2.4 times better per ray. The measuring program printed "spread
−nan" for the flat bands (a variance a hair below zero); clamped. Hints set only from measured mutations (the new rule): no
division 0.278 / 0.386, divided by the chance of ending white, the survival test reversed 0.125 with 1.25 rays a path — this last
had had no hint at all. The page's harder problem simulates PBRT's rule (q = max(0.05, 1 − throughput) after three bounces):
unbiased, but less efficient than a steady 0.8 in a uniform furnace (0.79 against 0.41) — its first decision ends 67% of paths.
Verifier 122 of 122; interface 66 of 66.

## Lesson 112: multiple importance sampling — and a hint audit

A glossy floor under a distant disc light, seen from above: every pixel's exact value is ρL_e(1 − cos θmax^(n+2)), constant
over a cell, so a cell's spread is all noise. Top row: a 5° sun (L_e 40) over n = 4 — exact 0.4523; bottom row: a 60° light
(L_e 1) over n = 256 — exact 0.5. Columns: BRDF, light, MIS (balance heuristic); 32 rays a pixel each. Simulated first, then
measured: the suited strategy is exact and nearly noiseless (0.4513, 0.5001); the unsuited one clips 12.3% and 20.0% of
pixels; MIS exact in both rows, spreads 0.0151 and 0.0234 — never the best, never bad. **A draft shader's single-strategy
columns reused one direction twice** (16 samples posing as 32); caught on reading, before it ran. Wrong versions caught: both
samples added unweighted (0.60, 0.66 — clipping hides the doubling), the balance heuristic on one sample only, the light's pdf
over the hemisphere (white). The page's harder problem: the power heuristic, simulated, gives spreads 0.0007 and 0.0124.
Verifier 120 of 120.

**Hint audit, 105 to 112.** Lesson 112's first hints were wrong in two places (the unweighted sum is 0.60 measured, not
"about 0.9"; a hemisphere pdf makes it white, not dark), after Lesson 111 had three. So every hint of 105 to 110 was checked
against its recorded mutation results, and three more were wrong: 105 said emission added after dimming is too bright — it is
(137, 49, 13), darker; 107 said a fixed divisor is wrong by the same factor in every band — it is right in the first and
increasingly too bright after; 109 said about 0.3 — it measured 0.254. All corrected in both copies of each spec. **Rule from
now on: a hint may only describe a symptom that a mutation run has produced.**

## Lesson 111: next event estimation

A matte floor (albedo 0.5) lit only by a square lamp (side 0.5, emission 8, height 1, facing down), seen from below the lamp.
Every pixel's exact value comes from the point-to-rectangle form factor, four signed corners — checked against 2,000,000-sample
Monte Carlo at three points to four figures: 0.2939 under the lamp, 0.0364 in a corner, 0.1363 averaged over a half. 16
samples. BRDF sampling: mean 0.1388, error per pixel against the exact value 0.181, 66 pixels clipped. NEE: mean 0.1363,
error 0.0083 — 22 times less; its pixels within a few 8-bit steps of exact (74 against 74.9), so the spec checks two of them
against the exact answer. Wrong versions, all caught: the lamp counted twice (0.270); the shadow ray run all the way to the
lamp; cos θ′ forgotten; d for d²; the area forgotten. **Three hints were wrong until measured**: the shadow ray reaching the lamp
is not black but 9% too dark and speckled (it hits the lamp only sometimes); a forgotten area of 0.25 is four times too
bright, not too dark; and cos θ′ forgotten and d for d² gave the same image — at height 1, cos θ′ = 1/d. The page and README
say what was measured. The side-view diagram's one hit is drawn reaching the lamp (a first render stopped it short).
Verifier 118 of 118; interface 66 of 66.

## Lesson 110: random numbers per pixel — PCG, and the course's own bug as the lesson

**Engine**: frg/Random.hpp — PcgHash, NextUint, ToUnitFloat, NextFloat, PixelRng, CountRepeatedSeeds. PCG per Jarzynski and
Olano (JCGT 2020): an LCG step (no fixed point; PcgHash(0) = 129708002) and its output permutation. PixelRng =
PcgHash(pixel index ^ PcgHash(frame)): no repeats among 8,294,400 pixels at 4K. Measured before writing: the old seed x × 9781
^ y × 6271 repeats for 99,397 pixels at 1080p (4.8%) and 772,811 at 4K (9.3%); float(0xFFFFFFFF)/2³² is exactly 1.0, so the
conversion keeps the top 24 bits. 9 tests (reference values from an independent Python implementation); 10 of 10 mutations
caught. Seeding with the pixel index unhashed was measured before a test was written for it: PCG shows no neighbour
correlation that way either, so the test pins the formula as the CPU–GPU contract and says so, rather than claiming a quality
problem that does not exist. A typed-in expected value (885302735) was replaced by the computed one (2903713529) before it
ran. Engine 632 tests; lesson order 46 lessons, 515 functions, 0 faults.
**App**: the generator measured on the GPU, four bands — one number (0.2889 against 1/√12), over 64 frames (0.0358), 64 draws
(0.0364), neighbours (mean 0.5015). Band A is exact integer arithmetic, so the spec checks three of its pixels to the digit, and
the measuring program compares all 8,192 with the CPU's PixelRng: all equal. Wrong generators: the old one draws 0 at pixel
(0, 0), caught by one pixel check; the frame out of the seed; re-seeding every draw; a plain LCG (band D 0.523).
**shadertool** gained integer opcodes (OpIMul, shifts, XOR, AND — numbers from spirv.hpp): an unknown opcode name rejects the
whole spec, which a grep for "passing" turned into silence; the README now says where opcode names come from. Verifier 116 of
116. The page's stream-overlap problem: at 4K with 100 draws per pixel, 32% of streams overlap another's (formula and
simulation agree) — shifted, so usually harmless, and why production renderers hash each dimension.
**Process**: a combined check-and-package command overran the 300-second limit and was stopped mid-way; run the learner
build, the verifier and the packaging as separate steps.

## Maths day M21: measure and integration over the sphere

Closes Part 6's Chapter 1 (tools/pages/M21.py, on common.write_maths_page). Four parts, every figure computed first:
solid angle (a disc of radius 1: exact against πr²/d², +71% at distance 1, +3.0% at 5, +0.2% at 20; the sun 1/184,751 of
the sky); dω = sin θ dθ dφ (drawing θ uniformly puts 11.1% of directions within 10° of the normal where 1.52% belong — 7.3
times; measured 11.09%); the hemisphere integrals 2π/(n+1), each checked by Monte Carlo, and the matte and Phong
normalisations they explain; and the change of measure p_ω = p_A d²/cos θ′ that Lesson 111 needs, checked against the exact
solid angle of a square light — which at distance 0.5 is exactly 2π/3, a cube face seen from its centre. The diagram first
drew its hemisphere above the frame's top; the checker found the labels outside, and the render showed why.
M21 also broke a Hub test that had assumed some part would always lack a maths day ("mathsParts.length < 6") — true
until today. The maths check now compares the parts shown with the parts that have maths days, and the property the
assumption stood for — a part with nothing under the filter disappears — is checked on the Practice filter, where it
permanently holds. Interface checks: 66 of 66.

## Lesson 109: accumulation buffers — and Part 6's first chapter complete

**Engine**: frg/Accumulation.hpp — AccumulationStillValid (the camera matrix, scene version, size, bounce count),
NextAccumulationFrame (reset when nothing is accumulated or the key changed; weight = samples this frame / samples so far,
so a change in samples per frame stays right), Accumulate, ExpectedNoise, FramesToReach, MovingAverageNoiseFloor
(σ·√(α/(2−α)); exactly σ/3 at 0.2). FramesToReach's trap was found by search, not assumed: σ 0.9, 4 spp, target 0.03 is 225
frames, but the ratio squared is 225.00000000000006 (ceiling 226) and 0.9/√900 is 0.030000000000000002 (so the step back
needs a relative 1e-12). A first draft claimed 0.4/0.1 as the example; it is exactly 4.0 in floating point — checked, and
replaced. 10 tests; 11 of 11 mutations caught (the first-frame test gained a default-key case when "the first frame
not a reset" survived). Engine 624 tests.
**App**: 64 frames of 4 samples on Lesson 107's floor; the engine chooses each weight; at frame 32 the sky doubles and the
scene version changes. Measured: 2 resets; true average 0.6669, spread 0.0530 (predicted 0.0527); moving average (share ≥ 0.2)
0.6674, spread 0.0988 (predicted 0.0994). Wrong versions: no reset → 0.500 in the true half while the moving half stays right
(a moving average hides a missing reset); the frame not in the seed; the moving weight in both halves. The shader assigns on
a reset rather than blending, because an uninitialised image may hold NaN. The page's weights diagram is computed by running
the app's own update rule (a first draft used a formula that did not match it). Verifier 114 of 114.
**Chapter 1 of Part 6 is complete**: its review page (reviews/chapter-6-1.html) was generated; the reading order is 167 pages.

## Lesson 108: importance sampling in practice — and a stuck random number generator

**The app**: a glossy floor, normalised Phong lobe n = 64, ρ = 0.25, under the cos θ sky: exact 0.25 × 66/67 = 0.2463.
Left cosine-weighted directions (per-sample spread 0.985: most miss the lobe, a few bring back 8.25); right directions from
the lobe, cos θ = u^(1/65) (0.0074). Measured: means 0.2461 and 0.2470, spreads 0.0618 and 0.0003 — the right half is 63 of
255 almost everywhere. A simulation checked the variances and that no pixel clips before anything was built. The spec checks
the lobe half's mean tightly (0.240 to 0.249) because it has no noise to allow for; five wrong shaders fail it, including a
normalisation with n for n + 1 (1.5% too bright) and cosine directions in both halves (right on average; only the spread
sees it). The page's harder problem counts fireflies: 54 pixels beyond three spreads where a normal distribution gives 22.

**The bug found on the way.** Pixel (0, 0) was black in 106 and 107 and white in 108: its seed was 0 × 9781 ^ 0 × 6271 = 0,
and the hash maps 0 to 0, so its "random" numbers were 0 forever (uniform directions all on the horizon; cosine ones all up
the normal). 105's first sample shared it. No spec saw one pixel. Fixed in all four shaders by XORing 0x9E3779B9 into the
seed (the pixel terms stay below 2^22 and cannot cancel it; the hash is a bijection that sends only 0 to 0, so a nonzero
state never becomes 0). Every lesson re-rendered and every quoted number updated from the new renders — 106's spreads 0.0277
and 0.0112, 107's table (0.1475, 0.0735, 0.0375, 0.0189). **Lesson 110 must teach this fixed point.**
The verifier counts 112 of 112. A full run now takes about eight minutes: start it with setsid and wait on a marker file —
a plain background job is killed when the tool call ends, and `pgrep -f` matches its own command line.

## Lesson 107: Monte Carlo estimation

Lesson 106's floor and sky with albedo 0.5, so one uniform sample is exactly cos² θ — mean 1/3, spread √(1/5 − 1/9) =
0.298, never outside [0, 1], so no average clips. Four bands average 4, 16, 64 and 256 samples. Measured spreads 0.1508,
0.0738, 0.0374, 0.0189 against 0.298/√N = 0.1491, 0.0745, 0.0373, 0.0186; means 0.3343 to 0.3329. The spec checks each
band's mean and spread (the new region checks); four wrong shaders fail it — the pixel left out of the seed (no scatter),
every band 4 samples, the sum over N − 1 (0.444 at 4 samples, nearly right at 256), over 4 whatever N. Verifier 110 of 110.
The page's log-log chart puts the four measured points on the predicted line. Its numbers were computed: a clamp at 0.5
biases every band to 0.264; noise below 1/255 needs (0.2981 × 255)² ≈ 5,780 samples (a first draft said 5,775, from the
rounded σ); spread × √N gives 0.302, 0.295, 0.299, 0.302.

## Lesson 106: the rendering equation term by term — and a spread check

**The app** estimates one integral two ways: a matte floor (albedo 0.75) under a sky of radiance cos θ, seen from above,
whose exact value is (0.75/π) × 2π/3 = 0.5 in every pixel. Left half uniform directions (pdf 1/2π, weight 2 × albedo ×
cos θ), right half cosine-weighted (pdf cos θ/π, weight albedo) — the cancellation that explains Lesson 105's loop. Each
sample traces its bounce ray and takes the sky only on a miss. Measured: means 0.4997 and 0.5002; pixels scatter by 0.0282
and 0.0112, as predicted from per-sample deviations 0.447 and 0.177 over √256. Wrong shaders measured: the albedo alone as
the uniform weight 0.375; no cosine 0.75; the uniform pdf as 1/π 0.25; and cosine directions in both halves — right on
average everywhere.

**shadertool gained `region x0 y0 x1 y1 mean|spread low high`**, because that last mistake passes every mean and pixel
check: only the spread (standard deviation) of the uniform half sees it. Part 6 makes claims about noise in most lessons.
The verifier ran all 106 earlier checks with the new binary before it was used; shadertool/README.md now documents the
whole spec format, which was documented nowhere (monotonic included). The verifier counts 108 of 108.
**The page** (tools/pages/lesson106.py, on the new tools/pages/common.py: checks table from the spec, practice, harder
problems, page shell) has a hemisphere diagram drawn from the two distributions' actual quantiles; its practice numbers
were worked from the lesson's own integrals (6.4 times the samples; cos² θ sampling gives every sample exactly 0.5).

## Part 6 begins: the plan, and Lesson 105's engine part

**The plan, agreed.** Three ordering faults fixed from the old outline: next event estimation (111) now comes before
multiple importance sampling (112), which combines it with BSDF sampling; reprojection (118) moved from Chapter 4 into
Chapter 3, before the temporal reuse (119) that needs it; ReSTIR for indirect light (121) moved after both kinds of reuse.
Russian roulette (113) before caustics (114). Chapter 4 is "Indirect reuse, denoising, and beyond". Counts unchanged: 7
engine lessons (105, 109, 110, 115, 116, 120, 122), 13 shader lessons, the capstone (125), 4 maths days.
**Lesson 124 and the course's device.** lavapipe 25.2.8 (Vulkan 1.4) has ray tracing pipelines and ray queries but not
VK_KHR_cooperative_matrix, so 124 is written twice: a portable subgroup-and-shared-memory version, verified here like every
lesson, and a cooperative-matrix version the app runs where the GPU has it, checked against the portable one's output
within a stated tolerance. The second is the one part of Part 6 not run here, and the lesson will say so.

**Lesson 105, engine part.** frg/PathTracer.hpp: CameraRay (row 0 at the top, jitter (0.5, 0.5) the pixel's centre, a
leaning up vector rebuilt into a square basis), PathRadiance (the bounce loop's arithmetic, separated from intersection;
0 bounces is what the camera sees), FurnaceRadiance (the closed form E·(1 − a^(n+1))/(1 − a), and E·(n+1) at albedo 1 —
the one test of a random algorithm with no noise to allow for, which the app's first GPU image repeats per pixel), and
PlanPathTracer (rays per frame in 64 bits — 8K at 64 samples and 8 bounces is 19.1 billion — accumulation bytes, groups
by Lesson 41's DispatchFor). 15 tests, expected values worked by hand; 12 of 12 mutations caught; 614 engine tests;
lesson order 44 lessons, 503 functions, 0 faults. MissingReport now shows Vec3 by the headers' name on both linkers.
**Lesson 105, page and app: done.** The app draws one 256 × 128 image: on the left the furnace — a closed box whose walls
emit 0.2 and reflect (0.8, 0.5, 0.2), 4 bounces — where all 16,384 pixels matched FurnaceRadiance exactly on the course's
device, (171, 99, 64); on the right the same box with a red and a green wall, lit by a panel under the ceiling (instance
masks keep the panel out of the furnace), 64 samples, noisy. pathtrace.comp is the engine's CameraRay and PathRadiance in
GLSL, with cosine-weighted bounces (explained in 108) and Lesson 100's OffsetRayOrigin. The spec (pixels to the digit on the
furnace, the light seen directly, a mean range) was checked against three wrong shaders — a bounce short, emission after
dimming, the light masked out — and fails each. m105/build105.cpp dispatches PlanPathTracer's groups and compares every furnace
pixel with FurnaceRadiance; the verifier counts 106 of 106. The page (tools/pages/lesson105.py writes it; its checks table is
generated from the spec) shows the measured image; the numbers in its harder problems were computed, not written: a bounce
short gives (151, 96, 64), emission after dimming (137, 49, 13), and 0.1 added 1,001 times in float32 is 100.099045. A first
draft quoted a symptom no single mistake produces, and a frame time that included building the acceleration structures —
both caught before they shipped. Lessons now keep images in lessons/images/.

## Diagrams for the early lessons: first batch

Every lesson from 01 to 60 had exactly one diagram, however long — lesson 01 one in 6,500 words. Eleven added, each where
a lesson described something structural or sequential only in words, and none repeating a lesson's existing picture:
01 every exit runs the destructor once; 05 a log message's path to its sinks, and failure versus bug (the new
assertions section); 06 the pNext chain; 10 an error gaining context on its way up, printed outermost first; 11
alignment padding in a block; 15 the staging ring's slices per frame; 20 builder, Desc, assembly, vkCreate; 26 a write
into slot 17 of a descriptor array; 30 acquire, submit, present and the fence; 46 a pool per thread per frame.
tools/diagrams/early_lessons.py writes them between <!-- diagram:ID --> markers (a rerun replaces, never duplicates);
its Box() collects every label wider than its box, and check_diagrams.py checks the page. Looked at, not only checked:
lesson 26's arrow first covered the "17" it pointed at, and lesson 46 highlighted one pool as if it were special.
**Second batch, eleven more:** 02 one fragment per covered pixel (coverage computed, not drawn by hand: 24 pixels); 03 vertex
outputs blended by the rasterizer into fragment inputs, matched by location; 09 N, L, V and the half vector H; 12 divergence,
both sides run with lanes masked; 13 latency hiding, one wave's wait another's turn; 14 the measure-name-change-measure loop
(its four bottlenecks were already a table); 21 a texture's layouts through its life; 40 compile versus cache hit; 41 a
dispatch grid overhanging the image, and the bounds check its edge lanes need; 50 lifetimes as bars, two disjoint ones sharing
memory; 56 the mip pyramid and DesiredMip's choice for 180 pixels (mip 3, from the reference implementation). Diagrams can now
anchor on a section or on the first paragraph naming a word. Looked at: lesson 03's footnote overlapped a box (text against
text is all check_diagrams tests), and lesson 13's second row was labelled as waves when it shows the ALU. Lesson 19 keeps its
one: the compile chain it has is the picture that lesson needs. Lessons 01-60 now have 82 diagrams.

## Frame-debugger practice: eight mistakes validation cannot see

practice/frame-debugger/: Practice.cpp, a standalone Vulkan 1.3 program (no FRG, so it works at any point) rendering two
textured cubes on a floor off-screen; `--bug 1` to `8` plant one mistake each — the normal attribute reading the
position's bytes, clockwise front face, depth test off, the wrong image in a descriptor set, a transposed camera matrix,
a half-height viewport, blending with the shader's alpha of 0, and a draw of 30 indices instead of 36. It captures its
own frame through RenderDoc's in-app API (renderdoc_app.h, MIT) when launched from RenderDoc, names every object with
debug utils, embeds its shaders as SPIR-V with debug info (so RenderDoc shows GLSL), writes a PNG, and with
`--validate` installs a messenger and prints the count. build.bat (through frg/FindCompiler.bat) and build.sh.
practice/frame-debugger.html: one exercise per mistake — the correct and buggy frames side by side, what you see,
a hint naming the RenderDoc view, the answer with its fix and why validation could not object. At the end of Part 2,
before its catalogue (practice/placement.json); a progress item, with a Practice filter in the Hub.
**tools/check_practice.py** builds it, renders every mistake on the software device, requires each to change at least
1% of the picture, requires `--validate` to report 0 messages for each, and — because a layer without a messenger
printed nothing even for real misuse — requires a planted misuse to be reported; `--write-images` saves the page's
pictures. Found on the way: the first scene's cubes were wound inside-out and its colours sRGB-darkened (both visible
only by looking), and bug 8 first dropped a face that culling already hid. The RenderDoc panel names are written from
knowledge of RenderDoc 1.x, not run here; the page says so and asks to be told of any that differ.

## The learner path, walked: a lesson needs only itself and what came before

**Found by the Windows report.** RunTests built every lesson's tests into one binary and filtered only what ran, so
on a fresh engine lesson 01 could not link until all ~485 functions existed. The checks had covered the two ends — an
empty engine, the complete reference — and never the path between. Now RunTests.sh and RunTests.bat compile the tests
of the lessons up to the one asked for (all of them with none named; TestBonus.cpp only in bonus mode, which Windows
had never implemented though its usage text offered it). On the empty engine `RunTests 1` asks for 9 functions, all in
UniqueHandle.hpp; written, lesson 01 passes 12 of 12. The complete engine passes through the script in every mode.

**frg/tools/MissingReport.cpp** turns a failed link into the earliest unfinished lesson's functions, grouped by the
file each is written in (src/Name.cpp, or the header at YOUR IMPLEMENTATION GOES HERE for templates and constexpr),
with the rest counted in one line. It reads GNU ld and MSVC LNK2019/LNK2001 lines, shows the same names on both (no
return types), is standard C++ only so it builds before the engine, and reads headers as pieces between ; { } with
single-line patterns only — no multiline flag, which MSVC may lack. The old message ("Write these in the header")
was wrong for most functions.

**Ordering faults the walk found:** lessons 05 and 06 used FRG_ASSERT, taught in Lesson 10 — the assertion machinery
moved to Log.hpp and Lesson 05 (page item "9 of 10 · Assertions", its test, the catalogue); Lesson 10 keeps the
failure-versus-bug contrast and "6 of 9 · The checking macros". Lesson 25 taught ComputePoolRequirements, declared in
Lesson 36's BindlessTable.hpp — moved to DescriptorSetLayout.hpp beside PoolRequirement.
**tools/check_lesson_order.py** (run by check_learner_build.sh) walks all 43 lessons in order and fails when a lesson
needs a function from a header a later lesson teaches; proved on a planted regression. The plant was then left in
place for a turn because the shell stopped before the restore — restored from backups, and every check rerun.

**VerifyWindows.bat** had its own bug: `call RunTests.bat 1> file` — cmd reads "1>" as a redirect of stream 1, so the
test never passed a lesson number; that is why the report showed every function. Fixed with a space; test 5 uses
shader lesson 02 (lesson 99 has tests now); tests 17 to 19 cover `20`, `8 upto` (octal) and `bonus`. RunTests.sh's
`upto` also had the octal trap ("08"), fixed with 10#. **Verified on Windows (26 September):** all 19 tests as expected —
`RunTests.bat 1` on the empty engine asks for lesson 01's 9 functions in UniqueHandle.hpp; `20`, `8 upto` (no octal
error) and `bonus` behave; MissingReport built with MSVC and parsed its linker. From that report: constructor names kept
MSVC's template arguments and its "T &" and "int,D" spacing — now one form on both linkers; "Lesson 08 builds on earlier
lessons" read oddly for `8 upto` and a shader lesson — now "You asked for lesson 08; lesson 01 comes before it and is not
finished"; test 20 added for the practice program's build.bat and a --validate run on a real GPU; the coverage section now
marks each .bat covered or not, by path (two scripts are called build.bat); clean.bat and clean.sh remove the practice
program's build output. **One more VerifyWindows.bat run covers test 20.**

## Review pages: complete for Parts 1 to 5

reviews/, generated by tools/make_reviews.py from the lessons' own practice questions (602 of them, in all 104 lessons —
eight early lessons label their block "Practice" rather than "Check yourself", and both are read). 21 chapter reviews,
one after each complete chapter's lessons and before its maths day: four questions from the chapter, two from the one
before, two from further back (one from an earlier part when there is one). 10 surprise recall pages, two per part at
irregular points (after lessons 9, 19, 28, 33, 49, 53, 73, 79, 92, 96), never a chapter's last session: questions from 3,
8, 15, 30 and 60 lessons back, each labelled with how long ago it was taught. Choices are deterministic, a question used
once is avoided where its lesson has another, and questions of 50 characters or more are preferred — short ones tend to
lean on their lesson's page ("Why the nearer root?"): 4 of the 202 chosen are shorter. Answers link back to their lesson;
links inside answers are rewritten to work from reviews/. reviews/placement.json is the one record of where each page
sits, read by navigation.py, make_site_index.py and make_start_page.py. Reviews are progress items (marked done, like a
maths day); the Hub gained a Reviews filter, and its test counts review pages. `make_reviews.py --check` fails if a page
is stale. Reading order: 160 pages.

The generated-page checks to run after changing lessons: make_reviews.py --check, make_catalogues.py --check,
make_site_index.py --check, navigation.py, check_prose.py.

## Catalogue pages: complete for Parts 1 to 5

catalogues/part-N.html, one per part, at the end of the part in reading order: every engine component the part built
(15, 11, 11, 11 and 9), what it is for, the lesson that built it, its header, and an example of use. The examples are
real C++ in tools/catalogue/partN.cpp; tools/make_catalogues.py generates the pages from them, and `--check` compiles
every example against the engine's headers (they also compile against the complete reference headers with -Werror)
and fails if a page is out of date — an API change cannot leave a catalogue showing a call that no longer exists.
Shown lines are limited to 88 characters, the page's code panel, after a render showed long lines scrolling sideways.
Catalogues sit in the site index's own list (searchable, shown in the tree after each part's chapters, linked from the
start page) and are not counted as progress, so they never become the "next unfinished" page.

## Weeks became chapters

A part is chapters; a chapter is five sessions and a maths day; lessons are the running numbers. Renamed: the syllabus
headings, every page's top line and label, the start page (its "five sessions a week" and Mon–Sun schedule became the
chapter rhythm: sessions 1–5, a review, the maths day), the site index's field, the course interface's tree, the styles'
class names, and the four tools that parse the syllabus — navigation.py among them, which a first search missed.
Structural prose changed ("This week you'll write shaders", "What to do this weekend", the README's pacing); real-time
prose stayed ("Two weeks later somebody reports…"). The math-weekends/ folder name stays: it appears only in links.

**Found on the way.** A syllabus pattern without the multi-line flag replaced nothing, and the regenerated site index had
0 pages — while navigation.py reported "reading order of 0 pages: 0 navigation faults", a pass with nothing checked. It
now fails when its reading order does not cover every page, and make_site_index.py refuses to write an empty index.
And 17 Part 1 lessons gave their lesson number as their session ("Chapter 3 · Session 12"); 8 labels used an older form;
lesson 45's label named the wrong chapter. All corrected from the syllabus, and check_prose.py now computes each lesson's
part, chapter and session from the syllabus and fails on any top line or label that disagrees.

## The engine redesign, step 13 — the naming check; the engine pass is complete

A script scanned every header for what the rules forbid: chainable setters without a verb, `Enable…` methods,
stored `const char*`, paths as `std::string`, bare `bool` parameters. The first three and the paths were already gone.
The flagged getters (`Desc()`, `Properties()`, `Enabled()`) are nouns rightly. Four bare bools went: lesson 89's
`bool batched` — its own page wrote `/*batched*/ true` to make calls readable — is now `enum class BuildRecording
{ OneAtATime, Batched }`; lesson 15's `ChooseUploadPath(bool, size, size, size, bool)` takes an `UploadQuery`, called
with designated initialisers; `Fence::Create(device, bool)` went (FenceDesc covers it); `CommandPool::Reset(bool)`
takes `VkCommandPoolResetFlags`. `Arguments::AddFlag(…, bool defaultOn)` stays: there the bool is the value. Lesson 89's
measuring program now reads "plan as shared ? OneAtATime : Batched, judge as Batched". 599 engine tests; 104 spec
checks.

**The standard every engine header now follows:** every object has a description struct and a builder with a
setter per field, named verb-first (`Set` one value, `Add` one of several, switches as `Set…(bool)`); flags are
raw and ORed; structures of yours chain with `AddExtensionStruct`; your own Vulkan objects are accepted; create-infos
come from pure `Make…`/`Assemble…` functions the tests check field by field — pointer-linked ones into caller-owned,
non-copyable assemblies; `Desc()` returns by value from a temporary builder; programmer mistakes are FRG_ASSERTs, user
failures are logged Results — logged once, by whoever produced them.

## The engine redesign, step 12 — the remaining pipelines (lessons 40, 41, 90)

Lesson 90: `RtPipelineBuilder` rebuilt on lesson 20's pieces. Its `RtStage` enum and `StageFlag` duplicated `ShaderStage`
and `ToVulkan` and are gone; `AddStage(…, const char* entry)` kept the caller's pointer — `name.c_str()` of a temporary
left Vulkan reading freed memory — and is now `AddShader` (path, code, or module) storing the entry point as a string;
`AddGeneral` → `AddGeneralGroup`, `MaxRecursion` → `SetMaxRecursionDepth`; `Stages()`/`Groups()` → `RayTracingPipelineDesc` and
`AssembleRayTracingPipeline` into an editable, unmovable `RtPipelineAssembly`; layout, push constants, dynamic states,
flags, cache, name, your structures; `Build`. The seven measuring programs that use it (90–95, 98) were converted with
a balanced-parenthesis scan and still produce their verified images (104 of 104). Lesson 40: `MakePipelineCacheCreateInfo`,
flags, paths as `std::filesystem::path`, and a rejected or missing cache is a Warning, not an error. Lesson 41: the unused
`ComputePipeline` class — a second way to make what `ComputePipelineBuilder` makes — removed; the page shows the builder.
Lesson 66 (mesh) is pure validation, and mesh pipelines are built with the graphics builder. 4 new tests; 8 of 8 mutations
caught — after lesson 90's wrong-kind test, which only ever put a wrong stage in the closest-hit slot and checked for "some
problem", was made to check the any-hit slot and the exact messages. 599 engine tests.

## The engine redesign, step 11 — synchronisation and command buffers (lesson 45)

`CommandPoolDesc` (queue family, flags, your structures, name), `MakeCommandPoolCreateInfo`, `CommandPoolBuilder`
(`SetResettable`/`SetTransient`/`SetProtected` instead of a bare bool), `CommandPool::Create(device, desc)` replacing the
bool overload, `AllocateSecondary`, `MakeCommandBufferAllocateInfo`. `CommandBuffer::Begin(usage, inheritance)` replaces
`Begin(bool)` — both side by side would make `Begin(ONE_TIME_SUBMIT_BIT)` ambiguous — and `Begin(true)` keeps its
meaning since that flag is 1. `FenceDesc`/`SemaphoreDesc` with builders; `MakeSemaphoreCreateInfo` takes the timeline's
type structure as caller-owned storage. `SubmitDesc`, `MakeSubmitInfo`, `SubmitBuilder` (waits with stages and timeline
values, command buffers, signals; a semaphore waited twice is a FRG_ASSERT). Lesson 46's pool set is pure and already
followed the rules. 5 new tests; 10 of 10 mutations caught. 595 engine tests.

## The engine redesign, step 10 — the swapchain (lesson 30)

`SurfaceCapabilities` gained transforms, composite alpha, supported usage and array layers. New choices:
`ChooseSurfaceFormat(…, colorSpace)` (the exact pair first — HDR10), `ChoosePresentMode(…, preferences)` (your order,
FIFO last), `ChooseCompositeAlpha` (fixed fallback order). `SwapchainDesc` completed (colour space, a ranked present
mode list, image count, depth formats, usage, alpha, transform, clipped, layers, flags, queue families, your
structures, name). `PlanSwapchain` makes every choice and refuses what the surface cannot do, naming it;
a 0 x 0 extent returns the new `ErrorCode::WindowMinimized`, so a render loop can wait rather than quit.
`MakeSwapchainCreateInfo` (passes the old swapchain), `DescribeSwapchain`, `SwapchainBuilder`. `Swapchain::Create`
documents what to log, including a Warning per fallback. 8 new tests; 9 of 9 mutations caught — after the test
offered one format in two colour spaces (with one each, ignoring the colour space was invisible). 590 engine tests.

## The engine redesign, step 9 — descriptors (lessons 25, 26), and quiet test runs

`DescriptorBinding` gained binding flags and immutable samplers (trailing, defaulted: existing initialisers
unchanged). `DescriptorSetLayoutDesc`, `AssembleDescriptorSetLayout` (binding-flags structure chained only when
some binding has flags), `ValidateDescriptorSetLayout` (binding twice, immutable samplers mismatched, variable
count not last, update-after-bind without the pool flag); the builder's Set functions change the binding added
last. `PoolRequirement` moved from BindlessTable.hpp to DescriptorSetLayout.hpp. `DescriptorPoolDesc`,
`MakeDescriptorPoolSizes`, `DescriptorAllocatorBuilder`, `Allocate(layout, variableCount)`. `DescriptorWriter`: array
elements, whole arrays, texel buffers, acceleration structures (a chained structure each); `MakeWrites` is
pure and deleted on `&&`, checked at compile time with a requires-expression; `Planned` feeds
`ValidateDescriptorWrites`. 8 new tests; 10 of 10 mutations caught — one only after the test checked a pointer
before reading it (the mutant had segfaulted rather than failed).

A passing run printed 21 CRITICAL log lines — the assertions tests trigger on purpose. TestSupport.hpp gained
`FRG::Test::ExpectAssertions` (records assertions, logs to a memory sink, restores both); 12 sites converted. A
passing run now prints nothing. 582 engine tests.

## The engine redesign, step 8 — images and samplers (lesson 21)

Lesson 21 is now "Images, samplers, layouts and barriers" — samplers were declared but taught and tested
nowhere. `ImageDesc` completed (type, a separate `depth` so existing `{w, h}` extents cannot silently get depth 0,
tiling, flags, initial layout, memory, queue families, your structures, the view's type and components,
an owned debug name); `MakeImageCreateInfo`, `ViewTypeFor` (arrays, cubes in whole sixes, cube arrays, 3D, 1D),
`MakeImageViewCreateInfo`; `ImageBuilder`, whose `SetFormat` also sets the aspect. `SamplerDesc` completed
(border colour, unnormalised coordinates, flags, your structures, owned name); `MakeSamplerCreateInfo`
(anisotropy on exactly when above 1); `ValidateSampler` naming each of the six unnormalised-coordinate rules;
`SamplerBuilder`. `Image::Create` and `Sampler::Create` now say what to write and log. 7 new tests; 10 of 10
mutations caught; 574 engine tests.

## The engine redesign, step 7 — the pipeline builders (lesson 20, second half)

`GraphicsPipelineDesc` holds all state, with Vulkan's own rasterisation, multisample and depth-stencil
structures as fields; `ShaderStageDesc` gives each stage exactly one source (a file compiled or loaded
at Build, SPIR-V words, or a module of yours); `AssembleGraphicsPipeline` fills a caller-owned
`GraphicsPipelineAssembly` whose copy and move constructors are deleted (its structures point at each
other); `DescribePipeline` gives the log line. Renames: `Enable…` → `Set…(bool)` throughout,
`AddViewportCount` → `SetViewportCount`, stencil split into `SetStencilTest`/`SetStencilOps` (ops keep the
masks) /`SetStencilMasks`; `SetShaders` and `SetTessellation` → `AddShader` (six overloads) +
`SetPatchControlPoints`; `SetLineWidthRange` (a duplicate) removed. New: alpha-to-one, sample mask,
stencil format, flags, base pipeline, own layout, raw-state overrides, `AddExtensionStruct`. Validate gained
four rules; Hash covers every field. `ComputePipelineDesc`, `MakeComputePipelineCreateInfo` and the same
rules for `ComputePipelineBuilder`. The reference was minimal before ("the setters the tests exercise"):
it is now complete, except the overloads taking a `ShaderModule`, `DescriptorSetLayout` or `PipelineCache`
object, which need GPU-backed code. 13 new tests — previously no test could show a valid pipeline;
15 of 15 mutations caught (run in parallel batches against precompiled tests). Lesson 20's "Why create-infos
are built inside Build" described the old design: retitled and corrected. 567 engine tests.

## The engine redesign, step 6 — shaders (lesson 20, first half)

Lesson 20 is now "Engine: Shaders and the pipeline builder". ShaderStage gained Task, Mesh and the six
ray tracing stages; `NameOf`, `ToVulkan` (untested until now) and `StageFromExtension` (glslang's
extensions, looking past a final .spv). `LoadShaderCode(path[, stage])` reads and checks a .spv (whole
words, magic number) or compiles GLSL with `CompileGlsl`: shaderc, Vulkan 1.3, debug information,
defines, #include beside the including file; paths made absolute so every message names the file in
full; compile errors as ShaderCompileFailed carrying "full/path:line: error"; logged once, by whoever
produced them. `ShaderModule::FromFile` takes a `std::filesystem::path` and can infer the stage. 10 tests,
run against the real shaderc (installed here from Ubuntu's archive); built without shaderc, only
"The shader compiler is available" fails, saying why. 7 of 7 mutations caught. 554 engine tests.

Build files: RunTests.sh links shaderc from $VULKAN_SDK or the system; RunTests.bat links the SDK's
shaderc_shared.lib with cl and puts the SDK's Bin first on PATH — **VerifyWindows.bat must be re-run**.
CMakeLists.txt listed 6 of 49 test files: it now finds them by pattern, and links the shared shaderc
(the static "combined" one lacks glslang on Ubuntu and will not link into a Windows Debug build). The
CMake path was built and run here for the first time: 554 of 554. RunTests' lesson titles named 6 of 43
tested lessons: tools/sync_test_titles.py now generates them from the syllabus, and
check_learner_build.sh fails if they drift.

Next: the second half of lesson 20 — GraphicsPipelineDesc, a pure AssembleGraphicsPipeline into a
non-copyable caller-owned object, the Enable→Set renames, AddShader overloads, raw-state overrides.

## The engine redesign, step 5 — memory and buffers (lessons 11, 15), and shared chain helpers (06)

Lesson 06 gained the two helpers every later builder uses: `AppendExtensionStruct` (refuses null
and a repeated sType) and `LinkExtensionStructs` (links a list into a pNext chain, returning its head).
Lesson 11: `AllocatorDesc` (block size, allocate flags — the device-address bit Lesson 85 needs — your
structures), `MakeMemoryAllocateInfo` (takes the flags structure as caller-owned storage: a structure
whose pNext points at its own member dangles once copied), `AllocatorBuilder`; `MemoryAllocator::Create`
takes the description. Lesson 15: `BufferDesc` completed (flags, queue families, your structures,
debugName now an owned `std::string` instead of a `const char*`), `MakeBufferCreateInfo` (CONCURRENT for two
or more families, EXCLUSIVE otherwise), `BufferBuilder`; `Buffer::Create`, which had no documentation,
now says what to write and what to log (Debug per buffer). 6 new tests; 9 of 9 mutations caught; 544
engine tests.

## The engine redesign, step 4 — the API pass begins: lessons 05 and 06 complete

`InstanceBuilder` (lesson 05) and `DeviceBuilder` (lesson 06): a setter for every field of
`InstanceDesc` / `DeviceDesc` and every selection requirement; raw flags ORed in; your own
structures chained with `AddExtensionStruct` (a null or repeated sType is a FRG_ASSERT, read through
`VkBaseInStructure`); your own GPU and queue family used as given; a required device extension added to
both the requirements and the description. InstanceDesc gained optional layers, messenger severities,
flags and extension structures; DeviceDesc a queue priority and extension structures. `Desc()` is
overloaded on & and && so a temporary builder returns its description by value — the first test,
`const InstanceDesc& d = InstanceBuilder().Desc()`, was a dangling reference that -Werror caught.
Build() needs a GPU, so the reference omits it (as it omits Instance::Create). Create's instructions
now say what to log, and to use FRG_CHECK. Logging rule made precise: whoever produces an error logs
it, once. The pNext hook is `AddExtensionStruct`, not `AddExtension`: on these builders "extension"
already means a named Vulkan extension. 12 new tests; 8 of 8 mutations caught; lesson 06's page had
said "All 20 pass" while it had 26 tests — it now says 32. 538 engine tests.

## The engine redesign, step 3 — the command line (lesson 10): complete

Lesson 10 is now "Engine: Errors and the command line". frg/include/frg/Arguments.hpp: `Arguments`
declares options — flags (with `--no-`), options typed by their default (text, path, int, int64,
uint32, uint64, float, double, bool), options without a default (`SetRequired`, or check `Has`),
choices, repeatable lists, positionals — and `Set` functions change the option declared last (short
name, required, optional, range, value name, environment variable). `Parse` understands
`--name value`, `--name=value`, `-n value`, grouped short flags, `--`, `--help`/`-h` (noticed before
anything else is checked); parses strictly with from_chars into the widest type, then checks the
declared width and range; command line, then environment, then default; reports the first error
with an exact message (edit-distance suggestions for typos), logged once; on success logs
`Describe()`, a command line reproducing the run. `ParseOrExit` for apps. Programmer mistakes are
FRG_ASSERTs. The help is generated: aligned, wrapped at 80, required options in the usage line.
`Result` gained `operator->` and `operator*`. 20 new tests (40 in lesson 10); 17 of 17 mutations
caught; sanitizers clean; 526 engine tests. apps/README.md now tells every app to declare `--out`
through Arguments. Caught while writing it: a non-portable __int128 and an unused helper left in the
reference, and a misleadingly indented GetList check that -Werror refused.

## The engine redesign, step 2 — errors (lesson 10): complete

Lesson 10 is now "Engine: Errors". Error records where it was made (std::source_location default
argument), its VkResult, and a chain of Context() frames; ToString prints outermost first, each line
with its file:line; an Error streams into the log whole. New ErrorCode::ValidationFailed. Given macros
in the header: FRG_CHECK (fails on a negative VkResult only — VK_INCOMPLETE and VK_SUBOPTIMAL_KHR are
successes — and returns ValidationFailed, quoting the layer, when the log's per-thread validation count
rose during the call), FRG_TRY, FRG_TRY_VOID, FRG_ASSERT (logs Critical, then a handler or
debugger-break-and-abort). GetError gained & and && overloads; `Fail<T>` records its caller. The
reference Result.hpp is built from the course header with the templates filled in; ToString moved
to the .cpp. The log gained LastValidationErrorOnThisThread. 11 new tests (20 in lesson 10); 9 of 9
mutations caught — after the chain test was widened to three frames (with two, printing the middle
frames in the wrong order was invisible). 506 engine tests. The page: four teaching sections, steps
4 to 6, three practice questions, a fourth harder problem. RunTests (both platforms) now also
shortens std::string_view and std::filesystem::path in its "Not implemented yet" list.

## The engine redesign, step 1 — the log (lesson 05): complete

Agreed with the learner: one stream logger for the engine and every app —
`LogInfo() << LogCategory() << ... << End()` — categories declared once per class
(FRG_LOG_CATEGORY) or file (FRG_LOG_CATEGORY_FILE), the file/line/function captured by
std::source_location, one line format everywhere, sinks, levels per category, thread safety, and
the validation layer's messages routed into it and counted per thread for lesson 10. Placed in
lesson 05, not 10 as first proposed: lesson 05's instance owns the validation messenger and
precedes lesson 10, and a lesson-10 logger could not be called from lessons 05 and 06 without
breaking the learner's in-order build. Lesson 05 is now "Engine: The log and the instance": four
new teaching sections, steps 5 to 8, three practice questions, a fourth harder problem.
frg/include/frg/Log.hpp; VkNames.hpp generated from vk.xml (names by numeric value, so it
compiles against any header version; generator in the bundle). 19 new tests (Test05Log.cpp and one
in Test05Instance.cpp); 11 of 11 mutations caught; 495 engine tests in all.

**Found on the way:** `FRG::Devices::InstanceDesc` was defined twice — lesson 05's and lesson 85's — a
one-definition-rule violation since lesson 85, invisible because no file included both. Lesson
85's is now AsInstanceDesc, in the header, tests, reference, pages 96 and 100 and 44 measuring
programs. And RunTests.sh listed a lesson once per test file (lesson 05 now has two); both it and
check_learner_build.sh count each lesson once. While restoring the reference header
AccelerationInputs.hpp — overwritten by the course version, which lacks its inline definitions —
all eight reference headers were checked against the bundle.

Next: lesson 10, errors — location, context chain, VkResult, FRG_CHECK (with validation counting),
FRG_TRY, FRG_ASSERT; then the API pass through every engine lesson, with each module logging.

## Part 5 maths days M17 to M20: complete — Part 5 is complete

Each placed by navigation.py's rule (maths day k closes week k), linked by `navigation.py --write`.
Every claim measured (scripts in the maintainer bundle, maths/):

* **M17 Ray–geometry intersection, derived.** Float32 against float64. Ray–sphere: the textbook
  discriminant's median relative error in t grows from 1.4e-7 at 10 radii to 7.4e-5 at 10,000 —
  0.74 radii — while the closest-approach form (Haines et al., Ray Tracing Gems) stays at 2–3e-8.
  Möller–Trumbore over a 64 x 64 triangle grid: 2 rays per million cross it and hit no triangle.
  Slabs, a ray lying in a face: NaN-propagating min/max and IEEE fmin/fmax both miss; the
  comparison form hits at t = 5. (First drafts were wrong: origins sampled in a square outside the
  unit circle made 10% of "must hit" rays genuine misses; a rays-at-the-exact-edge test measured
  rounding of the aim, not cracks — replaced by random rays over a mesh.)
* **M18 BVH construction and the SAH.** Cauchy–Crofton measured with 400,000 random lines: four
  child boxes crossed at 0.0785 / 0.5713 / 0.0057 / 0.1229 against surface-area ratios 0.0786 /
  0.5714 / 0.0057 / 0.1229. Median, midpoint and binned-SAH builders over 2,000 triangles: the
  predicted SAH cost ranked them exactly as the measured work per ray did; SAH 15% less work than
  median on an even scene, 32% less on a clustered one.
* **M19 Importance sampling, revisited.** Cosine sampling of a constant sky: RMSE 0.0000 (uniform
  0.444). A 2-degree sun 20,000 times the sky: cosine 615, sun-only 3.2 (all bias), balance
  heuristic 0.68. A bright horizon: uniform 0.84, cosine 3.04, cos^3 32.7, cos^20 averaging 2.14
  against 6.63. (A sentence first said cosine finds the sun once in 1,600 samples — that is
  uniform's rate; cosine's is once in 948.)
* **M20 Variance.** Random sampling's slope -0.50; jittered -0.97 (smooth) and -0.74 (an edge),
  against theory's -1 and -0.75. A box filter over one-sample estimates: MSE minimal at radius 16,
  bias near the step 10 to 30 times its average.

The Hub interface test had hard-coded "16 maths days" and "Part 5 has none"; both now come from
the pages. The start page reads "Part 5 · Ray tracing — complete".

## Lesson 104 — Performance of tracing: complete — all 20 of Part 5's lessons written

frg/include/frg/TraceBudget.hpp: FitLinearCost, PredictMs, RaysFor, OptionMs, ChooseEffects —
measurements to settings. 13 tests (476 in all); 10 of 10 mutations caught; sanitizers clean.
Writing the reference exposed an ambiguity in the header's own tie rule ("the earlier options"
is undefined for two effects): now lexicographic, with a two-effect test that failed the old
reference. Measured on the course's device (tmp m104/build104a.cpp, build104b.cpp): tracing
0.31 ms fixed + 31.2 ms per million rays, R^2 0.9997 to 0.9999 over three runs; the filter pass
alone 3.88 ms against a one-ray trace's 1.37 ms; 1,184 / 4,928 / 65,984 triangles traced in
2.5 / 3.9 / 5.1 ms (fast trace) — fifty-six times the triangles, twice the time; fast build
built 4.5 to 20 times faster (0.9 / 3.1 / 40 ms against 18 / 27 / 180) and traced 0 to 7%
slower; size independent of the flag here, about 104 bytes per triangle. The app plans
Lesson 102's occlusion within 6 ms from that model with the reference ChooseEffects — one ray at
1 ms, four at 3, one filtered at 6, sixteen at 10 — and the verifier makes the engine choose
before it checks the frame against Lesson 102's pixels. 104 of 104 spec checks (76 specs).

**Corrected by this lesson's measurement:** Lesson 102's third harder problem said rays "usually
cost far more than reads", so a ray and a filter usually win. On the course's device the filter
cost nearly three times a one-ray trace. The answer now gives the measurement and says to time
both. **Also fixed:** RunTests' name cleanup left nested allocators in
std::vector<std::vector<...>> (both platforms now loop until none remain); lesson 104 first
cited Lesson 86 for the build-size query, which is Lesson 85's; and the maintainer verifier
verify_all_specs.sh exited 1 when everything passed and 0 when something failed — its last line
was `[ -n "$fail" ] && echo`. It now exits 1 exactly when a check fails.

## Lesson 103 — Where the seams show: complete

The shadow terminator: a 16 x 8 UV sphere (224 triangles) shaded with smooth normals, lit from
the side, and a small sphere 0.03 away casting a real contact shadow; shadow rays traced against
the flat triangles, measured against exact analytic spheres (tmp executor m103/build103.cpp; the
mesh's positions, normals and indices read in the shader by primitive index and barycentrics).
False-shadow pixels, coarse / fine (3,968 triangles): offset origin alone 60 / 8; flat shading
161 / 18; a big offset of 0.05 7 / 0 — but 17 pixels of the real contact shadow lost on the fine
sphere and the error doubled (6.0 to 12.5); Hanika's shift (Ray Tracing Gems II, 2021) 5 / 0,
error 0.24 on the fine sphere. Facet sag 0.019 (16 segments) against 0.0012 (64). The first scene
put the terminator on the silhouette and a threshold of 40 missed dim terminator pixels; both
were redesigned. A candidate shadow pixel turned out to be the small sphere's own dark side —
caught by tracing its camera ray in Python. shadertool learned
OpRayQueryGetIntersectionBarycentricsKHR (6024). 102 of 102 spec checks (75 specs).

**Cross-references audited.** Every "How it connects" citation on lessons 95 to 103 was printed
beside the cited lesson's real title. Two were wrong, both on lesson 103: "Lesson 26 — smooth
vertex normals" (26 is descriptor writes; 09 teaches interpolated normals) and "Lesson 85 —
primitive indices" (85 covers neither; 92 teaches barycentrics, and no lesson before 103 read a
mesh by primitive index — the page now says so).

## Lesson 102 — Traced ambient occlusion: complete

Lesson 97's scene at one occlusion ray per pixel, then filtered (tmp executor m102/build102.cpp,
two compute passes with a guide buffer — raw estimate, depth, surface identity — and a barrier
between them). Error against 1,024 rays: 16 rays raw 2.19 (lesson 97 measured 2.25 over the floor
alone — the harnesses agree); 1 ray raw 14.73; box radius 4 4.77, 12.11 near edges; edge-aware
radius 4 3.11, 7.10 near edges; edge-aware radius 8 3.64; fixed directions edge-aware 9.88 — a hard
one-sided shadow. Every configuration's mean 0.563 to 0.565, so the spec has no mean check. Spec
lesson102 on the filter shader: an arrow pixel a box filter darkens (230 to 212), a contact pixel
raw speckle cannot hit, a pixel on the side fixed directions shadow — chosen, after a first draft,
so each mistake fails only the check whose explanation is true of it. 100 of 100 spec checks
(74 specs).

## Lesson 101 — Traced reflections: complete

An upright arrow above a dark polished floor, seen at an angle; reflection rays from
OffsetRayOrigin, Schlick's Fresnel with F0 = 0.3 (tmp executor m101/build101.cpp, 128 x 128).
Measured, all silent to validation: reflect(-dir, n) — all 9,888 floor pixels flat dark, the
reflection gone; tmin 0 on the surface — 1,609 floor pixels saw themselves, concentrated at
grazing angles (far floor mean 76 to 53, near 54 to 52), image mean 0.365 to 0.349; no Fresnel —
far floor 76 to 59. Reading the committed hit's T, custom index or geometry index with no hit is
undefined (SPV_KHR_ray_query, quoted) — on the course's device it crashed the driver; the first
version of the shader did exactly that. Spec lesson101: exact pixels for the arrow, its reflection,
a far floor pixel and the sky, and a mean (0.352 to 0.372) set so each mistake fails only its own
check. 98 of 98 spec checks (73 specs). Also caught while building it: a replacement put a "//"
comment mid-line in the measuring program, commenting out both instances' bottom-level addresses;
the program then dereferenced MakeInstance's refusal — undefined behaviour that looked like "all
sky" and occasionally crashed. The program now checks the refusal.

## Lesson 100 — Traced shadow integration: complete

Traced shadow integration: frg/include/frg/ShadowRays.hpp — OffsetRayOrigin (Wächter and
Binder, "A Fast and Robust Method for Avoiding Self-Intersection", Ray Tracing Gems 2019,
chapter 6, with its published constants), MakeShadowRay, ChooseShadowedLights. Measured on the
CPU before it was written, 20,000 rays per scale: a tmin of 0.001 re-hit the ray's own triangle
0.185% of the time at 1,024, 19.9% at 16,384 and 39.9% at 65,536; the offset origin with tmin 0,
never. 12 tests (461 in all); 8 of 8 mutations caught — after one test was strengthened: it
compared tmax with the light's distance from the surface point, not from the offset origin, and
a tmax reaching the light passed it; sanitizers clean.

**Found while adding it — the most consequential bug since RunTests' lesson list:** lessons 75,
76, 80, 82, 85, 89, 90, 94, 95 and 99 named their test suite "Lesson NN", where RunTests filters on
"LNN". `RunTests 94` ran no tests, printed "0 of 0 passing" and exited 0. (Progress recorded
nothing for an empty run, so no lesson was falsely ticked.) Every check had missed it: the
reference suite runs unfiltered, the learner build stops at link time, and the interface test
filtered with the same wrong name. Now: the suites are named LNN; an empty run prints why and
exits 2; check_learner_build.sh fails if any test file's suite is not named for its lesson.

**The app, measured — and it overturned the lesson's premise** (tmp executor m100/build100.cpp,
128 x 128, a low light so the arrow 0.1 above the floor casts a long shadow). At world offsets
0, 1,024, 16,384 and 65,536: the fixed tmin of 0.001 never re-hit a surface on the course's device,
unlike the plain-float CPU test (0.185%, 19.9%, 39.9%). The offset never re-hit one either — but
its lift (256 float steps: 0.031, 0.5 and 2.0 units) shifted the shadow at 1,024 (73 pixels gained,
132 lost, all at its edge) and erased all 364 of its pixels at 16,384 and 65,536. A first count had
called edge shifts "acne"; the count excluding pixels within 2 of any edge found none. So the
engine gained OffsetLift and LargestMagnitudeFor (4,096 for a 0.1 contact distance; 3 more
mutations caught, 11 of 11), and the lesson teaches camera-relative rendering as the fix that
holds everywhere. The spec checks the scene rebased on the camera; rendered far out, the long
shadow's pixel fails. shadertool learned OpBitcast (124). 96 of 96 spec checks (72 specs).

**Brace bug in the page scripts.** Harder-problem answers for lessons 95 to 100 were written as
plain Python strings containing doubled braces meant for f-strings, so their C++ showed "{{" and
"}}" — `for (int n : {{4, 16, 64}}) {{` — and lesson 100's judgement table showed "{TAB}". All
made single (18 in all); doubled braces on lessons 25, 30, 62, 68 and 75 are legitimate nested
C++ initialisation and were left. Also: TestMain's new empty-run message passed a stray printf
argument, which -Werror refused.

**Three-digit lessons.** Test100 is the first three-digit lesson. RunTests (both platforms)
read two characters after "Test", so it listed lesson 10 twice and could not reach 100; the
learner-build check likewise; and check_prose, make_site_index, navigation (twice),
sync_check_tables, make_start_page and the Hub interface test read a page's first two characters.
All now read every digit, and RunTests lists lessons in numeric order (a file listing puts Test100
before Test10). The Windows script cannot be run here: VerifyWindows.bat should be rerun.

**Checks tables hid tolerances.** sync_check_tables.py showed "pixel (x, y) is rgb(...)" for every
pixel check, so lesson 97's deliberately loose halo check (tolerance 35) read as exact. Tolerances
above 5 are now shown; 17 tables regenerated.

## Lesson 99 — Hybrid pass orchestration: complete

Hybrid pass orchestration: frg/include/frg/HybridFrame.hpp — ReadScope, WriteScope,
PlanHybridBarriers, ValidateHybridBarriers — the barriers acceleration structures need between
a frame's builds and its traces from fragment, compute and pipeline passes. Every rule quoted
from the specification before it was written: a build's structures in the
ACCELERATION_STRUCTURE_BUILD stage with ACCELERATION_STRUCTURE_READ or _WRITE; its input
buffers, instance data included, in that stage with SHADER_READ; and — from the registry
(vk.xml `<syncaccess>`), since the synchronization chapter's prose names only the ray tracing and
build stages — ACCELERATION_STRUCTURE_READ supported in every shader stage, so a fragment
shader's ray query reads in FRAGMENT_SHADER. 14 tests, 449 in all, including a property test
that the planner's barriers validate over 300 random frames; 11 of 11 mutations caught, each by
the test written for it; sanitizers clean.

The app, measured (tmp executor m99/build99.cpp, 128 x 128): two frames in one command buffer —
copy instances, build the top level, a fragment ray-query pass, a compute ray-query pass — with the
arrow moving, every barrier from PlanHybridBarriers (5 for two frames), recorded with
vkCmdPipelineBarrier2. With the validation layer for Vulkan 1.3.275 and synchronization validation
on: the ray tracing stage for the fragment query (engine: 2 problems), SHADER_READ for traces (4),
no wait for the previous frame's traces (2) — synchronization validation silent on all three, and
the pictures identical; every barrier removed (engine: 11) — synchronization validation found 1
hazard, on the instance buffer's copies, and none of the ten on the acceleration structure. On this
layer and device the engine's validator is the only witness. The page says so with the layer
version, and asks the learner to rerun with their newer SDK (1.4.357) through a --mistake option
the assignment adds. The spec checks the scene and the one ordering mistake a picture shows —
stale instances: a pixel lit where the first frame's shadow was. 94 of 94 spec checks (71 specs).
Caught before shipping: the spec's "methods frag" is not a valid stage for methods (fragment is the
default) and failed both checks; and the page promised the app's --mistake modes before the
assignment asked for them.

## Lesson 98 — When inline beats a pipeline: complete

Lesson 95's scene traced both ways in one process (tmp executor m98/build98.cpp): the pipeline
(7 shader modules, 69 lines; 7 groups; a 288-byte binding table) and one compute shader with ray
queries (40 lines; no groups, no table). The frames are identical — 0 of 4,096 pixels differ — and
identical to Lesson 95's. Timed on llvmpipe, one CPU thread, five runs: pipeline creation 7.2 to
10.3 ms against 5.0 to 7.0 ms inline; a 64 x 64 frame 0.31 to 0.36 ms against 0.25 to 0.28 ms. The
page says plainly that a software device's timings do not carry to a GPU, and does not claim a
crossover it could not measure: finding it on the learner's GPU is H1. shadertool learned
OpRayQueryGetIntersectionGeometryIndexKHR (6022). Spec lesson98: Lesson 95's pixels, since the
pictures are the same, and three instructions. 92 of 92 spec checks (70 specs).

## Lesson 97 — Ray queries from a compute shader: complete

No rasterisation: a camera ray query per pixel (the closest hit), then sixteen cosine-weighted,
per-pixel-rotated, stratified occlusion queries — ambient occlusion of a floor under an arrow.
Measured (tmp executor m97/build97.cpp, 128 x 128), all silent to validation: tmin 0 speckled
everything and moved the mean from 0.563 to 0.533 (bias); fixed directions drew ghost copies of
the arrow at 4 rays (RMSE 7.7 against 6.2 rotated); a radius of 100 widened the halo; first-hit
termination on the camera ray changed 0 pixels here — luck, which the page says. Error against
1,024 rays: 6.16, 2.25, 0.76 at 4, 16, 64 rays, times sqrt(N) falling (12.3, 9.0, 6.1) —
stratification beats 1/sqrt(N); the mean stays 0.563 at every count. Spec lesson97: exact checks
only where nothing occludes, a loose one on the halo (tolerance 35), and a mean check (0.555 to
0.572) that catches the bias; 4 and 64 rays pass it. shadertool learned
OpRayQueryGetIntersectionTKHR (6018). 90 of 90 spec checks (69 specs). Caught before shipping: the
page credited stratification to maths day M3, which does not cover it — M16 does.

## Lesson 96 — Ray queries from a fragment shader: complete

A rasterised backdrop whose fragment shader asks a ray query for shadows; the arrow's head
opaque, its shaft non-opaque and cut into stripes by the same object-space rule the rasteriser
uses, so the shader confirms only solid candidates. Measured on the course's device (tmp
executor m96/build96.cpp, 128 x 128): never confirming — the shaft's shadow gone (154 pixels to
0), silent; gl_RayFlagsOpaqueEXT — the shadow solid (154 to 294), silent; the origin without its
depth — every shadow gone, silent; Proceed once — no change in this scene (no ray meets two
candidates), and 24 pixels lost with a second cut-out layer (414 to 390), silent; the structure
visible to the vertex stage only — every shadow gone, VUID 07988; the rayQuery feature disabled —
a correct picture, VUID 08740. shadertool learned OpRayQueryTerminateKHR (4474),
OpRayQueryConfirmIntersectionKHR (4476) and OpRayQueryGetIntersectionTypeKHR (4479), checked
against the grammar. Spec lesson96: 7 pixels and 3 instructions; each visible mistake fails its
own check. 88 of 88 spec checks (68 specs).

## Lesson 95 — Hit records for a scene: complete

Hit records for a scene: frg/include/frg/HitRecordPlan.hpp — PlanHitRecords, ValidateHitPlan,
RecordFor, HitGroupsFor, and the given HardwareHitRecordIndex. Every limit is from a
specification, quoted before it was written: the hit record rule (Vulkan, "Hit Shaders"); only
the 4 least-significant bits of SBT Offset and SBT Stride are used (SPV_KHR_ray_tracing), so at
most 16 ray types; instanceShaderBindingTableRecordOffset is 24 bits (Vulkan, acceleration
structures). 13 tests, 435 in all; 11 of 11 mutations caught, each by the test written for it;
sanitizers clean; from an empty frg/src it lists exactly the four functions to write.

Also: RunTests.sh's list of functions to write deleted every <...>, so a parameter printed as
"std::vector > const&". It now shortens std::string, allocators and span extents first, then
collapses template arguments only before :: — 181 names from a real build, none mangled.

The app, measured on the course's device (tmp executor m95/build95.cpp): an arrow of two
geometries, a copy sharing its block, a backdrop tracing ray type 1 — offsets 0, 0, 4, six
records. Four mistakes, none reported by the validation layer: stride 1 in every trace drew
both shafts black (they read the head's shadow record) and lost the shafts' shadows (89 → 82
shadowed pixels); offsets planned without the ray types gave the backdrop offset 2 — the
shaft's camera record — so the backdrop drew yellow and no shadows were traced; the shadow ray
at sbtRecordOffset 0 lit all 89 shadowed pixels; unshared blocks gave the same picture with 10
records instead of 6. Spec lesson95: 6 pixels + the backdrop's OpTraceRayKHR; each mistake
fails its own check, the unshared frame passes. 86 of 86 spec checks (67 specs).
Also: the Hub's interface test had its expected counts written in (110 rows, 39 engine
lessons) and failed on the new lesson; it now derives them from the pages.

## The third VerifyWindows report — all sixteen steps pass

Windows 11 (10.0.26200), Visual Studio Build Tools 2022 (MSVC 14.44), Vulkan SDK 1.4.357.
shadertool built with MSVC and the bundled GLFW on its first real attempt and checked lesson 02,
4 of 4; RunTests built all 39 engine lessons with cl; the course helper built, OpenCourse.bat
served, and recording worked. The Windows path is verified end to end for the first time.

## The second VerifyWindows report

Every fix from the first report confirmed on Windows: CheckSetup exits 0, FindCompiler names
cl, RunTests lists all 39 engine lessons and builds them with cl, `operator<=>` prints whole,
lesson 99 is "not written yet", the recording is small, and OpenCourse.bat itself serves.

Its new step 16 found that **shadertool had never been able to build on Windows**: its CMake
file required an installed GLFW, which Windows does not have, so no shader lesson could be
checked there. Now GLFW 3.4's source is bundled (shadertool/third_party/glfw, zlib licence,
trimmed to the library) and built when none is installed; on Linux the package is asked for,
with the command. Read before the next report: shadertool used popen, pclose and getpid from
unistd.h, none of which MSVC has — now _popen, _pclose and _getpid on Windows, with the command
wrapped in the outer quotes cmd.exe /c strips. And shadertool.bat sent its build output to nul,
where MSVC's compile errors go — a failed build would have said nothing; it now keeps the log
and prints the error lines. Built with the bundled GLFW here: lesson 02, 4 of 4.

## Known corrections

I claimed the engine lessons compile without Vulkan. That was wrong: two headers
use Vulkan types, and I only believed otherwise because the headers sit in
`/usr/include` on the machine I write on, so it worked there by accident. The
scripts now pass the SDK's include directory and the docs say it is required.

Two Windows scripts also had a batch trap where `%errorlevel%` inside
parentheses is substituted at parse time rather than at run time, so a check
after a `call` saw a stale value. Both now use `goto` and `if errorlevel`.

## Not done

| Thing | State |
|---|---|
| Engine lessons 15 and 20 | Headers exist. Pages and tests do not. Both need a device, which lavapipe now makes testable. |
| Shader lessons | **All 12 converted.** Eight have automated specs; 13, 14, 18 and 19 are measurement and reading exercises producing a written answer, because there is no picture to check. |
| Maths days M01-M04 | **Expanded to full days.** Four parts each, roughly an hour apiece, with 10-11 worked problems per day. |
| Windowed path in shadertool | Compiled and reviewed, never executed. Needs a display, not just a driver. |
| `protected:` anywhere in FRG | Absent. Nothing uses inheritance; every class is `final`. A design choice I made without asking. |

## What the runner tells you

```
RunTests.bat list     which lessons have tests, and which engine lessons exist
RunTests.bat 11       says lesson 11 has no tests yet, rather than failing oddly
RunTests.bat 4        points you at the shader spec instead
RunTests.bat 1        actually runs
```

## Order of remaining work

1. Shader lessons 07, 08, 09 and their specs.
2. Shader lessons 12, 13, 14, then 17, 18, 19.
3. Engine lessons 05, 06, 10, 11, 15, 16, 20 with tests.
4. Maths days expanded.

Roughly five more deliveries at the current standard.
