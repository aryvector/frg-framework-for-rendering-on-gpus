// Lesson 54's traces, each with a check for every state its comments claim (frgtools/traces.py 54 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. This is a testing lesson: the traces show the
// code under test, PlanUpload (the course's testing/54-sweeps-and-edge-cases/subject/PlanUpload.cpp), from outside,
// and what each planted bug (planted/01.cpp to 05.cpp) does with the same calls. Each planted file is compiled here as
// it is, its PlanUpload renamed PlantedNN by a macro, and the CHECK lines call it beside the correct one; so no
// variants.py VARIANTS are needed. renders/PlanUpload.hpp lets the subject's #include find its header.
// Step 11's trace runs on this machine's lavapipe (llvmpipe, Vulkan 1.4.318) through the framework's own Instance and
// Device (the reference engine), made with the validation layer on and FRG's messenger, which lets a reported call go
// on. `kit`, FRG::Test::MakeBuffer and FRG::Test::Run stand in for frg/tests/GpuKit.hpp's, which need doctest: the same
// device (no feature turned on), allocator and command pool, the same BufferBuilder call, and ImmediateSubmit.
#include "PlanUpload.hpp"
#include <Commands/Command.hpp>
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Core/VkNames.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <Formats/Compressed.hpp>
#include <Formats/FormatSupport.hpp>
#include <Formats/FormatTable.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Resources/ImageView.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "C:/home/you/gpud-course/testing/54-sweeps-and-edge-cases/subject/PlanUpload.cpp"
#define PlanUpload Planted01
#include "C:/home/you/gpud-course/testing/54-sweeps-and-edge-cases/planted/01.cpp"
#undef PlanUpload
#define PlanUpload Planted02
#include "C:/home/you/gpud-course/testing/54-sweeps-and-edge-cases/planted/02.cpp"
#undef PlanUpload
#define PlanUpload Planted03
#include "C:/home/you/gpud-course/testing/54-sweeps-and-edge-cases/planted/03.cpp"
#undef PlanUpload
#define PlanUpload Planted04
#include "C:/home/you/gpud-course/testing/54-sweeps-and-edge-cases/planted/04.cpp"
#undef PlanUpload
#define PlanUpload Planted05
#include "C:/home/you/gpud-course/testing/54-sweeps-and-edge-cases/planted/05.cpp"
#undef PlanUpload

using namespace FRG::Core;
using namespace FRG::Commands;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Formats;
using namespace Subject;

namespace
{
const int unbuffered = std::setvbuf(stdout, nullptr, _IONBF, 0);
using Planner = Result<UploadPlan> (*)(const ImageDesc&);

struct Gpu
{
    Instance instance;
    Device   device;
};
struct Kit
{
    Gpu                            gpu;
    std::optional<MemoryAllocator> allocator;
    std::optional<CommandPool>     pool;
    ~Kit() { pool.reset(); allocator.reset(); }
};
std::unique_ptr<Kit> MakeKit()
{
    InstanceBuilder ib;
    ib.SetApplicationName("lesson 54 traces").SetValidation(true);
    auto instance = ib.Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    auto device = builder.Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
    auto kit = std::unique_ptr<Kit>(new Kit{Gpu{std::move(instance).Value(), std::move(device).Value()}, std::nullopt, std::nullopt});
    auto allocator = AllocatorBuilder().Build(kit->gpu.device);
    if (!allocator) { std::printf("no allocator: %s\n", allocator.GetError().Detail().c_str()); std::exit(2); }
    kit->allocator.emplace(std::move(allocator).Value());
    CommandPoolDesc desc;
    desc.queueFamily = kit->gpu.device.GraphicsQueue().FamilyIndex();
    auto pool = CommandPool::Create(kit->gpu.device, desc);
    if (!pool) { std::printf("no pool: %s\n", pool.GetError().Detail().c_str()); std::exit(2); }
    kit->pool.emplace(std::move(pool).Value());
    return kit;
}
Result<void> lastRun = Error(ErrorCode::InvalidArgument, "not run yet");
} // namespace

