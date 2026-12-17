lesson: 108
title: Device lost, device fault and debug labels
emoji: 🏷
kind: Engine
time: about ninety minutes: ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 107, about ten minutes. A colleague's overlap rule says every command a culling pass laid down
overlaps the next. Before you open a hint, say which slot `firstInstance + instanceCount` names.

@fixit 107a

# Before you start

@outcome
What helps when work on the GPU goes wrong. **Names** for Vulkan objects, which the layer's reports then list;
**labels** for regions of command buffers and queues, kept balanced over a queue's submissions; the **device lost**
recognised; and a **device fault**, the GPU's own account of what it was doing, read and described. Measured first, on
the course's GPU: one mistake reported without names and with them, labels in the layer's reports and the layer's
checks of them, and what the GPU offers of device faults. Then `Diagnostics.cpp`.

**Time:** about ninety minutes: ten minutes of warm-up, thirty of reading with measurements, then three steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · When the GPU goes wrong {background}

A mistake the layer catches comes with a report, and the report lists its objects by their handles: each a number
that says nothing about which buffer of yours it was. `vkSetDebugUtilsObjectNameEXT` gives an object a name. You have used it
since [Lesson 15](lesson:15#step-11): `Device::SetObjectName` calls it, and `Buffer`, `Fence` and `CommandPool` pass
it their `debugName`. This lesson adds labels, from the same extension, `VK_EXT_debug_utils`.

A mistake the layer cannot see shows up on the GPU: a shader that reads out of bounds, a command that runs too long. The
driver may then lose the device: from then on, the calls that can report it may return `VK_ERROR_DEVICE_LOST`, and the
work in flight is gone.
What is left to go on is where the work was. **Labels**, `vkCmdBeginDebugUtilsLabelEXT` and its end, mark regions of
a command buffer, "frame", "shadows", so that a capture tool, a profiler or a crash report can say which region was
running; `vkCmdInsertDebugUtilsLabelEXT` marks a single point in one, a point label. **`VK_EXT_device_fault`** lets the application ask the device, after it is lost, what happened: the addresses
it faulted on, their kind, and a vendor's own codes.

@figure labels

## Step 2 · Measured: a name in a message {background}

One mistake, a fill at offset 2, which must be a multiple of 4, reported once with no names, and once with the buffer
named "particles", the command buffer named "frame 12", and the fill inside two labels (`renders/measure108.cpp`, run
by `renders/make.sh`; what it printed is in `renders/make.out`, without the loader's own "Loader Message" lines, and
its error output, which was empty, in `renders/words.out`).

Every measurement of this lesson ran with validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan
1.4.318). This program's messenger hears errors only and returns `VK_FALSE`: the layer reports and the call goes on,
except in cases 11 and 12, which say so. `make.out` does not print the layer's version; `renders/make.sh` sets that
layer up before it runs, and `renders/probe108.out` (Step 3) and `renders/mutations.out` print it in their first
line.

@terminal renders/make.out 1-15

