// Lesson 54's planted bug 04. Read it after the judge has named it, not before: your tests are meant to find it.
// It halves each level's extent without stopping at 1, so a thin image's small levels have no rows.
#include "PlanUpload.hpp"

#include <Formats/Compressed.hpp>
#include <Formats/FormatTable.hpp>
#include <Resources/ImageView.hpp>
#include <Core/VkNames.hpp>

#include <string>

using namespace FRG::Core;
using namespace FRG::Resources;
using namespace FRG::Formats;

namespace Subject
{

Result<UploadPlan> PlanUpload(const ImageDesc& image)
{
    const FormatInfo* f = FindFormat(image.format);
    if (f == nullptr) return Error(ErrorCode::InvalidArgument, "the format table has no " + std::string(NameOf(image.format)));
    bool depth = false, stencil = false;
    for (uint32_t i = 0; i < f->componentCount; ++i)
    {
        depth = depth || f->components[i].name == 'D';
        stencil = stencil || f->components[i].name == 'S';
    }
    if (depth && stencil)
        return Error(ErrorCode::InvalidArgument, std::string(f->name) + " holds depth and stencil: each aspect is uploaded apart");
    // A depth or stencil format's offsets are multiples of 4 (07978); any other's, of the block size (07975). For a
    // depth format the block size divides 4 or is 4 (D16 2, X8_D24 and D32 4, S8 1), so 4 keeps both.
    const VkDeviceSize align = (depth || stencil) ? 4u : f->blockBytes;
    UploadPlan plan;
    VkDeviceSize offset = 0u;
    for (uint32_t level = 0; level < image.mipLevels; ++level)
    {
        offset = (offset + align - 1u) / align * align;   // the first offset at or after the end that keeps the rule
        plan.regions.push_back(MakeBufferImageCopy(image, level, 0u, image.arrayLayers, offset));
        plan.regions.back().imageSubresource.aspectMask = AspectFromFormat(image.format);   // depth, stencil or colour
        plan.regions.back().imageExtent = {image.extent.width >> level, image.extent.height >> level, 1u};
        offset += LevelBytes(*f, MipExtent(ExtentOf(image), level)) * image.arrayLayers;
    }
    plan.totalBytes = offset;
    return plan;
}

} // namespace Subject
