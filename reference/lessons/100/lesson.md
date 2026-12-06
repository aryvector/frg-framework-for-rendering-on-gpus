lesson: 100
title: Dynamic state
emoji: 🎛
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each tested.

# Warm-up

One fixit from Lesson 99, about ten minutes. A colleague's variant list gives a pipeline to a material that asks for a
contradiction. Before you open a hint, say what the canonical form of "wet and dry" is when rain is off, and whether that
form breaks a rule.

@fixit 99a

# Before you start

@outcome
State a draw sets for itself instead of a pipeline fixing it: the cull mode, the front face, the topology and the depth
tests, set by the command buffer before each draw, so that one pipeline does the work of many. Measured first, on the
course's GPU: one pipeline against four static ones, a mirrored object, what the layer says when a value is missing, set
early, or set for a state the pipeline fixes, and five more states set at draw time. Then `DynamicState.cpp`, in the
framework's Pipelines module: what the device supports, the front face a mirror needs, a record of what a command
buffer has set, and the six states a draw sets for itself.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Fixed in the pipeline, or set at draw time {background}

@figure static_dynamic

Everything a graphics pipeline is built with is fixed in it: Lesson 99 counted the pipelines a few on-and-off features
make. Some of that state has nothing to do with the shaders: whether back faces are culled, which winding is the front,
whether the depth test runs. A pipeline can list such states as **dynamic**; then it fixes nothing about them, and a
`vkCmdSet...` command recorded in the command buffer gives the value for the draws that follow. The viewport and the
scissor have been dynamic in every pipeline FRG's builder makes since [Lesson 21](lesson:21) (a test that builds its own
pipeline by hand may still fix them). In Vulkan 1.3, the cull mode, the front
face, the topology and the depth and stencil tests can be too: they came with `VK_EXT_extended_dynamic_state` and its
second part, and are core now. `VK_EXT_extended_dynamic_state3` adds most of the rest, each with a feature of its own.

## Step 2 · Measured: one pipeline, every face {background}

Two triangles: A, its corners listed one way round, and B, the other way. One pipeline with the cull mode and the front
face dynamic, both set before the draws, four ways; then culling the back with x multiplied by -1, a mirror
(`renders/measure100.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`). Every
measurement of this lesson was made with validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan
1.4.318), the course's GPU; the program's own messenger counts what the layer reports:

@terminal renders/make.out 1-26

@figure mirror

The first lines are what the course's GPU offers: Vulkan 1.4, so the states of the first two extensions are core; the
third extension, with its polygon mode and any topology; one of its features, the sample locations, it lacks.

Culling nothing drew both, whichever way round the front was. Culling the back with the front counter-clockwise
removed A; with the front clockwise, B. Mirrored, the two swapped:
the front counter-clockwise now removed B. A mirror reverses the order of every triangle's corners on the screen, as
Lesson 08, Step 4 showed with a cube; to cull a mirrored object as it was meant, its front face is turned round. With
the front face dynamic, that is one command before its draws, not a second pipeline.

## Step 3 · Measured: four static pipelines for the same {background}

The four unmirrored ways of Step 2 again, each with a pipeline that fixes them:

@terminal renders/make.out 27-40

The pixels are the same as Step 2's, way for way. Four pipelines did what one did; with the depth test and the topology
as well, the static count multiplies again, and each pipeline is compiled, kept and looked up.

## Step 4 · Measured: a value for a state the pipeline fixes {background}

A pipeline that fixes the cull mode, BACK, and `vkCmdSetCullMode(NONE)` recorded after it was bound:

@terminal renders/make.out 41-49

Each case: two draws, two errors, and the one kind printed (the program prints each kind once a case): 08608 at each
draw. The layer (1.4.357) reported 08608: "there must not have been any calls to dynamic state setting commands for any
state specified statically in the VkPipeline object bound ..., since that pipeline was bound". In its own words: the
pipeline
"doesn't set up VK_DYNAMIC_STATE_CULL_MODE, but since the vkCmdBindPipeline, the related dynamic state commands
(vkCmdSetCullMode) have been called in this command buffer" (`renders/words.out`).

In the first case the program's messenger returns `VK_FALSE`, which lets a reported call go through, and the course's
GPU drew both triangles: it used the value set, not the pipeline's. That is one GPU's answer to an invalid command
buffer; another may draw something else. The second case is the same with the messenger returning `VK_TRUE`, as the
tests' messenger does: the layer then leaves out each draw it reported, and nothing was drawn, A 0, B 0.

## Step 5 · Measured: when a value is missing {background}

Recorded, never submitted, the layer watching:

@terminal renders/make.out 50-78

- **Not set**: a draw with a dynamic state that has no value is an error, one VUID a state: 07840 the cull mode, 07841
  the front face, 07842 to 07845 the topology and the three depth states, 07831 and 07832 the viewport and the scissor.
  Each one's words, in the 1.4.357 registry: it "must have been called and not subsequently [[invalidated]] in the
  current command buffer prior to this drawing command". The layer's own words say it plainly:
  "VK_DYNAMIC_STATE_CULL_MODE state is dynamic, but the command buffer never called vkCmdSetCullMode".
