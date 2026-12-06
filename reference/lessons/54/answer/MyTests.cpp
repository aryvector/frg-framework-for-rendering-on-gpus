// Lesson 54: the tests of PlanUpload, each a sweep over the values that matter, with the edges chosen on purpose.
#include "GpuKit.hpp"
#include "PlanUpload.hpp"
#include "TestSupport.hpp"
#include <Formats/Compressed.hpp>
#include <Formats/FormatSupport.hpp>
#include <Formats/FormatTable.hpp>
#include <Resources/ImageView.hpp>
#include <Core/VkNames.hpp>

#include <cstring>
#include <functional>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Formats;
using namespace Subject;      // the code under test (subject/)

namespace
{
//@@ step 8
// One image of the sweep, and how to say which it was.
ImageDesc Shape(VkFormat format, uint32_t width, uint32_t height, uint32_t layers, bool fullChain)
{
    ImageDesc d;
    d.format = format;
    d.extent = {width, height};
    d.arrayLayers = layers;
    d.mipLevels = fullChain ? MipLevelCount(d.extent) : 1u;
    d.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    d.aspect = AspectFromFormat(format);
    return d;
}

std::string Name(const ImageDesc& d)
{
    std::ostringstream s;
    s << NameOf(d.format) << ' ' << d.extent.width << " x " << d.extent.height << ", " << d.arrayLayers << " layer(s), " << d.mipLevels
      << " level(s)";
    return s.str();
}

bool DepthOrStencil(const FormatInfo& f)
{
    for (uint32_t i = 0; i < f.componentCount; ++i)
        if (f.components[i].name == 'D' || f.components[i].name == 'S') return true;
    return false;
}

// Every image of the sweep: each format of the table but the combined depth-stencil ones, at sizes chosen for their
// edges (1 x 1; odd sides; under, at and over a 4 x 4 block; thin both ways; a power of two), one and six layers, one
// level and the whole chain. @p each gets the image and its plan; the count of images is returned.
size_t Sweep(const std::function<void(const ImageDesc&, const UploadPlan&)>& each)
{
    static const VkExtent2D sizes[] = {{1u, 1u}, {3u, 5u}, {4u, 4u}, {13u, 7u}, {64u, 1u}, {1u, 64u}, {256u, 4u}, {256u, 256u}};
    size_t images = 0u;
    for (const FormatInfo& f : AllFormats())
    {
        bool depth = false, stencil = false;
        for (uint32_t i = 0; i < f.componentCount; ++i)
        {
            depth = depth || f.components[i].name == 'D';
            stencil = stencil || f.components[i].name == 'S';
        }
        if (depth && stencil) continue;   // refused, and tested on its own
        for (VkExtent2D size : sizes)
            for (uint32_t layers : {1u, 6u})
                for (bool full : {false, true})
                {
                    const ImageDesc d = Shape(f.format, size.width, size.height, layers, full);
                    Result<UploadPlan> plan = PlanUpload(d);
                    REQUIRE_MESSAGE(plan, Name(d) << ": " << (plan ? "" : plan.GetError().Detail()));
                    each(d, *plan);
                    ++images;
                }
    }
    return images;
}
//@@ end
} // namespace

