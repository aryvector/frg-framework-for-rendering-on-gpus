lesson: 101
title: Shader objects and pipeline libraries
emoji: 🧩
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each tested.

# Warm-up

One fixit from Lesson 100, about ten minutes. A colleague's mirror test gets three of seven statues wrong: two mirrors
it misses, and one rotation it takes for a mirror. Before you open a hint, say what a transform must do for its object
to be mirrored.

@fixit 100a

# Before you start

@outcome
Two ways around building every pipeline whole. **Pipeline libraries**: the four parts of a graphics pipeline built
once each, and linked per combination. **Shader objects**: no pipeline at all, each stage compiled alone and bound
alone, every state set by commands. Measured first, on the course's GPU: one triangle drawn by a pipeline, by shader
objects linked and not, and by a pipeline linked from parts; each state a draw with shader objects needs; and the rules
of a link. Then `ShaderObjects.cpp`: what the device supports, the parts and links a set of shaders needs, the rules of
a link, and shader objects made, bound and given every state.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Three ways to draw {background}

@figure two_ways

Lesson 99 counted pipelines: every combination of shader features is a pipeline of its own, compiled whole.
Lesson 100 took the fixed state out of the count. What is left is the shaders, and here a pipeline built whole compiles
its shaders again for every combination they appear in.

`VK_EXT_graphics_pipeline_library` splits a pipeline into its four parts: the **vertex input interface**, the
**pre-rasterization shaders** (the vertex shader and its fixed state), the **fragment shader**, and the **fragment output
interface** (the attachments' formats and blending). Each is a pipeline of its own, made with
`VK_PIPELINE_CREATE_LIBRARY_BIT_KHR`; a complete pipeline is linked from libraries that hold the four between them.

`VK_EXT_shader_object` goes further: no pipeline. `vkCreateShadersEXT` compiles each stage alone, `vkCmdBindShadersEXT`
binds them one stage at a time, and everything a pipeline would have fixed is set by commands like Lesson 100's, every
one of them. Step 3 counts 22, from three sources: fourteen are in Vulkan 1.3 itself (Lesson 100's six and eight
more), seven are `VK_EXT_extended_dynamic_state3`'s, and one, `vkCmdSetVertexInputEXT`, is
`VK_EXT_vertex_input_dynamic_state`'s. The registry lists those last eight under the shader object extension too.

## Step 2 · Measured: the same triangle, by shader objects {background}

Lesson 100's triangle A drawn by a pipeline; then by a vertex and a fragment shader object, both made in one
`vkCreateShadersEXT` call with `VK_SHADER_CREATE_LINK_STAGE_BIT_EXT`, and again in one call without the flag, with
every state set (`renders/measure101.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`).
This lesson's measurements were made with validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan
1.4.318), which is "the course's GPU" below:

@terminal renders/make.out 1-14

The pixels are the same three times, 200 (only triangle A is drawn here). With the flag, a shader "is linked to all
other shaders created in the same vkCreateShadersEXT call" with it, and a draw with one of them bound needs them all
bound (`VUID-vkCmdDraw-None-08698`). Without the flag no such rule ties the two, so either may be bound with another
shader, the other not made again: that is the rule's reading, not measured here.

## Step 3 · Measured: every state, set {background}

Every state set but one, for each of the 22 commands in turn, the validation layer (1.4.357) watching; the draws
recorded and never submitted. Each line is a VUID the layer reported, each kind once; "in all" counts every report:

@terminal renders/make.out 15-69

@figure states

