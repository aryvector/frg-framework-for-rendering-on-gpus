lesson: 39
title: A microfacet BRDF
emoji: 🔬
kind: Shader
time: about an hour and a half: ten minutes of warm-up, fifty of reading with measurements, then five questions and one shader of your own.

# Warm-up

One fixit from Lesson 38, about ten minutes. A colleague's floor glares too brightly: before you open a hint, say
which angle Schlick's term needs for one light's highlight.

@fixit 38a

# Before you start

@outcome
The specular part built the way physically based renderers build it: a rough [[surface]] as countless tiny mirrors.
Three terms: how many face the right way (D, GGX's distribution), how many of those neither the light nor the eye is
blocked from (G, Smith's shadowing), and what each [[reflects]] (F, Lesson 38's Fresnel). All divided by
4 cos(to L) cos(to V). Worked out: that the distribution adds up as it must, and what the lobe sends back at each angle
with and without G; measured: the sphere drawn each way. Then you work the model with numbers and write the shader
yourself, with the six checks in `shader-specs/lesson39.spec` passing, and the one in
`shader-specs/lesson39-low.spec`, the same model on the low-poly sphere.

**Time:** about an hour and a half. Ten minutes of warm-up, fifty of reading with measurements, then five questions
and one shader of your own, with no lines given.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A surface of tiny mirrors {background}

N is the [[surface]]'s normal, L and V point towards the light and the eye, and H is half-way between L and V (Lesson
09, Step 3). A lobe is the shape of a BRDF: how much light it sends towards each direction (Lesson 35, Step 3).
Lesson 35's lobe, the cosine between N and H to a power s, was a shape chosen to look right. Lessons 35 and 38 found
what it gets wrong: it sends back less light the more the light is at a slant (Lesson 35, Step 6). So the rise that
Fresnel's reflectance promises at a glancing angle does not appear (Lesson 38, Step 5). The microfacet model starts
from what a rough [[surface]] is:

@figure facets

Seen close enough, it is made of flat facets, each a perfect mirror. A mirror sends light from L to V only if its
normal is H. So the light a rough [[surface]] sends towards the eye is the share of its facets that face H, times what
each [[reflects]], less those that cannot be reached. Lesson 35, Step 6's Deeper box already measured one form
of this, (s + 2) / (2π) × (N · H)^s / (4 cos(to L) cos(to V)), and found it kept the light at 60 degrees (0.971 to
1.000); Step 5 shows what happens at a steeper slant.

## Step 2 · D: how many facets face H {background}

A solid angle measures a set of directions by the area they cover on a sphere of radius 1, and the hemisphere is
every direction above the [[surface]] (Lesson 35, Step 2). D(H) is the distribution of the facets' normals: how densely
the facets' area faces each direction, per unit of solid angle. It is a density, not a share: it can be far above 1
where the facets crowd round one direction. GGX's, the one most renderers use:

```
a = roughness²
D = a² / (π × (cos²(N to H) × (a² − 1) + 1)²)
```

The roughness is the artist's number, 0 for a mirror and 1 for very rough; GGX works with its square, a. A
distribution must keep one rule: the facets of a patch of [[surface]], laid flat onto it, cover exactly that patch. So D
times cos(N to H), summed over every direction a facet can face, must be 1. The sums on this page cut the hemisphere
into 1,000 rings by 2,000 slices, each weighted by its solid angle, as Lesson 35's did:

@terminal renders/make.out 1-8

