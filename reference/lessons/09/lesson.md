lesson: 9
title: Lighting from scratch
emoji: 💡
kind: Shader
time: about an hour and three quarters: ten minutes of warm-up, forty-five of reading with pictures, then six questions and one shader of your own.

# Warm-up

One fixit from Lesson 07, about ten minutes: a colleague's floor shaders. Look at the picture the checks describe
before you look for the line.

@fixit 07a

# Before you start

@outcome
A sphere lit the way games lit things for decades: a little light everywhere, a matte part that follows the angle to
the light, and a small white highlight. Each is one shader line whose physics you can say. The ten checks in
`shader-specs/lesson09.spec` passing.

**Time:** about an hour and three quarters. Ten minutes of warm-up, forty-five of reading with pictures, then six
questions and one shader of your own, with no lines given.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What a lighting model splits light into {background}

Light arrives at a [[surface]]; some of it is absorbed and some bounces off. What you see is the part that bounces
towards your eye. How much that is depends on three things: how much light arrives, how the [[surface]] sends it on
in each direction, and where you look from.

Blinn-Phong, published by Jim Blinn in 1977, is a cheap approximation of that. It splits the light into three terms
and adds them up:

| Term | What it stands for | Where it shows on this lesson's sphere |
|---|---|---|
| ambient | light arriving from everywhere, bounced off the rest of the scene; here, a constant, 0.1 | the side facing away from the light is dim, not black |
| diffuse | matte [[reflection]], the same from every direction you look from | bright where the sphere faces the light, fading round the side |
| specular | the shiny highlight, where the light [[reflects]] towards you | one small white spot |

Steps 2 and 3 work out the diffuse and the specular terms.

## Step 2 · Diffuse: Lambert's cosine law {background}

A [[surface]]'s *normal* at a point is the direction straight out of it, given as a vector of length 1. On a table
top it is (0, 1, 0): straight up. Lesson 07, Step 1 met one as the plane's input at location 1. `shadertool`'s
sphere has radius 1 and its centre at (0, 0, 0), so the normal at a point of the sphere is the point itself.

A torch shining straight at a wall lights a small patch brightly. Tilt the wall, and the same light spreads over a
larger patch, so each bit of wall gets less:

@figure lambert

Tilted by an angle θ, the patch is 1 / cos θ times as large, so each bit of [[surface]] gets cos θ times the light.
That is Lambert's cosine law. θ is the angle between the normal `N` and `L`, the direction from the point to the
light.

The cosine comes from the dot product. Lesson 04, Step 5 gave `dot(a, b)`: multiply the two vectors part by part and
add, one number. A vector of length 1 is a *unit vector*, and for two unit vectors the dot product is the cosine of the
angle between them. With `N = (0, 1, 0)` and `L = (0.6, 0.8, 0)`, both length 1, the dot product is
0 × 0.6 + 1 × 0.8 + 0 × 0 = 0.8, the cosine of 36.9 degrees. ([Maths day M2](maths:2), after Lesson 10, shows why.)
In maths it is written `N · L`; in GLSL it is `dot(N, L)`.

So the diffuse term is `max(0, N · L)`. `max(a, b)` is the larger of the two, a built-in Lesson 03, Step 8 met. It is
there because a negative cosine means the light is behind the [[surface]]: no light arrives, not negative light.
That term alone on this lesson's sphere, as a grey:

@image 09-ndotl.png N · L, clamped to 0: white where the [[surface]] faces the light at (3, 4, 2), black where it faces away.

## Step 3 · Specular: the halfway vector {background}

A mirror sends light on in exactly one direction. A slightly rough [[surface]] sends most of it near that direction,
so instead of a [[reflected]] image you see a bright spot.

Blinn's idea for finding the spot cheaply needs one more direction, `V`, from the point to the camera. Take the
direction halfway between `L` and `V`: that is `H`, the *halfway vector*, `L + V` made unit length again. Where the
normal points along `H`, the [[surface]] is angled exactly to reflect the light into the camera:

@figure halfway

`N · H` is 1 there and falls off around it. `pow(x, n)` is x to the power n. Raising `N · H` to a power, the
*exponent*, decides how fast it falls off. An exponent used this way is called the *shininess*.
The highlight is at half its brightness where `cos(angle)` to that power is 0.5, the angle being how far the normal is
tilted from `H`. Solving cos(angle)^n = 0.5 gives angle = acos(0.5^(1/n)):

| Shininess, n | Half brightness at | The highlight |
|---|---|---|
| 10 | 21 degrees | broad |
| 32 | 12 degrees | this lesson's |
| 128 | 6 degrees | small and sharp |

The specular term alone, `pow(max(0, N · H), 32)`, on the sphere:

@image 09-specular.png max(0, N · H) to the power 32 on the sphere: one small spot where the light [[reflects]] towards the camera.

## Step 4 · The blended normal is short {background}

`shadertool`'s vertex shader writes a normal of length 1 at every vertex. Then the rasteriser blends (Lesson 03,
Step 4): each pixel of a triangle gets the three corners' values, weighted by how close the pixel is to each corner,
with weights that add up to 1. A blend of unit vectors that point different ways is shorter than 1:

@figure shorter

This lesson's sphere is low-poly on purpose: few triangles, made of 6 rings stacked from pole to pole and 12 sectors
round it. So the two ends of a triangle's edge have normals 15 to 41 degrees apart. The longest diagonals are 41.4 degrees,
and halfway along one the blend is cos 20.7 = 0.935 long. (Maths day M1's practice question H2 has you measure this kind
of shortening.) `length(v_normal)` (the built-in function of Lesson 04, Step 5), drawn as a grey:

@image 09-length-low.png length(v_normal) on the low-poly sphere, stretched so it shows (0.9 black, 1.0 white): white at the vertices, darker between them.

Only unit vectors give cosines (Step 2), so the normal must be made unit length again with `normalize` (Lesson 04,
Step 5) before any dot product. On the highlight, where the 32nd power magnifies everything, it shows. The same
shader with and without `normalize` on the normal:

@image 09-lit-low.png,09-nonorm-low.png Left, normalised: a round white highlight. Right, not: the highlight breaks up along the triangles, and its centre, pixel (152, 109), is rgb(255, 168, 168) instead of white.

Without the `normalize`, 1,719 pixels change by more than 12 levels on this sphere. On `shadertool`'s fine sphere
the blend is never shorter than 0.9988, and no pixel changes by more than 12 levels: the mistake hides there. That
is why the checks draw the low-poly sphere.

@details Deeper: which pixel this page calls the highlight's centre
Pixel (152, 109), the one the checks read. Measured, it is in the highlight's bright middle, not at its very peak.
The highlight term alone is 0.855 there, and its brightest pixel is (150, 104), 5.4 pixels away. The blended normal
at (152, 109) is 0.9761 long.
@end

## Step 5 · What arrives in this lesson's shader {background}

`shadertool` draws the sphere with its own vertex shader. Its numbers are in *world space*: the one set of
coordinates the whole scene is placed in, so the sphere's points, the camera and the light can be subtracted from
one another.

Two ways in, both from earlier lessons:

- an `in` at a *location* (Lesson 03, Step 3): the number that wires a vertex shader's output to the fragment
  shader's input, matched by number, never by name;
- the *push-constant block* (Lesson 04, Step 1): a small block of numbers `shadertool` hands to each draw. The shader
  finds each member by the byte it starts at, not by its name, so it declares every member up to the last one it
  reads, in order. This lesson's shaders declare all seven, as Lesson 04's did.

The names, of the inputs, of the block's members and of `pc`, are yours to choose.

