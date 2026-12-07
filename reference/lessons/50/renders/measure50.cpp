// Lesson 50's measurements on the course's GPU, built against the reference engine (make.py): a few formats' features
// with each tiling and in buffers; how many of the table's formats have any; what Vulkan 1.0's VkFormatProperties
// leaves out; the limits of a few kinds of image beside the device's limits; and images the device cannot make, asked for
// through plain vkCreateImage, with what the validation layer says beside CheckImageSupport.
// Not in your copy: the reference engine and make.py, which build and run this file; make.out is what it printed.
#include "TestSupport.hpp"
#include "GpuKit.hpp"
#include <Formats/FormatSupport.hpp>
#include <Formats/FormatTable.hpp>
#include <Core/Log.hpp>
#include <Core/VkNames.hpp>
#include <cstdio>
#include <regex>
#include <string>
#include <vector>
using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Formats;

namespace {
// Prints "  label: text", wrapped at " | " to lines of at most 86 characters, the rest indented.
void Wrapped(const std::string& label, const std::string& text)
{
    std::string line = "  " + label + ": ";
    const std::string indent(line.size(), ' ');
    size_t at = 0;
    while (at < text.size()) {
        size_t next = text.find(" | ", at);
        const std::string piece = text.substr(at, next == std::string::npos ? std::string::npos : next + 2 - at);
        if (line.size() + piece.size() > 86 && line != indent) {
            while (!line.empty() && line.back() == ' ') line.pop_back();
            std::printf("%s\n", line.c_str());
            line = indent;
        }
        line += piece;
        if (next == std::string::npos) break;
        at = next + 3;
        line += " ";
    }
    std::printf("%s\n", line.c_str());
}
// Prints @p text word by word in lines of at most 86 characters, each indented by @p indent spaces.
void Words(size_t indent, const std::string& text)
{
    std::string line(indent, ' ');
    size_t at = 0;
    while (at < text.size()) {
        size_t next = text.find(' ', at);
        const std::string word = text.substr(at, next == std::string::npos ? std::string::npos : next - at);
        if (line.size() + word.size() + 1 > 86 && line.size() > indent) { std::printf("%s\n", line.c_str()); line = std::string(indent, ' '); }
        line += (line.size() > indent ? " " : "") + word;
        if (next == std::string::npos) break;
        at = next + 1;
    }
    std::printf("%s\n", line.c_str());
}
std::string Short(VkFormat f) { return std::string(NameOf(f).substr(10)); }
std::string Vuids(MemorySink& sink)
{
    static const std::regex vuid("VUID-[A-Za-z0-9]+-[A-Za-z0-9]+-[0-9]+");
    std::string out;
    for (const auto& r : sink.Records())
        for (auto it = std::sregex_iterator(r.message.begin(), r.message.end(), vuid); it != std::sregex_iterator(); ++it)
            if (out.find(it->str()) == std::string::npos) out += (out.empty() ? "" : " ") + it->str();
    sink.Clear();
    return out.empty() ? "nothing" : out;
}
ImageDesc Desc(VkFormat format, VkImageUsageFlags usage, VkImageTiling tiling = VK_IMAGE_TILING_OPTIMAL, VkImageType type = VK_IMAGE_TYPE_2D)
{
    ImageDesc d; d.format = format; d.usage = usage; d.tiling = tiling; d.type = type; d.extent = {16u, 16u};
    return d;
}
} // namespace

