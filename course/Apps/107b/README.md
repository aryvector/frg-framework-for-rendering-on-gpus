# App 107b: fireflies

Lesson 107, debugging work the CPU never issued. A meadow at night with 48 fireflies, every pixel lit by all of them
in one fragment shader. At a few pixels the shader goes wrong: a firefly sits exactly on the pixel's centre, the shader
divides by a distance of 0, and the pixel comes out black in the middle of the brightest light. Nothing on the CPU
knows which pixels, or why. So the shader says it itself, with `debugPrintfEXT`: the pixel, the firefly, and the number
it divided by. The app hears those lines through a messenger of its own, logs them, and in the next frame draws a
marker around every pixel it was told of. It uses two older lessons:
[75](../../lessons/75-buffer-device-address.html) (the fireflies are in no descriptor set: the shader is pushed the
fireflies' address and reads them through it) and [10](../../lessons/10-error-handling.html) (a debug messenger: what it
asks the layer for, its callback, its user data, and its destruction before the instance goes).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Fireflies>(argc, argv)`.
- `Source/Fireflies.hpp` and `Source/Fireflies.cpp`: the class `Apps::Fireflies`, derived from
  `FRG::Framework::App`: its options, its Setup, its frames and its Cleanup.
- `Source/Shaders/meadow.vert` and `Source/Shaders/meadow.frag`: one triangle over the whole target, and the light at
  each pixel.

## The fireflies

48 of them, made on the CPU with `FRG::Common::CpuRandom`, seeded with `--seed`. For each firefly k, in this order:

- x = 24 + 0.25 x `Below(1856)`, then y = 24 + 0.25 x `Below(1856)`: a place in pixels, on a quarter-pixel grid. A
  pixel (x, y) has its centre at (x + 0.5, y + 0.5), so about one firefly in sixteen lands exactly on a centre;
- its colour, entry `Below(4)` of (1.00, 0.85, 0.30), (0.70, 1.00, 0.35), (1.00, 0.60, 0.20), (0.45, 0.95, 1.00);
- its power, 30 + 10 x `Below(8)`;
- its phase, 0.37 k (no random number).

They go into one buffer, storage and shader-device-address usage, host-visible, 32 bytes each, as the shader reads
them (`std430`): the position (`vec2`, byte 0), the power (`float`, 8), the phase (`float`, 12), the colour (`vec3`,
16), and four bytes unused. The buffer is 15 bytes larger than the fireflies, and they start at its first address
that is a multiple of 16: the shader's reference declares 16, its load of a firefly is marked `Aligned 16`, and the
address must be as aligned as that (`VUID-RuntimeSpirv-PhysicalStorageBuffer64-06315`); Vulkan does not promise it of
the buffer's own address. The fireflies' address: the buffer's address plus 15, divided by 16, times 16. That is the
address the shader is pushed.

## The meadow

`meadow.vert` draws one triangle that covers the target, from `gl_VertexIndex` alone. `meadow.frag` is pushed the
fireflies' address (`uint64_t`, byte 0), the count (`uint`, 8) and the time, the frame's index (`float`, 12), and from
the last step a guard (`uint`, 16): 24 bytes. It makes the address a reference to an array of fireflies, and for the
pixel at `gl_FragCoord.xy`:

- the night: `mix((0.010, 0.020, 0.045), (0.020, 0.050, 0.040), gl_FragCoord.y / 512)`;
- for each firefly: d = the pixel's place minus the firefly's; r2 = d . d; its pulse, 0.7 + 0.3 sin(phase + 0.35
  time); the light it adds, colour x (power x pulse / r2);
- the colour written: light / (1 + light), each component, alpha 1.

Where a firefly is on the pixel's centre, r2 is 0. On the course's GPU the light added is then infinite, the colour
infinity over infinity, which is no number, and the pixel is stored as rgb(0, 0, 0). What a division by 0 gives is not
the same on every GPU.

## The printf, and who hears it

- **The shader**: where the light a firefly adds has an infinite component or one that is not a number (`isinf`,
  `isnan`), and only there, it prints one line with `debugPrintfEXT` (the GLSL extension `GL_EXT_debug_printf`):
  `hot pixel (%d, %d): firefly %u, r2 = %f`, the pixel's whole-number coordinates, the firefly's number, and r2.
- **The layer**: its debug printf must be on when the instance is made. The framework makes the instance inside
  `CreateDevice`, so before that the app sets the environment variable `VK_KHRONOS_VALIDATION_ENABLES` to
  `VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT` (`setenv`; on Windows `_putenv_s`). Both layers measured for this
  course read that variable, 1.3.275 and 1.4.357; the newer one also has `VK_LAYER_PRINTF_ENABLE`, which the older
  does not know. If `VK_LAYER_ENABLES` is set where you run the app, the layer reads that one instead (Lesson 109
  measures it): unset it.
- **The messenger**: the layer hands a shader's lines to messengers that ask for the information severity; the
  framework's asks for warnings and errors only. The app makes one of its own on `Instance().Handle()` with
  `vkCreateDebugUtilsMessengerEXT`: severity `INFO`, type `VALIDATION`, its callback, and the app itself as the user
  data. The callback finds `hot pixel (` in the message, reads the four values out of the line, keeps them in the
  app, and returns `VK_FALSE`. `Cleanup` destroys the messenger.
- **The app**: the lines of a frame arrive while the framework waits for that frame. At the start of the next frame
  the app logs them (when they have changed) as `the shader printed: hot pixel (155, 232): firefly 17, r2 = 0`, and
  keeps them for that frame's markers.

A **marker** is a frame of 17 x 17 pixels, 2 thick, rgb(255, 43, 214) (`0xFF2BD6`), around a reported pixel (x, y):
four rectangles painted after the meadow, from (x - 8, y - 8) 17 x 2, from (x - 8, y + 7) 17 x 2, from (x - 8, y - 6)
2 x 13, and from (x + 7, y - 6) 2 x 13. A marker that would leave the target is not drawn.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed N` | which meadow: where the fireflies sit | 110 |
| `--guard` | the fix the reports point to: r2 is never taken below 0.25 (`max`) | off |

With seed 110, three fireflies are on a pixel's centre: 17, 42 and 47, at pixels (155, 232), (331, 320) and (231,
476).

