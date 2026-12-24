# FRG — a six-part GPU course

**Six parts, all written: 154 lessons and 24 maths days.** `SYLLABUS.md` names every
lesson in order and `ROADMAP.md` gives the reasoning behind each part. Each part was
written against the ones before it, so its callbacks point at things you have actually
built, and every lesson's tests, specs and apps are checked against a reference before it
ships — `STATUS.md` records how.

# The lessons

One reading order, five kinds of work, which do not block each other.

**Shader lessons** — 24, in Parts 1 and 2, on shaders and the GPU execution model, run on
`shadertool`, which is built and works today. Each is checked by a spec.

**Engine lessons** — 74, building FRG, a small Vulkan library in C++, test first. This is
where the C++ happens.

**App lessons** — 51, from Part 3: you write an application, `main.cpp` and every shader,
on your own engine, and `RunApps` checks it.

**Testing lessons** — 5 (Lessons 52, 53, 54, 72 and 113): you write the tests, and
`JudgeTests` judges them.

**Maths** — four full days a part, deliberately broader than graphics maths.

151 of the 154 lessons open with a warm-up, a fixit: a program with a bug in it, run with
`FixIt`. Each chapter ends with a review page.

## Setting up

**On Windows**, read `WINDOWS-SETUP.md`: three installs, and no Developer Command Prompt needed; the scripts locate
Visual Studio themselves. **On Linux**, read `LINUX-SETUP.md`: one command installs everything. Both end with the check
to run when something fails: `CheckSetup`. Every script here has a `.bat` for Windows and a `.sh` for Linux, which take
the same options: `TestEngine.bat 5` is `./TestEngine.sh 5`.

## Start here

Double-click `OpenCourse.bat`, or run `./OpenCourse.sh` on Linux. It serves the
course on this machine only and opens your browser where you left off — the same page
and section — or, the first time, at the first lesson. Keep its window open while you
work.

Open the course folder in **VS Code** too, and accept its recommended extensions. Then
**Ctrl+Shift+B** runs the right checks for the file you are editing, and failures appear
in the Problems panel with a link to the line.

On any page, **Ctrl+K** (or the ☰ button) opens a search of every page and the whole
course as a tree.

## Pace

A part is four or five chapters. A chapter is four to eight sessions, one lesson each, in
order; then the chapter's review page; then, after each of a part's first four chapters, a
maths day. Take a chapter at whatever pace it needs; nothing is tied to a calendar.

See `TODO.md` for what is left, `SYLLABUS.md` for every lesson named and sequenced, `ROADMAP.md` for the reasoning behind each part, and `STATUS.md` for what is built.

New to the shader checks? `USING-SPECS.md` walks through the loop.

## Tracking progress

Lessons tick themselves. When `TestEngine` passes every test of a lesson, when
`shadertool --check` passes every check of a spec, or when `RunApps` passes all five
stages, the tool records it in `progress/`, and the lesson turns **green** — on its own
page, in the Ctrl+K tree, on the map and in the Hub, within a few seconds. Lessons with
nothing to run, and maths days, have a **Mark complete** button on their page.

If a later run breaks a lesson that passed — your code changed, or a shared change broke
an earlier lesson — it stays ticked but turns **red**, and its page shows exactly what
failed: each failing check, expected against actual, a link that opens the line in VS
Code, and the command to rerun. Fix it, rerun, and it turns green again.

`HUB.html` shows every lesson's state in one place, with your code for each as it was when
its checks last ran: *view* shows it on the page, and the file name opens it in VS Code.

Progress lives in the course folder, in `progress/` — not in the browser — so it survives
a browser change, and you can keep or commit it. Opened as a plain file without
`OpenCourse`, the pages still work, but keep ticks in the browser and cannot see the
tools' results.

The plan is tied to chapters and sessions rather than dates, so a chapter that takes
ten days is still that chapter.

## Everyday commands

