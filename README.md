<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset=".github/readme/banner-dark.svg">
    <img src=".github/readme/banner-light.svg" width="880" alt="FRG: Framework for Rendering on GPUs. A self-study course: build a Vulkan library in C++, test first, in 154 lessons on Windows and Linux.">
  </picture>
</p>

**FRG** is a course in which you write your own Vulkan library in C++, then draw everything with it, from a lit
sphere to a path-traced room. It has 154 lessons and runs on Windows and Linux. You don't need a graphics card.

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset=".github/readme/route-dark.svg">
    <img src=".github/readme/route-light.svg" width="880" alt="From C++ to your own Vulkan renderer, in six parts. Part 1, Vertex to pixel (25 lessons): shaders and the base of your library. Part 2, Materials and the frame (29): textures, lit materials and your own swapchain. Part 3, Compute, async, memory (27): compute shaders, sync, your first apps. Part 4, GPU-driven rendering (32): culling, indirect draws, meshlets. Part 5, Ray tracing (20): acceleration structures and every ray tracing shader stage. Part 6, Path tracing and beyond (21): a path tracer that converges, and a denoiser.">
  </picture>
</p>

## Is it for you?

| You need | You don't need |
|---|---|
| C++: you can write a class, use the standard library and read a compiler error | Vulkan, shaders or 3D maths. Lessons 01 and 02 start from zero, and 24 maths days teach the maths when it comes up |
| A PC with Windows 11 or a recent Linux | A graphics card. Every check also runs on lavapipe, a Vulkan driver that runs on the CPU |

## What you get

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset=".github/readme/takeaway-dark.svg">
    <img src=".github/readme/takeaway-light.svg" width="880" alt="What you end up with. 1: your library, 21 modules in layers from Core and Devices up to RayTracing and PathTracing, 101 headers and 1,325 tests your code passes. 2: 102 apps built on it, two per app lesson, each checked by the picture it draws. 3: an export, your library as a CMake project of its own, once every engine lesson passes.">
  </picture>
</p>

## How a lesson works

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset=".github/readme/loop-dark.svg">
    <img src=".github/readme/loop-light.svg" width="880" alt="How a lesson goes: a warm-up (fix a small bug), read, write one step at a time, run the checks, and the lesson turns green. When a check fails, its message names what is missing.">
  </picture>
</p>

Here is Lesson 01 in FRG Hub, before and after:

<table>
  <tr>
    <td><img src=".github/readme/hub-lesson01-failing.png" width="430" alt="FRG Hub on Lesson 01 with the starter code: 1 of 12 tests pass, and each failing test names the function it waits for, such as UniqueHandle::Get() in Core/UniqueHandle.hpp"></td>
    <td><img src=".github/readme/hub-lesson01-passing.png" width="430" alt="FRG Hub on Lesson 01 after the code is written: 12 of 12 pass, and the lesson is ticked green"></td>
  </tr>
  <tr>
    <td><sub>Before: the checks list the 9 functions still to write.</sub></td>
    <td><sub>After: 12 of 12 pass, and the lesson ticks itself.</sub></td>
  </tr>
</table>

A step never hands you the code. It shows a *trace* instead: code that calls your function, with a comment after
each line saying what must be true once it has run. Hints, and then the author's answer, wait under *When you are
stuck*.

<details>
<summary><b>The kinds of lesson, and how each is checked</b></summary>

| Kind of lesson | How many | You write | Checked by |
|---|---|---|---|
| Engine | 74 | the library's functions, in `frg/src/` | `frg\TestEngine.bat NN` |
| Shader (Parts 1 and 2) | 24 | a shader | `shadertool.bat --check` against a spec in `shader-specs/` |
| App (Lesson 56 on) | 51 | two apps each, in `Apps/NNa` and `Apps/NNb` | `RunApps.bat NNa` |
| Testing (52, 53, 54, 72, 113) | 5 | tests that must catch bugs planted in someone else's code | `JudgeTests.bat NN` |
| Maths days | 24 | written work | a Mark complete button |

