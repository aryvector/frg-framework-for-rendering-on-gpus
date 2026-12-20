lesson: 101
title: Shader objects and pipeline libraries
emoji: 🧩
kind: Engine
shape: 4
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then four steps, each tested.

# Warm-up

One fixit from Lesson 100, about ten minutes. A colleague's mirror test gets three of seven statues wrong: two mirrors
it misses, and one rotation it takes for a mirror. Before you open a hint, say what a transform must do for its object
to be mirrored.

@fixit 100a

# Before you start

@outcome
Two ways around building every pipeline whole: pipeline libraries, linked from parts built once, and shader objects,
with no pipeline. Measured first on the course's GPU. Then `ShaderObjects.cpp`: what the device supports, what
a set of shaders costs as parts and links, the rules of a link, and shader objects made, bound and given every state.

**Time:** about two hours. Ten minutes of warm-up, thirty of reading with measurements, then four steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Three ways to draw {background}

**What it is for.** [Lesson 99](lesson:99#step-2), Step 2, counted pipelines: every combination of shader features is
a pipeline of its own, compiled whole. Lesson 100 took six fixed states out of that count. What is left is the
shaders. A pipeline built whole compiles its shaders again in every combination they appear in: three vertex shaders
and three fragment shaders make 9 pipelines and 18 shader compilations, though only 6 shaders exist.

**Where it sits.** A graphics pipeline has four parts:

| Part | What it holds |
|---|---|
| vertex input interface | the vertex buffers' bindings and attributes, and the topology |
| pre-rasterization shaders | the vertex shader, with the viewport and the rasterization state |
| fragment shader | the fragment shader, with the depth and stencil tests |
| fragment output interface | the attachments' formats, and blending |

One new word: a
{{pipeline library|pipeline library|pipeline libraries|A pipeline made with VK_PIPELINE_CREATE_LIBRARY_BIT_KHR that holds one or more of the four parts of a graphics pipeline; a complete pipeline is linked from libraries that hold the four between them.}}
is a pipeline that holds one or more of the four parts, made with `VK_PIPELINE_CREATE_LIBRARY_BIT_KHR`
(`VK_EXT_graphics_pipeline_library`). A complete pipeline is *linked* from libraries that hold the four between them.

A second new word: a
{{shader object|shader object|shader objects|One shader stage compiled alone by vkCreateShadersEXT (VK_EXT_shader_object) and bound alone with vkCmdBindShadersEXT; with no pipeline bound, every state is set by commands.}}
is one stage compiled alone by `vkCreateShadersEXT` and bound alone by `vkCmdBindShadersEXT`
(`VK_EXT_shader_object`). There is no pipeline, so every state a pipeline would have fixed is set by a command, as
Lesson 100 set six.

@figure two_ways

**One set of shaders, by numbers.** Three vertex shaders, three fragment shaders, one output:

| The way | Made once | Made for each of the 9 combinations | The states |
|---|---|---|---|
| a pipeline built whole | nothing | a pipeline: its two shaders compiled | fixed in the pipeline |
| pipeline libraries | 8 parts: 1 vertex input, 3 + 3 shaders, 1 output | a link | fixed in the parts |
| shader objects | 6 shader objects | nothing: two are bound | each one set by a command |

## Step 2 · Measured: the same triangle, by shader objects {background}

A triangle, A, drawn with the shaders of Lesson 100's tests: corners (-0.3, -0.3), (0.3, -0.3) and (0, 0.3), [[moved]]
by an offset from a push constant. Its red channel is its [[id]] plus 1, so its pixels can be counted. Drawn by a
pipeline; then by a vertex and a fragment shader object made in one `vkCreateShadersEXT` call with
`VK_SHADER_CREATE_LINK_STAGE_BIT_EXT`, and in one call without that flag, every state set. Measured by
`renders/measure101.cpp`, which `renders/make.py` builds with cl and runs on this machine's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, under validation layer 1.4.357, into a 64 by 64 target. The specification's words
for each VUID in `make.out` are in `renders/words.out`.

@terminal renders/make.out 1-14

Section 1: the course's GPU offers both ways, and fast linking. Then the same 200 pixels three times. With the flag
the two are *linked*: a draw with one of them bound needs the other bound too. `VUID-vkCmdDraw-None-08698` was
reported when the fragment object was left out (`renders/keep/bind_fragment_left_out.txt`). Without it, either may be
bound beside another shader (the rule's reading, not measured here). So linking gives up Step 1's reuse: three by
three, linked, is nine pairs, 18 shader objects (arithmetic).

## Step 3 · Measured: every state, set {background}

The same draw with every state set but one, for each of 22 commands in turn, recorded and never submitted, the layer
(1.4.357) watching. Each line is a VUID it reported; "in all" counts every report:

@terminal renders/make.out 15-69

@figure states

- **Sixteen were asked for**: each command left out brought its VUID. The viewport and the scissor each also brought
  03419, which wants their two counts equal and found one of them 0.
- **Five were not, because another value or a feature made them unused**: the depth write and the compare op with
  the depth test off, and the stencil op with the stencil test off. So were the blend equation with blending off, and
  the depth bounds test on a device made without the `depthBounds` feature.
- **One the specification asks for, and the layer did not report**: the front face, `VUID-vkCmdDraw-None-07841`,
  needed with a shader object bound whenever "the current value of rasterizerDiscardEnable is VK_FALSE". As in
  [Lesson 84](lesson:84#step-4), Step 4, the layer's silence is no proof.
- **The unused stages**: on this device, made without the tessellation and geometry shader features, bound to nothing
  or never bound, the layer said nothing.

@details Deeper: the 22 commands, each VUID, and the two extra reports
Fourteen of the 22 are core in Vulkan 1.3 (Lesson 100's six among them), seven are
`VK_EXT_extended_dynamic_state3`'s, and `vkCmdSetVertexInputEXT` is `VK_EXT_vertex_input_dynamic_state`'s. The
registry lists those last eight under the shader object extension too.

The sixteen:

- the viewport 03417, the scissor 03418, the rasterizer discard 04876, the cull mode 07840;
- the depth test 07843, the stencil test 07847, depth bias 04877, primitive restart 04879;
- the topology 07842, the polygon mode 07621, the samples 07622, the sample mask 07623;
- alpha to coverage 07624, the blend enable 07627, the write mask 07629;
- and the vertex input 04914 ("If there is a shader object bound to the VK_SHADER_STAGE_VERTEX_BIT stage ... then
  vkCmdSetVertexInputEXT must have been called", with no vertex buffers or with some).

Two missing values were judged as well. With no topology set, the layer also gave 10748, a rule about point lists: its
message reads the topology as `VK_PRIMITIVE_TOPOLOGY_POINT_LIST`, the value 0, though nothing set it. With no sample
count set it gave 08644 (the attachments' sample count must match) beside 07622, three reports in all for the two,
its message reading "Unhandled VkSampleCountFlagBits" for the count never given. Neither is a second mistake: each
comes from the one command left out.

The five unused ones, in 1.4.357's words:

- 07844 and 07845 ask for the depth write and the compare op only when "the current value of depthTestEnable is
  VK_TRUE";
- 07848 asks for the stencil op only when "the current value of stencilTestEnable is VK_TRUE";
- 10864 asks for the blend equation only "for all active color attachments with the blendEnable current value of
  VK_TRUE";
- 07846 asks for the depth bounds test only "If the depthBounds feature is enabled".

Which states a draw needs depends on the device's features and extensions: the list here is this device's, and the
specification names more (logicOp, depthClipEnable, and extensions such as `VK_EXT_provoking_vertex` each add one).
@end

The same draw, every state above set, on devices made with more features (the program numbers its own sections; its
"section 3" is this page's Step 2):

@terminal renders/make.out 99-115

- **A feature can add a state**: made with `depthClamp`, the draw needed `vkCmdSetDepthClampEnableEXT` (07620); with
  `alphaToOne`, `vkCmdSetAlphaToOneEnableEXT` (07625). Each set, the layer said nothing.
- **The unused stages, again**: made with `tessellationShader` and `geometryShader`, the draw needed the tessellation
  and geometry stages bound, if only to nothing. The rules, 08685 to 08687: "vkCmdBindShadersEXT must have been
  called in the current command buffer with pStages with an element of" each stage. Bound to nothing, the layer said
  nothing.

## Step 4 · Measured: a pipeline from four parts {background}

The four parts built as libraries and linked into a pipeline, as they are and with
{{link-time optimisation|link-time optimisation|link-time optimisation,LTO|A link of pipeline libraries made with VK_PIPELINE_CREATE_LINK_TIME_OPTIMIZATION_BIT_EXT, which asks the driver to optimise the linked pipeline as a whole; it needs every part made with VK_PIPELINE_CREATE_RETAIN_LINK_TIME_OPTIMIZATION_INFO_BIT_EXT.}}
(LTO: the driver is asked to optimise the linked pipeline as a whole). Then three vertex shaders and three fragment
shaders, every combination linked. Then a link without its fragment output part:

@terminal renders/make.out 70-98

@figure library

The program's messenger returns `VK_FALSE`: a call the layer reports goes on to the driver. The tests' messenger
returns `VK_TRUE`: the layer stops the call, as in the last two cases.

- **Linked as they are**, the same 200 pixels. The GPU reports `graphicsPipelineLibraryFastLinking` true: by its
  name, it links parts fast; no link was timed here.
- **Link-time optimisation** needs every part made with
  `VK_PIPELINE_CREATE_RETAIN_LINK_TIME_OPTIMIZATION_INFO_BIT_EXT`. These were not: 06609, once for each part.
- **Three by three**: 8 parts, 9 links, 6 shader compilations against Step 1's 18 (counted, not timed).
- **A part missing**: `VUID-VkGraphicsPipelineCreateInfo-flags-08909`, "the pipeline must define fragment output
  interface state and fragment shader state or include those states in linked pipeline libraries". Let through, the
  call returned `VK_SUCCESS`. Only the layer caught it, and a program can run without the layer.

## Step 5 · What the framework decides {background}

- **Ask first**: each extension, its feature, and whether linking is fast.
- **Count before building**: the parts and links a set of shaders costs.
- **Check a link itself**, since only the layer caught Step 4's missing part: each of the four parts held exactly
  once, and optimisation only of parts that kept what it needs.
- **Shader objects made in pairs**, the vertex shader's next stage the fragment shader; the unused stages bound to
  nothing.
- **Every state recorded**, the unused five and the front face too: a value not needed costs a command, a value
  missing is an error.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Shaders/ShaderObjects.cpp` (new) | the support; parts and links; the shader objects; every state | 7 to 10 |

`Shaders/ShaderObjects.hpp` is given, with `ShaderObjectSupport`, `LibraryPlan`, `ShaderPair` and `ShaderObjects`.
The new file starts with the module's `Pch.hpp`, its own header, and `<Devices/Device.hpp>` (the header only names
the class `Device`; `Load` calls two of its functions). Its definitions go inside `FRG::Shaders`, with
`using namespace` lines for `FRG::Core`, `FRG::Devices` and `FRG::Pipelines` (`DrawState`, `RecordDrawState`). Run
`TestEngine.bat 101` before writing anything. All 6 tests wait:

@terminal sim/step-0.txt 4-19

# Part 3 · Build it

## Step 7 · What the device supports {quick sim=7} `ShaderObjectSupport QueryShaderObjects(VkPhysicalDevice physical);`

`QueryShaderObjects` says what a GPU offers of the two ways around whole pipelines, in a `ShaderObjectSupport`
(given): each extension, its feature, and fast linking. Its five `bool`s start false. It cannot fail.

Re-explained from [Lesson 100](lesson:100#step-9), Step 9: `vkEnumerateDeviceExtensionProperties`, called once for the
count and once for the list, gives the GPU's extensions. A feature comes in an extension's structure put in the
`pNext` chain of a `VkPhysicalDeviceFeatures2` ([Lesson 06](lesson:6#step-5), Step 5), filled by
`vkGetPhysicalDeviceFeatures2`; a property the same way, through `VkPhysicalDeviceProperties2`. Each structure carries
its own `sType`, and an extension's structure may be asked for only when the GPU lists that extension. New here: two
extensions, either of which may be missing, so the chain holds one structure, both, or none.

With `device` an FRG device on the course's GPU:

```
ShaderObjectSupport s = QueryShaderObjects(device.PhysicalHandle());
// s.shaderObjectExtension, s.shaderObject: true
// s.libraryExtension, s.graphicsPipelineLibrary, s.fastLinking: true
```

**The contract.** `shaderObjectExtension` and `libraryExtension` are `VK_EXT_shader_object` and
`VK_EXT_graphics_pipeline_library` found by name. Only with its extension is a feature structure in the chain and its
feature read: `shaderObject` from `VkPhysicalDeviceShaderObjectFeaturesEXT`, `graphicsPipelineLibrary` from
`VkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT`. Only with the library extension is `fastLinking` read, from the
property `graphicsPipelineLibraryFastLinking` of `VkPhysicalDeviceGraphicsPipelineLibraryPropertiesEXT`.

@byhand
Q: The shader object extension's name never compared. What does `s` hold, and what do the tests say?
A: `shaderObjectExtension` and `shaderObject` false; the library's three still true. The support's test fails, and the two drawing tests are skipped, "the GPU lacks shader objects": 3 of 4 passing ("support: objects never found" in `renders/mutations.out`).
Q: `graphicsPipelineLibrary` set to false rather than read. Which answers change?
A: That one alone: `fastLinking` is still read from its own property. The support's test fails ("support: library feature never read").
Q: The feature structures chained whether or not their extensions are there, or `fastLinking` taken from the library feature. What does the course's GPU show?
A: Nothing. It has both extensions, and both the feature and the property are true. So every answer is the same and every test passes ("support: structures always chained (passes)", "support: fast linking from the feature (passes)"). Checked only by reading your code.

**Also required.** Each structure value-initialised (`{}`) with its `sType`. With neither extension, return before
`vkGetPhysicalDeviceFeatures2`: FRG's choice, since an empty chain gives the same answers ("support: features asked
for with neither (passes)"), so checked only by reading. No validation error: the test listens to the layer.

**Write** `QueryShaderObjects`, the first function of the new `ShaderObjects.cpp`.

@details Need a reminder? A pointer to a pointer
If `q` is an `int*`, then `int** p = &q;` holds the address of `q` itself, not what `q` points at. `*p` is `q`:
assigning to `*p` changes `q`, not a copy of it.
@end

@mine

@seen One of the 6: the support.

## Step 8 · Parts, links, and the rules of a link {think sim=8} `LibraryPlan PlanLibraries(uint32_t vertexShaders, uint32_t fragmentShaders, uint32_t outputs) noexcept;   std::vector<std::string> ValidateLibraryLink(std::span<const VkGraphicsPipelineLibraryFlagsEXT> parts, bool linkTimeOptimization, bool partsRetainLinkInfo);`

`PlanLibraries` counts what a set of shaders costs built as pipeline libraries: the parts built, the pipelines linked
from them, and the whole pipelines the same combinations would be. `ValidateLibraryLink` checks a link before it is
made and returns every problem, one sentence each; empty when the link is sound. Neither calls Vulkan.

**Parts add up, links multiply.** A combination is one vertex shader, one fragment shader and one output. Each of
them is a part, built once. The vertex input holds no shader, only the vertex buffers' [[layout]], so one serves every
combination (the header: as long as every vertex shader reads the same layout). A link is made for each combination.
Step 4's 3, 3 and 1: parts 1 + 3 + 3 + 1 = 8, links 3 × 3 × 1 = 9. With any count 0 no combination exists: nothing.

**A library's part flags.** A library is made with a `VkGraphicsPipelineLibraryFlagsEXT`: one bit for each part it
holds, `VK_GRAPHICS_PIPELINE_LIBRARY_VERTEX_INPUT_INTERFACE_BIT_EXT` and three more. A vertex input and its vertex
shader may be one library, two bits set. Below, `input`, `vertex`, `fragment` and `output` stand for the four bits.

```
LibraryPlan plan = PlanLibraries(3u, 3u, 1u);   // plan: parts 8, links 9, wholePipelines 9
std::vector<VkGraphicsPipelineLibraryFlagsEXT> parts = {input, vertex, fragment, output};
std::vector<std::string> p = ValidateLibraryLink(parts, false, false);   // p: empty
parts.pop_back();                               // the output part left out
p = ValidateLibraryLink(parts, false, false);   // p: "no library holds the fragment output interface part"
```

**The contract.** `PlanLibraries`: all 0 when any count is 0; else parts 1 plus the three counts, links and
`wholePipelines` their product. `ValidateLibraryLink`: the sentences of the table below, in its last row's order.

More cases, each a test's:

| The call | Result | Why |
|---|---|---|
| `PlanLibraries(10u, 20u, 2u)` | parts 33, links 400, `wholePipelines` 400 | 1 + 10 + 20 + 2; 10 × 20 × 2 |
| `PlanLibraries(4u, 0u, 1u)` | all 0 | no fragment shader, no combination |
| two libraries, `input \| vertex` and `fragment \| output` | empty | each part's bit is among one library's flags |
| the four, then `vertex` again | "2 libraries hold the pre-rasterization shaders part": "N libraries hold the NAME part" | held twice: against 06611 |
| the four, optimisation asked for, the information kept | empty | |
| the four, optimisation asked for, not kept | one sentence: "link-time optimisation of libraries made without VK_PIPELINE_CREATE_RETAIN_LINK_TIME_OPTIMIZATION_INFO_BIT_EXT", a space, and `VUID-VkGraphicsPipelineCreateInfo-flags-06609` in round brackets | Step 4's link |
| no libraries, optimisation asked for, not kept | five: "no library holds the NAME part" for the vertex input interface, pre-rasterization shaders, fragment shader and fragment output interface, in that order, then 06609's | the parts first |

@details Deeper: why all four parts, and why once
`VUID-VkGraphicsPipelineCreateInfo-flags-08909` asks for the fragment shader and fragment output parts when the
rasterizer is on; other rules ask for the rest only under conditions on the libraries' flags. FRG's pipelines always
have a vertex shader and the rasterizer on, and FRG asks for all four. "Once" is the specification's: the libraries
"must not include any state subset already defined ... by any other pipeline library"
(`VUID-VkGraphicsPipelineCreateInfo-pLibraries-06611`); a part held twice was not measured here.
@end

@byhand
Q: A vertex input part counted for each vertex shader. What is `parts` for Step 4's 3, 3, 1?
A: 10 where 8 is right: 2 × 3 + 3 + 1. The plan's test fails ("plan: a vertex input per vertex shader" in `renders/mutations.out`).
Q: The three counts added instead of multiplied. What is `links` for 3, 3, 1?
A: 7, not 9 ("plan: links summed").
Q: The check for 0 left out. What does `PlanLibraries(4u, 0u, 1u)` give?
A: parts 6 and links 0: parts built for a set no pipeline can use. The test expects all 0 ("plan: zero not checked").
Q: A library counted as holding a part only when its flags equal the part's bit. What does the two-library row give?
A: Four problems, one a part, for a sound link ("link: one library a part").
Q: The optimisation's sentence added before the four parts'. What does the last row give, and does a test see it?
A: Its sentence first. The test only counts five, so the order is checked only by reading your code ("link: the optimisation first (passes)").

**Also required.** No VUID in the parts' sentences: the header says so, and no test reads the words around the part's
name, so checked only by reading ("link: a VUID in the missing part's words (passes)"). `noexcept` on
`PlanLibraries`, as in the header: MSVC 19.51 refuses a definition without it, error C2382, "redefinition; different
exception specifications".

**Write** `PlanLibraries` and `ValidateLibraryLink`.

@details Need a reminder? std::to_string
`std::to_string` (`<string>`) gives a number's decimal text as a `std::string`. `+` joins two strings only when at
least one side is a `std::string`: two string literals cannot be added.
@end

@nudge
How many vertex input parts does a plan need, whatever the number of vertex shaders?

@nudge
A library's flags may hold several bits. Which operator asks whether one bit is among them?

@nudge
The test of the last row counts five sentences. Which four come first?

@mine

@seen Two more: the plan, and the link.

## Step 9 · Shader objects {think sim=9} `static Core::Result<ShaderObjects> Load(const Devices::Device& device);   Core::Result<ShaderPair> CreatePair(VkDevice device, std::span<const uint32_t> vertex, std::span<const uint32_t> fragment, std::span<const VkPushConstantRange> pushConstants, std::span<const VkDescriptorSetLayout> setLayouts, bool linked) const;   void Destroy(VkDevice device, const ShaderPair& pair) const;   void Bind(VkCommandBuffer cmd, const ShaderPair& pair) const;`

A `ShaderObjects` (given) holds the extension's commands, looked up from a device, and makes, destroys and binds shader
objects with them. A `ShaderPair` (given) is a vertex and a fragment shader object.

**`Load`.** Re-explained from [Lesson 10](lesson:10#step-38), Step 38 (`DeviceFunctions`): an extension's commands are
not in the loader's library. `vkGetDeviceProcAddr(device, "vkCreateShadersEXT")` asks the device for one by name and
returns a generic function pointer, `PFN_vkVoidFunction`, or null when the device was made without the extension; a
call through null crashes. `Load` asks for the thirteen the header's members hold (three for shaders, ten state
setters for Step 10), each converted to its member's type. `DeviceFunctions` would load all 373; `ShaderObjects` asks
only for the thirteen it calls, so one check for null in `Load` covers every call after (FRG's choice). It also keeps
whether the device was made with `depthClamp` and `alphaToOne`: `EnabledFeatures()` ([Lesson 10](lesson:10#step-28),
Step 28) says, and each adds a state Step 10 sets.

**`CreatePair`.** A shader compiled alone is told what a pipeline would know, in a `VkShaderCreateInfoEXT`:

- its `stage`;
- `nextStage`, which stage may follow it;
- `flags`, with `VK_SHADER_CREATE_LINK_STAGE_BIT_EXT` when `linked`;
- its SPIR-V (`codeType`, `codeSize` in bytes, `pCode`) and entry point `pName`;
- the set layouts and push constant ranges, with their counts.

@details The two create infos, field by field
| Field | The vertex shader | The fragment shader |
|---|---|---|
| `stage` | `VK_SHADER_STAGE_VERTEX_BIT` | `VK_SHADER_STAGE_FRAGMENT_BIT` |
| `nextStage`: which stage may follow it | `VK_SHADER_STAGE_FRAGMENT_BIT` | 0: none |
| `flags` | `VK_SHADER_CREATE_LINK_STAGE_BIT_EXT` when `linked`, else 0 | the same |
| `codeType`, `codeSize`, `pCode`, `pName` | SPIR-V, its size in bytes, its words, `"main"` | the same |
| set layouts and push constant ranges, with their counts | the ones given | the same ones |
@end

The set layouts and push constant ranges are what a pipeline layout ([Lesson 30](lesson:30#step-2), Step 2) would have
given. A draw needs every bound shader object made with "identical or identically defined" push constant ranges and
set layouts (VUIDs 08878 and 08879). One `vkCreateShadersEXT` call makes both, into an array of two handles that
start null.

**`Bind`.** `vkCmdBindShadersEXT(cmd, count, stages, shaders)` gives stage k the shader k; a null shader leaves that
stage bound to nothing. `Bind` binds, in one call, the pair and null to each stage Step 3
found a draw needs bound on a device made with more features.

@figure create_pair

Here `plain` is a device made without the extension, and `device` one made with it and its `shaderObject` feature.
`vertex` and `fragment` are the tests' two shaders as SPIR-V words (Step 2's), `ranges` their one push constant range,
for the vertex stage, and `{}` no set layouts:

```
Result<ShaderObjects> none = ShaderObjects::Load(plain);      // none: an error, FeatureUnsupported
Result<ShaderObjects> objects = ShaderObjects::Load(device);  // objects: the thirteen commands found
Result<ShaderPair> pair = objects->CreatePair(device.Handle(), vertex, fragment, ranges, {}, true);
                                                              // pair->vertex, pair->fragment: two shader objects
objects->Destroy(device.Handle(), *pair);                     // the layer said nothing, here or before
```

**The contract.** `Load`: `FeatureUnsupported` if any of the thirteen is null, else the two features kept.
`CreatePair`: both in one call, or `VulkanCallFailed` with the call's result and no handle left. `Destroy` skips null.

@byhand
Q: `Load` without its check for null. What does the trace's first line give?
A: A `ShaderObjects` of null pointers, and no error. "A device made without the extension has no shader object commands to load" fails ("load: no check" in `renders/mutations.out`).
Q: The vertex shader's `nextStage` left 0. What happens at `CreatePair`, under the tests' messenger?
A: The layer (1.4.357) reports `VUID-vkCreateShadersEXT-pCreateInfos-08409`: "vkCreateShadersEXT(): pCreateInfos[0].flags is VK_SHADER_CREATE_LINK_STAGE_BIT_EXT, but nextStage (VkShaderStageFlags(0)) does not equal the logically next stage (VK_SHADER_STAGE_FRAGMENT_BIT) which also has the VK_SHADER_CREATE_LINK_STAGE_BIT_EXT bit." The tests' messenger stops the call: both drawing tests fail, "vkCreateShadersEXT failed" (`renders/keep/create_next_stage_not_given.txt`).
Q: No push constant ranges given. What then?
A: The vertex shader reads a push constant, so the layer reports `VUID-VkShaderCreateInfoEXT-codeType-10064`: "vkCreateShadersEXT(): pCreateInfos[0] shader [VK_SHADER_STAGE_VERTEX_BIT] is using push constants, but no VkPushConstantRange were found in VkShaderCreateInfoEXT::pPushConstantRanges." The call is stopped, and both drawing tests fail (`renders/keep/create_no_push_constants.txt`).
Q: `codeSize` given in words. The tests' vertex shader is 534 words. What size does the layer see?
A: 534 bytes where 2136 are meant, and 534 is no multiple of 4: the layer reports `VUID-VkShaderCreateInfoEXT-codeSize-08735`, whose rule reads "If codeType is VK_SHADER_CODE_TYPE_SPIRV_EXT, codeSize must be a multiple of 4". The call is stopped, and both drawing tests fail (`renders/keep/create_code_size_in_words.txt`).

**Also required**, each checked only by reading, as no test can see it (`renders/mutations.out`, each "(passes)"):

- the set layouts given to both, since the tests' shaders read no descriptor;
- the link flag, since linked and unlinked draw the same pixels (Step 2);
- the clean-up after a failed call, which no test makes fail;
- `Destroy` skipping a null handle, which no test passes.

So is the error a failed call returns, `VulkanCallFailed` with the call's result: no
mutation tried it. `Bind` binds five stages, not two: the more-features test fails with two ("bind: two
stages, not five").

@details Deeper: the task and mesh stages
`Bind` leaves them unbound, so a device made with `taskShader` or `meshShader`, as Lesson 89's test makes, would need
them bound too (`VUID-vkCmdDraw-None-08689` and 08690). `ShaderObjects` is for devices made without those two; a draw
through it on such a device was not measured here.
@end

**Write** `Load`, `CreatePair`, `Destroy` and `Bind`.

@details Need a reminder? reinterpret_cast
`static_cast` converts between related types, such as two number types or a class and its base. Between two
unrelated function pointer types it refuses: MSVC 19.51 says error C2440, "cannot convert from 'PFN_vkVoidFunction'
to 'PFN_vkCreateShadersEXT'". `reinterpret_cast<T>(x)` takes the value as type `T`, unchecked.
@end

@nudge
What does `vkGetDeviceProcAddr` return for a command the device does not have, and what would calling it do?

@nudge
`codeSize` counts bytes. What does a `std::span` of words offer for that?

@nudge
A failed call may still have made one of the two. Which handles are yours to destroy?

@mine

@seen One more: no extension. The two drawing tests wait for Step 10's `RecordState`.

## Step 10 · Every state a draw needs on FRG's devices {quick sim=10} `void RecordState(VkCommandBuffer cmd, VkExtent2D extent, const Pipelines::DrawState& draw) const;`

`RecordState` records every state of Step 3's list, for one colour attachment, one sample and no vertex buffers.
Lesson 100's six come from `draw` through `RecordDrawState` ([Lesson 100](lesson:100#step-12), Step 12, re-explained:
it records the cull mode, front face, topology, depth test, depth write and compare op of a `DrawState`; here with no
tracker). The core commands are called by name; the extension's through the members `Load` filled.

Here `cmd` records inside a rendering into a 64 by 32 target, the test's, and triangle A's push constants are pushed
before the draw:

```
objects->Bind(cmd, *pair);                     // vertex and fragment bound; the other three stages: nothing
DrawState state;                               // Lesson 100's six, at their defaults
state.cullMode = VK_CULL_MODE_NONE;
state.depthTest = state.depthWrite = false;    // state: nothing culled, no depth test
objects->RecordState(cmd, {64u, 32u}, state);  // every state a draw needs, set
vkCmdDraw(cmd, 3u, 1u, 0u, 0u);                // triangle A: 90 pixels; the layer said nothing
```

**The contract.** One call for each state of Step 3's list, for attachment 0; Lesson 100's six through
`RecordDrawState`; depth clamp and alpha to one only on a device `Load` found made with each. Each value the plain
one: viewport and scissor the whole `extent`, the rasterizer on, polygons filled, one sample, every sample and colour
bit written, everything else off, no vertex input.

@details Each state, its command and its value
| State | Command | Value |
|---|---|---|
| viewport, scissor | `vkCmdSetViewportWithCount`, `vkCmdSetScissorWithCount` | one each, at the origin, `extent`; depths 0 to 1 |
| rasterizer discard | `vkCmdSetRasterizerDiscardEnable` | `VK_FALSE`: the rasterizer on |
| Lesson 100's six | `RecordDrawState` | from `draw` |
| depth bounds test, stencil test, depth bias, primitive restart | each one's `vkCmdSet...Enable` | `VK_FALSE` |
| stencil op | `vkCmdSetStencilOp`, `VK_STENCIL_FACE_FRONT_AND_BACK` | keep, keep, keep, always |
| depth clamp, alpha to one | the members, only on a device `Load` found made with each | `VK_FALSE` |
| polygon mode; samples; sample mask; alpha to coverage | the members | fill; 1 sample; every bit set; `VK_FALSE` |
| blend enable, blend equation, write mask, for attachment 0 | the members | off; one, zero, add for colour and for alpha; R, G, B, A |
| vertex input | the member | no bindings, no attributes |
@end

@byhand
Q: The viewport and the scissor with width and height swapped. What does the draw give?
A: 76 pixels, not 90: a target that is not square shows the swap, which is why the test's is 64 by 32. Both drawing tests fail ("state: width and height swapped").
Q: The write mask 0. How many pixels?
A: 0: nothing is written, and both drawing tests fail ("state: nothing written").
Q: The vertex input left out. What does the layer say, and what do the tests see?
A: `VUID-vkCmdDraw-None-04914`, as in Step 3. Under the tests' messenger the draw is stopped, and both drawing tests fail (`renders/keep/state_no_vertex_input.txt`).
Q: The blend equation left out, or the stencil op. What changes?
A: Nothing: 90 pixels and no report, since blending and the stencil test are off. Every test passes ("state: no blend equation", "state: no stencil op (passes)"): checked only by reading your code.

**Also required.** Depth clamp and alpha to one: the more-features test makes its device with each the GPU offers, and
each left out fails it ("state: depth clamp never set", "state: alpha to one never set"). The depth bounds test off: it
matters only on a device made with `depthBounds`, so checked only by reading. `RecordState` is `const`, as declared.

**Write** `RecordState`.

@mine

@seen All 6.

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson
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

**Done when** all 6 pass, and `TestEngine.bat 101 upto` passes too. Four need a GPU, and the last two a GPU with
shader objects; elsewhere they are skipped, and say so. The last makes its device with each of `depthClamp`,
`alphaToOne`, `tessellationShader` and `geometryShader` the GPU offers: the course's GPU offers all four.

@details Deeper: what these tests catch
Of 39 small changes to the [[reference]] FRG's code for this lesson, 27 were caught by these tests
(`renders/mutations.py`, `renders/mutations.out`; what each run printed is in `renders/keep/`). The twelve others pass
every test, and Steps 7 to 10 say so at each. Two need another GPU: the feature structures chained without their
extensions, and fast linking read from the library feature. One changes nothing on any GPU: the features asked for
with neither extension. Two are paths no test takes: the clean-up after a failed `vkCreateShadersEXT`, and a null
shader given to `Destroy`. Two are an order and words no test reads: the optimisation's sentence first, and a VUID in
a missing part's sentence. Five cannot be seen through the pixels or the layer: the pair never linked, the set layouts
left out, the blend equation, the depth bounds test and the stencil op. Each run builds the [[reference]] FRG as
`Reference.cpp`: the tag at the end of each log line names that file.
@end

@box At work
A renderer that meets a new combination of shaders in the middle of a frame has a choice: build the whole pipeline
there and stall, or link it from parts compiled at load time. A GPU that reports fast linking says it links
quickly. Shader objects take the other road: no pipeline at all. They suit code written for APIs that bind stages and
set state one at a time, at the price Step 3 measured: every state set, every draw.
@end

# Where this shows up next

- [Lesson 102](lesson:102) is variable rate shading.
