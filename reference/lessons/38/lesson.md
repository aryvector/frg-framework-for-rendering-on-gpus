lesson: 38
title: Energy conservation and Fresnel
emoji: 🪞
kind: Shader
time: about an hour and a quarter: ten minutes of warm-up, forty of reading with measurements, then five questions and one shader of your own.

# Warm-up

One fixit from Lesson 37, about ten minutes. A colleague runs three frames in flight and keeps the per-frame data in
two copies, and almost every frame reads another frame's number: before you open a hint, say which ring the data
belongs to.

@fixit 37a

# Before you start

@outcome
Why a [[surface]] that is hardly shiny looked at square on becomes a mirror at a glancing angle. How a shader says so:
Schlick's Fresnel term, the share of the light [[reflected]] at the [[surface]]. It grows from a few per cent towards
all of it. Why the light [[reflected]] must then be taken from the diffuse, so that the two together send back
no more than arrives. Worked out: the term at each angle, and what each way of combining the two sends back over the
hemisphere. Measured: a plane drawn each way, with a glare on its far part that only the Fresnel term makes. Then you
work the model with numbers and write the shader yourself, with the four checks in `shader-specs/lesson38.spec` passing.

**Time:** about an hour and a quarter. Ten minutes of warm-up, forty of reading with measurements, then five
questions and one shader of your own, with no lines given.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Shiny only at a slant {background}

Look along a polished table, a road in the evening or a lake, and the far part shines with the light behind it,
though looked at from above the same [[surface]] is dull. Lesson 35's model cannot do this. Its BRDF is Lambert's
diffuse part plus Blinn–Phong's lobe with its factor, and the light arriving multiplies it once (Lesson 35, Steps 2
to 4); N, L, V and H are Lesson 09's (Step 3 there), and Step 9's table gives every symbol:

```
f      = albedo / π  +  kSpecular × (s + 8) / (8π) × max(0, N · H)^s
colour = f × kLight × max(0, N · L)
```

Its specular part is a fixed share of the light, `kSpecular`, whatever the angle. A plane, lit from beyond its far
edge and low down, drawn with this lesson's model (left) and with Lesson 35's model, its specular share a fixed 0.04
(right):

@image 38-right.png,38-no-fresnel.png The plane lit from beyond its far edge: left, with the Fresnel term, a glare where the light comes back towards the eye; right, with a fixed share of 0.04, only a faint highlight.

The glare is the Fresnel effect. The share of the light a [[surface]] [[reflects]], rather than lets in, depends on the
angle at which the light meets it. Light coming from beyond the plane meets it at a slant.

Each picture on this page, and each colour or value read back from one, was drawn with `shadertool` on the course's
software GPU, Mesa's lavapipe on Windows 11, `llvmpipe (LLVM 21.1.7, 256 bits)` (Lesson 02, Step 5). The outputs it
shows are in `lessons/renders/38/make.out`.

@details Deeper: how the measurements were made
Five of the maintainer's scripts (not in your copy) made the numbers on this page:

- `measure38.py`, whose output is `make.out`;
- `turn/questions.py`, which works Step 10's answers;
- `turn/variants.py`, which makes each mistake of Step 11's list in the answer and runs the checks on it;
- `turn/scenes/s38.py`, behind the one mistake no check sees;
- `commands.py`, which types Step 12's command as printed, whose output is `commands.out`.