| What | Where | In this lesson |
|---|---|---|
| the [[surface]] coordinate | location 0, `vec2` | unused; declaring it is optional |
| the normal, blended | location 1, `vec3` | `N`, once made unit length |
| the point on the [[surface]] | location 2, `vec3` | where `L` and `V` start |
| the camera's position | `u_camera.xyz` in the block | (0, 1.2, 3.5) when the checks draw |
| the light's position | `u_light.xyz` in the block | (3, 4, 2), `shadertool`'s default |

`.xyz` is a swizzle (Lesson 02, Step 4): the first three numbers of the `vec4`. Every shader of this lesson starts
with these declarations:

```
#version 450

layout(location = 0) in vec2 v_uv;       // unused here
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
```

`u_mvp` holds the 16 numbers `shadertool`'s vertex shader uses to place the sphere on the screen. Leave it out, and
`u_camera` reads its first four numbers and `u_light` the next four: the sphere is drawn, lit from the wrong place,
and nothing warns you.

@details Deeper: the block without u_mvp, measured
With the `u_mvp` line deleted from the answer, `u_camera` reads bytes 0 to 15 of the block (`u_mvp`'s first four
numbers) and `u_light` bytes 16 to 31 (the next four). It compiles and draws, and the lit side's pixel, (147, 77),
comes out rgb(20, 8, 8), as dark as the side facing away: 6 of the 10 checks pass.

Members after the last one a shader reads may be left out: the answer without `u_resolution`, `u_mouse`, `u_time`
and `u_frame` draws the same picture, pixel for pixel, and passes all ten checks.

In both runs the validation layer (the checking layer of Lesson 03, Step 6; version 1.4.357 here) reported nothing.
`shadertool.bat --dump-defaults DIR` writes out its own vertex shader, if you want to read it.
@end

# Part 2 · Where the code goes

## Step 6 · The task {background}

**Light the low-poly sphere with Blinn-Phong**, with the numbers Step 9 gives. The checks draw `--geometry sphere-low`,
256 by 256: Step 4's sphere. To see your sphere exactly as the checks see it, write the same picture to a file and
open `mine.png`:

```
shadertool.bat --file yours.frag --geometry sphere-low --headless --size 256 256 --out mine.png
```

Without `--headless` and `--out` it opens a window instead.

# Part 3 · Work it out

From here this lesson gives no lines. It gives the maths whole, asks you to work it with numbers first, then asks for
the shader, and the checks say whether it does what the maths says. A hint and the answer wait behind each question
and the task.

## Step 7 · The model, whole {background}

Put together, the colour of one pixel is:

```
colour = (ambient + max(0, N · L)) × material  +  pow(max(0, N · H), 32)
```

with four vectors, each made unit length (Step 4):

| Vector | What it is | From |
|---|---|---|
| `N` | the [[surface]]'s normal | the blended normal from the vertex shader, normalised (Step 4) |
| `L` | towards the light | the light's position minus this point, normalised: there minus here |
| `V` | towards the camera | the camera's position minus this point, normalised |
| `H` | halfway between `L` and `V` | `L + V`, normalised (Step 3) |

Steps 2 and 3 gave `max(0, N · L)` and `pow(..., 32)`. The rest, part by part:

- **`ambient`** is Step 1's constant, 0.1.
- **`× material`** is how much of each colour the [[surface]] sends on: (0.8, 0.3, 0.3), a red. The light is white,
  (1, 1, 1), so multiplying by it changes nothing, and it is left out.
- **`max(0, ...)` inside the `pow`**: where the normal turns away from `H`, `N · H` is negative, and `pow` of a
  negative number is undefined in GLSL. The `max` makes it 0 first.
- **`+`, not `×`**: the highlight is the [[reflected]] light itself, white on a red [[surface]].

## Step 8 · Work it with numbers {think}

Each answer is a number. Type it and press Check; the page keeps nothing. Work each one on paper or with a calculator
before you look at a hint.