// GpuKit.hpp's two helpers, without doctest's REQUIRE (a failure here is a failed CHECK below).
namespace FRG::Test
{
Buffer MakeBuffer(Kit& kit, VkDeviceSize size, VkBufferUsageFlags usage, MemoryUsage memory)
{
    auto b = BufferBuilder().SetSize(size).AddUsage(usage).SetMemory(memory).Build(kit.gpu.device, *kit.allocator);
    if (!b) { std::printf("no buffer: %s\n", b.GetError().Detail().c_str()); std::exit(2); }
    return std::move(b).Value();
}
void Run(Kit& kit, const std::function<void(VkCommandBuffer)>& record)
{
    lastRun = ImmediateSubmit(kit.gpu.device, *kit.pool, record);
}
} // namespace FRG::Test

namespace
{
ImageDesc Of(VkFormat format, uint32_t w, uint32_t h, uint32_t layers, bool full)
{
    ImageDesc x;
    x.format = format;
    x.extent = {w, h};
    x.arrayLayers = layers;
    x.mipLevels = full ? MipLevelCount(x.extent) : 1u;
    x.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    x.aspect = AspectFromFormat(format);
    return x;
}
bool Offsets(const Result<UploadPlan>& p, std::initializer_list<VkDeviceSize> want, VkDeviceSize total)
{
    if (!p || p->regions.size() != want.size() || p->totalBytes != total) return false;
    size_t k = 0;
    for (VkDeviceSize w : want)
        if (p->regions[k++].bufferOffset != w) return false;
    return true;
}
bool Extent(const VkExtent3D& e, uint32_t w, uint32_t h, uint32_t d) { return e.width == w && e.height == h && e.depth == d; }
bool DepthOrStencil(VkFormat format)
{
    const FormatInfo* f = FindFormat(format);
    for (uint32_t i = 0; f && i < f->componentCount; ++i)
        if (f->components[i].name == 'D' || f->components[i].name == 'S') return true;
    return false;
}
bool Combined(const FormatInfo& f)
{
    bool d = false, s = false;
    for (uint32_t i = 0; i < f.componentCount; ++i) { d = d || f.components[i].name == 'D'; s = s || f.components[i].name == 'S'; }
    return d && s;
}
const VkExtent2D kSizes[] = {{1u, 1u}, {3u, 5u}, {4u, 4u}, {13u, 7u}, {64u, 1u}, {1u, 64u}, {256u, 4u}, {256u, 256u}};
bool InLevelOrder(const UploadPlan& p)
{
    for (size_t k = 0; k < p.regions.size(); ++k)
        if (p.regions[k].imageSubresource.mipLevel != k) return false;
    return true;
}
// Step 8's rules on one region: CopyRegionProblems, and 07978 for a depth or stencil format.
size_t Broken(const ImageDesc& x, const VkBufferImageCopy& r)
{
    return CopyRegionProblems(x, r).size() + ((DepthOrStencil(x.format) && r.bufferOffset % 4u != 0u) ? 1u : 0u);
}
} // namespace

// =====================================================================================================================
// Step 1's figures (axes, levels) and Step 3: the sweep's size; the levels of D16_UNORM 13 x 7.
TRACE(byhand_step1_sweep)
{
    size_t formats = 0u, combined = 0u, images = 0u, regions = 0u;
    for (const FormatInfo& f : AllFormats())
    {
        if (Combined(f)) { ++combined; continue; }
        ++formats;
        for (VkExtent2D s : kSizes)
            for (uint32_t layers : {1u, 6u})
                for (bool full : {false, true})
                {
                    Result<UploadPlan> p = PlanUpload(Of(f.format, s.width, s.height, layers, full));
                    CHECK(p.HasValue());
                    if (p) regions += p->regions.size();
                    ++images;
                }
    }
    CHECK(formats == 212u && combined == 3u && formats + combined == 215u);
    CHECK(images == 6784u && 212u * 8u * 2u * 2u == 6784u && regions == 21624u);
    CHECK(Offsets(PlanUpload(Of(VK_FORMAT_D16_UNORM, 13u, 7u, 1u, true)), {0u, 184u, 220u, 228u}, 230u));
    CHECK(*ImageBytes(Of(VK_FORMAT_D16_UNORM, 13u, 7u, 1u, true)) == 226u);
}

