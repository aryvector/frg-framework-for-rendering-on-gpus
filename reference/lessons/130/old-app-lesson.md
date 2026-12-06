lesson: 130
title: Traced reflections
emoji: 🪞
kind: Shader
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then three steps and a run.

# Warm-up

One fixit from Lesson 129, about ten minutes. A colleague's check says a scene may reach 4,096 before the shadow-ray
offset swallows a 0.1 contact shadow. Before you open a hint, say how far 256 float steps move a coordinate just under
4,096.

@fixit 129a

# Before you start

@outcome
A dark, polished floor that **[[reflects]]**: at each floor pixel a second ray, in the mirror direction, asks what the floor
sees there, an upright arrow or the sky, and **Schlick's Fresnel** says how much of it shows, more at grazing angles.
The [[reflection]] ray starts at Lesson 129's offset origin. Measured first, on the course's GPU: the shader as the
reference app writes it, then each of its mistakes one at a time. Then you write all of it: the app, Lesson 127's with
its backdrop made a floor 6 wide and one arrow stood upright over it, and its shader, in two steps.

**Time:** about two hours: ten minutes of warm-up, thirty of reading with measurements, then three steps and a run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A second ray, in the mirror direction {background}

Lesson 129's second ray went towards a light and asked only whether anything was in the way. A [[reflection]] ray asks
what is there. The shader you write (Steps 8 and 9) traces the camera's ray from (0, -2.4, 0.6) towards (0, 0, -0.4), a
60-degree [[view]], z up; where it meets the floor, custom index 0, it traces a second ray in the mirror direction and
colours the floor by what that ray meets: the arrow's head or shaft, the sky, or, if it meets the floor, the floor's own
dark grey, 0.1.

@figure mirror

GLSL's `reflect(d, n)` is `d - 2 dot(d, n) n`: the part of the incoming direction along the normal turned round, the
rest kept. The ray leaves from Lesson 129's offset origin of the hit point, ported to GLSL, with `tmin` 0. Both queries
go through one function, which reads the committed hit's distance, custom index and geometry index only after
`rayQueryGetIntersectionTypeEXT` has said there is one.

What the shader shares with the app is fixed by the app's set (Step 7), as in Lessons 126 and 127: the frame at set 0,
binding 0, and the scene at set 0, binding 1. That is the contract, given here and in the README; the names are yours:

```
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
```

## Step 2 · How much of it shows: Schlick's Fresnel {background}

A polished [[surface]] [[reflects]] little of what is in front of it when seen from above, and nearly all of it at a grazing
angle. Lesson 38 used Schlick's approximation for that share: `F = F0 + (1 - F0) * pow(1 - cos(angle), 5)`. Here `F0`
is 0.3 and the angle is between the floor's normal and the way back to the camera, `dot(-dir, n)`; the pixel is the
floor's 0.1 grey blended toward what the [[reflection]] ray saw, by `F`.

@figure fresnel

## Step 3 · Measured: the frame as the reference app writes it {background}

