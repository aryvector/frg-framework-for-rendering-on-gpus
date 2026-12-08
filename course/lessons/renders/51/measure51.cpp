// Lesson 51's measurements on the course's GPU, built against the reference engine (make.py): sizes in blocks and bytes;
// the compressed families the GPU has, and which features its compressed formats have; random BC1 blocks sampled by a
// compute shader beside DecodeBc1Block; and copies that break the block rules, through plain vkCmdCopyBufferToImage,
// with what the validation layer says beside CopyRegionProblems. The device is the test kit's (FRG::Test::MakeKit), whose
// messenger returns VK_TRUE (tests/GpuDevice.hpp, StopReportedCalls): a call the layer reports stops in the layer.
// Not in your copy: the reference engine and make.py, which build and run this file; make.out is what it printed.
#include "TestSupport.hpp"
#include "GpuKit.hpp"
#include "RawCompute.hpp"
#include "Test51Spirv.hpp"
#include <Formats/Compressed.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Formats/FormatSupport.hpp>
#include <Resources/ImageView.hpp>
#include <Core/Log.hpp>
#include <Resources/Sampler.hpp>
#include <Core/VkNames.hpp>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>
#include <regex>
#include <string>
#include <vector>
using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Formats;
using namespace FRG::Descriptors;

namespace {
std::string Vuids(MemorySink& sink)
{
    static const std::regex vuid("VUID-[A-Za-z0-9]+-[A-Za-z0-9]+-[0-9]+");
    std::string out;
    for (const auto& r : sink.Records())
        for (auto it = std::sregex_iterator(r.message.begin(), r.message.end(), vuid); it != std::sregex_iterator(); ++it) {
            const std::string s = it->str(), n = s.substr(s.rfind('-') + 1);
            if (out.find(n) == std::string::npos) out += (out.empty() ? "" : " ") + n;
        }
    sink.Clear();
    return out.empty() ? "nothing" : out;
}
std::string Ours(const std::vector<std::string>& p)
{
    std::string out;
    for (const std::string& s : p) { const size_t a = s.rfind('-'); out += (out.empty() ? "" : " ") + s.substr(a + 1, s.size() - a - 2); }
    return out.empty() ? "none" : out;
}
ImageDesc Bc1(uint32_t w, uint32_t h, uint32_t levels = 1u, VkFormat f = VK_FORMAT_BC1_RGBA_UNORM_BLOCK)
{
    ImageDesc d; d.format = f; d.extent = {w, h}; d.mipLevels = levels;
    d.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    return d;
}
} // namespace