// =====================================================================================================================
// Step 8: every region keeps the rules
TRACE(step8_rules)
{
    ImageDesc rgb;                                   // 2D, R8G8B8A8_UNORM, 1 layer, 1 level
    CHECK(rgb.type == VK_IMAGE_TYPE_2D && rgb.format == VK_FORMAT_R8G8B8A8_UNORM && rgb.arrayLayers == 1u && rgb.mipLevels == 1u);
    rgb.format = VK_FORMAT_R8G8B8_UNORM;             // 3 bytes a texel
    CHECK(FindFormat(rgb.format)->blockBytes == 3u);
    rgb.extent = {13u, 7u};
    rgb.mipLevels = MipLevelCount(rgb.extent);       // 4: 13 x 7, 6 x 3, 3 x 1, 1 x 1
    CHECK(rgb.mipLevels == 4u);
    CHECK(Extent(MipExtent(ExtentOf(rgb), 1u), 6u, 3u, 1u) && Extent(MipExtent(ExtentOf(rgb), 2u), 3u, 1u, 1u) && Extent(MipExtent(ExtentOf(rgb), 3u), 1u, 1u, 1u));
    Result<UploadPlan> plan = PlanUpload(rgb);       // bufferOffset 0, 273, 327, 336; totalBytes 339
    CHECK(Offsets(plan, {0u, 273u, 327u, 336u}, 339u));
    std::vector<std::string> broken = CopyRegionProblems(rgb, plan->regions[2]);   // empty: 327 is a multiple of 3
    CHECK(broken.empty() && 327u % 3u == 0u);
}

// Step 8's table and its sentences.
TRACE(byhand_step8_table)
{
    const ImageDesc rgb = Of(VK_FORMAT_R8G8B8_UNORM, 13u, 7u, 1u, true), d16 = Of(VK_FORMAT_D16_UNORM, 13u, 7u, 1u, true);
    CHECK(Offsets(PlanUpload(d16), {0u, 184u, 220u, 228u}, 230u));
    Result<UploadPlan> b01 = Planted01(rgb);
    CHECK(Offsets(b01, {0u, 276u, 332u, 344u}, 347u));
    CHECK(Broken(rgb, b01->regions[0]) == 0u && Broken(rgb, b01->regions[1]) == 0u && Broken(rgb, b01->regions[2]) == 1u && Broken(rgb, b01->regions[3]) == 1u);
    CHECK(CopyRegionProblems(rgb, b01->regions[2]).front() == "bufferOffset 332 is not a multiple of the block's 3 bytes (VUID-vkCmdCopyBufferToImage-dstImage-07975)");
    CHECK(276u == 92u * 3u);
    CHECK(Offsets(Planted01(d16), {0u, 184u, 220u, 228u}, 230u));
    CHECK(Offsets(Planted02(rgb), {0u, 273u, 327u, 336u}, 339u));
    Result<UploadPlan> b02 = Planted02(d16);
    CHECK(Offsets(b02, {0u, 182u, 218u, 224u}, 226u));
    for (const VkBufferImageCopy& r : b02->regions) CHECK(CopyRegionProblems(d16, r).empty());
    CHECK(b02->regions[1].bufferOffset % 4u != 0u && Broken(d16, b02->regions[1]) == 1u);
    Result<UploadPlan> both = PlanUpload(Of(VK_FORMAT_D24_UNORM_S8_UINT, 16u, 16u, 1u, false));
    CHECK(!both && both.GetError().Code() == ErrorCode::InvalidArgument &&
          both.GetError().Detail() == "VK_FORMAT_D24_UNORM_S8_UINT holds depth and stencil: each aspect is uploaded apart");
    // By hand: the sweep with one level only. Every plan of bugs 01 and 02 has one region, at 0, and breaks no rule.
    size_t onePlans = 0u, oneBroken = 0u;
    for (const FormatInfo& f : AllFormats())
    {
        if (Combined(f)) continue;
        for (VkExtent2D s : kSizes)
            for (uint32_t layers : {1u, 6u})
                for (Planner p : {&Planted01, &Planted02})
                {
                    const ImageDesc x = Of(f.format, s.width, s.height, layers, false);
                    Result<UploadPlan> got = p(x);
                    ++onePlans;
                    if (!got || got->regions.size() != 1u || got->regions[0].bufferOffset != 0u || Broken(x, got->regions[0]) != 0u) ++oneBroken;
                }
    }
    CHECK(onePlans == 212u * 8u * 2u * 2u && oneBroken == 0u);
    // With the whole chain, the full sweep's rule check does find both bugs.
    size_t bad01 = 0u, bad02 = 0u;
    for (const FormatInfo& f : AllFormats())
    {
        if (Combined(f)) continue;
        for (VkExtent2D s : kSizes)
            for (uint32_t layers : {1u, 6u})
            {
                const ImageDesc x = Of(f.format, s.width, s.height, layers, true);
                const Result<UploadPlan> p01 = Planted01(x), p02 = Planted02(x);   // kept: a range-for over a temporary's member dangles
                for (const VkBufferImageCopy& r : p01->regions) bad01 += Broken(x, r) ? 1u : 0u;
                for (const VkBufferImageCopy& r : p02->regions) bad02 += Broken(x, r) ? 1u : 0u;
            }
    }
    CHECK(bad01 > 0u && bad02 > 0u);
}