A part is four or five chapters of four to eight lessons. Each chapter ends with a review page, and 151 lessons open
with a warm-up *fixit*. An app runs on the framework you wrote, so it works once you have done the engine lessons
before it. Your notes go in a paper notebook and in `course/NOTEBOOK/` ([how to take notes](course/docs/NOTES.md)).
Nothing is tied to a calendar.

</details>

## What the code looks like

An app is a class. `Run` gives it a device, a target and a frame loop, and anything that can fail returns a
`Result`. These are cut from the course's answers for three apps; the full files are in `reference/reference_apps/`.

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

## Start

1. **Install the tools.**
   - *Windows:* Visual Studio Build Tools (with "Desktop development with C++"), CMake and the Vulkan SDK. Then open a
     *new* Command Prompt, so it sees the SDK. [WINDOWS-SETUP.md](course/docs/WINDOWS-SETUP.md) walks through each one.
   - *Linux:* one command, in [LINUX-SETUP.md](course/docs/LINUX-SETUP.md).
2. **Get the course:**
   ```
   git clone https://github.com/aryvector/frg-framework-for-rendering-on-gpus.git
   ```
3. **Install FRG Hub.** *On Linux,* run `./install.sh` in the folder you cloned. It builds the hub and adds it to your
   app menu, with no `sudo`; if Rust or WebKitGTK is missing, it says how to install it. *On Windows,* download
   `FRG.Hub_0.2.0_x64-setup.exe` from the
   [latest release](https://github.com/aryvector/frg-framework-for-rendering-on-gpus/releases) and run it. It
   installs for you only, with no administrator prompt. Windows may warn about an unknown publisher, because the setup
   program is not signed. When the hub asks you to "Choose your course folder", pick the `course` folder you cloned.
4. **Open Setup** in the hub. It checks your tools and says what is missing.
5. **Open Lesson 01** and write the code in VS Code. Press **Run tests** until it turns green.

No hub? Double-click `course\OpenCourse.bat` (on Linux run `course/OpenCourse.sh`) to read the lessons in your browser, and run the checks with
<kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>B</kbd> in VS Code or the commands below.

<details>
<summary><b>More about FRG Hub</b></summary>

FRG Hub, in `hub/`, shows the lesson pages in one window, with a button for each check, the output, your picture
beside the lesson's, and your progress. It changes no course file and opens no network port.
[hub/README.md](hub/README.md) covers its settings and uninstalling; uninstalling keeps your course folder, progress
and projects.

To build the setup program yourself, you need Rust and `tauri-cli` ([hub/README.md](hub/README.md) says how). In a
Command Prompt, from the repo folder:

```
cd hub\src-tauri
set "RUSTFLAGS=--remap-path-prefix=%USERPROFILE%=~"
cargo tauri build
```

The setup program is `hub\src-tauri\target\release\bundle\nsis\FRG Hub_0.2.0_x64-setup.exe`.

</details>

## Commands

Run them from the `course` folder. The hub runs the same scripts for you. They are written here as on Windows. On Linux
each one ends in `.sh` and takes the same options: `frg\TestEngine.bat 11` is `frg/TestEngine.sh 11`.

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
| `VerifyWindows.bat` | runs every script in the course in 27 tests and writes `windows-report.txt`; on Linux, `VerifyLinux.sh` and `linux-report.txt` |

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

Two pages in FRG Hub:

- **Projects**: your own apps on your library. Start from an empty window app, an offscreen picture app, or a copy of
  an app you finished. **Build and run** builds and runs it. Projects live in `course\Projects\`, which git ignores.
- **Export FRG**: your library as a folder of its own, with a CMake build, `build.bat`, its third-party libraries and
  their licences, and the apps you pick. The hub builds it and runs one app before handing it over. It opens once
  every engine lesson passes; until then the page lists the lessons still to go.

## Requirements

Every lesson was measured on one PC, on Windows and on Linux. The pages show the outputs of the system you read them on,
and a button switches. Linux: CachyOS, GCC 16.2, the Vulkan loader and validation layer 1.4.370, Mesa 26.3's lavapipe;
[LINUX-SETUP.md](course/docs/LINUX-SETUP.md) lists the packages. Windows:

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
