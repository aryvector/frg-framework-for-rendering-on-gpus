// Lesson 49's measurements on the course's GPU, built against the reference engine (make.py): formats from the table;
// the conversions at their edges; how the GPU rounds a float into UNORM, SNORM and half-float bytes when it clears, beside
// FloatToUnorm, FloatToSnorm and FloatToSmallFloat; what a shader reads from UNORM bytes; and a depth image's bytes.
// Not in your copy: the reference engine and make.py, which build and run this file; make.out is what it printed.
#include "TestSupport.hpp"
#include "GpuKit.hpp"
#include "RawCompute.hpp"
#include "Test49Spirv.hpp"
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Formats/Formats.hpp>
#include <Resources/ImageView.hpp>
#include <Resources/Sampler.hpp>
#include <Core/VkNames.hpp>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>
#include <vector>
using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Formats;
using namespace FRG::Descriptors;

namespace {
const char* Kind(NumericFormat n)
{
    switch (n) {
    case NumericFormat::Unorm: return "UNORM"; case NumericFormat::Snorm: return "SNORM"; case NumericFormat::Uscaled: return "USCALED";
    case NumericFormat::Sscaled: return "SSCALED"; case NumericFormat::Uint: return "UINT"; case NumericFormat::Sint: return "SINT";
    case NumericFormat::Ufloat: return "UFLOAT"; case NumericFormat::Sfloat: return "SFLOAT"; case NumericFormat::Srgb: return "SRGB";
    }
    return "?";
}
// Clears a 1 x 1 image of `format` to each value (one clear and one copy each) and returns the bytes the GPU stored.
std::vector<std::vector<std::byte>> Clears(FRG::Test::Kit& kit, VkFormat format, const std::vector<VkClearColorValue>& values)
{
    const FormatInfo& f = *FindFormat(format);
    auto image = ImageBuilder().SetExtent(1u, 1u).SetFormat(format).AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                     .Build(kit.gpu.device, *kit.allocator);
    REQUIRE(image);
    Buffer out = FRG::Test::MakeBuffer(kit, values.size() * f.blockBytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
    ImageDesc shape; shape.extent = {1u, 1u}; shape.format = format;
    FRG::Test::Run(kit, [&](VkCommandBuffer cb) {
        TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        for (size_t k = 0; k < values.size(); ++k) {
            vkCmdClearColorImage(cb, image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &values[k], 1u, &all);
            TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            const VkBufferImageCopy copy = MakeBufferImageCopy(shape, 0u, 0u, 1u, k * f.blockBytes);
            vkCmdCopyImageToBuffer(cb, image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.Handle(), 1u, &copy);
            TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        }
        RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });
    std::vector<std::vector<std::byte>> got(values.size(), std::vector<std::byte>(f.blockBytes));
    for (size_t k = 0; k < values.size(); ++k) std::memcpy(got[k].data(), static_cast<const std::byte*>(out.MappedData()) + k * f.blockBytes, f.blockBytes);
    return got;
}
uint32_t Le(const std::vector<std::byte>& b) { uint32_t v = 0; for (size_t i = 0; i < b.size(); ++i) v |= uint32_t(std::to_integer<uint8_t>(b[i])) << (8u * i); return v; }
} // namespace

TEST_CASE("Lesson 49 measurements")
{
    FRG_REQUIRE_GPU();
    std::printf("== a few formats, as the table (FormatTable.hpp, from vk.xml) has them\n");
    std::printf("  %-26s %5s %6s  components, first to last\n", "format", "bytes", "packed");
    for (VkFormat v : {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_B8G8R8A8_SRGB, VK_FORMAT_R16G16_SFLOAT, VK_FORMAT_A2B10G10R10_UNORM_PACK32,
                       VK_FORMAT_R5G6B5_UNORM_PACK16, VK_FORMAT_B10G11R11_UFLOAT_PACK32, VK_FORMAT_R32_SINT, VK_FORMAT_X8_D24_UNORM_PACK32,
                       VK_FORMAT_D24_UNORM_S8_UINT, VK_FORMAT_BC1_RGB_UNORM_BLOCK}) {
        const FormatInfo& f = *FindFormat(v);
        std::string comps;
        for (uint32_t i = 0; i < f.componentCount; ++i)
            comps += (i ? " " : "") + std::string(1, f.components[i].name) + std::to_string(f.components[i].bits) + " " + Kind(f.components[i].numeric);
        if (f.compressed) comps = "compressed, a block of " + std::to_string(f.blockExtent.width) + " x " + std::to_string(f.blockExtent.height);
        std::printf("  %-26s %5u %6s  %s\n", std::string(f.name.substr(10)).c_str(), f.blockBytes, f.packedBits ? std::to_string(f.packedBits).c_str() : "no", comps.c_str());
    }
    uint32_t covered = 0u, all = 0u;
    for (const FormatInfo& f : AllFormats()) { ++all; covered += bool(DecodeTexel(f.format, std::vector<std::byte>(f.blockBytes, std::byte{0}))); }
    std::printf("  the table has %u formats; DecodeTexel covers %u of them\n", all, covered);

    std::printf("== the conversions at their edges\n");
    std::printf("  UNORM 8: 128 reads as %.6f; 0.5 writes as %u (0.5 x 255 = 127.5)\n", UnormToFloat(128u, 8u), FloatToUnorm(0.5f, 8u));
    std::printf("  SNORM 8: -128 and -127 read as %.1f and %.1f; -1.0 writes as %d\n", SnormToFloat(-128, 8u), SnormToFloat(-127, 8u), FloatToSnorm(-1.0f, 8u));
    std::printf("  half: 0x3C00 is %g; 0x7BFF, the largest, %g; 0x0001, the smallest, %g\n", SmallFloatToFloat(0x3C00u, 5u, 10u, true),
                SmallFloatToFloat(0x7BFFu, 5u, 10u, true), SmallFloatToFloat(0x0001u, 5u, 10u, true));
    std::printf("  half: 0.1 writes as 0x%04X, which reads %.8f\n", FloatToSmallFloat(0.1f, 5u, 10u, true),
                SmallFloatToFloat(FloatToSmallFloat(0.1f, 5u, 10u, true), 5u, 10u, true));

    auto kit = FRG::Test::MakeKit();
    std::printf("== the GPU clearing a 1 x 1 image to 2000 random floats, beside this lesson's\n   conversions\n");
    std::mt19937 random(49u);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f), signedUnit(-1.0f, 1.0f), wide(-70000.0f, 70000.0f);
    struct Case { VkFormat format; int kind; };   // 0 unorm, 1 snorm, 2 half
    for (const Case& c : {Case{VK_FORMAT_R8_UNORM, 0}, Case{VK_FORMAT_R16_UNORM, 0}, Case{VK_FORMAT_R8_SNORM, 1}, Case{VK_FORMAT_R16_SFLOAT, 2}}) {
        std::vector<VkClearColorValue> values(2000);
        for (auto& v : values) v.float32[0] = c.kind == 0 ? unit(random) : c.kind == 1 ? signedUnit(random) : (random() % 2 ? unit(random) : wide(random));
        const auto got = Clears(*kit, c.format, values);
        const uint32_t bits = FindFormat(c.format)->components[0].bits;
        uint32_t same = 0u, oneOff = 0u, more = 0u, towardZero = 0u, kept = 0u;
        for (size_t k = 0; k < values.size(); ++k) {
            const int64_t mine = c.kind == 0 ? int64_t(FloatToUnorm(values[k].float32[0], bits))
                               : c.kind == 1 ? int64_t(FloatToSnorm(values[k].float32[0], bits))
                                             : int64_t(FloatToSmallFloat(values[k].float32[0], 5u, 10u, true));
            int64_t theirs = Le(got[k]);
            int64_t m = mine;
            if (c.kind == 1) { theirs = int64_t(int8_t(theirs)); }
            if (c.kind == 2) { m = mine & 0xFFFF; }
            const int64_t d = std::llabs(theirs - m);
            same += d == 0; oneOff += d == 1; more += d > 1;
            if (c.kind == 2 && d != 0) {
                const float g = SmallFloatToFloat(uint32_t(theirs), 5u, 10u, true), w = SmallFloatToFloat(uint32_t(m), 5u, 10u, true);
                towardZero += std::abs(g) < std::abs(w) || std::isinf(w);
                kept += std::isinf(w) && std::abs(g) == 65504.0f;
            }
        }
        std::printf("  %-12s the same bytes %4u, one step apart %4u, further %u\n", std::string(NameOf(c.format).substr(10)).c_str(), same, oneOff, more);
        if (c.kind == 2) {
            std::printf("    of the %u that differ, the GPU's is nearer 0 in %u\n", oneOff + more, towardZero);
            std::printf("    and %u of them are past 65520: FloatToSmallFloat wrote infinity, the GPU 65504\n", kept);
        }
        if (c.kind == 0) {   // another rule: the product worked in float, and a tie to the even number
            uint32_t agree = 0u;
            const float top = float((1u << bits) - 1u);
            for (size_t k = 0; k < values.size(); ++k)
                agree += uint32_t(std::nearbyint(std::clamp(values[k].float32[0], 0.0f, 1.0f) * top)) == Le(got[k]);
            std::printf("    multiplied in float, a tie to the even number: the same bytes %u\n", agree);
        }
    }
    {
        // Values just either side of a half step: where the specification's "one of the two closest" can differ.
        std::vector<VkClearColorValue> values;
        for (uint32_t k = 0; k < 255; ++k) { VkClearColorValue v{}; v.float32[0] = float((k + 0.5) / 255.0); values.push_back(v); }
        const auto got = Clears(*kit, VK_FORMAT_R8_UNORM, values);
        uint32_t up = 0, down = 0;
        for (uint32_t k = 0; k < 255; ++k) { const uint32_t g = Le(got[k]); up += g == k + 1; down += g == k; }
        std::printf("  R8_UNORM at the floats nearest each half step, (k + 0.5) / 255, k 0 to 254:\n    the GPU rounded up %u, down %u\n", up, down);
        uint32_t mineUp = 0, agree = 0;
        for (uint32_t k = 0; k < 255; ++k) { mineUp += FloatToUnorm(values[k].float32[0], 8u) == k + 1; agree += FloatToUnorm(values[k].float32[0], 8u) == Le(got[k]); }
        std::printf("    FloatToUnorm at the same floats: up %u, down %u; the two agree on %u\n", mineUp, 255 - mineUp, agree);
        uint32_t evenUp = 0, evenAgree = 0;
        for (uint32_t k = 0; k < 255; ++k) {
            const uint32_t e = uint32_t(std::nearbyint(values[k].float32[0] * 255.0f));
            evenUp += e == k + 1; evenAgree += e == Le(got[k]);
        }
        std::printf("    multiplied in float, a tie to the even number: up %u, down %u; agree on %u\n", evenUp, 255 - evenUp, evenAgree);
        uint32_t ties = 0;
        for (uint32_t k = 0; k < 255; ++k) ties += values[k].float32[0] * 255.0f == float(k + 0.5);
        std::printf("    in float, %u of those 255 products are exactly k + 0.5: a tie\n", ties);
    }