// =====================================================================================================================
// Step 9: the levels follow one another
TRACE(step9_levels)
{
    ImageDesc d16;
    d16.format = VK_FORMAT_D16_UNORM;
    d16.extent = {13u, 7u};
    d16.mipLevels = MipLevelCount(d16.extent);          // 4
    CHECK(d16.mipLevels == 4u);
    d16.aspect = AspectFromFormat(d16.format);          // VK_IMAGE_ASPECT_DEPTH_BIT
    CHECK(d16.aspect == VK_IMAGE_ASPECT_DEPTH_BIT);
    Result<UploadPlan> plan = PlanUpload(d16);          // bufferOffset 0, 184, 220, 228; totalBytes 230
    CHECK(Offsets(plan, {0u, 184u, 220u, 228u}, 230u));
    const FormatInfo* info = FindFormat(d16.format);    // blockBytes 2, one component, 'D'
    CHECK(info && info->blockBytes == 2u && info->componentCount == 1u && info->components[0].name == 'D');
    VkExtent3D one = MipExtent(ExtentOf(d16), 1u);      // 6 x 3 x 1
    CHECK(Extent(one, 6u, 3u, 1u));
    VkDeviceSize levelOne = LevelBytes(*info, one);     // 36: 18 texels of 2 bytes
    CHECK(levelOne == 36u);
    Result<VkDeviceSize> bytes = ImageBytes(d16);       // 226: 182 + 36 + 6 + 2, every level, no padding
    CHECK(bytes && *bytes == 226u);
    CHECK(LevelBytes(*info, MipExtent(ExtentOf(d16), 0u)) == 182u && LevelBytes(*info, MipExtent(ExtentOf(d16), 2u)) == 6u &&
          LevelBytes(*info, MipExtent(ExtentOf(d16), 3u)) == 2u && 182u + 36u + 6u + 2u == 226u);
    CHECK(plan->totalBytes - *bytes == 4u);   // the padding: 182 -> 184 and 226 -> 228
}

