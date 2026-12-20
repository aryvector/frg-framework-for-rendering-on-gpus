lesson: 35
title: Why Blinn-Phong is not physical
emoji: ⚖️
kind: Shader
time: about an hour and a half: ten minutes of warm-up, forty of reading with measurements, then five questions and one shader of your own.

# Warm-up

One fixit from Lesson 34, about ten minutes. A colleague's brick walls stand out on the front of a cube and smear on
its side: before you open a hint, write down what T, B and N are on each face.

@fixit 34a

# Before you start

@outcome
What a [[reflection]] model must keep to: send back no more light than arrives, summed over every direction it can leave
in. How to measure that for a model, by adding it up over the hemisphere. What Lesson 09's Blinn–Phong gets wrong:
its highlight loses energy as it gets shinier, and makes some when it is broad. The factor that mends most of it,
and what it does not mend. Measured: the sums, and the sphere drawn each way. Then you work the model with numbers, and
write it as a BRDF with no lines given: the four checks in `shader-specs/lesson35.spec` passing.

**Time:** about an hour and a half: ten minutes of warm-up, forty of reading with measurements, then five questions
and one shader of your own, with no lines given.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Shinier, and duller {background}

Lesson 09 lit a sphere with Blinn–Phong. At each pixel it used four directions, each of length 1:

- `N`, straight out of the [[surface]];
- `L`, towards the light;
- `V`, towards the camera;
- `H`, the *halfway vector*, `L + V` made length 1 again (Lesson 09, Step 3).

Its highlight is the cosine between `N` and `H`, never below 0, raised to a power, the
*shininess* s, 32 there, and it is added to the rest of the colour:

```
float specular = pow(max(0.0, dot(N, H)), 32.0);
out_color = vec4((ambient + diffuse) * material + vec3(specular), 1.0);
```

