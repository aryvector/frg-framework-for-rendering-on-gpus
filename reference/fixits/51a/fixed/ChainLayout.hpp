// fixit 51a - the colleague's file. Fix this one.
// "A BC1 texture's mip chain in one buffer, each level right after the one before": the copy region of each level, at
// its offset, and the bytes of the whole chain. BC1 is half a byte a texel.
#pragma once
#include <Formats/Compressed.hpp>
#include <Resources/ImageView.hpp>

#include <vector>

struct ChainLayout
{
    std::vector<VkBufferImageCopy> regions;   // one a level, level 0 first
    VkDeviceSize                   bytes{0u}; // the whole chain
};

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
