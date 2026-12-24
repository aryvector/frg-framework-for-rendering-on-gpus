lesson: 108
title: Device lost, device fault and debug labels
emoji: 🏷
kind: Engine
shape: 4
time: about ninety minutes: ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 107, about ten minutes. A colleague's overlap rule says every command a culling pass laid down
overlaps the next. Before you open a hint, say which slot `firstInstance + instanceCount` names.

@fixit 107a

# Before you start

@outcome
What helps when work on the GPU goes wrong: **names** and **labels** in the layer's reports, a queue's labels kept
balanced, the **device lost** recognised, and a **device fault** described. Measured first, then `Diagnostics.cpp`.

**Time:** about ninety minutes. Ten minutes of warm-up, thirty of reading with measurements, then three steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · When the GPU goes wrong {background}

**What it is for.** When a frame goes wrong, the first question is where. A mistake the validation layer catches comes
with a report that lists its objects by handle, a number that says nothing about which buffer of yours it was.
[Lesson 15](lesson:15#step-7), Step 7, gave objects names with `vkSetDebugUtilsObjectNameEXT`, from the extension
`VK_EXT_debug_utils`: a named buffer is "particles" in every report about it. A mistake the layer cannot see shows up
on the GPU, a shader reading out of bounds or a command running too long, and the driver may give up the device. Then
what is left to go on is where the work was.

One new word: a {{label|debug label|labels|A name for a region of a command buffer's commands, or of a queue's submissions, from VK_EXT_debug_utils; regions nest, and the layer's reports and capture tools list the ones open.}}
names a region of commands. `vkCmdBeginDebugUtilsLabelEXT` begins one in a command buffer, "frame", and
`vkCmdEndDebugUtilsLabelEXT` ends the innermost one open, so regions nest: "shadows" inside "frame". Three command
buffers submitted to one queue, in order; a region may begin in one command buffer and end in a later one:

@figure labels

Three more label commands: `vkCmdInsertDebugUtilsLabelEXT` marks a single point, a *point label*, such as "here"; a
queue gets regions of its own, around submissions, with `vkQueueBeginDebugUtilsLabelEXT` and
`vkQueueEndDebugUtilsLabelEXT`.

A second new word: the {{device lost|device lost|device lost|The state a device is in once the driver can no longer run its work: work in flight is gone, and the calls that can report it return VK_ERROR_DEVICE_LOST.}}.
The driver can no longer run the device's work: the work in flight is gone, and the calls that can report it return
`VK_ERROR_DEVICE_LOST`. For example, a frame waits for its fence with `vkWaitForFences`; that wait has
`VK_ERROR_DEVICE_LOST` among its results (the registry, `vk.xml`), returned in place of `VK_SUCCESS` once the device is
lost.

A third, a {{device fault|device fault|device faults|What VK_EXT_device_fault lets an application ask a device after it is lost: the addresses it faulted on and their kind, and the vendor's own codes.}},
is what `VK_EXT_device_fault` lets an application ask a lost device: the addresses it faulted on, their kind, and the
vendor's own codes. For example, Step 9's fault, made up: a read at address 0x20010, which the device knows only to
within 0x10 bytes.

**Where it sits.**

| What | Comes from | Says |
|---|---|---|
| a name | `vkSetDebugUtilsObjectNameEXT` (`VK_EXT_debug_utils`) | which object a report is about |
| a label | the five label commands (`VK_EXT_debug_utils`) | which region a report, or a crash, came from |
| the device lost | the result `VK_ERROR_DEVICE_LOST` | that the GPU stopped |
| a device fault | `VK_EXT_device_fault` | where the GPU faulted |

## Step 2 · Measured: a name in a message {background}

One mistake, a fill at offset 2 (`vkCmdFillBuffer`'s offset must be a multiple of 4). It is reported with no names,
then with the buffer named "particles", the command buffer "frame 12", and the fill inside two labels. Measured by
`renders/measure108.cpp`, which `renders/make.py` builds with cl and runs on this machine's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, under validation layer 1.4.357; its messenger hears errors only and returns
`VK_FALSE`, so a reported call goes on:

@terminal renders/make.out 1-15

The names changed the report's objects, not its text, which names neither. So the naming test reads the objects'
names. Case 2 also lists the command buffer's two open labels.

## Step 3 · Measured: labels, and what the layer makes of them {background}

Three more reports, labels open around each mistake. Case 3: a one-time command buffer submitted twice, inside the
queue's label "submit 7". Case 4: a dispatch with no pipeline bound, in the command buffer "frame 12", inside "frame"
(in a colour) and "upload", after the point label "here". Case 5: a submit with a fence already signalled, inside
"submit 7", then again after that label ended:

@terminal renders/make.out 16-45

A report lists a command buffer's labels when one of its objects is that command buffer, and the queue's when one is
the queue. Case 3's only object is the command buffer, so "submit 7" is missing. Case 4 lists the point label first,
then the regions innermost first. Case 5 lists "submit 7" while it is open, and nothing once it is ended.

Then a label ended that was never begun, and one begun and never ended, each recorded and then submitted:

@terminal renders/make.out 46-59

That program hears errors only. `renders/probe108.cpp` hears every severity and type, and prints the first 160
characters of each message. Its cases:

- (a) the end with none open;
- (b) the label left open;
- (b2) an end in a new command buffer after (b);
- (c) a region begun in one command buffer and ended in the next.

@terminal renders/probe108.out 1-8

Only (a) gets a line, and only at the submit. (b2) and (c) are allowed: "When viewed from the linear series of
submissions to a single queue, the calls to vkCmdBeginDebugUtilsLabelEXT and vkCmdEndDebugUtilsLabelEXT must be matched
and balanced". An end needs "an outstanding vkCmdBeginDebugUtilsLabelEXT command prior to the
vkCmdEndDebugUtilsLabelEXT on the queue" (01912). So the balance belongs to the queue, not to one command buffer. The
layer checks the ends, not a region left open, and only where it is loaded.

A messenger that returns `VK_TRUE` makes layer 1.4.357 skip the reported call (cases 11 and 12, in the box below). The
two tests of this lesson that read the layer's reports make their mistakes on purpose, so each uses a messenger of its
own that returns `VK_TRUE`, and no driver is given them.

@details Deeper: why the tests stop their mistakes
A call the specification forbids is one no driver promises to survive. Case 13 gave lavapipe two submits of one
signalled fence, and it went on. Your AMD Radeon RX 9070 XT crashed the whole test run at case 4's dispatch
with no pipeline (reported 9 November; not rerun here). Under `VK_TRUE` a submit returns
`VK_ERROR_VALIDATION_FAILED_EXT` (case 11), and a recorded command is left out (case 12). The fill wrote its bytes
under `VK_FALSE`, none under `VK_TRUE`. The report still comes first (Step 7's trace shows its labels under
`VK_TRUE`):

@terminal renders/make.out 79-139

What `VK_TRUE` does is up to the layer: "The callback returns a VkBool32, which is interpreted in a layer-specified
manner. The application should always return VK_FALSE. The VK_TRUE value is reserved for use in layer development."
So FRG's messenger, an app's, returns `VK_FALSE`, and the label test checks that both its submits returned
`VK_ERROR_VALIDATION_FAILED_EXT`: another layer version may do otherwise.
@end

## Step 4 · Measured: device faults, and the device lost {background}

@terminal renders/make.out 60-61

The course's GPU does not offer `VK_EXT_device_fault`: vulkaninfo names no device fault
(`renders/fault-extensions.out`). And no device was lost for this course: a device lost cannot be made on purpose and
safely. So the fault's report (Step 9) is checked against made-up values, by the specification's rules.

@details Deeper: VK_KHR_device_fault, and the KHR names in the test runner
Vulkan's 1.4.357 headers also have a newer extension, `VK_KHR_device_fault`. The address and vendor structures of
`VK_EXT_device_fault` are now second names for that extension's: `VkDeviceFaultAddressInfoEXT` is
`VkDeviceFaultAddressInfoKHR`, and `VkDeviceFaultVendorInfoEXT` is `VkDeviceFaultVendorInfoKHR`. That is why the test
runner (Step 6) prints `...KHR` where this page's signatures say `...EXT`: they are the same types. The framework looks
for `VK_EXT_device_fault` only, so a device that offers only the KHR extension reads as having none: checked only by
reading the code, as no GPU here offers either.
@end

## Step 5 · What the framework decides {background}

Two last measurements: a name given with `VK_OBJECT_TYPE_UNKNOWN` in place of its type, and where the six commands the
framework uses for names and labels are found.

@terminal renders/make.out 62-78

The name is reported under 02587, the rule it breaks (the type "must not be VK_OBJECT_TYPE_UNKNOWN"), and under 02590,
about the handle (`renders/probe108.out`, case (d), has its text). An instance made without `VK_EXT_debug_utils` gives
none of the six commands, made with it all six, with the layer or without it.

- **Names and labels, loaded from the instance**: all six, or none and an error. FRG's instances have
  `VK_EXT_debug_utils` whenever they validate ([Lesson 10](lesson:10#step-9), Step 9).
- **A queue's labels, followed in submission order**: what is open, and each end with none open reported (01912).
- **The device lost, recognised by one value**, so that no other error is mistaken for it.
- **A fault described**: each address's kind and range, and which named buffer it falls in.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Debug/Diagnostics.cpp` (new) | names and labels; a queue's labels; a device fault | 7 to 9 |

`Debug/Diagnostics.hpp` is given, with `DebugUtils`, `LabelEvent`, `QueueLabels`, `DeviceFaultSupport`,
`AddressRange` and `KnownRegion`. The new file starts with the module's `Pch.hpp` and `Debug/Diagnostics.hpp`; its
definitions go inside `FRG::Debug`, with a `using namespace` line for `FRG::Core` (`Load` returns Lesson 10's
`Result`). Run `TestEngine.bat 108` before writing anything. All 8 tests wait (the `...KHR` type names in it are
Step 4's box):

@terminal sim/step-0.txt 4-23

# Part 3 · Build it

## Step 7 · Names and labels {quick sim=7} `static Core::Result<DebugUtils> Load(VkInstance instance);   VkResult Name(VkDevice device, VkObjectType type, uint64_t handle, const char* name) const;   void Begin(VkCommandBuffer cmd, const char* name, std::array<float, 4> colour = {}) const;   void End(VkCommandBuffer cmd) const;   void Insert(VkCommandBuffer cmd, const char* name) const;   void BeginQueue(VkQueue queue, const char* name) const;   void EndQueue(VkQueue queue) const;`

`DebugUtils` (given) holds six commands of `VK_EXT_debug_utils`: the naming command and Step 1's five label commands.
`Load` finds them; each other function fills one small structure and calls one of them.

**`Load`.** Re-explained from [Lesson 101](lesson:101#step-9), Step 9: an extension's commands are not in the loader's
library ({os|`vulkan-1.dll`|`libvulkan.so.1`} exports none of these: `renders/loader-exports.out`). An instance's extension command is asked
of the instance by name: `vkGetInstanceProcAddr(instance, "vkCmdBeginDebugUtilsLabelEXT")` returns a generic
`PFN_vkVoidFunction`, null when the instance does not have it, which `reinterpret_cast` turns into the command's own
type, `PFN_vkCmdBeginDebugUtilsLabelEXT`. A call through null crashes, so `Load` checks all six first, and returns
[Lesson 10](lesson:10#step-12)'s `Result`: the value, or an `Error` with its `ErrorCode`.

**The two structures.** A name: `VkDebugUtilsObjectNameInfoEXT`, with `sType`, `objectType`, `objectHandle` (the
handle as a `uint64_t`, as in Lesson 15) and `pObjectName`. A label: `VkDebugUtilsLabelEXT`, with `sType`,
`pLabelName` and `color`, four floats; "If all elements in color are 0.0, then it is ignored", so the default colour
is none. An end names nothing: Vulkan keeps the nesting.

Here `plain` is an FRG instance made without validation, so without the extension. `instance` is one made with it,
`device` a device on it, `buffer` a 256-byte buffer that transfers may write, and `cmd` a command buffer being
recorded. A messenger like the label test's keeps each error's objects and labels, and returns `VK_TRUE` (Step 3).
Each fill is Step 2's mistake, made for its report:

```
Result<DebugUtils> none = DebugUtils::Load(plain.Handle());       // none: an error, FeatureUnsupported
Result<DebugUtils> utils = DebugUtils::Load(instance.Handle());   // utils: the six commands
uint64_t number = reinterpret_cast<uint64_t>(buffer.Handle());    // the buffer's handle, as a number
VkResult named = utils->Name(device.Handle(), VK_OBJECT_TYPE_BUFFER, number, "particles");
                                                                  // named: VK_SUCCESS; no report
utils->Begin(cmd, "frame", {1.0f, 0.5f, 0.0f, 1.0f});             // cmd: "frame" begun, in (1, 0.5, 0, 1)
utils->Begin(cmd, "upload");                                      // cmd: "upload" begun inside it
utils->Insert(cmd, "here");                                       // cmd: the point "here"
vkCmdFillBuffer(cmd, buffer.Handle(), 2u, 16u, 0u);               // reported: objects cmd and "particles",
                                                                  // labels "here", "upload", "frame"
utils->End(cmd);                                                  // cmd: "upload" ended
utils->End(cmd);                                                  // cmd: "frame" ended
vkCmdFillBuffer(cmd, buffer.Handle(), 2u, 16u, 0u);               // reported again: no labels
```

The queue's two, with `queue` the device's queue, `signalled` a fence made signalled and `nothing` a submit info with
no command buffers: each submit is Step 3's case 5.

```
utils->BeginQueue(queue, "submit 7");                             // the queue: "submit 7" begun
VkResult s = vkQueueSubmit(queue, 1u, &nothing, signalled);       // reported: the queue's label "submit 7";
                                                                  // s: VK_ERROR_VALIDATION_FAILED_EXT
utils->EndQueue(queue);                                           // the queue: "submit 7" ended
s = vkQueueSubmit(queue, 1u, &nothing, signalled);                // reported again: no queue label
```

**The contract.** `Load` asks the instance it is given for each of the six by its own name, and returns
`FeatureUnsupported` if any is null. Each other function calls its command once: `Name` with the caller's type, handle
and name, returning what the call returned; `Begin` with the name and all four numbers of the colour.

@byhand
Q: `Load` without its check for null. What does the trace's first line give?
A: A `DebugUtils` of six null pointers, and no error. The load test fails ("7 load: no check" in `renders/mutations.out`).
Q: `Name` passes `VK_OBJECT_TYPE_UNKNOWN` in place of the caller's type. What happens at the `Name` line?
A: One report, 02587, the first of Step 5's two. The trace's messenger returns `VK_TRUE`, so the layer stops the call: `named` is `VK_ERROR_VALIDATION_FAILED_EXT`, and the first fill's report lists the buffer with no name. The naming test fails (its run: `renders/mutation-7-type-ignored.out`).
Q: `Name` returns `VK_SUCCESS` whatever the call returned. What changes?
A: Nothing here: every name in the trace and the tests is given right, so the call returns `VK_SUCCESS` anyway. Every test passes ("7 name: result dropped (passes)"): checked only by reading your code.
Q: `Begin` leaves the colour out. What does the first fill's report give for "frame"?
A: The colour (0, 0, 0, 0): no colour. The label test fails ("7 begin: colour ignored").
Q: `End` calls nothing. What does the second fill's report list?
A: "here", "upload" and "frame": nothing was ended, and the point label is still listed with them. The label test passes ("7 end: never called (passes)"): it reads its report before its ends, and the layer reports no label left open (Step 3). Checked only by reading your code.
Q: `Insert`, `BeginQueue` or `EndQueue` calls nothing. Which report shows it?
A: The first fill's lists no "here"; the first submit's no "submit 7"; the second submit's still "submit 7". The label test fails each time ("7 insert: never called", "7 queue: begin never called", "7 queue: end never called").

**Also required.** Each command asked for by its exact name: one name wrong, the insert command's, makes `Load` fail on
every instance, and two tests fail ("7 load: the insert command asked by a wrong name"). The error's detail is "the
instance was made without VK_EXT_debug_utils"; the load test reads only the code, so the words are checked only by
reading.

**Write** the seven functions of `DebugUtils`, in the new `Diagnostics.cpp`.

@details Need a reminder? Copying into a C array
A C array, such as `float c[4]`, cannot be assigned: MSVC 19.51 says error C3863, "array type 'float [4]' is not
assignable". `std::memcpy(to, from, n)` (`<cstring>`) copies `n` bytes from one place to another.
@end

@mine

@seen Three of the 8: the naming, loading and label tests.

## Step 8 · A queue's labels {think sim=8} `std::vector<std::string> Submit(std::span<const LabelEvent> events);   std::string Where() const;   bool IsDeviceLost(VkResult result) noexcept;`

A `QueueLabels` (given) follows one queue's labels in submission order. `Submit` is given one command buffer's label
commands as it is submitted, each a `LabelEvent` (given: `begin`, false for an end, and `name`), and returns one
problem for each end with nothing open. `Where` gives the open regions as one line, for a log or a crash report.

**The open regions are a stack.** One new word: a *stack* is a list where the last thing put on is the first taken
off. A begin puts its name on; an end takes off the innermost, the last one put on. The given member `open_`, a
`std::vector<std::string>`, is that stack. It belongs to the queue, so it outlives each `Submit`.

@figure queue

**An end with nothing open** breaks 01912, which the layer reports only at the submit and only when loaded (Step 3).
`Submit` reports it always, as "a label ended with none open on the queue
(VUID-vkCmdEndDebugUtilsLabelEXT-commandBuffer-01912)"; the end changes nothing, and the events after it still count.
A region left open is no problem: a later command buffer may end it.

**Where** joins the open names outermost first with " > ", "frame > lighting"; nothing open gives "". **The device
lost** is `VK_ERROR_DEVICE_LOST` alone: an out-of-memory or a timeout leaves the device working.

```
QueueLabels q;
std::vector<std::string> p;
p = q.Submit(std::array{LabelEvent{true, "frame"}, LabelEvent{true, "shadows"}});
                                          // p: empty; q.Where(): "frame > shadows"
p = q.Submit(std::array{LabelEvent{false, ""}, LabelEvent{true, "lighting"}});
                                          // p: empty; q.Where(): "frame > lighting"
p = q.Submit(std::array{LabelEvent{false, ""}, LabelEvent{false, ""}});
                                          // p: empty; q.Where(): ""
p = q.Submit(std::array{LabelEvent{false, ""}});
                                          // p: one problem, naming 01912; q.Where(): ""
bool lost = IsDeviceLost(VK_ERROR_DEVICE_LOST);   // lost: true
```

**The contract.** `Submit` goes through the events in order on the one stack: a begin puts its name on, an end takes
the innermost off, or, with nothing open, adds the 01912 problem and changes nothing. `Where` joins `open_` from first
to last with " > "; `IsDeviceLost` is true for `VK_ERROR_DEVICE_LOST` alone.

Two more cases, each a test's:

| The call | Result | Why |
|---|---|---|
| with nothing open, `q.Submit` of an end, then a begin of "post" | one problem; `q.Where()`: "post" | the end changes nothing; the begin after it still counts |
| `IsDeviceLost` of `VK_SUCCESS`, `VK_TIMEOUT`, `VK_ERROR_OUT_OF_DEVICE_MEMORY` or `VK_ERROR_UNKNOWN` | false | each leaves the device working |

@byhand
Q: `open_` cleared at the start of each `Submit`. What does the trace's second submission give?
A: One problem, the end finding nothing open, and `q.Where()` "lighting": "frame" is forgotten. The labels test fails ("8 labels: a stack per command buffer" in `renders/mutations.out`).
Q: An end that takes off the outermost name. What is `q.Where()` after the second submission?
A: "shadows > lighting" ("8 labels: the outermost ended").
Q: `Submit` that stops at an end with nothing open. What does the table's first row give?
A: The one problem, but "post" is never put on: `q.Where()` is "" ("8 labels: break after an unmatched end").
Q: A region left open reported as a problem. What does the first submission return?
A: One problem where there is none: the second submission ends "shadows" lawfully ("8 submit: a region left open reported").
Q: `Where` joined from the innermost. What is it after the first submission?
A: "shadows > frame" ("8 where: innermost first").
Q: `IsDeviceLost` written as "any negative result". Which rows of the table change?
A: `VK_ERROR_OUT_OF_DEVICE_MEMORY` and `VK_ERROR_UNKNOWN` give true. `VK_TIMEOUT`, 2, is no error ("8 lost: any error").

**Also required.** The problem's words as above: the test reads only "01912" in them, so the rest is checked only by
reading. `noexcept` on `IsDeviceLost`, as in the header: MSVC 19.51 refuses a definition without it, error C2382,
"redefinition; different exception specifications".

**Write** `QueueLabels::Submit`, `QueueLabels::Where` and `IsDeviceLost`.

@details Need a reminder? A std::vector as a stack
`v.push_back(x)` adds `x` at the end; `v.pop_back()` removes the last element, and on an empty vector is undefined
behaviour; `v.back()` is the last element; `v.empty()` says whether there is none.
@end

@nudge
The second submission ends a region the first one began. Where must the stack live for that end to find it?

@nudge
What must `Submit` ask before it takes a name off?

@nudge
`open_` holds the names in the order they were put on. Which end of it is the outermost?

@mine

@seen Two more: the labels and the device lost.

## Step 9 · A device fault {think sim=9} `DeviceFaultSupport QueryDeviceFault(VkPhysicalDevice physical);   AddressRange FaultAddressRange(VkDeviceAddress reported, VkDeviceSize precision) noexcept;   std::vector<std::string> DescribeFault(std::string_view description, std::span<const VkDeviceFaultAddressInfoEXT> addresses, std::span<const VkDeviceFaultVendorInfoEXT> vendor, std::span<const KnownRegion> regions);`

`QueryDeviceFault` says what a GPU offers of `VK_EXT_device_fault`, in a `DeviceFaultSupport` (given: three `bool`s,
false to start). `FaultAddressRange` gives the addresses a reported one may stand for; `DescribeFault` turns a fault
into lines a person can read. None of them can fail.

**`QueryDeviceFault`** is [Lesson 104](lesson:104#step-6)'s `QueryConservative` (Step 6) with features where that had
properties. Re-explained: `vkEnumerateDeviceExtensionProperties`, called for the count and then the list, gives the
GPU's extensions. An extension's structure goes in the `pNext` chain of a `VkPhysicalDeviceFeatures2`
([Lesson 06](lesson:6#step-5), Step 5), filled by `vkGetPhysicalDeviceFeatures2`, only when the GPU lists the
extension. Here: `VkPhysicalDeviceFaultFeaturesEXT`, with `deviceFault` and `deviceFaultVendorBinary`.

**An address stands for a block.** A device reports each address with a *precision*: a power of two, the size of an
aligned block the fault is somewhere in. One address, by numbers: reported 0x10234, precision 0x100. Then
precision - 1 is 0xff, the low eight bits. The reported address with them cleared, 0x10200, is the block's first
byte; with them set, 0x102ff, its last. The specification's formulas: `reportedAddress & ~(addressPrecision - 1)` and
`reportedAddress | (addressPrecision - 1)`. A precision of 0 is no power of two, and 0 - 1 would wrap round to a number
with every bit set: the block would be every address. FRG takes 0 as 1: the block is the address alone.

**A buffer is in the fault when it overlaps the block.** A `KnownRegion` (given) is a buffer known by name, device
address and size. The fault may be anywhere in the block, so a region counts when it overlaps the block. Two ranges
overlap when each one's first byte is at or before the other's last. A region's last byte is its address plus one less
than its size; its address plus its size can wrap round to 0 at the top. A region of size 0 overlaps nothing.

@figure fault

**The lines** are those of the trace below. A type's name is its enumerator's own, for each of the seven,
`VK_DEVICE_FAULT_ADDRESS_TYPE_NONE_EXT` to `VK_DEVICE_FAULT_ADDRESS_TYPE_INSTRUCTION_POINTER_FAULT_EXT`; any other
value gives "an address type this framework does not know". Several regions are named in order, each in single quotes,
joined by a comma and a space. Every number is hexadecimal, lower case, with no leading zeros, after "0x".

Here `addresses` holds the test's two: a read at 0x20010, precision 0x10, and a write at 0x90000, precision 0x100.
`vendor` is one vendor fault, "shader core 3", code 0x2a, data 0x7; `regions` holds "particles" at 0x20000 and
"lights" at 0x30000, 0x100 bytes each; `device` is a device on the course's GPU:

```
DeviceFaultSupport s = QueryDeviceFault(device.PhysicalHandle());   // s: all three false
AddressRange r = FaultAddressRange(0x20010u, 0x10u);                // r: 0x20010 to 0x2001f
std::vector<std::string> lines = DescribeFault("a page fault", addresses, std::span(&vendor, 1u), regions);
// lines[0]: "device fault: a page fault"
// lines[1]: "VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT 0x20010 to 0x2001f, in 'particles'"
// lines[2]: "VK_DEVICE_FAULT_ADDRESS_TYPE_WRITE_INVALID_EXT 0x90000 to 0x900ff, in no known buffer"
// lines[3]: "vendor fault: shader core 3, code 0x2a, data 0x7"
```

**The contract.** `extension` is true exactly when the GPU lists `VK_EXT_device_fault`; only then are the two features
read, each true exactly when it is `VK_TRUE`. `FaultAddressRange` gives the two formulas, a precision of 0 taken as 1;
`DescribeFault` gives the lines above, in that order.

More cases, each a test's:

| The call | Result | Why |
|---|---|---|
| `FaultAddressRange(0x10234u, 0x100u)` | 0x10200 to 0x102ff | the low eight bits cleared, then set |
| `FaultAddressRange(0x10234u, 1u)`, and the same with `0u` | 0x10234 to 0x10234 | nothing to clear; 0 taken as 1 |
| `FaultAddressRange(0xfffffffffffffff0, 0x1000u)` | 0xfffffffffffff000 to 0xffffffffffffffff | the last page of the address space |
| the read, with one region at 0x1ff00 of 0x111 bytes | named | its last byte is 0x20010, the block's first |
| the read, with one region at 0x20018 of 8 bytes | named | inside the block, past the reported address |
| the read, with "particles", "empty" (0x20018, size 0) and "sparks" (0x20010, 4 bytes) | ", in 'particles', 'sparks'" | in order; size 0 overlaps nothing |
| a write at 0xffffffffffffff00, precision 0x10, with a region at 0xfffffffffffff000 of 0x1000 bytes | named | its last byte is 0xffffffffffffffff |
| each of the seven types at 0x40000, precision 1 | its own name | |

@byhand
Q: The upper end made as the lower end plus the precision. What is `r` in the trace?
A: 0x20010 to 0x20020: one byte past the block. The range test and the description test fail ("9 range: upper by adding" in `renders/mutations.out`).
Q: The reported address kept as the lower end. What does the table's first row give?
A: 0x10234 to 0x102ff ("9 range: reported as lower").
Q: A precision of 0 not taken as 1. What does `FaultAddressRange(0x10234u, 0u)` give?
A: 0x0 to 0xffffffffffffffff: every address ("9 range: precision 0 kept").
Q: The numbers written in decimal after the "0x". What is `lines[1]`'s range?
A: "0x131088 to 0x131103": 0x20010 is 131088 and 0x2001f is 131103 ("9 describe: hexadecimal in decimal").
Q: A region found only when it holds the reported address. Which rows of the table change?
A: Two rows. The region at 0x20018: not named, as it does not hold 0x20010. And the last page's: its address plus its size wraps to 0, so no reported address is below its end, and it is not named ("9 describe: regions by the reported address only").
Q: The region's end, its address plus its size, compared in place of its last byte. Which row changes?
A: The last page's: 0xfffffffffffff000 + 0x1000 wraps to 0, so the region is not named ("9 describe: end by address + size (wraps)").
Q: The size-0 check left out. What does the three-region row give?
A: ", in 'particles', 'empty', 'sparks'": 0x20018 plus one less than 0 wraps to 0x20017, inside the block ("9 describe: size 0 not excluded").
Q: The extension never found, or the features read without it. What do the tests see on the course's GPU?
A: Nothing: it has no `VK_EXT_device_fault`, so every field reads false either way, and every test passes ("9 support: extension never found (passes)", "9 support: features without the extension (passes)"). Checked only by reading your code.

**Also required.** The text for an address type outside the seven: no test gives one, so checked only by reading. No
validation error from `QueryDeviceFault`: the support test listens to the layer.

**Write** `QueryDeviceFault`, `FaultAddressRange` and `DescribeFault`.

@details Need a reminder? Bits, and hexadecimal text
`a & b` keeps the bits set in both, `a | b` the bits set in either, and `~a` turns every bit over: so `x & ~m` clears
the bits of `m` in `x`, and `x | m` sets them. `std::snprintf(buffer, sizeof buffer, "%llx", n)` writes `n`, an
`unsigned long long`, in lower-case hexadecimal.
@end

@nudge
Which of the two support steps must come first, and what do you return when the first finds nothing?

@nudge
What is precision - 1 as bits, for a power of two? And for 0?

@nudge
A region's last byte: why not compare its address plus its size?

@mine

@seen All 8.

# Run the tests

## Step 10 · Run the tests {quick}

```
cd frg
REM this lesson
TestEngine.bat 108
REM this lesson and every one before it
TestEngine.bat 108 upto
```

@tests
A name given to a buffer is in the layer's report about it | a name
DebugUtils loads only from an instance made with VK_EXT_debug_utils | the load
A command buffer's labels and the queue's are in the layer's reports about them | labels in reports
A queue's labels may span command buffers, and each end needs one open | labels
Only VK_ERROR_DEVICE_LOST means the device is lost | device lost
A fault's address is a range, as precise as the device reports it | the range
A fault is described by its addresses' types, ranges and buffers | the report
The device fault support is what Vulkan reports for it | support

**Done when** all 8 pass, and `TestEngine.bat 108 upto` passes too. Four need a GPU, and two of them the validation
layer; without it they are skipped, and say so. No test reads a real device fault: the course's GPU has none to give.

@details Deeper: what these tests catch
Of 31 small changes to the [[reference]] FRG's code for this lesson, 27 were caught by these tests
(`renders/mutations.py`, `renders/mutations.out`). Two of the four missed need another GPU: `VK_EXT_device_fault`
never found, and its features read without it. The other two could be seen by a test, and are not tested: `Name`
returning `VK_SUCCESS` whatever the call returned (Step 7), and an `End` that records nothing (Step 7). The order the
layer lists labels in is not tested either: another layer version may list them otherwise.
@end

@details Deeper: where the GPU itself was
`Where` is the regions the framework last saw submitted. With frames in flight, the GPU may still be on an earlier
submission when the device is lost. Where the GPU itself was needs a marker the GPU writes as it goes: the extensions
`VK_AMD_buffer_marker` and `VK_NV_device_diagnostic_checkpoints` are for that. This lesson builds neither, and no
device was lost here to compare.
@end

@box At work
Crash reports from players' machines are often all there is of a device lost: the regions open when it happened, the
fault's addresses, and the names of the buffers they fall in. Labels around every pass give the first of these. FRG
asks for `VK_EXT_debug_utils` only when it validates (Step 5), so a game that wants labels in its release builds adds
the extension itself.
@end

# Where this shows up next

- [Lesson 109](lesson:109) is the validation layer's other tools. No later lesson builds on `Diagnostics.hpp` yet.
