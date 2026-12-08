kind: debug
title: The last mip level is garbage
whose: a colleague's code

A colleague's `ChainLayout.hpp` lays out a BC1 texture's mip chain in one buffer, "each level right after the one
before": `Bc1ChainLayout` gives each level's copy region at its offset, and the bytes of the whole chain, at "half a
byte a texel". `main.cpp` fills a BC1 texture of 16 by 16, with its 5 levels, from a texture file whose levels a tool
wrote one after another, 128, 32, 8, 8 and 8 bytes, using those regions. It copies each level back out to where the
file has it, and passes when every level comes back as the file holds it, the chain is the size your Lesson 51
`ImageBytes` says, and the validation layer reports nothing. It builds on your Lesson 51, so FixIt runs it only once
`TestEngine.bat 51` has passed. Fix `ChainLayout.hpp`; leave `main.cpp` as it is.

@output
Levels 0 to 3 come back as the file holds them. Level 4 does not: the file has it at 176 and `Bc1ChainLayout` at 170.
The chain is 170 bytes by the layout and 184 by `ImageBytes`, and the validation layer (1.4.357) reports
VUID-vkCmdCopyBufferToImage-dstImage-07975: "pRegions[4].bufferOffset (170) must be a multiple texel block size (8) for
VK_FORMAT_BC1_RGBA_UNORM_BLOCK."

@hint1
Lesson 51, Step 2: how many bytes is a level of 2 by 2 in BC1? And of 1 by 1?

@hint2
Half a byte a texel is right only for whole blocks. Level 3, 2 by 2, is one block, 8 bytes, not 2; level 4 is 8 bytes,
not 0. Every level after a short one starts too early. Your Lesson 51 `LevelBytes` counts whole blocks.

@answer
```
inline ChainLayout Bc1ChainLayout(const FRG::Resources::ImageDesc& image)
{
    ChainLayout out;
    const FRG::Formats::FormatInfo& format = *FRG::Formats::FindFormat(image.format);
    for (uint32_t level = 0; level < image.mipLevels; ++level)
    {
        out.regions.push_back(FRG::Resources::MakeBufferImageCopy(image, level, 0u, 1u, out.bytes));
        out.bytes += FRG::Formats::LevelBytes(format, FRG::Resources::MipExtent(FRG::Resources::ExtentOf(image), level));   // whole blocks, even for 2 x 2
    }
    return out;
}
```

with `#include <Formats/Compressed.hpp>` at the top. The function then lays out the chain of one layer in any colour
format of the format table, not only BC1. Not of a combined depth-stencil format, whose two aspects are copied apart
(Lesson 49, Step 7), nor of a format the table has not, for which `FindFormat` gives null.
