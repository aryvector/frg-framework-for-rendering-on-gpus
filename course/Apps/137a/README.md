# App 137a: a gold ball three ways

Lesson 137, importance sampling. One gold ball, three times side by side, under a sky with a sun. Every pixel on the
ball is a **Monte Carlo estimate** of the light the ball sends to the eye, as [Lesson 136](../../lessons/136-monte-carlo-estimation.html)
taught: the average of 64 samples, each `f x L x cos(theta) / pdf` for a random direction, with `f` the microfacet
BRDF of [Lesson 39](../../lessons/39-a-microfacet-brdf.html). The three panels differ only in where the directions come
from: **uniform** over the hemisphere on the left, **cosine-weighted** in the middle, and drawn from the ball's own
**GGX lobe** on the right. All three have the same answer and cost the same; the grain falls from left to right, and
the right panel is nearly clean. That is importance sampling: draw the directions where the integrand is large, and
divide each sample by the pdf it was really drawn with.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Glossy>(argc, argv)`.
- `Source/Glossy.hpp` and `Source/Glossy.cpp`: the class `Apps::Glossy`, derived from `FRG::Framework::App`: its
  options, its Setup (the device, the picture, the pipeline) and its frame.
- `Source/Shaders/glossy.comp`: the three panels.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's.

## The device, the picture, the pipeline and the frame

- The device: compute, nothing more: the ball is worked out in the shader, not traced.
- The width must be three times the height (three square panels), else Setup ends with `InvalidArgument`; so must
  `--samples 0`.
- The **picture**: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source; written by `glossy.comp`,
  blitted onto the target pixel for pixel (with `--window` the target is a swapchain image without storage usage).
- One set layout for the compute stage: binding 0 a storage image (the picture). One set.
- The groups: `Pipelines::DispatchFor` (Lesson 55) of the target's size in groups of 8 x 8, checked by
  `ValidateDispatch` (a problem ends Setup, `NotSupported`). Logged: `X x Y groups of 8 x 8; N directions a pixel`.
- One compute pipeline from `Shaders/glossy.comp` with that layout and 8 bytes of push constants (`Glossy::Push`):
  `uint32_t samples`, `uint32_t seed`.
- The frame: the picture from `UNDEFINED` to `GENERAL`; the pipeline, the set, the push constants, the dispatch; the
  picture to `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit; the target to
  its final layout; one `Submit`.

## The shader

`Source/Shaders/glossy.comp` starts with these lines, the contract with the app, and these constants, which the checks
depend on:

```glsl
#version 450

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;

layout(push_constant) uniform Push
{
    uint samples;   // directions a pixel
    uint seed;      // mixed into every pixel's random numbers
} push;

const float kPi = 3.14159265358979;

// The camera: from kEye towards the ball's centre, the origin; the ball's radius is 1.
const vec3  kEye     = vec3(0.0, 0.0, 4.0);
const float kTanHalf = 0.32;   // the tangent of half the angle of view

// The ball: gold, a metal, Lesson 39's microfacet model with no diffuse part.
const float kRoughness = 0.35;
const vec3  kF0        = vec3(1.00, 0.71, 0.29);

// The sky: a ground below the horizon, a gradient above it, and a sun.
const vec3  kGround   = vec3(0.30, 0.24, 0.18);
const vec3  kHorizon  = vec3(1.00, 0.97, 0.90);
const vec3  kZenith   = vec3(0.35, 0.55, 0.95);
const vec3  kSun      = vec3(-0.45, 0.55, 0.70);   // towards the sun, not yet unit length
const float kSunCos   = 0.985;                     // the sun's edge: about 10 degrees from its centre
const vec3  kSunLight = vec3(6.0, 5.6, 4.8);
```

- **The sky** in a direction d: `kGround` where d.y is below 0, else `mix(kHorizon, kZenith, sqrt(d.y))`; plus
  `kSunLight` where `dot(d, normalize(kSun))` is above `kSunCos`.
- One invocation for each pixel (x, y); one outside the image's size returns. The panel is x over a third of the
  width: 0 uniform, 1 cosine-weighted, 2 the lobe's.
- **The camera's ray**: with `screen = ((x - panel x panelWidth, y) + 0.5) / (panelWidth, height) x 2 - 1`, the
  direction is `normalize((screen.x kTanHalf, -screen.y kTanHalf, -1))` from `kEye`. Where it misses the sphere of
  radius 1 about the origin, the pixel is the sky in that direction, each channel at most 1. Where it meets it, the
  nearer hit gives the normal n, and v is the ray's direction turned round.
- **The random numbers**: the pixel's state is `Hash(y * width + x) ^ push.seed`, `Hash` the "lowbias32" mix
  (`x ^= x >> 16; x *= 0x7feb352d; x ^= x >> 15; x *= 0x846ca68b; x ^= x >> 16`); each number is the state hashed
  again (passed `inout`), its top 24 bits over 2^24. A direction "cos(theta) c, angle phi" about n is turned to n by
  Duff and others' basis, as Lesson 136's App A.
- **The BRDF**, Lesson 39's specular part with no diffuse: `a = kRoughness^2`;
  `D = a^2 / (pi ((n.h)^2 (a^2 - 1) + 1)^2)`; `G = G1(n.l) G1(n.v)`, `G1(c) = c / (c (1 - k) + k)`,
  `k = (kRoughness + 1)^2 / 8`; `F = kF0 + (1 - kF0)(1 - h.v)^5`; `f = D G F / max(0.001, 4 (n.l)(n.v))`, every
  cosine kept from going below 0, h = normalize(v + l).
- **The three ways**, each sample drawing its numbers in this order:
  - uniform: cos(theta) = the first number, phi = 2 pi times the second; pdf = 1 / (2 pi);
  - cosine-weighted: cos(theta) = sqrt(1 - the first number), phi = 2 pi times the second; pdf = (n . l) / pi;
  - the lobe's: a facet normal h with cos(theta_h) = sqrt((1 - u) / (1 + (a^2 - 1) u)), u the first number, phi =
    2 pi times the second; l = reflect(-v, h); pdf = D(n.h) (n.h) / max(1e-8, 4 (h.v)).
- **The estimate**: a sample whose `n . l` is 0 or below, or whose pdf is 0 or below, adds nothing and still counts;
  the others add `f x Sky(l) x (n . l) / pdf`. The estimate is the sum over `samples`, stored with each channel at
  most 1.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--samples N` | directions a pixel | 64 |
| `--seed N` | mixed into every pixel's random numbers | 137 |

The checks run at 768 x 256 (`--width 768 --height 256`, the spec's `args` line). Try `--samples 4096`, 64 times the
work: by the square root (Lesson 136, Step 2) each panel's grain should fall about 8 times (not run here).

## The checks (`expected.spec`)

No stage 3 checks: the spec names no shader. Stage 5, the picture:

- The lobe's directions leave little grain
- The lobe's samples are weighed by the lobe's own pdf
- The ball's rim keeps Lesson 39's G
- Cosine-weighted samples are divided by cos(theta) / pi
- Uniform samples are divided by 1 / (2 pi)
- Every pixel draws its own directions

Some mistakes pass every check, and are wrong all the same: F held at F0 (gold reflects most of the light at every
angle, so the rim changes by about 0.01), and the pdf's guard left out (with these draws no pdf comes out 0). Lesson
137, Step 7 has the runs.

## Running it

```
RunApps.bat 137a
```
