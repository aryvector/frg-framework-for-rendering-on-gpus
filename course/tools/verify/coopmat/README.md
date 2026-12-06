# The cooperative-matrix check (Lesson 153)

The course's own device (lavapipe) has no `VK_KHR_cooperative_matrix`, so there Lesson 153's cooperative path was
compiled, validated with `spirv-val` and checked for its instructions, but never run. This folder runs it on your GPU.

**Double-click `VerifyCoopMat.bat`**, or run it from any terminal. It needs the Vulkan SDK, 1.3.255 or newer, and a C++
compiler: the same ones the rest of the course uses; it finds Visual Studio the way `frg\build.bat` does. It compiles
`portable.comp` and `coopmat.comp` with the SDK's `glslangValidator` (and checks them with `spirv-val` where the SDK has
it), builds `build153.cpp`, runs it, prints the report, saves it as **`coopmat_report.txt`** in this folder, and waits
for a key before closing.

The report names the device, says whether it lists the one shape the shader uses, 16 x 16 x 16, fp16 x fp16 -> fp32,
subgroup scope, and then, for each path: the largest difference from a CPU reference, and how many of 98,304 layout
values are wrong (they must be exact). With the validation layer installed, every validation error is counted, and any
error fails the run.

| What you see | What it means |
|---|---|
| `ALL PASSED, cooperative path included` | The cooperative path is verified on your GPU. |
| `PASSED, portable path only` | Your GPU does not list that shape; nothing about the cooperative path was tested. |
| `FAILED`, layout values wrong | A matrix layout or offset mistake in a shader or its dispatch. |
| `FAILED`, validation errors | The API is being misused; the first three messages are printed. |
| The build failed | The compiler's messages are printed from `build.log`. |

The course's `clean.bat` removes what this builds (the shaders, the program, the logs) and keeps `coopmat_report.txt`.
`VerifyWindows.bat` runs it as its test 21.
