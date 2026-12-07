// Lesson 48's measurements on the course's GPU, built against the reference engine (make.py): the image limits; mip
// chains of a 3D image and of an array of the same size, and their memory; each view rule broken through plain
// vkCreateImageView, with what the validation layer says beside ImageViewProblems; and each image type sampled.
// make.py and the reference engine it builds this against are not in your copy; what it printed is make.out.
#include "TestSupport.hpp"
#include "GpuKit.hpp"
#include "RawCompute.hpp"
#include "Test48Spirv.hpp"
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Resources/ImageView.hpp>
#include <Core/Log.hpp>
#include <Resources/Sampler.hpp>
#include <cstdio>
#include <cstring>
#include <regex>
#include <string>
#include <vector>
using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Descriptors;

namespace {
std::shared_ptr<MemorySink> gSink;
std::string Vuids()
{
    static const std::regex vuid("VUID-[A-Za-z0-9]+-[A-Za-z0-9]+-[0-9]+");
    std::string out;
    for (const auto& r : gSink->Records())
        for (auto it = std::sregex_iterator(r.message.begin(), r.message.end(), vuid); it != std::sregex_iterator(); ++it)
            if (out.find(it->str()) == std::string::npos) out += (out.empty() ? "" : " ") + it->str();
    gSink->Clear();
    return out.empty() ? "nothing" : out;
}
std::string Short(const std::string& vuid) { const size_t d = vuid.rfind('-'); return d == std::string::npos ? vuid : vuid.substr(d + 1); }
std::string Ours(const std::vector<std::string>& p)
{
    std::string out;
    for (const std::string& s : p) { const size_t a = s.rfind("VUID-"); out += (out.empty() ? "" : " ") + Short(s.substr(a, s.size() - a - 1)); }
    return out.empty() ? "none" : out;
}
std::string LayerShort(const std::string& all)
{
    if (all == "nothing") return all;
    std::string out; size_t a = 0;
    while (a < all.size()) { size_t b = all.find(' ', a); if (b == std::string::npos) b = all.size(); out += (out.empty() ? "" : " ") + Short(all.substr(a, b - a)); a = b + 1; }
    return out;
}
ImageDesc Shape(VkImageType t, uint32_t w, uint32_t h, uint32_t d, uint32_t layers, uint32_t levels, VkImageCreateFlags flags, VkSampleCountFlagBits s = VK_SAMPLE_COUNT_1_BIT,
                VkFormat format = VK_FORMAT_R8G8B8A8_UNORM)
{
    ImageDesc x; x.type = t; x.extent = {w, h}; x.depth = d; x.arrayLayers = layers; x.mipLevels = levels; x.flags = flags; x.samples = s;
    x.format = format; x.usage = s == VK_SAMPLE_COUNT_1_BIT ? VK_IMAGE_USAGE_SAMPLED_BIT : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    return x;
}
ImageViewDesc V(VkImageViewType t, uint32_t bl, uint32_t lc, uint32_t ba, uint32_t ac, VkFormat f = VK_FORMAT_UNDEFINED)
{
    ImageViewDesc v; v.type = t; v.range = {VK_IMAGE_ASPECT_COLOR_BIT, bl, lc, ba, ac}; v.format = f; return v;
}
} // namespace

