# Frame-debugger practice

A small scene - two textured cubes on a floor - with eight mistakes you can switch on, one at a time. None of them
is reported by the validation layer: each is legal Vulkan that draws the wrong picture. Finding them is what a frame
debugger is for. The exercises are on the course page **Practice: find it in the frame debugger**.

    build.bat
    practice --bug 3 --out bug3.png
    practice --bug 3 --validate          the validation layer's verdict: validation: 0 messages

**In RenderDoc:** File > Launch Application. Executable: this folder's `practice.exe`; working directory: this
folder; command-line arguments: `--bug 3`. Launch. There is no window - the program marks its own frame through
RenderDoc's in-app API and says "RenderDoc is attached: this frame will be captured." The capture appears in the
launch tab; open it.

`Practice.cpp` holds the mistakes too. Reading it is the "I give up" button.

`scene.vert` and `scene.frag` are the shaders; `scene_vert.spv.h` and `scene_frag.spv.h` are them compiled, with
debug information so RenderDoc shows the GLSL. To rebuild those after changing a shader:
`glslangValidator -V -g --target-env vulkan1.3 --vn scene_vert_spv -o scene_vert.spv.h scene.vert` (and the same for
`frag`). `renderdoc_app.h` is RenderDoc's in-app API header, MIT licensed.