The floor, a square 6 wide at z -0.6; Lesson 114's arrow of two geometries, scaled by 2 and stood upright, its object y
the world's z, its lowest point 0.1 above the floor, and stored first in the top level (Step 5 says why); 128 by 128
(`renders/measure130.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-5

@image 130-right.png The frame, twice as large: the arrow, and its [[reflection]] in the floor below it.

At (54, 87) the floor shows the arrow's head at (89, 33, 33): the floor's 0.1 and the head's red mixed by an F of 0.31,
looking down there. At (70, 46), far off, the floor shows the sky at (68, 75, 95). No floor pixel saw the floor.

## Step 4 · Measured: four mistakes, one of them a crash {background}

@terminal renders/make.out 6-23

@image 130-wrong.png,130-surface.png Left: reflect(-dir, n). Right: the [[reflection]] ray from the hit point, tmin 0.

`reflect(-dir, n)` mirrors the way back to the camera instead of the way in: every [[reflection]] ray went down into the
floor, and 9,890 floor pixels showed the floor's own grey. From the hit point with `tmin` 0, 4,409 floor pixels met the
floor they started on, scattered over the whole floor, and the arrow's [[reflection]] broke up. A constant reflectance of 0.3
in place of Fresnel left the near floor nearly as it was, (87, 33, 33) at (54, 87), and dimmed the far floor from (68,
75, 95) to (52, 56, 68). The layer said nothing of any of them.

@image 130-flat.png A constant reflectance: the far floor darker.

Reading a committed hit's distance, custom index and geometry index when there was none killed the process, in each
of five runs. The
SPIR-V extension says it plainly of each of those reads: "behavior is undefined if there is no current committed
intersection" (`SPV_KHR_ray_query`). Here it was a crash; elsewhere it may be garbage, or nothing.

Then what changed nothing on this frame, against the frame as written:

@terminal renders/make.out 24-59

The [[instance]]'s own index for its custom index drew the arrow as floor and the floor as arrow, with the arrow stored
first; stored floor first it would have passed. Both queries ended at their first hit, the [[reflection]] ray started at
the hit point with `tmin` 0.001 instead of the offset origin, the floor-sees-floor colour changed, and the two guards,
the sky's clamp and the cosine kept at 0 or more: not one pixel changed. Step 5 says what each of those means.

## Step 5 · What the app does, and its mistakes {background}

Lesson 127's app, with: the arrow's bottom level of two geometries; the floor's, a square 6 wide at z -0.6; two
[[instances]], the arrow stored first with custom index 1, stood upright, then the floor with custom index 0; a 128 by
128 frame. The finished app changed one way at a time, through `RunApps` with the reference engine (`renders/variants.py`,
`renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 7 of 7 | |
| `reflect(-dir, n)` | stage 5, 4 of 7 | (54, 87) and (70, 46) dark grey; the mean 0.285 |
| the [[reflection]] ray from the hit point, `tmin` 0 | stage 3 | "The [[reflection]] ray starts at the offset origin" |
| a constant reflectance in place of Fresnel | stage 5, 6 of 7 | (70, 46) rgb(52, 56, 68) |
| a hit's values read when there is none | stage 4, in 5 runs of 5 | the app exited with code 139 |
| the arrow lying flat, not stood upright | stage 5, 6 of 7 | (48, 62) the floor's colour |
| the custom indices left 0 | stage 5, 2 of 7 | the arrow drawn as the polished floor |
| the [[instance]]'s own index for its custom index | stage 5, 1 of 7 | the arrow drawn as floor, the floor as arrow |
| the same, with the floor stored first | passes, 7 of 7 | |
| the camera's rows not flipped | stage 5, 2 of 7 | the picture upside down |
| the pipeline without the set layout | stage 4 | a crash, exit code 139, after `VUID-VkComputePipelineCreateInfo-layout-07988` |
| the [[reflection]] ray from the hit point, `tmin` 0.001, the offset's function written but not called | stage 3 | the same |
| no offset origin in the file: from the hit point, `tmin` 0.001 | stage 3 | the same |
| both queries ended at their first hit | passes, 7 of 7 | |
| the offset origin without its rule near zero | passes, 7 of 7 | |

Two rows show what the order is for: with the arrow stored first, its place in the top level is 0 and the floor's 1,
the other way from their custom indices; stored floor first, a shader that reads the place would pass.

The offset origin is seen only by stage 3. A start at the hit point with `tmin` 0.001 draws the same frame, pixel for
pixel (Step 4): here 0.001 is enough, since every coordinate of the floor is small (Lesson 129 measured where it is not).
What stage 3 finds is the port's truncation of 256 times the normal to a signed integer, a conversion this shader makes
nowhere else: a port written but never called stopped there as well. Six ports written in other ways, adding or
taking away the steps, each drew the reference's frame and passed it; one that truncated to an unsigned integer drew the
same frame and stopped there, since Lesson 129's step count is signed (`renders/ports.out`). From the hit point with
`tmin` 0, stage 3 stops it first; the picture it would have drawn is Step 4's, 4,409 floor pixels seeing the floor.

Two mistakes pass, and three parts of the shader change nothing here. The mistakes: both queries ended at their first
hit, since this GPU found the closest first, in either order of the [[instances]], and another GPU may not; and the
offset's rule near zero left out, since the normal is +z, so only z [[moves]], and every floor point has z -0.6, far
from zero. The parts: the floor's own grey for a [[reflection]] that meets the floor, since none does here; the sky's
clamp, since a direction of length 1 needs none; and the cosine kept at 0 or more, since the camera is above the floor
(Step 4: not one pixel changed without any of them).

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson130/main.cpp` (new) | Lesson 127's app, this scene | 7 |
| `apps/lesson130/shader.comp` (new) | Trace and the camera; then the mirror ray and Fresnel | 8, 9 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. Run `RunApps.bat 130`
(Linux: `./RunApps.sh 130`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app {think}

@job
`main.cpp`, new, from your Lesson 127 app: the same device, set, pipeline and dispatch, with this scene and a 128 by
128 frame. The backdrop becomes a floor 6 wide; there are two [[instances]], the arrow stood upright over the floor and
the floor itself. Its result is the frame in `--out` and exit code 0; anything that fails is logged and ends the program
with another code. Until there is a shader, `RunApps` stops before it runs the app, so for now it only has to build.
`main.cpp` includes the engine headers whose names it uses (`<Module/X.hpp>`, Lesson 05, Step 7),
`../common/WritePng.hpp`, and the standard headers it uses, since an app has no `Pch.hpp`.

@idea
The arrow's bottom level holds it flat, in its own x and y. Standing it up is the [[instance]]'s transform, not new
vertices: a transform's three columns say where the object's x, y and z axes go in the world, so sending object y to
world z stands the arrow up, and object z, which every vertex has at 0, to world -y keeps the turn a proper one. Then a
move down puts its lowest point just above the floor. The figure shows both [[views]]. The arrow is stored first, so that
its place in the top level is not its custom index (Step 5).

@figure upright

@rules
== From Lesson 127
Lesson 127's app, renamed: the log category `Lesson130`, the program `lesson130`, the title "Traced reflections"; a 128 by 128 frame | the checks read a 128 by 128 picture of this scene.
the device, the functions, the build of a list of geometries and its barrier to the compute shader stage, the command pool for the graphics queue's family, the frame and its read-back, the set, the pipeline with the set's [[layout]], the groups and the commands, all as Lesson 127's | the shader is a compute shader with ray queries reading the same two bindings (Step 1). Without the set's [[layout]] in the pipeline, the app crashed: stage 4, code 139, after `VUID-VkComputePipelineCreateInfo-layout-07988` (`renders/variants.out`, lines 411 to 425). The pool's family is checked only by reading it: this GPU has one queue family (Lesson 126, Step 7).
== The scene
the arrow's bottom level as Lesson 127's: two geometries, the head (indices 0, 1, 2) and then the shaft (3, 4, 5 and 5, 4, 6) | the shader colours geometry 0 as the head and geometry 1 as the shaft.
the floor's bottom level: (-3, -3, -0.6), (3, -3, -0.6), (3, 3, -0.6) and (-3, 3, -0.6), the indices 0, 1, 2 and 0, 2, 3 | a square 6 wide: the far floor the check at (70, 46) reads is at y 2.54, beyond the 1.3 of Lesson 127's backdrop.
two [[instances]] by `MakeInstance`, stored in this order: the arrow, custom index 1, its transform's columns x to (2, 0, 0), y to (0, 0, 2), z to (0, -2, 0), and the translation (0, 0, -0.14); then the floor, custom index 0, as it is; both with the default mask, 0xFF | scaled by 2 and stood up: the arrow's object y, -0.18 to 0.18, becomes world z -0.5 to 0.22 after the move, so its lowest point is 0.1 above the floor. Lying flat, the camera saw it thin, and (48, 62) showed the floor, (54, 61, 79): 6 of 7 (lines 162 to 182). The custom indices left 0 drew the arrow as floor: 2 of 7 (lines 183 to 238). Stored arrow first, its place in the top level is not its custom index: a shader that reads the place fails, 1 of 7 (lines 239 to 304), where stored floor first it passed (lines 305 to 314).

@checks `RunApps` stops at stage 3 after this step: there is no `shader.comp` yet.

@hint
Your Lesson 127 app has every function this needs; only the vertices, the [[instances]] and the size change. A transform
here is 16 floats in column-major order, as Lesson 114's `AsInstanceDesc` takes it: the first four are the x column, the
last four the translation and a 1.

@pseudo
from your Lesson 127 app: rename to Lesson130 / "lesson130",
    Arguments("lesson130", "Traced reflections"); W = H = 128
arrow = Lesson 127's bottom level: {head 0, 1, 2}, {shaft 3, 4, 5, 5, 4, 6}
floor = build(BOTTOM, {geometry(fv, 4, {0, 1, 2, 0, 2, 3})}, {2}),
    its vertices the square 6 wide at z -0.6
instances, in this order:
    arrow: customIndex 1, columns (2, 0, 0, 0), (0, 0, 2, 0),
           (0, -2, 0, 0), (0, 0, -0.14, 1)
    floor: customIndex 0, identity
top level = build(TOP, {instances}, {2})
the frame, the set, the pipeline, the dispatch and the end as Lesson 127

@mine

@seen Stages 1 and 2 pass: your engine and your app build. Stage 3 finds no shader in the folder yet; Step 8 writes
`shader.comp`.

## Step 8 · Trace, and the camera {think}

@job
`shader.comp`, new, beside `main.cpp`: a compute shader, one invocation a pixel. A function, `Trace`, takes a ray's
origin, tmin and direction, asks a ray query for the closest hit, and returns what it found: whether there was a hit,
and if so the hit point, the custom index and the geometry index. The main function sends the camera's ray through its
pixel and colours by what `Trace` returns: the sky if nothing, the arrow's head or shaft for custom index 1, and for
now the floor's own dark grey, 0.1, for the floor; Step 9 makes the floor [[reflect]]. Its declarations are Step 1's
contract. The function's name is yours: it is the one place both of the shader's queries go through.

@idea
Two rays a floor pixel, the camera's and the [[reflection]]'s, ask the same question, what is the closest thing along
this ray, so they share one function. The function's one rule is the order: ask whether something was committed before
reading anything about it, since reading a committed hit's values when there is none is undefined behaviour, and here it
crashed (Step 4). The camera is new: it looks down at the floor from above and behind, so its direction is built from
three axes, forward to its target, right across, and up, instead of Lesson 126's straight -z.

@figure trace

@rules
== The shader
`#version 460` and the extension `GL_EXT_ray_query`, required; the group 8 by 8; the declarations of Step 1; the file `shader.comp` beside `main.cpp` | as Lesson 126's shader (Lesson 126, Step 8): the app loads `shader.comp`, counts its groups from the size it declares, and binds the frame at 0 and the scene at 1. Stage 3's third check, "The compute shader traces the camera and [[reflection]] rays", looks for `OpRayQueryInitializeKHR`.
the pixel: the global invocation [[id]]'s x and y; an invocation outside the image returns | 128 is a multiple of 8, so none is outside here: checked only by reading it.
== Trace
one query: `gl_RayFlagsOpaqueEXT` and no other flag, cull mask 0xFF, the origin, tmin and direction given, tmax 100.0; proceeded until it returns false | the closest hit, for both rays. Both ended at their first hit passed (lines 315 to 324), because this GPU found the closest first: another GPU may not.
found: the query committed a triangle. When it did not, return at once, the point, the custom index and the geometry index left at their defaults | "behavior is undefined if there is no current committed intersection" (`SPV_KHR_ray_query`): read anyway, the app crashed with code 139 in 5 runs of 5 (lines 92 to 161).
when found: the point, the origin plus the direction times the committed distance; the committed custom index; the committed geometry index | the distance is along the direction, so the point is on the [[surface]], to within a rounding.
== The camera's ray
the point: (pixel + 0.5) / the image's size, times 2, less 1, in floats | the pixel's centre, from -1 to 1, as Lesson 126's.
the eye (0, -2.4, 0.6); forward, the direction from the eye to (0, 0, -0.4), normalised; right, forward crossed with (0, 0, 1), normalised; up, right crossed with forward | z is up, and the camera looks down along y at the arrow's foot. Right and up are the picture's own axes, each of length 1 and at right angles to forward.
the direction: forward plus (p.x times right, less p.y times up) times 0.57735027, normalised; traced from the eye with tmin 0.001 | a 60-degree field of [[view]], as Lesson 126's k. Less p.y: the image's rows run down while up runs up; with plus, the picture came out upside down, 2 of 7 (lines 357 to 410).
== The colour, for now
no hit: the sky by the direction's z, a weight of z times 0.5 plus 0.5, the colour (0.85, 0.75, 0.6) blended toward (0.2, 0.35, 0.7) by it | z is up here, where Lesson 127's sky used y. The check at (64, 4) expects rgb(126, 135, 167). The reference app clamps the weight to 0 to 1; for a direction of length 1 it is already there, and without the clamp not a pixel changed (`renders/make.out`, case 12).
custom index 1, the arrow: geometry 0 the head, (0.9, 0.2, 0.2); geometry 1 the shaft, (0.9, 0.8, 0.2) | the checks expect rgb(230, 51, 51) at (56, 52) and (48, 62), and rgb(230, 204, 51) at (33, 52).
the floor, custom index 0: for now (0.1, 0.1, 0.1) | a stand-in: the floor's own grey, which Step 9 blends with what it [[reflects]].

@checks Stage 3 stops after this step: two of its checks look for the [[reflection]]'s methods, `reflect` and the offset's conversion to a signed integer, which Step 9 writes. So this step's picture is first seen at Step 9: then the arrow at (56, 52) and (33, 52), the upright head at (48, 62) and the sky at (64, 4) are this step's; if one of them fails, look here first.

@hint
A function can return a `struct`: declare one with a `bool` and the three values, and return it. The query's calls are
Lesson 126's. `cross` and `normalize` are GLSL's. The trap: the defaults must be set before the early return, since a
caller may read them.

@pseudo
#version 460, extension GL_EXT_ray_query : require
local size 8 x 8; the two declarations of Step 1
struct Hit: found, p, object, geom

Trace(o, tmin, d):
    q: rayQueryInitialize(scene, Opaque, 0xFF, o, tmin, d, 100.0)
    while Proceed(q): nothing
    h.found = the committed type is a triangle
    h.p = o; h.object = 0; h.geom = 0
    if not h.found: return h
    h.p = o + d * the committed distance
    h.object = the committed custom index
    h.geom = the committed geometry index
    return h
Sky(d) = mix((0.85, 0.75, 0.6), (0.2, 0.35, 0.7),
             clamp(d.z * 0.5 + 0.5, 0.0, 1.0))
Arrow(geom) = (0.9, 0.2, 0.2) if geom is 0, else (0.9, 0.8, 0.2)

main:
    px, the bounds check and p as Lesson 126's
    eye = (0, -2.4, 0.6); forward = normalize((0, 0, -0.4) - eye)
    right = normalize(cross(forward, (0, 0, 1))); up = cross(right, forward)
    dir = normalize(forward + (p.x * right - p.y * up) * 0.57735027)
    h = Trace(eye, 0.001, dir)
    colour = Sky(dir) if not h.found
             else Arrow(h.geom) if h.object is 1
             else (0.1, 0.1, 0.1)               (until Step 9)
    imageStore(frame, px, (colour, 1.0))

@mine

@seen Stage 3 checks three methods and one passes: the shader starts its queries. The other two are the
[[reflection]]'s, `reflect` and the offset's conversion to a signed integer, which Step 9 writes; until then `RunApps` stops before it
runs the app.

## Step 9 · The mirror ray, and Fresnel {think}

@job
`shader.comp` again: the floor's stand-in grey becomes a [[reflection]]. At a floor pixel, a second ray leaves the hit
point in the mirror direction, starting at Lesson 129's offset origin; what it meets is the colour seen there, the
arrow's head or shaft, the sky, or the floor's own grey; and Schlick's Fresnel blends the floor's 0.1 toward that
colour, by little looking down and by more at grazing angles. Lesson 129's `OffsetRayOrigin` is C++: this step ports it
to GLSL. The [[reflection]] ray is this step's technique, and the check at (54, 87) is one that fails without it:
measured, with the ray sent the wrong way it came out the floor's own grey (`renders/variants.out`, lines 11 to 49);
the offset origin is the other, and stage 3's check on it is the one that sees it.

@idea
The mirror direction keeps the part of the incoming direction along the floor and turns round the part along the
normal. The ray then starts on the [[surface]] it leaves, which is where Lesson 129's trouble was: a point computed as
eye plus direction times distance is on the floor only to within a rounding, and may be just under it. Lesson 129's
answer [[moves]] each coordinate of the point a fixed number of float steps along the normal, by its bits, which is
right at any size of coordinate; with that origin, `tmin` can be 0. How much of the [[reflection]] shows is Step 2's
curve, at the angle between the normal and the way back to the camera.

@figure mirror

@figure fresnel

@rules
== The mirror ray
the normal (0, 0, 1); the direction, GLSL's `reflect` of the camera ray's direction and the normal | the incoming direction mirrored. With `reflect(-dir, n)`, the way back to the camera mirrored, every [[reflection]] ray went into the floor: 4 of 7 (lines 11 to 49). Stage 3's check "The [[reflection]] direction comes from reflect()" looks for that call.
the origin: Lesson 129's offset origin of the hit point along the normal, ported to GLSL, and tmin 0 | from the hit point with tmin 0, 4,409 floor pixels met the floor itself (Step 4). Stage 3's check "The [[reflection]] ray starts at the offset origin" looks for the port's conversion of 256 times the normal to a signed integer (`OpConvertFToS`), which the compiled shader has only when the port is called: from the hit point, with tmin 0 or 0.001, with the port written but not called or not written, stage 3 stopped there (lines 50 to 71, 325 to 346 and 426 to 447). It is the only check that sees the offset: a start at the hit point with tmin 0.001 drew the same frame (Step 4).
the port, each coordinate as Lesson 129's `OffsetRayOrigin` (Lesson 129, Step 8): a magnitude under 1/32 [[moves]] by the normal's component / 65536, added as a number; otherwise by the normal's component times 256, truncated to a signed integer, steps of its bits, added for a positive coordinate and subtracted for a negative one (or, the same, a negative number of steps added) | the same constants and the same rule as the engine's, so the same origin. The count is signed, as Lesson 129's `int32_t` is, because stage 3 looks for that conversion: six ports, adding or taking away, passed and drew the reference's frame, and one that truncated to an unsigned integer drew the same frame but stopped at stage 3 (`renders/ports.out`). The rule near zero is never used here, since only z [[moves]] and z is -0.6: without it all seven passed (lines 347 to 356), so it is checked only by reading it.
traced through `Trace`, as the camera's ray | the closest thing in the mirror direction, by the same rule of reading only what was committed.
what it saw: the sky of its direction if nothing; the arrow's head or shaft for custom index 1; otherwise the floor's own grey, (0.1, 0.1, 0.1) | no floor pixel saw the floor here (`renders/make.out`, line 3), and with the sky in its place not a pixel changed (case 11): checked only by reading it.
== How much shows
F = 0.3 + 0.7 times (1 - c) to the 5th, where c is the cosine between the way back to the camera and the normal, `dot(-dir, n)`, kept at 0 or more | Schlick's Fresnel with F0 = 0.3 (Step 2). The check at (70, 46), the far floor at a grazing angle, expects rgb(68, 75, 95); with a constant 0.3 it came out rgb(52, 56, 68), 6 of 7 (lines 72 to 91). The camera is above the floor, so c is never below 0 here, and without the guard not a pixel changed (`renders/make.out`, case 13).
the floor's colour: (0.1, 0.1, 0.1) blended toward what the ray saw, by F | a dark, polished floor: at (54, 87) F is 0.31 and the head's red shows as rgb(89, 33, 33), the check's colour.

@checks

@hint
GLSL's `floatBitsToInt` and `intBitsToFloat` read a float's bits as an integer and back, each on a `vec3` at once;
`ivec3(256.0 * n)` truncates as Lesson 129's `int32_t` conversion does; `abs`, the comparisons and `?:` choose each
coordinate's rule. `max(x, 0.0)` and `pow(x, 5.0)` for Fresnel, `mix` for the blend. The trap: the steps go the other
way for a negative coordinate, since its bits count up away from zero.

@pseudo
OffsetRayOrigin(p, n), before main:
    of = ivec3(256.0 * n)
    stepped = intBitsToFloat(floatBitsToInt(p) + each component of of,
                             negated where that component of p is < 0)
    each component: p + n / 65536.0 where |p| < 1.0 / 32.0, else stepped

in main's floor branch, in place of Step 8's grey:
    n = (0, 0, 1)
    r = reflect(dir, n)
    rh = Trace(OffsetRayOrigin(h.p, n), 0.0, r)
    seen = Sky(r) if not rh.found
           else Arrow(rh.geom) if rh.object is 1 else (0.1, 0.1, 0.1)
    F = 0.3 + 0.7 * pow(1.0 - max(dot(-dir, n), 0.0), 5.0)
    colour = mix((0.1, 0.1, 0.1), seen, F)

@mine

@seen

# Run it

## Step 10 · Run it {quick}

```
RunApps.bat 130           # Linux: ./RunApps.sh 130
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all five stages, 7 of 7 (11 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and passed; that run predates this lesson's changes (the arrow stored first, the offset's check by its conversion to a signed integer, and the shader [[moved]] out of the folder for you to write), so it has not been repeated on Windows.

@box At work
Renderers trace [[reflections]] where a rasterised [[reflection]] cannot see: what is off screen, behind the camera, or under
an object. They start from the rasterised [[surface]], trace one ray a pixel or fewer, often at a lower resolution, and
denoise; rough [[surfaces]] scatter their [[reflection]] rays and need more of them. The shading of what a [[reflection]] ray hits
is usually simpler than the camera's, since only a share of it shows.
@end

# Where this shows up next

- [Lesson 131](lesson:131) is traced ambient occlusion.
