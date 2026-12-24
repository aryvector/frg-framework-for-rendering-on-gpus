# Windows setup

This is the guide for Windows; for Linux read [LINUX-SETUP.md](LINUX-SETUP.md). Three things to install. Nothing needs a Developer Command Prompt — the scripts
find Visual Studio themselves.

## 1. A C++ compiler

**Visual Studio Build Tools** is the least trouble. It is free and does not
require full Visual Studio.

1. Go to <https://visualstudio.microsoft.com/downloads/>
2. Scroll to **Tools for Visual Studio**, download **Build Tools for Visual Studio**
3. In the installer tick **Desktop development with C++**, then install

About 2 GB. Nothing else in that list is needed.

The scripts build with Visual Studio's compiler only.

### Why `g++` was not recognised

`g++` is a Unix compiler and Windows does not ship one. Visual Studio's
compiler is `cl.exe`, and it is deliberately kept off the global PATH — it only
appears inside a "Developer Command Prompt for Visual Studio", because several
Visual Studio versions can be installed side by side and each needs different
environment variables.

`FindCompiler.bat` does what that command prompt does. It asks `vswhere.exe`,
which ships with the Visual Studio Installer at a known location, where Visual
Studio is, then runs its `vcvars64.bat`. So a plain `cmd` window works.

## 2. CMake

<https://cmake.org/download/> — the Windows x64 installer. **Tick "Add CMake to
the system PATH"** during installation.

`shadertool` builds with it, and so does the course helper that `OpenCourse.bat` runs
and that records your results. The engine's tests and the apps build without it.

## 3. The Vulkan SDK

<https://vulkan.lunarg.com/sdk/home#windows>

Needed for `shadertool`: headers, the loader, `glslangValidator` for compiling
shaders and `spirv-val` for validating them. The installer sets `VULKAN_SDK` and
adds its tools to PATH.

Needed for the engine lessons too. I once said they compile without it; that was
wrong. The engine's headers use Vulkan's types, and from Lesson 05 your engine calls
Vulkan, so both the headers and the loader's library are required. The scripts pass
`%VULKAN_SDK%\Include` to the compiler and link `vulkan-1.lib` for you.

The validation layer comes with the SDK; the course is run with its layer 1.4.357. Pages not yet redone on Windows
quote layer 1.3.275, which words and lays out its messages otherwise: 1.4.357 puts no `[ ID ]` or `MessageID` at the
start of the text, and some checks have IDs of their own. The pages that quote messages say so, and Lesson 109
measures both versions side by side.

**If you have just installed the SDK, open a new terminal.** Environment
variables set by an installer do not reach shells that were already running,
and `VULKAN_SDK` is how the scripts find it.

## 4. clang-tidy (optional)

Only `frg\Review.bat` needs it: it reads your code the way a reviewer would, and
nothing in it fails your tests. Install LLVM with the Windows x64 installer,
`LLVM-<version>-win64.exe`, from <https://github.com/llvm/llvm-project/releases>.

The installer offers to add LLVM to PATH. If your PATH is already longer than
1024 characters it says "PATH too long installer unable to modify PATH!", and
installs everything else anyway. `Review.bat` does not need PATH: it also looks
in `C:\Program Files\LLVM\bin`, and in Visual Studio's own copy, which the
installer's "C++ Clang tools for Windows" component adds. To run `clang-tidy`
from a terminal yourself, add `C:\Program Files\LLVM\bin` under "Edit
environment variables for your account" (Path, Edit, New), then open a new
terminal. Do not use `setx` for this: it cuts the value to 1024 characters, and
the end of your PATH with it.

## If anything fails, run this first

```
cd frg
CheckSetup.bat
```

It reports which Visual Studio installations exist, whether the C++ compiler
tools are among them, and which other tools are on PATH. That distinguishes the
two common cases: Visual Studio absent, versus Visual Studio present without
the C++ workload.

**The second is by far the more common.** Visual Studio installs the IDE and
the C++ compiler as separate components. Installing Visual Studio and not
ticking "Desktop development with C++" gives you an editor and no compiler.
Open "Visual Studio Installer" from the Start menu, press Modify, tick it, and
press Modify again.

## Checking it worked

From a normal Command Prompt, in the course folder:

```
cd frg
TestEngine.bat list
TestEngine.bat 1
```

The first lists the lessons. The second reports which functions you have not
written yet, which on day one is all of them. That output means everything is
working.

Then:

```
cd ..
shadertool.bat --info
```

This builds shadertool on first run, which takes a minute, then prints your
GPU's name and limits.

## If something still fails

| Message | Cause |
|---|---|
| `No C++ compiler found` | Step 1 did not complete, or "Desktop development with C++" was not ticked |
| `cmake is not recognized` | Step 2, or PATH was not ticked during install |
| `glslangValidator not found` | Step 3 |
| `clang-tidy is not installed` | Step 4 |
| `vkCreateInstance failed: VK_ERROR_INCOMPATIBLE_DRIVER` | No Vulkan driver the loader can use (shadertool says this with the driver hidden), or one too old for Vulkan 1.3. Install or update it from your GPU vendor |

## An honest note

The course is tested on one machine: Windows 11, MSVC 19.51 (Visual Studio 2026
Build Tools), the Vulkan SDK 1.4.357, and Mesa's lavapipe, a CPU standing in for the
GPU. `VerifyWindows.bat` ran every script there on 3 December 2026; a real GPU was not
used. If a script misbehaves, the underlying command is plain enough to run by hand, in
`frg`, from a "Developer Command Prompt for Visual Studio". Until Lesson 01's functions
are written, its link fails on each of them:

```
if not exist build mkdir build
cl /nologo /std:c++20 /EHsc /I include /I third_party /I tests /I "%VULKAN_SDK%\Include" ^
   tests\TestMain.cpp tests\Test01UniqueHandle.cpp /Fe:build\FrgTests.exe
```

MSVC 19.51 first warns twice about `third_party\doctest.h` (C5285, which `TestEngine.bat`
silences), then prints `error LNK2019: unresolved external symbol` once for each of the
nine functions, and ends with `fatal error LNK1120: 9 unresolved externals`.

Tell me what it printed and I will fix the script.