Step 2's table and the sums over the hemisphere (Step 4, and Step 10's fifth question) are arithmetic, not drawn: the
sums are worked the way Lesson 35, Step 2 works them, here with the hemisphere cut into 1,000 rings by 2,000 slices,
each weighted by its solid angle. Each script that runs `shadertool` records that every run had the validation layer
(Lesson 10, Step 5: the layer that checks every call against Vulkan's rules). A render with `--strict` exits with an
error on any validation error; a run with `--check` counts a validation error as one more failing check, so its total
would not read "of 4". Every render was made with `--strict` and exited without an error, every total reads "of 4",
and Step 12's command reported no validation error. `make.out`'s sections "the validation layer of the runs above" and
"the GPU (shadertool --info)" name the layer, 1.4.357, and the GPU.
@end

## Step 2 · Schlick's Fresnel term {background}

For a [[surface]] such as plastic, wood, paint or water, light that meets it square on, along the normal, is mostly let
in, and a few per cent [[reflected]]. Light that meets it at a glancing angle, almost along the [[surface]], is almost
all [[reflected]]. The exact share comes from Fresnel's equations; graphics uses Schlick's approximation of them:

```
F = F0 + (1 − F0) × (1 − cos θ)⁵
```

θ is the angle at which the light meets the [[surface]] (Step 3 says which angle that is, for a highlight), so θ = 0 is
square on. F0 is the share [[reflected]] square on: this lesson uses 0.04, `kF0`, the value for glass and most plastics
(the box below says where it comes from). F worked out at each angle:

@terminal renders/make.out 1-3

@figure schlick

That is the road: seen from above, 4 per cent; seen along its [[surface]], most of the light.

@details Deeper: where 0.04 comes from
For a material in air, F0 = ((n − 1) / (n + 1))², where n is the material's refractive index. The index is how many
times slower light travels in the material than in a vacuum (air's is about 1). Glass and most plastics have n = 1.5,
so F0 = (0.5 / 2.5)² = 0.04; water has n = 1.33, so F0 = 0.020. Lesson 143 bends light through glass with n.
@end

## Step 3 · Which angle {background}

For the highlight of a light, the angle is not between the normal and the light, nor between the normal and the eye.
Lesson 35's lobe is the light [[reflected]] by the parts of the [[surface]] that face H. Only those parts send L
towards V. For each of them the light meets it at the angle between H and L, which is the same as the angle between H
and V. So the cosine Schlick needs is the dot product of H and V, H · V:

@figure angle

N · V is the cosine for something else: the surroundings seen in the [[surface]] as in a mirror, as in Lesson 40's
image-based lighting. There the light that reaches the eye comes from V mirrored about N, so the part facing H is the
one facing N, H is N itself, and H · V is N · V. Here, with one light, it is the wrong angle, and Step 7 measures it. So
is N · L, the angle at which the light meets the plane as a whole: Step 11's answer measures it.

## Step 4 · Take what is reflected from the diffuse {background}

The light that F [[reflects]] at the [[surface]] does not go into it, so it cannot also come out as diffuse light. The
diffuse part is the light that went in: times (1 − F). That is the usual approximation: the diffuse leaving towards
each V is times 1 − F of that V's H, the same F the specular part uses. It is not exact, but the sums below show it
keeps the total at about 1. Lesson 35's rule (Step 2 there): summed over the hemisphere, every direction V above the
[[surface]], the BRDF times the cosine towards V may not come to more than 1, all the light that arrived. With a white
albedo, (1, 1, 1), so that the diffuse alone sends back exactly 1, what three ways of adding the specular send back,
light at each angle:

@terminal renders/make.out 4-10

@figure split

Lesson 35's model, at this lesson's s = 8 with its fixed specular of 0.3 beside the whole diffuse, sends back more
than arrived at every angle. F on the lobe alone still sends back more than 1. F on the lobe and (1 − F) on the
diffuse stays just above 1 square on. That is because the factor (s + 8) / (8π) is a fit a little above the exact one
(Lesson 35's Going deeper). This lesson's model stays below 1 at every slant. Lesson 35's model was safe only
because its albedo's red was 0.5: a white [[surface]] shows the gain.

## Step 5 · What the sum does not show {background}

At a glancing angle F is large, so the specular part should send back much more there, and the sum hardly shows it:
Step 4's last column falls from square on to 85 degrees. The lobe is the reason. Lesson 35, Step 6 measured that the
normalised Blinn–Phong lobe itself sends back less at a slant. That is because it lacks the division by
4 cos(to L) cos(to V) that a lobe made of facets has. Facets are the tiny flat parts a rough [[surface]] is made of,
each a small mirror (Step 3's "parts of the [[surface]]"). Lesson 39 builds that lobe, with the term that says how
much of it the facets shadow, and with it the specular part rises at a glancing angle as F says. This lesson's model
keeps Lesson 35's lobe.

## Step 6 · F on the plane {background}

F itself, drawn as grey over the same plane and read back:

- down the middle from the far edge to the near one;
- the same with the light [[moved]] in front of the plane, above and behind the camera;
- then F, and the angle between L and V, over the whole plane with the light beyond it.

@terminal renders/make.out 27-32

With the light beyond the plane, L and V make a wide angle everywhere, and the angle between H and V is half of it. F
is more than twice F0 everywhere, up to four and a half times. With the light behind the camera, L and V nearly agree,
H is close to V, and F is F0 all the way down the middle. How much brighter each picture is than the same plane with
the diffuse alone, at the pixel where it is most above it (channel values out of 255). The light is beyond the plane,
then behind the camera:

@terminal renders/make.out 37-42

With the light beyond the plane, this lesson's model rises far above the diffuse alone, and F0 alone only a little:
the faint highlight of Step 1's right-hand picture. With the light behind the camera the highlight is not on the plane
at all: the model is nowhere brighter than the diffuse alone (it is a little darker, by the 1 − F), and the two models
hardly differ anywhere. So the glare of Step 1 is the lobe, lifted by F where it lies.

## Step 7 · The checks, measured {background}

The checks draw `shadertool`'s plane at time 0, 256 by 256, with the light at (0, 1, −3), and read three pixels: the
glare, beside it, and the diffuse away from it. At each pixel, the lesson's model and how far each wrong one is from
it, in its channel furthest off:

@terminal renders/make.out 11-15

- "no F": no Fresnel at all, F0 on the lobe and the whole diffuse.
- "N.V": F of N · V.
- "no 1-F": the diffuse not reduced.
- "F both": the diffuse times F instead of (1 − F).
- "L35": Lesson 35's model, `kSpecular` 0.3, at this lesson's s = 8.

Every wrong model is 16 or more off at one pixel at least. Each check allows 8 in each channel, because another
GPU may round a channel differently; these colours are lavapipe's, and no other GPU has been tried. Run through the
checks:

@terminal renders/make.out 16-22

# Part 2 · Where the code goes

## Step 8 · The task {background}

**Draw the plane with Lesson 35's BRDF, its specular share Schlick's F of H · V, and its diffuse times (1 − F).**
Part 3 puts the model together, has you work it with numbers, and then leaves the shader to you. Step 11 lists the
checks, and Step 12 has the command that runs them. Start a file of your own with the declarations and the constants
this lesson's measurements used:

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
const float kShininess = 8.0;
const float kLight     = 6.0;                     // the light's irradiance, square on: how much arrives per unit of area
const float kPi        = 3.14159265;
```

`kF0` takes `kSpecular`'s place. `kShininess` is 8, a broad lobe, so that the glare is wide enough to check; `kLight`
is 6 because the light meets the plane at a slant, and the cosine to it is small everywhere.

# Part 3 · Work it out

From here this lesson gives no lines. It gives the model whole, asks you to work it with numbers first, then asks for
the shader, and the checks say whether it splits the light as the model says. A hint and the answer wait behind each
question and the task.

## Step 9 · The model, whole {background}

Steps 2 to 4 each gave one piece, and Lesson 35 gave the rest. Put together, what one pixel of the plane sends to the
eye is:

```
F       =  F0 + (1 − F0) × (1 − max(0, H · V))⁵
f       =  (1 − F) × albedo / π  +  F × (s + 8) / (8π) × max(0, N · H)^s
colour  =  f × light × max(0, N · L)
```

| Symbol | What it is | In this lesson |
|---|---|---|
| `N` | the [[surface]]'s normal, unit length | the plane's blended normal, normalised |
| `L`, `V` | towards the light, towards the eye, from the point on the [[surface]], each unit length | from the light's and the camera's positions in the push constants |
| `H` | half-way between `L` and `V`, unit length (Lesson 09, Step 3) | `L + V`, normalised |
| `F0` | the share [[reflected]] square on | `kF0`, 0.04 |
| `F` | the share [[reflected]] at this angle: Schlick's term | measured over the plane in Step 6 |
| `f` | the BRDF: of the light arriving from `L`, how much leaves towards `V` (Lesson 35, Step 2) | the diffuse part plus the lobe |
| `albedo` | the diffuse colour: how much of each colour the diffuse sends back | `kAlbedo`, (0.5, 0.28, 0.22) |
| `s` | the shininess: how narrow the lobe is | `kShininess`, 8 |
| `(s + 8) / (8π)` | the factor that makes the lobe send back about 1, whatever its width (Lesson 35) | 0.637 at s = 8 |
| `light` | the light arriving, square on | `kLight`, 6 |

What each part does to the picture:

- **F rises from F0 to 1.** At the angle 0 the cosine is 1, `1 − 1 = 0`, and F is F0; at a glancing angle the cosine
  is 0 and F is `F0 + (1 − F0) = 1`. The fifth power keeps F near F0 at first and makes it rise steeply near the end
  (Step 2's figure).
- **`H · V`, not `N · V`.** The light meets the facets that send it to the eye at the angle between H and V (Step 3).
  Step 7's "N.V" measures the other.
- **`max(0, ...)` inside.** A cosine below 0 would make `1 − cos` above 1 and F above 1. `H · V` cannot go below 0,
  H being half-way between L and V, so here it guards only against rounding; a cosine that can go below 0, such as
  `N · V` with a blended normal, needs it.
- **F on the lobe, not F0.** The share [[reflected]] at this angle, not square on. Step 7's "no F" has F0 everywhere.
- **`(1 − F)` on the diffuse.** What is [[reflected]] at the [[surface]] does not go in (Step 4). Step 7's "no 1-F" (the
  whole diffuse) and "F both" (F in its place) are the two ways of getting it wrong.
- **One F for both.** The same light is split: F of it [[reflected]], 1 − F let in. Two different values would make
  or lose light.
- **The lobe is white.** The light is white and so is what the [[surface]] [[reflects]]: the lobe is the same number in
  all three channels, not tinted by the albedo. Only the diffuse part has a colour.

## Step 10 · Work it with numbers {think}

Each answer is a number. Type it and press Check; the page keeps nothing. Work each one on paper or with a calculator
before you look at a hint.

@question 0.423 0.005
**Which cosine.** At a point of the plane the directions to the light and to the eye, `L` and `V`, are 130 degrees
apart. What is the cosine Schlick's term takes there?
@hint
H is half-way between L and V. How far is H from V, then?
@worked
H is half-way, so the angle between H and V is half of 130, 65 degrees, and `H · V = cos 65° = 0.423`. Over the plane,
L and V are always about this far apart (Step 6), so the cosine stays between about 0.32 and 0.45. The cosine of the
whole angle, `cos 130° = −0.643`, is the cosine of the angle between L and V itself, not of the one at which the light
meets the facets. It would make `1 − cos` 1.64 and F far above 1.
@end

@question 0.1016 0.002
**Schlick at 65 degrees.** With `F0 = 0.04` and the cosine of the last question, `cos 65° = 0.423`, what is F?
@hint
`1 − 0.423` first, then its fifth power, then times `1 − F0`, then add F0.
@worked
`1 − 0.4226 = 0.5774`; `0.5774⁵ = 0.0642`; `× 0.96 = 0.0616`; `+ 0.04 = 0.1016`: two and a half times F0, between
Step 2's values at 60 and 70 degrees. The usual slips are each a mistake the answer below measures. The cosine itself
to the fifth power, `0.4226⁵`, gives F = 0.053, close to F0 again. The fifth power alone, without F0, gives 0.064. F0
added to the whole fifth power, `0.04 + 0.0642`, gives 0.104, only 0.003 more, and that one passes every check (the
answer says why). The fourth power gives 0.147.
@end

@question 15 1
**The glare with F0.** At the glare pixel, (126, 117), the specular part alone is red 62 (measured: the answer with the
diffuse left out), and F there is 0.165. What would the specular part be with F0, 0.04, in place of F?
@hint
The specular part is F times everything else the lobe has: change only the F.
@worked
`62 × 0.04 / 0.165 = 15.0`. With the whole diffuse, red 95 at this pixel (measured), that is Lesson 35's model with F0.
That model gives `95 + 15 = 110`, against the 109 it draws there (`make.out`'s section "each model's rgb at the three
pixels", "no F"; the parts are each rounded to a whole level). In blue, the channel furthest off, it draws 56 against
the answer's 96: the difference Step 7's table gives for "no F" at the glare. The ratio upside down,
`62 × 0.165 / 0.04`, is about 256, more than a channel can hold.
@end

@question 80 1
**The diffuse, let in.** At the diffuse pixel, (84, 117), the diffuse part alone, `albedo / π × light × cosine`, is
red 90 (measured), and F there is 0.109. What red does the diffuse send back once it is times `1 − F`?
@hint
`1 − 0.109` of the 90.
@worked
`90 × (1 − 0.109) = 90 × 0.891 = 80.2`: 80, and the shader's own diffuse part there, drawn alone, is red 80
(measured). The specular part adds 6, for the check's red 86 (Step 12, "The diffuse keeps its colour"). Times F
instead, `90 × 0.109 = 9.8`, plus the 6, about 16: the "F both" model draws red 15 there (each part is rounded). The
whole 90, plus the 6, is 96: the "no 1-F" model's red.
@end

@question 1.006 0.002
**A shinier plastic.** A white albedo, the light square on, and `F0 = 0.08` in place of 0.04. F is then between
0.080 and 0.082 for every direction the light leaves in, so take it as 0.08. The whole diffuse sends back 1, and the
lobe times F sends back 0.086 (both summed over the hemisphere as in Step 4). What does the model send back, the
diffuse times `1 − F` and the lobe times F together?
@hint
The diffuse loses the share F; the lobe keeps its 0.086.
@worked
`(1 − 0.08) × 1 + 0.086 = 0.92 + 0.086 = 1.006`. Summed over the hemisphere with F worked out for every direction,
0.9199 + 0.0860 = 1.0059. With F0 = 0.04 it is Step 4's square-on sum: doubling F0 doubles what the lobe sends back
and takes about as much from the diffuse, so the total hardly [[moves]]. It is a little above 1 for Step 4's reason,
the lobe's factor. Without the `1 − F` it is 1.086, more light than arrives; with the lobe left out, 0.920.
@end

## Step 11 · Your shader {think}

@practice
**Draw the plane with Step 9's model.** Write `main` below Step 8's declarations and constants: they are given, and
are not the answer. The rules:

- `N`, `L`, `V` and `H` each unit length; `L` and `V` start at the point on the [[surface]] and point towards the light
  and the camera;
- F is Schlick's term of `H · V`, with F0 `kF0`, the cosine kept from going below 0;
- one F: the lobe times F, the diffuse times `1 − F`;
- the lobe as Lesson 35's: the cosine between N and H, kept from going below 0, to the power `kShininess`, times the
  factor `(s + 8) / (8π)`, the same in all three channels;
- the BRDF times `kLight` times the cosine to the light, kept from going below 0; alpha 1.

The checks test where the split shows, at three pixels and in the compiled shader:

- **the glare**, pixel (126, 117), where F is about four times F0 (Step 10's third question);
- **beside the glare**, (142, 117), where the light the lobe takes must be taken from the diffuse;
- **away from the glare**, (84, 117), the diffuse times `1 − F`, not times F (the fourth question);
- **a `pow`** in the compiled shader, which the lobe gives anyway.

Step 1's left-hand picture is the plane this model draws. Run the checks with Step 12's command.

**Done when** all four pass, and your F is F0 with the cosine 1 and exactly 1 with the cosine 0. One way of writing
Schlick's term wrong passes every check (the answer below says which, and why).
@hint
Write it in this order: the four directions, the cosine to the light, the lobe and its factor, then F, then the
BRDF with its two shares, then the colour. Work out your F at the two ends the Done-when names before you run
anything. If the glare is too dark, look at what multiplies the lobe; if the diffuse pixel is far too dark, look at
what multiplies the diffuse.
@answer
```
void main()
{
    vec3 N = normalize(v_normal);                  // the blended normal, unit length again
    vec3 L = normalize(pc.u_light.xyz - v_world);  // towards the light: there minus here
    vec3 V = normalize(pc.u_camera.xyz - v_world); // towards the eye
    vec3 H = normalize(L + V);                     // half-way between them, unit length
    float cosL = max(dot(N, L), 0.0);              // how square the light falls: Lambert's cosine
    float lobe = pow(max(dot(N, H), 0.0), kShininess);   // Blinn-Phong's highlight, peak 1
    float norm = (kShininess + 8.0) / (8.0 * kPi);       // what makes the lobe reflect about 1, whatever its width
    float F = kF0 + (1.0 - kF0) * pow(1.0 - max(dot(H, V), 0.0), 5.0);   // Schlick: F0 square on, 1 at a glancing angle
    vec3 f = (1.0 - F) * kAlbedo / kPi + vec3(F * norm * lobe);           // the share F to the lobe, the rest to the diffuse
    out_color = vec4(f * kLight * cosL, 1.0);      // the BRDF times the light arriving
}
```

Why it is written so. The first seven lines are Lesson 35's code, unchanged, and so is the last. The only new line
is `F`, and the `f` line uses it twice: `(1.0 - F)` on the diffuse and `F` on the lobe, so the light is split once.

The mistakes the checks were measured against, each made in this answer alone (the maintainer's `turn/variants.py`,
not in your copy). Four are Step 7's wrong models, and each passes as many of the four checks as Step 7 counted. They
are no Fresnel, F of `N · V` (the colleague's of fixit 38a), the whole diffuse, and F on both. Ten more:

- **F0 on the lobe, the diffuse times `1 − F`**: 2 of 4, the glare (94, 59, 50), darker than with no Fresnel at all,
  since the diffuse lost the share F and the lobe never got it.
- **F of `N · L`**: 3 of 4, the glare too dark, (128, 92, 82). **`1 − F0` on the diffuse**: 2 of 4, the glare
  (152, 112, 101), too bright.
- **the cosine for `1 − cos`**: 2 of 4, F stays near F0 everywhere and the glare is (107, 67, 56). **The fifth power
  alone, no F0**: 3 of 4, the glare (131, 95, 85). **The fourth power**: 2 of 4, (158, 126, 117); **the sixth**: 2 of
  4, (129, 92, 82).
- **the lobe without its factor**: 2 of 4, the glare (176, 141, 131). **The lobe times the albedo**: 2 of 4, the glare
  tinted, (110, 61, 48). **H not normalised**: 1 of 4, the glare (70, 41, 33).

One mistake passes all four, measured. **F0 plus the whole fifth power**, Schlick's term without the `(1 − F0)`: F is
at most `0.04 × (1 − cos)⁵` too large (the second question's slip). On this plane no pixel is more than 2 off and the
glare is 1.5 levels brighter on average. The mistake was drawn in 18 scenes, the plane and the sphere lit from many
places. There it [[moves]] no pixel by more than 3 levels and no patch's mean by more than 1.85 (the maintainer's
`turn/scenes/s38.py`, not in your copy). A check that must pass a correct shader on any GPU needs a margin of a few
levels, because a GPU that stores a colour may keep either of the two levels nearest to it (Vulkan specification
1.4.357, "Conversion From Floating-Point to Normalized Fixed-Point": it should round to the nearest, and need not; the
passage is in `lessons/renders/38/spec.excerpt.txt`). So no check can see it. It is still wrong: at a glancing angle
its F is 1.04, more light [[reflected]] than arrives. The Done-when's test, F at the cosines 1 and 0, finds it.

Two pass all four, and are not mistakes. **F of `L · H`** in place of `H · V`: the same angle (Step 3's figure), and
the picture is the answer's to within 1 level. **No `max` in Schlick's term**: the picture is the answer's exactly;
Step 9 says why it stays.
@end

# Run the checks

## Step 12 · Run the checks {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson38.spec --verbose
```

@tests
The glare grows towards a glancing angle | pixel (126, 117): 140 106 96
What the glare sends back, the diffuse does not | pixel (142, 117): 124 89 79
The diffuse keeps its colour | pixel (84, 117): 86 50 41
The shader uses pow | `GLSL.Pow`

@box At work
A renderer's tests check each shading model as Step 4 checked this one, with a white albedo, the worst case, and at
many light angles. A check of a picture reads where the wrong models differ most, as Step 7's did.
@end

# Going deeper

@details Metals, and F0 in colour
A metal lets no light in to be diffused, and its F0 is high and coloured: gold [[reflects]] much more red and green than
blue square on. Real-time models write F0 as a colour, the albedo for a metal and 0.04 for anything else, and let a
"metalness" value choose between them. This lesson's material is a non-metal, so F0 is one number.
@end

# Where this shows up next

- [Lesson 39](lesson:39) builds the specular lobe from facets, with Fresnel, the facets' distribution and their
  shadowing, so that the specular part rises at a glancing angle as F does.
- [Lesson 40](lesson:40) lights with an environment, where F of N · V weights what the [[surface]] [[reflects]].
