kind: debug
title: The batch loses its instances
whose: a colleague's batch

A colleague's `Batch.hpp` packs indexed draws into the bytes of an indirect buffer, for one
`vkCmdDrawIndexedIndirect`. `main.cpp` packs eight, draw k of 3 (k + 1) indices with first instance k, checks the call
with your Lesson 82 `ValidateIndirectDraw`, and reads each command back from the bytes at the batch's stride, as the
GPU would. It passes when nothing is reported and every command reads back as it was packed. It builds on your Lesson
82, so FixIt runs it only once `TestEngine.bat 82` has passed. Fix `Batch.hpp`; leave `main.cpp` as it is.

@output
Your check reports the stride and the buffer's size. Every command reads back with the right index count and a first
instance that is not its own: 6, 9, 12 and on, then 0 for the last.

@hint1
Lesson 82, Step 1's figure: how many bytes is an indexed command, and how many is the stride the colleague uses?

@hint2
A `VkDrawIndexedIndirectCommand` has five fields, 20 bytes: its fifth, `firstInstance`, comes after `vertexOffset`.
The colleague steps 16 bytes, the size of a `VkDrawIndirectCommand`, and copies only 16 of each command's 20: the
first instance is cut off, and what the GPU reads in its place is the next command's index count. The last command has
no next: its first instance lies past the end of the buffer, and `main.cpp` shows 0 for it.

@answer
```
    b.stride = sizeof(VkDrawIndexedIndirectCommand);   // 20 bytes: an indexed command has a fifth field
```

The stride and the bytes copied both follow from it, and the buffer grows to 160 bytes. The indexed command's size is
what the check needs too, which is why `ValidateIndirectDraw` takes it.
