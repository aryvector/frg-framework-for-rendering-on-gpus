kind: debug
title: Each frame fills, and the layer objects twice
whose: a colleague's code

A colleague's fill pass, `RunFrame` in `FrameFill.hpp`, records a frame's commands, then writes the frame's output
buffer into the set those commands bind, then submits: "The buffer for a frame is only known once the frame's
commands are ready, so the set is written last, just before the submit." Every frame's buffer comes out filled.
`main.cpp` runs two frames on your Lesson 31 engine with the validation layer on, each with a new buffer through the
same set, and passes only when both buffers are filled and the layer reports nothing. It builds on your Lesson 31, so
FixIt runs it only once `TestEngine 31` has passed. Fix `FrameFill.hpp`; leave `main.cpp` as it is.

@output
Both frames' buffers are filled, and the validation layer reports two errors a frame: VUID-vkCmdDispatch-None-08114
while the dispatch is recorded, and VUID-vkQueueSubmit-pCommandBuffers-00070 at the submit.

@hint1
Lesson 31, Step 7: a set and the command buffer that binds it. What happens to a command buffer when a set it binds is
written after it was recorded, and what does a submission of such a command buffer break?

@hint2
At the moment the dispatch is recorded, the set holds nothing yet in the first frame, and the second frame's set still
points at the first frame's buffer, which is gone: the layer reports 08114 for both. Then the write: a set "bound ...
by any command that was recorded to a command buffer which is currently in the recording or executable state" makes
"that command buffer" invalid, and an invalid command buffer may not be submitted (00070). The buffer is known before
anything is recorded: `output` is a parameter.

@answer
```
    // Written first: a set written after a command buffer binds it makes that command buffer invalid (Lesson 31, Step 7).
    FRG::Descriptors::DescriptorWriter writer;
    writer.WriteBuffer(0u, output, 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(device, set);

    VkCommandBufferBeginInfo begin{};
```

The write moves to the top of `RunFrame`, before `vkBeginCommandBuffer`; the rest stays in its order. On the course's
GPU the colleague's buffers were filled even so (measured: validation layer 1.4.357, under FRG's own messenger, which
lets reported calls through). The specification does not promise that: what an invalid command buffer does when
submitted is not defined. A set that must be written after the commands that bind it are recorded needs its bindings
made update-after-bind (Lesson 42), which the rule exempts.
