kind: debug
title: The screenshot works, and the layer objects
whose: a colleague's code

A colleague's screenshot, `RecordScreenshot` in `Screenshot.hpp`, copies one pixel of the frame's swapchain image into
a buffer: it [[moves]] the image to `TRANSFER_SRC_OPTIMAL`, copies, and adds the barrier that lets the CPU read the
buffer. "No need to move the image back: EndFrame moves it to PRESENT_SRC_KHR next anyway." `main.cpp` runs 6 frames
on your Lesson 36 engine with the validation layer on: each clears the image to orange, and frame 2 takes the
screenshot. It passes when every frame ends, the screenshot holds the orange, and the layer reports nothing. It builds
on your Lesson 36, so FixIt runs it only once `TestEngine 36` has passed. Fix `Screenshot.hpp`; leave `main.cpp` as
it is.

@output
Every frame ends and the screenshot holds the orange, yet the layer reports one error, at a `vkCmdPipelineBarrier2`:
`VUID-VkImageMemoryBarrier2-oldLayout-01197`: the barrier "cannot transition the layout of aspect=1, level=0,
layer=0 from VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL when the previous known layout is
VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL".

@hint1
Lesson 36, Step 17, and the comment on `FrameContext` in `Swapchain.hpp`: from which layout does `EndFrame`'s barrier
move the image, and which layout is it in after the screenshot?

@hint2
`EndFrame` records `TransitionImage(COLOR_ATTACHMENT_OPTIMAL to PRESENT_SRC_KHR)`: a barrier names the layout it
moves from, and "oldLayout must be VK_IMAGE_LAYOUT_UNDEFINED or the current layout of the image subresources
affected by the barrier". After the screenshot the image is
in `TRANSFER_SRC_OPTIMAL`, so that barrier is wrong on frame 2 only, which is why there is one error and not six. The
screenshot holds the orange because it was copied before that barrier, so it cannot show the fault: only the layer
sees this mistake, and the specification promises nothing for a barrier from a
layout the image is not in. `FrameContext`'s comment says it: a frame that moves the image elsewhere moves it back.

@answer
```
    FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    // Back to where BeginFrame left it: EndFrame's barrier moves it from COLOR_ATTACHMENT_OPTIMAL, and only from there.
    FRG::Resources::TransitionImage(cb, frame.colorImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                         VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
```

The image goes back to `COLOR_ATTACHMENT_OPTIMAL` after the copy, where `EndFrame` expects it. The alternative, a
barrier straight from `TRANSFER_SRC_OPTIMAL` to `PRESENT_SRC_KHR`, would leave `EndFrame`'s own barrier wrong all the
same: the engine's contract is that the frame hands the image back in the layout `BeginFrame` gave it.