@question 0.7071 0.005
**The light at 45 degrees.** `N = (0, 1, 0)` and `L` is `(1, 1, 0)` normalised. What is `max(0, N · L)`?
@hint
Normalise first: `(1, 1, 0)` is `√2` long. Then the dot product of `(0, 1, 0)` with it is its y component.
@worked
`L = (1, 1, 0) / √2 = (0.7071, 0.7071, 0)`. `N · L = 0 × 0.7071 + 1 × 0.7071 + 0 × 0 = 0.7071`, which is `cos 45°`;
`max(0, 0.7071) = 0.7071`. Unnormalised, `(0, 1, 0) · (1, 1, 0)` is 1: the [[surface]] would look lit square on.
@end

@question 0 0.005
**The light below the horizon.** The same `N`, and `L` is `(1, -1, 0)` normalised. What is `max(0, N · L)`?
@hint
The dot product comes out negative. What does `max(0, ...)` make of a negative number?
@worked
`N · L = -0.7071`: the [[surface]] faces away from the light. `max(0, -0.7071) = 0`, so the diffuse adds nothing and
only the ambient lights this point. Without the `max`, the diffuse would take light away: the dark side would be
darker than the ambient alone.
@end

@question 20 1
**The dark side's red.** A point facing away: the diffuse is 0, the specular is 0. With ambient 0.1 and the material's
red 0.8, what red does the picture store, from 0 to 255?
@hint
`(ambient + diffuse) × material` for red, then scale 0 to 1 up to 0 to 255.
@worked
`(0.1 + 0) × 0.8 = 0.08`, and `0.08 × 255 = 20.4`, stored as 20. That is the check "The side facing away gets only
the ambient light", pixel (100, 174), rgb(20, 8, 8): green and blue are `0.1 × 0.3 × 255 = 7.65`, stored as 8.
@end

@question 1.4142 0.005
**Why `H` is normalised.** `L = (0, 1, 0)` and `V = (1, 0, 0)`, both unit length. How long is `L + V`?
@hint
`L + V = (1, 1, 0)`. Its length is the square root of the sum of its components squared.
@worked
`|L + V| = √(1 + 1 + 0) = √2 = 1.4142`. Halfway between two unit vectors, but not unit length itself: its length is
`2 cos(γ / 2)`, γ being the angle between `L` and `V`, 90 degrees here. Its dot product with `N` would be 1.41 times too
large; normalised, `H = (0.7071, 0.7071, 0)`.
@end

@question 0.49 0.02
**The highlight's edge.** Where the normal is tilted 12 degrees from `H`, `N · H = cos 12° = 0.978`. What is
`pow(0.978, 32)`?
@hint
A calculator's power key, or: `0.978^32 = e^(32 × ln 0.978)`.
@worked
`ln 0.978 = -0.0222`, `× 32 = -0.712`, `e^-0.712 = 0.49`: half brightness, as Step 3's table says for 32. With 24 it
would be 0.59 and with 40 it would be 0.41; a check on the highlight's rim tells them apart.
@end

@question 0.116 0.005
**A short normal, at the highlight's centre.** Step 4: between vertices the blended normal can be 0.935 long. At the
highlight's centre the unit normal gives `N · H = 1`. Unnormalised, it gives 0.935. What is `pow(0.935, 32)`?
@hint
The same as the last question: `e^(32 × ln 0.935)`.
@worked
`ln 0.935 = -0.0672`, `× 32 = -2.15`, `e^-2.15 = 0.116`: about an eighth of the highlight where it should be at its
brightest. A length 6.5 per cent short loses almost all of it, because the 32nd power takes the shortfall 32 times
over: 0.935 × 0.935 × ..., 32 of them. At the check's own pixel, (152, 109), the blend is 0.976 long (Step 4's Deeper
box): `pow(0.976, 32)` is 0.46, so more than half the highlight goes there. That is why `N` is normalised before
anything else, and why the check on the highlight's centre fails without it.
@end

## Step 9 · Your shader {think}

