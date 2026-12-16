lesson: 100
title: Dynamic state
emoji: 🎛
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each tested.
shape: 4

# Warm-up

One fixit from Lesson 99, about ten minutes. A colleague's variant list gives a pipeline to a material that asks for a
contradiction. Before you open a hint, say what the canonical form of "wet and dry" is when rain is off, and
whether that form breaks a rule.

@fixit 99a

# Before you start

@outcome
State a draw sets for itself instead of a pipeline fixing it: the cull mode, the front face, the topology and the depth
tests, so that one pipeline does the work of many. Measured first, on the course's GPU: one pipeline against four
static ones, a mirrored object, and what the validation layer says when a value is missing or set against a pipeline
that fixes it. Then `DynamicState.cpp`: what the device supports, the front face a mirror needs, a record of what a
command buffer has set, and six states a draw sets for itself. 9 tests, four of which need a GPU.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Fixed in the pipeline, or set at draw time {background}

**What it is for.** A leaf with both sides showing, a statue and its mirror image, an overlay that ignores depth: they
can share their shaders and differ only in how their triangles are culled and depth-tested.

**Where it sits.** A pipeline is one Vulkan object holding every fixed choice of a draw, bound in the command buffer
before the draws that use it ([Lesson 21](lesson:21#step-1), Step 1). Each combination of those choices is another
pipeline ([Lesson 99](lesson:99#step-2), Step 2, counted them). The six this lesson [[moves]] out of the pipeline:

| State | What it decides | Taught in |
|---|---|---|
| cull mode | which triangles are thrown away: none, the backs, the fronts | [Lesson 21](lesson:21#step-17), Step 17 |
| front face | which order of corners on the screen, clockwise or counter-clockwise, is the front | [Lesson 08](lesson:8#step-4), Step 4 |
| topology | how the vertices are cut into primitives: a triangle list, a line list | [Lesson 22](lesson:22#step-1), Step 1 |
| depth test | whether a fragment is compared with the depth stored at its pixel | [Lesson 21](lesson:21#step-19), Step 19 |
| depth write | whether a fragment that passes stores its depth | [Lesson 21](lesson:21#step-19), Step 19 |
| compare op | the comparison: `LESS` keeps a nearer fragment, `GREATER` a farther one | [Lesson 21](lesson:21#step-19), Step 19 |

A pipeline can list a state as {{dynamic|dynamic state|dynamic state,dynamic states|A state a pipeline lists as dynamic fixes no value: a vkCmdSet... command recorded in the command buffer gives the value for the draws after it.}}: then it fixes no value for it, and a command recorded in the command buffer
gives the value for the draws after it. `vkCmdSetCullMode(cmd, VK_CULL_MODE_BACK_BIT)` is one such command; each state
has its own `vkCmdSet...`. The viewport and the scissor are dynamic already in every pipeline FRG's builder makes
([Lesson 21](lesson:21#step-20), Step 20). The six above became core in Vulkan 1.3; the extension
`VK_EXT_extended_dynamic_state3` adds most of the rest, each with a feature of its own.

@figure static_dynamic

## Step 2 · Measured: one pipeline, every face {background}

Two triangles: A, its corners listed one way round, and B, the other way. One pipeline with the cull mode and the front
face dynamic, set before the draws, four ways; then culling the back with x multiplied by -1, a mirror. The program is
`renders/measure100.cpp`, built and run by `renders/make.py` (what it printed is in `renders/make.out`, and the layer's
whole messages are in `renders/words.out`), on the course's GPU, lavapipe (a software GPU), with validation layer
1.4.357. The program's own messenger counts what the layer reports:

@terminal renders/make.out 1-26

The first lines say what the device offers: Vulkan 1.4, so the six states are core, and the third extension.

Each number after `pixels` is how many pixels of the 64 x 64 picture that triangle covered. Culling nothing drew both
triangles. Culling the back removed A with the front counter-clockwise, and B with it clockwise. Mirrored, the two
swapped:

@figure mirror

A mirror reverses the order of a triangle's corners on the screen, so to cull a mirrored object as it was meant, its
front face is turned round. With the front face dynamic, that is one command before its draws, not a second pipeline.

## Step 3 · Measured: four static pipelines for the same {background}

The four unmirrored ways again, each with a pipeline that fixes them:

@terminal renders/make.out 27-40

The pixels are Step 2's, way for way. Four pipelines did what one did, and each is compiled, kept and looked up.

## Step 4 · Measured: a value for a state the pipeline fixes {background}

A pipeline that fixes the cull mode, `BACK`, and `vkCmdSetCullMode(NONE)` recorded after it was bound:

@terminal renders/make.out 41-49

Each case drew twice and got two errors, both VUID 08608 (the program prints each kind once a case). The rule: no state
the bound pipeline fixes may be set since it was bound. The layer's whole message (`renders/words.out`; the handles in
your own run may differ):

@terminal renders/words.out 3-3

The first case's messenger returns `VK_FALSE`, which lets a reported call go on: lavapipe drew both triangles, with the
value set, not the pipeline's. The result is undefined: another GPU may draw something else. The second case's returns
`VK_TRUE`, as the tests' messenger does: the layer left out each draw it reported, and nothing was drawn.

## Step 5 · Measured: when a value is missing {background}

Recorded, never submitted, the layer watching:

@terminal renders/make.out 50-78

- **Not set.** A draw with a dynamic state that has no value is an error, one VUID a state: 07840 the cull mode, 07841
  the front face, 07842 to 07845 the topology, depth test, depth write and compare op, 07831 and 07832 the viewport and
  the scissor. Each one's rule says the `vkCmdSet...` "must have been called and not subsequently [[invalidated]] in
  the current command buffer prior to this drawing command". The layer's message for the cull mode:

@terminal renders/words.out 13-14

- **Set before the bind.** No error: the value belongs to the command buffer, not to the pipeline.
- **Another command buffer.** Values set in one count for nothing in the next: 07840 again.
- **A static pipeline between.** Both set, a pipeline that fixes them bound and drawn, the dynamic one bound again:
  07840; with only the cull mode set again, 07841. The specification's section on dynamic state says a value "persists
  for the lifetime of the command buffer, or until modified by another dynamic state setting command, or made invalid by
  binding a pipeline in which that state is statically specified" (Vulkan-Docs 1.4.357). The layer says so too:

@terminal renders/words.out 59-63

@details Deeper: what the layer reported, and when
The layer (1.4.357) reported the front face only once the cull mode culled (BACK: 07841; NONE: nothing). It reported the
depth write and compare op in the one case that set the depth test on; no case here sets it off. The registry's 07844
and 07845 hold only when "the current value of depthTestEnable is VK_TRUE".
With nothing set, it read the topology as a point list and added 10748, about a point list drawn by a vertex shader
that writes no point size.
@end

## Step 6 · Measured: five more states at draw time {background}

The topology, on a device made with `VK_EXT_extended_dynamic_state3` and on one without; the polygon mode, from that
extension; then the depth test, write and compare op, each with two triangles at the same place:

@terminal renders/make.out 79-119

- **The topology.** As a line list, the triangle's 3 vertices made one line, 20 pixels. With the extension, whose
  `dynamicPrimitiveTopologyUnrestricted` lavapipe has, any topology is allowed. Without it, the layer reported 07500:
  the topology set must be of the pipeline's class, and lines are not triangles.
- **The polygon mode.** `LINE` drew the outline, 76 pixels, where `FILL` drew 200.
- **The depth test.** On, the far triangle hid behind the near one; off, it was drawn over it, as an overlay is.
- **The depth write.** On, the first triangle stored its depth and the farther one failed against it. Off, the depth
  stayed the clear value, 1, so the farther one passed and was drawn over it: a decal is drawn so, tested against
  the scene, its depth not kept.
- **The compare op.** `ALWAYS` for the first triangle, then `GREATER` for the farther one: 0.8 is greater than 0.5, so
  it passed. Set between two draws, the compare op changed for the second only.

## Step 7 · What the framework decides {background}

- **Ask first** (Step 9): the device's version, for the core states; the third extension, its polygon mode, and
  whether any topology is allowed.
- **The mirror, worked out** (Step 10): whether a transform mirrors, and the front face it then needs.
- **A record of what a command buffer has set** (Step 11), checked before a draw: Step 5's missing values and Step 4's
  states set against the pipeline.
- **Six states a draw sets for itself** (Step 12), listed for a pipeline built for them and recorded together.

# Part 2 · Where the code goes

## Step 8 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Pipelines/DynamicState.cpp` (new) | the support; the mirror; the record; the six states | 9 to 12 |

`Pipelines/DynamicState.hpp` is given, with `DynamicStateSupport`, `DynamicStateTracker`, `StencilState` and
`DrawState`. The new file starts as every `.cpp` of FRG does: the module's `Pch.hpp` (the standard library), then its
own header. Its definitions go inside the module's namespace, `FRG::Pipelines`. It uses nothing from another module of
FRG, so it needs no `using namespace` line. Run `TestEngine.bat 100` from the `frg` folder before writing anything. All
9 tests wait:

@terminal sim/step-0.txt 4-25

# Part 3 · Build it

## Step 9 · What the device supports {quick sim=9} `DynamicStateSupport QueryDynamicState(VkPhysicalDevice physical);`

`QueryDynamicState` reports what a physical device supports of dynamic state in a `DynamicStateSupport`, four
`bool`s. It asks three things:

- the device's own version, `apiVersion` of the `VkPhysicalDeviceProperties` that `vkGetPhysicalDeviceProperties`
  fills: at 1.3 or later the six states are core;
- its extensions, from `vkEnumerateDeviceExtensionProperties`, called once for the count and once for the list
  ([Lesson 10](lesson:10#step-23), Step 23's two calls);
- the extension's feature and property, each in a structure of the extension's own, put in the `pNext` of the
  structure a query fills ([Lesson 06](lesson:6#step-5), Step 5, the `pNext` chain). A **feature** is something the
  device can be asked to switch on; it comes from `vkGetPhysicalDeviceFeatures2`. A **property** is a fact about the
  device; it comes from `vkGetPhysicalDeviceProperties2`.

Here `device` is an FRG `Device`, and `PhysicalHandle()` its physical device:

```
DynamicStateSupport s = QueryDynamicState(device.PhysicalHandle());
                               // s.core13: true: the device is Vulkan 1.4
                               // s.extension3, s.polygonMode, s.topologyUnrestricted: true
```

**The contract.** `core13` is the device's `apiVersion` at least `VK_API_VERSION_1_3`; `extension3` is
`VK_EXT_extended_dynamic_state3` found by name. Only with the extension, `polygonMode` is its
`extendedDynamicState3PolygonMode` feature and `topologyUnrestricted` its `dynamicPrimitiveTopologyUnrestricted`
property; without it, both stay false and the extension's structures are not asked for. Nothing can fail.

@byhand
Q: The device's `apiVersion` is 4211006: major 1, minor 4, patch 318, packed as [Lesson 05](lesson:5#step-2), Step 2, shows. `VK_API_VERSION_1_3` is 4206592. Is `core13` true?
A: Yes: 4211006 is at least 4206592. Any 1.2, whatever its patch, packs below 1.3's number.
Q: A version that asks for the extension's structures without looking for the extension first. What changes here?
A: Nothing: lavapipe has the extension, and every test passes (`renders/mutations.out`, "support: structures chained without it (passes)"). The specification allows an extension's structures only for a device that lists it, so this is checked only by reading your code.
Q: A version that never reads the property. What does the trace's last line give, and what do the tests say?
A: `s.topologyUnrestricted` false, the others true. "The support is what Vulkan reports for it" fails, and the topology test is skipped: it needs the property ("support: unrestricted never read").

**Also required.** Value-initialise each structure (`{}`) and set its `sType`: the query follows every `pNext`, so the
last one must be null.

@details Need a reminder? Two calls for a list, and the pNext chain
Vulkan's lists are asked for twice ([Lesson 10](lesson:10#step-23), Step 23): the first call, with a null array, writes
the count; the second fills an array of that size. A structure a query fills may point, in its `pNext`, at another
structure, each with its own `sType` ([Lesson 06](lesson:6#step-5), Step 5): with `extra`'s address in
`features.pNext`, `vkGetPhysicalDeviceFeatures2(physical, &features)` fills both `features` and `extra`.
@end

@details Deeper: why the device's version, and not only the instance's
Each of Step 12's commands needs one of three things (`VUID-vkCmdSetCullMode-None-08971` and the same for each
command): the `extendedDynamicState` feature, the `shaderObject` feature, or an instance made for Vulkan 1.3 or later.
FRG's instance always is: it refuses to start below 1.3 ([Lesson 05](lesson:5#step-1), Step 1). The specification also
forbids using a physical device in a command of a core version that device does not support (Vulkan-Docs 1.4.357, "Valid
Usage for Newer Core Versions"), so the device's own version is the question left.
@end

**Write** `QueryDynamicState`, the first function of `DynamicState.cpp`.

@mine

@seen One passes: the support. The topology test waits for Step 12's functions.

## Step 10 · The mirror {quick sim=10} `bool Mirrors(std::span<const float, 16> transform) noexcept;   VkFrontFace FrontFaceFor(VkFrontFace modelFront, bool mirrors) noexcept;`

`Mirrors` says whether a 4 x 4 transform mirrors what it draws; `FrontFaceFor` gives the front face to draw it with.

The {{determinant|determinant|determinant,determinants|One number worked out from the nine of a 3 x 3 matrix; negative when the matrix mirrors.}} of a 3 x 3 matrix is one number worked out from its nine. For a scaling it is the
three factors multiplied: by 2, 3 and 4 it is 24; by -1, 1 and 1, a mirror of x, it is -1. Negative means a mirror;
0, an [[axis]] flattened to nothing. With the nine named by rows, `a b c`, `d e f`, `g h i`, it is
a (e i - f h) - b (d i - f g) + c (d h - e g).

Only the upper 3 x 3 of the transform turns, scales and mirrors; the translation plays no part. The 16 floats are
stored column by column: element (row r, column c) is `transform[c * 4 + r]`.

@figure determinant

```
std::array<float, 16> flip = {-1, 0, 0, 0,  0, 1, 0, 0,  0, 0, 1, 0,  5, -3, 2, 1};
                                         // flip: x times -1, then moved by (5, -3, 2); stored column by column
bool mirrored = Mirrors(flip);           // mirrored: true: the determinant of its upper 3 x 3 is -1
VkFrontFace front = FrontFaceFor(VK_FRONT_FACE_COUNTER_CLOCKWISE, mirrored);
                                         // front: VK_FRONT_FACE_CLOCKWISE
```

**The contract.** `Mirrors` is true when the determinant of the upper 3 x 3 is below 0; 0 is no mirror. `FrontFaceFor`
returns `modelFront` when the transform does not mirror, and the other of the two front faces when it does.

Further cases, each a test's (every scaling carries the translation (5, -3, 2)):

| The transform | Determinant | `Mirrors` |
|---|---|---|
| scaled by 1, 1, 1 | 1 | false |
| scaled by 1, 2, -0.5 | -1 | true |
| scaled by -1, -1, 1 | 1 | false: a half turn |
| scaled by -1, -1, -1 | -1 | true |
| scaled by 1, 1, 0 | 0 | false: flattened, not mirrored |
| 90 degrees about z: `{0, 1, 0, 0,  -1, 0, 0, 0,  0, 0, 1, 0,  0, 0, 0, 1}` | 1 | false |
| x and y exchanged: `{0, 1, 0, 0,  1, 0, 0, 0,  0, 0, 1, 0,  0, 0, 0, 1}` | -1 | true: a mirror across x = y |

@byhand
Q: The rotation of the table. Read its rows `a b c`, `d e f`, `g h i`, and work out the determinant.
A: 0 -1 0, 1 0 0, 0 0 1. The determinant is 0 - (-1)(1 x 1 - 0) + 0 = 1: no mirror.
Q: A version that reads row 0 as `m[0]`, `m[1]`, `m[2]`, the first column. What does it say of the rotation?
A: That it mirrors: its row 0 becomes 0 1 0, and the determinant -1. The rotation and the exchange of x and y differ only in the sign of `m[4]`, and this version never reads it. "A transform mirrors when the determinant of its upper 3 x 3 is negative" fails ("mirrors: one column wrong").
Q: A version that returns whether x's scale, `m[0]`, is negative. Which three rows go wrong?
A: Scaled by 1, 2, -0.5 and x and y exchanged, judged no mirror (their `m[0]` is 1 and 0), and the half turn, judged a mirror. The same test fails ("mirrors: sign of x only").

**Also required.** `noexcept` on both definitions, as the header declares them: a promise that the function cannot
throw, written on the definition as on the declaration. cl refuses a definition without it (MSVC 19.51):
`error C2382: 'FRG::Pipelines::Mirrors': redefinition; different exception specifications`.

@details Need a reminder? std::span with a fixed size
`std::span<const float, 16>` is a [[view]] of 16 floats someone else owns: a `std::array<float, 16>` converts to it, and
it is indexed as the array is, `transform[4]`.
@end

**Write** `Mirrors` and `FrontFaceFor`.

@mine

@seen Three pass now: the support, the mirror and the front face.

## Step 11 · The record of a command buffer {think sim=11} `void BindPipeline(std::span<const VkDynamicState> dynamicStates);   void Set(VkDynamicState state);   std::vector<std::string> CheckDraw() const;`

A `DynamicStateTracker` is kept beside one command buffer as it is recorded: one tracker a command buffer.
`BindPipeline` notes a pipeline bound, with the states it leaves dynamic; `Set` notes a `vkCmdSet...` recorded for one
state; `CheckDraw` says what is wrong with a draw recorded now, one sentence a problem. It records which states were
set, not their values.

Before a draw come Step 5's question (has every dynamic state a value?) and Step 4's (was a state set since the bind
that this pipeline fixes?). Each forgets at its own moment, so the header keeps a list for each, beside `bound_` and
`dynamic_`: `valid_`, the states set in this command buffer and not made invalid since; `sinceBind_`, those set
since the pipeline was bound.

@figure tracker_record

```
std::array<VkDynamicState, 2> two = {VK_DYNAMIC_STATE_CULL_MODE, VK_DYNAMIC_STATE_FRONT_FACE};
DynamicStateTracker t;                   // t.CheckDraw(): "no pipeline is bound"
t.BindPipeline(two);                     // t.CheckDraw(): two lines, the cull mode's (07840) and the front face's (07841)
t.Set(VK_DYNAMIC_STATE_CULL_MODE);       // t.CheckDraw(): one line, the front face's
t.Set(VK_DYNAMIC_STATE_FRONT_FACE);      // t.CheckDraw(): empty
t.BindPipeline({});                      // a pipeline with every state static: t.CheckDraw(): empty
t.BindPipeline(two);                     // t.CheckDraw(): the same two lines as after the first bind
```

The first of those lines is `VK_DYNAMIC_STATE_CULL_MODE is dynamic in the bound pipeline and has no value set
(VUID-vkCmdDraw-None-07840)`. And a state set against a pipeline that fixes it:

```
DynamicStateTracker s;
s.BindPipeline({});                      // every state static
s.Set(VK_DYNAMIC_STATE_CULL_MODE);       // s.CheckDraw(): one line:
// "VK_DYNAMIC_STATE_CULL_MODE was set, but the bound pipeline has it static (VUID-vkCmdDraw-None-08608)"
```

**The contract.** A bind keeps the new pipeline's dynamic states, takes out of `valid_` every state it fixes, and
empties `sinceBind_`; a set adds its state to `valid_` and to `sinceBind_`, once each. `CheckDraw` gives "no pipeline is
bound" alone when none is; otherwise one line for each dynamic state missing from `valid_`, then one for each state of
`sinceBind_` the pipeline fixes, in those two forms.

A state is named by its enumerator for the eight Step 5 measured, and its missing line ends with the VUID the layer gave
it; any other state is "dynamic state" and its number, with no VUID. Further cases, each a test's but the last:

| What the tracker saw | `CheckDraw()` |
|---|---|
| both of `two` set, then `BindPipeline(two)` | empty: a value set before the bind counts (Step 5) |
| both set, `BindPipeline` of a pipeline with only the cull mode dynamic, then `BindPipeline(two)` | one line, the front face's (07841): the cull mode's value survived |
| `BindPipeline({})`, the cull mode set twice | one 08608 line: set twice is one state set |
| the same, then `BindPipeline({})` again | empty: nothing set since this bind |
| `BindPipeline(DrawStateDynamics())`, nothing set | six lines, 07840 to 07845 |
| the viewport and the scissor dynamic, not set | two lines, 07831 and 07832 |
| the line width dynamic, not set | `dynamic state 2 is dynamic in the bound pipeline and has no value set` |

No test passes a ninth state, so its form is checked only by reading your code ("name: another state without its
number (passes)").

@byhand
Q: A version whose bind empties `valid_` whatever the new pipeline leaves dynamic. What do the first two rows give?
A: Two lines each, 07840 and 07841, where the right answers are none and one. Two tests fail ("bind: everything [[invalidated]]").
Q: No pipeline bound, and the cull mode set. A version that goes on after "no pipeline is bound"?
A: Two lines: "no pipeline is bound", then the cull mode's 08608 line. The tests only look for "no pipeline", so all pass: checked only by reading ("check: no pipeline, then the rest too (passes)").
Q: A pipeline with only the cull mode dynamic, nothing set, and the front face set. Which line comes first?
A: The cull mode's missing value (07840), then the front face's 08608. No test has both at once, so the order is checked only by reading ("check: the 08608 lines first (passes)").

@details Need a reminder? std::find and std::erase_if
`std::find(v.begin(), v.end(), x)` (`<algorithm>`) returns `v.end()` when `x` is not in `v`. `std::erase_if(v, pred)`
(C++20) removes from a vector every element for which `pred` returns true. A `switch` with a `default` gives one result
for each listed value and another for the rest.
@end

@details Deeper: what the record does not check
It knows no values, so it cannot check Step 6's 07500, a topology of another class: the header leaves that to the
caller who sets one. Nor can it see that the depth test is off, when 07844 and 07845 ask nothing of the depth write and
the compare op: it asks for every dynamic state of the pipeline, more than the layer did in Step 5, and a caller that
draws with Step 12's `RecordDrawState` sets all six anyway.
@end

**Write** the three functions, with [[helpers]] of your own in an unnamed namespace above them (`namespace { ... }`:
what is in it only this file can see).

@nudge
A bind and a set each change the lists. Which list does each one add to, and which does a bind take from?

@nudge
Before a draw, which list do you walk to find a missing value, and which to find a state set against the pipeline?

@nudge
Two `switch`es over the eight states: what does each give for any other state?

@mine

@seen Six pass now. The three that draw wait for Step 12.

## Step 12 · Six states a draw sets {quick sim=12} `std::array<VkDynamicState, 6> DrawStateDynamics() noexcept;   void RecordDrawState(VkCommandBuffer cmd, const DrawState& state, DynamicStateTracker* tracker = nullptr);`

`DrawStateDynamics` is the list a pipeline built for a `DrawState` gives as its dynamic states (with Lesson 21's
`AddDynamicState`). `RecordDrawState` records a `DrawState`'s six commands, `vkCmdSetCullMode`, `vkCmdSetFrontFace`,
`vkCmdSetPrimitiveTopology`, `vkCmdSetDepthTestEnable`, `vkCmdSetDepthWriteEnable` and `vkCmdSetDepthCompareOp`, each
given the command buffer and one value; the enables take a `VkBool32`, `VK_TRUE` or `VK_FALSE`. The two lists must
agree, or a draw meets Step 5's errors or Step 4's. Here `cmd` is a command buffer being recorded:

```
DynamicStateTracker tracker;
tracker.BindPipeline(DrawStateDynamics());   // tracker.CheckDraw(): six lines, 07840 to 07845
DrawState state;                             // state: cull BACK, front CCW, triangle list, depth test and write on, LESS
state.frontFace = FrontFaceFor(VK_FRONT_FACE_COUNTER_CLOCKWISE, true);   // state.frontFace: CW, for a mirror
RecordDrawState(cmd, state, &tracker);       // tracker.CheckDraw(): empty
```

**The contract.** `DrawStateDynamics` is `CULL_MODE`, `FRONT_FACE`, `PRIMITIVE_TOPOLOGY`, `DEPTH_TEST_ENABLE`,
`DEPTH_WRITE_ENABLE`, `DEPTH_COMPARE_OP` (each `VK_DYNAMIC_STATE_...`), in that order. `RecordDrawState` records all
six, each from its own field, every time; given a tracker, it calls its `Set` for each state of `DrawStateDynamics()`.

A `DrawState` may also hold a stencil: `state.stencil` is a `std::optional<StencilState>`, empty by default. Holding
one, `RecordDrawState` passes it, with the tracker, to `RecordStencilState`, given in the header: it records the
stencil test's commands and notes the five states of `StencilStateDynamics()`. Further cases:

| The call | The tracker afterwards |
|---|---|
| a stencil in the state, a tracker bound to the six and the stencil's five | `CheckDraw()` empty |
| no tracker, `nullptr` | the recording runs without an error; nothing noted |

@byhand
Q: The same stencil state, recorded with a tracker bound to the six only. What does `CheckDraw` give?
A: Five 08608 lines, one for each stencil state, each named by its number: dynamic state 1000267010 (the stencil test enable), 1000267011 (the stencil op), 6, 7 and 8 (the compare mask, the write mask, the [[reference]]). The pipeline has the stencil states static.
Q: A version that never tells the tracker. What does the trace's last comment become?
A: Six lines, 07840 to 07845, though all six were recorded. "One pipeline draws an object and its mirror image with the same faces culled" fails, as it checks the tracker after its draws, and so does the stencil test ("record: tracker not told").
Q: A version that leaves out the stencil call. The first row?
A: Five lines, each "dynamic state N is dynamic in the bound pipeline and has no value set": the stencil's values were never recorded. "A stencil state set at draw time masks the next draw" fails ("record: stencil never recorded").
Q: A version that takes the depth write from `state.depthTest`. Which of Step 6's cases does the tests' write-off draw turn into?
A: Write on, as in Step 6's "write on, LESS for both": the farther triangle fails against the nearer one. "One pipeline draws ..." fails (`renders/mutations.out`, "record: depth write from the test"). The tracker keeps no values, so no trace here can show it.

No test depends on the order of `DrawStateDynamics`, so the order is checked only by reading your code ("dynamics:
another order (passes)").

@details Need a reminder? std::optional
`std::optional<T>` (`<optional>`) is either empty or holds one `T`. `if (x)` asks whether it holds one, and `*x` is
the `T` it holds; reading `*x` when it is empty is undefined.
@end

**Write** `DrawStateDynamics` and `RecordDrawState`.

@mine

@seen All 9.

# Run the tests

## Step 13 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 100
TestEngine.bat 100 upto
```

@tests
The support is what Vulkan reports for it | support
A transform mirrors when the determinant of its upper 3 x 3 is negative | mirrors
A mirrored object's front face is turned round | front face
A dynamic state with no value is reported with its VUID; set before or after the bind, it is not | not set
A pipeline that has a state static makes an earlier value of it invalid | made invalid
A value set for a state the bound pipeline has static is reported | 08608
One pipeline draws an object and its mirror image with the same faces culled | one pipeline
A stencil state set at draw time masks the next draw | stencil
A topology set at draw time is the one drawn | topology

**Done when** all 9 pass, and `TestEngine.bat 100 upto` passes too. Four need a GPU, and the topology test also needs
`VK_EXT_extended_dynamic_state3` with its `dynamicPrimitiveTopologyUnrestricted`; elsewhere they are skipped, and say
so.

@details Deeper: how the tests themselves were tested
36 wrong versions of the [[reference]] engine's code for this lesson, each one mistake against a rule of Steps 9 to 12,
were run through `TestEngine.bat 100` (`renders/mutations.py`, `renders/mutations.out`). 31 fail at least one test.
The other 5 break rules no test of this lesson can see, and the steps say "checked only by reading" at each: the
structures asked for without the extension, a ninth state's name, what comes with "no pipeline is bound", and the two
orders.
@end

@box At work
Engines that draw many materials keep their pipeline counts down this way: culling for two-sided materials,
the front face for mirrored [[instances]], depth for overlays and decals are set per draw, and the pipelines differ
only where the shaders do. A GPU that cannot change a state cheaply may compile [[variants]] behind the scenes; that
is how drivers are described, not something measured here, where nothing was timed.
@end

# Where this shows up next

- [Lesson 101](lesson:101) goes further: shader objects, with no pipeline at all, and pipeline libraries. Its
  `RecordState` sets Step 12's six with every other state a draw needs.
