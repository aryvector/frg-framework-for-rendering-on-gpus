# Linux setup

One command installs everything. Then `CheckSetup.sh` says whether anything is still missing.

## 1. Install the packages

**Arch, CachyOS, Manjaro**

```
sudo pacman -S --needed base-devel cmake glslang spirv-tools shaderc glfw vulkan-headers vulkan-icd-loader vulkan-validation-layers vulkan-tools vulkan-swrast
```

**Ubuntu, Debian**

```
sudo apt install build-essential cmake glslang-tools spirv-tools libshaderc-dev libglfw3-dev libvulkan-dev vulkan-validationlayers vulkan-tools mesa-vulkan-drivers
```

**Fedora**

```
sudo dnf install gcc-c++ cmake glslang spirv-tools libshaderc-devel glfw-devel vulkan-headers vulkan-loader-devel vulkan-validation-layers vulkan-tools mesa-vulkan-drivers
```

The course was tested with the first line, on CachyOS. The other two are the same tools under those systems' names, and
have not been tried: if one is refused, `CheckSetup.sh` still names each tool that is missing.

| It installs | What for |
|---|---|
| GCC (13 or newer) | builds your framework, its tests and the apps |
| CMake | builds `shadertool` and the course helper that `OpenCourse.sh` runs |
| the Vulkan headers and loader | the engine calls Vulkan from Lesson 05 on |
| the validation layer | reports a wrong Vulkan call, with the rule it breaks |
| glslang, SPIRV-Tools, shaderc | compile and check shaders |
| GLFW | opens a real window, when you ask for one |
| lavapipe (`vulkan-swrast`, or part of `mesa-vulkan-drivers`) | a GPU made of software: every check runs on it, with no graphics card |

## 2. Your graphics card (optional)

Most systems have its Vulkan driver installed already. If `vulkaninfo --summary` does not name your card, install the
driver: on Arch `vulkan-radeon` (AMD), `vulkan-intel` (Intel) or `nvidia-utils` (NVIDIA).

## 3. Check it

In a terminal, in the course folder:

```
cd frg
./CheckSetup.sh
./TestEngine.sh 1
```

The first names every tool and the Vulkan devices it finds, and ends with `Result: ready to build with g++`. The second
lists the functions you have not written yet, which on day one is all of them. That output means everything works. Then:

```
cd ..
./shadertool.sh --info
```

This builds shadertool on first run, which takes a minute, then prints your GPU's name and limits.

## Reading the course on Linux

Every page shows Linux's commands and outputs on Linux. The round button in the corner switches a page to Windows' and
back. Where a page names a script, `TestEngine.bat 5` is `./TestEngine.sh 5`, and so on for each of them.

| On Windows | On Linux |
|---|---|
| double-click `OpenCourse.bat` | `./OpenCourse.sh` |
| `RunApps.bat 56a window` | `./RunApps.sh 56a window` |
| `VerifyWindows.bat` | `./VerifyLinux.sh` |

## Another compiler, or the Vulkan SDK

- **Clang:** `CXX=clang++ ./TestEngine.sh 5`. Without `CXX`, the scripts take `g++`, then `clang++`.
- **LunarG's Vulkan SDK:** only needed when your system's packages are too old. Unpack it, run `source setup-env.sh` from
  its folder, and start the scripts from that terminal. They use the SDK that `VULKAN_SDK` names before the system's.
- **clang-tidy:** only `Review.sh` needs it. It is in the package `clang` (Arch) or `clang-tidy` (Ubuntu).

## If something still fails

| Message | Cause |
|---|---|
| `No C++ compiler found` | step 1: `base-devel`, `build-essential` or `gcc-c++` |
| `is too old for the course: it has no std::format` | GCC 12 or older: install `g++-13` or newer and set `CXX` to it |
| `Cannot find the Vulkan headers` | step 1, or `VULKAN_SDK` names a folder that is gone |
| `cmake: command not found` | step 1 |
| `VK_ERROR_INCOMPATIBLE_DRIVER`, or no Vulkan device | no Vulkan driver: install lavapipe from step 1's line |
| `Permission denied` when you start a script | the copy lost the files' run permission: `bash TestEngine.sh 5` works too |

## An honest note

The course is tested on one Linux machine: CachyOS, GCC 16.2, the Vulkan loader and validation layer 1.4.370, and Mesa
26.3's lavapipe. Lessons 76 and 79, and a part of 107, ran on an AMD Radeon RX 9070 XT. A newer or older validation
layer words some messages differently.
