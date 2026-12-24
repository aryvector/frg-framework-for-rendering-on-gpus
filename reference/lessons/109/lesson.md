lesson: 109
title: The validation layer's other tools
emoji: 🧰
kind: Engine
shape: 4
time: about ninety minutes: ten minutes of warm-up, thirty-five of reading with measurements, then two steps, each tested.

# Warm-up

One fixit from Lesson 108, about ten minutes. A colleague's label check calls a correct end of a region a mistake.

@fixit 108a

# Before you start

@outcome
The validation layer has four tools beyond its core checks. Its **synchronization validation** sees two commands that
nothing orders; **GPU-assisted validation** sees what shaders do on the GPU. Its **debug printf** brings back what a
shader printed, and **best practices** sees what is valid but likely slow or a mistake. Each is measured first, on the
course's GPU with the course's layer, 1.4.357: one mistake for each tool, with the core checks only and with its tool,
and two tools at once. Also measured: the tools asked for through an environment variable, with no structure and no
extension, and where a message says which tool sent it. Then `LayerTools.cpp`: asking for the tools,
and a listener that hears each message with its [[ID]].

**Time:** about ninety minutes. Ten minutes of warm-up, thirty-five of reading with measurements, then two steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What the core checks cannot see {background}

Every test so far has run with the validation layer's core checks: each call compared, as it is made, with the rules
the specification gives for it. A fill at an offset that is not a multiple of 4 is caught that way (Lesson 108,
Step 2). Some mistakes are not in any one call. Two commands that each are valid can still race on the GPU. A shader
that is valid SPIR-V can still write past the end of its buffer. A valid allocation can still be a slow one. The layer
has a tool for each, and each is off until a program asks for it.

@figure tools

