# shadertool

A standalone Vulkan shader runner. Separate from the `gpud` library you are
building, on purpose: a broken library must never stop you doing a shader lesson.

You should not need to edit this. It is a tool.

## Build

Needs the Vulkan SDK (for headers, the loader, `glslangValidator` and
`spirv-val`), Visual Studio's C++ compiler, and CMake 3.20+. GLFW comes with it.

`shadertool.bat`, in the course folder, builds it the first time it runs (17 seconds
on the course's machine) and then runs it. It builds with these two commands, from the course
folder:

```
cmake -S shadertool -B shadertool\build -DCMAKE_BUILD_TYPE=Release
cmake --build shadertool\build --config Release
```

## Use

From the course folder, or any folder: `shadertool.bat` runs it from yours, so the
paths you type mean what they say.

| Command | What it does |
|---|---|
| `shadertool.bat mine.frag` | a window, the fullscreen quad |
| `shadertool.bat mine.frag --geometry sphere` | a window, an orbiting lit sphere |
| `shadertool.bat mine.frag --geometry sphere-low --headless --size 256 256 --out lit.png` | the low-poly sphere Lesson 09's checks draw |
| `shadertool.bat mine.frag --headless --out a.png` | an offscreen capture, no window |
| `shadertool.bat mine.frag --validate` | compile and `spirv-val`, then exit |
| `shadertool.bat mine.frag --seconds 20` | a window that closes itself after 20 seconds |
| `shadertool.bat --info` | the GPU's capabilities |
| `shadertool.bat --dump-defaults defaults` | write the built-in shaders out |

Keys: `R` reload, `S` screenshot, `Space` pause time, `Esc` quit.

`--geometry` takes `quad` (the default), `sphere` (48 rings and 96 sectors), `sphere-low` (6 rings and 12 sectors:
big triangles, so a missing `normalize` of the blended normal shows), `cube` or `plane`. A spec's render line takes
the same names after `geometry`.

Shaders hot-reload on save. If a compile fails you get glslang's error with line
numbers and the previous shader keeps running, so a typo never kills your session.

## What you get in a shader

One push-constant block, always bound, exactly 128 bytes (Vulkan's guaranteed
minimum, so it works everywhere):

```glsl
layout(push_constant) uniform PC {
    mat4  u_mvp;         // mesh modes; identity in quad mode
    vec4  u_camera;      // xyz = camera world position
    vec4  u_light;       // xyz = light world position
    vec2  u_resolution;  // framebuffer size in pixels
    vec2  u_mouse;       // cursor position, pixels, origin top-left
    float u_time;        // seconds, pausable
    int   u_frame;       // frame counter
} pc;
```

In quad mode the built-in vertex shader draws one oversized triangle and gives
you `layout(location = 0) in vec2 v_uv`. In mesh modes you get `v_uv`,
`v_normal` (location 1) and `v_world` (location 2).

Run `--dump-defaults <dir>` to see the exact built-in vertex shaders.

## Flags worth knowing

`--validate` needs no GPU at all. It compiles both stages and runs `spirv-val`,
then exits with a non-zero code on failure, so it works in a pre-commit hook.

`--headless` renders offscreen and writes a PNG without opening a window, which
makes shader output diffable and gives you a way to check a shader over SSH.

`--strict` turns any Vulkan validation error into a non-zero exit code.

`--viewports N` splits the window into N viewports and draws N instances, for
the viewport-array lesson. `--subgroups` enables the subgroup extensions.

## Honest limitations

**Textures are supported.** `--texture file.png` loads an image, uploads it,
builds a mip chain and binds it at set 0, binding 0. Declare it in a shader as
`layout(set = 0, binding = 0) uniform sampler2D u_tex;`. Use `--filter nearest`
for exact texel values and `--no-mips` to skip the chain. `--address U V` sets the
sampler's address mode across and down: `repeat` (the default), `mirror`, `clamp`
(to the edge), `border` (opaque black) or `mirrorclamp` (which needs the device's
`samplerMirrorClampToEdge` feature; Lesson 27). `--mag-filter`, `--min-filter` and
`--mip-filter` (linear or nearest) set one filter each, over `--filter`, and
`--anisotropy N` turns on anisotropic filtering up to N samples, which needs the
device's `samplerAnisotropy` feature and N within `maxSamplerAnisotropy` (Lesson 28).
In a spec, the render line takes `texture <file>`, `filter <linear|nearest>`,
`nomips`, `address <u> <v>`, `magfilter`, `minfilter`, `mipfilter` and
`anisotropy <n>`.

## Part 4 support

    --indirect <n>       issue n draws from a GPU buffer rather than from the CPU
    --buffer <file.bin>  with --compute: a storage buffer at binding 1, filled with
                         the file's bytes exactly. No layout is imposed, so a
                         C++ struct that disagrees with std430 fails as it would
                         in a real renderer
    --cull <file.comp>   a compute pass that writes the indirect commands and the
    --objects <n>        count (bindings 0 and 1); the draw then reads both
    --cull-instances     with --cull: an instance list at compute binding 2, read
                         by the vertex shader at set 0, binding 0
    --indirect-table <f> draw commands from a file, one per line:
                         vertexCount instanceCount firstVertex firstInstance
    --indirect-count <n> the CPU submits room for --indirect draws; the GPU-side
                         count says how many happen (vkCmdDrawIndirectCount)
    --targets <n>        n colour attachments. Outputs become out0.png,
                         out1.png and so on
    --mesh <file.mesh>   a mesh shader, replacing the vertex stage and input
                         assembly. The fragment shader is still --file
    --task <file.task>   a task shader in front of it, optional
    --mesh-groups x y z  workgroups for vkCmdDrawMeshTasksEXT; default 1 1 1
    --geometry-file <f>  an indexed mesh for the classic pipeline (Lesson 91's format)
    --prepass <frag>     two passes: this shader draws into intermediate targets,
                         then the main shader runs full-screen and samples them at
                         set 0, bindings 0.. (nearest, clamped: use texelFetch)
    --prepass-vert <v>   the first pass's vertex shader
    --resolve-buffer <f> a storage buffer for the second pass, repeatable; bindings
                         follow the sampled targets in set 0
    --prepass-format <f> per target: rgba8 rgba16f r32f r32ui rg32ui
    --prepass-scale <s>  intermediate size relative to the output
    --prepass-round up|down  how a fractional size rounds (default up)
    --stats              count the draw's work with a pipeline-statistics query.
                         Counts, not times: the same on any machine doing the
                         same work. Check a counter against something you can
                         see before trusting it
    --mesh-buffer <file> storage buffer for task and mesh shaders; repeatable,
                         bindings 0, 1, 2 ... in order. Raw bytes, no layout

A mesh run launches workgroups rather than vertices, so the draw is
vkCmdDrawMeshTasksEXT(1, 1, 1) — one group, which the lessons change.

`--indirect` asks the device for `multiDrawIndirect` and falls back to one call
per draw when it is absent, printing why. That fallback is not a workaround —
it is what a renderer has to do on such a device, and it gives back the CPU
cost indirect drawing existed to remove.

Multi-pass is still unsupported. Part 3 needs them and they will
arrive then.

## What was actually tested

The build machine has no graphics card, so the renderer was exercised under
**lavapipe**, Mesa's CPU implementation of Vulkan. That is a real Vulkan 1.4
driver executing real command buffers; only the silicon is missing.

Verified by execution, with the Khronos validation layers enabled and `--strict`
turning any validation error into a non-zero exit code:

- headless rendering to an offscreen image, and reading it back to a PNG, in
  both quad and mesh modes;
- all four geometries: fullscreen quad, sphere, cube and plane, the last three
  exercising vertex buffers, index buffers, depth attachment and the orbit
  camera;
- `--check` end to end, on a shader that passes and one that fails, with the
  failures reported correctly;
- `--validate`, `--info`, `--dump-defaults`, `--help` and argument parsing.

Every one of those ran clean: **zero validation errors**.

Not verified, because it needs a display rather than a GPU: the windowed path.
Window creation, swapchain acquire and present, hot reload on file change, and
screenshot capture from a live swapchain image are compiled and reviewed but
never executed. If something misbehaves there, run the same shader through
`--headless --out test.png` first: if that works, the problem is in
presentation rather than in your shader.

## GLFW

The live preview window uses GLFW. An installed GLFW is used when CMake finds one; if none is
installed, the copy of GLFW 3.4 in `third_party/glfw` is built instead (zlib licence, see its
LICENSE.md) — nothing to install.

## The spec format

A spec is plain text: a few lines about the render, then checks. Each check is one line, followed by its
`title` (the property, as a sentence), `why` (why it matters — printed when it fails) and `hint` (what to
reconsider, never the answer). Lines starting with `#` are comments.

| Line | Checks |
|---|---|
| `pixel x y rgb r g b tol t` | one pixel is that colour, each channel within t |
| `mean low high` | the whole image's average brightness, (r + g + b) / 3 / 255, is in the range |
| `region x0 y0 x1 y1 mean low high` | a rectangle's average brightness is in the range; x1 and y1 are exclusive |
| `region x0 y0 x1 y1 spread low high` | how much a rectangle's pixels scatter — the standard deviation of their brightness — is in the range |
| `monotonic row channel increasing` (or `decreasing`), optionally `from x0 to x1` and `rise N` | along one row, one channel (r, g or b) never turns back by more than 1 level; with `rise N` it must also change by at least N levels from x0 to x1 (a constant never turns back, so without it a flat channel passes) |
| `symmetric x` or `symmetric y` | the image mirrors about that axis |
| `requires OpName` / `forbids OpName` | the compiled shader does, or does not, contain that SPIR-V instruction (or `GLSL.Name` for a GLSL.std.450 function) |
| `requires OpA or OpB` / `forbids OpA or OpB` | at least one of them appears / none of them does. `discard` is `OpTerminateInvocation` with glslang up to 15.3 and `OpDemoteToHelperInvocation` from 15.4 when the target is Vulkan 1.3, so a check for it names both |
| `shader FILE`, `args ...` | nothing here: in an app's `expected.spec`, RunApps reads them (the shader stage 3 checks, relative to `Source/`, and the options stage 4 runs the app with) |

Opcode names come from the table in `src/ShaderCheck.cpp`; a name that is not in it is a spec error that rejects the
whole spec. To check a new instruction, add it there with its number from the official `spirv.hpp`.

`spread` is how a spec says "this should be noisy" or "this should not be": two estimators with the same
average can differ only in how much their pixels scatter, and Part 6 is largely about that difference.