The larger s, the faster the highlight falls off away from `H`, so the smaller and shinier the spot (Lesson 09, Step
3's table). Its peak is 1 whatever s is, because 1 to any power is 1. So raising s makes the highlight smaller and no
brighter. The sphere with the light to its right, with s = 8 and s = 128:

@image 35-plain-8.png,35-plain-128.png The highlight without the factor (weighted by the light's cosine, as this lesson's model does, Step 5): with s = 8 (left) a broad, soft glow; with s = 128 (right) a small spot, no brighter than the glow was.

The highlight alone, summed over the picture, for s = 8, 32 and 128, without the factor ("plain") and with a factor
this lesson comes to in Step 4 ("normalised"). A channel stores at most 255, and a brighter value is cut to 255: so
each picture is drawn at a scale where no pixel reaches 255, and its sum divided by that scale.

@terminal renders/make.out 33-40

Plain, the light in the highlight falls to a third at s = 32 and to 0.09 at s = 128, while its peak stays at about
0.4. A shinier [[surface]] sends back less light. That is what an artist who makes a material shinier then has to make up
for, by hand, with a brighter highlight colour.

Each measurement on this page was made with `shadertool` on the course's software GPU, Mesa's lavapipe on Windows 11,
`llvmpipe (LLVM 21.1.7, 256 bits)` (Lesson 02, Step 5). The outputs it shows are in `lessons/renders/35/make.out`.

@details Deeper: how the measurements were made
Three of the maintainer's scripts (not in your copy) made the numbers on this page: `measure35.py`, whose output is
`make.out`; `turn/questions.py`, which works Step 11's answers; and `turn/variants.py`, which makes each mistake of
Step 12's list in the answer and runs the checks on it. A fourth, `commands.py`, types Step 13's command as printed;
its output is `commands.out`. Each script that runs `shadertool` records that every run had the validation layer
(Lesson 10, Step 5: the layer that checks every call against Vulkan's rules). A render with `--strict` exits with an
error on any validation error; a run with `--check` counts a validation error as one more failing check, so its total
would not read "of 4". Every render was made with `--strict` and exited without an error, every total reads "of 4",
and Step 13's command reported no validation error. `make.out`'s sections "the validation layer of the runs above"
and "the GPU (shadertool --info)" name the layer, 1.4.357, and the GPU.
@end

## Step 2 · Send back no more than arrives {background}

A model of [[reflection]] is a
{{BRDF|brdf|BRDF,BRDFs|A reflection model as a function f(L, V): of the light arriving from direction L, how much leaves towards direction V, per unit of solid angle.}}:
of the light that arrives from L, how much leaves towards V. Two words come first, because the rule below needs
them. A *solid angle* measures a set of directions by the area they cover on a sphere of radius 1 round the point.
The *hemisphere* is every direction above the [[surface]]: half that sphere, a solid angle of 2π
([Maths day M5](maths:5)). A shader uses the BRDF once per light:

@figure rule

The rule: f times the cosine towards V, summed over every V of the hemisphere, comes to at most 1. More would send
back more light than arrived. M5 gives the sum for f = 1: the cosine over the hemisphere adds up to π. The sums on
this page cut the hemisphere into 2,000 rings by 4,000 slices, each weighted by its solid angle:

@terminal renders/make.out 1-4

Lambert's BRDF is a constant, the same towards every V, and that constant is
{{albedo|albedo|albedo|The fraction of the light arriving that a surface sends back, over every direction together: for Lambert, the constant f times pi.}}
/ π: summed with the cosine, it sends back exactly the albedo. A [[surface]] of albedo (0.5, 0.28, 0.22) sends back half
of the red that arrives. Lesson 09's `(ambient + diffuse) * material` multiplies the material by the cosine and leaves
the π out, which is the same as a light π times brighter: harmless while nothing else is measured against it.

The rule's cosine, towards V, is not the shader's `cosL`, which is towards L: Lambert's cosine, how spread out the
light arriving is (Lesson 09, Step 2).

@details Deeper: why the rule has a cosine towards V
Light leaving at a slant leaves from more [[surface]] for the same beam, as light arriving at a slant is spread over
more. So the cosine towards V turns light per unit of solid angle into light per unit of the [[surface]]'s area, which
is what the rule compares with the light arriving. M5's sine is a third thing: it is in the sum because the rings near
the pole are small.
@end

## Step 3 · Blinn–Phong's lobe, measured {background}

The highlight as a BRDF is `pow(dot(N, H), s)`. Drawn against the angle between N and H, it is 1 at 0 degrees and
falls towards 0: a BRDF's shape drawn this way is called its *lobe* (the figure below). Summed the same way, with
the light straight down onto the [[surface]] (0 degrees from the normal) and at 60 degrees from the normal:

@terminal renders/make.out 5-14

Read the "plain" columns. At s = 1 the lobe sends back 2.86 times the light that arrives: it makes light. At s = 16
about 1.1, and from there down: 0.66 at s = 32, 0.096 at s = 256. The width the exponent controls is also, without
anyone asking, how much light the highlight [[reflects]].

@figure lobe

## Step 4 · The factor {background}

Multiplied by (s + 8) / (8π), the lobe is taller the narrower it is: 0.64 at s = 8, 1.59 at s = 32, 5.41 at s = 128.
The two right-hand columns of Step 3's output: with the light straight down it sends back 1.008 to 1.075 of what
arrives for every s in the table. The factor is an approximation: close to 1, not exactly 1, and a little more than 1.
Where the factor comes from, and why it errs on the side of more, is in Going deeper.

On the sphere (Step 1's "normalised" lines), the light in the highlight at s = 128 is now 0.80 of s = 8's, while its
peak climbs from 0.25 to 2.00. The narrow highlight is the bright one.

@image 35-normalised-8.png,35-normalised-128.png The normalised highlight: with s = 8 (left) broad and dim; with s = 128 (right) small and bright white.

@details Deeper: why the sphere's 0.80 is not 1
The picture is not the sum the factor is made for. Step 3 adds up, at one point of the [[surface]], the light leaving
towards every direction of its hemisphere. The picture adds up, over the sphere's points, the light leaving each one
towards a single camera. The factor brings the first close to 1, and says nothing exact about the second. Nor is the
slant of the light the reason. With the light [[moved]] to the camera, so that it falls square on where the highlight
is, s = 128 keeps less of s = 8's light, not more:

@terminal renders/make.out 41-44

Even Step 3's sum, straight down, is a little less at s = 128 than at s = 8 (1.014 against 1.075).
@end

## Step 5 · The highlight, weighted by the light's cosine {background}

The BRDF is multiplied by the light arriving, `kLight * cosL`, once, diffuse and specular together (Step 2's figure).
Lesson 09 added its highlight outside that, as if the light arrived square on wherever the highlight is. With the light
to the right of the sphere, nearly square to the [[view]], the highlight sits near the edge of the lit side, where the
cosine is well below 1. The light and the camera, seen from the sphere's centre, are 81.7 degrees apart:

@terminal renders/make.out 65-65

@image 35-right.png,35-no-cosL.png The sphere lit by the lesson's model: left, the highlight weighted by the cosine; right, added outside it, larger and brighter, reaching towards the dark side.

Outside the cosine, the highlight is too bright everywhere the light falls at a slant, and it reaches past where the
diffuse light fades. Inside, it fades with the diffuse light, as light arriving at a slant is spread over more [[surface]].

## Step 6 · What the factor does not mend {background}

Four things, each the subject of a later lesson.

- With the light at 60 degrees from the normal, the normalised lobe sends back only 0.26 to 0.84 (Step 3's last
  column), and less the shinier it is: 0.312, 0.266 and 0.258 at s = 32, 128 and 256. What it lacks is a division by
  the cosines to L and to V, which Lesson 39's model has (the Deeper box below measures it).
- Real shiny [[surfaces]] send back more towards a glancing light, not less: that is Fresnel's reflectance, Lesson 38.
- The diffuse part and the specular part are each sized on their own. Nothing in the model stops their sum from
  passing 1: here kAlbedo's red, 0.5, plus kSpecular, 0.3, times the lobe's 1.046 at s = 32, is 0.81, below 1 because
  the constants were chosen so. Lesson 38 splits the light between the two.
- The lobe's shape, a cosine to a power, is chosen because it looks right, not derived from what a [[surface]] is made of.
  Lesson 39 builds one from the [[surface]]'s tiny facets.

@details Deeper: the division, measured
The same `pow` as a distribution of facets, with its factor (s + 2) / (2π) in place of (s + 8) / (8π), is divided by 4
times the cosine to L times the cosine to V. Lesson 39's model does the same (its other two terms left out).
The result sends back 1.000 straight down and, at 60 degrees, 0.971, 0.999 and 1.000 at s = 32, 128 and 256. The
columns are s, then 0 and 60 degrees:

@terminal renders/make.out 28-32
@end

## Step 7 · The model, written as a BRDF {background}

Put together: the BRDF is Lambert's plus the normalised lobe, times the light arriving once.

```
f      = albedo / π  +  kSpecular × (s + 8) / (8π) × max(0, N · H)^s
colour = f × kLight × max(0, N · L)
```

Written this way, three things that are easy to get wrong are easy to see: the cosine on both parts (Step 5), the
factor on the lobe only, and the π in the diffuse because it is part of the BRDF. Step 8 shows what getting each wrong
does, and Step 10 takes the model apart symbol by symbol.

## Step 8 · The checks, measured {background}

The checks draw the sphere 256 by 256 with the light at (4, 2, 0), and read three pixels:

- the top of the highlight;
- the pixel where the light arrives most slanted of the three (the smallest cosine, 0.42);
- a pixel of almost only diffuse light. There the whole model is at most 2 from the diffuse light alone (the line
  under the table).

At each, the lesson's model, how far each wrong model is from it, in its channel furthest off, and the cosine to the
light:

@terminal renders/make.out 45-54

- "plain": the lobe without the factor;
- "no cosL": the highlight added outside the cosine;
- "no / pi": the diffuse without the division;
- "on all": the factor on the diffuse as well;
- "L09": Lesson 09's model with this lesson's colour and without its ambient.

Every wrong model is 35 or more off at one pixel at least. Another GPU may round a channel
differently from lavapipe; the tolerance of 8 allows for that. Run through the checks:

@terminal renders/make.out 55-61

Two mistakes this picture cannot show at all: the `max` left out inside the `pow`, and the `max` left out of `cosL`.
Each leaves every pixel as it is:

@terminal renders/make.out 62-64

So no check can see either, and both are checked by reading your code. Step 10 says what each `max` is for.

@details Deeper: why no pixel shows them
Where the light falls and the camera sees, N is within 90 degrees of both L and V almost everywhere. So the same is
true of H, halfway between them, and dot(N, H) is above 0 there. The `max` inside the `pow` then changes nothing.
Where dot(N, H) is below 0, the `pow` without its `max` has no defined value (Step 10): lavapipe draws those pixels
black with the `max` and without it, which says nothing about another GPU. The `max` on the cosine cannot show in any
picture of this model. With the `max` inside the `pow`, the BRDF f is never negative. So where the cosine is negative
the colour is 0 or less, and the picture stores a colour below 0 as 0, the same 0 the `max` gives. Lesson 09 caught
the `pow` with a check on the side facing away, which its ambient light keeps from black; this model has no ambient
light.
@end

# Part 2 · Where the code goes

## Step 9 · The task {background}

**Light the sphere with Lambert's BRDF plus the normalised Blinn–Phong lobe, times the light arriving.** Part 3 puts
the model together, has you work it with numbers, and then leaves the shader to you. The checks draw `shadertool`'s
sphere at time 0 with `--light 4 2 0`, read the three pixels of Step 8 within 8 in each channel, and look for a `pow`
in the compiled shader. Step 13 has the command that runs them.

# Part 3 · Work it out

From here this lesson gives no lines. It gives the model whole, asks you to work it with numbers first, then asks for
the shader, and the checks say whether it does what the maths says. A hint and the answer wait behind each question
and the task.

## Step 10 · The model, whole {background}

Step 7's two lines, for one pixel, with the four directions of Step 1, each made unit length. Every symbol:

| Symbol | What it is | In this lesson |
|---|---|---|
| `N` | out of the [[surface]] | the blended normal, normalised |
| `L` | towards the light | the light's position, (4, 2, 0) for the checks, minus the point |
| `V` | towards the camera | the camera's position, (0, 1.2, 3.5), minus the point |
| `H` | halfway between `L` and `V` | `L + V`, made unit length (Lesson 09, Step 3) |
| `albedo` | the diffuse reflectance: how much of the light the colour sends back | `kAlbedo`, (0.5, 0.28, 0.22) |
| `kSpecular` | the specular reflectance, for white light | 0.3 |
| `s` | the shininess, the lobe's exponent | `kShininess`, 32 |
| `(s + 8) / (8π)` | the factor that makes the lobe send back about 1, whatever its width (Step 4) | grows with s |
| `kLight` | the light's irradiance, square on: how much arrives per unit of area | 2 |
| `max(0, N · L)` | the cosine to the light: how spread out the light arriving is | 0 where the [[surface]] faces away |

@figure whole

Each part, and what it is for:

- **`albedo / π`**: Lambert's BRDF, which sends back exactly the albedo (Step 2).
- **`max(0, N · L)`**: a [[surface]] facing away from the light receives none. A negative cosine would subtract light from
  whatever else lights it, a second light or an ambient term.
- **`f × kLight × cos`, with the lobe inside `f`**: Step 2's figure, the BRDF times the light arriving, once, for
  the diffuse and the highlight alike (Step 5).
- **`kSpecular ×` the lobe, the same in all three channels**: the light is white and so is the highlight, not tinted by
  the albedo. 0.3 keeps the two parts' sum below 1 (Step 6).
- **`max(0, N · H)` inside the power**: `pow` of a negative number is undefined in GLSL (Lesson 09, Step 7).
  Where N faces away from H, the lobe must be 0, not whatever the device makes of it.
- **`(s + 8) / (8π)`**: Step 4's factor, on the lobe only. The diffuse part is right as it is (Step 2).
- **A constant**: s is a constant here, so the factor is one too. A material with its own s per pixel would work the
  factor out per pixel.

## Step 11 · Work it with numbers {think}

Each answer is a number. Type it and press Check; the page keeps nothing. Work each one on paper or with a calculator
before you look at a hint.

@question 2.23 0.01
**The factor, for a shinier [[surface]].** Step 4 gave the factor at s = 8, 32 and 128. What is `(s + 8) / (8π)` for
s = 48? Two decimals.
@hint
`8π` is about 25.13.
@worked
`56 / 25.13 = 2.23`. At s = 48 the lobe is 2.23 times as tall as the plain one, and as wide: the factor changes how
bright the highlight is, never its shape. Without its π it would be 7, and with the facets' factor of Step 6,
`(s + 2) / (2π)`, 7.96. What the plain lobe does to the picture is in Step 8's table; what those two factors do, in
Step 12's list of mistakes.
@end

@question 59 1
**The diffuse part alone.** At pixel (185, 125), almost only diffuse light, the cosine to the light is 0.73. With
albedo red 0.5 and `kLight` 2, what red does the diffuse part alone store, from 0 to 255?
@hint
`albedo / π × kLight × cos`, for red, then times 255.
@worked
`0.5 / π = 0.159`, `× 2 × 0.73 = 0.232`, `× 255 = 59.3`, stored as 59. Measured, the model with its specular part taken
out stores exactly 59 there; the check reads 61, the other 2 the highlight's faint edge (Step 8). Without the division
by π it is 186; with the factor on the diffuse too, 1.59 times as much, 94. Step 8's table has what each does to the
pixel the check reads.
@end

@question 1.034 0.005
**The factor at work.** By Going deeper's exact form, which Step 3's sums match to four places, the plain lobe at
s = 48, straight down, sends back 0.464 of the light. What does it send back multiplied by its factor?
@hint
The factor for s = 48 is the first question's answer. Multiply.
@worked
`0.464 × 2.228 = 1.034`: a little more than 1, as Step 4 said the factor errs, between s = 32's 1.046 and s = 64's
1.027 in Step 3's table. At s = 32 the same work gives `0.657 × 1.592 = 1.046` (with the factor rounded to 1.59,
1.045). Plain, the s = 48 lobe sends back about 0.7 of what the s = 32 one does (0.464 against 0.657); normalised,
the two are within about 1 per cent.
@end

@question 0.918 0.005
**Diffuse and specular together.** Straight down, the normalised lobe at s = 32 sends back 1.046 of the light. With
albedo red 0.5, and `kSpecular` raised from this lesson's 0.3 to 0.4, how much of the red arriving would the whole
model send back?
@hint
The two parts of `f` are added, and each sends back its own share: the albedo, and `kSpecular` times what the lobe
sends back.
@worked
`0.5 + 0.4 × 1.046 = 0.918`: still below 1, but nothing in the model keeps it there. `kSpecular` above
`0.5 / 1.046 = 0.478` would pass 1 with this albedo, and a white albedo, 1, passes it with any highlight at all: the
model makes light. With the plain lobe it would be `0.5 + 0.4 × 0.657 = 0.763`: the highlight's share lost.
@end

@question 2.38 0.03
**The highlight outside the cosine.** At pixel (159, 108) the light arrives at a slant: the cosine to it is 0.42. How
many times brighter is the highlight's part there if it is added outside the cosine, as Lesson 09 added it, than
inside?
@hint
Inside, the highlight is multiplied by the cosine; outside, it is not. Divide one by the other.
@worked
`1 / 0.42 = 2.38`. Step 8's table, column "no cosL", has what that does to the pixels the checks read.
@end

## Step 12 · Your shader {think}

@practice
**Light the sphere with Step 10's model.** Start a file with the declarations and the constants this lesson's
measurements used:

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
const float kSpecular  = 0.3;                     // the specular reflectance, for white light
const float kShininess = 32.0;
const float kLight     = 2.0;                     // the light's irradiance, square on: how much arrives per unit of area
const float kPi        = 3.14159265;
```

The light here is a point at `u_light`, with no fall-off with distance: L is worked out per pixel from that position.
`kLight` is 2 so that the diffuse part, divided by π, is not too dark. Then write `main` yourself, and run Step 13's
command.

The checks test the cases where this model goes wrong, each at one pixel or in the compiled shader:

- **the top of the highlight**: the factor, exactly. Too little or too much shows here;
- **a pixel where the light arrives at a slant**, the cosine 0.42: the highlight fades with the cosine;
- **a pixel of almost only diffuse light**: the albedo over π, with no factor on it;
- **the compiled shader**: the lobe is a `pow`.

**Done when** all four pass, with the `max` inside the power and the `max` on the cosine: no check can see either
(Step 8), so keep both.
@hint
Write the four directions first, each made unit length: N from the blended normal; L and V as "there minus here"; H
from L and V. Then the cosine to the light, the lobe and its factor, each on its own line; then `f`, the two parts
added; the colour last, `f` times the light arriving. If the top of the highlight is too dark, look at the factor; if
it is too bright, at where the cosine multiplies; if the diffuse pixel is off, at the π. Each check's hint names the
piece to look at.
@answer
```
void main()
{
    vec3 N = normalize(v_normal);
    vec3 L = normalize(pc.u_light.xyz - v_world);
    vec3 V = normalize(pc.u_camera.xyz - v_world);
    vec3 H = normalize(L + V);
    float cosL = max(dot(N, L), 0.0);              // how square the light falls: Lambert's cosine
    float lobe = pow(max(dot(N, H), 0.0), kShininess);   // Blinn-Phong's highlight, peak 1
    float norm = (kShininess + 8.0) / (8.0 * kPi);       // what makes the lobe reflect about 1, whatever its width
    vec3 f = kAlbedo / kPi + vec3(kSpecular * norm * lobe);   // the specular part of the BRDF beside the diffuse
    out_color = vec4(f * kLight * cosL, 1.0);      // the BRDF times the light arriving
}
```

The mistakes the checks were measured against, each made in this answer alone (the maintainer's `turn/variants.py`
and `turn/variants.out`, not in your copy). Five are Step 8's wrong models, and each passes as many of the four as
Step 8 counted: the plain lobe, the highlight outside the cosine, no division by π, the factor on the diffuse too,
and Lesson 09's model. Six more:

- **The factor `(s + 2) / (2π)`**, the facets' factor of Step 6 without its division, and **the factor without its
  π**, `(s + 8) / 8`: two of four each, the top of the highlight white.
- **The highlight tinted by the albedo**: two of four, the top of the highlight rgb(128, 72, 56), a dull red, not a
  white spot.
- **H not normalised**: one of four. At these three pixels `L + V` is longer than 1, so `N · H` passes 1 and its 32nd
  power floods all three white.
- **No `max` inside the `pow`**, and **no `max` on the cosine**: both pass all four, and change no pixel (Step 8).
  They are still wrong, for the reasons of Step 10.
@end

# Run the checks

## Step 13 · Run the checks {quick}

```
shadertool.bat --file yours.frag --check shader-specs/lesson35.spec --verbose
```

@tests
The highlight carries the normalised energy | pixel (172, 105): 204 in red
The highlight fades with the light's cosine | pixel (159, 108): 69
The diffuse part is albedo over pi | pixel (185, 125): 61
The lobe is a pow | `GLSL.Pow`

@box At work
A [[reflection]] model is tested the way Steps 3 and 4 tested this one. Send light in from a direction and add up what
comes back over every direction. Check that it is no more than came in, and how close a [[surface]] that should lose
nothing comes to it. A renderer's tests do that for every material, at many angles and many settings, because a model
that makes energy shows most plainly when light bounces many times. In Lessons 134 onwards, each bounce multiplies the
excess.
@end

# Going deeper

@details Where the 8 comes from
With the light straight down, the plain lobe's sum has an exact form, 8π (s + 2^(-s/2)) / ((s + 2)(s + 4)), which
the sums of this lesson match to four places:

@terminal renders/make.out 15-20

Its reciprocal, the exact factor, is (s + 2)(s + 4) / (8π (s + 2^(-s/2))), close to (s + 6) / (8π) for large s. The
factor in use, (s + 8) / (8π), is the reciprocal of the simpler fit 8π / (s + 8). The fit is 2.79 at s = 1 against
the exact 2.86, 0.63 at s = 32 against 0.66. A fit below the exact sum makes a factor above the exact one, which is
why the normalised column of Step 3 sits a little above 1. Why 8, then: it is the smallest whole number that keeps
the fit below the exact sum for every s, checked from 0.01 to 256:

@terminal renders/make.out 21-27

The last two lines are the normalised lobe straight down, the factor times the exact sum, over the same s. So,
straight down, the factor never sends back less than the light that arrives, and at most 7.5% more. And all of it
is for light straight down: at a slant the lobe needs the division of Step 6.
@end

# Where this shows up next

- [Lesson 38](lesson:38) shows how shiny [[surfaces]] [[reflect]] more towards a glancing light, and splits the light
  between the diffuse and the specular parts so that their sum stays at about 1. Its sums over the hemisphere, worked
  as Step 2 here works them for a white albedo and s = 8, give 1.003 with the light square on and below 1 at every
  slant, where this lesson's model sends back 1.32.
- [Lesson 39](lesson:39) replaces the lobe with one built from the [[surface]]'s facets.