1 for every roughness (1.0021 at 0.1, where the peak is too narrow for the sum's cells). The peak, D facing N
exactly, is 3183 at roughness 0.1 and 0.32 at 1: a smooth [[surface]] has nearly all its facets facing N, a rough one
spreads them out.

## Step 3 · The division by 4 cos cos {background}

The BRDF (Lesson 35, Step 2) is, of the light arriving from L, how much leaves towards V, per unit of solid angle. D
counts facets per unit of the directions they face. The BRDF needs light per unit of the directions it leaves in, and
per unit of the [[surface]]'s own area as the light and the eye see it. Turning one into the other gives Cook and
Torrance's form of the specular part:

@figure terms

The 4 cos(to L) cos(to V) is that change of units, worked out in the papers (Walter and others, 2007, for GGX); it is
not derived here. Cook and Torrance's own paper (1982) has π where the 4 is; the 4 is what the change of units gives,
and is the form renderers use under their name. Without it, the lobe has the wrong strength at every angle, and
Step 7 measures it at the highlight.

## Step 4 · G: facets in shadow, facets hidden {background}

At a glancing angle the facets block one another: some that face H are in the shadow of their neighbours, and some
the eye cannot see.

@figure shadowing

G is the share of the facets facing H that the light and the eye both reach. Smith's form multiplies one factor for
the light and one for the eye. Real-time renderers take Schlick's approximation of each, with k as Karis gave it for
a light in 2013's "Real Shading in Unreal Engine 4":

```
k = (roughness + 1)² / 8
G1(c) = c / (c × (1 − k) + k)        G = G1(cos(to L)) × G1(cos(to V))
```

Each factor is close to 1 when its cosine is near 1, and falls to 0 as the cosine does.

## Step 5 · What the lobe sends back {background}

Every facet a perfect mirror, F = 1, so that the lobe alone is measured. What it sends back, summed over the
hemisphere, for three roughnesses, with G and without, the light at each angle from the normal:

@terminal renders/make.out 9-16

Without G, the lobe sends back about 1 square on for roughness 0.25 and 0.4 (0.996, 0.975), but 0.709 for 0.8; and
more than arrives at a slant: 1.498 at 85 degrees for roughness 0.4, 3.972 for 0.8. The 0.709 is the wide spread of a
rough [[surface]]'s facets. Light square on comes back above the [[surface]] only from a facet facing within 45 degrees
of N, and for roughness 0.8 those are 0.709 of the facets' projected area, the same numbers as the sums square on:

@terminal renders/make.out 49-50

At a slant, the division by 4 cos cos grows without limit as the cosines fall, and only G, falling with them, holds it
back. With G, every sum is at most 1.

Two things take light away with G, and the same sums with two other forms of G tell them apart. One form is
k = a / 2, Karis's form before he remaps the roughness. He keeps the remapping for lights alone: "if applied to
image-based lighting, the results at glancing angles will be much too dark". Image-based lighting is light taken
from a picture of the surroundings, Lesson 40's subject. The other is Smith's exact term for GGX,
G1 = 2 / (1 + sqrt(1 + a² tan²(angle))):

@terminal renders/make.out 38-48

For a rough [[surface]] the sum is below 1 even square on, and with every form of G: 0.515 to 0.555 at roughness 0.8.
That is light a facet sends into another facet, lost to this model, which counts one bounce; renderers that care add
it back, and this course does not. The steep fall at a slant for a smooth [[surface]], 0.179 at 85 degrees for
roughness 0.25, is not that: with Smith's exact G the same sum is 0.886. Schlick's form with k = a / 2 takes it to
0.668, and the rest, the larger part, is Karis's remap. It takes the roughness to (roughness + 1) / 2 before
squaring it, which makes k = (roughness + 1)² / 8 and brings the sum to 0.179. Karis took that change from Disney, he
writes, to reduce "hotness".

## Step 6 · With Fresnel, and the diffuse {background}

Roughness 0.4, Lesson 38's F of H · V on the facets (Step 3 there), and a white diffuse times (1 − F) (Step 4 there):

@terminal renders/make.out 17-19

The specular part now rises at a slant, as Lesson 38 promised the facets would: from 0.037 square on, through a dip
to 0.035 at 30 degrees, to 0.063 at 75 and 0.065 at 85. With the diffuse, the sum stays within about 1 per cent of 1,
from 0.994 to 1.011. The split by (1 − F) of H · V is not exact for every direction at once. A little over 1 at 75
and 85 degrees (1.011, 1.004) is what it costs here.

@image 39-right.png,39-no-g.png The sphere lit by the lesson's model: left, with G; right, without G, the highlight brighter, and two white pixels on the lit edge (Step 7 measures such a pixel in the checks' picture, and says why).

