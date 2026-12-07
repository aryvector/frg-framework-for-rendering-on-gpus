# FRG: Framework for Rendering on GPUs

This repo holds a self-study course in GPU programming with Vulkan and C++ on Windows, and the maintainer files that
build and check it. Over 154 lessons you build FRG: a small Vulkan library in C++, written test first. You also
write shaders, then applications that run on your own library, and tests.

The course has six parts. Each part's map entry says what you can do at its end:

| Part | Title | At the end you can |
|---|---|---|
| 1 | Vertex to pixel | write shaders without looking things up, predict roughly how the GPU runs them, own a small Vulkan library |
| 2 | Materials and the frame | render a textured, normal-mapped, physically lit scene through your own swapchain every frame |
| 3 | Compute, async, and memory in earnest | write compute shaders you can tune, and reason about synchronisation |
| 4 | GPU-driven rendering | move the decision of what to draw onto the GPU, and know when the fixed-function path still wins |
| 5 | Ray tracing | build acceleration structures, write every ray tracing shader stage, mix tracing with rasterisation |
| 6 | Path tracing and what comes after | write a path tracer that converges, say why it converges, and denoise what remains |

![A low-poly red sphere on black, lit from the upper right, with a white highlight](course/lessons/images/09-step-9.png)

*Lesson 09's finished picture: what your fragment shader draws when the lesson is done. A low-poly sphere lit with
ambient light, a diffuse term and a specular highlight, rendered by shadertool on lavapipe. File:
`course/lessons/images/09-step-9.png`.*

## Contents