@practice
**Light the low-poly sphere with Step 7's formula.** Material (0.8, 0.3, 0.3), a white light, ambient 0.1, and
exponent 32. No `if`. Use the built-in functions `dot`, `normalize` and `pow`: three checks look for them in the
compiled shader. Start a file with Step 5's declarations, write `main` yourself, and run:

```
shadertool.bat --file yours.frag --check shader-specs/lesson09.spec --verbose
```

The checks test the cases where this formula goes wrong, each at one pixel or in the compiled shader:

- **the side facing away**, where `N · L` is negative: only the ambient;
- **the dark edge**, where `N · H` is negative too: `pow` of a negative number;
- **the highlight's centre**, between vertices, where the blended normal is short;
- **the highlight's rim**, where the normal is about 14 degrees from `H`, which pins the exponent;
- **the highlight's colour**: white, on a red [[surface]].

**Done when** all ten pass. Step 10 lists every check and what it measures.
@hint
Write the four vectors first, each on its own line, each with `normalize`: `N` from `v_normal`; `L` and `V` as "there
minus here", the light's or the camera's position minus `v_world`; `H` from `L + V`. Then one line each for the
diffuse and the specular, with `max(0.0, ...)` around each dot product, and the formula last. If a check fails, its
hint names the piece to look at.
@answer
```
void main()
{
    vec3 N = normalize(v_normal);                    // the blended normal is short between vertices
    vec3 L = normalize(pc.u_light.xyz - v_world);    // towards the light: there minus here
    vec3 V = normalize(pc.u_camera.xyz - v_world);   // towards the camera
    vec3 H = normalize(L + V);                       // halfway, and unit length again

    vec3 material = vec3(0.8, 0.3, 0.3);
    float ambient = 0.1;
    float diffuse = max(0.0, dot(N, L));                 // Lambert, nothing facing away
    float specular = pow(max(0.0, dot(N, H)), 32.0);     // the max inside: pow of a negative is undefined

    out_color = vec4((ambient + diffuse) * material + vec3(specular), 1.0);   // the highlight added, white
}
```

The checks were measured against the mistakes below, each made in this answer alone. The runs used the course's
software GPU (lavapipe) with validation layer 1.4.357 loaded. They are the maintainer's, kept out of your copy because
each holds the answer with one change.

- **`N` left unnormalised**: the highlight's centre, pixel (152, 109), comes out rgb(255, 168, 168), pink, not white.
- **`L` the wrong way round**, `v_world - pc.u_light.xyz`: the side facing away is lit, and the lit side dark.
- **`L` left unnormalised**: it is 4.4 to 6.4 long, so the lit side's pixel, (147, 77), and the rim's come out white.
- **`H` not normalised**: `L + V` is longer than 1, so `N · H` passes 1 and the highlight floods out. The lit side's
  pixel, (147, 77), and the rim's come out white.
- **no `max` on the diffuse**: the side facing away, pixel (100, 174), turns black, darker than the ambient alone.
- **no `max` inside the `pow`**: on the course's GPU the dark edge, pixel (82, 163), turns black. A `max` around the
  `pow` instead {os|draws the same picture as the answer on this GPU (measured), so no check can see it. It is still
  wrong, because|fails the dark edge's check too: 682 pixels differ from the answer's (measured). On Windows, with
  Mesa 25.2.8, it drew the same picture as the answer, so no check could see it. It is wrong on both, because} it clamps a result that is already undefined.
- **exponent 24 or 40**: the rim, pixel (163, 106), is rgb(255, 200, 200) or rgb(255, 153, 153), where 32 gives
  rgb(255, 174, 174).
- **the highlight multiplied by the material**: the highlight's centre, pixel (152, 109), comes out rgb(255, 134, 134),
  pink, not white.
@end

# Run the checks

## Step 10 · Run the checks {quick}

Run Step 9's command. The last four checks read the compiled shader, not the picture: the SPIR-V that `shadertool` compiles your GLSL into
(Lesson 04, Step 5). There `dot` is `OpDot`, `normalize` and `pow` are `OpExtInst` calls into the set of maths
functions every driver has, and an `if` usually compiles to `OpBranchConditional`.

