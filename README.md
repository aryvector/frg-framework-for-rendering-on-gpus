<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset=".github/readme/banner-dark.svg">
    <img src=".github/readme/banner-light.svg" width="880" alt="FRG: Framework for Rendering on GPUs. A self-study course: build a Vulkan library in C++, test first, in 154 lessons on Windows.">
  </picture>
</p>

**FRG** (Framework for Rendering on GPUs) is a self-study course in 154 lessons. In it you write your own C++20
library on top of Vulkan, one tested function at a time, and then build small apps with it: compute, rasterised
scenes, ray tracing and a path tracer. Every check runs on your own Windows PC, and nothing is graded by hand.

## Who it is for

**You start with** C++: you can write a class, use the standard library and read a compiler error. You do not need
to know Vulkan, shaders or the maths of 3D graphics. Lesson 01 starts with move semantics and owning one Vulkan
handle, Lesson 02 with what a shader is, and 24 maths days teach the maths as it comes up (vectors, probability,
sampling, colour, variance).

**You end able to** write a Vulkan renderer on a library you wrote and tested yourself. Each of the six parts ends
with something you can do:

| Part | | At the end you can |
|---|---|---|
| 1 | **Vertex to pixel** | write shaders without looking things up, predict roughly how the GPU runs them, own a small Vulkan library |
| 2 | **Materials and the frame** | render a textured, normal-mapped, physically lit scene through your own swapchain every frame |
| 3 | **Compute, async, and memory in earnest** | write compute shaders you can tune, and reason about synchronisation |
| 4 | **GPU-driven rendering** | move the decision of what to draw onto the GPU (culling, indirect draws, mesh shaders), and know when the fixed-function path still wins |
| 5 | **Ray tracing** | build acceleration structures, write every ray tracing shader stage, mix tracing with rasterisation |
| 6 | **Path tracing and what comes after** | write a path tracer that converges, say why it converges, and denoise what remains |

## What you build

- **The FRG library**, in `course/frg/`: 21 modules, from devices, memory and pipelines to a frame graph,
  GPU-driven rendering, mesh shading, profiling, ray tracing and path tracing. You get the 101 headers; you write the
  code behind them, and 1,325 tests check it.
- **Shaders.** 24 shader lessons check your shader against a spec: what the compiled code must contain and what the
  picture must look like.
- **102 apps on your own library**, two per app lesson from Lesson 56 on. Each app is checked by building it,
  running it and comparing its picture with what the lesson expects. An app builds on the framework you wrote, so
  it runs once you have done the engine lessons before it.
- **Tests of your own.** In five testing lessons you write the tests, and they must catch bugs planted in someone
  else's code.

<table>
  <tr>
    <td align="center"><img src="course/lessons/images/56a-step-13.png" width="256" alt="The Mandelbrot set in dark blue, cream and orange on a grey table, with its palette in a strip below"></td>
    <td align="center"><img src="course/lessons/images/120a-step-13.png" width="320" alt="Five dark standing stones on an orange plain at sunset, each casting a long shadow"></td>
    <td align="center"><img src="course/lessons/images/140a-step-14.png" width="320" alt="Two Cornell boxes side by side: on the left a speckled, noisy one; on the right a clean one with two balls"></td>
  </tr>
  <tr>
    <td align="center"><sub>App 56a · a compute shader<br>paints a postcard</sub></td>
    <td align="center"><sub>App 120a · ray-traced stones<br>and their shadows</sub></td>
    <td align="center"><sub>App 140a · a path tracer, without<br>and with next event estimation</sub></td>
  </tr>
</table>

<sub>Each picture is what that app draws once its lesson is done, captured from a real run.</sub>

## What code on FRG looks like

These are short pieces of the course's own answers for the three apps above (the files are in
`reference/reference_apps/`). An app is a class derived from `FRG::Framework::App`. `Run` gives it a device, a
target and a frame loop, and every call that can fail returns a `Result`.

<details open>
<summary><b>App 56a: the whole <code>main.cpp</code>, and the frame that runs the compute shader</b></summary>

```cpp
#include <Framework/Run.hpp>
#include "Postcard.hpp"

int main(int argc, char** argv) { return FRG::Framework::Run<Apps::Postcard>(argc, argv); }
```

```cpp
// The shader writes the card: in GENERAL, the layout a storage image is written in.
const VkImage card = card_->Handle();
Resources::TransitionImage(cb, card, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
pipeline_->Bind(cb);
vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_->Layout(), 0, 1, &set_, 0, nullptr);
vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
Resources::TransitionImage(cb, card, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                           VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
```

</details>

<details>
<summary><b>App 120a: setting up a ray tracing app, one named step at a time</b></summary>