Synchronization validation is not new here: Lesson 26 switched it on for its tests, and the framework switches it on
for every app ([Lesson 37](lesson:37#step-14), its option `--sync_validation`, on unless turned off). This lesson
measures all four side by side, and builds the framework's way to ask for them.

## Step 2 · Measured: two writes that nothing orders {background}

Each measurement makes an instance with the layer, a device and a buffer of 16 words, 64 bytes, and then one mistake.
It runs once with the core checks only, once with the one tool that sees it, asked for in `VkValidationFeaturesEXT`.
The program is `renders/measure109.cpp`; `renders/make.py` builds it with MSVC 19.51 and runs it, and its output is
`renders/make.out`. The GPU is lavapipe (llvmpipe, a software GPU), the layer the Vulkan SDK's, 1.4.357, as
`make.py`'s header says. Each case runs in a process of its own.

Three things about how the measurement listens hold for every case below:

- Each message the layer sends carries a name of its own, its [[ID]], which the measurement reads from the callback
  data's `pMessageIdName` (Step 6 shows where it sits).
- An [[ID]] is printed once a case. A later message under the same [[ID]] is printed only when it has a detail line of
  its own (a GPU-assisted report) or is a shader's print.
- Its messenger returns `VK_FALSE` for every message, so each call goes on after the layer has reported it. With a
  messenger that returns `VK_TRUE`, as the tests' does (Lesson 108, Step 3), the layer stops the call it reports.

The first case: two `vkCmdFillBuffer` of the whole buffer, one after the other, with no barrier between them.

@terminal renders/make.out 1-5

The core checks said nothing: each fill is a valid call. Synchronization validation reported a write after a write.
Case 7 printed its whole text (each line break written `\n`; the handle is this run's):

@terminal renders/make.out 109-114

The second fill's write comes after "a prior write of the same type at the same stage", with nothing between them.
Commands start in the order they were recorded, but nothing makes the first finish its write before the second
begins, so which value the buffer ends with is not promised. The fix is a barrier between them, from the message's
stage and access (`VK_PIPELINE_STAGE_2_CLEAR_BIT`, `VK_ACCESS_2_TRANSFER_WRITE_BIT`) to the same: Lesson 68's
subject. No run of this lesson makes that barrier.

@details Deeper: what a shader does, the layer tracks only when asked
Synchronization validation tracks the accesses a command makes itself: a copy, a fill, a render pass's attachments.
The reads and writes a shader makes through its descriptors it tracks only with its setting
`syncval_shader_accesses_heuristic` on, which is off unless set. The layer's manifest is the JSON file through which
the loader finds the layer: its name, its library and its settings. It describes the setting as "Take into account
memory accesses performed by the shader based on SPIR-V static analysis. Warning: can produce false-positives, can
ignore certain types of accesses, does not support VK_EXT_descriptor_buffer." Lesson 68 measured it with the barrier
of fixit 68a, which orders two dispatches but makes the first's write visible to nothing. Nothing was reported with
the setting off, and a read after a write with it on (Lesson 68's `renders/make.out`, case 3). So the course turns the
setting on wherever it turns synchronization validation on: its tests and fixits chain a
`VkLayerSettingsCreateInfoEXT` naming it to their instance, and so does the framework, for your app
([Lesson 37](lesson:37#step-14)). Step 8's `RequestLayerTools` sets the tools alone, not this setting: any program
that asks for synchronization validation through it, outside the framework's `App`, has to turn the setting on itself.
@end

## Step 3 · Measured: a shader writing past its buffer {background}

A compute shader of four invocations, each writing 1 at index 100 times its own index of the buffer of 16 words: from
invocation 1 on, far past the end.

@terminal renders/make.out 6-20

The core checks said nothing: they see the dispatch, not what the shader does in it. GPU-assisted validation rewrites
the shader to check each access before it makes it. It reported every invocation that wrote out of range, each in a
message of its own. These were invocations 1, 2 and 3, at bytes 403, 803 and 1203 of a descriptor of 64 bytes (word
100 is bytes 400 to 403: arithmetic).

It reported with a VUID, as the core checks do: `VUID-vkCmdDispatch-storageBuffers-06936`, the rule for the storage
buffers a pipeline's shaders reach (its words are in `renders/words.out`). So the [[ID]] of a GPU-assisted report does
not say which part of the layer sent it. With `robustBufferAccess` (Lesson 78), an access past the range would be
allowed, and handled as that lesson measured.

@details Deeper: the warnings before the reports
Before the reports came warnings about the layer's own settings, under {os|two [[IDs]], `VALIDATION-SETTINGS` and
`WARNING-Setting-Limit-Adjusted`|the [[ID]] `WARNING-Setting-Limit-Adjusted`} (the lines above show each [[ID]] once, as Step 2 said). Case 10, with the same
tool, printed them whole, {os|three|two} messages:

@terminal renders/make.out 151-174

{os|The first says that GPU-assisted validation with the core checks "will be very slow". The second|The first} says the layer
switched on device features the program did not ask for, `shaderInt64`, `shaderInt16` and more, for the checks it adds
to the shaders. The {os|third|second} says it turned off two of its own checks this GPU has no features for
(`gpuav_validate_trace_ray` and `gpuav_mesh_shading`). So with this tool the device your program runs on is not quite
the device it asked for: one more reason to read a GPU-assisted run for its reports, and time nothing in it.
@end

## Step 4 · Measured: what a shader printed {background}

A shader can print: `debugPrintfEXT("invocation %u wrote %u", ...)`, from `GL_EXT_debug_printf`, here in each of four
invocations, each writing its index times 7.

@terminal renders/make.out 21-34

Without the tool, nothing came back. With it, each print came back as a message of the `INFO` severity, at the
`vkQueueSubmit` that ran it, under the [[ID]] `VVL-DEBUG-PRINTF`: one message for each invocation that printed, four
here. Its text is the call, then `pSubmits[0] DebugPrintf:`, a line break (written `\n` here), and the shader's words.
Lesson 107, Step 4 used the tool the same way, for the values a failing command had.

The `VALIDATION-SETTINGS` warning before the prints is this tool's own. Case 10 printed it whole:

@terminal renders/make.out 176-179

So a messenger that asks for warnings and errors only hears none of the prints. The framework's messenger is one
unless told otherwise: warnings and errors are the default of `messageSeverities` in `Devices/Instance.hpp`, which
is why Lesson 107's App B makes a second messenger ([its Step 4](lesson:107#step-4)).

## Step 5 · Measured: best practices, and two tools at once {background}

Best practices looks for what is valid and still worth a second look. The case was written for an allocation of 256
bytes:

@terminal renders/make.out 35-39

The allocation of 256 bytes went unremarked. The one warning came at the bind of the 64-byte buffer that every
measurement makes: that buffer, bound to a block of memory of its own, is the mistake the layer found. Case 7
printed the warning whole:

@terminal renders/make.out 104-107

A buffer of 64 bytes had a block of memory all to itself, and the threshold the message names is 1048576 bytes. The
message gives its own fix: such buffers "should be sub-allocated from larger memory blocks". It is a warning, the
advice of layer 1.4.357, the only version this page ran.

Two tools at once: GPU-assisted validation and debug printf asked for together, in the structure (case 5), and then
in the environment variable of Step 6 with the shader that prints (case 9).

@terminal renders/make.out 40-44

@terminal renders/make.out 139-150

Both runs made the instance and the device with no error, and only {os|Step 3's settings warnings|the settings warnings of Steps 3 and 4}. In case 9 the two
tools ran together, and every print came back. The registry of this version (`validusage.json`, the specification's
rules as data, in the SDK) has no rule against the pair.

## Step 6 · Measured: the tools asked for in the environment {background}

`VkValidationFeaturesEXT` belongs to `VK_EXT_validation_features`, an extension the layer offers itself, not the
loader. Lesson 10's `Instance::Create` ([its Step 25](lesson:10#step-25)) plans the layers first and counts the
extensions each layer it enables offers. So `InstanceBuilder` can ask for this one as an optional extension, as the
framework does (Lesson 37). But a structure has to be written into the program. The layer also reads the tools from an
environment variable, `VK_KHRONOS_VALIDATION_ENABLES`, when an instance is made, which asks nothing of the program:

@terminal renders/make.out 45-69

- **Each tool** did what it did in Steps 2 to 4, with no structure and no extension: the enables' names, joined by a
  comma.
- **The order, and asking twice**: the two names the other way round gave the same messages in the same order;
  synchronization validation named twice gave the one hazard.

@terminal renders/make.out 70-101

- **GPU-assisted validation** reported the same writes as in Step 3. It reported them too when the descriptor covered
  only the first 64 bytes of a buffer of 2048. So every write stayed inside the buffer's own memory ("size is 2048
  bytes, 64 bytes were bound"). The layer checks against the range the descriptor gives, as the rule 06936 is worded.
- **The manifest's name**: the layer's manifest, `VkLayer_khronos_validation.json`, names this setting's variable
  `VK_LAYER_ENABLES`. Alone, it worked. With both set, the layer read `VK_LAYER_ENABLES` and not
  `VK_KHRONOS_VALIDATION_ENABLES`: the hazard the first asked for was reported, and the prints the second asked for
  never came.

So a program that sets `VK_KHRONOS_VALIDATION_ENABLES` is ignored wherever `VK_LAYER_ENABLES` is set: in that run,
the prints it asked for never came.

At every instance made with the variable came a `VALIDATION-SETTINGS` warning. Case 10 printed one whole:

@terminal renders/make.out 192-198

The variable set was `VK_KHRONOS_VALIDATION_ENABLES`, and the warning names `VK_LAYER_ENABLES`. The layer reports the
variable under the manifest's name, as a deprecated setting. It names the new setting for the tool case 10 asked for
(`VK_LAYER_VALIDATE_SYNC=1`, synchronization validation). It still reads it: every case above ran the tools it named.

**Where the [[ID]] sits.** Every line above names a message by its [[ID]], and the measurement read it from the
callback data's `pMessageIdName`, a field of its own beside the text, `pMessage`. The text has no [[ID]] in it: the
call's name, then the layer's words, over several lines. Case 7's print, whole:

@terminal renders/make.out 116-116

Lesson 10's messenger hands on the text alone, so the framework needs one that hands on both: Step 9's
`LayerListener`.

**The status message.** One message every measurement above filtered out: the layer's own status message, sent at
`vkCreateInstance`, which lists the tools it turned on. Case 8 printed it, its [[ID]] `CURRENT-VALIDATION-ENABLED`, a
tool a line, each line beginning with two spaces:

@terminal renders/make.out 118-137

It is the plainest way to ask the layer which tools it runs: no mistake has to be made to find out.
{os|("Validaiton" is the layer's own spelling.)|}

# Part 2 · Where the code goes

## Step 7 · What the framework decides, and one file {background}

Steps 2 to 6 measured the tools. The framework's part is small: ask the layer for them by name, and hear what they say
with the [[ID]]. Five decisions shape it, each from a measurement:

- **Asked for in the environment.** `VK_KHRONOS_VALIDATION_ENABLES` needs no structure in the instance's chain and no
  extension (Step 6): one call before `InstanceBuilder::Build` is enough. Set from outside, the same variable gives the
  tools to a program that was never written to ask for them, without a rebuild.
- **Each tool once, in one fixed order.** The layer ran the tools named in any order, once or twice (Step 6), so the
  same tools always make the same text: something a test can compare. Tools asked for together ran together.
  Synchronization validation ran with best practices (Step 6), GPU-assisted validation with debug printf (Step 5),
  and case 7 ran three at once: synchronization validation, debug printf and best practices.
- **Cleared after.** The layer reads the variable when an instance is made (Step 6), and the variable stays set until
  the program removes it. So the caller clears it as soon as its instance is made.
- **Refused under `VK_LAYER_ENABLES`.** The layer reads that variable first (Step 6). A request for other tools while
  it is set is refused, rather than set and then ignored. It is not overwritten either: it belongs to whoever set
  it.
- **A listener of its own.** A second messenger on the instance, which hands on each message with its [[ID]]: Lesson
  10's hands on the text alone (Step 6).

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Debug/LayerTools.cpp` (new) | which tools, and asking for them; hearing and reading what they say | 8 to 9 |

The file's functions go in the module's namespace, `FRG::Debug`, which `LayerTools.hpp` declares them in. The file
starts with the module's `Pch.hpp`, then `Debug/LayerTools.hpp`, and has two `using` lines: one for `FRG::Core`, for
`Result`, `Error` and `UniqueHandle`; one for `FRG::Devices`, for `Instance` and `MessageSeverity`.

`LayerTools.hpp` is given, with `LayerTool`, `LayerToolPlan`, `LayerMessage` and the class `LayerListener` declared.
Run `TestEngine.bat 109` from the `frg` folder before writing anything. All 7 tests wait:

@terminal sim/step-0.txt 4-21

# Part 3 · Build it

## Step 8 · Asking for the tools {think sim=8} `LayerToolPlan PlanLayerTools(std::span<const LayerTool> tools);   std::string LayerToolEnables(const LayerToolPlan& plan);   Core::Result<void> RequestLayerTools(const LayerToolPlan& plan);`

Three functions turn "these tools, please" into the variable the layer reads. Each tool has an enable, a
`VkValidationFeatureEnableEXT` value such as `VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT`: the
names Steps 2 to 6 put in `VkValidationFeaturesEXT` and in the variable. `PlanLayerTools` makes a `LayerToolPlan`:
the enables, one for each tool asked for. `LayerToolEnables` writes a plan as the variable's text.
`RequestLayerTools` sets `VK_KHRONOS_VALIDATION_ENABLES` to that text, for the next instance made.

One new thing: an environment variable set from inside the program. {os|Windows has `_putenv_s(name, value)`: it sets `name` for this process, and with an empty `value` it removes `name`.|Linux has two functions, in `<stdlib.h>`: `setenv(name, value, 1)` sets `name` for this process, replacing what it held, and `unsetenv(name)` removes it.} `std::getenv(name)` reads a variable back, and
gives null for one that is not set. So after {os|`_putenv_s("X", "")`|`unsetenv("X")`}, `std::getenv("X")` is null. {os||(`setenv("X", "", 1)` would leave it set, and empty.)}

@figure plan

```
const std::array<LayerTool, 3> asked{LayerTool::BestPractices, LayerTool::Synchronization, LayerTool::Synchronization};
LayerToolPlan plan = PlanLayerTools(asked);
// plan.enables: VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT, then
//               VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT: each tool once, in LayerTool's order
std::string text = LayerToolEnables(plan);
// text: "VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT,VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT"
Result<void> set = RequestLayerTools(plan);
// set: success; VK_KHRONOS_VALIDATION_ENABLES holds text, for the next instance made in this process
Result<void> cleared = RequestLayerTools(LayerToolPlan{});
// cleared: success; the variable is gone: std::getenv gives null for it
```

**The contract.** The plan has one enable for each tool asked for, however often, in `LayerTool`'s order; its text is
their whole names joined by commas, `""` for none. `RequestLayerTools` sets the variable to the text, or removes it for
an empty plan, and returns `NotSupported`, setting nothing, when tools are asked for while `VK_LAYER_ENABLES` holds
other text.

`LayerTool`'s order is the order of its declaration in the header: synchronization, GPU-assisted, debug printf, best
practices. Further cases, each a test's (the names without their common start, `VK_VALIDATION_FEATURE_ENABLE_`):

| Asked for | `VK_LAYER_ENABLES` | Result |
|---|---|---|
| debug printf and GPU-assisted | not set | enables `GPU_ASSISTED_EXT`, then `DEBUG_PRINTF_EXT` |
| debug printf | not set | enables `DEBUG_PRINTF_EXT` |
| nothing | not set | no enables, and `LayerToolEnables` gives `""` |
| debug printf | the synchronization name | `NotSupported`; `VK_KHRONOS_VALIDATION_ENABLES` not set |
| synchronization | the same name | success: the layer would run the same tool either way |
| nothing | the same name | success: an empty plan only clears the framework's own variable |

The fourth row's detail is "VK_LAYER_ENABLES is set to VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT,
which the layer reads in place of VK_KHRONOS_VALIDATION_ENABLES: the tools asked for would not run". The test asks
only that it names `VK_LAYER_ENABLES`.

@byhand
Q: GPU-assisted validation alone. What does `LayerToolEnables` give?
A: `"VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT"`: one name, and no comma.
Q: A version that asks about best practices first. What is `plan.enables` in the trace?
A: Best practices, then synchronization. "Each tool is asked for once, in LayerTool's order" and "The environment variable names the tools, joined by commas" fail (`renders/mutations.out`, "8 plan: best practices first").
Q: A version that calls {os|`_putenv_s`|`setenv`} only when the text is not empty{os||, and nothing when it is}. What does `std::getenv` give after `cleared`?
A: The text, still: the variable stays set for whatever instance is made next. "Tools asked for while VK_LAYER_ENABLES names others are refused" fails, at its last check ("8 request: an empty plan leaves the variable").

**Also required.** Nothing in the engine gives an enable's name: each is written out whole, and the test compares the
whole text ("8 enables: GPU-assisted misspelt" is caught). A refused request leaves `VK_KHRONOS_VALIDATION_ENABLES` as
it was: the test reads it after the refusal.

**Write** `PlanLayerTools`, `LayerToolEnables` and `RequestLayerTools`, in the new `LayerTools.cpp`.

@details Need a reminder? std::find
`std::find(first, last, x)` (`<algorithm>`) walks from `first` towards `last` and returns where it finds `x`, or `last`
when it does not. A `std::span` has `begin()` and `end()`, as a vector has.
@end

@nudge
`std::find` tells you whether one tool was asked for. In which order do you ask it about the four tools, so that the
same tools always make the same plan?

@nudge
`VK_LAYER_ENABLES` holds exactly your text. Is anything lost if you go ahead? And when nothing is asked for?

@nudge
What must the variable be after an empty plan, and {os|what does `_putenv_s` do with an empty value|which of the two functions leaves it so}?

@mine

@seen Four pass: the three tests of Step 8's functions, and the synchronization test, which asks for its tool
through `RequestLayerTools`. The other three wait for Step 9.

## Step 9 · Hearing and reading what the tools say {think sim=9} `static Core::Result<LayerListener> Create(const Devices::Instance& instance, VkDebugUtilsMessageSeverityFlagsEXT severities, LayerMessageCallback callback);   std::optional<LayerTool> ToolOf(std::string_view messageId) noexcept;   std::string PrintfText(const LayerMessage& message);`

`LayerListener::Create` makes a messenger of its own on an instance, which hands each message to a callback as a
`LayerMessage`: its severity, its [[ID]] and its text. `ToolOf` says which tool an [[ID]] comes from, and `PrintfText`
gives back the words a shader printed.

A messenger is made as Lesson 10 made the instance's. A `VkDebugUtilsMessengerCreateInfoEXT` names:

- the severities and types of message it wants;
- a callback function with `VKAPI_ATTR` and `VKAPI_CALL`;
- one pointer of yours, its user data, which the layer gives back with every message.

The command that makes it, `vkCreateDebugUtilsMessengerEXT`, belongs to `VK_EXT_debug_utils`, so it is looked up with
`vkGetInstanceProcAddr`. Lesson 10's `MessengerDeleter` ([its Step 24](lesson:10#step-24)) looks up the command that
destroys one the same way, with the instance it keeps. Each messenger on an instance is given the messages its own
severities and types ask for.

In the trace, `say(severity, id, text)` hands the layer a message of your own through `vkSubmitDebugUtilsMessageEXT`,
a command of the same extension: the layer passes it to every messenger that asks for its severity and type. The tests
do the same, so no driver is given anything invalid. `instance` is an `Instance` made with validation on.

```
std::vector<LayerMessage> heard;
auto made = LayerListener::Create(instance, VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT,
                                  [&](const LayerMessage& m) { heard.push_back(m); });
// made: a listener, a messenger of its own on instance, for warnings
say(VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT, "frg-one", "the first");
// heard: 1 message: severity Warning, id "frg-one", text "the first"
say(VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT, "frg-quiet", "not asked for");
// heard: still 1: info was not asked for
```

Then the reading. Step 6's print, as the listener gives it:

@figure message

```
std::optional<LayerTool> a = ToolOf("SYNC-HAZARD-WRITE-AFTER-WRITE");             // a: Synchronization
std::optional<LayerTool> b = ToolOf("VUID-vkCmdDispatch-storageBuffers-06936");   // b: empty: a VUID names no tool
LayerMessage print{MessageSeverity::Info, "VVL-DEBUG-PRINTF",
                   "vkQueueSubmit(): pSubmits[0] DebugPrintf:\ninvocation 2 wrote 14"};   // Step 6's print
std::string words = PrintfText(print);   // words: "invocation 2 wrote 14"
```

**The contract.** `Create` refuses a null callback or no severity (`InvalidArgument`) and an instance without
`VK_EXT_debug_utils` (`NotSupported`); otherwise its listener hears the severities given, of the general, validation and
performance types, until it is destroyed. `ToolOf` names a tool by `SYNC-` at the [[ID]]'s start, or `BestPractices` or
`DEBUG-PRINTF` in it; `PrintfText` gives all that follows `DebugPrintf:` and its line break, from `VVL-DEBUG-PRINTF`
only.

Further cases, each a test's:

| Call | Result | Why |
|---|---|---|
| `say` with a null [[ID]] | heard, its `id` empty | a message may come with no [[ID]] |
| the listener moved into another, the one moved from destroyed, then `say` | heard | the messenger moved with it |
| `say` after the listener is gone | not heard | its messenger is destroyed with it |
| `Create` with a null callback; with severities `0u` | `InvalidArgument`, each | nothing to call; nothing to hear |
| `Create` on an instance made without validation | `NotSupported` | `vkGetInstanceProcAddr` gives null for the command |
| `ToolOf("BestPractices-vkBindBufferMemory-small-dedicated-allocation")` | best practices | Step 5's warning |
| `ToolOf("VVL-DEBUG-PRINTF")` | debug printf | a shader's print |
| `ToolOf("CURRENT-VALIDATION-ENABLED")`; `ToolOf("")` | nothing, each | the status message; no [[ID]] |
| `PrintfText` of a `VVL-DEBUG-PRINTF` message `"no layout known"` | `""` | no `DebugPrintf:` line in it |
| `PrintfText` of the trace's text under `SYNC-HAZARD-WRITE-AFTER-WRITE` | `""` | the [[ID]] decides, not the words |

The fifth row's detail is "the instance has no VK_EXT_debug_utils: it was made without validation". The specification's
table for `vkGetInstanceProcAddr` (version 1.4.357) gives `NULL` for a command of an extension the instance did not
enable ("any other case, not covered above").

@byhand
Q: A shader printed two lines: the text is `"vkQueueSubmit(): pSubmits[0] DebugPrintf:\nlight 7\nof 9"`. What does `PrintfText` give, and what does a version that starts after the last line break give?
A: `"light 7\nof 9"`, the shader's own line break kept. The other gives `"of 9"`, half of it: "A message's [[ID]] says which tool sent it, and a printf message what the shader printed" fails (`renders/mutations.out`, "9 printf: after the last line break"). Fixit 109a is that mistake.
Q: A version that starts 12 characters after where `DebugPrintf:` starts. What is `words`?
A: `"\ninvocation 2 wrote 14"`: `DebugPrintf:` is 12 characters, and the line break is the 13th. Two tests fail ("9 printf: line break kept").
Q: A version that asks for the general type only. Is a message of the validation type heard?
A: No, and neither are the layer's prints: the printf test fails with "printf messages read: 0; IDs heard: ; 99 messages heard" (`renders/mutation-general-type.txt`; "9 listener: general type only").

**Also required.**

- The user data still names the callback after `Create` returns and after the listener is moved. A version that
  points it at the parameter `callback` failed the listener test with "the test threw an exception", "got: bad
  function call" (`renders/mutation-user-data.txt`). Then the program ended {os|with exit code 0xC0000409, a fast fail: Windows' code for a program that ended itself at once, with no clean-up.|at once, with no clean-up, as `std::abort()` ends one.}
- The severity bit becomes a `MessageSeverity` as in Lesson 10's messenger: error, then warning, then info, anything
  else verbose.
- The callback returns `VK_FALSE`, as the specification asks of an application (quoted in
  [Lesson 108, Step 3](lesson:108#step-3)). With `VK_TRUE` every test passes here, so it is checked only by reading.
- A failed `vkCreateDebugUtilsMessengerEXT` is `VulkanCallFailed`, naming the call, with its result. No test makes it
  fail, so it is checked only by reading.
- No test or mutation leaves out the performance type, so it is checked only by reading.

**Write** `LayerListener::Create`, `LayerListener::MessengerDeleter`'s call, `ToolOf` and `PrintfText`, with the
callback and a severity function in an unnamed namespace.

@details Need a reminder? std::make_unique
`std::make_unique<T>(args)` (`<memory>`) makes a `T` on the heap from `args` and returns the `std::unique_ptr<T>` that
owns it. `.get()` gives the `T`'s address. Moving the `unique_ptr` moves the ownership, not the `T`, so the address
stays the same.
@end

@nudge
The messenger keeps one pointer of yours for as long as it lives. Where must the callback be, so that the pointer still
names it after the listener is moved?

@nudge
An [[ID]] that starts with `VUID-`: which part of the layer sent it, and can the [[ID]] tell?

@nudge
Counted from where `DebugPrintf:` starts, where does the shader's first word start?

@mine

@seen All 7.

# Run the tests

## Step 10 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 109
TestEngine.bat 109 upto
```

@tests
Each tool is asked for once, in LayerTool's order | once each
The environment variable names the tools, joined by commas | the variable
Tools asked for while VK_LAYER_ENABLES names others are refused | under VK_LAYER_ENABLES
A message's [[ID]] says which tool sent it, and a printf message what the shader printed | reading
A listener hears each message with its [[ID]], of the severities asked, until it is gone | listener
Synchronization validation asked for in the environment is what the layer turns on | sync on
Debug printf asked for in the environment brings back what the shader printed | printf

**Done when** all 7 pass, and `TestEngine.bat 109 upto` passes too. The last three need a GPU and the validation layer;
without them they are skipped, and say so.

The synchronization test reads the layer's status message (Step 6, case 8), not a hazard: it asks the layer which tools
it turned on, and no mistake has to be made in the test process, where every other test runs too. GPU-assisted
validation and best practices are measured in Steps 3, 5 and 6, but not tested. A test every learner runs should not
write past a buffer: on a GPU without `robustBufferAccess`, what such a write does is undefined. Best practices gives
advice (Step 5).

@details Deeper: how the tests themselves were tested
29 small changes to the [[reference]] framework's code for this lesson, each a mistake against a rule of Steps 8 and 9,
were run against the tests (`renders/mutations.py`, `renders/mutations.out`, with layer 1.4.357). The 26 aimed at a
rule a test checks were all caught. The three marked "(passes)" break a rule no test can see, and every test passes
with them:

- `SYNC` looked for anywhere in an [[ID]] rather than at its start (no test gives an [[ID]] that holds it elsewhere);
- a failed `vkCreateDebugUtilsMessengerEXT` given another error code (no test makes it fail);
- `VK_TRUE` returned from the listener's callback.
@end

@box At work
A common arrangement:

- the core checks always on in development builds;
- synchronization validation on in the test runs (it is slower, and finds what pictures do not);
- GPU-assisted validation and debug printf switched on when a shader is the suspect;
- best practices read now and then, not obeyed by rule.

The environment variable is what makes the tools cheap to reach for: no rebuild, and the program does not need to know.
@end

# Where this shows up next

- [Lesson 110](lesson:110) measures what the CPU stopped doing.