- **Not every one at once**: the layer (1.4.357) reported the front face only once the cull mode was set to one that
  culls: with the cull mode unset, or set to `NONE`, it said nothing of the front face, although 07841's words do not
  depend on the cull mode. The depth write and the compare op it reported only with the depth test set on, and there
  07844 and 07845 say so themselves: they hold when "the current value of depthTestEnable is VK_TRUE". With nothing
  set, it read the topology as `VK_PRIMITIVE_TOPOLOGY_POINT_LIST` ("the bound topology is set to
  VK_PRIMITIVE_TOPOLOGY_POINT_LIST") and added 10748, a point list drawn by a vertex shader that writes no point size.
- **Set before the bind**: no error. The value belongs to the command buffer, not to the pipeline.
- **Another command buffer**: values set in one count for nothing in the next; 07840 again.
- **A static pipeline between**: both set, a pipeline that fixes them bound and drawn, the dynamic one bound again and
  drawn with nothing set: 07840; with only the cull mode set again, 07841. The layer's message gives the reason: the
  static pipeline's bind "didn't have VK_DYNAMIC_STATE_CULL_MODE and [[invalidated]] the prior vkCmdSetCullMode call". The
  specification's section on dynamic state says a value "persists for the lifetime of the command buffer, or until
  modified by another dynamic state setting command, or made invalid by binding a pipeline in which that state is
  statically specified" (its words in Vulkan-Docs 1.4.357), and that is the "subsequently [[invalidated]]" of those
  VUIDs: after such a bind, set the values again.

## Step 6 · Measured: five more states at draw time {background}

A triangle-list pipeline with its topology dynamic, set to `LINE_LIST`, on a device with
`VK_EXT_extended_dynamic_state3` and on one without; the polygon mode, from that extension; the depth test, with a near
triangle drawn before a far one; and the depth write and the compare op, the test on, a triangle drawn and then a
farther one at the same place:

@terminal renders/make.out 79-119

- **The topology**: drawn as a line list, the triangle's 3 vertices made one line, 20 pixels. With the extension, whose
  `dynamicPrimitiveTopologyUnrestricted` the course's GPU has, any topology is allowed; without it, the layer (1.4.357) reported
  07500: the topology set must be "of the same topology class" as the pipeline's, and lines are not triangles. With
  the program's messenger returning `VK_FALSE` the GPU drew the line all the same; returning `VK_TRUE`, as the tests'
  does, the layer left the draw out, 0 pixels. The property counts only on a device made with the extension: the
  specification's Fundamentals chapter (1.4.357) says a device extension's functionality "must not be used unless that
  extension is supported by the device as determined by vkEnumerateDeviceExtensionProperties, and that extension is
  enabled in VkDeviceCreateInfo", and on a device made without it the layer (1.4.357) reported 07500.
- **The polygon mode**: `LINE` drew the outline, 76 pixels, where `FILL` drew 200.
- **The depth test**: on, the far triangle hid behind the near one, 0 pixels; off, it was drawn over it, 200. One
  pipeline draws a scene and its overlay.
- **The depth write**: on, the first triangle wrote its depth and the farther one failed against it, A 200, B 0. Off,
  the depth stayed the clear value, 1, so the farther one passed too and was drawn over it, A 0, B 200: a decal or a
  transparent [[surface]] tests against the scene and leaves the depth for the next.
- **The compare op**: `ALWAYS` for the first triangle, then `GREATER` for the farther one: 0.8 is greater than 0.5, so
  it passed, A 0, B 200. Set between two draws, the compare op changed for the second only.

## Step 7 · What the framework decides {background}

- **Ask first**: the version, for the core states; the third extension, its polygon mode, and whether any topology is
  allowed.
- **The mirror, worked out**: whether a transform mirrors, and the front face it then needs.
- **A record of what the command buffer has set**, checked before a draw: every dynamic state of the bound pipeline
  with a value, and no value set for a state the pipeline fixes. It keeps the specification's rule of Step 5, a value
  made invalid by a pipeline that fixes it. It asks for every dynamic state, whatever the others' values: more than the
  layer asked for in Step 5 (the front face only with culling on, the depth write and the compare op only with the
  depth test on), and a caller that draws with `RecordDrawState` (Step 12) sets all six anyway.
  It does not check Step 6's 07500: it records which states were set, not their values, so a caller that sets a
  topology of another class checks that itself.
- **Six states a draw sets for itself**: the cull mode, the front face, the topology, and the depth test, write and
  compare, listed for a pipeline that is built for them and recorded together.

# Part 2 · Where the code goes

## Step 8 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Pipelines/DynamicState.cpp` (new) | the support; the mirror; the record; the six states | 9 to 12 |

`Pipelines/DynamicState.hpp` is given, with `DynamicStateSupport`, `DynamicStateTracker` and `DrawState`. The new file
starts as every `.cpp` of FRG does: the module's `Pch.hpp` (the standard library), then its own header. Its definitions
go inside the module's namespace, `FRG::Pipelines`. It uses nothing from another module of FRG, only Vulkan and the
standard library, so it needs no `using namespace` line. Run `TestEngine.bat 100` (Linux: `./TestEngine.sh 100`) before
writing anything. All 9 tests wait:

@terminal sim/step-0.txt 3-24

# Part 3 · Build it

## Step 9 · What the device supports {quick} `DynamicStateSupport QueryDynamicState(VkPhysicalDevice physical);`

@job
`QueryDynamicState` reports what a physical device supports of dynamic state, as a `DynamicStateSupport`: whether it is
Vulkan 1.3 or later (`core13`), which makes the states of the first two extensions core; whether it has
`VK_EXT_extended_dynamic_state3` (`extension3`); and, only when it has, that extension's polygon-mode feature
(`polygonMode`) and its `dynamicPrimitiveTopologyUnrestricted` property (`topologyUnrestricted`). It asks and reports;
nothing fails. It is the first function of the new file `frg/src/Pipelines/DynamicState.cpp`.

@idea
1. **The version, from the device's properties.** In Vulkan 1.3 the states of the first two extensions are core
   (Step 1), with no feature to ask for. `vkGetPhysicalDeviceProperties` fills a `VkPhysicalDeviceProperties`, whose
   `apiVersion` is the device's own version: `core13` says whether it is 1.3 or later. That is the only question,
   because each of these `vkCmdSet...` commands needs one of three things (`VUID-vkCmdSetCullMode-None-08971` and the
   same for each command): the `extendedDynamicState` feature enabled, the `shaderObject` feature enabled, or "the
   value of VkApplicationInfo::apiVersion used to create the VkInstance parent of commandBuffer is greater than or
   equal to Version 1.3". FRG's instance always is: it refuses to start below 1.3 ([Lesson 05](lesson:5#step-1),
   Step 1). The instance's version is not enough on its own: the specification's Initialization chapter (1.4.357) says
   "Applications must not use a VkPhysicalDevice in any command added by an extension or core version that is not
   supported by that physical device", and these commands were added by core version 1.3. So the device's own version
   is the question left.