TEST_CASE("Lesson 51 measurements")
{
    FRG_REQUIRE_GPU();
    std::printf("== one level of 1000 x 600, and its whole mip chain, tightly packed\n");
    std::printf("  %-22s %6s %11s %11s %15s\n", "format", "block", "level 0", "all levels", "level 0 ratio");
    const uint64_t rgba = LevelBytes(*FindFormat(VK_FORMAT_R8G8B8A8_UNORM), {1000u, 600u, 1u});
    for (VkFormat f : {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_BC1_RGB_UNORM_BLOCK, VK_FORMAT_BC7_UNORM_BLOCK, VK_FORMAT_ASTC_8x8_UNORM_BLOCK,
                       VK_FORMAT_ASTC_12x12_UNORM_BLOCK}) {
        const FormatInfo& fi = *FindFormat(f);
        ImageDesc d; d.format = f; d.extent = {1000u, 600u}; d.mipLevels = 10u;
        const uint64_t level = LevelBytes(fi, {1000u, 600u, 1u});
        const std::string block = std::to_string(fi.blockExtent.width) + "x" + std::to_string(fi.blockExtent.height) + " " + std::to_string(fi.blockBytes);
        std::printf("  %-22s %6s %11llu %11llu %13.2f:1\n", std::string(NameOf(f).substr(10)).c_str(), block.c_str(), (unsigned long long)level,
                    (unsigned long long)*ImageBytes(d), double(rgba) / double(level));
    }
    {
        const FormatInfo& bc1 = *FindFormat(VK_FORMAT_BC1_RGB_UNORM_BLOCK);
        std::printf("  BC1's mip chain of 16 x 16, level by level:\n");
        for (uint32_t l = 0; l < 5u; ++l) {
            const VkExtent3D e = MipExtent({16u, 16u, 1u}, l), b = BlockCount(bc1, e);
            std::printf("    level %u, %2u x %2u: %u x %u blocks, %3llu bytes\n", l, e.width, e.height, b.width, b.height, (unsigned long long)LevelBytes(bc1, e));
        }
    }

    auto sink = std::make_shared<MemorySink>();
    Log::AddSink(sink);
    auto kit = FRG::Test::MakeKit();
    const VkPhysicalDevice physical = kit->gpu.device.PhysicalHandle();
    std::printf("== the compressed families on the course's GPU (HasFamily)\n");
    std::printf("   (the three features: SAMPLED_IMAGE, BLIT_SRC and SAMPLED_IMAGE_FILTER_LINEAR, optimal tiling)\n");
    const VkFormatFeatureFlags2 three = VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_2_BLIT_SRC_BIT |
                                        VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
    for (auto [family, name] : {std::pair{CompressionFamily::Bc, "BC"}, std::pair{CompressionFamily::EtcEac, "ETC2 and EAC"},
                                std::pair{CompressionFamily::AstcLdr, "ASTC LDR"}}) {
        uint32_t all = 0u, any = 0u;
        const auto formats = FamilyFormats(family);
        for (VkFormat f : formats) {
            const VkFormatFeatureFlags2 have = QueryFormatFeatures(physical, f).optimal & three;
            all += have == three;
            any += have != 0u;
        }
        std::printf("  %-13s %2zu formats, %2u with all three, %2u with any: %s\n", name, formats.size(), all, any,
                    HasFamily(physical, family) ? "the family" : "not the family");
    }
    {
        uint32_t compressed = 0u, blitDst = 0u;
        for (const FormatInfo& fi : AllFormats())
            if (fi.compressed) {
                ++compressed;
                blitDst += (QueryFormatFeatures(physical, fi.format).optimal & VK_FORMAT_FEATURE_2_BLIT_DST_BIT) != 0u;
            }
        std::printf("  BC1_RGBA_UNORM_BLOCK, optimal tiling:\n    %s\n",
                    FormatFeatureNames(QueryFormatFeatures(physical, VK_FORMAT_BC1_RGBA_UNORM_BLOCK).optimal).c_str());
        std::printf("  BLIT_DST, optimal tiling: %u of the table's %u compressed formats\n", blitDst, compressed);
    }

    // The blocks: the odd ones made three-colour (color0 <= color1), the even ones left as they come.
    auto makeBlocks = []() {
        std::mt19937 random(51u);
        std::vector<std::array<std::byte, 8>> blocks(64);
        uint32_t threeColour = 0u;
        for (size_t i = 0; i < blocks.size(); ++i) {
            std::array<uint8_t, 16> codes{};
            for (auto& c : codes) c = uint8_t(random() & 3u);
            uint16_t c0 = uint16_t(random()), c1 = uint16_t(random());
            if (i % 2u == 1u && c0 > c1) std::swap(c0, c1);   // the odd ones three colours and black
            threeColour += c0 <= c1;
            blocks[i] = PackBc1Block(c0, c1, codes);
        }
        return std::pair{blocks, threeColour};
    };
    std::printf("== 64 random BC1 blocks (an image of 32 x 32), %u of them three-colour,\n   sampled by texelFetch beside DecodeBc1Block\n",
                makeBlocks().second);
    {
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT)
                          .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(kit->gpu.device);
        auto sets = DescriptorAllocator::Create(kit->gpu.device);
        auto sampler = SamplerBuilder().SetFilter(Filter::Nearest).SetMipmapMode(MipmapMode::Nearest).Build(kit->gpu.device);
        REQUIRE((layout && sets && sampler));
        const FRG::Test::RawCompute fetch(kit->gpu.device.Handle(), test51::k_fetchall_comp, layout->Handle());
        for (VkFormat format : {VK_FORMAT_BC1_RGB_UNORM_BLOCK, VK_FORMAT_BC1_RGBA_UNORM_BLOCK}) {
            const bool alpha = format == VK_FORMAT_BC1_RGBA_UNORM_BLOCK;
            const std::vector<std::array<std::byte, 8>> blocks = makeBlocks().first;
            const ImageDesc shape = Bc1(32u, 32u, 1u, format);
            auto image = ImageBuilder().SetExtent(32u, 32u).SetFormat(format).AddUsage(shape.usage).Build(kit->gpu.device, *kit->allocator);
            REQUIRE(image);
            Buffer staging = FRG::Test::MakeBuffer(*kit, 64u * 8u, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
            std::memcpy(staging.MappedData(), blocks.data(), 64u * 8u);
            const VkBufferImageCopy copy = MakeBufferImageCopy(shape, 0u, 0u, 1u);
            FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
                TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
                vkCmdCopyBufferToImage(cb, staging.Handle(), image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &copy);
                TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            });
            auto set = sets->Allocate(*layout);
            REQUIRE(set);
            Buffer out = FRG::Test::MakeBuffer(*kit, 1024u * 16u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
            DescriptorWriter().WriteImage(0u, image->View(), sampler->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
                .WriteBuffer(1u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(kit->gpu.device, *set);
            fetch.Dispatch(*kit, *set, 1u);
            std::vector<float> read(1024u * 4u);
            std::memcpy(read.data(), out.MappedData(), read.size() * 4u);
            double worst = 0.0, worstAlpha = 0.0;
            uint32_t exact = 0u, eightBit = 0u, overOne = 0u, values = 0u, alphaSame = 0u;
            for (uint32_t b = 0; b < 64u; ++b) {
                const auto texels = DecodeBc1Block(blocks[b], alpha);
                for (uint32_t t = 0; t < 16u; ++t) {
                    const uint32_t x = (b % 8u) * 4u + t % 4u, y = (b / 8u) * 4u + t / 4u;
                    const float* got = &read[(y * 32u + x) * 4u];
                    for (int k = 0; k < 3; ++k) {
                        const double d = std::abs(double(got[k]) - texels[t].rgba[k]);
                        worst = std::max(worst, d);
                        exact += d < 1e-6; ++values;
                        overOne += d > 1.0 / 255.0 + 1e-9;
                        eightBit += std::abs(double(got[k]) * 255.0 - std::round(double(got[k]) * 255.0)) < 1e-3;
                    }
                    worstAlpha = std::max(worstAlpha, std::abs(double(got[3]) - texels[t].rgba[3]));
                    alphaSame += double(got[3]) == texels[t].rgba[3];
                }
            }
            std::printf("  %s, R, G and B: within 1e-6 of DecodeBc1Block %u of %u\n", std::string(NameOf(format).substr(10)).c_str(), exact, values);
            std::printf("    at most %.4f apart (%.3f of 1/255), more than 1/255 apart %u;\n    alpha exactly DecodeBc1Block's %u of %u, at most %g apart\n",
                        worst, worst * 255.0, overOne, alphaSame, 64u * 16u, worstAlpha);
            std::printf("    each value read a whole number of 1/255: %u of %u\n", eightBit, values);
        }
    }

    std::printf("== copies into a BC1 image of 16 x 16, through plain vkCmdCopyBufferToImage\n");
    {
        uint32_t count = 0u;
        vkEnumerateInstanceLayerProperties(&count, nullptr);
        std::vector<VkLayerProperties> layers(count);
        vkEnumerateInstanceLayerProperties(&count, layers.data());
        for (const VkLayerProperties& l : layers)
            if (std::strcmp(l.layerName, "VK_LAYER_KHRONOS_validation") == 0)
                std::printf("  the validation layer the loader finds: %s %u.%u.%u\n", l.layerName, VK_API_VERSION_MAJOR(l.specVersion),
                            VK_API_VERSION_MINOR(l.specVersion), VK_API_VERSION_PATCH(l.specVersion));
    }
    std::printf("  %-40s %-15s %s\n", "the region", "ours", "the validation layer");
    struct Case { const char* what; ImageDesc image; VkBufferImageCopy region; };
    auto region = [](int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t rowLength = 0u, VkDeviceSize offset = 0u) {
        VkBufferImageCopy r{};
        r.bufferOffset = offset; r.bufferRowLength = rowLength;
        r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        r.imageOffset = {x, y, 0}; r.imageExtent = {w, h, 1u};
        return r;
    };
    const Case cases[] = {
        {"the whole level", Bc1(16u, 16u), region(0, 0, 16u, 16u)},
        {"one block, at (4, 4)", Bc1(16u, 16u), region(4, 4, 4u, 4u)},
        {"at x 2", Bc1(16u, 16u), region(2, 0, 4u, 4u)},
        {"6 x 4, not to the edge", Bc1(16u, 16u), region(0, 0, 6u, 4u)},
        {"bufferRowLength 6", Bc1(16u, 16u), region(0, 0, 4u, 4u, 6u)},
        {"bufferOffset 4", Bc1(16u, 16u), region(0, 0, 4u, 4u, 0u, 4u)},
        {"an image of 10 x 10, the whole level", Bc1(10u, 10u), region(0, 0, 10u, 10u)},
        {"an image of 10 x 10, from (8, 8), 2 x 2", Bc1(10u, 10u), region(8, 8, 2u, 2u)},
        {"an image of 10 x 10, 6 x 6", Bc1(10u, 10u), region(0, 0, 6u, 6u)},
    };
    const VkDevice device = kit->gpu.device.Handle();
    for (const Case& c : cases) {
        const std::string ours = Ours(CopyRegionProblems(c.image, c.region));
        auto image = ImageBuilder().SetExtent(c.image.extent.width, c.image.extent.height).SetFormat(c.image.format).AddUsage(c.image.usage)
                         .Build(kit->gpu.device, *kit->allocator);
        REQUIRE(image);
        Buffer staging = FRG::Test::MakeBuffer(*kit, 4096u, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
        sink->Clear();
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdCopyBufferToImage(cb, staging.Handle(), image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &c.region);
        });
        std::printf("  %-40s %-15s %s\n", c.what, ours.c_str(), Vuids(*sink).c_str());
    }
    (void)device;
    Log::ClearSinks();
}