// Step 9's table, and its By-hand answers.
TRACE(byhand_step9_table)
{
    const ImageDesc bc1 = Of(VK_FORMAT_BC1_RGB_UNORM_BLOCK, 13u, 7u, 1u, true);
    CHECK(Offsets(PlanUpload(bc1), {0u, 64u, 80u, 88u}, 96u) && *ImageBytes(bc1) == 96u);
    CHECK(Offsets(Planted03(bc1), {0u, 48u, 64u, 72u}, 72u));
    const FormatInfo* f = FindFormat(VK_FORMAT_BC1_RGB_UNORM_BLOCK);
    CHECK(f->blockBytes == 8u && f->blockExtent.width == 4u && f->blockExtent.height == 4u);
    CHECK(VkDeviceSize{13u} * 7u * 1u * 8u / (4u * 4u) == 45u && LevelBytes(*f, {13u, 7u, 1u}) == 64u);
    CHECK(13u * 7u == 91u && 91u * 8u == 728u && 728u / 16u == 45u && (45u + 7u) / 8u * 8u == 48u && 4u * 2u * 8u == 64u);   // the page's arithmetic
    const ImageDesc six = Of(VK_FORMAT_R8G8B8A8_UNORM, 4u, 4u, 6u, true), single = Of(VK_FORMAT_R8G8B8A8_UNORM, 4u, 4u, 1u, true);
    CHECK(Offsets(PlanUpload(six), {0u, 384u, 480u}, 504u) && *ImageBytes(six) == 504u);
    CHECK(Offsets(Planted05(six), {0u, 64u, 80u}, 84u));
    CHECK(Offsets(Planted05(single), {0u, 64u, 80u}, 84u) && Offsets(PlanUpload(single), {0u, 64u, 80u}, 84u) && *ImageBytes(single) == 84u);
    // By hand: totalBytes against ImageBytes alone fails the correct code on D16_UNORM 13 x 7.
    const ImageDesc d16 = Of(VK_FORMAT_D16_UNORM, 13u, 7u, 1u, true);
    CHECK(PlanUpload(d16)->totalBytes == 230u && *ImageBytes(d16) == 226u);
    // By hand: no padding for any format without depth or stencil, over the whole sweep; some for depth and stencil.
    size_t paddedColour = 0u, paddedDepth = 0u;
    for (const FormatInfo& g : AllFormats())
    {
        if (Combined(g)) continue;
        for (VkExtent2D s : kSizes)
            for (uint32_t layers : {1u, 6u})
            {
                const ImageDesc x = Of(g.format, s.width, s.height, layers, true);
                const bool padded = PlanUpload(x)->totalBytes != *ImageBytes(x);
                (DepthOrStencil(g.format) ? paddedDepth : paddedColour) += padded ? 1u : 0u;
            }
    }
    CHECK(paddedColour == 0u && paddedDepth > 0u);
    // By hand: bug 02 starts level 1 right where level 0 ends, 182; the rule puts it at 184.
    CHECK(Planted02(d16)->regions[1].bufferOffset == 182u && LevelBytes(*FindFormat(VK_FORMAT_D16_UNORM), {13u, 7u, 1u}) == 182u);
    // By hand: the rounding.
    VkDeviceSize end = 182u, align = 4u;
    CHECK((end + align - 1u) / align * align == 184u && (185u / 4u) == 46u);
    end = 184u;
    CHECK((end + align - 1u) / align * align == 184u);
}

// =====================================================================================================================
// Step 10: the extents, down to 1 x 1
TRACE(step10_extents)
{
    ImageDesc strip;
    strip.extent = {256u, 4u};
    strip.mipLevels = MipLevelCount(strip.extent);      // 9: 256 halves 8 times to 1
    CHECK(strip.mipLevels == 9u && (256u >> 8) == 1u);
    Result<UploadPlan> plan = PlanUpload(strip);        // 9 regions, levels 0 to 8
    CHECK(plan && plan->regions.size() == 9u);
    CHECK(InLevelOrder(*plan));
    VkExtent3D three = plan->regions[3].imageExtent;    // 32 x 1 x 1
    CHECK(Extent(three, 32u, 1u, 1u));
    VkExtent3D want = MipExtent(ExtentOf(strip), 3u);   // 32 x 1 x 1: 4 halved three times is 0, and the floor is 1
    CHECK(Extent(want, 32u, 1u, 1u) && (4u >> 3) == 0u);
    VkImageSubresourceLayers where = plan->regions[3].imageSubresource;
        // where: aspectMask VK_IMAGE_ASPECT_COLOR_BIT, mipLevel 3, baseArrayLayer 0, layerCount 1
    CHECK(where.aspectMask == VK_IMAGE_ASPECT_COLOR_BIT && where.mipLevel == 3u && where.baseArrayLayer == 0u && where.layerCount == 1u);
}

// Step 10's further cases: bug 04 on the thin and odd sizes, and never on a square one.
TRACE(byhand_step10_bug04)
{
    ImageDesc strip;
    strip.extent = {256u, 4u};
    strip.mipLevels = MipLevelCount(strip.extent);
    Result<UploadPlan> b04 = Planted04(strip);
    for (uint32_t k = 3; k < 9u; ++k) CHECK(Extent(b04->regions[k].imageExtent, 256u >> k, 0u, 1u));
    CHECK(Extent(b04->regions[3].imageExtent, 32u, 0u, 1u) && Extent(b04->regions[8].imageExtent, 1u, 0u, 1u));
    CHECK(Extent(Planted04(Of(VK_FORMAT_R8G8B8A8_UNORM, 3u, 5u, 1u, true))->regions[2].imageExtent, 0u, 1u, 1u));
    CHECK(Extent(Planted04(Of(VK_FORMAT_R8G8B8A8_UNORM, 13u, 7u, 1u, true))->regions[3].imageExtent, 1u, 0u, 1u));
    for (VkExtent2D s : kSizes)
    {
        const ImageDesc x = Of(VK_FORMAT_R8G8B8A8_UNORM, s.width, s.height, 1u, true);
        Result<UploadPlan> good = PlanUpload(x), bug = Planted04(x);
        const VkExtent3D a = good->regions.back().imageExtent, b = bug->regions.back().imageExtent;
        const bool differs = a.width != b.width || a.height != b.height;
        CHECK(differs == (s.width != s.height));   // every size that is not square, at its last level; no square one
        if (s.width == s.height)
            for (size_t k = 0; k < good->regions.size(); ++k)
                CHECK(Extent(good->regions[k].imageExtent, bug->regions[k].imageExtent.width, bug->regions[k].imageExtent.height, 1u));
    }
}