TEST_SUITE("L54")
{

//@@ step 8
FRG_TEST("PlanUpload keeps every region to the copy rules, for every format",
         "A layout that is right for RGBA8 can break the copy rules for a 3-byte format or a depth one: only a sweep over "
         "the formats finds the one it breaks.",
         "Every format of the table (combined depth-stencil refused), the sizes, one and six layers, one level and all: "
         "CopyRegionProblems finds nothing, and a depth or stencil format's offsets are multiples of 4. Report the first "
         "image that fails, by name.")
{
    size_t bad = 0u;
    std::string first;
    const size_t images = Sweep([&](const ImageDesc& d, const UploadPlan& plan) {
        const FormatInfo& f = *FindFormat(d.format);
        for (size_t k = 0; k < plan.regions.size(); ++k)
        {
            std::vector<std::string> p = CopyRegionProblems(d, plan.regions[k]);
            if (DepthOrStencil(f) && plan.regions[k].bufferOffset % 4u != 0u)
                p.push_back("bufferOffset " + std::to_string(plan.regions[k].bufferOffset) + " is not a multiple of 4 (07978)");
            if (!p.empty() && bad++ == 0u) first = Name(d) + ", level " + std::to_string(k) + ": " + p.front();
        }
    });
    CHECK_MESSAGE(bad == 0u, bad << " regions break a rule, of " << images << " images; the first: " << first);
    const ImageDesc both = Shape(VK_FORMAT_D24_UNORM_S8_UINT, 16u, 16u, 1u, false);
    Result<UploadPlan> refused = PlanUpload(both);
    CHECK_MESSAGE(!refused, "a combined depth-stencil format was planned in one");
    if (!refused) CHECK(refused.GetError().Code() == ErrorCode::InvalidArgument);
}
//@@ end

//@@ step 9
FRG_TEST("PlanUpload's levels follow one another, and the total is ImageBytes",
         "A level that starts early overwrites the one before it; a total that is short leaves the last level reading past "
         "the buffer. Both show only for some formats and some layer counts.",
         "Over the same sweep: each region starts at the end of the one before, rounded up to the rule (block size, or 4 for "
         "depth and stencil); totalBytes ends after the last; with no rounding, totalBytes is ImageBytes.")
{
    size_t bad = 0u;
    std::string first;
    Sweep([&](const ImageDesc& d, const UploadPlan& plan) {
        const FormatInfo& f = *FindFormat(d.format);
        const VkDeviceSize align = DepthOrStencil(f) ? 4u : f.blockBytes;
        VkDeviceSize end = 0u, padding = 0u;
        for (size_t k = 0; k < plan.regions.size(); ++k)
        {
            const VkDeviceSize start = (end + align - 1u) / align * align;
            padding += start - end;
            if (plan.regions[k].bufferOffset != start && bad++ == 0u)
                first = Name(d) + ", level " + std::to_string(k) + " at " + std::to_string(plan.regions[k].bufferOffset) + ", not " + std::to_string(start);
            end = start + LevelBytes(f, MipExtent(ExtentOf(d), uint32_t(k))) * d.arrayLayers;
        }
        Result<VkDeviceSize> bytes = ImageBytes(d);
        if ((!bytes || plan.totalBytes != end || plan.totalBytes != *bytes + padding) && bad++ == 0u)
            first = Name(d) + ": totalBytes " + std::to_string(plan.totalBytes) + ", the levels end at " + std::to_string(end) + ", ImageBytes " +
                    (bytes ? std::to_string(*bytes) : bytes.GetError().Detail()) + " and padding " + std::to_string(padding);
    });
    CHECK_MESSAGE(bad == 0u, bad << " problems; the first: " << first);
}
//@@ end

//@@ step 10
FRG_TEST("PlanUpload's extents are each level's, down to 1 x 1, for thin images too",
         "A level of no rows is a copy of nothing, and the validation layer is not always there to say so: the extent of "
         "every level is MipExtent's, never 0.",
         "Over the same sweep: each region's imageExtent is MipExtent of the image at its level, and its layers are all of "
         "them, from layer 0, with the format's aspect. On every size that is not square, halving without a floor reaches "
         "0 on the shorter side at the last levels; on the thin ones, 64 x 1, 1 x 64 and 256 x 4, from level 1 or 3.")
{
    size_t bad = 0u;
    std::string first;
    Sweep([&](const ImageDesc& d, const UploadPlan& plan) {
        if (plan.regions.size() != d.mipLevels && bad++ == 0u) first = Name(d) + ": " + std::to_string(plan.regions.size()) + " regions";
        for (size_t k = 0; k < plan.regions.size(); ++k)
        {
            const VkExtent3D want = MipExtent(ExtentOf(d), uint32_t(k));
            const VkBufferImageCopy& r = plan.regions[k];
            const bool same = r.imageExtent.width == want.width && r.imageExtent.height == want.height && r.imageExtent.depth == want.depth &&
                              r.imageSubresource.mipLevel == k && r.imageSubresource.layerCount == d.arrayLayers;
            if (!same && bad++ == 0u)
                first = Name(d) + ", level " + std::to_string(k) + ": " + std::to_string(r.imageExtent.width) + " x " +
                        std::to_string(r.imageExtent.height) + ", not " + std::to_string(want.width) + " x " + std::to_string(want.height);
            const bool where = r.imageSubresource.aspectMask == AspectFromFormat(d.format) && r.imageSubresource.baseArrayLayer == 0u;
            if (same && !where && bad++ == 0u)
                first = Name(d) + ", level " + std::to_string(k) + ": aspect " + std::to_string(r.imageSubresource.aspectMask) +
                        " from layer " + std::to_string(r.imageSubresource.baseArrayLayer) + ", not aspect " +
                        std::to_string(AspectFromFormat(d.format)) + " from layer 0";
        }
    });
    CHECK_MESSAGE(bad == 0u, bad << " regions; the first: " << first);
}
//@@ end

//@@ step 11
FRG_TEST("A sample of formats goes to the GPU and back unchanged, every level",
         "The CPU sweep checks the plan against the rules as this course reads them; the GPU, with the validation layer, "
         "is the rules themselves. A few images, one of each kind, are enough to make them agree.",
         "One format of each block size 1, 2, 3, 4, 8, 12 and 16 bytes and of each kind (BC1 and BC7; D16, S8), 13 x 7 with its "
         "whole chain and 2 layers: ask CheckImageSupport first and leave out what the device cannot make; check the plan "
         "(whole levels, inside its buffer, the copy rules) before any copy; copy random bytes in with the plan's regions "
         "and out again, and compare.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const VkPhysicalDevice physical = kit->gpu.device.PhysicalHandle();
        size_t made = 0u, bad = 0u;
        std::string first;
        for (VkFormat format : {VK_FORMAT_R8_UNORM, VK_FORMAT_R8G8_UNORM, VK_FORMAT_R8G8B8_UNORM, VK_FORMAT_R8G8B8A8_UNORM,
                                VK_FORMAT_R16G16B16A16_UNORM, VK_FORMAT_R32G32B32_SFLOAT, VK_FORMAT_R32G32B32A32_UINT,
                                VK_FORMAT_BC1_RGB_UNORM_BLOCK, VK_FORMAT_BC7_UNORM_BLOCK, VK_FORMAT_D16_UNORM, VK_FORMAT_S8_UINT})
        {
            const ImageDesc d = Shape(format, 13u, 7u, 2u, true);
            Result<void> support = CheckImageSupport(physical, d);   // asked first
            if (!support)
            {
                // NotSupported is this device's answer, and the format is left out; any other error is a query that failed.
                REQUIRE_MESSAGE(support.GetError().Code() == ErrorCode::NotSupported, Name(d) << ": " << support.GetError().Detail());
                continue;
            }
            Result<UploadPlan> plan = PlanUpload(d);
            REQUIRE_MESSAGE(plan, Name(d) << ": " << (plan ? "" : plan.GetError().Detail()));
            // The plan, checked by this test's own arithmetic and the copy rules before the GPU sees it: a wrong plan
            // must fail the test, not hand the driver copies that run past the buffers it describes or break a rule.
            const FormatInfo& f = *FindFormat(format);
            const VkImageAspectFlags aspect = AspectFromFormat(format);
            std::vector<VkDeviceSize> levelBytes;   // each level's bytes, all its layers
            std::string wrong = plan->regions.size() == d.mipLevels ? "" : std::to_string(plan->regions.size()) + " regions";
            for (size_t k = 0; wrong.empty() && k < plan->regions.size(); ++k)
            {
                const VkBufferImageCopy& r = plan->regions[k];
                const VkExtent3D want = MipExtent(ExtentOf(d), uint32_t(k));
                levelBytes.push_back(LevelBytes(f, want) * d.arrayLayers);
                const bool whole = r.imageSubresource.mipLevel == k && r.imageSubresource.aspectMask == aspect &&
                                   r.imageSubresource.baseArrayLayer == 0u && r.imageSubresource.layerCount == d.arrayLayers &&
                                   r.imageExtent.width == want.width && r.imageExtent.height == want.height &&
                                   r.imageExtent.depth == want.depth && r.bufferRowLength == 0u && r.bufferImageHeight == 0u;
                if (!whole) wrong = "region " + std::to_string(k) + " is not the whole of level " + std::to_string(k);
                else if (r.bufferOffset > plan->totalBytes || levelBytes.back() > plan->totalBytes - r.bufferOffset)
                    wrong = "level " + std::to_string(k) + " ends past totalBytes, " + std::to_string(plan->totalBytes);
                else if (!CopyRegionProblems(d, r).empty() || (DepthOrStencil(f) && r.bufferOffset % 4u != 0u))
                    wrong = "region " + std::to_string(k) + " breaks a copy rule";
            }
            if (!wrong.empty())
            {
                if (bad++ == 0u) first = Name(d) + ": " + wrong + ", so it was not copied";
                continue;
            }
            Result<Image> image = Image::Create(kit->gpu.device, *kit->allocator, d);
            REQUIRE_MESSAGE(image, Name(d) << ": " << (image ? "" : image.GetError().Detail()));
            Buffer in = FRG::Test::MakeBuffer(*kit, plan->totalBytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
            Buffer out = FRG::Test::MakeBuffer(*kit, plan->totalBytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
            std::vector<uint8_t> bytes(plan->totalBytes);
            std::mt19937 rng(54u);
            for (uint8_t& b : bytes) b = uint8_t(rng());
            std::memcpy(in.MappedData(), bytes.data(), bytes.size());
            std::memset(out.MappedData(), 0, bytes.size());
            REQUIRE(in.Flush());   // in memory that is not coherent, the GPU sees the bytes only after a flush (Lesson 16)
            FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
                TransitionImage(cb, image->Handle(), aspect, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
                vkCmdCopyBufferToImage(cb, in.Handle(), image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, uint32_t(plan->regions.size()),
                                       plan->regions.data());
                TransitionImage(cb, image->Handle(), aspect, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
                vkCmdCopyImageToBuffer(cb, image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.Handle(), uint32_t(plan->regions.size()),
                                       plan->regions.data());
                RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
            });
            REQUIRE(out.Invalidate());   // and the CPU sees the GPU's writes only after an invalidate (Lesson 16)
            // Only the bytes of the levels: the padding between them is not copied.
            for (size_t k = 0; k < plan->regions.size(); ++k)
            {
                const VkDeviceSize at = plan->regions[k].bufferOffset;
                if (std::memcmp(static_cast<const uint8_t*>(out.MappedData()) + at, bytes.data() + at, levelBytes[k]) != 0 && bad++ == 0u)
                    first = Name(d) + ", level " + std::to_string(k) + ": the bytes that came back are not the ones that went in";
            }
            ++made;
        }
        CHECK_MESSAGE(bad == 0u, bad << " problems; the first: " << first);
        MESSAGE(made << " of 11 formats made and copied on this GPU");
        CHECK(made >= 4u);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
//@@ end

} // TEST_SUITE