TEST_CASE("Lesson 50 measurements")
{
    FRG_REQUIRE_GPU();
    {
        // Which validation layer the loader found: the first entry of that name is the one an instance enables.
        uint32_t count = 0u;
        vkEnumerateInstanceLayerProperties(&count, nullptr);
        std::vector<VkLayerProperties> layers(count);
        vkEnumerateInstanceLayerProperties(&count, layers.data());
        uint32_t found = 0u;
        for (const VkLayerProperties& p : layers)
        {
            if (std::string(p.layerName) != "VK_LAYER_KHRONOS_validation") continue;
            if (found++ == 0u)
                std::printf("== the validation layer: %s %u.%u.%u, implementation version %u\n", p.layerName, VK_API_VERSION_MAJOR(p.specVersion),
                            VK_API_VERSION_MINOR(p.specVersion), VK_API_VERSION_PATCH(p.specVersion), p.implementationVersion);
        }
        if (found != 1u) std::printf("== the validation layer: %u entries named VK_LAYER_KHRONOS_validation\n", found);
    }
    auto sink = std::make_shared<MemorySink>();
    Log::AddSink(sink);
    auto kit = FRG::Test::MakeKit();
    const VkPhysicalDevice physical = kit->gpu.device.PhysicalHandle();
    const VkDevice device = kit->gpu.device.Handle();

    std::printf("== a few formats' features on the course's GPU (QueryFormatFeatures)\n");
    for (VkFormat f : {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R8G8B8A8_SRGB, VK_FORMAT_R8G8B8_UNORM, VK_FORMAT_D32_SFLOAT, VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK}) {
        const FormatFeatures ff = QueryFormatFeatures(physical, f);
        std::printf("  %s\n", Short(f).c_str());
        Wrapped("  optimal", FormatFeatureNames(ff.optimal));
        Wrapped("  linear", ff.linear == ff.optimal ? std::string("the same as optimal") : FormatFeatureNames(ff.linear));
        Wrapped("  buffer", FormatFeatureNames(ff.buffer));
    }

    std::printf("== the table's formats (FormatTable.hpp) on the course's GPU\n");
    uint32_t all = 0u, any = 0u, imageNone = 0u, compressed = 0u, compressedAny = 0u, linearSame = 0u, linearOnly = 0u, depthNoLinear = 0u, depthAll = 0u;
    for (const FormatInfo& fi : AllFormats()) {
        const FormatFeatures ff = QueryFormatFeatures(physical, fi.format);
        ++all; any += ff.optimal != 0u; imageNone += ff.optimal == 0u && ff.linear == 0u;
        if (fi.compressed) { ++compressed; compressedAny += ff.optimal != 0u; }
        linearSame += ff.linear == ff.optimal; linearOnly += ff.linear != 0u && ff.optimal == 0u;
        bool depthOrStencil = false;
        for (uint32_t i = 0; i < fi.componentCount; ++i) depthOrStencil = depthOrStencil || fi.components[i].name == 'D' || fi.components[i].name == 'S';
        if (depthOrStencil) { ++depthAll; depthNoLinear += ff.linear == 0u; }
    }
    std::printf("  %u formats: %u with optimal-tiling features, %u with none,\n    %u with no image features, optimal or linear\n", all, any, all - any, imageNone);
    std::printf("  linear tiling: the same as optimal for %u; none for %u of the %u depth\n    and stencil formats; linear features without optimal ones: %u\n",
                linearSame, depthNoLinear, depthAll, linearOnly);
    std::printf("  of the %u compressed: %u with features, %u without\n", compressed, compressedAny, compressed - compressedAny);
    uint32_t bc = 0u, etc = 0u, astc = 0u, pvrtc = 0u, bcAny = 0u, etcAny = 0u, astcAny = 0u, pvrtcAny = 0u;
    for (const FormatInfo& fi : AllFormats()) {
        if (!fi.compressed) continue;
        const bool has = QueryFormatFeatures(physical, fi.format).optimal != 0u;
        const std::string n(fi.name);
        if (n.find("_BC") != std::string::npos) { ++bc; bcAny += has; }
        else if (n.find("ETC2") != std::string::npos || n.find("EAC") != std::string::npos) { ++etc; etcAny += has; }
        else if (n.find("ASTC") != std::string::npos) { ++astc; astcAny += has; }
        else if (n.find("PVRTC") != std::string::npos) { ++pvrtc; pvrtcAny += has; }
    }
    std::printf("  BC %u of %u, ETC2 and EAC %u of %u, ASTC %u of %u, PVRTC %u of %u\n", bcAny, bc, etcAny, etc, astcAny, astc, pvrtcAny, pvrtc);

    std::printf("== Vulkan 1.0's VkFormatProperties beside VkFormatProperties3, optimal tiling\n");
    for (VkFormat f : {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_D16_UNORM}) {
        VkFormatProperties one{};
        vkGetPhysicalDeviceFormatProperties(physical, f, &one);
        const VkFormatFeatureFlags2 three = QueryFormatFeatures(physical, f).optimal;
        std::printf("  %s: 1.0 says 0x%x; 1.3 says 0x%llx\n", Short(f).c_str(), one.optimalTilingFeatures, (unsigned long long)three);
        Wrapped("  only in 1.3's", FormatFeatureNames(three & ~VkFormatFeatureFlags2(one.optimalTilingFeatures)));
    }

    std::printf("== the limits of a few kinds of image (QueryImageLimits), 16 x 16\n");
    const VkPhysicalDeviceLimits& l = kit->gpu.device.Properties().limits;
    std::printf("  the device: maxImageDimension2D %u, 3D %u, Cube %u; maxImageArrayLayers %u\n", l.maxImageDimension2D, l.maxImageDimension3D,
                l.maxImageDimensionCube, l.maxImageArrayLayers);
    struct Kind { const char* what; ImageDesc desc; };
    ImageDesc cube = Desc(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT);
    cube.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
    const Kind kinds[] = {
        {"R8G8B8A8_UNORM 2D, SAMPLED", Desc(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT)},
        {"... COLOR_ATTACHMENT", Desc(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)},
        {"... CUBE_COMPATIBLE", cube},
        {"... LINEAR tiling", Desc(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_TILING_LINEAR)},
        {"... 3D", Desc(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_TYPE_3D)},
        {"D32_SFLOAT 2D, DEPTH_STENCIL_ATTACHMENT", Desc(VK_FORMAT_D32_SFLOAT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)},
    };
    std::printf("  %-40s %-20s %4s %6s %7s\n", "kind", "maxExtent", "mips", "layers", "samples");
    for (const Kind& k : kinds) {
        auto lim = QueryImageLimits(physical, k.desc);
        REQUIRE(lim);
        const std::string e = std::to_string(lim->maxExtent.width) + " x " + std::to_string(lim->maxExtent.height) + " x " + std::to_string(lim->maxExtent.depth);
        std::printf("  %-40s %-20s %4u %6u %7s\n", k.what, e.c_str(), lim->maxMipLevels, lim->maxArrayLayers,
                    (std::string("0x") + std::to_string(lim->sampleCounts)).c_str());
    }
    {
        auto lim = QueryImageLimits(physical, Desc(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT));
        std::printf("  maxResourceSize of the first: %llu bytes\n", (unsigned long long)lim->maxResourceSize);
        auto etc2 = QueryImageLimits(physical, Desc(VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK, VK_IMAGE_USAGE_SAMPLED_BIT));
        std::printf("  ETC2_R8G8B8_UNORM_BLOCK 2D, SAMPLED: %s\n", etc2 ? "limits" : "refused");
        if (!etc2) Words(4, etc2.GetError().Detail());
        // BC1 by image type: the test's 1D image of BC1 (Test50) is refused by the limits, not by the features.
        const bool sampled = (QueryFormatFeatures(physical, VK_FORMAT_BC1_RGB_UNORM_BLOCK).optimal & VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT) != 0u;
        std::printf("  BC1_RGB_UNORM_BLOCK: SAMPLED_IMAGE with optimal tiling %s; SAMPLED", sampled ? "yes" : "no");
        for (VkImageType t : {VK_IMAGE_TYPE_1D, VK_IMAGE_TYPE_2D, VK_IMAGE_TYPE_3D}) {
            ImageDesc d = Desc(VK_FORMAT_BC1_RGB_UNORM_BLOCK, VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_TILING_OPTIMAL, t);
            std::printf("%s %s %s", t == VK_IMAGE_TYPE_1D ? "" : ",", t == VK_IMAGE_TYPE_1D ? "1D" : t == VK_IMAGE_TYPE_2D ? "2D" : "3D",
                        QueryImageLimits(physical, d) ? "limits" : "refused");
        }
        std::printf("\n");
    }

    std::printf("== images the device cannot make, through plain vkCreateImage\n");
    struct Bad { const char* what; ImageDesc desc; };
    ImageDesc wide = Desc(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT);
    wide.extent = {l.maxImageDimension2D + 1u, 1u};
    const Bad bad[] = {
        {"R8G8B8A8_SRGB, STORAGE", Desc(VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_USAGE_STORAGE_BIT)},
        {"ETC2_R8G8B8_UNORM_BLOCK, SAMPLED", Desc(VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK, VK_IMAGE_USAGE_SAMPLED_BIT)},
        {"D32_SFLOAT, LINEAR tiling, SAMPLED", Desc(VK_FORMAT_D32_SFLOAT, VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_TILING_LINEAR)},
        {"R8G8B8A8_UNORM, one texel too wide", wide},
    };
    for (const Bad& b : bad) {
        ImageDesc d = b.desc;
        if (d.format == VK_FORMAT_D32_SFLOAT) d.aspect = VK_IMAGE_ASPECT_DEPTH_BIT;
        const VkImageCreateInfo ci = MakeImageCreateInfo(d);
        sink->Clear();
        VkImage image = VK_NULL_HANDLE;
        const VkResult r = vkCreateImage(device, &ci, nullptr, &image);
        const std::string layer = Vuids(*sink);
        std::printf("  %s\n    vkCreateImage: %s\n    the validation layer: %s\n", b.what, std::string(NameOf(r)).c_str(), layer.c_str());
        if (image) vkDestroyImage(device, image, nullptr);
        auto check = CheckImageSupport(physical, d);
        const std::string detail = check ? std::string("supported") : check.GetError().Detail();
        static const std::regex vuid("VUID-[A-Za-z0-9]+-[A-Za-z0-9]+-[0-9]+");
        std::string ours;
        for (auto it = std::sregex_iterator(detail.begin(), detail.end(), vuid); it != std::sregex_iterator(); ++it) ours += (ours.empty() ? "" : " ") + it->str();
        std::printf("    CheckImageSupport: %s\n", ours.c_str());
    }
    {
        // A STORAGE view in R8G8B8A8_SRGB: the rule Vulkan states for the usage, at the view. Layer 1.4.357 refuses an
        // SRGB STORAGE image itself (above), so the image is a valid R8G8B8A8_UNORM STORAGE one, MUTABLE_FORMAT, and
        // only the view is in SRGB.
        ImageDesc d = Desc(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_STORAGE_BIT);
        d.flags = VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT;
        const VkImageCreateInfo ci = MakeImageCreateInfo(d);
        sink->Clear();
        VkImage image = VK_NULL_HANDLE;
        REQUIRE(vkCreateImage(device, &ci, nullptr, &image) == VK_SUCCESS);
        std::printf("  R8G8B8A8_UNORM, STORAGE, MUTABLE_FORMAT\n    vkCreateImage: VK_SUCCESS\n    the validation layer: %s\n", Vuids(*sink).c_str());
        VkMemoryRequirements req{};
        vkGetImageMemoryRequirements(device, image, &req);
        auto memory = kit->allocator->Allocate(req.size, req.alignment, req.memoryTypeBits, MemoryUsage::DeviceLocal);
        REQUIRE(memory);
        vkBindImageMemory(device, image, memory->memory, memory->offset);
        VkImageViewCreateInfo vi{};
        vi.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        vi.image = image; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = VK_FORMAT_R8G8B8A8_SRGB;
        vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        sink->Clear();
        VkImageView view = VK_NULL_HANDLE;
        const VkResult r = vkCreateImageView(device, &vi, nullptr, &view);
        std::printf("  its view in R8G8B8A8_SRGB, usage STORAGE (the image's)\n    vkCreateImageView: %s\n    the validation layer: %s\n", std::string(NameOf(r)).c_str(),
                    Vuids(*sink).c_str());
        if (view) vkDestroyImageView(device, view, nullptr);
        vkDestroyImage(device, image, nullptr);
        kit->allocator->Free(*memory);
    }
    Log::ClearSinks();
}
