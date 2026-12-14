kind: debug
title: The empty slots are refused
whose: a colleague's slot table

A colleague's `Slots.hpp` keeps four material slots, each a storage buffer descriptor of one material's 256 bytes, and
leaves a slot empty by giving it no buffer. `main.cpp` makes a device with the `nullDescriptor` feature through your
Lesson 78 `PlanRobustness` and `ApplyRobustness`, fills slots 0 and 2 and leaves 1 and 3 empty, checks the four
descriptors with your `ValidateNullDescriptors`, and runs a shader that reads each slot's first word. It passes when
the slots read 10, 0, 30 and 0, nothing is reported, and the validation layer says nothing. It builds on your Lesson
78, so FixIt runs it only once `TestEngine.bat 78` has passed. Fix `Slots.hpp`; leave `main.cpp` as it is.

@output
Every slot reads what it should, the empty ones 0. And yet both empty slots are reported twice, by your check and by
the layer, with the same VUID. The layer's sentence names both of the rule's conditions whenever either fails: "offset
(0) is not zero and range (256) is not VK_WHOLE_SIZE". Here only the range is wrong; the offset is 0, as it must be.
Each layer line ends in the file and line of the engine that logged it, Lesson 10's messenger. This run used the
validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU) and the course's own reference engine,
`Reference.cpp`. On your machine each line names your own file and line instead.

@hint1
Lesson 78, Step 4: with the feature on, what must the offset and the range of a buffer descriptor with no buffer be?
Then look at what an empty `Slot` holds.

@hint2
A `Slot` starts with a range of 256, a material's size, and an empty slot keeps it. A descriptor with no buffer must
be offset 0 and `VK_WHOLE_SIZE`: there is no buffer for a range to be in. The reads came out right on the course's
GPU, which is no promise for another: the descriptor is invalid.

@answer
```
        if (slots[k].buffer == VK_NULL_HANDLE)
            infos[k] = FRG::Descriptors::NullBufferInfo();   // no buffer: offset 0 and VK_WHOLE_SIZE
        else
            infos[k] = {slots[k].buffer, slots[k].offset, slots[k].range};
```

An empty slot's descriptor is `NullBufferInfo()`, the one form Vulkan allows for a buffer of `VK_NULL_HANDLE`, whatever
the slot held before. Its reads are 0 because the descriptor is null, not because a range was cut short.