TEST_CASE("Lesson 48 measurements")
{
    FRG_REQUIRE_GPU();
    gSink = std::make_shared<MemorySink>();
    Log::AddSink(gSink);
    auto kit = FRG::Test::MakeKit([](DeviceBuilder& b) { b.SetImageCubeArray(true); });
    const VkDevice d = kit->gpu.device.Handle();
    const VkPhysicalDeviceLimits& l = kit->gpu.device.Properties().limits;
    std::printf("== the course's GPU: %s\n", kit->gpu.device.Properties().deviceName);
    std::printf("  maxImageDimension1D %u, 2D %u, 3D %u, Cube %u; maxImageArrayLayers %u\n", l.maxImageDimension1D, l.maxImageDimension2D,
                l.maxImageDimension3D, l.maxImageDimensionCube, l.maxImageArrayLayers);

    std::printf("== a 3D image of 64 x 64 x 16, and a 2D array of 64 x 64 with 16 layers: full mip chains\n");
    std::printf("  level   3D image       array          \n");
    for (uint32_t level = 0u; level < 7u; ++level) {
        const VkExtent3D m3 = MipExtent({64u, 64u, 16u}, level), m2 = MipExtent({64u, 64u, 1u}, level);
        std::printf("  %5u   %2u x %2u x %2u   %2u x %2u, 16 layers\n", level, m3.width, m3.height, m3.depth, m2.width, m2.height);
    }
    auto memoryOf = [&](VkImageType t, uint32_t depth, uint32_t layers) {
        ImageDesc x = Shape(t, 64u, 64u, depth, layers, 7u, 0u);
        const VkImageCreateInfo ci = MakeImageCreateInfo(x);
        VkImage im = VK_NULL_HANDLE;
        REQUIRE(vkCreateImage(d, &ci, nullptr, &im) == VK_SUCCESS);
        VkMemoryRequirements r{};
        vkGetImageMemoryRequirements(d, im, &r);
        vkDestroyImage(d, im, nullptr);
        return r.size;
    };
    const VkDeviceSize m3 = memoryOf(VK_IMAGE_TYPE_3D, 16u, 1u), m2 = memoryOf(VK_IMAGE_TYPE_2D, 1u, 16u);
    std::printf("  memory, R8G8B8A8_UNORM: the 3D image %llu bytes, the array %llu\n  (level 0 alone is %u bytes)\n", (unsigned long long)m3, (unsigned long long)m2, 64u * 64u * 16u * 4u);
    uint64_t t3 = 0, t2 = 0;
    for (uint32_t level = 0u; level < 7u; ++level) {
        const VkExtent3D e3 = MipExtent({64u, 64u, 16u}, level), e2 = MipExtent({64u, 64u, 1u}, level);
        t3 += uint64_t(e3.width) * e3.height * e3.depth * 4u;
        t2 += uint64_t(e2.width) * e2.height * 16u * 4u;
    }
    std::printf("  the texels of every level, worked out:\n    the 3D image %llu bytes, %.3f times level 0; the array %llu, %.3f times\n",
                (unsigned long long)t3, double(t3) / 262144.0, (unsigned long long)t2, double(t2) / 262144.0);

    std::printf("== each rule broken, through plain vkCreateImageView\n");
    std::printf("   (ours: ImageViewProblems; every view was made: VK_SUCCESS unless a result is shown)\n");
    std::printf("  %-42s %-18s %s\n", "the view", "ours", "the validation layer");
    DeviceFeatures noCubeArrays = kit->gpu.device.EnabledFeatures();
    struct Case { const char* what; ImageDesc image; ImageViewDesc view; bool withoutCubeArrays; };
    const VkImageCreateFlags cube = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT, slices = VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT;
    const Case cases[] = {
        {"3D view of a 2D image", Shape(VK_IMAGE_TYPE_2D, 8, 8, 1, 1, 1, 0), V(VK_IMAGE_VIEW_TYPE_3D, 0, 1, 0, 1), false},
        {"CUBE view, image not cube-compatible", Shape(VK_IMAGE_TYPE_2D, 8, 8, 1, 6, 1, 0), V(VK_IMAGE_VIEW_TYPE_CUBE, 0, 1, 0, 6), false},
        {"CUBE view of 5 layers", Shape(VK_IMAGE_TYPE_2D, 8, 8, 1, 6, 1, cube), V(VK_IMAGE_VIEW_TYPE_CUBE, 0, 1, 0, 5), false},
        {"CUBE_ARRAY view of 9 layers", Shape(VK_IMAGE_TYPE_2D, 8, 8, 1, 12, 1, cube), V(VK_IMAGE_VIEW_TYPE_CUBE_ARRAY, 0, 1, 0, 9), false},
        {"CUBE_ARRAY view, no imageCubeArray", Shape(VK_IMAGE_TYPE_2D, 8, 8, 1, 12, 1, cube), V(VK_IMAGE_VIEW_TYPE_CUBE_ARRAY, 0, 1, 0, 12), true},
        {"2D view of slice 0 of a 3D image, no flag", Shape(VK_IMAGE_TYPE_3D, 8, 8, 4, 1, 1, 0), V(VK_IMAGE_VIEW_TYPE_2D, 0, 1, 0, 1), false},
        {"2D view of slice 1 of a 3D image, no flag", Shape(VK_IMAGE_TYPE_3D, 8, 8, 4, 1, 1, 0), V(VK_IMAGE_VIEW_TYPE_2D, 0, 1, 1, 1), false},
        {"2D_ARRAY view of a 3D image, no flag", Shape(VK_IMAGE_TYPE_3D, 8, 8, 4, 1, 1, 0), V(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 0, 1, 0, 1), false},
        {"2D_ARRAY view of 3D slices, 2 levels", Shape(VK_IMAGE_TYPE_3D, 8, 8, 4, 1, 3, slices), V(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 0, 2, 0, 2), false},
        {"2D view of a 1-level 3D image, all levels", Shape(VK_IMAGE_TYPE_3D, 8, 8, 4, 1, 1, slices), V(VK_IMAGE_VIEW_TYPE_2D, 0, VK_REMAINING_MIP_LEVELS, 0, 1), false},
        {"2D view of slice 4 of 4", Shape(VK_IMAGE_TYPE_3D, 8, 8, 4, 1, 3, slices), V(VK_IMAGE_VIEW_TYPE_2D, 0, 1, 4, 1), false},
        {"slices 1 and 2 at level 1 (of 2)", Shape(VK_IMAGE_TYPE_3D, 8, 8, 4, 1, 3, slices), V(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 1, 1, 1, 2), false},
        {"first level 3 of 3", Shape(VK_IMAGE_TYPE_2D, 8, 8, 1, 4, 3, 0), V(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 3, 1, 0, 4), false},
        {"first level 3 of 3, all the rest", Shape(VK_IMAGE_TYPE_2D, 8, 8, 1, 4, 3, 0), V(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 3, VK_REMAINING_MIP_LEVELS, 0, 4), false},
        {"levels 1 to 3 of 3", Shape(VK_IMAGE_TYPE_2D, 8, 8, 1, 4, 3, 0), V(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 1, 3, 0, 4), false},
        {"first layer 4 of 4", Shape(VK_IMAGE_TYPE_2D, 8, 8, 1, 4, 1, 0), V(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 0, 1, 4, 1), false},
        {"first layer 4 of 4, all the rest", Shape(VK_IMAGE_TYPE_2D, 8, 8, 1, 4, 1, 0), V(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 0, 1, 4, VK_REMAINING_ARRAY_LAYERS), false},
        {"CUBE_ARRAY from layer 12 of 12, the rest", Shape(VK_IMAGE_TYPE_2D, 8, 8, 1, 12, 1, cube), V(VK_IMAGE_VIEW_TYPE_CUBE_ARRAY, 0, 1, 12, VK_REMAINING_ARRAY_LAYERS), false},
        {"layers 2 to 4 of 4", Shape(VK_IMAGE_TYPE_2D, 8, 8, 1, 4, 1, 0), V(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 0, 1, 2, 3), false},
        {"2D view of 2 layers", Shape(VK_IMAGE_TYPE_2D, 8, 8, 1, 4, 1, 0), V(VK_IMAGE_VIEW_TYPE_2D, 0, 1, 0, 2), false},
        {"CUBE view of a 4-sample image of 6 layers", Shape(VK_IMAGE_TYPE_2D, 8, 8, 1, 6, 1, 0, VK_SAMPLE_COUNT_4_BIT), V(VK_IMAGE_VIEW_TYPE_CUBE, 0, 1, 0, 6), false},
        {"SRGB view, image not mutable", Shape(VK_IMAGE_TYPE_2D, 8, 8, 1, 1, 1, 0), V(VK_IMAGE_VIEW_TYPE_2D, 0, 1, 0, 1, VK_FORMAT_R8G8B8A8_SRGB), false},
    };
    for (const Case& c : cases) {
        DeviceFeatures f = noCubeArrays;
        if (c.withoutCubeArrays) f.imageCubeArray = false;
        const std::string ours = Ours(ImageViewProblems(c.image, c.view, f));
        std::unique_ptr<FRG::Test::Kit> plain;
        if (c.withoutCubeArrays) plain = FRG::Test::MakeKit();   // the layer judges against the device's own features
        FRG::Test::Kit& k = c.withoutCubeArrays ? *plain : *kit;
        const VkDevice dev = k.gpu.device.Handle();
        gSink->Clear();
        const VkImageCreateInfo ci = MakeImageCreateInfo(c.image);
        VkImage im = VK_NULL_HANDLE;
        const VkResult ri = vkCreateImage(dev, &ci, nullptr, &im);
        const std::string imageVuids = Vuids();
        if (ri != VK_SUCCESS) { std::printf("  %-42s image refused: %d\n", c.what, int(ri)); continue; }
        VkMemoryRequirements r{};
        vkGetImageMemoryRequirements(dev, im, &r);
        auto memory = k.allocator->Allocate(r.size, r.alignment, r.memoryTypeBits, MemoryUsage::DeviceLocal);
        REQUIRE(memory);
        vkBindImageMemory(dev, im, memory->memory, memory->offset);
        gSink->Clear();
        const VkImageViewCreateInfo vi = MakeViewCreateInfo(im, c.image, c.view);
        VkImageView v = VK_NULL_HANDLE;
        const VkResult rv = vkCreateImageView(dev, &vi, nullptr, &v);
        const std::string layer = LayerShort(Vuids()) + (imageVuids == "nothing" ? "" : " (the image itself: " + LayerShort(imageVuids) + ")") +
                                  (rv == VK_SUCCESS ? "" : ", result " + std::to_string(int(rv)));
        if (v) vkDestroyImageView(dev, v, nullptr);
        vkDestroyImage(dev, im, nullptr);
        k.allocator->Free(*memory);
        std::printf("  %-42s %-18s %s\n", c.what, ours.c_str(), layer.c_str());
    }

    // Sampling: each kind of image, filled by copies and read by a compute shader (Test48Spirv.hpp).
    auto texture = [&](const ImageDesc& shape, const std::vector<uint8_t>& bytes, const std::vector<VkBufferImageCopy>& regions, VkImageViewType viewType) {
        ImageBuilder b;
        b.SetType(shape.type).SetExtent(shape.extent.width, shape.extent.height, shape.depth).SetFormat(VK_FORMAT_R8_UNORM)
            .SetArrayLayers(shape.arrayLayers).AddFlags(shape.flags).SetViewType(viewType)
            .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
        auto image = b.Build(kit->gpu.device, *kit->allocator);
        REQUIRE(image);
        Buffer staging = FRG::Test::MakeBuffer(*kit, bytes.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
        std::memcpy(staging.MappedData(), bytes.data(), bytes.size());
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdCopyBufferToImage(cb, staging.Handle(), image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, uint32_t(regions.size()), regions.data());
            TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        });
        return std::move(image).Value();
    };
    auto sample = [&](std::span<const uint32_t> spirv, VkImageView view, Filter filter, size_t count) {
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT)
                          .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(kit->gpu.device);
        auto sets = DescriptorAllocator::Create(kit->gpu.device);
        auto sampler = SamplerBuilder().SetFilter(filter).SetMipmapMode(MipmapMode::Nearest).SetAddressMode(AddressMode::ClampToEdge).Build(kit->gpu.device);
        REQUIRE((layout && sets && sampler));
        auto set = sets->Allocate(*layout);
        REQUIRE(set);
        const FRG::Test::RawCompute compute(d, spirv, layout->Handle());
        Buffer out = FRG::Test::MakeBuffer(*kit, count * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
        {   // -1 in every value first: a value still -1 afterwards (-255.0 printed) is one no shader wrote
            const std::vector<float> unwritten(count, -1.0f);
            std::memcpy(out.MappedData(), unwritten.data(), count * 4u);
            REQUIRE(out.Flush());
        }
        DescriptorWriter().WriteImage(0u, view, sampler->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
            .WriteBuffer(1u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(kit->gpu.device, *set);
        compute.Dispatch(*kit, *set, 1u);
        std::vector<float> v(count);
        std::memcpy(v.data(), out.MappedData(), count * 4u);
        std::string t;
        for (float x : v) { char b[16]; std::snprintf(b, sizeof b, " %5.1f", x * 255.0f); t += b; }
        return t;
    };
    gSink->Clear();
    std::printf("== sampled from R8_UNORM images by a compute shader, the values as numbers of 255\n");
    {
        const ImageDesc s1 = Shape(VK_IMAGE_TYPE_1D, 4, 1, 1, 1, 1, 0, VK_SAMPLE_COUNT_1_BIT, VK_FORMAT_R8_UNORM);
        Image im = texture(s1, {10, 70, 130, 250}, {MakeBufferImageCopy(s1, 0, 0, 1)}, VK_IMAGE_VIEW_TYPE_1D);
        std::printf("  1D, 4 texels 10 70 130 250, at their centres, nearest: %s\n", sample(test48::k_s1d_comp, im.View(), Filter::Nearest, 4).c_str());
    }
    {
        const ImageDesc sa = Shape(VK_IMAGE_TYPE_2D, 2, 2, 1, 4, 1, 0, VK_SAMPLE_COUNT_1_BIT, VK_FORMAT_R8_UNORM);
        std::vector<uint8_t> bytes; std::vector<VkBufferImageCopy> regions; const uint8_t val[4] = {20, 80, 140, 200};
        for (uint32_t layer = 0; layer < 4; ++layer) { regions.push_back(MakeBufferImageCopy(sa, 0, layer, 1, bytes.size())); bytes.insert(bytes.end(), 4, val[layer]); }
        Image im = texture(sa, bytes, regions, VK_IMAGE_VIEW_TYPE_2D_ARRAY);
        std::printf("  2D array, layers 20 80 140 200, linear\n");
        std::printf("    at layers 0, 1, 2, 3, then 1.4, 1.5, 1.6, 2.5:\n     %s\n", sample(test48::k_s2darray_comp, im.View(), Filter::Linear, 8).c_str());
        auto layer2 = ImageView::Create(kit->gpu.device, im.Handle(), sa, V(VK_IMAGE_VIEW_TYPE_2D, 0, 1, 2, 1));
        REQUIRE(layer2);
        std::printf("    a 2D view of layer 2 alone: %s\n", sample(test48::k_s2d_comp, layer2->Handle(), Filter::Linear, 1).c_str());
    }
    {
        const ImageDesc s3 = Shape(VK_IMAGE_TYPE_3D, 2, 2, 4, 1, 1, VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT, VK_SAMPLE_COUNT_1_BIT, VK_FORMAT_R8_UNORM);
        std::vector<uint8_t> bytes; const uint8_t val[4] = {20, 80, 140, 200};
        for (uint32_t slice = 0; slice < 4; ++slice) bytes.insert(bytes.end(), 4, val[slice]);
        Image im = texture(s3, bytes, {MakeBufferImageCopy(s3, 0, 0, 1)}, VK_IMAGE_VIEW_TYPE_3D);
        std::printf("  3D, slices 20 80 140 200, linear\n");
        std::printf("    at the slices' centres, then depths 0.5 and 0.4375:\n     %s\n", sample(test48::k_s3d_comp, im.View(), Filter::Linear, 6).c_str());
        std::printf("    validation: %s\n", Vuids().c_str());
        auto slice2 = ImageView::Create(kit->gpu.device, im.Handle(), s3, V(VK_IMAGE_VIEW_TYPE_2D, 0, 1, 2, 1));
        REQUIRE(slice2);
        const std::string v = sample(test48::k_s2d_comp, slice2->Handle(), Filter::Linear, 1);
        std::printf("    a 2D view of slice 2, sampled: %s\n    validation:\n", v.c_str());
        const std::string all = Vuids();
        for (size_t a = 0; a < all.size();) { size_t b = all.find(' ', a); if (b == std::string::npos) b = all.size(); std::printf("      %s\n", all.substr(a, b - a).c_str()); a = b + 1; }
    }
    {
        const ImageDesc sc = Shape(VK_IMAGE_TYPE_2D, 2, 2, 1, 12, 1, VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT, VK_SAMPLE_COUNT_1_BIT, VK_FORMAT_R8_UNORM);
        std::vector<uint8_t> bytes;
        for (uint32_t layer = 0; layer < 12; ++layer) bytes.insert(bytes.end(), 4, uint8_t(10 + 20 * layer));
        Image im = texture(sc, bytes, {MakeBufferImageCopy(sc, 0, 0, 12)}, VK_IMAGE_VIEW_TYPE_CUBE_ARRAY);
        std::printf("  cube array, layers 10 30 ... 230, nearest\n");
        std::printf("    cube 0 then cube 1, faces +X -X +Y -Y +Z -Z:\n     %s\n", sample(test48::k_scubearray_comp, im.View(), Filter::Nearest, 12).c_str());
    }
    std::printf("  validation: %s\n", Vuids().c_str());
}

// A view of no mip levels: run by make.py (-tc) in a process of its own, so that a crash in that call cannot stop the rest.
TEST_CASE("Lesson 48 measurements: a view of no mip levels")
{
    FRG_REQUIRE_GPU();
    auto kit = FRG::Test::MakeKit();
    const VkDevice d = kit->gpu.device.Handle();
    const ImageDesc image = Shape(VK_IMAGE_TYPE_2D, 8, 8, 1, 4, 3, 0);
    const ImageViewDesc view = V(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 0, 0, 0, 4);
    std::printf("== a 2D_ARRAY view of no mip levels (levelCount 0), through plain vkCreateImageView\n");
    std::printf("  ours: %s\n", Ours(ImageViewProblems(image, view, kit->gpu.device.EnabledFeatures())).c_str());
    std::fflush(stdout);
    auto image0 = ImageBuilder().SetExtent(8, 8).SetArrayLayers(4).SetMipLevels(3).AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT).Build(kit->gpu.device, *kit->allocator);
    REQUIRE(image0);
    const VkImageViewCreateInfo vi = MakeViewCreateInfo(image0->Handle(), image, view);
    VkImageView v = VK_NULL_HANDLE;
    const VkResult r = vkCreateImageView(d, &vi, nullptr, &v);
    std::printf("  vkCreateImageView returned %d\n", int(r));
    if (v) vkDestroyImageView(d, v, nullptr);
}
