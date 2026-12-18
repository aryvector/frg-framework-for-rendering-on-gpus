# What is left

Rewritten on 10 November, when the previous version was found still to describe the course of 28 September ("125
lessons", "147 of 147"), and brought up to date on 11 and 12 November, 29 November and 4 December. STATUS has the
detail and the history; this is the short list.

## Open

| # | What | State |
|---|---|---|
| 1 | **GPU tests the AMD RX 9070 XT skips.** The fifth Windows run skipped 8, the sixth 7 (Lesson 101's now runs). Lesson 79 now shares memory through an NT handle on Windows: its engine has ExportMemoryWin32 and ImportMemoryWin32, and three of its four sharing tests run there; the fourth imports a pipe's file descriptor, which the test does not make on Windows. Lessons 23 and 45 need features the card lacks or has. | Lesson 79's Windows half compiled with MinGW, not yet run on Windows |
| 2 | **Review.bat on Windows.** Finds clang-tidy without PATH too (not yet tried that way: the sixth run found it on PATH), and reviews the reference engine (VerifyWindows test 27); the sixth run counted 3178 suggestions in the Vulkan SDK's own headers, which it now reads as system headers. | Ran on Windows on 3 December (VerifyWindows test 27, clang-tidy found on PATH): 253 suggestions on the reference engine, none in the SDK's or third_party's headers |
| 3 | **A second independent review of every lesson.** | Not run, by the course owner's choice (8 November) |
| 4 | **Topics no lesson teaches**, found by searching every lesson on 10 November: shadow maps, HDR with tone mapping and bloom, temporal anti-aliasing, skinning, clustered lighting, screen-space effects, loading glTF models, particles, text and debug overlays, AMD's profiling tools. | Set aside for now (10 November) |
| 5 | **The engine's module layout on Windows.** Headers in `frg/include/<Module>/`, your code in `frg/src/<Module>/` (11 November); the Windows scripts were changed for it. | Ran on Windows on 3 December (VerifyWindows): the engine's tests and the reference apps build from the module folders |
| 6 | **Lessons 132 to 154 in the fourth shape.** Lessons 01 to 29 were rewritten in it on 29 November, 30 to 40 on 4 December, 41 to 50 on 7 December, 51 to 70 on 8 December, 71 to 75 on 13 December, 76 to 80 on 14 December, 81 to 90 on 15 December, 91 to 101 on 16 December, 102 to 121 on 17 December, 122 to 131 on 18 December; 132 to 154 keep the third edition's pages until each is converted. | Lessons 01 to 131 done; 132 on, a few lessons at a time, each batch started by the course owner |
| 7 | **Every page on Windows.** Since 3 December each lesson's outputs are measured again with MSVC on lavapipe, and its commands made Windows commands, about ten lessons at a time. | Lessons 01 to 131 done and reviewed (3, 4, 7, 8, 13, 14, 15, 16, 17 and 18 December); 132 to 154 not started |

## Known limits, stated where they matter

- Windows only, since 3 December 2026: tested on Windows 11 with MSVC 19.51 (Visual Studio 2026), the Vulkan SDK 1.4.357
  (validation layer 1.4.357) and lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`. Lessons 01 to 131 show runs made there (76 and 79 on an AMD Radeon RX 9070 XT).
  Lessons 132 to 154 are not redone yet: they quote runs made before the move.
- Real hardware: one AMD RX 9070 XT, with MSVC 14.44 and SDK 1.4.357. NVIDIA and Intel are not planned.
- Timings come from the machine they were measured on.

## Done

- **154 lessons**, five of them testing lessons (52, 53, 54, 72, 113), and **24 maths weekends**; 155 fixits,
  27 chapter reviews and 12 recall pages (rebuilt from the fixits and the numeric questions, 12 November), 51 app
  assignments, 41 shader specs for the 24 shader lessons.
- **The fourth shape, Lessons 01 to 131** (01 to 29 on 29 November, 30 to 40 on 4 December, 41 to 50 on 7 December, 51 to 70 on 8 December, 71 to 75 on 13 December, 76 to 80 on 14 December, 81 to 90 on 15 December, 91 to 101 on 16 December, 102 to 121 on 17 December, 122 to 131 on 18 December): an idea is opened before
  it is built (what it is for, where it sits, one unit followed through with numbers); a build step is a trace of code that calls the function, the contract
  in two lines, further cases, "By hand" questions, then "When you are stuck" (questions, then my code, each held).
  Every code block on these pages is run by its lesson's traces, or listed there with the reason it cannot be (a
  Windows command, GLSL that its own script renders). The shader lessons among them keep their guided steps
  or "Work it out"; in the app lessons (56, 57, 58) every build step, the shader's too, is in this shape.
- **The third edition's shapes, Lessons 132 to 154** (agreed 11 November): engine and testing lessons' build steps give the job, the idea, a
  figure, the rules and what the tests check, with a hint, the pseudocode and my code held; shader Lessons 02 to 08 end
  with "Your turn", and from Lesson 09 Part 3 is "Work it out"; app lessons are assignments from scratch, judged by
  `RunApps`.
- **The engine's tests**: 1250 of 1250 against the reference engine on lavapipe (12 November); 1228 of 1228 on the AMD
  RX 9070 XT (7 skipped), sixth Windows run, 11 November, when the suite was smaller.
- **Verified on Windows** (VerifyWindows, sixth run, 11 November): every script, the engine's tests 1228 of 1228 (7
  skipped), the reference apps and the exerciser (56 of 56), every spec (25 of 25), Lesson 153's cooperative path,
  shadertool's window and hot reload, and Review.bat running clang-tidy on the reference engine (found on PATH).
- **One independent review of every lesson**, every finding fixed or answered with evidence.
- **Engine names in the text** — tools/check_api_names.py: every engine name a page mentions exists and is public.
