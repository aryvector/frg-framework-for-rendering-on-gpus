lesson: 109
title: The validation layer's other tools
emoji: 🧰
kind: Engine
time: about ninety minutes: ten minutes of warm-up, thirty-five of reading with measurements, then two steps, each tested.

# Warm-up

One fixit from Lesson 108, about ten minutes. A colleague's label check calls a correct end of a region a mistake.
Before you open a hint, say over what the specification balances begins and ends: one command buffer, or one queue.

@fixit 108a

# Before you start

@outcome
The validation layer's four tools beyond its core checks: **synchronization validation**, which sees two commands
that nothing orders; **GPU-assisted validation**, which sees what shaders do on the GPU; **debug printf**, which brings
back what a shader printed; and **best practices**, which sees what is valid but likely slow or a mistake. Measured
first, on the course's GPU, with two versions of the layer: 1.4.357, the course's, the one in the Vulkan SDK 1.4.357,
and 1.3.275, the one Ubuntu 24.04 installs. One mistake for each tool, with the core checks only and with its tool; two tools that the older layer
will not run together and the newer one does; the tools asked for with no structure and no extension, through an
environment variable; and how a message says which tool sent it, which the two versions do differently. Then
`LayerTools.cpp`: which tools may be asked for together, the asking, a listener that hears each message with its
[[ID]], and reading what each one says.

**Time:** about ninety minutes: ten minutes of warm-up, thirty-five of reading with measurements, then two steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What the core checks cannot see {background}

Every test so far has run with the validation layer's core checks: each call compared, as it is made, with the rules
the specification gives for it. A fill at an offset that is not a multiple of 4 is caught that way (Lesson 108,
Step 2). Some mistakes are not in any one call. Two commands that each are valid can still race on the GPU; a shader
that is valid SPIR-V can still write past the end of its buffer; a valid allocation can still be a slow one. The layer
has a tool for each, and each is off until a program asks for it.

@figure tools