    std::printf("== a shader reading R8_UNORM and R8G8B8A8_SRGB bytes (texelFetch), beside DecodeTexel\n");
    {
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT)
                          .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(kit->gpu.device);
        auto sets = DescriptorAllocator::Create(kit->gpu.device);
        auto sampler = SamplerBuilder().SetFilter(Filter::Nearest).SetMipmapMode(MipmapMode::Nearest).Build(kit->gpu.device);
        REQUIRE((layout && sets && sampler));
        const FRG::Test::RawCompute floats(kit->gpu.device.Handle(), test49::k_fetchf_comp, layout->Handle());
        uint32_t exact = 0u;
        float worst = 0.0f;
        for (uint32_t c = 0; c < 256; ++c) {
            auto image = ImageBuilder().SetExtent(1u, 1u).SetFormat(VK_FORMAT_R8_UNORM).AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
                             .Build(kit->gpu.device, *kit->allocator);
            REQUIRE(image);
            Buffer staging = FRG::Test::MakeBuffer(*kit, 1u, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
            const uint8_t byte = uint8_t(c);
            std::memcpy(staging.MappedData(), &byte, 1u);
            ImageDesc shape; shape.extent = {1u, 1u}; shape.format = VK_FORMAT_R8_UNORM;
            const VkBufferImageCopy copy = MakeBufferImageCopy(shape, 0u, 0u, 1u);
            FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
                TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
                vkCmdCopyBufferToImage(cb, staging.Handle(), image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &copy);
                TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            });
            auto set = sets->Allocate(*layout);
            REQUIRE(set);
            Buffer out = FRG::Test::MakeBuffer(*kit, 16u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
            DescriptorWriter().WriteImage(0u, image->View(), sampler->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
                .WriteBuffer(1u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(kit->gpu.device, *set);
            floats.Dispatch(*kit, *set, 1u);
            float read[4];
            std::memcpy(read, out.MappedData(), 16u);
            exact += read[0] == UnormToFloat(c, 8u);
            worst = std::max(worst, std::abs(read[0] - UnormToFloat(c, 8u)));
            if (c == 128u) std::printf("  128 reads as %.9f; UnormToFloat gives %.9f; and G, B, A read %g %g %g\n", read[0], UnormToFloat(128u, 8u), read[1], read[2], read[3]);
        }
        std::printf("  all 256 numbers: the same float %u times, at most %g apart\n", exact, worst);
        // R8G8B8A8_SRGB (the course's GPU makes no R8_SRGB image): what the shader reads of R beside the curve
        // (DecodeTexel), and beside one step of the code there.
        double far = 0.0, ofStep = 0.0;
        for (uint32_t c = 0; c < 256; ++c) {
            auto image = ImageBuilder().SetExtent(1u, 1u).SetFormat(VK_FORMAT_R8G8B8A8_SRGB).AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
                             .Build(kit->gpu.device, *kit->allocator);
            REQUIRE(image);
            Buffer staging = FRG::Test::MakeBuffer(*kit, 4u, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
            const uint8_t byte = uint8_t(c), texel[4] = {byte, 0u, 0u, 255u};
            std::memcpy(staging.MappedData(), texel, 4u);
            ImageDesc shape; shape.extent = {1u, 1u}; shape.format = VK_FORMAT_R8G8B8A8_SRGB;
            const VkBufferImageCopy copy = MakeBufferImageCopy(shape, 0u, 0u, 1u);
            FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
                TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
                vkCmdCopyBufferToImage(cb, staging.Handle(), image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &copy);
                TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            });
            auto set = sets->Allocate(*layout);
            REQUIRE(set);
            Buffer out = FRG::Test::MakeBuffer(*kit, 16u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
            DescriptorWriter().WriteImage(0u, image->View(), sampler->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
                .WriteBuffer(1u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(kit->gpu.device, *set);
            floats.Dispatch(*kit, *set, 1u);
            float read[4];
            std::memcpy(read, out.MappedData(), 16u);
            auto red = [](uint32_t code) {
                const std::vector<std::byte> b{std::byte(uint8_t(code)), std::byte{0}, std::byte{0}, std::byte{255}};
                return DecodeTexel(VK_FORMAT_R8G8B8A8_SRGB, b)->rgba[0];
            };
            const double curve = red(c);
            const double step = std::min(c == 255u ? 1.0 : red(c + 1u) - curve, c == 0u ? 1.0 : curve - red(c - 1u));
            far = std::max(far, std::abs(double(read[0]) - curve));
            ofStep = std::max(ofStep, std::abs(double(read[0]) - curve) / step);
        }
        std::printf("  R8G8B8A8_SRGB, R of all 256 numbers: at most %.6f from the curve, %.2f of\n    the step to the nearer neighbouring number\n", far, ofStep);
    }
    std::printf("== a D24 depth image (X8_D24_UNORM_PACK32) cleared to 0.25, its 4 bytes copied out\n");
    {
        auto image = ImageBuilder().SetExtent(1u, 1u).SetFormat(VK_FORMAT_X8_D24_UNORM_PACK32).AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                         .Build(kit->gpu.device, *kit->allocator);
        REQUIRE(image);
        Buffer out = FRG::Test::MakeBuffer(*kit, 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        ImageDesc shape; shape.extent = {1u, 1u}; shape.format = VK_FORMAT_X8_D24_UNORM_PACK32; shape.aspect = VK_IMAGE_ASPECT_DEPTH_BIT;
        const VkBufferImageCopy copy = MakeBufferImageCopy(shape, 0u, 0u, 1u);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            const VkClearDepthStencilValue clear{0.25f, 0u};
            const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_DEPTH_BIT, 0u, 1u, 0u, 1u};
            vkCmdClearDepthStencilImage(cb, image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &clear, 1u, &whole);
            TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            vkCmdCopyImageToBuffer(cb, image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.Handle(), 1u, &copy);
            RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        });
        std::vector<std::byte> b(4);
        std::memcpy(b.data(), out.MappedData(), 4u);
        auto t = DecodeTexel(VK_FORMAT_X8_D24_UNORM_PACK32, b);
        std::printf("  bytes %02X %02X %02X %02X: the word 0x%08X; DecodeTexel reads depth %.9f\n  (0.25 x (2^24 - 1) = %.2f)\n",
                    std::to_integer<int>(b[0]), std::to_integer<int>(b[1]), std::to_integer<int>(b[2]), std::to_integer<int>(b[3]), Le(b),
                    t ? t->rgba[0] : -1.0, 0.25 * 16777215.0);
    }
}
