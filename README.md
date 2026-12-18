<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset=".github/readme/banner-dark.svg">
    <img src=".github/readme/banner-light.svg" width="880" alt="FRG: Framework for Rendering on GPUs. A self-study course: build a Vulkan library in C++, test first, in 154 lessons on Windows.">
  </picture>
</p>

Over 154 lessons you build **FRG**, a small Vulkan library in C++, one tested function at a time. Along the way you
write shaders, then apps that run on your own library, then tests that catch other people's bugs. Every check runs
on your machine; nothing is graded by hand.

<table>
  <tr>
    <td align="center"><img src="course/lessons/images/09-step-9.png" width="128" alt="A low-poly red sphere with a white highlight"></td>
    <td align="center"><img src="course/lessons/images/29-step-12.png" width="128" alt="A checkerboard floor fading into the distance under a blue sky"></td>
    <td align="center"><img src="course/lessons/images/40-right.png" width="128" alt="A smooth sphere lit by its surroundings"></td>
    <td align="center"><img src="course/lessons/images/57b-step-24.png" width="128" alt="A sunset poster above a histogram of its colours"></td>
    <td align="center"><img src="course/lessons/images/63b-step-20.png" width="128" alt="Blue rings rippling out from the centre"></td>
    <td align="center"><img src="course/lessons/images/70b-step-17.png" width="128" alt="Coloured loops drawn round a centre"></td>
  </tr>
  <tr>
    <td align="center"><sub>09 · Lighting<br>from scratch</sub></td>
    <td align="center"><sub>29 · Mipmaps<br>and LOD</sub></td>
    <td align="center"><sub>40 · Image-based<br>lighting</sub></td>
    <td align="center"><sub>57b · A histogram<br>poster</sub></td>
    <td align="center"><sub>63b · A shuffle<br>ripple</sub></td>
    <td align="center"><sub>70b · A queue-<br>ownership relay</sub></td>
  </tr>
</table>

<sub>Each picture is what your code draws when that lesson is done, rendered on this course's machine.</sub>

## Where the course is

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset=".github/readme/progress-dark.svg">
    <img src=".github/readme/progress-light.svg" width="880" alt="131 of 154 lessons redone on Windows: Parts 1 to 4 complete, Part 5 at 18 of 20, Part 6 not started.">
  </picture>
</p>