## The checks (`expected.spec`)

`RunApps` runs the app with `--frames 2`; the picture is frame 1, whose markers are what the shader printed in frame
0.

Stage 3, the fragment shader: **The shader reads the fireflies through the buffer's address**.

Stage 5, the picture:

- The shader's printf is on: firefly 17's hot pixel is marked
- The app's messenger hears the layer's information: firefly 42's is marked
- The last firefly is read too: firefly 47's is marked
- A marker is a frame around the pixel, not a patch over it
- A firefly beside a pixel's centre is not reported
- The first firefly is where the address points
- The forty-second firefly keeps its colour

## Running it, both ways

```
RunApps.bat 107b
```

`RunApps` runs the meadow as it is, hot pixels and all: marking them is the assignment. Then run the fix by hand, from
the course's folder:

```
Apps\107b\Build\app.exe --frames 2 --guard
```

On the course's GPU: no line from the shader, no marker, and the three pixels as bright as their neighbours. The
layer's warnings, three with layer 1.4.357, are in every run of this app with validation on: that the variable is
deprecated (the newer layer would rather have `VK_LAYER_PRINTF_ENABLE`), that printf's lines come at the information
severity, and, as the device is made, which features the layer switched on for its own use.

Only `setenv` was run for this course: the Windows branch, `_putenv_s`, was not. What a division by 0 gives is the
GPU's to decide: on another GPU the three pixels may not be black, and the shader's test may not see them.