- [Start here](#start-here)
- [Requirements](#requirements)
- [What is in the repo](#what-is-in-the-repo)
- [How the course is organised](#how-the-course-is-organised)
- [The scripts](#the-scripts)
- [How to work through a lesson](#how-to-work-through-a-lesson)
- [The hub](#the-hub)
- [The reference bundle](#the-reference-bundle)
- [Status and how batches land](#status-and-how-batches-land)
- [Troubleshooting](#troubleshooting)

## Start here

1. Install Visual Studio Build Tools, CMake and the Vulkan SDK ([Requirements](#requirements)).
   `course/docs/WINDOWS-SETUP.md` gives each step. After installing the SDK, open a new terminal.
2. Clone the repo and go into it; the commands below start there. They run in a plain Command Prompt. You do not need
   a Developer Command Prompt: the scripts find Visual Studio themselves.

   ```
   git clone https://github.com/aryvector/frg-framework-for-rendering-on-gpus.git
   cd frg-framework-for-rendering-on-gpus
   ```

3. Check the machine:

   ```
   cd course\frg
   CheckSetup.bat
   ```

   It reports what is installed and what is missing.
4. Open the course: double-click `course\OpenCourse.bat`. It serves the course on this machine only (port 8123, or
   the next free one) and opens your browser at the first lesson. Next time it opens where you left off. Keep its
   window open while you work. The map of the whole course is `course/START-HERE.html`.
5. See the shape of the work. In `course\frg`, run `TestEngine.bat 1`. It builds, then lists the functions Lesson 01
   expects you to write.
6. Read `course/docs/NOTES.html` (how to take notes), then Lesson 01: `course/lessons/01-unique-handle.html`.
7. Write, run, repeat until Lesson 01 turns green.
8. Optional: install clang-tidy ([Requirements](#requirements)), then run `Review.bat` in `course\frg` to have your
   code read the way a reviewer would.

You can open `START-HERE.html` as a plain file. The pages still work, but they keep ticks in the browser and cannot
see the tools' results. Open the `course` folder in VS Code too: Ctrl+Shift+B runs the checks for the file you are
editing.

## Requirements

The course runs on Windows only. Lessons 01 to 40 were measured on one machine, with the versions below.

| What | Version the course was run with | Used by |
|---|---|---|
| Windows | Windows 11 | everything |
| Visual Studio Build Tools, workload "Desktop development with C++" | MSVC 19.51 (Visual Studio 2026 Build Tools) | every script: the scripts build with `cl` only |
| CMake, added to PATH | 3.20 or newer | `shadertool`, and the course helper that `OpenCourse.bat` runs and that records your results |
| Vulkan SDK | 1.4.357 (validation layer 1.4.357, glslangValidator 16.4.0) | `TestEngine.bat` from Lesson 01 (headers, `vulkan-1.lib`), `shadertool`, the apps |
| A Vulkan driver | Vulkan 1.3 or newer; the course used Mesa 25.2.8's lavapipe | picture checks, engine tests that call Vulkan, the apps |
| clang-tidy (LLVM), optional | not recorded | `frg\Review.bat` only |
| RenderDoc | the practice page names RenderDoc 1.x panels | the frame-debugger practice only |

Notes:

- The engine's tests and the apps build without CMake.
- The SDK installer sets `VULKAN_SDK` and puts the SDK's tools on PATH. The scripts use `VULKAN_SDK` for the headers,
  `vulkan-1.lib` and shaderc (runtime shader compilation from Lesson 21), and find `glslangValidator` and `spirv-val`
  on PATH.
- Without a GPU, use lavapipe: the mesa-dist-win builds of Mesa for Windows include it. Point the Vulkan loader at its
  `lvp_icd.x86_64.json` with the `VK_DRIVER_FILES` environment variable.
- GLFW is bundled in `course/shadertool/third_party/glfw`. You do not install it.
- Lesson 153's check, `course/tools/verify/coopmat/VerifyCoopMat.bat`, needs SDK 1.3.255 or newer.

### Which parts need a GPU

- Lesson 01's tests are pure logic and need no GPU. `TestEngine.bat` still needs the SDK from Lesson 01: it compiles
  against the Vulkan headers and links `vulkan-1.lib`.
- From Lesson 05 your engine calls Vulkan, so the engine tests also need a Vulkan driver.
- A shader spec has two kinds of check. Method checks read the compiled SPIR-V and need no GPU. Image checks render
  your shader offscreen and need a Vulkan device; Lesson 02 says the software one counts.
- An app lesson runs your app (stage 4 of `RunApps.bat`), so it needs a Vulkan device.

Every run quoted in Lessons 01 to 40 used lavapipe, Mesa's Vulkan implementation on the CPU. It names itself
`llvmpipe (LLVM 21.1.7, 256 bits)`. It is a full Vulkan driver that runs real command buffers on the CPU. No hardware
GPU was used for those lessons. Pages say so where a number would differ on a real GPU.
lavapipe has known limits: see [Troubleshooting](#troubleshooting).

## What is in the repo

Git tracks three folders and three files: `course/`, `reference/`, `hub/`, `README.md`, `.gitignore` and
`.gitattributes`.

```mermaid
flowchart LR
    root["repo root"] --> course["course/<br/>the course you work in"]
    root --> ref["reference/<br/>maintainer bundle: answers and checks"]
    root --> hub["hub/<br/>FRG Hub, the desktop app"]
    course --> pages["lessons/ math-weekends/ reviews/<br/>practice/ catalogues/ docs/"]
    course --> code["frg/ the engine you build<br/>Apps/ the apps you write"]
    course --> tools["shadertool/ shader-specs/<br/>fixit/ testing/"]
    course --> yours["NOTEBOOK/ progress/<br/>your written work and results"]
    ref --> src["lessons/NN/ page sources<br/>and answers"]
    ref --> kit["lessonkit/ tools/<br/>page builder and shipping"]
    ref --> refeng["engine_reference/ reference_apps/<br/>the reference engine and apps"]
```

`.gitattributes` stores every file byte for byte (`* -text`): `.bat` files keep their CRLF line endings, and pictures
stay binary. `.gitignore` leaves out build output and your personal progress: `progress/results/`,
`progress/manual/`, `progress/session.json` and `NOTEBOOK/annotations/` stay on your machine.

## How the course is organised

### Lessons and the work they ask for

All 154 lessons are in `course/lessons/`, one page each, named `NN-title.html`. There are five kinds of work:

| Kind | Count | You write | Checked by |
|---|---|---|---|
| Shader lessons (Parts 1 and 2) | 24 | a shader | `shadertool.bat --check` against a spec in `shader-specs/` |
| Engine lessons | 74 | the engine's functions, in `frg/src/` | `frg\TestEngine.bat` |
| App lessons (Part 3 on) | 51 | two apps each, 102 in all, in `Apps/NNa` and `Apps/NNb` | `RunApps.bat` |
| Testing lessons (52, 53, 54, 72, 113) | 5 | the tests, in `testing/NN-*/MyTests.cpp` | `JudgeTests.bat` |
| Maths days | 24 | written work | nothing to run: a Mark complete button |

151 of the 154 lessons open with a warm-up called a fixit, run with `FixIt.bat`. Most fixits are a program with a bug
in it; a few ask you to write a test.

A part is four or five chapters. A chapter is four to eight sessions, one lesson each, in order. Then comes the
chapter's review page, and after each of a part's first four chapters a maths day. Twice a part, a surprise recall
page brings back fixits from lessons further back. Nothing is tied to a calendar.

### Folders in `course/`

| Folder or file | What it holds |
|---|---|
| `START-HERE.html` | the map: every part, chapter and lesson, the day-one steps, and which command does what |
| `HUB.html` | every lesson's state in one place, with your code as it was when its checks last ran |
| `lessons/` | the 154 lesson pages; `images/` holds their pictures; `renders/NN/` holds what Lesson NN's measuring programs printed |
| `frg/` | the engine: 101 headers in 21 module folders under `include/`, plus one umbrella header per module, shipped complete; your code under `src/<Module>/`; the tests in `tests/`; a sample app in `app/main.cpp`; `HEADERS.md` lists every header |
| `shadertool/` | the shader runner the shader lessons use. You do not edit it; `shadertool.bat` builds it on first use |
| `shader-specs/` | 41 specs: what each shader lesson checks, plus the textures they use |
| `Apps/` | per app: `README.md` (the assignment) and `expected.spec` (what it must draw); your code goes in `Source/` |
| `fixit/` | the warm-ups' programs, one folder per fixit (`11a-...`), each with a `fixit.txt` naming its kind |
| `testing/` | the five testing lessons: `MyTests.cpp` (yours), `judge.txt`, the correct `subject/` and the `planted/` bugs |
| `reviews/` | 27 chapter reviews and 12 surprise recall pages |
| `math-weekends/` | the 24 maths days, `M1` to `M24` |
| `practice/` | the frame-debugger practice: a scene with eight bugs the validation layer does not report |
| `catalogues/` | what your engine can do after each of Parts 1 to 5 |
| `reference/` | the debugging playbook (symptom to cause) and the glossary; not the repo's top-level `reference/` |
| `docs/` | `README`, `WINDOWS-SETUP`, `USING-SPECS`, `VERIFY`, `SYLLABUS`, `ROADMAP`, `STATUS`, `TODO`, `NOTES` and more, each as `.md` and `.html` |
| `NOTEBOOK/` | yours: measurements, fixit decisions, maths, and `review-log.md` for `Review.bat` findings you disagree with |
| `progress/` | your results, written by the tools, never by hand |
| `tools/` | the page generators and checks, the course helper `OpenCourse.bat` starts, the judge's pretend layer, and `verify/coopmat/VerifyCoopMat.bat`; the scripts call what they need |
| `.vscode/` | VS Code settings; its `tasks.json` makes Ctrl+Shift+B run the checks for the open file |
| `assets/` | the pages' shared scripts, styles and fonts |
| `CHECKPOINT-STATUS.md` | the course's status as delivered on 4 December 2026 |

### Progress

Lessons tick themselves. When `TestEngine` passes every test of a lesson, `shadertool --check` passes every check of
a spec, or `RunApps` passes all five stages, the tool records it in `progress/`. The lesson turns green on its page,
in the Ctrl+K tree, on the map and in the Hub. If a later run breaks it, it turns red, and its page shows each failing
check, expected against actual, and the command to rerun. Delete `progress/` to start over.

## The scripts

Run them from the `course` folder, except the `frg\` scripts, which also run from inside `course\frg`.

| Command | What it does |
|---|---|
| `OpenCourse.bat` | serves the course on port 8123 (or the next free one) and opens it where you left off; `OpenCourse.bat 9000` uses another port |
| `frg\CheckSetup.bat` | reports which Visual Studio, compiler tools and other tools are installed, and `VULKAN_SDK` |
| `frg\TestEngine.bat 11` | builds the tests and runs one lesson's suite |
| `frg\TestEngine.bat 11 upto` | that lesson and every lesson before it |
| `frg\TestEngine.bat 11 verbose` | full doctest output, with file and line detail |
| `frg\TestEngine.bat 11 sanitize` | built with AddressSanitizer, so an out-of-bounds write names its line |
| `frg\TestEngine.bat list` | which lessons have tests |
| `frg\TestEngine.bat bonus` | the optional harder problems |
| `frg\TestEngine.bat` | every lesson's tests (74 lessons have tests) |
| `frg\build.bat`, `frg\run.bat` | build the sample app in `frg\app\main.cpp`; `run.bat` also runs it |
| `frg\Review.bat` | runs clang-tidy on your `src\` and explains each warning; nothing in it fails your tests |
| `shadertool.bat --file x.frag --check shader-specs\lesson09.spec` | renders your shader and runs the spec's checks |
| `shadertool.bat --info` | builds shadertool on first run, then prints your GPU's name and limits |
| `RunApps.bat 56a` | builds and checks one app in five stages (below) |
| `RunApps.bat 56` | both of Lesson 56's apps, a then b |
| `RunApps.bat 56a window` | the same, built with GLFW and run in a real window |
| `RunApps.bat list` | which apps there are |
| `FixIt.bat 11a` | builds, runs and judges one fixit; `FixIt.bat list` lists them all |
| `JudgeTests.bat 52` | judges the tests you wrote in a testing lesson; `JudgeTests.bat list` lists them |
| `clean.bat` | removes build output and never touches your code; `clean.bat --dry-run` shows what would go |
| `VerifyWindows.bat` | runs every script in the course in 27 tests and writes `windows-report.txt` |

`RunApps.bat` reports five stages separately, so a failure names the layer:

1. the framework builds (your `frg\src` compiles);
2. the app builds (`Apps\NNx\Source\*.cpp` links against it);
3. the shaders are right (method checks on the compiled SPIR-V, if the assignment has any);
4. the app runs (exit code 0, a capture, no validation error);
5. the picture is right (the checks in `Apps\NNx\expected.spec`).

With the word `window`, GLFW is compiled once from `shadertool\third_party\glfw` into `Apps\.frg\glfw`, and stage 4
runs the app with `--window`: a window opens for the frames the run draws, then closes. Without it, apps run
offscreen, as every check runs them.

`FixIt.bat` reports three stages: build, run, judge. A fixit built on your engine runs only if the lessons it builds
on have passed in `TestEngine`. `JudgeTests.bat` builds your tests against the correct code and against each planted
bug, then runs them on this GPU and on pretend devices that hide features. Your tests pass when they pass on the
correct code, skip where the device lacks what they need, and fail on every planted bug somewhere.

## How to work through a lesson

```mermaid
flowchart TD
    warm["Warm-up: FixIt.bat NNx"] --> before["Before you start:<br/>what you will have at the end"]
    before --> p1["Part 1: the problem"]
    p1 --> p2["Part 2: where the code goes"]
    p2 --> p3["Part 3: build it, one step at a time"]
    p3 --> run{"Run the checks:<br/>TestEngine, shadertool,<br/>RunApps or JudgeTests"}
    run -->|"a check fails"| p3
    run -->|"all pass"| green["The lesson turns green<br/>in progress/ and the Hub"]
    green --> deeper["Going deeper,<br/>Where this shows up next"]
    deeper --> review["frg\Review.bat and NOTEBOOK/"]
```

Each step holds one idea and carries a label:

- **background** steps explain: what the thing is for, where it sits, then one example followed through with numbers.
- **quick** and **think it through** steps ask you to write code. The second kind is where the bugs live.
- A step that asks for code never gives the lines. It gives a trace: code that calls your function, with a comment
  after each line saying what is true once that line has finished.
- **By hand** asks a few questions to answer on paper before you write.
- **When you are stuck** holds questions that point the way, then the author's code, each behind its own
  press-and-hold.
- **What you see now** ends each code step of an engine lesson: the count, and the tests that start passing.

From Lesson 09, shader lessons are "work it out" pages: you answer questions with a number, checked on the page. The
lessons ask you to write things down. Notes go in a paper notebook (the template is in `docs/NOTES.html`); files such
as measurements go in `NOTEBOOK/`.

This is the shape of Lessons 01 to 40. Lessons 41 to 154 keep an earlier page shape until each is converted.

![A smooth orange and violet sphere with a soft rounded reflection](course/lessons/images/40-right.png)

*Lesson 40, image-based lighting: the sphere in its surroundings, lit by the lesson's model. The diffuse light blends
smoothly round it; the mirror term shows a rounded square in the middle, where the face behind you ends. File:
`course/lessons/images/40-right.png`.*

## The hub

FRG Hub, in `hub/`, is a desktop app for taking the course. It shows the lesson pages in one window, runs each check
with a button in a panel under the lesson, and shows the output, the result, your picture beside the lesson's, and
your progress. It changes no course file and opens no network port. You still write your code in VS Code, and
`OpenCourse.bat` keeps working as before.

To install it, build its setup program once. This needs Rust and `tauri-cli`; `hub/README.md` says how to install
them. In a Command Prompt, from the repo folder:

```
cd hub\src-tauri
set "RUSTFLAGS=--remap-path-prefix=%USERPROFILE%=~"
cargo tauri build
```

Then run `hub\src-tauri\target\release\bundle\nsis\FRG Hub_0.1.0_x64-setup.exe`. It installs FRG Hub for you only (no
administrator prompt) and adds it to the Start menu. Start **FRG Hub** from the Start menu. On the first start it asks
for the course folder: pick `course`. [hub/README.md](hub/README.md) describes what the app does, where it keeps its
settings, how to build and test it, and how to uninstall it.

## The reference bundle

`reference/` is the maintainer bundle. It holds the answers: the reference engine, the finished apps and the
reference shaders. If you are taking the course, open a lesson's part of it only after you have finished that lesson.

### What is in it

| Path | What it holds |
|---|---|
| `lessons/NN/` | one folder per lesson, 154 in all: `lesson.md` (the page's source), `diagrams.py`, the step-marked answer (`answer/`, or `shaders/` for a shader lesson), `sim/` (the output of real runs, step by step), `renders/` (the lesson's measurements), and the review and fix notes |
| `lessonkit/` | the page builder (`lesson.py`, `kit.py`, `svgkit.py`) and the simulators (`simulate.py`, `shadersim.py`, `appsim.py`, `simulate_judge.py`) |
| `fixits/ID/` | each fixit's page text (`page.md`), its fixed files (`fixed/`), and the output of the broken and fixed runs |
| `engine_reference/` | the reference engine: `refimpl.cpp` and the reference template headers |
| `reference_apps/` | each app lesson's two finished apps (`NNa/Source`, `NNb/Source`), the engine exerciser, and six older apps kept for their shaders |
| `tools/` | `make_reference_apps.py`, `ship_renders.py`, `ship_lessons.py` and other maintainer scripts |
| `generators/` | scripts that write generated engine headers from the Vulkan registry, such as `FormatTable.hpp` and `VkNames.hpp` |
| `lNN_*.frag`, `.comp` and others | reference shaders for the course's specs |
| `spec_checks.txt`, `verify_specs.cpp`, `VerifySpecs.bat` | every spec check, 42 of them, and the program that runs them |
| `VerifyReferenceApps.bat` | runs the reference apps through the course's real `RunApps.bat` |
| `probes/` | standalone Vulkan probes that measured claims the lessons make about validation |
| everything else | `README.txt` (the bundle's own guide), older measurements (`mNN/`, `maths/`), browser tests (`ui/`), and scripts from before the move to Windows (`*.sh`), kept but not run |

### How a page is built

```mermaid
flowchart LR
    subgraph L["reference/lessons/NN/"]
        ans["answer/ or shaders/<br/>step by step"]
        md["lesson.md"]
        dg["diagrams.py"]
        sim["sim/"]
        rn["renders/"]
    end
    ans -->|"simulate.py, shadersim.py,<br/>appsim.py or simulate_judge.py<br/>run the course's own scripts"| sim
    ans -.->|"shadersim.py, appsim.py:<br/>pictures of each step"| img["course/lessons/images/"]
    fx["reference/fixits/ID/<br/>page.md, broken.txt"] --> lp
    md --> lp["lessonkit/lesson.py"]
    dg --> lp
    sim --> lp
    lp --> page["course/lessons/NN-title.html"]
    rn -->|"tools/ship_renders.py"| cr["course/lessons/renders/NN/"]
    page --> chk["course/tools/check_pages.py"]
```

1. The answer is split into steps. Engine, app and testing answers use marker lines (`//@@ step K` ...
   `//@@ end`); a shader lesson keeps one shader per step (`shaders/step-K.frag`).
2. A simulator runs the course's real scripts for each step, as the learner runs them. `simulate.py` runs
   `TestEngine.bat` on the reference engine up to that step; `shadersim.py` runs `shadertool.bat` against the spec;
   `appsim.py` runs `RunApps.bat`; `simulate_judge.py` runs `JudgeTests.bat`. The output goes to `sim/`. Shader and
   app pictures go to `course/lessons/images/`.
3. `lesson.py SRC COURSE` reads `lesson.md`, `diagrams.py`, `sim/` and the fixit pages, and writes
   `course/lessons/NN-title.html` (or the file named by `--out`). "What you see now" and "Compare with mine" come
   from `sim/`, so every output on a page is from a real run.
4. The page refuses to build if a build step lacks one of its parts, a link has no target, or the test table and the
   simulation disagree.
5. `tools/ship_renders.py` copies each lesson's text measurements into `course/lessons/renders/NN/`. It leaves out
   pictures and the files that hold the answer.

`lesson.md` starts with `key: value` lines, then Markdown with directives such as `@byhand`, `@nudge`, `@mine`,
`@seen`, `@fixit ID` and `@figure NAME`. The docstring at the top of `lessonkit/lesson.py` lists them all.

The page tools are Python and import `markdown` and `PIL`. A full rebuild also needs things this repo does not hold:

- the reading order, `syllabus-new.txt`, read by `lesson.py` from `/home/you/` or the repo root;
- the helper module `wintools`, which the simulators and `verify_fixits.py` import from `/home/you/frgtools`;
- the bundle at `/tmp/bundle`, where `tools/ship_renders.py` and `tools/ship_lessons.py` read it, and where
  `course/tools/make_reviews.py` reads it unless `FRG_BUNDLE` names another folder (without it, it skips the pages it
  cannot check);
- `ship_lessons.py` also writes to the course at `/home/you/gpud-course`, and `verify_fixits.py` makes its scratch
  folders in `/tmp/work-0`.

On Windows these are folders on the current drive, for example `C:\tmp\bundle`; a junction to this repo's `reference`
folder serves.

### The checks

| Check | What it proves |
|---|---|
| `course/tools/check_pages.py` | every check on the pages and READMEs in one run: prose rules, diagrams (text inside its frame), reading order, generated files up to date, every engine name a page mentions exists in the headers, and more |
| `lessonkit/check_sigs.py` | every declaration in a step's signature is in the engine headers, word for word |
| `VerifySpecs.bat <course folder>` | every spec in `course/shader-specs/` against its lesson's answer, on this machine's GPU |
| `VerifyReferenceApps.bat <course folder> [lesson ...]` | the reference engine and the reference apps through the real `RunApps.bat`, on a scratch copy of the course in `%TEMP%` |
| `verify_fixits.py <course root> [id ...]` | each fixit fails as shipped and passes with `fixits/<id>/fixed/` laid over it |

`course\VerifyWindows.bat --references <folder>`, with `<folder>` this repo's `reference` folder, adds three tests:
test 22 (the engine's tests against the reference engine, the exerciser, and every reference app through all five
stages), test 24 (every shader spec) and test 27 (`Review.bat` on the reference engine).

## Status and how batches land

Lessons 01 to 40 were redone on Windows, with the versions in [Requirements](#requirements). Each of the forty was
redone by one agent and reviewed by another that did not write it.

Lessons 41 to 154 still quote runs made before the move to Windows. They will be rewritten batch by batch. Until a
lesson's batch lands, its page may show commands and outputs from before the move, and its `renders/` folder, like
the reference bundle, still holds scripts from before the move.

Each finished batch will land as a commit and an annotated tag named `lessons-AA-BB`. The tag's message is that
batch's status: what changed, the checks run and their results, what is still open, and what could not be verified.
The first tag is `lessons-01-40`. Its message was written for the 6 December 2026 zip of the course, before the course
moved into this repo, so it speaks of a zip. To read the status:

```
git tag -l "lessons-*"
git cat-file tag lessons-01-40
```

`course/docs/TODO.md` lists what is left, and `course/docs/STATUS.md` records how each lesson was checked.

## Troubleshooting

If anything fails, run `frg\CheckSetup.bat` first.

| Problem | What to do |
|---|---|
| `No C++ compiler found` | Install the Build Tools with "Desktop development with C++". If Visual Studio is installed without it, open Visual Studio Installer, press Modify, tick it, press Modify again |
| `cmake is not recognized` | Install CMake and tick "Add CMake to the system PATH" |
| `glslangValidator failed (is it on PATH?)`, CheckSetup's `glslangValidator  NO`, or `VULKAN_SDK` not set | Install the Vulkan SDK, then open a new terminal: an installer's variables do not reach shells already running |
| `vkCreateInstance failed: VK_ERROR_INCOMPATIBLE_DRIVER` | No Vulkan driver the loader can use, or one too old for Vulkan 1.3. Install or update the driver |
| `clang-tidy is not installed` | Install LLVM. `Review.bat` also looks in `%ProgramFiles%\LLVM\bin` and in Visual Studio's "C++ Clang tools for Windows" |
| The LLVM installer says "PATH too long" | It installs anyway, and `Review.bat` still finds it. Do not use `setx` to fix PATH: it cuts the value to 1024 characters |
| `shadertool.bat` runs an old build after an update | Delete `shadertool\build` (`clean.bat` does it). `shadertool.bat` builds only when it finds no `shadertool.exe` there |
| `RunApps.bat` sits at stage 4 | Press Ctrl-C. A hang there is usually a fence or semaphore that is never signalled |
| A shader misbehaves in shadertool's window | Run `shadertool.bat --file x.frag --headless --out test.png` first. If that works, the problem is in presentation, not in your shader |
| Lesson 80's timing test fails on lavapipe | Known: a CPU device's timestamps are noisy under load |
| Lesson 76's apps do not run on lavapipe | Known: lavapipe has no sparse binding |
| A script misbehaves | Run `VerifyWindows.bat` and read `windows-report.txt`. It holds your Windows version, the course folder's path and the compilers' paths, so check it before you share it |
