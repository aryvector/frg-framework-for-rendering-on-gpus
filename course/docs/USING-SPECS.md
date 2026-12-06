# Using a shader spec

A shader lesson tells you what to produce. The spec checks whether you did.

## The loop

```
shadertool.bat --file myshader.frag --check shader-specs/lesson04.spec
```

Write, run, read the failures, fix, run again.

Paths inside a spec resolve against the spec file, so the command works from
anywhere: the course root, `shader-specs/`, or your own scratch folder.

## What you get back

```
[shadertool] wrote .frg_check.png (256x256)

Lesson 04 · Colour from maths

  FAILED   The right edge reaches full red
           pixel (253, 128) is rgb(240, 0, 0), expected rgb(255, 0, 0) within
           10

           Why this matters
             Dividing by resolution should give very nearly 1.0 at the far
             edge.

           Hint
             gl_FragCoord.x at the last column is 255.5, not 256. Think about
             what that does to your ratio.


  5 of 6 passing.   Add --verbose to see the checks that passed.
```

That is a real run, of a shader that divides by 1.05 times the width. One failure at
a time is the intended way to read it: each check names a single property, so start
with the top one.

`--verbose` also lists the checks that passed, which is useful when you want to
see what you have already satisfied rather than only what remains.

## The two kinds of check

**Image checks** render your shader offscreen at a fixed time and inspect the
pixels. Reproducible, and they need a Vulkan device.

**Method checks** read the compiled SPIR-V and require or forbid particular
instructions. They need no GPU at all, so they still work over SSH or on a
machine with no driver: there, shadertool says it could not render, skips the
image checks, and runs these.

The second kind exists because output alone is not enough. Lesson 29 asks you to
work out the mip level yourself and give it to `textureLod`. A shader that calls
`texture()` instead lets the GPU work the level out from the same derivatives, and
it passes every pixel check even with your own level wrong: measured, 14 of 16 checks
pass, and the two that fail are `requires OpImageSampleExplicitLod` and
`forbids OpImageSampleImplicitLod`. They are the only thing that catches it.

## What your shader is given

Every shadertool shader can use this block. It is bound automatically.

```glsl
layout(push_constant) uniform PC {
    mat4  u_mvp;         // mesh modes; identity for a fullscreen quad
    vec4  u_camera;      // xyz = camera world position
    vec4  u_light;       // xyz = light world position
    vec2  u_resolution;  // framebuffer size in pixels
    vec2  u_mouse;       // cursor position, pixels, origin top-left
    float u_time;        // seconds, fixed during a check
    int   u_frame;       // frame counter
} pc;
```

In quad mode you also get `layout(location = 0) in vec2 v_uv`. In mesh modes you
get `v_uv`, plus `v_normal` at location 1 and `v_world` at location 2.

When a spec declares a texture, it is bound for you:

```glsl
layout(set = 0, binding = 0) uniform sampler2D u_tex;
```

Run `shadertool.bat --dump-defaults defaults` to see the exact vertex shaders in use.

## Seeing it rather than checking it

While working, run it in a window:

```
shadertool.bat --file myshader.frag
```

`R` reloads, `S` screenshots, `Space` pauses time, `Esc` quits. The shader
hot-reloads when you save, and a compile error prints with line numbers while
the previous shader keeps running, so a typo never costs you the session.

Note that a check renders at its own size and a fixed time, so a shader that
looks right in the window can still fail. When that happens, render at the
spec's settings and look at the image:

```
shadertool.bat --file myshader.frag --headless --size 256 256 --time 0 --out mine.png
```

## Reading a spec

They are plain text and worth opening. `shader-specs/README.md` documents the
keywords. Writing one yourself is a genuinely useful exercise: take a shader you
already have, work out what would have to be true of its output, and write it
down. Turning "it looks right" into something a machine can check is most of
what test engineering is.