Lessons are being redone on Windows ten at a time. A finished batch lands as one commit and a tag, `lessons-AA-BB`,
whose message says what changed, what was checked and what is still open. Filled squares show runs made with the
versions under [Requirements](#requirements); the others still quote runs from before the move to Windows.

```
git tag -l "lessons-*"            lessons-01-40  lessons-41-50  ...  lessons-112-121  lessons-122-131
git cat-file tag lessons-122-131  the status of one batch
```

## Start in five steps

1. **Install** Visual Studio Build Tools, CMake and the Vulkan SDK ([Requirements](#requirements)). Then open a *new*
   terminal: a running one does not see the SDK. `course/docs/WINDOWS-SETUP.md` walks through each install.
2. **Clone** the repo. Every command below runs in a plain Command Prompt; the scripts find Visual Studio themselves.
   ```
   git clone https://github.com/aryvector/frg-framework-for-rendering-on-gpus.git
   cd frg-framework-for-rendering-on-gpus\course
   ```
3. **Check the machine:** `frg\CheckSetup.bat` lists what is installed and what is missing.
4. **Open the course:** double-click `OpenCourse.bat`. It serves the pages on this machine only and opens your browser
   at the first lesson, or where you left off. Keep its window open while you work.
5. **Start Lesson 01:** `frg\TestEngine.bat 1` builds and lists the functions the lesson asks for. Write them in VS
   Code (open the `course` folder; <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>B</kbd> runs the checks for the open file)
   until the lesson turns green.

> [!TIP]
> Prefer one window to a browser and a terminal? [FRG Hub](#frg-hub) shows the pages with a Run button for every check.

## How a lesson goes

```mermaid
flowchart LR
    warm["Warm-up<br/>FixIt.bat NNa"] --> read["Read: the problem,<br/>then where the code goes"]
    read --> build["Build it,<br/>one step at a time"]
    build --> run{"Run the checks"}
    run -->|"something fails"| build
    run -->|"all pass"| green["Lesson turns green"]
```

- **A warm-up first.** 151 lessons open with a *fixit*: a small program with a bug in it (a few ask for a test).
- **Steps never hand you the lines.** A step that asks for code gives a *trace*: code that calls your function, with a
  comment after each line saying what is true once it has run. *By hand* questions come before you write; *When you
  are stuck* holds hints, then the author's code, each behind a press-and-hold.
- **Lessons tick themselves.** When a lesson's checks pass, the tool records it and the lesson turns green on its page,
  on the map and in the Hub. If a later run breaks it, it turns red and the page lists each failing check.

| Kind of lesson | How many | You write | Checked by |
|---|---|---|---|
| Engine | 74 | the library's functions, in `frg/src/` | `frg\TestEngine.bat NN` |
| Shader (Parts 1 and 2) | 24 | a shader | `shadertool.bat --check` against `shader-specs/` |
| App (Part 3 on) | 51 | two apps each, in `Apps/NNa` and `Apps/NNb` | `RunApps.bat NNa` |
| Testing (52, 53, 54, 72, 113) | 5 | tests, in `testing/NN-*/MyTests.cpp` | `JudgeTests.bat NN` |
| Maths days | 24 | written work | a Mark complete button |

The six parts, and what you can do at the end of each:

| Part | | At the end you can |
|---|---|---|
| 1 | **Vertex to pixel** | write shaders without looking things up, predict roughly how the GPU runs them, own a small Vulkan library |
| 2 | **Materials and the frame** | render a textured, normal-mapped, physically lit scene through your own swapchain every frame |
| 3 | **Compute, async, and memory in earnest** | write compute shaders you can tune, and reason about synchronisation |
| 4 | **GPU-driven rendering** | move the decision of what to draw onto the GPU, and know when the fixed-function path still wins |
| 5 | **Ray tracing** | build acceleration structures, write every ray tracing shader stage, mix tracing with rasterisation |
| 6 | **Path tracing and what comes after** | write a path tracer that converges, say why it converges, and denoise what remains |

A part is four or five chapters of four to eight lessons. Each chapter ends with a review page; maths days and
surprise recall pages (fixits from lessons further back) sit between chapters. Nothing is tied to a calendar.

## The commands you will use

Run them from the `course` folder.

| Command | Does |
|---|---|
| `frg\TestEngine.bat 11` | builds and runs Lesson 11's tests (`upto`: and every lesson before it) |
| `shadertool.bat --file x.frag --check shader-specs\lesson09.spec` | renders your shader and runs the spec's checks |
| `RunApps.bat 56a` | builds and checks one app; add `window` to watch it in a real window |
| `FixIt.bat 11a` | builds, runs and judges one warm-up |
| `JudgeTests.bat 52` | judges the tests you wrote |
| `clean.bat` | removes build output; never touches your code |

<details>
<summary><b>Every command and option</b></summary>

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
| `FixIt.bat 11a` | builds, runs and judges one fixit (your copy, `fixit\11a-...`); `FixIt.bat list` lists them all |
| `JudgeTests.bat 52` | judges the tests you wrote in a testing lesson; `JudgeTests.bat list` lists them |
| `GetNewLessons.bat` | takes the new lessons with git and brings your fixit and test copies up to date |
| `clean.bat` | removes build output and never touches your code; `clean.bat --dry-run` shows what would go |
| `VerifyWindows.bat` | runs every script in the course in 27 tests and writes `windows-report.txt` |

The `frg\` scripts also run from inside `course\frg`.

**`RunApps.bat` reports five stages**, so a failure names the layer: (1) the framework builds (your `frg\src`
compiles); (2) the app builds (`Apps\NNx\Source\*.cpp` links against it); (3) the shaders are right (method checks on
the compiled SPIR-V, if the assignment has any); (4) the app runs (exit code 0, a capture, no validation error);
(5) the picture is right (the checks in `Apps\NNx\expected.spec`). With `window`, GLFW is compiled once from
`shadertool\third_party\glfw` into `Apps\.frg\glfw` and stage 4 runs the app in a window for the frames it draws;
without it, apps run offscreen, as every check runs them.

**`FixIt.bat` reports three stages:** build, run, judge. A fixit built on your engine runs only once the lessons it
builds on pass in `TestEngine`.

**`JudgeTests.bat`** builds your tests against the correct code and against each planted bug, then runs them on this
GPU and on pretend devices that hide features. Your tests pass when they pass on the correct code, skip where the
device lacks what they need, and fail on every planted bug somewhere.

</details>

## Getting new lessons

New batches arrive with git. From the `course` folder, run:

```
GetNewLessons.bat
```

It runs `git pull --ff-only`, then brings your copies of the fixits and tests up to date. Your work is never in a file
git tracks, so a pull cannot collide with it:

- `progress/`, your notes in `NOTEBOOK/annotations/` and every build folder are ignored by git;
- your engine code in `frg/src/`, your apps' `Source/` folders and your shader files are not tracked;
- the warm-ups you fix are your own copies, in `fixit/`, and so are the tests you write, `testing/NN-*/MyTests.cpp`.
  The course keeps its versions in `originals/`; `FixIt.bat` and `JudgeTests.bat` make your copy the first time you
  run them (`OpenCourse.bat` makes them all at once).

When a batch changes a fixit or a `MyTests.cpp` you have not touched, your copy takes the new version, and the script
says so. If you have changed it, yours is kept and used, and the script tells you how to take the course's new version:
`FixIt.bat 11a --fresh` (or `JudgeTests.bat 52 --fresh`), which first moves yours to `fixit\.old\` (or
`testing\.old\`).

When a batch changes a lesson's tests or spec, the lesson's page says so: *"The course has changed the tests since your
run"*, with the command to run them again. The lesson stays ticked until that run says otherwise. `shadertool.bat` and
the course helper build themselves again when a batch changes their source.

> [!IMPORTANT]
> **Once, if your clone is from before 14 December 2026.** Your fixits and `MyTests.cpp` files were then files git
> tracked, and a plain `git pull` stops on any you changed. Take the new `GetNewLessons.bat` first; it puts your changes
> aside, pulls, and brings each changed fixit folder and `MyTests.cpp` back where it was. In the `course` folder:
>
> ```
> git fetch
> git checkout origin/main -- GetNewLessons.bat tools/course/MyCopies.ps1
> GetNewLessons.bat
> ```
>
> If you had already put changes aside with `git stash` on the old advice, run `git stash pop` before these three
> commands, so the script finds them.

## FRG Hub

FRG Hub, in `hub/`, is a desktop app for taking the course: the lesson pages in one window, a Run button for each
check in a panel under the lesson, the output and result, your picture beside the lesson's, and your progress. It
changes no course file and opens no network port. You still write code in VS Code, and `OpenCourse.bat` keeps
working.

<details>
<summary><b>Build and install it</b></summary>

Building the setup program needs Rust and `tauri-cli` ([hub/README.md](hub/README.md) says how to install them). In
a Command Prompt, from the repo folder:

```
cd hub\src-tauri
set "RUSTFLAGS=--remap-path-prefix=%USERPROFILE%=~"
cargo tauri build
```

Run `hub\src-tauri\target\release\bundle\nsis\FRG Hub_0.1.0_x64-setup.exe`. It installs FRG Hub for you only (no
administrator prompt) and adds it to the Start menu. On first start it asks for the course folder: pick `course`.
[hub/README.md](hub/README.md) covers settings, testing and uninstalling.

</details>

## Requirements

Windows only. Lessons 01 to 131 were measured on one machine with these versions.

| What | Version the course was run with | Needed for |
|---|---|---|
| Windows | Windows 11 | everything |
| Visual Studio Build Tools, "Desktop development with C++" | MSVC 19.51 (Visual Studio 2026 Build Tools) | every script: they build with `cl` only |
| CMake, on PATH | 3.20 or newer | `shadertool`, and the course helper `OpenCourse.bat` runs |
| Vulkan SDK | 1.4.357 (validation layer 1.4.357, glslangValidator 16.4.0) | `TestEngine.bat` from Lesson 01, `shadertool`, the apps |
| A Vulkan driver | Vulkan 1.3 or newer; the course used Mesa 25.2.8's lavapipe | engine tests that call Vulkan (Lesson 05 on), picture checks, the apps |
| clang-tidy (LLVM), optional | not recorded | `frg\Review.bat` only |
| RenderDoc, optional | RenderDoc 1.x | the frame-debugger practice only |

> [!NOTE]
> **No GPU? It still works.** Every run in Lessons 01 to 131 but 76 and 79 (an AMD Radeon RX 9070 XT) used
> lavapipe, Mesa's Vulkan driver on the CPU
> (`llvmpipe (LLVM 21.1.7, 256 bits)`). The mesa-dist-win builds include it; point the Vulkan loader at its
> `lvp_icd.x86_64.json` with `VK_DRIVER_FILES`. Pages say so where a number would differ on a real GPU.

<details>
<summary><b>Which parts need what</b></summary>

- Lesson 01's tests are pure logic and need no GPU, but `TestEngine.bat` still compiles against the Vulkan headers
  and links `vulkan-1.lib`, so the SDK is needed from day one.
- From Lesson 05 your engine calls Vulkan, so the engine tests need a Vulkan driver.
- A shader spec has two kinds of check. Method checks read the compiled SPIR-V and need no GPU. Image checks render
  your shader offscreen and need a Vulkan device; the software one counts.
- An app lesson runs your app (stage 4 of `RunApps.bat`), so it needs a Vulkan device.
- The SDK installer sets `VULKAN_SDK` and puts its tools on PATH. The scripts use `VULKAN_SDK` for the headers,
  `vulkan-1.lib` and shaderc (runtime shader compilation from Lesson 21), and find `glslangValidator` and `spirv-val`
  on PATH.
- The engine's tests and the apps build without CMake. GLFW is bundled in `course/shadertool/third_party/glfw`.
- Lesson 153's check, `course/tools/verify/coopmat/VerifyCoopMat.bat`, needs SDK 1.3.255 or newer.

</details>

## Troubleshooting

Run `frg\CheckSetup.bat` first: most problems show up there.

<details>
<summary><b>Problems and fixes</b></summary>

| Problem | What to do |
|---|---|
| `No C++ compiler found` | Install the Build Tools with "Desktop development with C++". If Visual Studio is installed without it, open Visual Studio Installer, press Modify, tick it, press Modify again |
| `cmake is not recognized` | Install CMake and tick "Add CMake to the system PATH" |
| `glslangValidator failed (is it on PATH?)`, CheckSetup's `glslangValidator  NO`, or `VULKAN_SDK` not set | Install the Vulkan SDK, then open a new terminal: an installer's variables do not reach shells already running |
| `vkCreateInstance failed: VK_ERROR_INCOMPATIBLE_DRIVER` | No Vulkan driver the loader can use, or one too old for Vulkan 1.3. Install or update the driver |
| `clang-tidy is not installed` | Install LLVM. `Review.bat` also looks in `%ProgramFiles%\LLVM\bin` and in Visual Studio's "C++ Clang tools for Windows" |
| The LLVM installer says "PATH too long" | It installs anyway, and `Review.bat` still finds it. Do not use `setx` to fix PATH: it cuts the value to 1024 characters |
| `shadertool.bat` runs an old build after an update | It builds again when its source has changed; if a fix still does not show, run `clean.bat` (it deletes `shadertool\build`) |
| `RunApps.bat` sits at stage 4 | Press Ctrl-C. A hang there is usually a fence or semaphore that is never signalled |
| A shader misbehaves in shadertool's window | Run `shadertool.bat --file x.frag --headless --out test.png` first. If that works, the problem is in presentation, not in your shader |
| Lesson 80's timing test fails on lavapipe | Known: a CPU device's timestamps are noisy under load |
| Lesson 76's apps do not run on lavapipe | Known: lavapipe has no sparse binding |
| This machine's lavapipe has no VK_EXT_headless_surface | Known: the swapchain case of Lesson 15's `logonce.cpp` and `--headless_surface` cannot run there; `RunApps.bat NNx window` runs an app in a window |
| A script misbehaves | Run `VerifyWindows.bat` and read `windows-report.txt`. It holds your Windows version, the course folder's path and the compilers' paths, so check it before you share it |

</details>

## What is where

```mermaid
flowchart LR
    root["repo"] --> course["course/<br/>where you work"]
    root --> ref["reference/<br/>answers and checks"]
    root --> hub["hub/<br/>FRG Hub app"]
    course --> pages["lessons/ reviews/ math-weekends/<br/>practice/ catalogues/ docs/"]
    course --> code["frg/ your library<br/>Apps/ your apps"]
    course --> tools["fixit/ testing/<br/>shadertool/ shader-specs/"]
    course --> yours["NOTEBOOK/ progress/<br/>your notes and results"]
```

> [!IMPORTANT]
> `reference/` holds the answers: the reference engine, the finished apps and the reference shaders. Open a lesson's
> part of it only after you have finished that lesson.

<details>
<summary><b>Every folder in <code>course/</code></b></summary>

| Folder or file | What it holds |
|---|---|
| `START-HERE.html` | the map: every part, chapter and lesson, the day-one steps, and which command does what |
| `HUB.html` | every lesson's state in one place, with your code as it was when its checks last ran |
| `lessons/` | the 154 lesson pages; `images/` holds their pictures; `renders/NN/` holds what Lesson NN's measuring programs printed |
| `frg/` | the engine: 101 headers in 21 module folders under `include/`, plus one umbrella header per module, shipped complete; your code under `src/<Module>/`; the tests in `tests/`; a sample app in `app/main.cpp`; `HEADERS.md` lists every header |
| `shadertool/` | the shader runner the shader lessons use. You do not edit it; `shadertool.bat` builds it on first use |
| `shader-specs/` | 41 specs: what each shader lesson checks, plus the textures they use |
| `Apps/` | per app: `README.md` (the assignment) and `expected.spec` (what it must draw); your code goes in `Source/` |
| `fixit/` | yours: your copies of the warm-ups' programs, one folder per fixit (`11a-...`), each with a `fixit.txt` naming its kind. Git ignores it |
| `testing/` | the five testing lessons: `MyTests.cpp` (yours, which git ignores), `judge.txt`, the correct `subject/` and the `planted/` bugs |
| `originals/` | the course's own versions of the fixits and of each `MyTests.cpp`, which a pull updates; your copies are made from them |
| `reviews/` | 27 chapter reviews and 12 surprise recall pages |
| `math-weekends/` | the 24 maths days, `M1` to `M24` |
| `practice/` | the frame-debugger practice: a scene with eight bugs the validation layer does not report |
| `catalogues/` | what your engine can do after each of Parts 1 to 5 |
| `reference/` | the debugging playbook (symptom to cause) and the glossary; not the repo's top-level `reference/` |
| `docs/` | `README`, `WINDOWS-SETUP`, `USING-SPECS`, `VERIFY`, `SYLLABUS`, `ROADMAP`, `STATUS`, `TODO`, `NOTES` and more, each as `.md` and `.html` |
| `NOTEBOOK/` | yours: measurements, fixit decisions, maths, and `review-log.md` for `Review.bat` findings you disagree with |
| `progress/` | your results, written by the tools, never by hand; delete it to start over |
| `tools/` | the page generators and checks, the course helper `OpenCourse.bat` starts, the judge's pretend layer, and `verify/coopmat/VerifyCoopMat.bat` |
| `.vscode/` | VS Code settings; its `tasks.json` makes Ctrl+Shift+B run the checks for the open file |
| `assets/` | the pages' shared scripts, styles and fonts |
| `CHECKPOINT-STATUS.md` | the course's status as delivered |

Git tracks `course/`, `reference/`, `hub/`, `.github/` (this page's pictures), `README.md`, `.gitignore` and
`.gitattributes`. `.gitattributes` stores every file byte for byte (`* -text`), so `.bat` files keep their CRLF line
endings and pictures stay binary.

</details>

## For maintainers

<details>
<summary><b>The reference bundle: what is in <code>reference/</code></b></summary>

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

</details>

<details>
<summary><b>How a page is built</b></summary>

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
2. A simulator runs the course's real scripts for each step, as the learner runs them: `simulate.py` runs
   `TestEngine.bat` on the reference engine up to that step; `shadersim.py` runs `shadertool.bat` against the spec;
   `appsim.py` runs `RunApps.bat`; `simulate_judge.py` runs `JudgeTests.bat`. The output goes to `sim/`; shader and
   app pictures go to `course/lessons/images/`.
3. `lesson.py SRC COURSE` reads `lesson.md`, `diagrams.py`, `sim/` and the fixit pages, and writes
   `course/lessons/NN-title.html` (or the file named by `--out`). "What you see now" and "Compare with mine" come from
   `sim/`, so every output on a page is from a real run.
4. The page refuses to build if a build step lacks one of its parts, a link has no target, or the test table and the
   simulation disagree.
5. `tools/ship_renders.py` copies each lesson's text measurements into `course/lessons/renders/NN/`, leaving out
   pictures and the files that hold the answer.

`lesson.md` starts with `key: value` lines, then Markdown with directives such as `@byhand`, `@nudge`, `@mine`,
`@seen`, `@fixit ID` and `@figure NAME`; the docstring at the top of `lessonkit/lesson.py` lists them all.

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

</details>

<details>
<summary><b>The checks</b></summary>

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

</details>

<details>
<summary><b>Updating this page after a batch</b></summary>

```
python .github/readme/make_readme_art.py 80
```

redraws the banner and the progress picture, each in a light and a dark version, with Lessons 01 to 80 marked done
(it reads the lessons and their parts from `course/assets/site-nav.js`). Then update the progress picture's `alt`
text, "Lessons 01 to NN" under [Requirements](#requirements) and the tag list under
[Where the course is](#where-the-course-is), and commit them with the batch.

</details>
