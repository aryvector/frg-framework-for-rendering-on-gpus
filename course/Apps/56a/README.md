# App 56a: a Mandelbrot postcard

Lesson 56, the dispatch model. A compute shader paints a postcard of the Mandelbrot set, one invocation a pixel; the
app lays the card on a table and the framework captures it. It also uses three older lessons:
[15](../../lessons/15-buffers-and-staging.html) (HostBuffer: the palette and the view reach the shader in a buffer),
[46](../../lessons/46-gamma-and-colour.html) (a palette mixed in light, stored with the sRGB curve) and
[26](../../lessons/26-images-and-layouts.html) (each image in the layout its next user expects, a barrier between two
writes).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Postcard>(argc, argv)`.
- `Source/Postcard.hpp` and `Source/Postcard.cpp`: the class `Apps::Postcard`, derived from `FRG::Framework::App`: its options,
  its Setup and its frames.
- `Source/Shaders/postcard.comp`: the compute shader that paints the card.

## What it draws

- The **target**: the framework's, 512 x 512 by default, `R8G8B8A8_UNORM`. Every frame it starts in `UNDEFINED`, and
  the app leaves it in `frame.Target().FinalLayout()`.
- The **table**: the whole target cleared to `2E3440`, stored as it is.
- The **card**: an image of the app's own, 481 x 321, `R8G8B8A8_UNORM`, usage storage and transfer source, written by
  the compute shader and blitted onto the target at `((width - 481) / 2, (height - 321) / 2)`, (15, 95) by default, at
  its own size, with `VK_FILTER_NEAREST`. Why not write the target directly: with `--window` the target is a swapchain
  image, `B8G8R8A8_UNORM`, made without storage usage, so no shader may store to it; the blit converts the format.
- On the card, the **picture**: its top 297 rows. Pixel (x, y) is the point c of the plane
  `centre + (x - 240, 148 - y) × scale`, where `scale = 3.2 / (zoom × 480)`: 3.2 units across at zoom 1, y up. z
  starts at 0 and becomes z² + c until |z|² passes 256² or `iterations` steps are done. A point that never escaped is
  inside the set: black. Otherwise its colour is the palette at `t = 1 - exp(-s / 24)`, with
  `s = n + 1 - log2(log2(|z|))`, n the steps it took.
- Under it, the **strip**: the card's last 24 rows, the palette from t = 0 at column 0 to t = 1 at column 480,
  `t = x / 480`.
- The **palette**: five stops at t = 0, 1/4, 1/2, 3/4, 1, written as sRGB bytes: `0B1E3F`, `1F6E8C`, `F2E3B3`,
  `F29D35`, `B23A1E`. The app decodes each to linear light on the CPU (`Common::SrgbToLinear`, each channel); the
  shader mixes the two stops around t in linear light and encodes the result with the sRGB curve just before it stores
  it. The card is `UNORM`: it stores what it is given, so the curve is the shader's.

## The shader and the app

- `Source/Shaders/postcard.comp`: local size 8 x 8. Set 0, binding 0: the card, `rgba8`, `writeonly image2D`.
  Binding 1: a `readonly` std430 storage buffer: `vec2 centre`, `float scale`, `uint iterations`, `vec4 stops[5]`
  (96 bytes). An invocation past the card's edge returns at once.
- The C++ side writes the same block as a struct of the same layout (`glm::vec2`, `float`, `uint32_t`, `glm::vec4[5]`)
  and makes the buffer with `Resources::HostBuffer`, usage `STORAGE_BUFFER`, once, in Setup, after every field is
  filled.
- The groups: `Pipelines::DispatchFor` of 481 x 321 for 8 x 8, checked with `ValidateDispatch` against
  `QueryComputeLimits` before anything is recorded (Lesson 55): 61 x 41.
- One frame: the card from `UNDEFINED` to `GENERAL`; the dispatch; the card to `TRANSFER_SRC_OPTIMAL`; the target from
  `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the clear; a barrier from the clear's write to the blit's write; the blit; the
  target to its final layout; one `Submit`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--centre_x X` | the real part at the middle of the picture | -0.6 |
| `--centre_y Y` | the imaginary part at the middle of the picture | 0 |
| `--zoom Z` | how far in: 1 shows 3.2 units across | 1 |
| `--iterations N` | the most steps before a point counts as inside | 200 |

Try `--centre_x -0.75 --centre_y 0.1 --zoom 12`, the valley between the cardioid and the bulb on its left (and
`--window`, on a machine with a display: this course's machine has none, so no window has been opened here).
The checks run with the defaults.

## The checks (`expected.spec`)

Stage 3, the shader: **The card is written as a storage image**.

Stage 5, the picture, at the default size and options:

- The table around the card is cleared
- The strip starts with the palette's first stop
- The palette reaches the shader, stop by stop
- The middle of the strip is the third stop
- Between two stops the palette is mixed in light
- The last column is covered
- The last row is covered
- Inside the set is black
- The needle points left

Stage 4 is where a layout or a barrier done wrong shows: RunApps runs the app with validation and synchronization
validation on, and stops on any validation error or synchronization hazard (validation layer 1.4.357 writes a hazard
as "... hazard detected", 1.3.275 as `SYNC-HAZARD-...`). On the course's GPU none of those mistakes changes a pixel. A
missing bounds check changes nothing either: Vulkan says a write outside an image "is discarded" (Vulkan-Docs 1.4.357,
"Image Writes"). Write it anyway, and check it by reading.

## Running it

```
RunApps.bat 56a
```