2. **The extension, by name.** Whether the device has `VK_EXT_extended_dynamic_state3` is in its list of extensions.
   `vkEnumerateDeviceExtensionProperties` gives that list, one `VkExtensionProperties` an extension, each with its
   name; it is called twice, once for the number and once to fill a list of that size, as Lesson 10's
   `DescribePhysicalDevice` does ([Lesson 10](lesson:10#step-27), Step 27).
3. **Stop when it is not there.** The extension's feature and property live in structures of the extension itself,
   and the specification says a device extension's functionality "must not be used" with a physical device unless
   "the corresponding extension is enumerated by vkEnumerateDeviceExtensionProperties for that physical device" (its
   Fundamentals and Initialization chapters). So without the extension the function returns at once, with `polygonMode` and
   `topologyUnrestricted` left false. `QueryRobustness` ([Lesson 78](lesson:78#step-7), Step 7) asked in the same
   order: the extension by name first, its structures only then.
4. **A feature and a property, from two queries.** The polygon mode is a feature, something a device can be asked to
   switch on, so it comes from `vkGetPhysicalDeviceFeatures2`, with the extension's feature structure in the `pNext`
   of the `VkPhysicalDeviceFeatures2` it is given (the `pNext` chain, [Lesson 06](lesson:6#step-5), Step 5). Whether any topology is allowed is a property, a fact about the
   device, so it comes from `vkGetPhysicalDeviceProperties2`, with the extension's property structure in the `pNext`
   of its `VkPhysicalDeviceProperties2`. Each query follows its `pNext` and writes every member of each structure it
   finds there.
5. **Report, do not decide.** `topologyUnrestricted` is reported as the device has it, although it counts only on a
   device made with the extension (Step 6: without it, a topology of another class was 07500). Whether to make the
   device with it is the caller's choice. Nothing here can fail: the function returns the answers, not a `Result`.

@plan
1. In `DynamicState.cpp`, inside `FRG::Pipelines`, `QueryDynamicState`: start a `DynamicStateSupport` as it is made,
   every answer false.
2. Ask `vkGetPhysicalDeviceProperties` for the device's properties, and set `core13` when their `apiVersion` is at
   least `VK_API_VERSION_1_3`.
3. Ask `vkEnumerateDeviceExtensionProperties` for the number of extensions, then for the list, into a vector of that
   size. Set `extension3` when one of the names in it equals `VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME`.
4. If the device does not have the extension, return the support now.
5. Make a value-initialised `VkPhysicalDeviceExtendedDynamicState3FeaturesEXT` with its type set; put its address in
   the `pNext` of a value-initialised `VkPhysicalDeviceFeatures2`, its type set too; give that to
   `vkGetPhysicalDeviceFeatures2`.
6. Do the same for the property: a `VkPhysicalDeviceExtendedDynamicState3PropertiesEXT` in the `pNext` of a
   `VkPhysicalDeviceProperties2`, given to `vkGetPhysicalDeviceProperties2`.
7. Set `polygonMode` when the feature structure's `extendedDynamicState3PolygonMode` is `VK_TRUE`, and
   `topologyUnrestricted` when the property structure's `dynamicPrimitiveTopologyUnrestricted` is. Return the support.

@rules
`core13` is the device's `apiVersion` at least `VK_API_VERSION_1_3` | Step 1: in Vulkan 1.3 the states of the first two extensions are core; the instance's part of 08971 always holds in FRG (station 1). The test compares `core13` with the device's own `apiVersion`. Always false is caught (renders/mutations.out, "support: core always false").
`extension3` is `VK_EXT_extended_dynamic_state3` found by name among the device's extensions | the test searches the list itself and expects the same answer. Never found is caught (renders/mutations.out, "support: extension never found").
`polygonMode` is the extension's `extendedDynamicState3PolygonMode` feature, from `vkGetPhysicalDeviceFeatures2`; `topologyUnrestricted` is its `dynamicPrimitiveTopologyUnrestricted` property, from `vkGetPhysicalDeviceProperties2` | the test asks both itself and compares; the course's GPU has both. Each left false is caught (renders/mutations.out, "support: polygon mode never read", "support: unrestricted never read").
without the extension: `polygonMode` and `topologyUnrestricted` false, and the extension's structures not asked for | the specification (station 3). The test expects both false then, and fails on any error from the layer. The course's GPU has the extension, so this path is checked only by reading it: asking for the structures without looking first passes every test here (renders/mutations.out, "support: structures chained without it (passes)").

@checks The test runs on your GPU: without a Vulkan device it is reported as skipped.

@hint
`vkEnumerateDeviceExtensionProperties` is called twice, once for the count and once for the list;
`VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME` is the name, and `std::strcmp` compares it with each `extensionName`.
The structures are `VkPhysicalDeviceExtendedDynamicState3FeaturesEXT` and `VkPhysicalDeviceExtendedDynamicState3PropertiesEXT`,
each with its `sType` set, in the `pNext` of a `VkPhysicalDeviceFeatures2` and a `VkPhysicalDeviceProperties2`.
Value-initialise them (`{}`), so that the last `pNext` of the chain is null: the query follows `pNext`, and a
value left from the stack there is a pointer to nowhere. Every `pNext` must be null or point to a valid structure (the
specification's "Valid Usage for Structure Pointer Chains", in its Fundamentals chapter); the answers themselves are
all written by the queries: of the feature structures, the specification's Features chapter (1.4.357) says "Each such
member is returned with a VK_TRUE value indicating that feature is supported on this physical device, or a VK_FALSE
value indicating it is unsupported".

@pseudo
support = everything false
properties = vkGetPhysicalDeviceProperties(physical)
support.core13 = properties.apiVersion >= VK_API_VERSION_1_3
extensions = vkEnumerateDeviceExtensionProperties(physical)
             (twice: the count, then the list)
support.extension3 = VK_EXT_extended_dynamic_state3 is in the list
if not support.extension3: return support
features3 = { sType }, in the pNext of a VkPhysicalDeviceFeatures2
vkGetPhysicalDeviceFeatures2(physical, that structure)
limits3 = { sType }, in the pNext of a VkPhysicalDeviceProperties2
vkGetPhysicalDeviceProperties2(physical, that structure)
support.polygonMode = features3.extendedDynamicState3PolygonMode
support.topologyUnrestricted =
    limits3.dynamicPrimitiveTopologyUnrestricted
return support

@mine

@seen

## Step 10 · The mirror {quick} `bool Mirrors(std::span<const float, 16> transform) noexcept;   VkFrontFace FrontFaceFor(VkFrontFace modelFront, bool mirrors) noexcept;`

@job
`Mirrors` says whether a column-major 4 x 4 transform mirrors what it draws: whether the determinant of its upper 3 x 3
is below 0. `FrontFaceFor` gives the front face to draw an object with: the model's own, or the other one when its
transform mirrors. Both work on numbers alone and cannot fail.

@idea
1. **What a mirror does to a triangle.** It reverses the order of the triangle's corners on the screen: a front drawn
   counter-clockwise comes out clockwise. Step 2 measured it, and [Lesson 08](lesson:8#step-4), Step 4 showed it with
   a cube whose x was negated, every front face turned into a back. Culling the back then removes the faces it should
   keep.
2. **The determinant says whether a transform mirrors.** Its sign does: negative for a [[reflection]], positive for a
   rotation or a scaling by positive factors. A scaling with a negative factor negates that axis. One axis negated mirrors; two negated are a half turn, no mirror; all three, a mirror again.
   A matrix that flattens one axis to nothing has a determinant of 0: it is no mirror.
3. **Only the upper 3 x 3.** Those nine numbers turn, scale and mirror the object. The rest of the last column is the
   translation, which [[moves]] it and turns nothing, so it plays no part.
4. **Reading the stored matrix.** The 16 floats are stored column by column (the header: element (row r, column c) is
   `transform[c * 4 + r]`), so a row of the 3 x 3 is every fourth float, and the 3 x 3 is not the first nine floats.
   Read it all one way, rows or columns: a matrix and its transpose have the same determinant. Mixing the two, or taking
   the first nine floats, gives another number.
5. **The front face follows.** `FrontFaceFor` takes the model's front face and the answer `Mirrors` gave: not
   mirrored, the same front face; mirrored, the other of the two. Then culling removes the same faces it would have
   removed without the mirror (Step 2's last two cases).
6. **Nothing can fail.** Arithmetic on floats, and a choice between two values: the header declares both `noexcept`,
   and they return plain answers.

The figures are the mirror, as measured, and the letters of the determinant in the stored matrix.

@figure mirror

@figure determinant

@plan
1. In `Mirrors`: name the nine floats of the upper 3 x 3 by rows. Row 0 is floats 0, 4 and 8 of the transform; row 1
   is floats 1, 5 and 9; row 2 is floats 2, 6 and 10.
2. Work out the determinant of the nine, expanded along the first row (the hint has the formula).
3. Return whether it is below 0.
4. In `FrontFaceFor`: if the transform does not mirror, return the model's front face. Otherwise return the other one:
   `VK_FRONT_FACE_CLOCKWISE` for `VK_FRONT_FACE_COUNTER_CLOCKWISE`, and `VK_FRONT_FACE_COUNTER_CLOCKWISE` for
   `VK_FRONT_FACE_CLOCKWISE`.

@rules
mirrors when the determinant of the upper 3 x 3 is below 0; 0 is no mirror | the header: "the determinant of its upper 3 x 3 is below 0". The test negates one, two and all three axes, scales by 1, 2 and -0.5, and flattens z to 0, which it expects not to mirror. At or below 0 is caught, and so is the sign of x alone (renders/mutations.out, "mirrors: at or below 0", "mirrors: sign of x only").
element (row r, column c) is `m[c * 4 + r]`, so row 0 is `m[0]`, `m[4]`, `m[8]` | the header says so. The test's 90-degree rotation about z and its exchange of x and y differ in one sign, at `m[4]`, and one mirrors while the other does not. A row read as a column is caught (renders/mutations.out, "mirrors: one column wrong").
the translation, `m[12]` to `m[14]`, plays no part | the header: "Its translation plays no part". The test's scaling matrices all carry one, 5, -3, 2. Row 2 read from the translation is caught (renders/mutations.out, "mirrors: translation read").
`FrontFaceFor` returns `modelFront` when the transform does not mirror, and the other front face when it does | the header, and Step 2: mirrored, the same culling needed the other front face. The test tries both front faces, mirrored and not, and the GPU test draws a mirrored pair with it. Never turned round, and always clockwise when mirrored, are each caught (renders/mutations.out, "front face: never turned", "front face: always clockwise when mirrored").

@checks

@hint
`std::span<const float, 16>` is indexed as an array is. Nine named floats, `a` to `i`, read as the rows, keep the formula
readable: expanded along the first row, the determinant is a (e i - f h) - b (d i - f g) + c (d h - e g). `VkFrontFace`
has the two values `VK_FRONT_FACE_COUNTER_CLOCKWISE` and `VK_FRONT_FACE_CLOCKWISE`.

@pseudo
Mirrors(m):
    a, b, c = m[0], m[4], m[8]      (row 0 of the upper 3 x 3)
    d, e, f = m[1], m[5], m[9]      (row 1)
    g, h, i = m[2], m[6], m[10]     (row 2)
    det = a (e i - f h) - b (d i - f g) + c (d h - e g)
    return det < 0

FrontFaceFor(modelFront, mirrors):
    if not mirrors: return modelFront
    return CLOCKWISE if modelFront is COUNTER_CLOCKWISE,
           otherwise COUNTER_CLOCKWISE

@mine

@seen

## Step 11 · The record of a command buffer {think} `void BindPipeline(std::span<const VkDynamicState> dynamicStates);   void Set(VkDynamicState state);   std::vector<std::string> CheckDraw() const;`

@job
A `DynamicStateTracker` is a record kept beside one command buffer as it is recorded. `BindPipeline` notes a pipeline
bound, with the states it leaves dynamic; `Set` notes a `vkCmdSet...` command recorded for one state; `CheckDraw` says
what is wrong with a draw recorded now, one sentence a problem, and nothing when all is well. It records which states
were set, not their values. Its members, in the header, are `bound_`, `dynamic_` (the bound pipeline's dynamic states),
`valid_` (states set and not made invalid since) and `sinceBind_` (states set since the pipeline was bound).

@idea
1. **Two questions before each draw.** Step 5's: does every dynamic state of the bound pipeline have a value? Step 4's:
   was a state set that this pipeline fixes? Each needs a list of its own, because each forgets at a different moment.
2. **What has a value: `valid_`.** Every state set in this command buffer, before the bind or after it (Step 5: a
   value set before the bind counted), less those a pipeline with that state static has made invalid since. The
   specification's section on dynamic state says a value persists "for the lifetime of the command buffer, or until
   modified by another dynamic state setting command, or made invalid by binding a pipeline in which that state is
   statically specified", and the draw's own rules say the command "must have been called and not subsequently
   [[invalidated]]" (07840 and its neighbours, in 1.4.357). The layer (1.4.357) checks it too: in Step 5 it reported
   the cull mode after such a bind, which "[[invalidated]] the prior vkCmdSetCullMode call".
3. **What was set against this pipeline: `sinceBind_`.** 08608 counts only what was set "since that pipeline was
   bound". A state set under an earlier pipeline that left it dynamic was no mistake then, and is none now.
4. **A bind changes both.** `BindPipeline` keeps the new pipeline's dynamic states in `dynamic_`, takes out of `valid_`
   every state the new pipeline has static, and empties `sinceBind_`.
5. **A set adds to both.** `Set` puts the state into `valid_` and into `sinceBind_`, once each: a state set twice is
   one state set, and at most one problem.
6. **The check.** With no pipeline bound there is nothing to check a draw against: one problem, and only that.
   Otherwise, first each state of `dynamic_` missing from `valid_`, then each state of `sinceBind_` missing from
   `dynamic_`: one sentence each, naming the state and the VUID the layer gave for it in Steps 4 and 5. The other
   states have VUIDs too, but the course has not seen the layer give them, so none is written for them.
7. **What it does not do.** It records which states were set, not their values, so it cannot check Step 6's 07500, a
   topology of another class: the header leaves that to the caller who sets one. Nor can it see that the depth test
   is off, when 07844 and 07845 ask nothing of the depth write and the compare op: it asks for every dynamic state of
   the pipeline, more than Vulkan asks, and a caller that draws with `RecordDrawState` sets all six anyway (Step 12). And it cannot tell command
   buffers apart, while values set in one count for nothing in the next (Step 5): the caller keeps one tracker a
   command buffer.

The figures are the record and how it changes, then the check.

@figure tracker_record

@figure tracker

@plan
1. In `DynamicState.cpp`, in an unnamed namespace above the tracker's functions, write three [[helpers]]: `Has`, whether a
   list of states holds a state; `Named`, a state's name; and a third that gives the text ending a missing value's
   sentence.
2. `Named`: for the eight states Step 5 measured (the viewport, the scissor, the cull mode, the front face, the
   topology, the depth test, the depth write and the compare op), the enumerator's name as text, `"VK_DYNAMIC_STATE_CULL_MODE"`
   and so on; for any other state, the words "dynamic state", a space, and its number.
3. The third: for the same eight, a space and the VUID in brackets, each VUID-vkCmdDraw-None- with its number:
   07831 the viewport, 07832 the scissor, then 07840 to 07845 for the other six in the order above. For any other
   state, an empty text.
4. `BindPipeline`: note that a pipeline is bound; copy the states given into `dynamic_`; take out of `valid_` every
   state that `dynamic_` does not hold; empty `sinceBind_`.
5. `Set`: add the state to `valid_` unless it is there already, and the same for `sinceBind_`.
6. `CheckDraw`: with no pipeline bound, return a list holding only `"no pipeline is bound"`.
7. Otherwise, for each state of `dynamic_` that `valid_` lacks, add one line: its name, then
   `" is dynamic in the bound pipeline and has no value set"`, then the third helper's text for it.
8. Then, for each state of `sinceBind_` that `dynamic_` lacks, add one line: its name, then
   `" was set, but the bound pipeline has it static (VUID-vkCmdDraw-None-08608)"`. Return the list.

@rules
== BindPipeline and Set
a value set before the bind stays valid when the new pipeline leaves its state dynamic | Step 5: values set before the bind counted. The test sets both states, then binds, and expects no problem. Everything made invalid at a bind is caught (renders/mutations.out, "bind: everything [[invalidated]]").
a bind takes out of `valid_` every state the new pipeline has static | the header: "any value set earlier for one of those is no longer valid"; the specification (station 2). The test binds a pipeline with every state static and then the first again, and expects both states missing; with a pipeline between that fixes only the front face, only the front face. Nothing made invalid is caught (renders/mutations.out, "bind: static never [[invalidates]]").
a bind empties `sinceBind_` | 08608 is about what was set "since that pipeline was bound". The test binds again after a wrong set, and expects nothing reported. Kept across the bind, it is caught (renders/mutations.out, "bind: since-bind kept").
`Set` puts the state into `valid_` and into `sinceBind_`, each at most once | the test sets the cull mode twice under a pipeline that fixes it, and expects exactly one problem. Left out of `valid_`, and added to `sinceBind_` twice, are each caught (renders/mutations.out, "set: not valid", "set: since the bind not each once").
== CheckDraw
with no pipeline bound, "no pipeline is bound" and nothing else | the header's first case. The test looks for "no pipeline" in what comes back: nothing returned is caught (renders/mutations.out, "check: no pipeline allowed"). That nothing comes with it is checked only by reading it: going on to the other checks passes every test (renders/mutations.out, "check: no pipeline, then the rest too (passes)").
each state of `dynamic_` not in `valid_` is one problem, holding its name and, for the eight states of Step 5, its VUID: 07831 the viewport, 07832 the scissor, 07840 the cull mode, 07841 the front face, 07842 to 07845 the topology, the depth test, the depth write and the compare op | the header names the eight and their numbers. The tests count the problems (two, then one, then none as two states are set; six for the six) and look in them for each state's name and number; the words between are the answer's, and no test reads them. Nothing reported, and the front face given the cull mode's number, are each caught (renders/mutations.out, "check: missing not reported", "check: wrong VUID for the front face").
the eight are named by their enumerators, `VK_DYNAMIC_STATE_CULL_MODE` and so on; any other state is "dynamic state N", N its number, with no VUID | a name the reader can search the specification for; the header gives a VUID only where Lesson 100 measured one. The tests look for each of the eight names: a name left out is caught (renders/mutations.out, "name: front face missing", "name: depth compare missing"). No test passes a ninth state, so its form is checked only by reading it (renders/mutations.out, "name: another state without its number (passes)").
each state of `sinceBind_` not in `dynamic_` is one problem: its name and "VUID-vkCmdDraw-None-08608" | the header's third case; Step 4: the layer's 08608 (with the call let through, the course's GPU drew with the value set). The test looks for "08608" and the state's name. Nothing reported is caught (renders/mutations.out, "check: 08608 not reported").
the missing values first, then the states set against the pipeline | the header's order. No test has both at once, so the order is checked only by reading it (renders/mutations.out, "check: the 08608 lines first (passes)").

@checks

@hint
`std::erase_if` (C++20) takes out of a vector every element a predicate accepts, and `std::find` says whether a vector
holds a state: a small `Has` in an unnamed namespace reads better than either repeated. Two `switch`es over the eight
states, each with a `default`, give the name and the VUID (an empty string for the rest); `std::to_string(int(state))`
gives the number. A `std::span` has `begin()` and `end()` for `assign`.

@pseudo
Has(list, s)   = s is in list                     (unnamed namespace)
Named(s)       = "VK_DYNAMIC_STATE_CULL_MODE" and so on, the eight;
                 any other: "dynamic state N"
MissingVuid(s) = " (VUID-vkCmdDraw-None-07840)" and so on, the eight;
                 any other: ""

BindPipeline(states):
    bound_ = true;  dynamic_ = states
    take out of valid_ every state that dynamic_ does not have
    sinceBind_ = empty

Set(s):
    if valid_ lacks s: append s to it
    if sinceBind_ lacks s: append s to it

CheckDraw():
    if not bound_: return { "no pipeline is bound" }
    for each s of dynamic_ that valid_ lacks:
        add Named(s) + " is dynamic in the bound pipeline and has
            no value set" + MissingVuid(s)            (one line)
    for each s of sinceBind_ that dynamic_ lacks:
        add Named(s) + " was set, but the bound pipeline has it
            static (VUID-vkCmdDraw-None-08608)"       (one line)
    return the list

@mine

@seen

## Step 12 · Six states a draw sets {quick} `std::array<VkDynamicState, 6> DrawStateDynamics() noexcept;   void RecordDrawState(VkCommandBuffer cmd, const DrawState& state, DynamicStateTracker* tracker = nullptr);`

@job
`DrawStateDynamics` lists the six states a pipeline lists as dynamic when it is built for a `DrawState` (its caller
gives them to the builder with `AddDynamicState`, [Lesson 21](lesson:21#step-20), Step 20; FRG's builder makes only the
viewport and the scissor dynamic by itself), so that each draw sets them for itself: the cull mode, the front face, the topology, and the depth test, write and compare op. `RecordDrawState` records the six
`vkCmdSet...` commands of a `DrawState` into a command buffer and, when it is given a tracker, notes each of the six
there. When the `DrawState` also holds a stencil, it records that too, with `RecordStencilState`, which the header
gives you.

@idea
1. **One list, said twice.** `DrawStateDynamics` is the list a pipeline gives Vulkan as its dynamic states;
   `RecordDrawState` sets those same states. They must agree: a state in the list and not set has no value at the
   draw (Step 5's errors); a state set and not in the list is set against a pipeline that fixes it (Step 4's 08608).
2. **Why these six.** Each changes from draw to draw in a scene, and each, fixed in the pipeline, multiplies the
   pipelines: the cull mode and the front face (Steps 2 and 3), the topology and the depth test, write and compare op
   (Step 6). The viewport and the scissor are dynamic already, in every pipeline the builder of
   [Lesson 21](lesson:21) makes.
3. **All six, every time.** `RecordDrawState` sets every one of them, whatever changed since the last draw, so no draw
   can be left with one unset. A value set between two draws counts for the second (Step 6's compare op).
4. **Each from its own field.** The `DrawState` has one field for each. The two enables are `bool`s there, and Vulkan
   takes a `VkBool32`, one of its two values `VK_TRUE` and `VK_FALSE`.
5. **The record, when there is one.** Given a tracker (Step 11), `RecordDrawState` tells it about each of the six with
   its `Set`, going over `DrawStateDynamics()` again so that the two lists cannot drift apart. Given none, a null
   pointer, it records the same commands and notes nothing.
6. **Nothing can fail.** A `vkCmdSet...` command returns nothing, and the list is a fixed array: the header declares
   `DrawStateDynamics` `noexcept`, and `RecordDrawState` returns nothing.
7. **A stencil, only when there is one.** Not every pipeline draws with a stencil. So `DrawState::stencil` is a
   `std::optional<StencilState>`, empty unless set. Empty: nothing more is recorded, as before. Holding one:
   `RecordDrawState` hands it, with the tracker, to `RecordStencilState`. That function is given: its body is in the
   header. It records the stencil test enable, then each face's ops, compare mask, write mask and reference, and
   notes the five states of `StencilStateDynamics()` in the tracker. A pipeline drawn with a stencil lists those five
   as dynamic too.

@plan
1. `DrawStateDynamics`: return the six, in the header's order: `VK_DYNAMIC_STATE_CULL_MODE`,
   `VK_DYNAMIC_STATE_FRONT_FACE`, `VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY`, `VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE`,
   `VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE`, `VK_DYNAMIC_STATE_DEPTH_COMPARE_OP`.
2. `RecordDrawState`: record `vkCmdSetCullMode` with the state's cull mode, `vkCmdSetFrontFace` with its front face,
   and `vkCmdSetPrimitiveTopology` with its topology, each into the command buffer given.
3. Record `vkCmdSetDepthTestEnable` with `VK_TRUE` when the state's depth test flag is set and `VK_FALSE` when not;
   the same for `vkCmdSetDepthWriteEnable` with its depth write flag; then `vkCmdSetDepthCompareOp` with its compare op.
4. If a tracker was given, call its `Set()` once for each state of `DrawStateDynamics()`.
5. If the state holds a stencil, call `RecordStencilState` with the command buffer, that stencil and the tracker.

@rules
`DrawStateDynamics` is `CULL_MODE`, `FRONT_FACE`, `PRIMITIVE_TOPOLOGY`, `DEPTH_TEST_ENABLE`, `DEPTH_WRITE_ENABLE`, `DEPTH_COMPARE_OP` (each `VK_DYNAMIC_STATE_...`), in that order | the header. The GPU tests build their pipeline from this list, with the viewport and the scissor: with the topology replaced in it by another state, the line width, both fail (renders/mutations.out, "dynamics: line width for the topology"). No test depends on the order, so the order is checked only by reading it (renders/mutations.out, "dynamics: another order (passes)").
`RecordDrawState` sets all six, every time, each from its own field of `state` | Step 5: a dynamic state with no value is an error. The GPU test draws with the back culled, unmirrored and mirrored, with culling off, the depth test off, the depth write off, and the compare op `ALWAYS` then `GREATER` with a draw between, and counts each triangle's pixels; the topology test draws a line list. A cull mode, a front face, a depth test, a depth write, a compare op or a topology that ignores `state`, and the depth write taken from the depth test's field, are each caught (renders/mutations.out, "record: cull mode fixed", "record: front face fixed", "record: depth test always on", "record: depth write always on", "record: compare op always LESS", "record: topology always a list", "record: depth write from the test").
with a tracker, `Set` for each of the six; without one, the same commands and nothing noted | the header: given a tracker, it "notes each there". The GPU test draws with a tracker and expects its `CheckDraw` empty, and draws the mirrored pair without one. The tracker not told is caught (renders/mutations.out, "record: tracker not told").
with a stencil, `RecordStencilState` of that stencil, with the same tracker, after the six; without one, no stencil command | the header: a `DrawState` without a stencil records "no stencil state, as before", so a pipeline without the stencil states is never set against. The stencil test draws one triangle that writes 1, then one that passes only where the stencil is 1, with a tracker, and counts the second's pixels. The call left out is caught (renders/mutations.out, "record: stencil never recorded").

@checks The three tests draw on your GPU, and without a Vulkan device they are reported as skipped. The stencil test draws into a depth and stencil image, of `D32_SFLOAT_S8_UINT` or `D24_UNORM_S8_UINT` (Vulkan promises one of the two). The topology test also needs `VK_EXT_extended_dynamic_state3` with `dynamicPrimitiveTopologyUnrestricted`; without them it is skipped, and says why.

@hint
`vkCmdSetCullMode`, `vkCmdSetFrontFace`, `vkCmdSetPrimitiveTopology`, `vkCmdSetDepthTestEnable`,
`vkCmdSetDepthWriteEnable` and `vkCmdSetDepthCompareOp`, core in Vulkan 1.3, each take the command buffer and one value;
the two enables take a `VkBool32`, while `DrawState` holds a `bool`. The tracker is a pointer that may be null: test it
before using it, and loop over `DrawStateDynamics()` for its six `Set`s. The stencil is a `std::optional`: test it, then
pass `*state.stencil` and the tracker on.

@pseudo
DrawStateDynamics() = { CULL_MODE, FRONT_FACE, PRIMITIVE_TOPOLOGY,
                        DEPTH_TEST_ENABLE, DEPTH_WRITE_ENABLE,
                        DEPTH_COMPARE_OP }     (each VK_DYNAMIC_STATE_...)

RecordDrawState(cmd, state, tracker):
    vkCmdSetCullMode(cmd, state.cullMode)
    vkCmdSetFrontFace(cmd, state.frontFace)
    vkCmdSetPrimitiveTopology(cmd, state.topology)
    vkCmdSetDepthTestEnable(cmd, VK_TRUE if state.depthTest else VK_FALSE)
    vkCmdSetDepthWriteEnable(cmd, VK_TRUE if state.depthWrite else VK_FALSE)
    vkCmdSetDepthCompareOp(cmd, state.depthCompare)
    if tracker: tracker->Set(s) for each s of DrawStateDynamics()
    if state.stencil: RecordStencilState(cmd, *state.stencil, tracker)

@mine

@seen

# Run the tests

## Step 13 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 100)
TestEngine.bat 100
REM this lesson and every one before it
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

**Done when** all 9 pass, and `TestEngine.bat 100 upto` passes too. Four need a GPU, and the last one with
`VK_EXT_extended_dynamic_state3` and its `dynamicPrimitiveTopologyUnrestricted`; elsewhere they are skipped, and say
so.

Of 36 small changes to the reference code for this lesson, 31 were caught by these tests. The other 5 break rules no
test of this lesson can see (two orders, a path the course's GPU never takes, a state no test passes, and what comes
with "no pipeline is bound"), and the rules of Steps 9, 11 and 12 say "checked only by reading it" at each (`renders/mutations.py`, `renders/mutations.out`).

@box At work
Engines that draw many materials keep their pipeline counts down this way: what varies per object, culling for
two-sided materials, the front face for mirrored [[instances]], depth for overlays and decals, is set per draw, and the
pipelines differ only where the shaders do. The cost may move into the driver: a GPU that cannot change a state
cheaply may compile [[variants]] behind the scenes, and each state of the third extension has a feature of its own, so
a driver can leave out the ones it cannot change cheaply. That is how drivers are described, not something measured
here: the course's GPU is a software rasterizer, and this lesson timed nothing.
@end

# Where this shows up next

- [Lesson 101](lesson:101) goes further: shader objects, with no pipeline at all, and pipeline libraries.
