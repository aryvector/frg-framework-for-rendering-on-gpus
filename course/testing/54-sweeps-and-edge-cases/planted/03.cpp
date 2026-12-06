// Lesson 54's planted bug 03. Read it after the judge has named it, not before: your tests are meant to find it.
// It counts a compressed level's bytes in texels, not in whole blocks.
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
        const VkExtent3D e = MipExtent(ExtentOf(image), level);
        offset += VkDeviceSize{e.width} * e.height * e.depth * f->blockBytes / (f->blockExtent.width * f->blockExtent.height) * image.arrayLayers;
    }
    plan.totalBytes = offset;
    return plan;
}

} // namespace Subject
