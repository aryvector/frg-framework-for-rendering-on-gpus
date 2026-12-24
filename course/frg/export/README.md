# FRG

FRG is a small C++20 rendering framework on Vulkan 1.3, written while taking the FRG course. This folder is it on its
own: the framework, the libraries it uses, and the apps that were chosen when it was exported. It does not need the
course.

```
frg\include\     the headers: #include <Frg.hpp> for all of it, or one part, such as <Framework/Run.hpp>
frg\src\         the framework's .cpp files, built into the frg_impl library
frg\cmake\       frg_add_app() and the files that let other CMake projects find an installed FRG
third_party\     GLM, GLFW and stb_image, each with its licence
apps\NAME\       one app each: its Source\ and a CMakeLists.txt
build.bat        builds all of it on Windows, build.sh on Linux
```

## Build

You need CMake 3.20 or newer, a C++20 compiler and Vulkan: on Windows, Visual Studio's C++ tools and the Vulkan SDK (its
installer sets `VULKAN_SDK`); on Linux, GCC 13 or newer and your system's Vulkan and shaderc development packages. In a
terminal in this folder:

```
build.bat          on Windows
./build.sh         on Linux
```

It builds FRG and every app in `apps\` (Release), then installs FRG into `install\`. Each app ends up in
`build\apps\NAME\Release\`: `NAME.exe`, its `Source\` folder (the shaders are read from there at run time) and
`shaderc_shared.dll`. That folder is the whole app: copy it to run it somewhere else.

`build.bat check` does the same, then runs the first app offscreen for three frames and checks that it drew its
picture, `build\check\check.png`.

## Running an app

```
build\apps\NAME\Release\NAME.exe                     offscreen: it draws its frames and writes its picture, then stops
build\apps\NAME\Release\NAME.exe --window --frames 0   in a window, until you close it
build\apps\NAME\Release\NAME.exe --help              every option it takes
```

An app writes its log, run summary and picture to an `Output` folder beside the program, unless `--output_folder`
says where.

## A new app

1. Copy an app's folder in `apps\` and rename it: the folder's name is the program's name.
2. Change the code in its `Source\`. Every `.cpp` in `Source\` is built, and shaders go there too.
3. Run `build.bat` again.

The smallest app is a class derived from `FRG::Framework::App` and a `main` that runs it:

```cpp
#include <Framework/Run.hpp>
#include "MyApp.hpp"

int main(int argc, char** argv) { return FRG::Framework::Run<Apps::MyApp>(argc, argv); }
```

An app can also live outside this folder, in its own CMake project that uses the installed FRG. Its
`CMakeLists.txt` can be a copy of an app's, and it is built with:

```
cmake -S . -B build -DCMAKE_PREFIX_PATH=<this folder>\install
cmake --build build --config Release
```

## Licences

- FRG: MIT, in `LICENSE`.
- GLM: The Happy Bunny License or MIT, in `third_party\glm\LICENSE.txt`.
- GLFW: zlib/libpng, in `third_party\glfw\LICENSE.md`.
- stb_image: public domain or MIT, at the end of `third_party\stb_image.h`.
- shaderc (`shaderc_shared.dll`, copied from the Vulkan SDK beside each app): Apache 2.0, in the Vulkan SDK's
  licence files. Give its licence along with the DLL when you give an app to someone.
