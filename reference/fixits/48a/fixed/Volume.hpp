// fixit 48a - the colleague's file. Fix this one.
// "A volume is filled a slice at a time, as an array is a layer at a time": SliceCopies gives one copy region for each
// slice of level 0 of a 3D image, each from its own part of a buffer that holds the slices one after another.
#pragma once
#include <Resources/ImageView.hpp>

#include <vector>

inline std::vector<VkBufferImageCopy> SliceCopies(const FRG::Resources::ImageDesc& volume, VkDeviceSize sliceBytes)
{
    std::vector<VkBufferImageCopy> regions;
    for (uint32_t z = 0u; z < volume.depth; ++z)
    {
        VkBufferImageCopy region = FRG::Resources::MakeBufferImageCopy(volume, 0u, 0u, 1u, z * sliceBytes);   // the image's one layer
        region.imageOffset.z = static_cast<int32_t>(z);                                              // slice z, from its bytes
        region.imageExtent.depth = 1u;                                                               // one slice a region
        regions.push_back(region);
    }
    return regions;
}