- **Sixteen were asked for**, each command left out bringing its VUID: the viewport (VUID-vkCmdDraw-viewportCount-03417)
  and the scissor (VUID-vkCmdDraw-scissorCount-03418), each also bringing 03419, which wants their two counts equal
  and found one of them 0; the rasterizer discard (04876), the cull mode (07840), the depth test (07843), the stencil
  test (07847), depth bias (04877), primitive restart (04879), the topology (07842), the polygon mode (07621), the
  samples (07622), the sample mask (07623), alpha to coverage (07624), blending's enable (07627) and write mask
  (07629), and the vertex input (04914: "If there is a shader object bound to the VK_SHADER_STAGE_VERTEX_BIT stage
  ... then vkCmdSetVertexInputEXT must have been called", with no vertex buffers or with some).
- **Two missing values were judged too.** With no topology set, the layer also gave 10748, a rule about point lists:
  its message says "the bound topology is set to VK_PRIMITIVE_TOPOLOGY_POINT_LIST", the value 0, though nothing set
  it. With no sample count set, it gave 08644 as well (the attachments' sample count must match), its message reading
  "Unhandled VkSampleCountFlagBits" for the count never given; three reports, two kinds, one of them twice. Neither is
  a second mistake: each comes from the one command left out.
- **Five were not, because another value or a feature made them unused** (the conditions quoted are 1.4.357's words;
  1.3.275's rules have none of them, and no 10864): the depth write and the depth compare op
  with the depth test off (07844 and VUID-vkCmdDraw-None-07845 ask for each only when "the current value of
  depthTestEnable is VK_TRUE"), the stencil op with the stencil test off (07848, only when "the current value of
  stencilTestEnable is VK_TRUE"), the blend equation with blending off (10864, only "for all active color attachments
  with the blendEnable current value of VK_TRUE"), and the depth bounds test on a device made without the
  `depthBounds` feature (07846, only "If the depthBounds feature is enabled").
- **One the specification asks for anyway, and the layer did not report**: the front face,
  VUID-vkCmdDraw-None-07841, needed with a shader object bound whenever "the current value of
  rasterizerDiscardEnable is VK_FALSE", whatever the cull mode. As in [Lesson 84](lesson:84#step-4), the layer's
  silence is no proof.
- **The unused stages**: on this device, made without the tessellation and geometry shader features, bound to
  nothing or not bound at all, the layer said nothing.

The same draw, every state above set, on devices made with more features (the run numbers its own sections: its
"section 3" is this page's Step 2):

@terminal renders/make.out 99-115

- **A feature can add a state**: made with `depthClamp`, the draw needed `vkCmdSetDepthClampEnableEXT` (07620); with
  `alphaToOne`, `vkCmdSetAlphaToOneEnableEXT` (07625). Each set, the layer said nothing.
- **The unused stages, again**: made with `tessellationShader` and `geometryShader`, the draw needed the tessellation
  and geometry stages bound, if only to nothing (08685 to 08687: "vkCmdBindShadersEXT must have been called in the
  current command buffer with pStages with an element of" each stage; the layer's message adds "it can be bound with
  VK_NULL_HANDLE"). Bound to nothing, the layer said nothing. So FRG binds them to nothing always: it costs a command,
  and holds on every device.

With a pipeline, these values come from its create info, and a forgotten one is a field left at its default. With
shader objects, a forgotten one is a draw the specification calls invalid. Which states a draw needs depends on the
device's features and extensions too: the list above is this device's, and the specification names more (logicOp,
depthClipEnable, and extensions such as `VK_EXT_provoking_vertex` each add one).

## Step 4 · Measured: a pipeline from four parts {background}

The four parts built as libraries, linked into a pipeline, as they are and with link-time optimisation (LTO); then three
vertex shaders and three fragment shaders, every combination linked; then a link without its fragment output part:

@terminal renders/make.out 70-98

@figure library

This program's messenger returns `VK_FALSE`, which lets a call the layer reports go on to the driver; the tests'
messenger returns `VK_TRUE`, which makes the layer stop the call. The last two cases are the program's two reported
links again, with the tests' messenger.

- **Linked as they are**, the pipeline drew the same 200 pixels. The course's GPU reports
  `graphicsPipelineLibraryFastLinking`: such a link is meant to be quick enough to make while drawing.
- **Link-time optimisation** needs every part made with
  `VK_PIPELINE_CREATE_RETAIN_LINK_TIME_OPTIMIZATION_INFO_BIT_EXT`; these were not, and the layer (1.4.357) reported
  06609 four times, once for each part: its messages name `pLibraries[0]` to `pLibraries[3]`. Let through, the
  course's GPU linked them and the pipeline drew; stopped, as under the tests, the link returned
  `VK_ERROR_VALIDATION_FAILED` and made no pipeline.
- **Three by three**: 8 parts built, 9 pipelines linked. The three vertex shaders are one shader made into a part
  three times, and the three fragment shaders likewise. Built whole, the same 9 pipelines would each have compiled
  their two shaders: 18 compilations, against 6 here. That is counted, not timed: the program built no whole
  pipelines for it.
- **A part missing**: the layer (1.4.357) reported VUID-VkGraphicsPipelineCreateInfo-flags-08909: with the
  rasterizer on, "the pipeline must define fragment output interface state and fragment shader state or include
  those states in linked pipeline libraries"; its message says "Attempting to link pipeline libraries without a
  fragment output state". Let through, the call returned `VK_SUCCESS` (the program did not look at the pipeline it
  gave); stopped, the link
  returned `VK_ERROR_VALIDATION_FAILED` and made no pipeline. Only the layer caught it, and a program can run
  without the layer.

## Step 5 · What the framework decides {background}

- **Ask first**: each extension and its feature, and whether linking is fast.
- **Count before building**: the parts and links a set of shaders needs, against whole pipelines.
- **Check a link itself**: each of the four parts held exactly once, and optimisation only of parts that kept what it
  needs, since Step 4 showed the driver returning `VK_SUCCESS` for a link with a part missing, and only the validation layer, which a
  program can run without, saying so. All four is FRG's rule, stricter than the specification's (Step 8, station
  4). "Once" is the specification's
  too: the libraries "must not include any state subset already defined ... by any other pipeline library"
  (VUID-VkGraphicsPipelineCreateInfo-pLibraries-06611); a part held twice was not measured here.
- **Shader objects made in pairs**, a vertex shader whose next stage is the fragment shader, linked or not; bound with
  the unused stages bound to nothing.
- **Every state recorded in one call**, Lesson 100's six among them, including the five Step 3 found unused and the
  one the layer missed: a value not needed costs a command, a value missing is an error. Depth clamp and alpha to one
  are set too, only on a device made with those features; the states that other features and extensions add are left
  to the code that turns them on.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Shaders/ShaderObjects.cpp` (new) | the support; parts and links; the shader objects; every state | 7 to 10 |

`Shaders/ShaderObjects.hpp` is given, with `ShaderObjectSupport`, `LibraryPlan`, `ShaderPair` and `ShaderObjects`.
The new file starts as every `.cpp` of FRG does: the module's `Pch.hpp`, then its own header, then the device's header,
since `ShaderObjects.hpp` only names the class `Device` and `Load` calls two of its functions. Its definitions go
inside the module's namespace, `FRG::Shaders`, and it names three other modules with `using namespace` lines:
`FRG::Core` (`Result` and `Error`), `FRG::Devices` (`Device`) and `FRG::Pipelines` (`DrawState` and `RecordDrawState`,
from Lesson 100). Run `TestEngine.bat 101` (Linux: `./TestEngine.sh 101`) before writing anything. All 6 tests wait:

@terminal sim/step-0.txt 3-18

# Part 3 · Build it

## Step 7 · What the device supports {quick} `ShaderObjectSupport QueryShaderObjects(VkPhysicalDevice physical);`

@job
`QueryShaderObjects` reports, as a `ShaderObjectSupport`, what a physical device offers of the two ways around whole
pipelines: whether it has `VK_EXT_shader_object` and that extension's `shaderObject` feature; whether it has
`VK_EXT_graphics_pipeline_library` and its `graphicsPipelineLibrary` feature; and whether its links are fast
(`fastLinking`, the library extension's `graphicsPipelineLibraryFastLinking` property). It asks and reports; nothing
fails. It is the first function of the new file `frg/src/Shaders/ShaderObjects.cpp`.

@idea
1. **Two extensions, asked by name.** The start is Lesson 100's `QueryDynamicState` ([Lesson 100](lesson:100#step-9),
   Step 9): `vkEnumerateDeviceExtensionProperties`, called once for the number and once for the list, gives the
   device's extensions, and each of the two is looked for by its name. Either may be there without the other.
2. **Each structure only with its extension.** The specification lets a device extension's functionality be used with
   a physical device only when that device lists the extension (Lesson 100, Step 9, station 3). With two extensions,
   either of which may be missing, the chain of feature structures cannot be written in one fixed shape.
3. **A chain built as it goes.** Keep a pointer to the empty `pNext` at the end of the chain: at first, the
   `VkPhysicalDeviceFeatures2`'s own. To hang a structure there, store its address through that pointer, then move the
   pointer to the new structure's own `pNext`, which is the new empty end. An extension that is there adds its
   structure; one that is not adds nothing, and the chain is whole either way. A structure left out keeps the values
   it was made with: its feature false.
4. **Nothing to ask, nothing asked.** With neither extension the chain is empty, and both features are false whatever
   happens: the function returns before `vkGetPhysicalDeviceFeatures2`, every answer false. This is FRG's choice, not
   a rule: asked with an empty chain, the two structures stay as they were made and the answers are the same, on
   every GPU (renders/mutations.out, "support: features asked for with neither (passes)").
5. **Fast linking, a property of the library extension.** `graphicsPipelineLibraryFastLinking` says whether a link
   without optimisation is quick enough to make while drawing (Step 4). It is a property, a fact about the device, so
   it comes from `vkGetPhysicalDeviceProperties2`, with the library extension's property structure in the `pNext`,
   and only when the device has that extension.
6. **Report, do not decide.** Nothing here can fail: the function returns the answers, not a `Result`.

@plan
1. In `ShaderObjects.cpp`, inside `FRG::Shaders`, `QueryShaderObjects`: start a `ShaderObjectSupport` as it is made,
   every answer false.
2. Ask `vkEnumerateDeviceExtensionProperties` for the number of extensions, then for the list. Set
   `shaderObjectExtension` when a name in it equals `VK_EXT_SHADER_OBJECT_EXTENSION_NAME`, and `libraryExtension`
   when one equals `VK_EXT_GRAPHICS_PIPELINE_LIBRARY_EXTENSION_NAME`.
3. Make a value-initialised `VkPhysicalDeviceShaderObjectFeaturesEXT`, `VkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT`
   and `VkPhysicalDeviceFeatures2`, each with its type set.
4. Keep a pointer to where the next structure goes, at first the `pNext` of the `VkPhysicalDeviceFeatures2`. If the
   device has the shader object extension, hang its feature structure there and move the pointer to that structure's
   `pNext`. Then the same for the library extension.
5. If the device has neither extension, return the support now.
6. Give the `VkPhysicalDeviceFeatures2` to `vkGetPhysicalDeviceFeatures2`. Set `shaderObject` when the first structure's
   `shaderObject` is `VK_TRUE`, and `graphicsPipelineLibrary` when the second's `graphicsPipelineLibrary` is.
7. If the device has the library extension: put a value-initialised `VkPhysicalDeviceGraphicsPipelineLibraryPropertiesEXT`,
   its type set, in the `pNext` of a `VkPhysicalDeviceProperties2`; give that to `vkGetPhysicalDeviceProperties2`; set
   `fastLinking` when its `graphicsPipelineLibraryFastLinking` is `VK_TRUE`. Return the support.

@rules
`shaderObjectExtension` and `libraryExtension` are the two extensions found by name among the device's extensions | the test searches the list itself and expects the same two answers. The shader object extension never found is caught (renders/mutations.out, "support: objects never found").
each feature structure is in the chain only when its extension is there | the specification (station 2). The course's GPU has both extensions, so no test here can see a structure chained without its extension: checked only by reading it (renders/mutations.out, "support: structures always chained (passes)").
`shaderObject` and `graphicsPipelineLibrary` are the two features | the test asks for each itself, with its extension, and compares. The library feature left false is caught (renders/mutations.out, "support: library feature never read").
`fastLinking` is the library extension's `graphicsPipelineLibraryFastLinking` property, from `vkGetPhysicalDeviceProperties2`, asked only with that extension | Step 4: whether a link can be made while drawing, or belongs in loading. The test compares it with its own query; on the course's GPU the feature `graphicsPipelineLibrary` and the property `graphicsPipelineLibraryFastLinking` are both true, so reading the feature instead passes here: checked only by reading it (renders/mutations.out, "support: fast linking from the feature (passes)").

@checks The test runs on your GPU: without a Vulkan device it is reported as skipped.

@hint
The extension names are `VK_EXT_SHADER_OBJECT_EXTENSION_NAME` and `VK_EXT_GRAPHICS_PIPELINE_LIBRARY_EXTENSION_NAME`;
the structures `VkPhysicalDeviceShaderObjectFeaturesEXT`, `VkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT` and
`VkPhysicalDeviceGraphicsPipelineLibraryPropertiesEXT`, each with its `sType`. The [[moving]] pointer is a `void**`: it
starts at the address of the `VkPhysicalDeviceFeatures2`'s `pNext`, and after each structure is hung there it [[moves]] to
that structure's own `pNext`.

@pseudo
support = everything false
for each extension of the device (vkEnumerateDeviceExtensionProperties,
                                  twice: the count, then the list):
    VK_EXT_shader_object             -> shaderObjectExtension = true
    VK_EXT_graphics_pipeline_library -> libraryExtension = true
objects  = VkPhysicalDeviceShaderObjectFeaturesEXT { sType }
library  = VkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT { sType }
features = VkPhysicalDeviceFeatures2 { sType }
next = &features.pNext                       (where the next one goes)
if shaderObjectExtension: *next = &objects;  next = &objects.pNext
if libraryExtension:      *next = &library;  next = &library.pNext
if neither: return support
vkGetPhysicalDeviceFeatures2(physical, &features)
shaderObject            = objects.shaderObject
graphicsPipelineLibrary = library.graphicsPipelineLibrary
if libraryExtension:
    linking = VkPhysicalDeviceGraphicsPipelineLibraryPropertiesEXT
              { sType }, in the pNext of a VkPhysicalDeviceProperties2
    vkGetPhysicalDeviceProperties2(physical, that structure)
    fastLinking = linking.graphicsPipelineLibraryFastLinking
return support

@mine

@seen

## Step 8 · Parts, links, and the rules of a link {think} `LibraryPlan PlanLibraries(uint32_t vertexShaders, uint32_t fragmentShaders, uint32_t outputs) noexcept;   std::vector<std::string> ValidateLibraryLink(std::span<const VkGraphicsPipelineLibraryFlagsEXT> parts, bool linkTimeOptimization, bool partsRetainLinkInfo);`

@job
`PlanLibraries` counts what a set of shaders costs built as pipeline libraries (Step 4): how many parts are built, how
many pipelines are linked from them, and how many whole pipelines the same combinations would be. `ValidateLibraryLink`
checks a link before it is made: given the part flags each library was made with, whether link-time optimisation is
asked for, and whether the parts kept what it needs, it returns every problem, one sentence each, and nothing when the
link is sound. Neither calls Vulkan.

@idea
1. **What a combination is.** One vertex shader, one fragment shader and one output (the attachments' formats and
   blending). With pipeline libraries each of them is a part, built once, and a pipeline is linked for each
   combination (Step 4).
2. **Parts add up, links multiply.** One part a vertex shader, one a fragment shader, one an output, and one vertex
   input part. The vertex input holds no shader, only the vertex buffers' bindings and attributes, so one serves every
   combination as long as every vertex shader reads the same vertex [[layout]]; shaders with other inputs need one
   each, which this plan leaves out (the header says so). The links are the product of the three counts, and the whole
   pipelines the same product, each compiling its shaders again. Step 4's 3 by 3 by 1: 8 parts, 9 links.
3. **Nothing when any count is 0.** With no vertex shader, no fragment shader or no output, no combination can be
   made: no parts, no links, no pipelines (the header: "Nothing at all when any count is 0").
4. **The check is a count, part by part.** For each of the four parts, count the libraries that hold it. Held by
   more than one is against the specification's `VUID-VkGraphicsPipelineCreateInfo-pLibraries-06611`. Held by none,
   the specification (1.4.357) has a rule for each part. The pre-rasterization shaders: "A complete graphics pipeline
   always includes pre-rasterization shader state". The vertex input interface: needed when the pipeline has a vertex
   shader (one with a mesh shader has none). The fragment shader and the fragment output interface: needed with the
   rasterizer on, `VUID-VkGraphicsPipelineCreateInfo-flags-08909` ("the pipeline must define fragment output
   interface state and fragment shader state or include those states in linked pipeline libraries"). FRG asks for
   all four always, which is stricter: its pipelines draw with a vertex shader and the rasterizer on.
   Step 4 is why the check exists: the driver returned `VK_SUCCESS` for the link without its output part; only
   the validation layer reported 08909, and a program can run without it.
5. **A library may hold more than one part.** A vertex input and its shaders may be made as one library. So a
   library's flags are tested for the part's bit, whether that bit is among them, not compared with it.
6. **Words, not VUIDs, for the parts.** The header asks for no VUID in the parts' sentences: each names the part, which
   is what a caller needs to fix the link, and the test reads only the part's name.
7. **Optimisation needs what the parts kept.** Link-time optimisation of parts made without
   `VK_PIPELINE_CREATE_RETAIN_LINK_TIME_OPTIMIZATION_INFO_BIT_EXT` is the layer's 06609 (Step 4, once for each part);
   here it is one problem, with that VUID, after the four parts'.
8. **Nothing can fail.** Arithmetic and a count: `PlanLibraries` returns a `LibraryPlan`, declared `noexcept` in the
   header, and `ValidateLibraryLink` a list of sentences.

The figure is Step 4's three by three.

@figure library

@plan
1. In `PlanLibraries`: if any of the three counts is `0u`, return a `LibraryPlan` as it is made, all 0.
2. Otherwise the parts are one, plus the number of vertex shaders, of fragment shaders and of outputs; the links are
   the three counts multiplied; the whole pipelines are the same as the links. Return the plan.
3. In `ValidateLibraryLink`: make a small table of the four parts, in this order, each a bit and a name:
   `VK_GRAPHICS_PIPELINE_LIBRARY_VERTEX_INPUT_INTERFACE_BIT_EXT`, "vertex input interface";
   `VK_GRAPHICS_PIPELINE_LIBRARY_PRE_RASTERIZATION_SHADERS_BIT_EXT`, "pre-rasterization shaders";
   `VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_SHADER_BIT_EXT`, "fragment shader";
   `VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_OUTPUT_INTERFACE_BIT_EXT`, "fragment output interface".
4. For each part of the table, count the libraries whose flags include its bit.
5. If none holds it, add "no library holds the", its name and "part"; if more than one does, add the count, then
   "libraries hold the", its name and "part" (a space between each).
6. After the four, if link-time optimisation is asked for and the parts did not keep their information, add one
   sentence: link-time optimisation of libraries made without
   `VK_PIPELINE_CREATE_RETAIN_LINK_TIME_OPTIMIZATION_INFO_BIT_EXT`, ending with the VUID
   VUID-VkGraphicsPipelineCreateInfo-flags-06609 in brackets. Return the list.

@rules
with any count 0, the plan is all 0 | the header; the test asks for 4, 0 and 1 and expects parts, links and whole pipelines all 0. The check left out is caught (renders/mutations.out, "plan: zero not checked").
parts = 1 + vertex shaders + fragment shaders + outputs | the header: "one vertex input (one vertex [[layout]] for all), one per vertex shader, fragment shader and output". The test expects 8 for 3, 3 and 1 (Step 4), and 33 for 10, 20 and 2. A vertex input part per vertex shader is caught (renders/mutations.out, "plan: a vertex input per vertex shader").
links = the product of the three, and `wholePipelines` the same | the header: "one per combination". The test expects 9 and 9 for Step 4's, and 400 links for 10, 20 and 2. The counts added instead are caught (renders/mutations.out, "plan: links summed").
each of the four parts is counted across the libraries by its bit, `flags & bit`, not `flags == bit` | a library may hold several parts; the test links two libraries of two parts each and expects no problem. One part a library is caught (renders/mutations.out, "link: one library a part").
a part held by none is "no library holds the fragment output interface part"; by more than one, "2 libraries hold the pre-rasterization shaders part": the parts named "vertex input interface", "pre-rasterization shaders", "fragment shader" and "fragment output interface" | the header's first case; Step 4. The test expects exactly one problem for the link without its output part, naming the part, and the part's name for one held twice. Each left unreported is caught (renders/mutations.out, "link: missing not reported", "link: twice not reported").
no VUID in those sentences | the header: "with no VUID in its words". No test reads the words around the part's name, so this is checked only by reading it (renders/mutations.out, "link: a VUID in the missing part's words (passes)").
link-time optimisation of parts made without the retained information is one problem, naming `VK_PIPELINE_CREATE_RETAIN_LINK_TIME_OPTIMIZATION_INFO_BIT_EXT` and ending "(VUID-VkGraphicsPipelineCreateInfo-flags-06609)" | the header's second case; Step 4 measured the layer's 06609, once for each part. The test looks for "06609". Not checked, it is caught (renders/mutations.out, "link: LTO not checked").
the four parts first, in that order, then the optimisation | the header's order. With no libraries at all and optimisation asked for without the information, the test expects five problems: the four parts and 06609. It counts them, so the order is checked only by reading it (renders/mutations.out, "link: the optimisation first (passes)").

@checks

@hint
A small array of the four parts, each a `VkGraphicsPipelineLibraryFlagBitsEXT` (`VK_GRAPHICS_PIPELINE_LIBRARY_..._BIT_EXT`)
with its name, turns the check into one loop. `std::to_string` gives the count in "2 libraries hold".

@pseudo
PlanLibraries(v, f, o):
    if v, f or o is 0: return an empty plan (all 0)
    parts = 1 + v + f + o            (one vertex input for all)
    links = v * f * o;  wholePipelines = links
    return the plan

ValidateLibraryLink(parts, lto, retained):
    for each of the four parts, in order: vertex input interface,
            pre-rasterization shaders, fragment shader,
            fragment output interface:
        holders = how many of parts have its bit (flags & bit)
        if holders is 0: add "no library holds the NAME part"
        if more than 1:  add "H libraries hold the NAME part"
    if lto and not retained:
        add "link-time optimisation of libraries made without
             VK_PIPELINE_CREATE_RETAIN_LINK_TIME_OPTIMIZATION_INFO_BIT_EXT
             (VUID-VkGraphicsPipelineCreateInfo-flags-06609)"
                                       (one line, a space at each break)
    return the problems

@mine

@seen

## Step 9 · Shader objects {think} `static Core::Result<ShaderObjects> Load(const Devices::Device& device);   Core::Result<ShaderPair> CreatePair(VkDevice device, std::span<const uint32_t> vertex, std::span<const uint32_t> fragment, std::span<const VkPushConstantRange> pushConstants, std::span<const VkDescriptorSetLayout> setLayouts, bool linked) const;   void Destroy(VkDevice device, const ShaderPair& pair) const;   void Bind(VkCommandBuffer cmd, const ShaderPair& pair) const;`

@job
A `ShaderObjects` holds the extension's commands, looked up from a device, and makes, destroys and binds shader objects
with them. `Load` finds the thirteen commands the header's members hold (three for shaders, ten state setters that
Step 10 uses) and keeps whether the device was made with the `depthClamp` and `alphaToOne` features; it fails with
`FeatureUnsupported` when the device was made without the extension. `CreatePair` compiles a vertex and a fragment
shader object from SPIR-V, linked or not, as a `ShaderPair`; `Destroy` destroys a pair; `Bind` binds a pair for a draw,
with the stages it does not use bound to nothing.

@idea
1. **Commands asked of the device.** The extension's commands are not exported by the loader: they are asked of the
   device by name with `vkGetDeviceProcAddr`, which returns a generic function pointer, or null when the device does
   not have the command, its extension not enabled. Lesson 10's `DeviceFunctions` ([Lesson 10](lesson:10#step-38),
   Step 38) asks the same way. A call through a null pointer crashes, so `Load` checks all thirteen and refuses, with
   an `Error` whose code is `FeatureUnsupported`, when any is missing.
2. **What the device was made with.** A device made with `depthClamp` or `alphaToOne` needs one more state each
   (Step 3). `RecordState` (Step 10) has no device, so `Load`, which has the device, keeps the two
   answers: `EnabledFeatures()` ([Lesson 10](lesson:10#step-28), Step 28) gives what the device was created with.
3. **A shader compiled alone is told what a pipeline would know.** Which stage may follow it: the vertex shader's next
   stage is the fragment shader, and nothing follows the fragment shader. And the push constant ranges and set layouts
   its pipeline layout would have had: the two shaders get the same ones, since a draw needs every bound shader object
   made with "identical or identically defined push constant ranges" and the same for "arrays of descriptor set
   layouts" (`VUID-vkCmdDraw-None-08878`, `VUID-vkCmdDraw-None-08879`).
4. **SPIR-V, measured in bytes.** The code is SPIR-V words with the entry point "main" (the header); the create
   info's size counts bytes, not words.
5. **Both in one call, linked or not.** `vkCreateShadersEXT` makes the pair in one call. With `linked`, each has
   `VK_SHADER_CREATE_LINK_STAGE_BIT_EXT`, which links a shader to "all other shaders created in the same
   vkCreateShadersEXT call" with it. Unlinked, one call still leaves one result to check and one place to clean up:
   the specification says "an application can reliably clean up from a failed call by iterating over the pShaders
   array and destroying every element that is not VK_NULL_HANDLE". The failure is returned as `VulkanCallFailed`,
   with the call's result.
6. **Destroying, a null one skipped.** 1.4.357 lets `vkDestroyShaderEXT` take a null handle ("If shader is not
   VK_NULL_HANDLE, shader must be a valid VkShaderEXT handle"); 1.3.275 did not ("shader must be a valid VkShaderEXT
   handle", `VUID-vkDestroyShaderEXT-shader-parameter` in both). FRG still accepts Vulkan 1.3, so `Destroy` skips a
   null one, as the header says.
7. **Binding, the unused stages to nothing.** On a device made with tessellation and geometry shaders, a draw needs
   those stages bound, if only to nothing (Step 3: 08685 to 08687). Bound to nothing always, they cost one call and
   hold on every device, so `Bind` binds five stages at once: the pair's two, and three nulls.

The figure is how a pair is made and bound.

@figure create_pair

@plan
1. In `Load`: make a `ShaderObjects`. For each of its thirteen members, ask `vkGetDeviceProcAddr`, with the device's
   handle, for the command of the member's type (its name is the type's without `PFN_`), and convert the answer to that
   type.
2. If any of the thirteen is null, return an error with `FeatureUnsupported` saying the device was made without
   `VK_EXT_shader_object`.
3. Keep the device's enabled `depthClamp` and `alphaToOne` features in the object's two flags; return the object.
4. In `CreatePair`: fill two value-initialised `VkShaderCreateInfoEXT`, the first for the vertex stage and the second
   for the fragment stage, each with its type. Flags: `VK_SHADER_CREATE_LINK_STAGE_BIT_EXT` when linked, `0u` when
   not. Next stage: `VK_SHADER_STAGE_FRAGMENT_BIT` for the vertex shader, `0u` for the fragment shader. Code type
   `VK_SHADER_CODE_TYPE_SPIRV_EXT`, the code's size in bytes and its words; entry point `"main"`; the set layouts and
   the push constant ranges given, with their counts.
5. Call the extension's create command once, for both, into two handles that start null.
6. If it failed, destroy each of the two that is not null, and return an error with `VulkanCallFailed`, saying
   `vkCreateShadersEXT` failed, with the call's result. Otherwise return the two as a `ShaderPair`.
7. `Destroy`: destroy the vertex shader if it is not null, and the fragment shader the same way.
8. `Bind`: one bind call for five stages: the vertex and fragment stages get the pair's two shaders; the tessellation
   control, tessellation evaluation and geometry stages get null.

@rules
== Load
`Load` looks up all thirteen with `vkGetDeviceProcAddr`, and any null is `FeatureUnsupported` | an extension's commands come from the device, and the specification's table for `vkGetDeviceProcAddr` gives `NULL` for any command it does not cover, an extension's that is not enabled among them: calling it would crash. The test loads from a device made without the extension and checks the error's code. No check is caught (renders/mutations.out, "load: no check").
`Load` keeps the device's enabled `depthClamp` and `alphaToOne` | the header says so: each adds a state `RecordState` must set. The more-features test fails without either: depth clamp's not kept (renders/mutations.out, "load: features not kept") and alpha to one's (renders/mutations.out, "load: alpha to one not kept").
== CreatePair and Destroy
the vertex shader's `nextStage` is `VK_SHADER_STAGE_FRAGMENT_BIT`, the fragment shader's 0 | linked, Vulkan requires it when the pair is made (`VUID-vkCreateShadersEXT-pCreateInfos-08409`). Unlinked, 1.4.357's `VUID-vkCmdDraw-nextStage-10745` (absent from 1.3.275) asks it of the draw: a shader object bound before the last stage "must have been created with a nextStage including the corresponding bit to the shader object bound to the following graphics stage". Without it, under the tests' messenger, which returns `VK_TRUE`, the layer reports 08409 and stops the creation of the linked pair, and both draw tests fail there, "vkCreateShadersEXT failed" (renders/mutations.out, "create: next stage not given"; renders/keep/create_next_stage_not_given.txt). The tests make the linked pair first and end at that failure, so the unlinked pair was never drawn: 10745 was not seen in the run.
both are SPIR-V, `codeSize` in bytes, entry point `"main"` | the header: SPIR-V words, entry point "main"; `codeSize` counts bytes, and the words are four each. The size given in words is caught: under the tests' messenger, which returns `VK_TRUE`, the layer (1.4.357) reports `VUID-VkShaderCreateInfoEXT-codeSize-08735`, "codeSize must be a multiple of 4", and stops the creation, and both draw tests fail (renders/mutations.out, "create: code size in words"; renders/keep/create_code_size_in_words.txt).
both get the push constant ranges and the set layouts given | the two get the same ones because of 08878 and 08879 (station 3). That the ranges are given at all is 1.4.357's `VUID-VkShaderCreateInfoEXT-codeType-10064` (absent from 1.3.275): "if a push constant block is declared in a shader, then an element of pPushConstantRanges->stageFlags must match stage". Without the ranges, under the tests' messenger, which returns `VK_TRUE`, the layer reports 10064 for the vertex shader, which reads a push constant, and stops the creation; both draw tests fail, "vkCreateShadersEXT failed" (renders/mutations.out, "create: no push constants"; renders/keep/create_no_push_constants.txt). And `vkCmdPushConstants` still takes a pipeline layout, whose range must be "compatible with the push constant range used to create the shader" (`VUID-vkCmdDraw-None-08601`, 1.4.357's words; the test makes one for that). The set layouts left out cannot be seen here, since the test's shaders read no descriptor: checked only by reading it (renders/mutations.out, "create: set layouts ignored (passes)").
with `linked`, both have `VK_SHADER_CREATE_LINK_STAGE_BIT_EXT`; linked or not, both are made in one `vkCreateShadersEXT` call | the header: linked, the two are made together, each with the flag. Linked and unlinked draw the same pixels (Step 2), and no query tells them apart, so the flag is checked only by reading it (renders/mutations.out, "create: never linked (passes)").
a failed call destroys each shader it did make, and returns `VulkanCallFailed` with the call's result | the header: "the VkResult of vkCreateShadersEXT as an error"; the specification's clean-up sentence (station 5). No test makes the call fail: checked only by reading it (renders/mutations.out, "create: nothing destroyed after a failure (passes)").
`Destroy` destroys each shader of the pair that is not null | the header: "a null one is skipped"; 1.3.275 forbids a null handle (station 6). No test passes a pair with a null in it: checked only by reading it (renders/mutations.out, "destroy: a null one destroyed too (passes)").
== Bind
`Bind` binds five stages in one call: the pair to the vertex and fragment stages, nothing to tessellation control, tessellation evaluation and geometry | the header; Step 3. On a device made with the tessellation and geometry features, never bound was 08685 to 08687, bound to nothing was silent. The more-features test fails with two stages bound, and both draw tests with the fragment shader left out (renders/mutations.out, "bind: two stages, not five", "bind: fragment left out"). The task and mesh stages are not bound: a device made with `taskShader` or `meshShader` needs them bound too (`VUID-vkCmdDraw-None-08689` and 08690), and Lesson 89's test makes such a device, with `meshShader`. `Bind` does not do it, so `ShaderObjects` is for devices made without those two features; a draw through it on a device made with them was not measured.

@checks The two draw tests also need Step 10's `RecordState`: they pass there. This step's test, a device without the extension, runs on your GPU; without a Vulkan device it is reported as skipped.

@hint
`vkGetDeviceProcAddr` returns a generic `PFN_vkVoidFunction`: `reinterpret_cast` it to each member's `PFN_...` type
(`static_cast` will not convert one function pointer type into another). A lambda that captures the `VkDevice` makes
thirteen lookups thirteen short lines. `std::span::size_bytes()` is the code size. `ShaderObjects.hpp` only
declares `class Device`: include `<Devices/Device.hpp>` to call `Handle()` and `EnabledFeatures()`, or the compiler
stops at an incomplete type. `Load` is static, so it fills a `ShaderObjects` of its own and returns it.

@pseudo
Load(device):
    each of the thirteen = vkGetDeviceProcAddr(device, its name),
                           cast to its PFN_ type
    if any is null:
        return Error(FeatureUnsupported,
                     "the device was made without VK_EXT_shader_object")
    depthClampFeature_ = device.EnabledFeatures().depthClamp
    alphaToOneFeature_ = device.EnabledFeatures().alphaToOne
    return it

CreatePair(device, vertex, fragment, pushConstants, setLayouts, linked):
    two VkShaderCreateInfoEXT, [0] the vertex, [1] the fragment:
        sType;  flags = LINK_STAGE if linked, else 0
        stage = VERTEX / FRAGMENT;  nextStage = FRAGMENT / 0
        codeType = SPIR-V;  codeSize = the words' size in bytes
        pCode = the words;  pName = "main"
        the set layouts and push constant ranges given
    made = two null handles
    r = vkCreateShadersEXT(device, 2, the infos, nullptr, made)
    if r is not VK_SUCCESS:
        destroy each of made that is not null
        return Error(VulkanCallFailed, "vkCreateShadersEXT failed", r)
    return { made[0], made[1] }

Destroy(device, pair): destroy each of the two that is not null

Bind(cmd, pair): one vkCmdBindShadersEXT of five stages:
    VERTEX = pair.vertex, FRAGMENT = pair.fragment,
    TESSELLATION_CONTROL, TESSELLATION_EVALUATION, GEOMETRY = null

@mine

@seen

## Step 10 · Every state a draw needs on FRG's devices {quick} `void RecordState(VkCommandBuffer cmd, VkExtent2D extent, const Pipelines::DrawState& draw) const;`

@job
`RecordState` records every state a draw with a vertex and a fragment shader object needs on FRG's devices, for one
colour attachment, one sample and no vertex buffers. The viewport and the scissor cover `extent`; Lesson 100's six
come from `draw`; every other state is set to the one value FRG always uses, as the header lists them.

@idea
1. **No pipeline, no defaults.** Every state a pipeline would have fixed is set by a command (Step 3), and a forgotten
   one is a draw the specification calls invalid, not a field left at zero.
2. **The viewport and the scissor, with counts.** With shader objects the draw needs the commands that set them with
   their counts, `vkCmdSetViewportWithCount` and `vkCmdSetScissorWithCount`, the two counts equal: one each here,
   covering the extent given, depths 0 to 1.
3. **Lesson 100's six, by Lesson 100's function.** `RecordDrawState` ([Lesson 100](lesson:100#step-12), Step 12)
   records the cull mode, the front face, the topology and the three depth states from the `DrawState`. No tracker:
   there is no pipeline for one to check against.
4. **Everything else, to the one value FRG uses.** The rasterizer on; the depth bounds test, the stencil test, depth
   bias and primitive restart off, with a stencil op that keeps; polygons filled, one sample, every sample in the mask,
   alpha to coverage off; for the one colour attachment, blending off, an equation that replaces, and every component
   written; and no vertex input.
5. **Set even what this draw does not need.** Some of those values are not needed by every draw: the compare op and
   the depth write only with the depth test on, the stencil op only with the stencil test on, the depth bounds test
   only on a device made with its feature, the blend equation only where blending is on (the 1.4.357 rules below).
   They are set anyway: a value not needed costs a command, a value missing is an error, and a caller that turns the
   depth test on through `draw` finds its compare op already there.
6. **Two only when the device has their feature.** Depth clamp and alpha to one are needed only on a device made with
   `depthClamp` or `alphaToOne` (Step 3), which `Load` (Step 9) kept. Off would be valid without the feature too; to
   record only what a draw on this device needs is FRG's choice.
7. **Core commands by name, the extension's through the members.** The states Vulkan 1.3 made core are called by
   name; the extension's setters are the pointers `Load` kept. `RecordState` changes nothing in the object: the header
   declares it `const`.

The figure is Step 3's list.

@figure states

@plan
1. Record `vkCmdSetViewportWithCount` with one viewport at the origin, the extent's width and height, depths 0 to 1;
   and `vkCmdSetScissorWithCount` with one scissor at the origin, the extent's size.
2. Record `vkCmdSetRasterizerDiscardEnable` with `VK_FALSE`; then Lesson 100's six with `RecordDrawState`, given the
   command buffer and the draw state, and no tracker.
3. Record `vkCmdSetDepthBoundsTestEnable` and `vkCmdSetStencilTestEnable`, each with `VK_FALSE`; `vkCmdSetStencilOp`
   for both faces (`VK_STENCIL_FACE_FRONT_AND_BACK`) with keep, keep, keep and compare always;
   `vkCmdSetDepthBiasEnable` and `vkCmdSetPrimitiveRestartEnable`, each with `VK_FALSE`.
4. If the device was made with depth clamp, record depth clamp off through its member; if with alpha to one, alpha to
   one off the same way.
5. Through the members: polygon mode `VK_POLYGON_MODE_FILL`; rasterization samples `VK_SAMPLE_COUNT_1_BIT`; a sample
   mask for one sample with every bit set; alpha to coverage off.
6. For attachment 0, one attachment, through the members: blending off; an equation of one, zero and add for colour
   and the same for alpha; a write mask of red, green, blue and alpha.
7. Through its member, the vertex input: no bindings and no attributes.

@rules
the viewport and the scissor through `vkCmdSetViewportWithCount` and `vkCmdSetScissorWithCount`, one each, covering `extent`, depths 0 to 1 | `VUID-vkCmdDraw-viewportCount-03417` and `VUID-vkCmdDraw-scissorCount-03418` ask for each with a shader object bound, and `VUID-vkCmdDraw-viewportCount-03419` for equal counts. The test's target is 64 by 32, so a viewport with its sides swapped draws other pixels than the pipeline does. No viewport, and the sides swapped, are each caught (renders/mutations.out, "state: no viewport", "state: width and height swapped").
the rasterizer on, `vkCmdSetRasterizerDiscardEnable` with `VK_FALSE` | `VUID-vkCmdDraw-None-04876` asks for it, and most of the other rules apply only when its current value is `VK_FALSE`. Left out, it is caught (renders/mutations.out, "state: rasterizer discard not set").
Lesson 100's six through `RecordDrawState`, with no tracker | `VUID-vkCmdDraw-None-07840` to 07845, now for shader objects too: the front face whenever the rasterizer is on, the depth write and the compare op when the depth test is on. The test turns culling, the depth test and the depth write off through `draw`. The six left out are caught (renders/mutations.out, "state: Lesson 100 six left out").
the depth bounds test off; the stencil test off, with a stencil op of keep, keep, keep, always for both faces; depth bias off; primitive restart off | `VUID-vkCmdDraw-None-07847` asks for the stencil test, 04877 for depth bias, 04879 for primitive restart: primitive restart left out is caught: under the tests' messenger, which returns `VK_TRUE`, the layer reports 04879 and stops the draw, 0 pixels against the pipeline's 90, and both draw tests fail (renders/mutations.out, "state: no primitive restart"; renders/keep/state_no_primitive_restart.txt). 07846 asks for the depth bounds test only on a device made with `depthBounds`, and 07848 for the stencil op only with the stencil test on: set anyway (station 5), and neither can be seen here, so both are checked only by reading it (renders/mutations.out, "state: no depth bounds test (passes)", "state: no stencil op (passes)").
depth clamp off only when `Load` found the device made with `depthClamp`, alpha to one off only with `alphaToOne` | `VUID-vkCmdDraw-None-07620` and 07625 ask for each only on a device made with its feature; `VUID-vkCmdSetDepthClampEnableEXT-depthClamp-07449` and `VUID-vkCmdSetAlphaToOneEnableEXT-alphaToOne-07607` forbid only `VK_TRUE` without it. The more-features test makes its device with each the GPU offers: each left out is caught (renders/mutations.out, "state: depth clamp never set", "state: alpha to one never set").
polygons filled, 1 sample, a sample mask of all ones, alpha to coverage off | `VUID-vkCmdDraw-None-07621`, 07622, 07623 and 07624 ask for each. The polygon mode left out is caught (renders/mutations.out, "state: polygon mode not set").
for attachment 0: blending off, an equation that replaces (one, zero, add, for colour and for alpha), and all four colour components written | `VUID-vkCmdDraw-None-07627` asks for the enable and 07629 for the write mask; 1.4.357's `VUID-vkCmdDraw-None-10864` asks for the equation only where blending is on (station 5). A write mask of 0 fails both draw tests, the triangle missing: 0 pixels against the pipeline's 90 (renders/mutations.out, "state: nothing written"; renders/keep/state_nothing_written.txt). With blending off the equation is not needed, and left out the layer said nothing (Step 3) and every test passes: checked only by reading it (renders/mutations.out, "state: no blend equation").
no vertex input: the vertex input command with no bindings and no attributes | `VUID-vkCmdDraw-None-04914` asks for it with a vertex shader object bound, with no vertex buffers or with some. Left out, under the tests' messenger (`VK_TRUE`) the layer reports 04914 (Step 3) and stops the draw, 0 pixels against the pipeline's 90, and both draw tests fail (renders/mutations.out, "state: no vertex input"; renders/keep/state_no_vertex_input.txt).

@checks Both tests draw on your GPU with shader objects: without them, or without a Vulkan device, they are reported as skipped, and say why. The second makes its device with each of `depthClamp`, `alphaToOne`, `tessellationShader` and `geometryShader` the GPU offers.

@hint
The core commands (`vkCmdSetViewportWithCount` and the rest down to `vkCmdSetPrimitiveRestartEnable`, with
`VK_STENCIL_FACE_FRONT_AND_BACK` for the stencil op) are called by name; the extension's go through the members `Load`
filled. A `VkColorBlendEquationEXT` has six fields, colour's two factors and op, then alpha's. The sample mask and the
blend enables are passed by pointer, as arrays of one.

@pseudo
viewport = { 0, 0, extent.width, extent.height, depths 0 to 1 }
vkCmdSetViewportWithCount(cmd, 1, &viewport)
vkCmdSetScissorWithCount(cmd, 1, { offset 0, extent })
vkCmdSetRasterizerDiscardEnable(cmd, FALSE)
RecordDrawState(cmd, draw)                        (Lesson 100's six)
vkCmdSetDepthBoundsTestEnable(cmd, FALSE)
vkCmdSetStencilTestEnable(cmd, FALSE)
vkCmdSetStencilOp(cmd, FRONT_AND_BACK, KEEP, KEEP, KEEP, ALWAYS)
vkCmdSetDepthBiasEnable(cmd, FALSE)
vkCmdSetPrimitiveRestartEnable(cmd, FALSE)
if depthClampFeature_: depthClamp_(cmd, FALSE)
if alphaToOneFeature_: alphaToOne_(cmd, FALSE)
polygonMode_(cmd, FILL)
samples_(cmd, 1 sample)
sampleMask_(cmd, 1 sample, a mask of all ones)
alphaToCoverage_(cmd, FALSE)
blendEnable_(cmd, attachment 0, 1, { FALSE })
blendEquation_(cmd, attachment 0, 1,
               { ONE, ZERO, ADD,  ONE, ZERO, ADD })    (it replaces)
writeMask_(cmd, attachment 0, 1, R | G | B | A)
vertexInput_(cmd, no bindings, no attributes)

@mine

@seen

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 101)
TestEngine.bat 101
REM this lesson and every one before it
TestEngine.bat 101 upto
```

@tests
The support is what Vulkan reports for it | support
Libraries cost one part a shader and one link a combination | parts and links
A link needs each of the four parts once, and retained information to optimise | the link
A device made without the extension has no shader object commands to load | no extension
Shader objects draw the triangle a pipeline draws, with every state recorded | shader objects
Shader objects draw on a device made with each of depth clamp, alpha to one, tessellation and geometry shaders it offers | more features

**Done when** all 6 pass, and `TestEngine.bat 101 upto` passes too. Four need a GPU; the last two need one with shader
objects; elsewhere they are skipped, and say so. The last makes its device with each of `depthClamp`, `alphaToOne`,
`tessellationShader` and `geometryShader` the GPU offers. The course's GPU offers all four; an AMD Radeon RX 9070 XT
does not offer `alphaToOne` (the learner's reports from that GPU list "the GPU lacks alphaToOne" among the skipped
tests), so on that GPU this test draws without alpha to one. In the learner's report of 10 November it was skipped:
"the GPU lacks shader objects, depthClamp, alphaToOne, tessellationShader or geometryShader", five features, of which
that GPU lacks only `alphaToOne` (its gpuinfo file). In the report of 11 November that skip was gone, and the whole
suite passed there, 1228 of 1228. Both runs were of the course's earlier edition, before FRG:
this edition has not been run on that GPU yet.

Of 39 small changes to the reference code for this lesson, 27 were caught by these tests (`renders/mutations.py`,
`renders/mutations.out`; each run's whole output is in `renders/keep/`). The twelve others cannot be seen here, and
Steps 7 to 10 say so at each. Two need another GPU: the feature structures chained without asking for the extensions
first, and fast linking read from the library feature, where the course's GPU has both extensions and fast linking
(Step 4). One changes nothing on any GPU: the features asked for with neither extension, where the chain is empty and
every answer stays false (Step 7, station 4). Two are paths no test takes: the clean-up after a failed `vkCreateShadersEXT`, and a pair with a null
shader given to `Destroy`. Two are orders and words no test reads: the optimisation's problem before the four parts',
and a VUID in a missing part's sentence. Five cannot be seen through pixels or the layer: the pair never linked, which
draws the same pixels as linked (Step 2), and no query tells a linked shader from an unlinked one; the set layouts left
out, which a shader that reads no descriptor cannot show; the blend equation left out, which matters only with
blending on, which `RecordState` never turns on (Step 3); the depth bounds test left out, which matters only on a device with the `depthBounds` feature, and the
course's GPU has none; and the stencil op left out, which matters only with the stencil test on, which `RecordState`
never turns on.

@box At work
A renderer that meets a new combination of shaders in the middle of a frame has a choice: build the whole pipeline
there and stall, or link it from parts compiled at load time, which a GPU that reports fast linking makes cheap. Shader
objects take the other road: the extension's description calls them "a more flexible alternative to VkPipeline
objects, which may be helpful in certain use cases" (the 1.4.357 specification's words), and they suit code written for APIs that bind stages and set state one at a time, at the price
Step 3 measured: every state set, every draw.
@end

# Where this shows up next

- [Lesson 102](lesson:102) is variable rate shading.