The names changed the report's objects, not its text. The layer, version 1.4.357, lists two objects for the fill, the
command buffer and the buffer, and in case 2 each carries its name, "frame 12" and "particles"; the text does not name
the buffer. So a messenger that wants names in its log prints the objects' names (`pObjects[i].pObjectName`), and the
test checks the objects. [Lesson 15](lesson:15#step-7) measured the same with a buffer named `named-probe`. Case 2's
report also lists the command buffer's two open labels, "upload" and "frame": Step 3 finds out when labels appear.

## Step 3 · Measured: labels, and what the layer makes of them {background}

Three more reports, each with labels open around the mistake: a one-time command buffer submitted twice inside the queue
label "submit 7"; a dispatch with no pipeline bound, in the command buffer "frame 12", inside "frame" (with a colour)
and "upload", after the point label "here"; and a submit with a fence that is already signalled, inside "submit 7" and
again after that label ended:

@terminal renders/make.out 16-45

- **Case 3** lists one object, the command buffer, which has no labels of its own; the queue is not among its objects,
  so "submit 7" is not listed either.
- **Case 4**'s object is the command buffer, and the layer, version 1.4.357, lists its labels in the reverse of the
  order they were recorded: the point label "here", then the begun regions innermost first, "upload" before "frame",
  with "frame"'s colour. The command buffer's name, "frame 12", is there too.
- **Case 5**'s objects are the queue and the fence: "submit 7" is listed while it is open, and not after
  `vkQueueEndDebugUtilsLabelEXT`.

So a report carries a command buffer's labels when one of its objects is that command buffer, and the queue's when one
is the queue: case 2's objects were the command buffer and the buffer, so its labels came too. The layer lists the
innermost region first; the framework's `QueueLabels` will keep them the other way, outermost first (Step 8).

These mistakes have a cost. A call the specification forbids is one no driver promises to survive, even one only
recorded. Two accounts of that, neither rerun here and neither with a kept output. On the learner's AMD Radeon RX 9070
XT (reported 9 November; the layer installed on that machine, its version not recorded, and a messenger that
returned `VK_FALSE`, so the call went on to the driver) the
course's test that repeats cases 4 and 5 crashed the whole test run right after the layer reported the dispatch with
no pipeline, before any submit. And when this program first submitted one signalled fence twice (7 November, layer
1.3.275 and an earlier lavapipe, the same `VK_FALSE` messenger), the program ended at the second submit. The lavapipe
here now, Vulkan 1.4.318, took both and went on: case 13, below. A driver may take such a call, or may end the
program. So the tests stop their mistakes in the layer: those that get their GPU from the tests' own
`frg/tests/GpuDevice.hpp` do, and this lesson's two use a messenger of their own. (A few tests make their own
instance and stop nothing, Lesson 10's among them.) A
messenger that returns `VK_TRUE` for a report makes the layer, version 1.4.357, skip the call: a submit returns
`VK_ERROR_VALIDATION_FAILED_EXT` (case 11, three submits of one signalled fence, all stopped, and the program went
on), and a recorded command is left out (case 12: the fill at offset 2 wrote its bytes with `VK_FALSE`, none with
`VK_TRUE`). The report itself comes first, labels and all (this lesson's label test reads "submit 7" from a report
its own messenger stopped: Step 7); case 13 is the same submit given to the driver:

@terminal renders/make.out 79-139

What `VK_TRUE` does is up to the layer: "The callback returns a VkBool32, which is interpreted in a layer-specified
manner. The application should always return VK_FALSE. The VK_TRUE value is reserved for use in layer development."
So an application keeps `VK_FALSE`; a test that makes mistakes on purpose is the place to stop them. Another layer
version may do otherwise, so the test checks the submits (both must return `VK_ERROR_VALIDATION_FAILED_EXT`).

Then a label ended that was never begun, and one begun and never ended, each recorded and then submitted:

@terminal renders/make.out 46-59

The layer, version 1.4.357, reports the end with none open (01912), with the command buffer as its object, but only
when the command buffer is submitted, not while it is recorded. The label left open is not reported at all, recorded
or submitted.

That program's messenger hears errors only, so a warning would not show there. A second program,
`renders/probe108.cpp`, hears every severity and every type of message, with the same layer (its first line) and a
messenger that returns `VK_FALSE`; it prints the first 160 characters of each message. Its case (a) is the end with
none open, (b) the label left open, (b2) an end in a new command buffer after (b), and (c) a region begun in one
command buffer and ended in the next, each submitted:

@terminal renders/probe108.out 1-8

Only (a) gets a line: the error 01912, at the submit. Nothing is said at any severity about the label left open, and
nothing about the ends of (b2) and (c), which close a region begun in an earlier command buffer.

The specification allows a region to begin in one command buffer and end in another, but "When viewed from the linear
series of submissions to a single queue, the calls to vkCmdBeginDebugUtilsLabelEXT and vkCmdEndDebugUtilsLabelEXT must
be matched and balanced", and an end needs "an outstanding vkCmdBeginDebugUtilsLabelEXT command prior to the
vkCmdEndDebugUtilsLabelEXT on the queue" (01912). So the layer checks each end against what is open on the queue, and
not a region left open; and it checks only where it is loaded, which is when the framework validates. The framework
follows a queue's labels itself, with the layer or without it, which also tells it what was open when something went
wrong.

## Step 4 · Measured: device faults, and the device lost {background}

@terminal renders/make.out 60-61

The course's GPU does not offer `VK_EXT_device_fault`, and it was not made to lose the device for this course: a
device lost cannot be measured here on purpose and safely. So the fault's report is checked against made-up values,
from the specification's rules: an address comes with a precision, a power of two, and the address lies between
`reportedAddress & ~(addressPrecision - 1)` and `reportedAddress | (addressPrecision - 1)`.

Vulkan's headers at 1.4.357 also have a newer extension, `VK_KHR_device_fault`, with a features structure and a
query of its own. The address and vendor structures of `VK_EXT_device_fault` are now second names for that
extension's: `VkDeviceFaultAddressInfoEXT` is `VkDeviceFaultAddressInfoKHR`, and `VkDeviceFaultVendorInfoEXT` is
`VkDeviceFaultVendorInfoKHR`. That is why the test runner in Step 6 prints `...KHR` where this page's signatures say
`...EXT`: they are the same types. The framework looks for `VK_EXT_device_fault` only, so a device that offers only
the KHR extension reads as having none. The course's GPU offers neither (`renders/fault-extensions.out`).

@figure fault

## Step 5 · What the framework decides {background}

Two last measurements, for loading the commands: a name given with `VK_OBJECT_TYPE_UNKNOWN` in place of its type, and
where the six commands the framework uses for names and labels are found:

@terminal renders/make.out 62-78

The layer, version 1.4.357, reports a name given without its type under 02587, the rule it breaks, and under 02590
too, whose own words begin "If objectType is not VK_OBJECT_TYPE_UNKNOWN" and so do not cover this name (the layer's
02590 message is about the handle: `renders/probe108.out`, case (d)). The call still returns `VK_SUCCESS` here, where
the messenger returns `VK_FALSE`. Under the tests' messenger, which returns `VK_TRUE`, the layer
stops the call instead, and it returns `VK_ERROR_VALIDATION_FAILED_EXT` (Step 7 shows that run). An instance made without `VK_EXT_debug_utils` gives none of the six commands, with the layer or without
it; made with it, all six, with the layer or without it. And `vkGetDeviceProcAddr` finds the naming command too:
Lesson 15's `SetObjectName` looks it up that way.

- **Names and labels, loaded from the instance**: `VK_EXT_debug_utils` is an instance extension, which the course's
  instances have whenever validation is on (Lesson 10). Loaded once, all six commands; without them, `Load` says so.
  Without validation the framework does not ask for the extension, so there are no labels: a release build that wants them
  in its crash reports has to ask for it itself, with `InstanceBuilder::AddOptionalExtension`, which the loader allows
  without the layer (case 10, its fourth line).
- **A queue's labels, followed in submission order**: what is open, an end with none open reported with 01912, and the
  open regions as one line, "frame > lighting", for a report: the regions the framework last saw submitted, not a reading of
  where the GPU was.
- **The device lost, recognised by one value**, so that no other error is mistaken for it.
- **A fault described**: each address's kind and range, and which named buffer it falls in.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Debug/Diagnostics.cpp` (new) | names and labels; a queue's labels; a device fault | 7 to 9 |

The file's functions go in the module's namespace, `FRG::Debug`, which `Diagnostics.hpp` declares them in. The file
starts with the module's `Pch.hpp`, then `Debug/Diagnostics.hpp`, and has one `using` line, for `FRG::Core`: `Load`
returns Lesson 10's `Result`, and its refusal is an `Error` with an `ErrorCode`.

`Diagnostics.hpp` is given, with `DebugUtils`, `LabelEvent`, `QueueLabels`, `DeviceFaultSupport`, `AddressRange` and
`KnownRegion`. Run `TestEngine.bat 108` (Linux: `./TestEngine.sh 108`) before writing anything. All 8 tests wait:

@terminal sim/step-0.txt 3-22

# Part 3 · Build it

## Step 7 · Names and labels {quick} `static Core::Result<DebugUtils> Load(VkInstance instance);   VkResult Name(VkDevice device, VkObjectType type, uint64_t handle, const char* name) const;   void Begin(VkCommandBuffer cmd, const char* name, std::array<float, 4> colour = {}) const;   void End(VkCommandBuffer cmd) const;   void Insert(VkCommandBuffer cmd, const char* name) const;   void BeginQueue(VkQueue queue, const char* name) const;   void EndQueue(VkQueue queue) const;`

@job
`DebugUtils` holds six commands of `VK_EXT_debug_utils`: the one that names objects and five of its six label
commands (Step 1; the queue's point label, `vkQueueInsertDebugUtilsLabelEXT`, is left out). `Load` finds all
six on an instance, or says the instance has none. `Name` gives one object a name, and returns what Vulkan answered.
`Begin` and `End` mark a region of a command buffer, `Insert` a single point in one, and `BeginQueue` and `EndQueue` a
region of a queue's submissions. They go in the new file `frg/src/Debug/Diagnostics.cpp`.

@idea
1. **Six commands, asked of the instance.** The loader exports Vulkan's core commands as functions you can call by
   name, and of the extensions' commands only those for surfaces, swapchains and displays; none of
   `VK_EXT_debug_utils` (`renders/loader-exports.out`: the Linux loader here, 1.4.357; Windows' was not looked at).
   So you ask the instance for each one with
   `vkGetInstanceProcAddr`, which gives a pointer to it, or null when the instance does not have it. Step 5 measured
   the answers: an instance made with the extension gives all six, one made without it gives none, with the layer or
   without it.
2. **All six, or no `DebugUtils` at all.** A `DebugUtils` holding a null pointer would crash at its first call, far
   from the cause. So `Load` looks at all six before it hands anything back, and when one is missing it returns an
   `Error` instead: Lesson 10's `Result` holds either the value or that error, with its `ErrorCode`. This is all the
   thinking of the step: `Name`, `Begin`, `Insert` and `BeginQueue` each fill one small structure and call through,
   and `End` and `EndQueue` only call through.
3. **A name: the type, the handle, the name.** `Name` puts the three in a `VkDebugUtilsObjectNameInfoEXT` and calls
   the naming command. The handle arrives as a `uint64_t`, which every Vulkan handle fits in: on a 64-bit build every
   handle is a pointer, and on a 32-bit one a buffer's and the other non-dispatchable handles are 64-bit numbers
   already. The caller turns its handle into one with a cast, and the type says what it was. The type must be the
   real one: Step 5 measured the layer reporting a name given as `VK_OBJECT_TYPE_UNKNOWN`.
4. **The answer goes back to the caller.** A name is a help, not a requirement: the caller may ignore a failure, but
   should be able to see one, so `Name` returns what the call returned. Lesson 15's `Device::SetObjectName`
   ([its Step 11](lesson:15#step-11)) returns nothing, for a different caller: a buffer being made, which must not fail
   over its name.
5. **A label: a name, and a colour if you like.** `Begin` and `Insert` fill a `VkDebugUtilsLabelEXT` with the name;
   `Begin` copies the four numbers of the colour in too. The specification says "If all elements in color are 0.0, then
   it is ignored", which is why the colour defaults to all 0: no colour. `BeginQueue` gives the same kind of
   label to a queue.
6. **An end names nothing.** `End` and `EndQueue` close the innermost open region; Vulkan keeps the nesting, so they
   pass only the command buffer or the queue. The figure is what the labels are for: regions over a queue's
   submissions.

@figure labels

@plan
1. In the new file `Diagnostics.cpp`, in `DebugUtils::Load`: make a `DebugUtils`. Ask `vkGetInstanceProcAddr`, with
   the instance you were given, for each of the six commands by its name: `vkSetDebugUtilsObjectNameEXT`,
   `vkCmdBeginDebugUtilsLabelEXT`, `vkCmdEndDebugUtilsLabelEXT`, `vkCmdInsertDebugUtilsLabelEXT`,
   `vkQueueBeginDebugUtilsLabelEXT` and `vkQueueEndDebugUtilsLabelEXT`. Turn each answer into that command's own
   pointer type and keep it in the matching private member.
2. If any of the six is null, return an error with `ErrorCode::FeatureUnsupported` and the detail
   `"the instance was made without VK_EXT_debug_utils"`. Otherwise return the `DebugUtils`.
3. `Name`: fill a `VkDebugUtilsObjectNameInfoEXT` with its structure type and the caller's type, handle and name. Call
   the naming member with the device and that structure, and return what it returned.
4. `Begin`: fill a `VkDebugUtilsLabelEXT` with its structure type and the name, copy the colour's four numbers into
   its colour, and call the begin member with the command buffer and the label.
5. `Insert`: the same label with no colour, given to the insert member with the command buffer. `BeginQueue`: the same
   label, given to the queue-begin member with the queue.
6. `End`: call the end member with the command buffer. `EndQueue`: call the queue-end member with the queue.

@rules
each of the six commands is asked of the instance `Load` is given, with `vkGetInstanceProcAddr`, by its own name | the header: "VK_EXT_debug_utils's naming and labelling commands, from the instance". Step 5 measured `vkGetInstanceProcAddr` finding all six on an instance made with the extension. One command asked for by a wrong name is caught (`renders/mutations.out`, "7 load: the insert command asked by a wrong name").
any of the six null: `FeatureUnsupported` | the header: `Load` returns "FeatureUnsupported when instance was made without VK_EXT_debug_utils"; a `DebugUtils` with a null pointer would crash at its first call. The load test makes an instance without validation, which has no `VK_EXT_debug_utils`, and expects that code; it reads the code, not the words. No check at all is caught ("7 load: no check").
`Name` gives Vulkan the object's type, its handle and the name, through `vkSetDebugUtilsObjectNameEXT` | the header: the name is one "which the layer's reports then list among their objects". The name is what turns a handle in the layer's report into a buffer of yours (Step 2). The naming test names a buffer "lesson 108 particles", makes a mistake with it, and looks for that name among the report's objects. A `Name` that calls nothing is caught ("7 name: never given").
the type is the caller's, never `VK_OBJECT_TYPE_UNKNOWN` | the specification, VUID-vkSetDebugUtilsObjectNameEXT-pNameInfo-02587: the type "must not be VK_OBJECT_TYPE_UNKNOWN"; Step 5 measured the layer reporting it (02587, 02590). The naming test watches the layer while it names the buffer, and fails on any report. Caught ("7 name: the type ignored"): in that run's own output (`renders/mutation-7-type-ignored.out`) the layer reported 02587, `Name` returned `VK_ERROR_VALIDATION_FAILED_EXT`, and the report's objects had no name.
`Name` returns what `vkSetDebugUtilsObjectNameEXT` returned | the job: the caller may ignore a failed name, but should be able to see it. A failure is real: under the tests' messenger, which returns `VK_TRUE`, the layer stopped a name given as `VK_OBJECT_TYPE_UNKNOWN` and the call returned `VK_ERROR_VALIDATION_FAILED_EXT` (the output of "7 name: the type ignored"). But every test names its objects right, and then the call returns `VK_SUCCESS`, so a `Name` that always returns `VK_SUCCESS` passes every test ("7 name: result dropped (passes)"): checked only by reading it.
`Begin` records a region with the name and all four numbers of the colour; `Insert` records a point label with the name | Step 3: the layer lists a command buffer's labels, the colour and the point label too, in a report about that command buffer. The label test begins "frame" in (1, 0.5, 0, 1), begins "upload", inserts "here", makes a mistake, and expects all three names in the report, and "frame"'s colour exactly. The colour left out is caught ("7 begin: colour ignored"), and so is an `Insert` that calls nothing ("7 insert: never called").
`BeginQueue` begins a region of the queue with the name; `End` and `EndQueue` end the innermost open region | the header: `End` "Records the end of the innermost open region", and `BeginQueue` and `EndQueue` are "The same for a queue". The label test expects "submit 7" as the queue's only label in a report while it is open, and no queue label in one made after `EndQueue`; a `BeginQueue` or an `EndQueue` that calls nothing is caught ("7 queue: begin never called", "7 queue: end never called"). An `End` that calls nothing passes every test ("7 end: never called (passes)"): the label test reads the labels of a report made before its ends, and the layer reported no label left open (Step 3). That one is checked only by reading it.

@checks Two of these tests make mistakes on purpose to read the layer's reports, and stop each mistake in the layer with a messenger of their own that returns `VK_TRUE` (Step 3), so no driver is given it. Without the validation layer they are skipped, and say so; all three need a GPU. The label test also checks that the layer stopped both submits (each returns `VK_ERROR_VALIDATION_FAILED_EXT`): that is the layer's behaviour with the test's messenger, measured on layer 1.4.357 (Step 3). If only those two checks fail, the cause is the layer, not this step's code.

@hint
`vkGetInstanceProcAddr` returns a `PFN_vkVoidFunction`; turn it into the command's own type, such as
`PFN_vkCmdBeginDebugUtilsLabelEXT`, with `reinterpret_cast`, and keep it in the matching private member. A label is a
`VkDebugUtilsLabelEXT` (`sType`, `pLabelName`, `color`). Its `color` is a `float[4]`, which cannot be assigned from a
`std::array`: copy it with `std::memcpy`, `sizeof label.color` bytes.

@pseudo
Load(instance):
    for each of the six names:
        the matching member = vkGetInstanceProcAddr(instance, name),
                              cast to its PFN_ type
    if any of the six is null:
        return Error(FeatureUnsupported,
                     "the instance was made without VK_EXT_debug_utils")
    return the DebugUtils

Name(device, type, handle, name):
    info = { sType, objectType = type, objectHandle = handle,
             pObjectName = name }
    return name_(device, &info)

Begin(cmd, name, colour):
    label = { sType, pLabelName = name };  copy colour into label.color
    begin_(cmd, &label)
End(cmd):        end_(cmd)
Insert(cmd, name):
    label = { sType, pLabelName = name };  insert_(cmd, &label)
BeginQueue(queue, name):
    label = { sType, pLabelName = name };  queueBegin_(queue, &label)
EndQueue(queue): queueEnd_(queue)

@mine

@seen

## Step 8 · A queue's labels {think} `std::vector<std::string> Submit(std::span<const LabelEvent> events);   std::string Where() const;   bool IsDeviceLost(VkResult result) noexcept;`

@job
A `QueueLabels` follows one queue's labels in submission order. `Submit` is given the label commands of one command
buffer as it is submitted, each a begin with a name or an end, and returns one problem for each end with nothing open
on the queue. `Where` says where the queue is: the open regions as one line, "frame > lighting", for a log or a crash
report. `IsDeviceLost` says whether a result means the device is lost.

@idea
1. **The open labels are a stack.** Labels nest: a begin opens a region inside whatever is open, and an end closes
   the innermost one. So a begin pushes its name, and an end pops the name pushed last.
2. **The stack is the queue's.** The specification balances begins and ends "from the linear series of submissions
   to a single queue": a region may begin in one command buffer and end in the next (Step 3). So the stack is a member
   of the `QueueLabels`, `open_`, and outlives each `Submit`: each submission starts where the last one left it.
3. **An end with nothing open: reported, then skipped.** VUID 01912 needs an open region before every end. The layer
   reported such an end only at the submit, and a label left open not at all (Step 3), and it is there only when the
   framework validates. So `Submit` adds a problem naming the VUID, and goes on with the next event. The end is not kept as a debt that would cancel a later begin, and the rest of the
   command buffer still counts.
4. **The problems go back to the caller.** `Submit` returns them, an empty list for a balanced submission, and so for
   one that leaves a region open for the next command buffer to end; the caller decides whether to log them or stop.
5. **Where: the stack read from the bottom.** `Where` joins the open names outermost first, "frame > lighting", which
   reads from the frame inward; nothing open gives an empty text. The layer lists them the other way, innermost first
   (Step 3). It is where the queue had been told to be after the last command buffer `Submit` saw, not where the GPU
   was: with frames in flight, the GPU may still be on an earlier submission when the device is lost. Where the GPU
   itself was needs a marker the GPU writes (the extensions `VK_AMD_buffer_marker` and
   `VK_NV_device_diagnostic_checkpoints` are for that), which this lesson does not build, and no device was lost here
   to compare (Step 4).
6. **The device lost is one value.** `IsDeviceLost` is a single comparison with `VK_ERROR_DEVICE_LOST`. An
   out-of-memory or a timeout leaves the device working; treating either as lost would throw a working device away.

The figure is that queue, and what `QueueLabels` makes of it.

@figure queue

@plan
1. In `QueueLabels::Submit`: start an empty list of problems.
2. Go through the events in order. For a begin, add its name to the end of `open_` and go on to the next event.
3. For an end while `open_` is empty, add the problem
   `"a label ended with none open on the queue (VUID-vkCmdEndDebugUtilsLabelEXT-commandBuffer-01912)"` and go on to the
   next event.
4. For any other end, remove the last name of `open_`.
5. After the last event, return the problems.
6. `QueueLabels::Where`: join the names of `open_`, first to last, with `" > "` between each two; with none open, return
   an empty text.
7. `IsDeviceLost`: return whether the result is `VK_ERROR_DEVICE_LOST`.

@rules
one stack for the queue, kept from one `Submit` to the next | the specification: "When viewed from the linear series of submissions to a single queue", begins and ends "must be matched and balanced"; the header: "A queue's labels, followed in submission order". The test begins "frame" and "shadows" in one command buffer, and in the next ends one and begins "lighting", and expects "frame > lighting". A stack cleared at each `Submit` is caught (`renders/mutations.out`, "8 labels: a stack per command buffer").
a begin pushes its name; an end pops the innermost, the last one pushed | labels nest (Step 1): an end closes "the innermost open region", in the words of the header's `DebugUtils::End`. Ending the outermost instead would leave "shadows" open; caught ("8 labels: the outermost ended").
an end with nothing open adds one problem naming VUID-vkCmdEndDebugUtilsLabelEXT-commandBuffer-01912, and changes nothing | the header: "a problem for each end with nothing open on the queue (VUID-vkCmdEndDebugUtilsLabelEXT-commandBuffer-01912); the end is then ignored". 01912: an end needs "an outstanding vkCmdBeginDebugUtilsLabelEXT command prior to the vkCmdEndDebugUtilsLabelEXT on the queue". The test ends one more than it began and expects exactly one problem, holding "01912", and nothing open. No problem added is caught ("8 labels: an end with none open not reported").
the events after such an end still count | the header: the end "is then ignored", it does not end the reading. The test submits an end with none open, then a begin of "post", and expects one problem and "post" open. Stopping at the problem is caught ("8 labels: break after an unmatched end").
`Submit` returns those problems and no others: a submission that leaves a region open gives an empty list | the header's @return: "a problem for each end with nothing open"; a region may end in a later command buffer (the specification, above). The test expects an empty list from each of its first three submissions, none of which has an end with nothing open; the first leaves "frame" and "shadows" open. A region left open reported as a problem is caught ("8 submit: a region left open reported").
`Where` joins the open names, outermost first, with " > ", and is empty when nothing is open | the header: "the open regions joined by " > ", "" when none", and `Open()` gives "The regions open now, outermost first". The test expects "frame > shadows", then "frame > lighting", then "" once all are ended. Innermost first is caught ("8 where: innermost first").
`IsDeviceLost` is true for `VK_ERROR_DEVICE_LOST` and nothing else | the header: "VK_ERROR_DEVICE_LOST, and nothing else". The test expects false for `VK_SUCCESS`, `VK_TIMEOUT`, `VK_ERROR_OUT_OF_DEVICE_MEMORY` and `VK_ERROR_UNKNOWN`. Any error taken for it is caught ("8 lost: any error").

@checks

@hint
`open_`, the header's `std::vector<std::string>`, is the stack: `push_back` and `pop_back`, and `empty()` before any
pop. Each `LabelEvent` has `begin` and `name`. `Open()` is given in the header and returns `open_`; the test reads it
too.

@pseudo
Submit(events):
    problems = []
    for each event e, in order:
        if e.begin: push e.name on open_; go on to the next
        if open_ is empty:
            add "a label ended with none open on the queue
                 (VUID-vkCmdEndDebugUtilsLabelEXT-commandBuffer-01912)"
            go on to the next
        pop the last name off open_
    return problems

Where():
    the names of open_, first to last, joined by " > " ("" if none)

IsDeviceLost(result): result == VK_ERROR_DEVICE_LOST

@mine

@seen

## Step 9 · A device fault {think} `DeviceFaultSupport QueryDeviceFault(VkPhysicalDevice physical);   AddressRange FaultAddressRange(VkDeviceAddress reported, VkDeviceSize precision) noexcept;   std::vector<std::string> DescribeFault(std::string_view description, std::span<const VkDeviceFaultAddressInfoEXT> addresses, std::span<const VkDeviceFaultVendorInfoEXT> vendor, std::span<const KnownRegion> regions);`

@job
`QueryDeviceFault` reports whether a physical device has `VK_EXT_device_fault`, and, only then, its two features.
`FaultAddressRange` turns a fault's reported address and its precision into the range of addresses it may stand for,
both ends included. `DescribeFault` turns a fault into lines a person can read: the fault's description; each address
with its kind, its range and the known buffers the range overlaps; then each vendor fault. None can fail.

@idea
1. **The extension first, then its features.** `VkPhysicalDeviceFaultFeaturesEXT` is a structure only a device with
   `VK_EXT_device_fault` knows, so `QueryDeviceFault` looks for the extension by name first, and puts the structure
   into `vkGetPhysicalDeviceFeatures2` only when it is there. This is Lesson 104's `QueryConservative`
   ([its Step 6](lesson:104#step-6), which gives a `ConservativeSupport`, every field false or 0 without the extension)
   again, with features where that had properties. Without the extension, `DeviceFaultSupport`'s defaults already say
   "none of it": on the course's GPU that is the whole answer (Step 4).
2. **An address stands for a block.** The specification gives each address with a precision, a power of two: the
   fault is somewhere in the aligned block of that size that holds the address. The address with its low bits cleared is the
   block's first byte; with them set, its last (Step 4's figure). The reported address itself is only a hint inside
   it.
3. **A precision of 0 is taken as 1.** 0 is no power of two, and "the precision minus 1" would then wrap round to a
   number with every bit set: every address would be the fault's. Taken as 1, the block is the address alone.
4. **The description, then one line per address.** The first line says what the device said, after "device fault: ".
   Each address then gets its type's name, the enumerator's own (one case for each of the seven types; a value outside
   the seven gets a text that says the framework does not know it), its range in hexadecimal, and the known regions
   the range falls in.
5. **In a buffer when the two overlap.** A buffer is "in" the fault when it overlaps the block, not only when it holds
   the reported address: the fault may be anywhere in the block. Two ranges overlap when each one's first byte is at
   or before the other's last byte.
6. **The last byte, never the end.** A region's end, its address plus its size, can wrap round to 0 for a region at
   the top of the address space; its last byte, the address plus one less than the size, cannot. A region of size 0
   holds no byte, and one less than 0 would wrap to the largest number: it is left out before the comparison.
7. **Then the vendor's own faults.** Each one's description, code and data, the numbers in hexadecimal like the
   addresses. Nothing here can fail: there are always lines to give back.

The figure is one fault's range, and the buffer it falls in.

@figure fault

@plan
1. In `QueryDeviceFault`: start with a `DeviceFaultSupport`, all false. List the device's extensions with
   `vkEnumerateDeviceExtensionProperties` (once for the count, once for the list), and set its extension flag when
   `VK_EXT_DEVICE_FAULT_EXTENSION_NAME` is among them.
2. Without the extension, return the support as it is.
3. With it, chain a `VkPhysicalDeviceFaultFeaturesEXT` into a `VkPhysicalDeviceFeatures2` and call
   `vkGetPhysicalDeviceFeatures2`. Set each of the two feature flags to whether the device's field is `VK_TRUE`, and
   return the support.
4. In `FaultAddressRange`: take the precision, or `1u` when it is `0u`. Return as the lower end the reported address
   with the bits below the precision cleared, and as the upper end the same address with those bits set.
5. In `DescribeFault`: start the lines with `"device fault: "` followed by the description.
6. For each address, in order: get its range from `FaultAddressRange`, and start a line with the type's name, a space,
   the lower end in hexadecimal, `" to "`, and the upper end in hexadecimal. The type's name is the enumerator's own
   name as text, for each of the seven types; for any other value, `"an address type this framework does not know"`.
7. Go through the regions in order, and keep each one whose size is above `0u`, whose first byte is at most the range's
   upper end, and whose last byte is at least the range's lower end. If any were kept, add `", in "` and their names,
   each in single quotes, joined by a comma and a space; if none, add `", in no known buffer"`. Add the line.
8. For each vendor fault, add a line: `"vendor fault: "`, its description, `", code "`, its code in hexadecimal,
   `", data "`, its data in hexadecimal. Return the lines.

@rules
`extension` is true exactly when `VK_EXT_device_fault` is in the device's list; only then does a `VkPhysicalDeviceFaultFeaturesEXT` go into `vkGetPhysicalDeviceFeatures2`, and the two features are `true` exactly when the device's are `VK_TRUE` | the header: "the features are asked for only when it has the extension"; Lesson 104, Step 6: a structure only for an extension the device has. The test lists the extensions itself, compares, watches the layer, and without the extension expects both features false. The course's GPU does not have it (Step 4), so the extension never found, and the features asked for without it, pass every test here (`renders/mutations.out`, "9 support: extension never found (passes)", "9 support: features without the extension (passes)"): checked only by reading it.
a precision of 0 is taken as 1 | the header: "A precision of 0, which is no power of two, is taken as 1". The test expects 0x10234 with precision 0 to be exactly 0x10234 to 0x10234. A precision of 0 kept is caught ("9 range: precision 0 kept").
the range is `reported & ~(p - 1)` to the reported address with `p - 1` or-ed in (a bitwise OR): its low bits cleared, then set | the specification's formulas, which the header quotes; "It is valid for the reportedAddress to contain a more precise address than indicated by addressPrecision", and it is then "an additional hint". The test expects 0x10234 with 0x100 to be 0x10200 to 0x102ff, with 1 to be itself, and 0xfffffffffffffff0 with 0x1000 to be 0xfffffffffffff000 to 0xffffffffffffffff. An upper end made by adding the precision, and the reported address kept as the lower end, are caught ("9 range: upper by adding", "9 range: reported as lower").
the first line is "device fault: " and the description | the test expects "device fault: a page fault" as the first line. The description alone is caught ("9 describe: the first line without its prefix").
then one line for each address, in order: its type's name, a space, the range as "0xLOWER to 0xUPPER", then ", in " and the names of the regions it overlaps, each in single quotes, in the order of `regions`, joined by a comma and a space; or ", in no known buffer" when it overlaps none | names are what turn an address into a buffer the reader knows (Step 2). The test compares the lines whole: "VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT 0x20010 to 0x2001f, in 'particles'", "VK_DEVICE_FAULT_ADDRESS_TYPE_WRITE_INVALID_EXT 0x90000 to 0x900ff, in no known buffer", and "..., in 'particles', 'sparks'" when two regions overlap. Only the first region named is caught ("9 describe: only the first region named").
the numbers are hexadecimal, lower case, with no leading zeros, after "0x" | the test compares the lines whole: "0x2001f", not "0x2001F" or "0x131103". Decimal digits after the "0x" are caught ("9 describe: hexadecimal in decimal").
the type's name is the enumerator's own, for each of the seven | the header: "its type's name (VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT and the rest)". The test gives each of the seven types and expects its full name, `VK_DEVICE_FAULT_ADDRESS_TYPE_NONE_EXT` to `VK_DEVICE_FAULT_ADDRESS_TYPE_INSTRUCTION_POINTER_FAULT_EXT`; one type given another's name is caught ("9 describe: execute named as read").
a region overlaps the range when its first byte is at most the range's upper end and its last byte is at least the lower end | the header: the regions "the range overlaps"; the whole range is the fault's, not the reported address. The test has a region whose last byte is 0x20010, the range's first, and one that starts at 0x20018, inside the range but past the reported address, and expects both named. Regions found by the reported address alone are caught ("9 describe: regions by the reported address only"), and so is a last byte compared with `<` ("9 describe: last byte past the end").
the region's last byte is its address plus one less than its size; its address plus its size is never compared | the address plus the size can wrap at the top of the address space. The test has a region filling the last page, 0xfffffffffffff000 with 0x1000 bytes, and expects it named for a fault there. The end compared instead is caught ("9 describe: end by address + size (wraps)").
a region of size 0 overlaps nothing | it holds no byte, and one less than 0 would wrap to the largest number. The test puts an empty region inside the range and expects it left out. Caught ("9 describe: size 0 not excluded").
then one line for each vendor fault: "vendor fault: DESCRIPTION, code 0xCODE, data 0xDATA" | the header: "then each vendor fault's description, code and data". The test expects "vendor fault: shader core 3, code 0x2a, data 0x7", after every address line. Vendor faults left out are caught ("9 describe: vendor faults dropped").

@checks

@hint
`QueryDeviceFault` is Lesson 104's `QueryConservative` with `VK_EXT_DEVICE_FAULT_EXTENSION_NAME`,
`VkPhysicalDeviceFaultFeaturesEXT` and `vkGetPhysicalDeviceFeatures2`. `std::snprintf` with `"0x%llx"` writes the
hexadecimal; cast the number to `unsigned long long` first, which is what `%llx` reads. A small helper for that, and a
`switch` over the seven types, fit in an unnamed namespace. `VkDeviceFaultVendorInfoEXT::description` is a `char`
array: `std::string(v.description)` reads it up to its zero.

@pseudo
QueryDeviceFault(physical):
    support = {}                          (all false)
    support.extension = VK_EXT_device_fault is among the extensions
    if not: return support
    fault = { sType of VkPhysicalDeviceFaultFeaturesEXT }
    vkGetPhysicalDeviceFeatures2(physical, { sType, pNext = &fault })
    support.deviceFault = fault.deviceFault == VK_TRUE
    support.deviceFaultVendorBinary = (the same for the vendor binary)
    return support

FaultAddressRange(reported, precision):
    p = 1 if precision is 0, else precision
    return { reported & ~(p - 1), reported | (p - 1) }

DescribeFault(description, addresses, vendor, regions):
    lines = [ "device fault: " + description ]
    for each address a:
        r = FaultAddressRange(a.reportedAddress, a.addressPrecision)
        line = TypeName(a.addressType) + " " + Hex(r.lower)
               + " to " + Hex(r.upper)
        names = each region k, in order, with k.size > 0 and
                r.lower <= k.address + (k.size - 1) and
                k.address <= r.upper, as 'k.name', joined by ", "
        line += ", in " + names, or ", in no known buffer" if none
        add line
    for each vendor fault v:
        add "vendor fault: " + v.description + ", code "
            + Hex(v.vendorFaultCode) + ", data " + Hex(v.vendorFaultData)
    return lines

@mine

@seen

# Run the tests

## Step 10 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 108)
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
layer. No test reads a real device fault: the course's GPU has none to give, and no device was lost for this course.

Of 31 small changes to the reference framework's code for this lesson, 27 were caught by these tests
(`renders/mutations.py`, `renders/mutations.out`). Two of the four missed cannot be seen here: `VK_EXT_device_fault` never
found, and its features read without it, both leave the support reading false on a GPU without the extension. The
other two could be seen, and are only not tested: `Name` returning `VK_SUCCESS` whatever the call returned, because
every test names its objects right (Step 7); and an `End` that records nothing, because the label test reads its
report before the ends, and the layer reports no label left open (Step 3).

**What the tests do not pin**: where the GPU was when a device is lost (Step 8: no device was lost here), a real
device fault's report (Step 4), and the order the layer lists labels in, which the test does not read, since another
layer version may list them otherwise. Nor the text for an address type outside the seven (Step 9), which no test
gives.

@box At work
Crash reports from players' machines are often all there is of a device lost: the regions open when it happened, the
fault's addresses, and the names of the buffers they fall in. Engines write labels around every pass for this, and
tools that capture GPU crashes can show the same labels and names. The framework asks for `VK_EXT_debug_utils` only
when it validates (Step 5), so its release builds have no labels to report: a game that wants them adds the extension
itself.
@end

# Where this shows up next

- [Lesson 109](lesson:109) is the validation layer's other tools. No later lesson builds on `Diagnostics.hpp` yet.
