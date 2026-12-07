kind: debug
title: All the fog is in the bottom slice
whose: a colleague's code

A colleague's `Volume.hpp` fills a 3D image of fog "a slice at a time, as an array is a layer at a time": `SliceCopies`
gives one copy region for each slice of level 0, each from its own part of a buffer that holds the slices one after
another, with your Lesson 48 `MakeBufferImageCopy`. `main.cpp` makes a fog volume of 4 by 4 texels and 4 slices, one
density a slice (10 at the bottom, then 70, 130 and 190), clears it to 0, fills it with `SliceCopies`' regions, copies
the whole of it back and reads each slice. It passes when every slice holds its own density and the validation layer
reports nothing. It builds on your Lesson 48, so FixIt runs it only once `TestEngine.bat 48` has passed. Fix `Volume.hpp`;
leave `main.cpp` as it is.

@output
The bottom slice holds 190, the top slice's density, and the three above it hold 0: everything landed in one slice,
the last copy over the others. The layer reports six errors, two for each of the regions 1, 2 and 3.

@hint1
Lesson 48, Step 7: how many layers does a 3D image have, and which field of a copy region says where in depth it
starts?

@hint2
`MakeBufferImageCopy(volume, 0u, z, 1u, ...)` asks for layer z, and a 3D image has one layer: its slices are depth, so
a region names a slice with `imageOffset.z`, and its `imageSubresource` is always layer 0, one layer
(VUID-vkCmdCopyBufferToImage-dstImage-07983: "If dstImage is of type VK_IMAGE_TYPE_3D, for each element of pRegions,
imageSubresource.baseArrayLayer must be 0 and imageSubresource.layerCount must be 1"). What the course's GPU did with
layers that do not exist, writing them all to the first slice, is not something to count on: another GPU may do
something else.

@answer
```
        VkBufferImageCopy region = FRG::Resources::MakeBufferImageCopy(volume, 0u, 0u, 1u, z * sliceBytes);   // the image's one layer
        region.imageOffset.z = static_cast<int32_t>(z);                                              // slice z, from its bytes
        region.imageExtent.depth = 1u;                                                               // one slice a region
```

Or no loop at all: one region, `MakeBufferImageCopy(volume, 0u, 0u, 1u)`, copies every slice of the level, from a
buffer holding them one after another, as Lesson 48, Step 7 says.