```cpp
return RunSteps("Setup", {
    {"device", [&] {
         Devices::DeviceFeatureSet features;
         features.ComputeOperations()
             .RequireExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)
             .RequireExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)
             .RequireExtension(VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME)
             .Require(&VkPhysicalDeviceAccelerationStructureFeaturesKHR::accelerationStructure)
             .Require(&VkPhysicalDeviceRayTracingPipelineFeaturesKHR::rayTracingPipeline)
             .Require(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress);
         return CreateDevice(std::move(features));
     }},
    {"scene", [&] { return BuildScene(); }},
    {"picture", [&] { return MakePicture(); }},
    {"set", [&] { return MakeSet(); }},
    {"pipeline", [&] { return MakePipeline(); }},
    {"binding table", [&] { return MakeTable(); }},
});
```

If a step fails, the app stops and the log names the step and the reason.

</details>

<details>
<summary><b>App 140a: a path tracer that averages its frames</b></summary>

```cpp
// What this frame's picture is: the preview frames trace direct light only, the rest full paths. A key that
// differs from the average's throws the average away (Lesson 138).
const uint32_t bounces = frame.Index() < previewFrames_ ? 1u : bounces_;
PathTracing::AccumulationKey key;
key.extent     = {TargetWidth(), TargetHeight()};
key.maxBounces = bounces;
const PathTracing::AccumulationStep step = PathTracing::NextAccumulationFrame(accumulated_, key, samples_);
const Push push{static_cast<uint32_t>(frame.Index()), seed_, samples_, bounces, step.weight, step.reset ? 1u : 0u};

// The paths: one invocation a pixel.
trace_->Bind(cb);
vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, trace_->Layout(), 0, 1, &set_, 0, nullptr);
vkCmdPushConstants(cb, trace_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push), &push);
vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
```

</details>

## How to start

The course runs on **Windows only** (Windows 11, x64). It needs no graphics card, because every check also
runs on lavapipe, a Vulkan driver that runs on the CPU.