## Step 7 · The checks, measured {background}

Each picture on this page was drawn with `shadertool` on the course's software GPU, Mesa's lavapipe on Windows 11,
`llvmpipe (LLVM 21.1.7, 256 bits)` (Lesson 02, Step 5); no other GPU has been tried. The sums of Steps 2, 5 and 6 are
arithmetic, with no GPU. The outputs Steps 2 to 7 show are in `lessons/renders/39/make.out`.

@details Deeper: how the measurements were made
Six of the maintainer's scripts (not in your copy) made the numbers on this page: `measure39.py`, whose output is
`make.out`, and `turn/questions.py`, which works Step 10's answers. `turn/variants.py` makes each mistake Step 11's
answer lists, one at a time, and runs both specs on it. `turn/edge.py` counts the pixels "no G" leaves far too bright,
and `turn/scenes/p39b.py` draws the other scenes of Step 11's answer. `commands.py` types Step 12's commands as
printed; its output is `commands.out`. Each script that runs `shadertool` records that every
run had the validation layer (Lesson 10, Step 5: the layer that checks every call against Vulkan's rules). A render
with `--strict` exits with an error on any validation error; a run with `--check` counts a validation error as one
more failing check, so its total would not read "of 6" or "of 1". Every total reads "of 6" or "of 1", Step 12's
commands reported no validation error, and every render was made with `--strict` and exited without an error.
`make.out`'s sections "the validation layer of the runs above" and "the GPU (shadertool --info)" name the layer,
1.4.357, and the GPU.
@end

The checks draw the sphere 256 by 256 with the light at (4, 2, 0), as Lesson 35 did, and read three pixels. They are
the top of the highlight, its edge, and the diffuse away from it. (Two more checks, a pixel on the upper rim and the
mean of the highlight's core, and a second scene on the low-poly sphere, are there for mistakes these three pixels do
not show. Step 11 says which.) At each pixel, the lesson's model and how far each wrong one is from it, in its channel
furthest off:

@terminal renders/make.out 20-24

- "no G" is G = 1;
- "no 4cc" the specular not divided by 4 cos cos;
- "a" GGX with a = roughness instead of its square;
- "G(V)" G of the eye's cosine alone;
- "no /pi" the diffuse without the division;
- "L38" Lesson 38's lobe at the matching shininess, s = 2 / a² − 2, a common match between the two.

Every wrong model is 14 or more off at the top of the highlight. Which way each is off, + too bright:

@terminal renders/make.out 33-37

Without G, without the division by 4 cos cos and with G of the eye alone, the highlight is too bright. Without the
division by π the whole sphere is far too bright. With a = roughness, its peak is spread out and too dark, and Lesson
38's lobe is too dark too. Without G, one pixel on the lit edge of the checks' picture is far worse than too bright (the
larger picture above has two such), its brightest:

@terminal renders/make.out 51-52

cosV is 0 there: `N · V` is below 0 at this pixel, and kept at 0 (Step 11's answer measures it). So the division by
4 cos cos is by its floor, 0.001, the smallest the divisor is allowed to be; G is 0 there (Step 4), and with it the
pixel is the model's. Another GPU may round a channel differently from lavapipe; the tolerance of 8
allows for that (Step 11's Deeper box). Run through the checks:

@terminal renders/make.out 25-32

"G(V)" passes four of six: G of the eye alone is within the tolerance at every pixel but the top of the highlight, so
only the first check and the mean of the highlight's core catch it (and the low-poly sphere's check, Step 11).

# Part 2 · Where the code goes

## Step 8 · The task {background}

**Light the sphere with the diffuse of Lesson 38 and Cook and Torrance's specular: GGX's D, Smith's G in Schlick's
form, Schlick's F, over 4 cos cos.** The checks,
`lesson39.spec`, draw `shadertool`'s sphere at time 0 with `--light 4 2 0`; a second spec,
`lesson39-low.spec`, draws the low-poly sphere. Step 11 says what each check reads, and Step 12 has the commands that
run them. Start a file of your own with the declarations and the constants this lesson's measurements used:

```
#version 450

layout(location = 0) in vec2 v_uv;       // the surface coordinate: where on the map
layout(location = 1) in vec3 v_normal;   // the normal, world space, blended
layout(location = 2) in vec3 v_world;    // the surface point, world space

layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC
{
    mat4  u_mvp;
    vec4  u_camera;   // the camera position, world space, in .xyz
    vec4  u_light;    // the light position, world space, in .xyz
    vec2  u_resolution;
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;

const vec3  kAlbedo    = vec3(0.5, 0.28, 0.22);   // the diffuse reflectance: how much of the light the colour sends back
const float kF0        = 0.04;                    // the Fresnel reflectance facing the light square on: 4 per cent, for most non-metals
const float kRoughness = 0.4;                     // the facets' spread: 0 a mirror, 1 very rough
const float kLight     = 2.0;                     // the light's irradiance, square on: how much arrives per unit of area
const float kPi        = 3.14159265;
```

`kRoughness` takes `kShininess`'s place, and `kLight` is back to Lesson 35's 2.0: the sphere faces the light, where
Lesson 38's plane met it at a slant and needed 6.

# Part 3 · Work it out

From here this lesson gives no lines. It gives the model whole, asks you to work it with numbers first, then asks for
the shader, and the checks say whether its facets do what the model says. A hint and the answer wait behind each
question and the task.

## Step 9 · The model, whole {background}

Steps 2 to 4 each gave one term, and Lesson 38 gave F and the diffuse. Put together, what one pixel of the sphere
sends to the eye is, with every cosine kept from going below 0:

```
a       =  roughness²
D       =  a² / (π × ((N · H)² × (a² − 1) + 1)²)
k       =  (roughness + 1)² / 8
G       =  G1(N · L) × G1(N · V),      G1(c) = c / (c × (1 − k) + k)
F       =  F0 + (1 − F0) × (1 − H · V)⁵
f       =  (1 − F) × albedo / π  +  D × G × F / max(0.001, 4 × (N · L) × (N · V))
colour  =  f × light × (N · L)
```

| Symbol | What it is | In this lesson |
|---|---|---|
| `N`, `L`, `V`, `H` | the normal, towards the light, towards the eye, half-way between the two: each unit length | as in Lesson 38 |
| `N · L`, `N · V`, `N · H` | the three cosines the facet model is built from | each `max(0, ...)` |
| roughness | the artist's number: 0 a mirror, 1 very rough | `kRoughness`, 0.4 |
| `a` | GGX's number, the roughness squared | 0.16 |
| `D` | how densely the facets face H, per unit of solid angle: a density, not a share (Step 2) | 12.43 facing N exactly |
| `k` | how quickly G falls at a slant: Karis's, for a light (Step 4) | 0.245 |
| `G` | Smith's shadowing, in Schlick's form (Step 4) | 1 square on, 0 at the horizon |
| `F`, `F0` | Lesson 38's Schlick term, of `H · V`, and its value square on | `kF0`, 0.04 |
| `albedo`, `light` | the diffuse colour, and the light arriving square on | `kAlbedo`, `kLight` 2 |

What each part does to the picture:

- **The cosines first.** Every term is built from them: `N · H` for D, `N · L` and `N · V` for G and the division,
  `H · V` for F. Each is kept from going below 0: a facet model has no meaning below the [[surface]], and a negative
  cosine would make G negative, and the specular part with it.
- **a is the roughness squared.** GGX is written in a. With `a = roughness`, the facets spread far wider and the top
  of the highlight is far too dark (Step 7's "a").
- **D's denominator, squared.** `(N · H)² × (a² − 1) + 1` is `1 − (1 − a²) cos²`: smallest where the facets face N,
  where it is a². Squared, it makes the peak sharp: D falls steeply away from N (Step 10's second question).
- **π in D.** It makes D times the cosine sum to 1 over the hemisphere, the facets covering exactly their patch
  (Step 2).
- **One factor of G for the light, one for the eye** (Step 4). With the eye's alone, the top of the highlight is too
  bright (Step 7's "G(V)").
- **k from the roughness.** Karis's choice for a light: a rougher [[surface]] blocks more. Step 5 measured the other
  forms.
- **D, G and F multiplied.** Step 3's form.
- **The division by 4 cos cos.** The change of units of Step 3. Without it the highlight is too bright (Step 7's
  "no 4cc").
- **The floor, 0.001.** It keeps the division finite where a cosine reaches 0 (Step 7's rim pixel).
- **The diffuse, as Lesson 38's.** What the facets do not [[reflect]] goes in: `(1 − F)` of the albedo over π. This
  lesson changes only the specular part.

## Step 10 · Work it with numbers {think}

Each answer is a number. Type it and press Check; the page keeps nothing. Work each on paper or with a calculator
before you look at a hint.

@question 5.093 0.03
**The peak, a little rougher.** Roughness 0.5. What is D for a facet facing N exactly, `N · H = 1`?
@hint
a first. Then with the cosine 1, the denominator's inside is `1 × (a² − 1) + 1`: what is left?
@worked
`a = 0.5² = 0.25`, `a² = 0.0625`. With the cosine 1 the inside is `a² − 1 + 1 = a²`, so
`D = a² / (π a⁴) = 1 / (π a²) = 1 / (π × 0.0625) = 5.093`. For this lesson's 0.4 the same formula gives 12.43
(Step 9's table): a little rougher, and the peak is less than half as high, the facets spread over more directions.
With `a = roughness`, `1 / (π × 0.25) = 1.27`: the facets spread four times thinner, Step 7's "a". Without the π, 16.0.
@end

@question 0.560 0.01
**18 degrees away.** This lesson's roughness again, 0.4, and `N · H = 0.95`, about 18 degrees from N. What is D?
@hint
`a = 0.16`, so `a² = 0.0256`, and `0.95² = 0.9025`. The inside is `0.9025 × (0.0256 − 1) + 1`; then square it,
times π.
@worked
`0.9025 × (−0.9744) + 1 = 0.12060`; squared, `0.014545`; `D = 0.0256 / (π × 0.014545) = 0.560`: 4.5 per cent of the
peak's 12.43, 18 degrees out. That fall is the highlight's edge, the second check. With the inside not squared,
`0.0256 / (π × 0.1206) = 0.068`: D is far too small everywhere, `1 / π = 0.32` at its peak where the model has 12.43,
and the highlight all but goes (the answer's list has its colour). With `a = roughness`, 0.870.
@end

@question 0.281 0.002
**Karis's k.** What is k for roughness 0.5?
@hint
The roughness plus 1, squared, over 8.
@worked
`(0.5 + 1)² / 8 = 2.25 / 8 = 0.281`; for this lesson's 0.4 it is 0.245. The usual slips, each measured at 0.4 in the
answer's list: `a / 2`, here 0.125, the form Karis keeps for an environment; `(roughness + 1) / 8`, here 0.1875, the
square forgotten; `roughness² / 8`, here 0.031, which blocks almost nothing.
@end

@question 0.312 0.003
**G1 at a slant.** With this lesson's k, 0.245 (roughness 0.4), what is `G1(c)` for a cosine `c = 0.1`, about 84
degrees from N?
@hint
`c × (1 − k) + k` first, then c over it.
@worked
`0.1 × 0.755 = 0.0755`; `+ 0.245 = 0.3205`; `G1 = 0.1 / 0.3205 = 0.312`. Close to the horizon two thirds of the
facets facing H are in shadow, or hidden. With k and `1 − k` swapped, `0.1 / (0.0245 + 0.755) = 0.128`. Square on,
`c = 1`, G1 is `1 / (0.755 + 0.245) = 1`: nothing blocked.
@end

@question 10.27 0.1
**Without G, at a slant.** With both cosines 0.1, how many times as large is the specular part without G as with it?
@hint
With G it is times `G1(0.1) × G1(0.1)`. Everything else is the same.
@worked
`G = 0.31201 × 0.31201 = 0.09735`, and `1 / 0.09735 = 10.27`. Dividing by `4 × 0.1 × 0.1 = 0.04`, a hundredth of
the `4 × 1 × 1` square on, makes the lobe a hundred times larger, and G, 0.097, leaves it 9.7 times larger: without G,
Step 5's sums pass 1 at a slant. With one factor only, `1 / 0.312 = 3.2`: Step 7's "G(V)".
@end

## Step 11 · Your shader {think}

@practice
**Light the sphere with Step 9's model.** Start a file with the declarations and the constants of Step 8: they are
given, and are not the answer. Then write `main` yourself. The rules:

- `N`, `L`, `V` and `H` as in Lesson 38, each unit length;
- the three cosines `N · L`, `N · V` and `N · H` each kept from going below 0;
- F is Lesson 38's Schlick term of `H · V`;
- D is GGX's, written in a, the roughness squared;
- G is Smith's: one factor for the light's cosine and one for the eye's, each in Schlick's form with Karis's k;
- the specular part is D times G times F, over 4 times the two cosines, the divisor kept at 0.001 or more, the same in
  all three channels;
- the diffuse part is `(1 − F)` times the albedo over π;
- the BRDF times `kLight` times the cosine to the light; alpha 1;
- the fifth power of Schlick's term with `pow` (a check looks for it in the compiled shader).

Then run Step 12's two commands. The checks test where the facets show, at four pixels, over one patch, in a second
scene and in the compiled shader (Step 12 lists each pixel and its colour):

- **the top of the highlight**, where D, G and the division all count (Step 7's table);
- **the highlight's edge**, where D falls away (Step 10's second question);
- **the diffuse**, away from the highlight: the albedo over π;
- **the upper rim**, where the eye sees the [[surface]] almost edge on: F of `N · V` would be near 1 there and
  take the diffuse away;
- **the highlight's core**, the mean brightness of the 6 by 6 pixels from (169, 104) to (175, 110), the far corner not
  counted, within 3 levels: it catches two mistakes that [[move]] no one pixel by more than the tolerance (the answer's
  list names them);
- **a `pow`** in the compiled shader, Schlick's;
- **on the low-poly sphere**, `lesson39-low.spec`, the top of the highlight: between the vertices of 6 rings
  and 12 sectors the blended normal is up to 6.5 per cent short (Lesson 09, Step 4). So the `normalize` shows here.

Three rules no check sees on this sphere: the floor under the division, `N · V` kept from going below 0, and the
diffuse times `1 − F`. The answer below says why each passes.
@hint
Write it in this order: the directions, the three cosines, F, then D (a first), then G (k first), then the BRDF,
then the colour. Check your D with Step 10's first question: with the cosine 1 it must be `1 / (π a²)`. If the top of
the highlight is too bright, something that should hold the lobe back is missing: G, or one of its two factors, or
the 4. If it is too dark and spread out, look at a.
@answer
```
void main()
{
    vec3 N = normalize(v_normal);                  // the blended normal, unit length again
    vec3 L = normalize(pc.u_light.xyz - v_world);  // towards the light: there minus here
    vec3 V = normalize(pc.u_camera.xyz - v_world); // towards the eye
    vec3 H = normalize(L + V);                     // the facets that send L to V face H
    float cosL = max(dot(N, L), 0.0);              // the cosines the facet model is built from
    float cosV = max(dot(N, V), 0.0);              // each kept from going below 0: no facet faces below
    float cosH = max(dot(N, H), 0.0);              // the surface
    float F = kF0 + (1.0 - kF0) * pow(1.0 - max(dot(H, V), 0.0), 5.0);   // Schlick, as in Lesson 38
    float a = kRoughness * kRoughness;             // GGX's alpha: the roughness, squared
    float d = cosH * cosH * (a * a - 1.0) + 1.0;   // smallest where the facets face N
    float D = a * a / (kPi * d * d);               // how many facets face H, per unit of solid angle
    float k = (kRoughness + 1.0) * (kRoughness + 1.0) / 8.0;   // Karis's k, for a light
    float G = cosV / (cosV * (1.0 - k) + k) * (cosL / (cosL * (1.0 - k) + k));   // the share of them neither in shadow nor hidden
    vec3 f = (1.0 - F) * kAlbedo / kPi + vec3(D * G * F / max(4.0 * cosL * cosV, 0.001));   // Cook-Torrance's specular
    out_color = vec4(f * kLight * cosL, 1.0);      // the BRDF times the light arriving
}
```

Why it is written so. One line for each row of Step 9's formula, with F worked out first and D's denominator worked
out once as `d`.

The mistakes the checks were measured against, each made in this answer alone (the maintainer's `turn/variants.py`,
not in your copy). Each count is `lesson39.spec`'s, then the low-poly sphere's one check. Five are Step 7's wrong
models: no G, no division by 4 cos cos, a = roughness, G of the eye's cosine alone and the diffuse without the
division by π. Each passes as many of the six as Step 7 counted, and none passes the low-poly sphere's check. Fourteen
more:

- **G of the light's cosine alone**: 4 of 6 and 0 of 1, the top of the highlight (156, 135, 129), 15 too bright.
- **k = a / 2**: 4 of 6 and 0 of 1, (160, 139, 133). **k = roughness² / 8**: 3 of 6 and 0 of 1, (169, 148, 142).
  **k = (roughness + 1) / 8, the square forgotten**: 5 of 6 and 1 of 1. No pixel is more than 8 off; the core's mean
  fails, 0.4505 against 0.4260, 6.2 levels too bright.
- **The cosines without the 4**: 3 of 6 and 0 of 1, the top white. **π in place of the 4**: 3 of 6 and 0 of 1,
  (167, 145, 139).
- **D without π**: 3 of 6 and 0 of 1, the top white. **D's denominator not squared**: 3 of 6 and 0 of 1, (51, 30, 24).
  **a in place of a² inside it**: the same, (51, 30, 24).
- **F of `N · V`**, Lesson 40's angle and fixit 38a's mistake: 5 of 6 and 1 of 1. Near the rim F rises towards 1 and
  the diffuse goes dark, 389 pixels more than 8 off; the upper rim's pixel fails, (22, 16, 14) against (63, 35, 28).
- **no F on the specular**: 1 of 6 and 0 of 1, the highlight white. **The specular times the albedo**: 3 of 6 and 0 of
  1, (95, 53, 42).
- **N not normalised**: 5 of 6 and 0 of 1. On this fine sphere the blended normal is short by at most 0.0012 (Lesson
  09's Step 4 measured its shortest, 0.9988). The top of the highlight is 7 too dark, (134, 113, 107), and the core's
  mean fails, 0.4020, 6.1 levels too dark. On the low-poly sphere the top of the highlight is (58, 38, 32), 83 too
  dark.
- **the fifth power multiplied out, `x * x * x * x * x`, with no `pow`**: the picture is the answer's exactly, and only
  the `pow` check fails, 5 of 6: the task asks for `pow`.

Three pass every check, measured, and are still wrong. **The whole diffuse, no `1 − F`**: F is about 0.04 on this
sphere, so the diffuse is 4 per cent too bright. No pixel is more than 4 off, and the core's mean is 0.4327, inside
its 3 levels. Four more scenes were drawn: the sphere lit from three other places, and the low-poly sphere (a fifth,
lit from behind, shows the eye no lit pixel). In them, the most it [[moved]] a pixel where the answer is steady was 8
levels, and a patch's mean 1.8 levels beyond the answer's own spread, the answer drawn with its sample [[moved]] by up
to a quarter of a pixel (the maintainer's `turn/scenes/`, not in your copy). The mistake changes too little for a
check that must pass a correct shader on any GPU. **No floor on the division**: on this sphere it changes one pixel.
It is the rim's (188, 142), where cosV is 0 and the division is 0 by 0: drawn black on lavapipe, where the model gives
(52, 29, 23). That pixel is the last one the sphere covers in its row, so a check there would fail a correct shader
on a GPU that covers the edge a little differently; no check reads it. **`N · V` not kept from going below 0**: it
goes below 0 only on the rim, and one pixel changes, the same (188, 142), by 3 levels. G goes negative there and takes
the specular part below 0 (the floor keeps the divisor at 0.001).

Four more were checked and pass, as they should:

- G1 written as a function, D's denominator as `1 − (1 − a²) cos²` and F with `mix`;
- `N · V` kept at 1e-4 or more instead of 0;
- F of `L · H`;
- k with `pow`.
@end

@details Deeper: why 8 levels, and 3
When a GPU stores a colour it may keep either of the two levels nearest to it (Vulkan specification 1.4.357,
"Conversion From Floating-Point to Normalized Fixed-Point": it should round to the nearest, and need not). It may
also take a pixel's sample at a slightly different place. The answer drawn so on lavapipe (the maintainer's
`turn/variants.py`): its colour stored rounded down or up [[moves]] the core's mean by about half a level; its
sample [[moved]] by up to a quarter of a pixel [[moves]] the mean by 0.35 of a level at most, and no checked pixel by
more than 3 levels. So 8 levels for a pixel and 3 for the mean pass a correct shader with room to spare. The sample was
[[moved]] to first order: `v_normal` and `v_world` each plus how fast it changes from one pixel to the next,
`dFdxFine` across and `dFdyFine` down, times the part of a pixel. That is close to the value a GPU would blend at the
[[moved]] place, not equal to it: across a triangle seen in perspective the blended values do not change at an even
rate on the screen.
@end

# Run the checks

## Step 12 · Run the checks {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson39.spec --verbose
```

@tests
The highlight comes from the facets | pixel (172, 107): 141 120 114
The highlight's edge falls as the facets say | pixel (173, 113): 82 61 56
The diffuse is the light let in | pixel (184, 118): 62 36 29
The upper rim keeps its colour | pixel (165, 78): 63 35 28
The highlight's core, (169, 104) to (175, 110), has the mean 0.4260 within 3 levels | the mean of the 6 by 6 patch
Schlick's term is a pow | `GLSL.Pow`

**Done when** all six pass, and the low-poly sphere's check:

```
shadertool.bat --file yours.frag --check shader-specs/lesson39-low.spec --verbose
```

On the low-poly sphere, the highlight is where the facets put it: pixel (170, 107), 141 119 114 within 8.

@box At work
A microfacet BRDF is checked with what is called a white furnace test: every facet a perfect mirror, the [[surface]]
lit equally from every direction by white light, as inside a furnace. A model that loses nothing then vanishes against
the background. Looked at from one direction, it sends back the same sum as Step 5's, light from one direction and
everything sent back added up. The two are equal because a BRDF is the same with L and V swapped. So Step 5's table,
at many angles and roughnesses, is the test. A sum above 1 for the lobe alone, F = 1, is a bug; a sum below 1 is the
light Step 5 says this model loses. Renderers keep such sums as tests, so that a change to D or G that breaks them is
found before it is seen.
@end

# Going deeper

@details Metals
A metal's F0 is high and coloured and it has no diffuse part: the same D and G, with F0 the metal's colour. Lesson 38's
Going deeper has the "metalness" switch between the two.
@end

# Where this shows up next

- [Lesson 40](lesson:40) lights with an environment instead of one light, where F of N · V weights what the
  [[surface]] [[reflects]].