```
OpenCourse.bat            the course in your browser, where you left off
frg\TestEngine.bat 1        run one lesson's tests
frg\TestEngine.bat 1 upto   that lesson and everything before it
frg\TestEngine.bat list     which lessons have tests
frg\build.bat             build your app in frg\app
frg\run.bat               build it and run it
frg\CheckSetup.bat        report what is installed, when something breaks
frg\Review.bat            read your code the way a reviewer would
shadertool.bat --file x.frag        run a shader
shadertool.bat --file x.frag --check shader-specs\lesson04.spec
RunApps.bat 62             build and check one app lesson
FixIt.bat 11a              run a lesson's warm-up
JudgeTests.bat 52          judge the tests you wrote in a testing lesson
clean.bat                  remove build output
clean.bat --dry-run        show what that would remove
```

In VS Code, Ctrl+Shift+B runs whichever of these fits the file you are editing.

## Layout

```
shadertool/     the shader runner. built, verified, don't edit it
frg/            the engine you build: headers in include/<Module>/, your code in src/<Module>/, the tests
lessons/        the 154 lesson pages
math-weekends/  the 24 maths days
apps/           the app lessons' assignments, from Part 3
shader-specs/   the shader lessons' specs
testing/        the testing lessons' folders (your MyTests.cpp in each)
fixit/          your copies of the warm-ups' programs, made by FixIt.bat
originals/      the course's versions of the fixits and MyTests.cpp files
reviews/        the chapter reviews and surprise recall pages
reference/      the debugging playbook and the glossary
NOTEBOOK/       yours: the written work
progress/       your results, written by the tools
```

## How the engine track works

The engine's headers ship complete, in `frg/include/`, one folder per module; each states
its contract in the comments above its declarations. Your code goes in the same module's
folder under `frg/src/`. The tests in `frg/tests/` are the specification, and each one
that fails says why it matters and gives a hint.

```
cd frg
TestEngine.bat 1
```

On day one that ends like this, which is correct. Make them pass.

```
  1 of 12 passing.  11 waiting for functions not written yet.


Not implemented yet: lesson 01 needs 9 functions.
```

Every test in Lesson 01 is pure logic: no GPU, no driver, no loader. That is not a
limitation of the tests, it is a property of the design, and the reason the
design is worth copying.

## Three tools, three jobs

| Tool | What it checks | Which parts |
|---|---|---|
| `shadertool.bat` | a shader, rendered by somebody else's engine | 1 and 2 |
| `frg\TestEngine.bat` | the engine library, function by function | 1 to 6 |
| `RunApps.bat` | your app and your shader, together | 3 onward |

Parts 1 and 2 build the pieces and check each one against a contract.
Shadertool exists because the engine cannot present yet — it is scaffolding.

From Part 3 the app lessons are applications: your engine, running your shader.
`RunApps.bat 62` builds the engine, builds the app, checks the shader's method,
runs the app, and checks what it drew — five stages, reported separately, so a
failure names the layer rather than the symptom.

Keep using shadertool for the Part 1 and 2 specs. The rendering from Part 3
is yours.

## Reference

- `reference/debugging-playbook.html` — symptom to cause, with the distinguishing measurement
- `reference/glossary.html` — 35 terms, what they mean rather than what the spec says
- `docs/NOTES.html` — how to take notes: the notebook template, and highlight-and-ask; read it before lesson 01
- `docs/QUESTIONS.html` — every question you asked on a page, with a link back to its passage
- `NOTEBOOK/README.md` — what the files in `NOTEBOOK/` are for
- `NOTEBOOK/review-log.md` — Review.bat findings you disagreed with, and why

## Verifying the scripts

`VerifyWindows.bat` runs every script in the course, in twenty-seven steps, and writes
`windows-report.txt`. Each test in it says what to expect; when a script misbehaves, compare its output
with that, and see `docs/WINDOWS-SETUP.md`, "If something still fails".
It last ran on 3 December 2026, on Windows 11 with MSVC 19.51 and lavapipe, a CPU
standing in for the GPU. `VerifyLinux.sh` is its Linux twin: the same twenty-seven tests, and `linux-report.txt`.

It changes nothing you wrote and records nothing in `progress/`. It builds what it
runs, into build folders (`frg\build`, `shadertool\build`, `tools\course\build`, and the
`Build` folders of the two apps and the `build` folder of the fixit it runs) and beside
the practice and cooperative-matrix programs; its scratch files go to `%TEMP%`. Besides
those it writes that one text file and shadertool's check picture `.frg_check.png` in this
folder. The report contains your Windows version, this folder's path,
the paths of any compilers found, and the scripts' output.