1. **Install the tools**: Visual Studio Build Tools with "Desktop development with C++", CMake and the Vulkan SDK
   ([Requirements](#requirements)). Then open a *new* Command Prompt, because one that was already open does not see
   the SDK. [course/docs/WINDOWS-SETUP.md](course/docs/WINDOWS-SETUP.md) walks through each install.
2. **Get the course**:
   ```
   git clone https://github.com/aryvector/frg-framework-for-rendering-on-gpus.git
   cd frg-framework-for-rendering-on-gpus\course
   ```
3. **Check the PC**: run `frg\CheckSetup.bat`, or open the hub's **Setup** page, which runs it for you. It lists
   what is installed and what is missing.
4. **Open the course**, in one of two ways:
   - **FRG Hub** (recommended). Download `FRG.Hub_0.2.0_x64-setup.exe` from the
     [latest release](https://github.com/aryvector/frg-framework-for-rendering-on-gpus/releases) and run it. It
     installs for you only, with no administrator prompt. Windows may warn that the publisher is unknown, because
     the setup program is not signed. On first start the hub says "Choose your course folder": choose the `course` folder
     you cloned.
   - **The scripts.** Double-click `course\OpenCourse.bat`. It shows the pages in your browser, served on this PC
     only, and opens the first lesson or the one where you left off. Keep its window open while you work.
5. **Start Lesson 01.** Open the `course` folder in VS Code and write the code there. Run the lesson's checks with
   **Run tests** in the hub, with <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>B</kbd> in VS Code, or with
   `frg\TestEngine.bat 1`. At first they fail and name what to write. When they all pass, the lesson turns green.

## How the course works

```mermaid
flowchart LR
    warm["Warm-up<br/>a fixit"] --> read["Read: the problem,<br/>then where the code goes"]
    read --> build["Write it,<br/>one step at a time"]
    build --> run{"Run the checks"}
    run -->|"something fails"| build
    run -->|"all pass"| green["Lesson turns green"]
```

- **A part** is four or five chapters of four to eight lessons. Each chapter ends with a review page. Maths days and
  surprise recall pages sit between chapters. Nothing is tied to a calendar.
- **A lesson** opens with a warm-up, a *fixit*: a small program with a bug in it to find and fix (151 lessons have
  one). Then it explains the problem and walks you through the code in steps.
- **A step never hands you the lines.** It gives a *trace* instead: code that calls your function, with a comment
  after each line saying what is true once it has run. Questions to answer *by hand* come before you write. Hints,
  and then the author's code, wait behind a press-and-hold under *When you are stuck*.
- **Checks decide when a lesson is done.** When its checks pass, the lesson is recorded and turns green on its page,
  on the course map and in the hub. If a later change breaks it, it turns red, and the page lists each failing check.
- **Your notes** go in a paper notebook and in `course/NOTEBOOK/` ([how to take notes](course/docs/NOTES.md)).

| Kind of lesson | How many | You write | Checked by |
|---|---|---|---|
| Engine | 74 | the library's functions, in `frg/src/` | `frg\TestEngine.bat NN` |
| Shader (Parts 1 and 2) | 24 | a shader | `shadertool.bat --check` against a spec in `shader-specs/` |
| App (Lesson 56 on) | 51 | two apps each, in `Apps/NNa` and `Apps/NNb` | `RunApps.bat NNa` |
| Testing (52, 53, 54, 72, 113) | 5 | tests, in `testing/NN-*/MyTests.cpp` | `JudgeTests.bat NN` |
| Maths days | 24 | written work | a Mark complete button |

### FRG Hub

FRG Hub, in `hub/`, is a desktop app for taking the course. It shows the lesson pages in one window, with a Run
button for each check in a panel under the lesson, the output and the result, your picture beside the lesson's, and
your progress. It changes no course file and opens no network port. You still write code in VS Code, and
`OpenCourse.bat` keeps working without it. [hub/README.md](hub/README.md) covers its settings, testing and
uninstalling. Uninstalling it keeps your course folder, your progress and your projects.

<details>
<summary><b>Build the hub yourself</b></summary>

Building the setup program needs Rust and `tauri-cli` ([hub/README.md](hub/README.md) says how to install them). In
a Command Prompt, from the repo folder:

```
cd hub\src-tauri
set "RUSTFLAGS=--remap-path-prefix=%USERPROFILE%=~"
cargo tauri build
```

The setup program is `hub\src-tauri\target\release\bundle\nsis\FRG Hub_0.2.0_x64-setup.exe`.

</details>

### The commands you will use

Run them from the `course` folder. The hub runs the same scripts for you.

| Command | Does |
|---|---|
| `frg\TestEngine.bat 11` | builds and runs Lesson 11's tests (`upto`: and every lesson before it) |
| `shadertool.bat --file x.frag --check shader-specs\lesson09.spec` | renders your shader and runs the spec's checks |
| `RunApps.bat 56a` | builds and checks one app; add `window` to watch it in a real window |
| `FixIt.bat 11a` | builds, runs and judges one warm-up |
| `JudgeTests.bat 52` | judges the tests you wrote |
| `RunProject.bat NAME` | builds and runs one of your own projects (add `window` for a window) |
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
| `RunProject.bat NAME` | builds your framework and the project `Projects\NAME`, and runs it offscreen; `RunProject.bat NAME window` runs it in a window |
| `GetNewLessons.bat` | takes the course's updates with git and brings your fixit and test copies up to date |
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

<details>
<summary><b>Taking the course's updates</b></summary>

Updates arrive with git. From the `course` folder, run:

```
GetNewLessons.bat
```

It runs `git pull --ff-only`, then brings your copies of the fixits and tests up to date. Your work is never in a file
git tracks, so a pull cannot collide with it:

- `progress/`, your notes in `NOTEBOOK/annotations/`, your projects in `Projects/` and every build folder are ignored
  by git;
- your engine code in `frg/src/`, your apps' `Source/` folders and your shader files are not tracked;
- the warm-ups you fix are your own copies, in `fixit/`, and so are the tests you write, `testing/NN-*/MyTests.cpp`.
  The course keeps its versions in `originals/`; `FixIt.bat` and `JudgeTests.bat` make your copy the first time you
  run them (`OpenCourse.bat` makes them all at once).

When an update changes a fixit or a `MyTests.cpp` you have not touched, your copy takes the new version, and the
script says so. If you have changed it, yours is kept and used, and the script tells you how to take the course's new
version: `FixIt.bat 11a --fresh` (or `JudgeTests.bat 52 --fresh`), which first moves yours to `fixit\.old\` (or
`testing\.old\`).

When an update changes a lesson's tests or spec, the lesson's page says so: *"The course has changed the tests since
your run"*, with the command to run them again. The lesson stays ticked until that run says otherwise.

**Once, if your clone is from before 14 December 2026.** Your fixits and `MyTests.cpp` files were then files git
tracked, and a plain `git pull` stops on any you changed. Take the new `GetNewLessons.bat` first. It puts your changes
aside, pulls, and brings each changed fixit folder and `MyTests.cpp` back where it was. In the `course` folder:

```
git fetch
git checkout origin/main -- GetNewLessons.bat tools/course/MyCopies.ps1
GetNewLessons.bat
```

If you had already put changes aside with `git stash`, run `git stash pop` before these three commands, so the script
finds them.

</details>

## After the course

FRG Hub has two pages for what comes next.

- **Projects.** Your own apps, built with the framework you wrote. Start one from an empty window app, an offscreen
  picture app, or a copy of an app lesson's app you finished. Each project is a folder in `course\Projects\` (git
  ignores it) with its code, a status, a to-do list and your notes. **Build and run** builds your framework and the
  project and runs it, offscreen or in a window. Nothing in a project is graded.
- **Export FRG.** Once every engine lesson passes, your framework can leave the course. The hub makes a folder of its
  own with FRG's code, the libraries it uses with their licences, a CMake build, a `build.bat` and the apps you
  choose. It builds that folder and runs one of its apps before it hands it over. Until then, the **Export FRG** page says it
  opens when every engine lesson passes, and names the lessons still to go.

## Requirements

Every lesson was measured on one PC with these versions.

| What | Version the course was run with | Needed for |
|---|---|---|
| Windows | Windows 11, x64 | everything |
| Visual Studio Build Tools, "Desktop development with C++" | MSVC 19.51 (Visual Studio 2026 Build Tools) | every script: they build with `cl` only |
| CMake, on PATH | 3.20 or newer | `shadertool`, and the course helper `OpenCourse.bat` runs |
| Vulkan SDK | 1.4.357 (validation layer 1.4.357, glslangValidator 16.4.0) | `TestEngine.bat` from Lesson 01, `shadertool`, the apps |
| A Vulkan driver | Vulkan 1.3 or newer; the course used Mesa 25.2.8's lavapipe | engine tests that call Vulkan (Lesson 05 on), picture checks, the apps |
| VS Code | any recent version | writing code; <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>B</kbd> runs the checks for the open file |
| clang-tidy (LLVM), optional | not recorded | `frg\Review.bat` only |
| RenderDoc, optional | RenderDoc 1.x | the frame-debugger practice only |

> [!NOTE]
> **No GPU? It still works.** Every run in the course but Lessons 76 and 79 (an AMD Radeon RX 9070 XT) used
> lavapipe, Mesa's Vulkan driver on the CPU (`llvmpipe (LLVM 21.1.7, 256 bits)`). The mesa-dist-win builds include
> it; point the Vulkan loader at its `lvp_icd.x86_64.json` with `VK_DRIVER_FILES`. Pages say so where a number would
> differ on a real GPU.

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

<details>
<summary><b>Troubleshooting</b></summary>

Run `frg\CheckSetup.bat` first: most problems show up there.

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
| This PC's lavapipe has no VK_EXT_headless_surface | Known: the swapchain case of Lesson 15's `logonce.cpp` and `--headless_surface` cannot run there; `RunApps.bat NNx window` runs an app in a window |
| A script misbehaves | Run `VerifyWindows.bat` and read `windows-report.txt`. It holds your Windows version, the course folder's path and the compilers' paths, so check it before you share it |

</details>

## What is where

| Folder | What it holds |
|---|---|
| [`course/`](course) | the course as you take it: the pages, your library (`frg/`), the tests, the apps, the warm-ups, the tools and the docs. You work here. |
| [`reference/`](reference) | the answers and what the pages are built from. Open a lesson's part of it only after you have finished that lesson. |
| [`hub/`](hub) | the FRG Hub desktop app, with its own [README](hub/README.md) |
| [`maintainer/`](maintainer) | the tools, rules and set-up for changing and rebuilding the course |

> [!IMPORTANT]
> `reference/` holds the answers: the reference engine, the finished apps and the reference shaders.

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
| `Projects/` | yours: the projects you make in FRG Hub after the course. Git ignores it |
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

Git tracks `course/`, `reference/`, `hub/`, `maintainer/`, `.github/` (this page's pictures), `README.md`, `LICENSE`,
`.gitignore` and `.gitattributes`. `.gitattributes` stores every file byte for byte (`* -text`), so `.bat` files keep
their CRLF line endings and pictures stay binary.

</details>

## For maintainers

To change, rebuild or check the course, start with [maintainer/README.md](maintainer/README.md).

## Licence

FRG is under the MIT licence: see [LICENSE](LICENSE). Third-party code in this repo keeps its own licence:

| Library | Where | Licence |
|---|---|---|
| GLM | `course/frg/third_party/glm/` | MIT or the Happy Bunny License, [LICENSE.txt](course/frg/third_party/glm/LICENSE.txt) |
| GLFW | `course/shadertool/third_party/glfw/` | zlib/libpng, [LICENSE.md](course/shadertool/third_party/glfw/LICENSE.md) |
| stb_image, stb_image_write | `course/frg/third_party/stb_image.h`, `course/shadertool/third_party/` | MIT or public domain, at the end of each file |
| doctest | `course/frg/third_party/doctest.h` | MIT, at the top of the file |
| JetBrains Mono, Atkinson Hyperlegible (fonts) | `course/assets/fonts/`, `hub/ui/fonts/` | SIL Open Font License 1.1, the `LICENSE-*.txt` files beside them |