Synchronization validation is not new here: Lesson 26 switched it on for its tests, and the framework switches it on
for every app ([Lesson 37](lesson:37#step-14), its option `--sync_validation`, on unless turned off). This lesson
measures all four side by side, and builds the framework's way to ask for them.

## Step 2 · Measured: two writes that nothing orders {background}

Each measurement makes an instance with the layer, a device and a buffer of 16 words, 64 bytes, and then one
mistake: once with the core checks only, once with the one tool that sees it, asked for in `VkValidationFeaturesEXT`
(`renders/measure109.cpp`, run by `renders/make.sh`). The GPU is lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318).
Every case was run with two versions of the layer, first with 1.3.275, the one Ubuntu 24.04 installs (run through
`renders/with275.sh`; what it printed is in `renders/make.out`, and the specification's words for each rule a message
named are in `renders/words.out`).

Three things about how the measurement listens hold for every case below. Each message the layer sends carries a name
of its own, its [[ID]], which the measurement reads from the callback data's `pMessageIdName` (Step 6 has more on it).
The measurement prints an [[ID]] once a case: a later message under the same [[ID]] is printed only when it has a
detail line of its own (a hazard, a GPU-assisted report, one of layer 1.3.275's best practices warnings) or is a
shader's print. And its messenger returns `VK_FALSE` for every message, so each call goes on after the layer has
reported it; with a messenger that returns `VK_TRUE`, as the tests' does (Lesson 108, Step 3), the layer stops the
call it reports.

The first case: two `vkCmdFillBuffer` of the whole buffer, one after the other, with no barrier between them:

@terminal renders/make.out 1-7

The core checks said nothing: each fill is a valid call. Synchronization validation reported a write after a write,
and its access info says why: the fill's write (`usage`) came after another fill's write (`prior_usage`) with
`write_barriers: 0` between them. Commands start in the order they were recorded, but nothing makes the first finish
its write before the second begins; which value the buffer ends with is not promised. The fix is a barrier between
them, from the transfer stage's write to the transfer stage's write: Lesson 68's subject.

**Each measurement, again with layer 1.4.357.** Every case of this lesson was run a second time with the course's
layer, the one of the Vulkan SDK 1.4.357, built here from its source (the tag `vulkan-sdk-1.4.357.0` of
Vulkan-ValidationLayers; `renders/make357.out`). If you installed that SDK, this is your layer. The same two fills:

@terminal renders/make357.out 1-5

The same hazard, under the same [[ID]]. This version's text for it has no `usage` and `prior_usage` line to show here; it
says the same in words, as case 7 below shows whole.

**What a shader does, 1.4.357 tracks only when asked.** Both versions track the accesses a command makes itself: a
copy, a fill, a render pass's attachments. The reads and writes a shader makes through its descriptors, layer 1.3.275
tracks always; layer 1.4.357 tracks them only with its setting `syncval_shader_accesses_heuristic` on, which is off
unless set, and which its manifest (the JSON file through which the loader finds the layer: the layer's name, its
library and its settings) describes as "Take into account memory accesses performed by the shader based on
SPIR-V static analysis. Warning: can produce false-positives, can ignore certain types of accesses, does not support
VK_EXT_descriptor_buffer." Measured with Lesson 68's measuring program, its case 3, the barrier of fixit 68a: two
dispatches with a barrier that orders them but makes the first's write visible to nothing (`renders/shader68.sh`;
`renders/shader68_275.out` and `renders/shader68_357.out`). Layer 1.3.275 reported a read after a write; layer 1.4.357
reported nothing, and reported the same read after a write once the setting was on. So the course turns the setting on
wherever it turns synchronization validation on: its tests and fixits chain a `VkLayerSettingsCreateInfoEXT` naming it
to their instance, and so does the framework, for your app ([Lesson 37](lesson:37#step-14)). Layer 1.3.275 has no
such setting: with it, each of that program's twelve cases reported what it reported without. Step 8's
`RequestLayerTools` sets the tools alone, not this setting: an app made with the framework's `App` has it already
while `--sync_validation` is on; any other program that asks for synchronization validation on layer 1.4.357 has to
turn the setting on itself.

## Step 3 · Measured: a shader writing past its buffer {background}

A compute shader of four invocations, each writing 1 at index 100 times its own index of a buffer of 16 words: from
invocation 1 on, far past the end.

@terminal renders/make.out 8-14

The core checks said nothing: they see the dispatch, not what the shader does in it. GPU-assisted validation rewrites
the shader to check each access before it makes it, and reported the first one out of range: invocation (1, 0, 0),
byte 403 of a descriptor of 64 bytes (word 100 is bytes 400 to 403). Invocations 2 and 3 tried to write past the end
too; there was one report.

It reported with a VUID, as the core checks do, so the message itself does not say which part of the layer sent it.
The VUID is the shader object's rule: in the specification of this version, 1.3.275, `VUID-vkCmdDispatch-None-08613`
begins "If the robustBufferAccess feature is not enabled, and any VkShaderEXT bound to a stage". This dispatch used a
pipeline, whose rule in the same version's registry (`validusage.json`) is `VUID-vkCmdDispatch-storageBuffers-06936`.
Read a GPU-assisted report for what it says happened, the invocation and the byte; the VUID it names may be the
neighbour of the one that applies. With
`robustBufferAccess` (Lesson 78), an access past the range would be allowed, and handled as that lesson measured.

Layer 1.4.357:

@terminal renders/make357.out 6-20

It named the pipeline's rule, `VUID-vkCmdDispatch-storageBuffers-06936`, the one that applies to this dispatch, and
reported every invocation that wrote out of range, each in a message of its own: invocations 1, 2 and 3, bytes 403,
803 and 1203. Before them came three warnings about the layer's own settings, under two [[IDs]]: one
`VALIDATION-SETTINGS` and two `WARNING-Setting-Limit-Adjusted` (the lines above show each [[ID]] once, as Step 2 said;
case 10 printed all three whole):

@terminal renders/make357.out 146-169

The first says that GPU-assisted validation with the core checks "will be very slow". The second says the layer
switched on device features the program did not ask for, `shaderInt64`, `shaderInt16` and more, for the checks it adds
to the shaders. The third says it turned off two of its own checks this GPU has no features for
(`gpuav_validate_trace_ray` and `gpuav_mesh_shading`). So with this tool the device your
program runs on is not quite the device it asked for: one more reason to read a GPU-assisted run for its reports, and
time nothing in it. The layer's source calls `WARNING-Setting-Limit-Adjusted` a "Dedicated warning VUID that likely
can be ignored".

## Step 4 · Measured: what a shader printed {background}

A shader can print: `debugPrintfEXT("invocation %u wrote %u", ...)`, from `GL_EXT_debug_printf`, here in each of four
invocations, each writing its index times 7:

@terminal renders/make.out 15-22

Without the tool, nothing came back. With it, each print came back as a message at the
`INFO` severity, at the `vkQueueSubmit` that ran it, in a message whose [[ID]] is `WARNING-DEBUG-PRINTF`. One message for
each invocation that printed, four here. Lesson 107, Step 4 used it the same way, for the values a failing command had.

Layer 1.4.357:

@terminal renders/make357.out 21-34

The same four prints, at the same severity and the same submit, under another [[ID]], `VVL-DEBUG-PRINTF`, and laid out
otherwise: the call, then `pSubmits[0] DebugPrintf:`, a line break (written `\n` here), and the shader's words. The
`VALIDATION-SETTINGS` warning before them is this tool's own, as case 10 printed it: "DebugPrintf [[logs]] to the
Information message severity, enabling Information level [[logging]] otherwise the message will not be seen." A messenger
that asks for warnings and errors only hears no print. The framework's is one unless told otherwise: warnings and
errors are `InstanceBuilder`'s default ([Lesson 37](lesson:37#step-14)), which is why Lesson 107's App B makes a second
messenger (its Step 4).

## Step 5 · Measured: best practices, and two tools at once {background}

Best practices looks for what is valid and still worth a second look. Here the mistake is an allocation of 256 bytes:

@terminal renders/make.out 23-39

It said more than was asked.

- **The instance**: three warnings. An extension meant only for debugging, once for each the instance enabled,
  `VK_EXT_debug_utils` and `VK_EXT_validation_features`; and `VK_EXT_validation_features` deprecated, which the Vulkan
  registry marks as replaced by `VK_EXT_layer_settings`.
- **The small allocation**, twice: 64 bytes, the buffer every measurement makes, and then the 256 asked for here. Both
  are far under the threshold their message names, 262144 bytes.
- **Between the two**, at the bind of the buffer's memory, `small-dedicated-allocation`: as its [[ID]] says, a small
  buffer with a block of memory all to itself. It names its own threshold, 1048576 bytes.

The fix for both is one large allocation shared by many buffers. A best practices warning is advice, not an error: here
it is right, but a test that failed on every one of them would fail on the debugging extensions it needs.

Layer 1.4.357 said less:

@terminal renders/make357.out 35-39

One warning, at the bind, and nothing about the two small allocations or the instance's extensions. Its [[ID]] begins
`BestPractices-`, without 1.3.275's `UNASSIGNED-`. What best practices looks for changes from version to version; read
it as advice from that version.

Case 5 asks for GPU-assisted validation and debug printf together, which the specification of 1.3.275 forbids:
`VUID-VkValidationFeaturesEXT-pEnabledValidationFeatures-02968`, "If the pEnabledValidationFeatures array contains
VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT, then it must not contain VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT".

@terminal renders/make.out 40-46

The layer reported it, and then turned debug printf off itself when the device was made, as its second message says.
Both calls still returned `VK_SUCCESS`: a program that does not read its messages gets GPU-assisted validation, and no
prints, and is told only in a message. Case 9 went one step further: the two asked for together, this time through
the environment variable of Step 6, and then the shader that prints run:

@terminal renders/make.out 124-129

Printf turned off, as in case 5, and then the process was killed by signal 11, a crash.

The specification of 1.4.357 no longer has that rule: its registry (`validusage.json`) has no VUID 02968. Layer
1.4.357 made both, with no error: in case 5 it sent only warnings, under the two settings [[IDs]] of Step 3 (shown by
[[ID]] here, not whole). In case 9 it brought every print back:

@terminal renders/make357.out 40-44

@terminal renders/make357.out 134-145

## Step 6 · Measured: the tools asked for in the environment {background}

`VkValidationFeaturesEXT` belongs to `VK_EXT_validation_features`, an extension the layer offers itself, not the
loader. Lesson 10's `Instance::Create` ([its Step 25](lesson:10#step-25)) plans the layers first and counts the
extensions each layer it enables offers, so `InstanceBuilder` can ask for this one as an optional extension, as the
framework does (Lesson 37). But a structure has to be written into the program. The layer also reads the tools from an
environment variable, when an instance is made, which asks nothing of the program:

@terminal renders/make.out 47-98

- **Each tool** did what it did in Steps 2 to 5, with no structure and no extension. The deprecated-extension warning is
  gone, and so is the debugging warning for `VK_EXT_validation_features`: that extension was not asked for.
- **The order, and asking twice**: the two names joined by a comma, then the other way round, gave the same messages in
  the same order; synchronization validation named twice gave the one hazard.
- **GPU-assisted validation** reported the same write as in Step 3. When the descriptor covered only the first 64 bytes
  of a buffer of 2048, so that every write stayed inside the buffer's own memory, it reported nothing, though
  invocations 1 to 3 still tried to write past the descriptor's 64 bytes.
- **The manifest's name**: the layer's manifest, `VkLayer_khronos_validation.json`, names this setting's variable
  `VK_LAYER_ENABLES`. Alone, it worked. With both set, the layer read
  `VK_LAYER_ENABLES` and not `VK_KHRONOS_VALIDATION_ENABLES`: the hazard the first asked for was reported, and the
  prints the second asked for never came.

So a program that sets `VK_KHRONOS_VALIDATION_ENABLES` is ignored, without a word, wherever `VK_LAYER_ENABLES` is set.

Layer 1.4.357, the same cases:

@terminal renders/make357.out 45-101

**Each tool** did what it did on this version in Steps 2 to 5, so the variable still works. At every instance made
with it came a `VALIDATION-SETTINGS` warning; case 10 printed one whole:

@terminal renders/make357.out 187-193

The variable set was `VK_KHRONOS_VALIDATION_ENABLES`, and the warning names `VK_LAYER_ENABLES`: to this version they
are one setting, deprecated, with a new one for each tool (`VK_LAYER_VALIDATE_SYNC=1` for synchronization validation).
The framework keeps the old variable, which both versions read: Lesson 107, Step 4 measured the new
`VK_LAYER_PRINTF_ENABLE` under 1.3.275, and nothing was heard.

**GPU-assisted validation** reported the writes past the descriptor's 64 bytes in a buffer of 2048 too ("size is 2048
bytes, 64 bytes were bound"), which 1.3.275 did not: this version checks against the range the descriptor gives, as
the specification's rule (06936) is worded, and not only against the buffer's memory.

**The manifest's name**: with both set, `VK_LAYER_ENABLES` still won. The hazard came, the prints did not.

Every line above names a message by its [[ID]], and the measurement read it from the callback data's
`pMessageIdName`, a field of its own beside the text, `pMessage`. What the text holds differs by version. Case 7
printed three messages whole, as `pMessage` holds them. Layer 1.3.275:

@terminal renders/make.out 99-115

The [[ID]] is in the text too, between square brackets, with a space inside each. After the `MessageID`'s bar comes the name of the call the layer
was in, two spaces, and then what the layer has to say; for printf, the shader's words and nothing after them. (The handle,
`0x60000000006` here, is this run's: yours may be another number.) Layer 1.4.357:

@terminal renders/make357.out 102-112

No [[ID]] in the text at all, and no `MessageID`: the call's name, then the layer's words, over several lines (each line
break written `\n` here). The best practices message is not there because this version did not send it (Step 5). So
the [[ID]] can be read from the text on one version only, and from `pMessageIdName` on both. Lesson 10's messenger
hands on the text alone, so the framework needs one that hands on both: Step 9's `LayerListener`.

One message every measurement above filtered out: the layer's own status message, sent at `vkCreateInstance`, which
lists the tools it turned on. Case 8 printed it. Layer 1.3.275's, its [[ID]] `WARNING-CreateInstance-status-message`,
is four lines; its list of tools is the one line `Current Enables:`, which is all the measurement printed:

@terminal renders/make.out 117-123

Layer 1.4.357's, its [[ID]] `CURRENT-VALIDATION-ENABLED`, is a list, a tool a line, each line beginning with two spaces:

@terminal renders/make357.out 113-133

Layer 1.4.357's source sends it with the severity `INFO` (`LogInfo`, in `layers/chassis/chassis_manual.cpp`); the
measurement printed no severity for it, on either version.

It is the plainest way to ask the layer which tools it is running: no mistake has to be made to find out. (In
1.3.275's line the synchronization name ends without `_EXT` and the printf one with it; 1.4.357's spells
"Validaiton". Both are the layer's spelling.)

## Step 7 · What the framework decides, and one file {background}

- **Each tool asked for once**, in one fixed order, so that the same tools always make the same variable.
- **Debug printf with GPU-assisted validation refused before the instance is made**: printf is left out of the plan
  and said as a problem with layer 1.3.275's VUID, and the request is refused until it is made again without printf.
  Layer 1.3.275 itself turned printf off and ran on, saying so only in a message (Step 5; in case 9 the process then
  crashed). Layer 1.4.357 runs the two together; the rule is for the older version, and costs the newer one the
  prints.
- **Asked for in the environment**, set before the instance is made and cleared after by the caller, with an empty plan, so that the next instance in
  the process does not get the tools by accident.
- **Refused under `VK_LAYER_ENABLES`**: when it is set and names other tools, the request is refused, rather than set
  and then ignored by the layer without a word.
- **A listener of its own**: a second messenger, made on the instance, that hands on each message with its [[ID]], from
  `pMessageIdName`, which both versions give. Then the tool the [[ID]] names, and a printf's own words, from either
  version's text.

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Debug/LayerTools.cpp` (new) | which tools, and asking for them; hearing and reading what they say | 8 to 9 |

The file's functions go in the module's namespace, `FRG::Debug`, which `LayerTools.hpp` declares them in. The file
starts with the module's `Pch.hpp`, then `Debug/LayerTools.hpp`, and has two `using` lines: one for `FRG::Core`, for
`Result`, `Error` and `UniqueHandle`; one for `FRG::Devices`, for `Instance` and `MessageSeverity`.

`LayerTools.hpp` is given, with `LayerTool`, `LayerToolPlan`, `LayerMessage` and the class `LayerListener` declared.
Run `TestEngine.bat 109` (Linux: `./TestEngine.sh 109`) before writing anything. All 7 tests wait:

@terminal sim/step-0.txt 3-20

# Part 2 · Build it

## Step 8 · Asking for the tools {think} `LayerToolPlan PlanLayerTools(std::span<const LayerTool> tools);   std::string LayerToolEnables(const LayerToolPlan& plan);   Core::Result<void> RequestLayerTools(const LayerToolPlan& plan);`

@job
`PlanLayerTools` turns the tools a caller asks for into a `LayerToolPlan`: the validation feature to enable for each,
and the problems with the request, each one a sentence. `LayerToolEnables` writes a plan's enables as the text the
layer reads from its environment variable. `RequestLayerTools` puts that text into `VK_KHRONOS_VALIDATION_ENABLES` for
the instances made after it, until an empty plan clears it, and refuses, setting nothing, when the plan has
problems or when the layer would not read it. They go in the new file `frg/src/Debug/LayerTools.cpp`.

@idea
1. **The variable, not a structure.** The layer reads the tools from `VK_KHRONOS_VALIDATION_ENABLES` when an instance
   is made: the enables' names, joined by commas (Step 6). It needs no structure in the instance's chain and no
   extension: one call before the instance is made is enough. (Set from outside, the same variable gives the tools to
   a program that was never written to ask for them, without a rebuild.)
2. **The same tools, the same plan.** The layer read the tools in any order, named once or twice (Step 6). So the plan
   asks about each tool once, in `LayerTool`'s order (synchronization, GPU-assisted, debug printf, best practices),
   and the same tools always make the same plan and the same text: something a test can compare.
3. **Printf with GPU-assisted validation: left out, and said.** Layer 1.3.275 turned printf off itself when both were
   asked for, saying so only in a message, and in case 9 the process then crashed when the shader that prints was run
   (Step 5). Its specification forbade the pair (VUID 02968); 1.4.357's has no such rule, and its layer ran both. A
   plan that is safe on both versions leaves printf out and adds a problem naming the VUID. `RequestLayerTools` then
   refuses that plan, as point 5 says, so the caller sees the problem before any instance exists, and asks again
   without printf. On 1.4.357, where the layer runs both, the rule costs the prints.
4. **The text.** `LayerToolEnables` writes each enable's whole name, in the plan's order, with a comma between two
   names and nothing before the first or after the last.
5. **A plan with problems is not set.** It is not what was asked for, and setting part of it would run the next
   instance with tools no one expected, without a word. So `RequestLayerTools` returns an `Error` (Lesson 10) holding
   the first problem before it touches the environment.
6. **`VK_LAYER_ENABLES` comes first.** The layer reads that variable, its manifest's name, in place of the framework's
   when both are set (Step 6), so tools asked for while it names others would not run, and nothing would say so. The
   request is refused instead; not overwritten, since that variable belongs to whoever set it, and clearing it after
   the instance would take it from every later instance too. When it holds the very same text, or nothing is asked
   for, nothing is lost, and the request goes ahead.
7. **Set, or removed.** The variable outlives the instance: every instance made later in the process would get the
   tools. So an empty plan removes it, and any other plan replaces what was there. Windows has no `setenv`: its
   `_putenv_s` sets a variable, and removes it when given an empty value.

The figure is both paths, the plan and the request.

@figure plan

@plan
1. In the new file `LayerTools.cpp`, in `PlanLayerTools`: start an empty `LayerToolPlan`. Go through the four tools in
   `LayerTool`'s order, asking for each whether it is among the tools given.
2. Synchronization asked for: add `VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT` to the enables.
   GPU-assisted asked for: add `VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT`.
3. Debug printf asked for: if GPU-assisted was asked for too, add the problem
   `"debug printf left out: layer 1.3.275 turns it off with GPU-assisted validation (VUID-VkValidationFeaturesEXT-pEnabledValidationFeatures-02968, in its specification)"`;
   otherwise add `VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT`.
4. Best practices asked for: add `VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT`. Return the plan.
5. In `LayerToolEnables`: for each enable of the plan, in order, add its whole name to a text, with `","` before every
   name but the first. Write the four names out yourself: nothing in the engine gives an enable's name. Return the
   text, empty for a plan with no enables.
6. In `RequestLayerTools`: if the plan has problems, return an error with `ErrorCode::InvalidArgument` and the first
   problem as its detail.
7. Make the plan's text with `LayerToolEnables`, and read `VK_LAYER_ENABLES` with `std::getenv`. If the text is not
   empty, and that variable is set, not empty, and not the same text, return an error with `ErrorCode::NotSupported`
   and the detail `"VK_LAYER_ENABLES is set to "`, the variable's value, then
   `", which the layer reads in place of VK_KHRONOS_VALIDATION_ENABLES: the tools asked for would not run"`.
8. Otherwise set `VK_KHRONOS_VALIDATION_ENABLES`. On Windows (`_WIN32` defined), give `_putenv_s` the name and the
   text. Elsewhere, remove the variable with `unsetenv` when the text is empty, or set it with `setenv`, replacing
   what was there. Return success.

@rules
each tool asked for gives one enable, in `LayerTool`'s order (synchronization, GPU-assisted, debug printf, best practices), however often and in whatever order it was asked | the header: "The enables for tools, each once, in LayerTool's order". Step 6: the tools named the other way round, or one named twice, made the layer do the same. The test asks for best practices, synchronization and synchronization, and expects exactly synchronization then best practices, and no problems. Best practices put first is caught (`renders/mutations.out`, "8 plan: best practices first"), and so is synchronization never added ("8 plan: sync never added").
the enables are `VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT`, `..._GPU_ASSISTED_EXT`, `..._DEBUG_PRINTF_EXT` and `..._BEST_PRACTICES_EXT` | Step 6 set the variable to these very names, and each tool ran. The test expects printf alone to plan `VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT`, GPU-assisted alone to give its name, and nothing asked for to plan nothing. Printf planned as GPU-assisted is caught ("8 plan: printf planned as GPU-assisted").
debug printf with GPU-assisted validation: printf left out, GPU-assisted kept, and one problem that names VUID-VkValidationFeaturesEXT-pEnabledValidationFeatures-02968 | the header: "Debug printf with GPU-assisted validation is a problem ending with VUID 02968, and printf is left out: the layer itself left it out". That VUID is in the specification of 1.3.275, and gone from 1.4.357's (Step 5). The test expects the GPU-assisted enable alone and one problem holding "02968". Printf kept is caught ("8 plan: printf kept with GPU-AV").
`LayerToolEnables` gives each enable's whole name, in the plan's order, joined by `","` with nothing before the first or after the last, and `""` for no enables | the header: "their names, joined by commas". Step 6: two names joined by a comma turned both tools on. The test compares the whole text, "VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT,VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT", and expects an empty plan to give an empty one. Semicolons are caught ("8 enables: semicolons"), and so is a name cut short ("8 enables: GPU-assisted misspelt").
the tools go in the variable `VK_KHRONOS_VALIDATION_ENABLES` | the header: `RequestLayerTools` "Sets VK_KHRONOS_VALIDATION_ENABLES to the plan's enables, for the next instance made in this process". Step 6: the variable needs no structure and no extension. The synchronization test asks for synchronization, makes an instance, and expects the layer's status message to list it (Step 6, case 8). Nothing set is caught ("8 request: never set"), and so is a variable the layer does not read ("8 request: a name the layer does not read").
a plan with problems: `InvalidArgument`, with its first problem as the detail, and nothing set | the header: "InvalidArgument when the plan has problems ... Nothing is set then". The test clears the variable, requests the printf-and-GPU-assisted plan, expects `InvalidArgument`, and expects the variable still unset. The problems ignored are caught ("8 request: problems ignored"), and so is a variable set before the refusal ("8 request: set, then refused").
tools asked for while `VK_LAYER_ENABLES` is set, not empty, and not the same text: `NotSupported`, with a detail that names `VK_LAYER_ENABLES` and its value, and nothing set | the header: "NotSupported when the plan asks for tools and VK_LAYER_ENABLES is set to other ones ... Nothing is set then". Step 6: the layer reads that variable first, so the framework's would be ignored without a word. The test sets it to synchronization, asks for printf, and expects `NotSupported`, a detail that names `VK_LAYER_ENABLES`, and nothing set. Not looking at it is caught ("8 request: VK_LAYER_ENABLES not checked").
when `VK_LAYER_ENABLES` names the very same tools, or the plan is empty, the request goes ahead | the same tools run either way, and an empty plan only clears the framework's own variable. The test, with `VK_LAYER_ENABLES` set to synchronization, expects a synchronization plan and an empty plan both to succeed. Refusing the same tools is caught ("8 request: refused under the same tools").
an empty plan removes the variable; any other sets it, replacing what was there | the header: "an empty plan clears it". The variable outlives the instance: every instance made later in the process would get the tools. The tests clear it right after `Build`, and the test of a refused plan expects `std::getenv` to give null, not an empty text. An empty value set in place of removing it is caught ("8 request: an empty plan sets an empty value").
on Windows `_putenv_s`, elsewhere `setenv` and `unsetenv` | Windows has no `setenv`, and `_putenv_s` with an empty value removes the variable. The header: "Only setenv was run for this course: the Windows branch, _putenv_s, was not". No mutation can reach the Windows branch here: it is checked only by reading it.

@checks The synchronization test needs a GPU and the validation layer; without them it is skipped, and says so. It reads the layer's status message at `vkCreateInstance`, not a hazard: a hazard made inside the test process left layer 1.3.275 unstable (Step 10).

@hint
`std::find` over `tools` says whether one tool was asked for; ask it four times, in `LayerTool`'s order. `std::getenv`
returns null for a variable that is not set. `setenv(name, value, 1)` overwrites; `unsetenv(name)` removes. For the
Windows branch, `#if defined(_WIN32)`, with the other branch under `#else`.

@pseudo
PlanLayerTools(tools):
    asked(t) = t is in tools
    plan = {}
    if asked(Synchronization): add SYNCHRONIZATION_VALIDATION
    if asked(GpuAssisted):     add GPU_ASSISTED
    if asked(DebugPrintf):
        if asked(GpuAssisted): add the problem "debug printf left out:
                               ... (VUID-...-02968, in its specification)"
        else:                  add DEBUG_PRINTF
    if asked(BestPractices):   add BEST_PRACTICES
    return plan

LayerToolEnables(plan):
    each enable's whole name, in order, joined by ","

RequestLayerTools(plan):
    if plan has problems: return Error(InvalidArgument, first problem)
    enables = LayerToolEnables(plan)
    other = getenv("VK_LAYER_ENABLES")
    if enables is not empty and other is set, not empty, and != enables:
        return Error(NotSupported, "VK_LAYER_ENABLES is set to " + other
               + ", which the layer reads in place of
               VK_KHRONOS_VALIDATION_ENABLES: the tools asked for would
               not run")
    Windows:   _putenv_s("VK_KHRONOS_VALIDATION_ENABLES", enables)
    elsewhere: if enables is empty: unsetenv(...)
               else: setenv(..., enables, 1)
    return success

@mine

@seen

## Step 9 · Hearing and reading what the tools say {think} `static Core::Result<LayerListener> Create(const Devices::Instance& instance, VkDebugUtilsMessageSeverityFlagsEXT severities, LayerMessageCallback callback);   std::optional<LayerTool> ToolOf(std::string_view messageId) noexcept;   std::string PrintfText(const LayerMessage& message);`

@job
`LayerListener::Create` makes a messenger of its own on an instance, which hands each message of the severities asked
for to `callback` as a `LayerMessage`: its severity, its [[ID]] and its text. It refuses a null callback, no severity,
and an instance without `VK_EXT_debug_utils`. Its deleter, `MessengerDeleter`, destroys the messenger with the
listener. `ToolOf` says which tool a message [[ID]] comes from, when the [[ID]] says. `PrintfText` gives back the words a
shader printed, from a printf message in either [[layout]] Step 6 measured, and an empty string from any other.

@idea
1. **The [[ID]] is the part to trust.** The layer's messages carry their [[ID]] in the callback data's
   `pMessageIdName`, beside the text, on both versions (a message may come with none: point 5); in the text itself
   only on 1.3.275 (Step 6). Lesson 10's messenger, the one
   `Instance::Create` makes (its callback is Lesson 10's Step 24), hands on the severity and the text alone. So the listener is a second
   messenger on the same instance that hands on both. A second messenger changes nothing for the first: each is given
   every message its own severities and types ask for.
2. **Made after the instance.** A messenger is made on an instance, so a listener cannot hear what the layer says
   while the instance is being made, the status message among it (Step 6): that reaches only Lesson 10's messenger,
   which is chained into the instance's creation.
3. **Refuse what cannot work.** A listener with no callback cannot be called, and one with no severity hears nothing:
   both are mistakes in the caller's code. The command that makes a messenger belongs to `VK_EXT_debug_utils`, and
   `vkGetInstanceProcAddr` gives null for it on an instance made without that extension (the specification's table
   for it: `NULL` in "any other case, not covered above"). The listener says why, rather than calling through null.
4. **The callback on the heap.** A messenger keeps one pointer for you, its user data, and gives it back with every
   message. Point it at the callback, and keep the callback on the heap: moving the listener then moves the owner,
   not the thing pointed at. The header declares the callback before the messenger, so when the listener is destroyed
   the callback goes after the messenger, and the layer never calls a callback that is gone.
5. **Each message as a `LayerMessage`.** The severity bit becomes a `MessageSeverity` (error, then warning, then info,
   anything else verbose: the order of Lesson 10's own messenger); the [[ID]] and the text are copied when they are
   there, since a message may come with no [[ID]]. The callback returns `VK_FALSE`, as the specification asks of an
   application: a listener only listens. (Lesson 108 measured what `VK_TRUE` does to a call.)
6. **The messenger owned.** `UniqueHandle` (Lesson 01: it calls its deleter when it holds a handle and is destroyed)
   keeps the messenger, with a deleter that holds the instance's handle, looks the destroy command up on it and calls
   it: Lesson 10's own `MessengerDeleter` (its Step 24) does the same for the instance's messenger.
7. **Reading: the [[ID]] names the tool.** Synchronization's begin with `SYNC-`; best practices' hold `BestPractices`
   (after `UNASSIGNED-` on 1.3.275, first on 1.4.357); printf's hold `DEBUG-PRINTF`. A VUID is no tool: GPU-assisted
   validation reports with VUIDs, as the core checks do (Step 3), and nothing in the [[ID]] tells the two apart.
8. **Reading a print: the [[ID]] first, then the [[layout]].** Only a shader's print has words to give back: its
   [[ID]] says so, not the words. Then the words are found after a landmark that differs by version: 1.4.357's
   `DebugPrintf:` line, looked for first, or 1.3.275's bar after the `MessageID`, with the call the layer names before
   them dropped. Both [[layouts]] are the layer's, not Vulkan's: a third version may lay its messages out otherwise.

The figure is one message, the three things a messenger is given of it, and both [[layouts]] of its text.

@figure message

@plan
1. In an unnamed namespace, a function that turns a severity bit into a `MessageSeverity`: the error bit
   `MessageSeverity::Error`, else the warning bit `MessageSeverity::Warning`, else the info bit `MessageSeverity::Info`,
   else `MessageSeverity::Verbose`.
2. In the same namespace, the messenger's callback, a function with `VKAPI_ATTR` and `VKAPI_CALL`: make a
   `LayerMessage` with that severity; copy the data's `pMessageIdName` into its [[ID]] and its `pMessage` into its
   text, each only when the data and that field are not null; call the `LayerMessageCallback` the user data points at
   with the message; return `VK_FALSE`.
3. In `MessengerDeleter`: ask `vkGetInstanceProcAddr`, with the instance the deleter holds, for
   `vkDestroyDebugUtilsMessengerEXT`; if it is found, call it with that instance and the handle.
4. In `LayerListener::Create`: a null callback is an error with `ErrorCode::InvalidArgument`; so are severities of
   `0u`.
5. Ask `vkGetInstanceProcAddr`, with the instance's handle, for `vkCreateDebugUtilsMessengerEXT`. If it is null,
   return an error with `ErrorCode::NotSupported` and the detail
   `"the instance has no VK_EXT_debug_utils: it was made without validation"`.
6. Make a `LayerListener`, and move the callback onto the heap, into its `callback_`.
7. Fill a `VkDebugUtilsMessengerCreateInfoEXT`: the severities given; the general, validation and performance types;
   your callback function; and the heap callback's address as the user data. Call the create command with the
   instance's handle.
8. If it failed, return an error with `ErrorCode::VulkanCallFailed` that names `vkCreateDebugUtilsMessengerEXT` and
   carries its result. Otherwise put the messenger into `messenger_`, a `UniqueHandle` with a `MessengerDeleter`
   holding the instance's handle, and return the listener.
9. In `ToolOf`: an [[ID]] that starts with `"SYNC-"` is `LayerTool::Synchronization`; one that holds `"BestPractices"`
   is `LayerTool::BestPractices`; one that holds `"DEBUG-PRINTF"` is `LayerTool::DebugPrintf`; anything else is no
   tool.
10. In `PrintfText`: when the message's [[ID]] is neither `"WARNING-DEBUG-PRINTF"` nor `"VVL-DEBUG-PRINTF"`, return an
    empty text.
11. When the text holds `"DebugPrintf:"` followed by a line break, return everything after that line break.
12. Otherwise find `"MessageID = "`, then the first `"| "` after it; with either missing, return an empty text. Take
    everything after that bar and its space.
13. If that starts with `"vk"` and holds `"(): "`, drop everything up to and including the first `"(): "`. Drop the
    spaces at the front, and return the rest.

@rules
a null callback, or no severity, is `InvalidArgument` | the header: "InvalidArgument for a null callback or no severity". The listener test expects `InvalidArgument` for each. Either let through is caught (`renders/mutations.out`, "9 listener: null callback taken", "9 listener: no severity taken").
`vkCreateDebugUtilsMessengerEXT` comes from `vkGetInstanceProcAddr` on the instance; null is `NotSupported` | the header: "NotSupported when the instance has no VK_EXT_debug_utils (made without validation)". The specification's table for `vkGetInstanceProcAddr` gives `NULL` for a command of an extension the instance did not enable ("any other case, not covered above"). The test makes an instance without validation and expects `NotSupported`. No check is caught ("9 listener: no function not checked").
the callback is moved onto the heap, and that copy's address is the messenger's `pUserData` | the header: "The messenger's user data points here. On the heap, so moving the listener does not move what the messenger points at; declared first, so it is destroyed after the messenger". The test moves the listener, destroys the one moved from, and expects the next message heard. The user data pointed at the function's own parameter is caught: the listener test crashed, with `SIGSEGV` ("9 listener: user data the parameter, not the heap copy"; that run's whole output is `renders/mutation-user-data.txt`).
the messenger asks for exactly the severities given | the header: "for the messages of severities". The test asks for warnings, and while the listener lives sends three warnings and an info message: it expects the three warnings, and not the info message. Every severity asked for is caught ("9 listener: every severity").
the messenger's types are general, validation and performance | the header: "of the general, validation and performance types (not DEVICE_ADDRESS_BINDING)", the types that need no other extension. With general alone, the printf test hears no print, "printf messages read: 0": caught ("9 listener: general type only"; that run's whole output is `renders/mutation-general-type.txt`).
a failed `vkCreateDebugUtilsMessengerEXT` is `VulkanCallFailed`, naming the call, with its result | the header: "the Vulkan error when the messenger is not made". No test makes it fail: another code passes every test ("9 listener: a failed create as NotSupported (passes)"), so it is checked only by reading it.
the messenger is kept in `messenger_`, whose `MessengerDeleter` looks up `vkDestroyDebugUtilsMessengerEXT` on the instance and calls it when found | the header: "the messenger is destroyed with it, before its instance must be". The test sends a message after the listener is gone, and expects it unheard. A messenger never kept, and one never destroyed, are caught ("9 listener: messenger not kept", "9 listener: never destroyed").
each message becomes a `LayerMessage`: the severity bit as `MessageSeverity` (error, then warning, then info, anything else verbose), `pMessageIdName` as `id` and `pMessage` as `text`, each only when the data and the field are not null | the header: `LayerMessage` is "the severity; the [[ID]], the callback data's pMessageIdName ...; and the text, its pMessage", the [[ID]] "empty when the layer gave none". The test sends one message with a null `pMessageIdName` and expects an empty `id`, and expects the first message's severity `Warning`, its `id` and its `text` exactly. Each left out is caught ("9 listener: [[ID]] not handed on", "9 listener: text not handed on", "9 listener: severity always info").
the callback returns `VK_FALSE` | the specification: "The application should always return VK_FALSE. The VK_TRUE value is reserved for use in layer development." `VK_TRUE` passes every test ("9 listener: VK_TRUE returned (passes)", run with layer 1.4.357): the listener test's messages are its own, sent with `vkSubmitDebugUtilsMessageEXT`, and in the printf test the submit still returned `VK_SUCCESS` and all four prints came back. So it is checked only by reading it.
`ToolOf`: an [[ID]] that starts with "SYNC-" is synchronization; one that holds "BestPractices" is best practices; one that holds "DEBUG-PRINTF" is debug printf; anything else, no tool | the header's `ToolOf`, for both versions' [[IDs]]: `SYNC-HAZARD-WRITE-AFTER-WRITE`; `UNASSIGNED-BestPractices-...` (1.3.275) and `BestPractices-...` (1.4.357); `WARNING-DEBUG-PRINTF`, `VVL-DEBUG-PRINTF` and `UNASSIGNED-DEBUG-PRINTF`. The test checks each of those, and expects no tool for two VUIDs, `CURRENT-VALIDATION-ENABLED` and "". Best practices known by 1.3.275's prefix alone is caught ("9 tool: best practices by 1.3.275's prefix only"). Looking for "SYNC" anywhere gives the same answer for every [[ID]] the layer has (Step 10), so that one is checked only by reading it ("9 tool: sync anywhere (passes)").
a VUID is no tool | Step 3: GPU-assisted validation reports what a shader did with the core checks' VUIDs, and nothing in such an [[ID]] tells the two apart, so the header's `ToolOf` gives no tool for it. The test expects no tool for two VUIDs. Caught ("9 tool: VUIDs called GPU-assisted"). The tool's own setup and internal messages have [[IDs]] that name it (both libraries hold `UNASSIGNED-GPU-Assisted-Validation` and `WARNING-GPU-Assisted-Validation`): `ToolOf` gives no tool for those either, and no test asks about them.
`PrintfText` reads only a message whose [[ID]] is `WARNING-DEBUG-PRINTF` or `VVL-DEBUG-PRINTF`; any other gives "" | the header: "from a message whose [[ID]] is a shader's print ...; empty from any other". Step 5: `UNASSIGNED-DEBUG-PRINTF` is 1.3.275's setup error, "Setup Error. Detail: ...": `ToolOf` says debug printf for it, rightly, but no shader printed it. The test gives 1.4.357's printf text under a `SYNC-` [[ID]] and expects "". Any [[ID]] read is caught ("9 printf: any message [[ID]]"), and so is 1.4.357's [[ID]] refused ("9 printf: 1.4.357 [[ID]] not known").
1.4.357's [[layout]] is looked for first: when the text holds "DebugPrintf:" and a line break, the words are everything after them | the header: "layer 1.4.357's, what follows "DebugPrintf:" and its line break". The test expects "invocation 2 wrote 14" from "vkQueueSubmit(): pSubmits[0] DebugPrintf:\ninvocation 2 wrote 14", and "a | b\nc", later line breaks kept, from a print of two lines. Not read, or the line break kept, is caught ("9 printf: 1.4.357 [[layout]] not read", "9 printf: line break kept").
otherwise 1.3.275's: the words follow the first "| " after "MessageID = "; with either missing, "" | the header: "what follows the first "| " after "MessageID = "". The shader's words come after that bar and may hold a bar themselves: from the last bar, a shader that printed "a | b" would give back only "b". The test expects "a | b" back, and "" from a text with neither [[layout]]. The last bar is caught ("9 printf: last bar").
then, in 1.3.275's [[layout]] only, when the words start with "vk" and hold "(): ", everything up to and including it goes, and then the spaces at the front | the header: "without the call the layer names first ("vkQueueSubmit(): ")". A shader's own words that happen to hold "(): " are left as they are. The test expects "invocation 2 wrote 14" from 1.3.275's "vkQueueSubmit():  invocation 2 wrote 14", and "f(): g" kept whole. The call kept is caught ("9 printf: call kept"), and so is any call stripped ("9 printf: call stripped without vk").

@checks The listener test hands the layer messages of its own with `vkSubmitDebugUtilsMessageEXT`, so no driver is given anything invalid (Step 10). If the printf test reads other than four prints, its message lists every [[ID]] the listener heard and some of the messages: compare them with Step 6's. Both need a GPU and the validation layer.

@hint
The callback's signature is `VKAPI_ATTR VkBool32 VKAPI_CALL f(VkDebugUtilsMessageSeverityFlagBitsEXT,
VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT*, void*)`, defined in an unnamed namespace;
the user data comes back as `void*`, and `static_cast<LayerMessageCallback*>` turns it into the callback again. The
function pointers need `reinterpret_cast` to `PFN_vkCreateDebugUtilsMessengerEXT` and
`PFN_vkDestroyDebugUtilsMessengerEXT`. `std::make_unique<LayerMessageCallback>(std::move(callback))` puts it on the
heap; `UniqueHandle<VkDebugUtilsMessengerEXT, MessengerDeleter>(handle, MessengerDeleter{instance.Handle()})` owns the
messenger. `std::string_view` has `starts_with`, `find` (which takes a starting position) and `remove_prefix`.

@pseudo
SeverityOf(bit):                          (unnamed namespace)
    ERROR -> Error, WARNING -> Warning, INFO -> Info, else Verbose
OnLayerMessage(severity, type, data, user):    (VKAPI_ATTR ... VKAPI_CALL)
    m = { SeverityOf(severity) }
    if data and data->pMessageIdName: m.id = it
    if data and data->pMessage:       m.text = it
    call the LayerMessageCallback that user points at, with m
    return VK_FALSE

MessengerDeleter(handle):
    destroy = vkGetInstanceProcAddr(owner,
                                    "vkDestroyDebugUtilsMessengerEXT")
    if destroy: destroy(owner, handle, nullptr)

Create(instance, severities, callback):
    if not callback:      return Error(InvalidArgument, ...)
    if severities is 0:   return Error(InvalidArgument, ...)
    create = vkGetInstanceProcAddr(instance, "vkCreateDebugUtils...")
    if not create: return Error(NotSupported, "the instance has no
                   VK_EXT_debug_utils: it was made without validation")
    out.callback_ = the callback, moved onto the heap
    info = { sType, messageSeverity = severities,
             messageType = GENERAL | VALIDATION | PERFORMANCE,
             pfnUserCallback = OnLayerMessage,
             pUserData = out.callback_'s address }
    result = create(instance, &info, nullptr, &messenger)
    if result is not VK_SUCCESS:
        return Error(VulkanCallFailed, "vkCreateDebugUtilsMessengerEXT",
                     result)
    out.messenger_ = owns messenger, deleter { instance's handle }
    return out

ToolOf(id):
    starts with "SYNC-"       -> Synchronization
    holds "BestPractices"     -> BestPractices
    holds "DEBUG-PRINTF"      -> DebugPrintf
    otherwise                 -> nothing

PrintfText(m):
    if m.id is neither WARNING-DEBUG-PRINTF nor VVL-DEBUG-PRINTF: ""
    if m.text holds "DebugPrintf:\n": return everything after it
    at = where "MessageID = " is;  not found: ""
    bar = the first "| " after at;  not found: ""
    words = everything after the bar and its space
    if words starts with "vk" and holds "(): ":
        drop everything up to and including the first "(): "
    drop the spaces at the front of words
    return words

@mine

@seen

# Run the tests

## Step 10 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 109)
TestEngine.bat 109
REM this lesson and every one before it
TestEngine.bat 109 upto
```

@tests
Each tool is asked for once, and printf not with GPU-assisted validation | once each
The environment variable names the tools, joined by commas | the variable
Tools asked for while VK_LAYER_ENABLES names others are refused | under VK_LAYER_ENABLES
A message's [[ID]] says which tool sent it, and a printf message what the shader printed | reading
A listener hears each message with its [[ID]], of the severities asked, until it is gone | listener
Synchronization validation asked for in the environment is what the layer turns on | sync on
Debug printf asked for in the environment brings back what the shader printed | printf

**Done when** all 7 pass, and `TestEngine.bat 109 upto` passes too. Three need a GPU and the validation layer; elsewhere
they are skipped, and say so. All 7 pass here with layer 1.4.357, the course's, and with layer 1.3.275 (the line
"shipped" below: 12 runs, 12 passed). The listener test makes
no mistake to be heard: it hands the layer messages of its own with `vkSubmitDebugUtilsMessageEXT`, a call that "will
propagate through the layers and generate callback(s) as indicated by the message's flags", the listener's among
them, so no driver is given anything invalid.

The synchronization test checks the layer's status message (Step 6, case 8), not a hazard. A hazard made inside the
test process, two fills with no barrier as in Step 2, left layer 1.3.275 unstable: other tests in the same process,
Lesson 10's, crashed in some runs and not in others. `renders/instability.sh` builds the tests of Lessons 109, 10 and
15 twice, as shipped and with that hazard added to the synchronization test, and runs each 12 times, here with layer
1.3.275 (through `renders/with275.sh`; `renders/instability.out`):

@terminal renders/instability.out 1-3

The four crashes were in four different tests of Lesson 10, two with `SIGSEGV` and two with `SIGFPE`, Linux's names for them
(`renders/instability-crashes.txt` names each; on Windows, not run here, doctest names a whole-number division by 0 "Divide
by zero error", `third_party/doctest.h`). How many crash is not the same from run to run: an earlier run of the same
script crashed in 8 of its 12 (`renders/instability.run1.out`). A backtrace of one crash, from a run on 8 November,
inside layer 1.3.275's library, is `renders/instability-backtrace.txt`. With layer 1.4.357, the same runs
(`renders/instability357.out`):

@terminal renders/instability357.out 1-3

No crash, and every hazard run heard the hazard. The test checks the status message all the same: that works on both
versions. The measurements of Steps 2 to 6 make their mistakes each in a process of its own, which is why they could.

GPU-assisted validation and best practices are measured in Steps 3, 5 and 6 but not tested. Layer 1.3.275's GPU-assisted
validation reported only a write past the end of the buffer's own memory (Step 6). On this GPU a write past a
descriptor's range was dropped (Lesson 78), but past a buffer's end, on another GPU without `robustBufferAccess`, what
happens is undefined: a test that every learner runs should not make one. Best practices said different things on the
two versions (Step 5), and on 1.3.275 warns about the tests' own debugging extensions.

Of 36 small changes to the reference framework's code for this lesson, 33 were caught by these tests
(`renders/mutations.py`, `renders/mutations.out`, run with layer 1.4.357). The three missed cannot be seen here. One
looks for `SYNC` anywhere in an [[ID]] rather than at its start, and gives the same answer for every [[ID]] the layer
has: no message [[ID]] in its library holds `SYNC` but at its start, in version 1.3.275 or in 1.4.357. One gives a
failed `vkCreateDebugUtilsMessengerEXT` another error code, where no test makes it fail. And one returns `VK_TRUE` from
the listener's callback: the listener test's messages are its own, and in the printf test, under layer 1.4.357, the
submit still succeeded and every print came back.

@box At work
A common arrangement: the core checks always on in development builds, synchronization validation on in the test runs
(it is slower, and finds what pictures do not), GPU-assisted validation and debug printf switched on when a shader is
the suspect, and best practices read now and then, not obeyed by rule. The environment variable is what makes the
tools cheap to reach for: no rebuild, and the program does not need to know.
@end

# Where this shows up next

- [Lesson 110](lesson:110) measures what the CPU stopped doing.