// =====================================================================================================================
// Step 11: a sample on the GPU
TRACE(step11_round_trip)
{
    auto kit = MakeKit();                                                        //~
    const uint64_t errorsBefore = ValidationErrorsOnThisThread();                //~
    ImageDesc s8;
    s8.format = VK_FORMAT_S8_UINT;
    s8.extent = {13u, 7u};
    s8.arrayLayers = 2u;
    s8.mipLevels = MipLevelCount(s8.extent);            // 4
    CHECK(s8.mipLevels == 4u);
    s8.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    s8.aspect = AspectFromFormat(s8.format);            // VK_IMAGE_ASPECT_STENCIL_BIT
    CHECK(s8.aspect == VK_IMAGE_ASPECT_STENCIL_BIT);
    Result<void> canMake = CheckImageSupport(kit->gpu.device.PhysicalHandle(), s8);   // nothing in it: it can be made
    CHECK(canMake.HasValue());
    Result<UploadPlan> upload = PlanUpload(s8);         // bufferOffset 0, 184, 220, 228; totalBytes 230
    CHECK(Offsets(upload, {0u, 184u, 220u, 228u}, 230u));
    CHECK([&] { for (const VkBufferImageCopy& r : upload->regions) if (r.bufferRowLength != 0u || r.bufferImageHeight != 0u) return false; return true; }());   // the contract's "tightly packed"
    Result<Image> image = Image::Create(kit->gpu.device, *kit->allocator, s8);         // made
    CHECK(image.HasValue());
    Buffer source = FRG::Test::MakeBuffer(*kit, upload->totalBytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
    Buffer back = FRG::Test::MakeBuffer(*kit, upload->totalBytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
    CHECK(source.MappedData() != nullptr && back.MappedData() != nullptr);
    std::vector<uint8_t> sent(upload->totalBytes);
    std::mt19937 random(54u);
    for (uint8_t& x : sent) x = uint8_t(random());      // sent[182], sent[183]: 240, 109, the padding after level 0
    CHECK(sent.size() == 230u && sent[182] == 240u && sent[183] == 109u);
    std::memcpy(source.MappedData(), sent.data(), sent.size());
    std::memset(back.MappedData(), 0, sent.size());
    Result<void> flushed = source.Flush();              // nothing in it
    CHECK(flushed.HasValue());
    FRG::Test::Run(*kit, [&](VkCommandBuffer commands) {
        TransitionImage(commands, image->Handle(), s8.aspect, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        vkCmdCopyBufferToImage(commands, source.Handle(), image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               uint32_t(upload->regions.size()), upload->regions.data());
        TransitionImage(commands, image->Handle(), s8.aspect, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        vkCmdCopyImageToBuffer(commands, image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, back.Handle(),
                               uint32_t(upload->regions.size()), upload->regions.data());
        RecordHostReadBarrier(commands, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });                                                 // ran, with no validation error
    CHECK(lastRun.HasValue() && ValidationErrorsOnThisThread() == errorsBefore);
    Result<void> invalidated = back.Invalidate();       // nothing in it
    CHECK(invalidated.HasValue());
    const uint8_t* got = static_cast<const uint8_t*>(back.MappedData());
    int levelOne = std::memcmp(got + 184, sent.data() + 184, 36);   // 0: level 1's 6 x 3 x 2 bytes came back
    CHECK(levelOne == 0 && 6u * 3u * 2u == 36u && upload->regions[1].bufferOffset == 184u);
        // got[182], got[183]: 0, 0: the padding is not copied
    CHECK(got[182] == 0u && got[183] == 0u);
    // Every level came back, at its offset, its bytes only (By hand, and the figure compare).   //~
    CHECK(std::memcmp(got, sent.data(), 182) == 0 && std::memcmp(got + 220, sent.data() + 220, 6) == 0 &&
          std::memcmp(got + 228, sent.data() + 228, 2) == 0);
    // By hand: the buffers compared whole differ, in the padding (226 and 227 too: 214, 120 sent).   //~
    CHECK(std::memcmp(got, sent.data(), 230) != 0 && got[226] == 0u && got[227] == 0u && sent[226] == 214u && sent[227] == 120u);
    CHECK(ValidationErrorsOnThisThread() == errorsBefore);
}

// Step 11's figure (make.out lines 3-15 come from the measuring program): 10 of the 11 can be made here; R8G8B8_UNORM
// is NotSupported.
TRACE(byhand_step11_sample)
{
    auto kit = MakeKit();
    size_t made = 0u;
    for (VkFormat format : {VK_FORMAT_R8_UNORM, VK_FORMAT_R8G8_UNORM, VK_FORMAT_R8G8B8_UNORM, VK_FORMAT_R8G8B8A8_UNORM,
                            VK_FORMAT_R16G16B16A16_UNORM, VK_FORMAT_R32G32B32_SFLOAT, VK_FORMAT_R32G32B32A32_UINT,
                            VK_FORMAT_BC1_RGB_UNORM_BLOCK, VK_FORMAT_BC7_UNORM_BLOCK, VK_FORMAT_D16_UNORM, VK_FORMAT_S8_UINT})
    {
        Result<void> r = CheckImageSupport(kit->gpu.device.PhysicalHandle(), Of(format, 13u, 7u, 2u, true));
        if (r) ++made;
        else CHECK(format == VK_FORMAT_R8G8B8_UNORM && r.GetError().Code() == ErrorCode::NotSupported);
    }
    CHECK(made == 10u);
    // Step 11's table, bug 01: of the sample, it moves the levels of R8_UNORM (onto multiples of 4, no rule broken) and
    // R8G8B8_UNORM (rules broken) only.
    CHECK(Offsets(PlanUpload(Of(VK_FORMAT_R8_UNORM, 13u, 7u, 2u, true)), {0u, 182u, 218u, 224u}, 226u) &&
          Offsets(Planted01(Of(VK_FORMAT_R8_UNORM, 13u, 7u, 2u, true)), {0u, 184u, 220u, 228u}, 230u));
    for (VkFormat format : {VK_FORMAT_R8_UNORM, VK_FORMAT_R8G8_UNORM, VK_FORMAT_R8G8B8_UNORM, VK_FORMAT_R8G8B8A8_UNORM,
                            VK_FORMAT_R16G16B16A16_UNORM, VK_FORMAT_R32G32B32_SFLOAT, VK_FORMAT_R32G32B32A32_UINT,
                            VK_FORMAT_BC1_RGB_UNORM_BLOCK, VK_FORMAT_BC7_UNORM_BLOCK, VK_FORMAT_D16_UNORM, VK_FORMAT_S8_UINT})
    {
        const ImageDesc x = Of(format, 13u, 7u, 2u, true);
        const Result<UploadPlan> good = PlanUpload(x), b01 = Planted01(x);
        size_t moved = 0u, broken = 0u;
        for (size_t k = 0; k < b01->regions.size(); ++k)
        {
            moved += b01->regions[k].bufferOffset != good->regions[k].bufferOffset ? 1u : 0u;
            broken += Broken(x, b01->regions[k]);
        }
        CHECK((moved > 0u) == (format == VK_FORMAT_R8_UNORM || format == VK_FORMAT_R8G8B8_UNORM));
        CHECK((broken > 0u) == (format == VK_FORMAT_R8G8B8_UNORM));
    }
    // By hand: the end check written as one sum wraps round.
    const VkDeviceSize total = 230u, offset = ~VkDeviceSize{0} - 7u, levelBytes = 16u;
    CHECK(offset + levelBytes == 8u && !(offset + levelBytes > total));
    CHECK(offset > total);   // the first of the two comparisons catches it
}