@tests
The specular highlight is where the light [[reflects]] toward the camera | pixel (152, 109) is white within 12; without `normalize(N)` it is rgb(255, 168, 168)
The lit side has the diffuse colour | pixel (147, 77) is rgb(210, 79, 79) within 12: the material times about 1.03
The side facing away gets only the ambient light | pixel (100, 174) is rgb(20, 8, 8) within 8: 0.1 of the material
The edge facing away keeps its ambient light once the highlight term is added | pixel (82, 163), where `dot(N, H)` is negative, is rgb(20, 8, 8) within 8: without `max` inside the `pow`, it is black here
The highlight's rim has the brightness exponent 32 gives | pixel (163, 106), where the normal is about 14 degrees from `H`, is rgb(255, 174, 174) within 12; exponent 24 gives rgb(255, 200, 200) and 40 gives rgb(255, 153, 153)
The picture's overall brightness is plausible | the mean brightness is between 0.02 and 0.08; this shader gives 0.046, ambient 1.0 would give 0.107
Diffuse lighting uses a dot product | the compiled SPIR-V has an `OpDot`
Vectors are normalised with the built-in | the compiled SPIR-V uses `Normalize`
The highlight uses pow | the compiled SPIR-V uses `Pow`
The shader is branch-free | the compiled SPIR-V has no `OpBranchConditional`

Every render and every measured number on this page comes from the course's software GPU, lavapipe; none from a
hardware GPU.

@box At work
A lighting test compares pixels with colours you can work out from the formula, as Step 8's third question did for
the dark side's red. A driver that misses such a value by more than the tolerance has a bug in its arithmetic, its
interpolation or its precision. Choose the scene so the bug you are after shows, as Step 4 chose its sphere: a test that
cannot fail proves nothing.
@end

@details Deeper: what was measured, and on what
The measurements of Steps 4 and 5, of Step 10's table and of Going deeper are in `lessons/renders/09/make.out`. They
were run with `shadertool` on Windows 11, on Mesa's software GPU, lavapipe (`llvmpipe (LLVM 21.1.7, 256 bits)`,
which reports Vulkan 1.4.318), with validation layer 1.4.357 loaded. The rest are in `lessons/renders/09/claims.out`:

- the camera's and the light's positions;
- that the sphere's normal is its point;
- that `v_uv` and the block's last four members may be left out;
- the compiled shader's instructions;
- the page's commands.

The scripts and shaders that made them
read this lesson's answer, so they are kept out of your copy; their outputs are not.
@end

# Going deeper

@details Why ambient is a constant here, and what replaces it
Real light from everywhere is the light the rest of the scene bounces back. It is not the same in every direction.
In a room with sun on the floor, the floor sends far more light up to the ceiling than the ceiling sends down. A
constant is the cheapest stand-in. Lesson 40 replaces it with light gathered from an image of the surroundings.
@end

@details Phong's version, and why Blinn's is the one games used
Phong's original specular term [[reflects]] `L` about the normal, `R = reflect(-L, N)`, and uses `dot(R, V)`. Blinn's
halfway vector gives nearly the same spot with different exponents. For a light and a camera far away, `H` is the
same for every pixel, so it could be computed once instead of a `reflect` per pixel. At the same exponent, Blinn's spot
is broader than Phong's; matching them takes three to four times the exponent. Measured on this sphere, counting the
pixels where the highlight is at least half its peak:

- Blinn with 32 gives 393;
- Phong with 32 only 118;
- Phong with 10 gives 375;
- Phong with 8 gives 466.
@end

# Where this shows up next

- [Lesson 12](lesson:12) is what a branch costs, and so why this shader clamps with `max` instead.
- [Lesson 33](lesson:33) replaces the blended normal with one read from a texture.
- [Lesson 35](lesson:35) shows what Blinn-Phong gets wrong about light, and Lessons 38 and 39 build a model that
  does not.
