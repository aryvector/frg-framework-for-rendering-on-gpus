kind: debug
title: Every thumbnail is right, and the validation layer still complains
whose: a colleague's code

A colleague's thumbnail bake, in `ThumbnailBake.hpp`, uploads a texture's pixels into an image and copies them back out
for the asset browser. "The thumbnails come out right on every machine, so the barriers must be right." Their
`ChangeLayout` gives every barrier the layouts and nothing else in its source half. `main.cpp` bakes one 64 by 64
texture on your Lesson 26 engine with synchronization validation on, and passes only when every pixel comes back and
the layer reports nothing. It prints your engine's log without the time and the file and line of each record, so your
run reads like the one below. It builds on your Lesson 26, so FixIt runs it only once `TestEngine.bat 26` has passed.
Fix `ThumbnailBake.hpp`; leave `main.cpp` as it is.

@output
Every one of the 4096 pixels comes back as uploaded, and the validation layer reports one error during the bake: a
write after write at the second barrier, between the copy into the image and the layout change.

@hint1
Lesson 26, Step 2: three barriers between a copy in and a copy out, all of which gave back every texel. Which of them
did synchronization validation call a hazard, and what did their source halves say?

@hint2
A layout change is itself a write to the image. With NONE as its source stage and access, the barrier does not wait
for the copy before it, and does not make the copy's writes available, so nothing orders the layout change's write
after the copy's: write after write. The first barrier, out of `UNDEFINED`, is fine with NONE, because nothing came
before it. The source half has to say what the old layout was last used for, which is Lesson 26's table, and your
`TransitionImage` already records it.

@answer
```
inline void ChangeLayout(VkCommandBuffer cb, VkImage image, VkImageLayout from, VkImageLayout to)
{
    FRG::Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, from, to);
}
```

with `#include <Resources/Image.hpp>` at the top. `TransitionImage` (Lesson 26, Step 14) takes both halves from
`ComputeBarrierMasks` (Step 13): out of `TRANSFER_DST_OPTIMAL`, the source half is the TRANSFER stage and its
TRANSFER_WRITE, so the copy finishes and its writes are made available before the layout changes; into
`TRANSFER_SRC_OPTIMAL`, the destination half is the TRANSFER stage and TRANSFER_READ, so the copy out waits. The
colleague's destination half, ALL_COMMANDS with MEMORY_READ and MEMORY_WRITE, was wide enough: a barrier that holds
back too much is slow, not wrong. Theirs waited for too little before it. The thumbnails were right because the course's
GPU happened to finish the copy first; a GPU that overlaps the two may give half a texture, on one machine and not
another.
