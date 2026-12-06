/**
 * @file    Test48ImageViews.cpp
 * @brief   Lesson 48. Image types in use: mip sizes, the rules a view must keep, the copy of a level, and 1D, array,
 *          3D and cube array images made, filled, viewed and sampled.
 */
#include "GpuKit.hpp"
#include "Test48Spirv.hpp"
#include "TestSupport.hpp"
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <Resources/ImageView.hpp>
#include <Core/Log.hpp>
#include <Resources/Sampler.hpp>
#include <Commands/Recording.hpp>
#include "RawCompute.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Descriptors;

TEST_SUITE("L48")
{

namespace
{
ImageDesc Desc(VkImageType type, uint32_t w, uint32_t h, uint32_t d, uint32_t layers, uint32_t levels = 1u, VkImageCreateFlags flags = 0u)
{
    ImageDesc desc;
    desc.type = type;
    desc.extent = {w, h};
    desc.depth = d;
    desc.arrayLayers = layers;
    desc.mipLevels = levels;
    desc.flags = flags;
    desc.format = VK_FORMAT_R8_UNORM;
    return desc;
}
ImageViewDesc View(VkImageViewType type, uint32_t baseLevel, uint32_t levels, uint32_t baseLayer, uint32_t layers)
{
    ImageViewDesc v;
    v.type = type;
    v.range = {VK_IMAGE_ASPECT_COLOR_BIT, baseLevel, levels, baseLayer, layers};
    return v;
}
DeviceFeatures CubeArrays(bool on)
{
    DeviceFeatures f;
    f.imageCubeArray = on;
    return f;
}
// The problems, one string, for a failure message.
std::string All(const std::vector<std::string>& p)
{
    std::string s;
    for (const std::string& x : p) s += "\n    " + x;
    return p.empty() ? std::string(" none") : s;
}
// True when the problems are exactly one, naming the VUID ending in @p vuid.
bool OnlyVuid(const std::vector<std::string>& p, const std::string& vuid)
{
    return p.size() == 1u && p[0].find(vuid + ")") != std::string::npos;
}
// True when the problems are exactly these, in this order, each naming its VUID.
bool Vuids(const std::vector<std::string>& p, const std::vector<std::string>& vuids)
{
    if (p.size() != vuids.size()) return false;
    for (size_t i = 0; i < p.size(); ++i)
        if (p[i].find(vuids[i] + ")") == std::string::npos) return false;
    return true;
}
} // namespace

FRG_TEST("MipExtent halves every dimension, a 3D image's depth too, and stops at 1",
         "Each mip level of an image is half the size of the one before, in every dimension it has: a 3D image's levels "
         "get thinner as well as smaller, where an array's layers stay as many at every level.",
         "Shift each of width, height and depth right by the level, then take the larger of that and 1. A level of 32 or "
         "more is 1 everywhere: shifting a 32-bit number by 32 is undefined in C++.")
{
    const VkExtent3D e{256u, 64u, 16u};
    const VkExtent3D want[] = {{256u, 64u, 16u}, {128u, 32u, 8u}, {64u, 16u, 4u}, {32u, 8u, 2u}, {16u, 4u, 1u},
                               {8u, 2u, 1u},     {4u, 1u, 1u},    {2u, 1u, 1u},   {1u, 1u, 1u}, {1u, 1u, 1u}};
    for (uint32_t level = 0u; level < 10u; ++level)
    {
        const VkExtent3D m = MipExtent(e, level);
        CHECK_MESSAGE((m.width == want[level].width && m.height == want[level].height && m.depth == want[level].depth),
                      "level " << level << ": " << m.width << " x " << m.height << " x " << m.depth);
    }
    const VkExtent3D odd = MipExtent({5u, 3u, 7u}, 1u);
    CHECK((odd.width == 2u && odd.height == 1u && odd.depth == 3u));
    const VkExtent3D far = MipExtent({4096u, 4096u, 1u}, 40u);
    CHECK((far.width == 1u && far.height == 1u && far.depth == 1u));
    CHECK(MipExtent({4096u, 1u, 1u}, 32u).width == 1u);
}

FRG_TEST("ExtentOf gives the image's width, height and depth",
         "ImageDesc keeps the depth apart from the 2D extent; copies and mip sizes want all three together.",
         "width and height from desc.extent, depth from desc.depth.")
{
    const VkExtent3D e = ExtentOf(Desc(VK_IMAGE_TYPE_3D, 32u, 16u, 8u, 1u));
    CHECK((e.width == 32u && e.height == 16u && e.depth == 8u));
}

FRG_TEST("A valid view of each image type breaks no rule",
         "A rule check that refuses good views is worse than none: every kind of view a renderer makes must pass.",
         "A problem reported here is a rule applied where it does not belong: read the message, then the condition "
         "under which the specification applies it.")
{
    const DeviceFeatures cubes = CubeArrays(true);
    struct Case { const char* what; ImageDesc image; ImageViewDesc view; };
    const Case cases[] = {
        {"1D of a 1D image", Desc(VK_IMAGE_TYPE_1D, 64u, 1u, 1u, 1u), View(VK_IMAGE_VIEW_TYPE_1D, 0u, 1u, 0u, 1u)},
        {"1D_ARRAY of 4 layers", Desc(VK_IMAGE_TYPE_1D, 64u, 1u, 1u, 4u), View(VK_IMAGE_VIEW_TYPE_1D_ARRAY, 0u, 1u, 0u, 4u)},
        {"2D of layer 3 of 4", Desc(VK_IMAGE_TYPE_2D, 8u, 8u, 1u, 4u), View(VK_IMAGE_VIEW_TYPE_2D, 0u, 1u, 3u, 1u)},
        {"2D_ARRAY of the rest", Desc(VK_IMAGE_TYPE_2D, 8u, 8u, 1u, 4u, 4u), View(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 1u, VK_REMAINING_MIP_LEVELS, 1u, VK_REMAINING_ARRAY_LAYERS)},
        {"CUBE", Desc(VK_IMAGE_TYPE_2D, 8u, 8u, 1u, 6u, 1u, VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT), View(VK_IMAGE_VIEW_TYPE_CUBE, 0u, 1u, 0u, 6u)},
        {"CUBE of the second six", Desc(VK_IMAGE_TYPE_2D, 8u, 8u, 1u, 12u, 1u, VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT), View(VK_IMAGE_VIEW_TYPE_CUBE, 0u, 1u, 6u, 6u)},
        {"2D of one face", Desc(VK_IMAGE_TYPE_2D, 8u, 8u, 1u, 6u, 1u, VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT), View(VK_IMAGE_VIEW_TYPE_2D, 0u, 1u, 4u, 1u)},
        {"CUBE_ARRAY of 12", Desc(VK_IMAGE_TYPE_2D, 8u, 8u, 1u, 12u, 1u, VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT), View(VK_IMAGE_VIEW_TYPE_CUBE_ARRAY, 0u, 1u, 0u, VK_REMAINING_ARRAY_LAYERS)},
        {"3D", Desc(VK_IMAGE_TYPE_3D, 8u, 8u, 4u, 1u, 3u), View(VK_IMAGE_VIEW_TYPE_3D, 0u, 3u, 0u, 1u)},
        {"2D of slice 3 of a 3D image", Desc(VK_IMAGE_TYPE_3D, 8u, 8u, 4u, 1u, 1u, VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT), View(VK_IMAGE_VIEW_TYPE_2D, 0u, 1u, 3u, 1u)},
        {"2D_ARRAY of slices 0 and 1 at level 1", Desc(VK_IMAGE_TYPE_3D, 8u, 8u, 4u, 1u, 2u, VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT), View(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 1u, 1u, 0u, 2u)},
        {"2D of a 4-sample image", [] { auto d = Desc(VK_IMAGE_TYPE_2D, 8u, 8u, 1u, 1u); d.samples = VK_SAMPLE_COUNT_4_BIT; return d; }(), View(VK_IMAGE_VIEW_TYPE_2D, 0u, 1u, 0u, 1u)},
        {"2D_ARRAY of a 4-sample image", [] { auto d = Desc(VK_IMAGE_TYPE_2D, 8u, 8u, 1u, 2u); d.samples = VK_SAMPLE_COUNT_4_BIT; return d; }(), View(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 0u, 1u, 0u, 2u)},
        {"SRGB view of a mutable UNORM image", [] { auto d = Desc(VK_IMAGE_TYPE_2D, 8u, 8u, 1u, 1u, 1u, VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT); d.format = VK_FORMAT_R8G8B8A8_UNORM; return d; }(),
         [] { auto v = View(VK_IMAGE_VIEW_TYPE_2D, 0u, 1u, 0u, 1u); v.format = VK_FORMAT_R8G8B8A8_SRGB; return v; }()},
    };
    for (const Case& c : cases)
    {
        const auto p = ImageViewProblems(c.image, c.view, cubes);
        CHECK_MESSAGE(p.empty(), c.what << ":" << All(p));
    }
}

FRG_TEST("ImageViewProblems finds a view type the image type cannot have",
         "A 3D view of a 2D image, or a 1D view of anything but a 1D image, is not a view Vulkan can make; the validation "
         "layer stops the call (Lesson 48, Step 6), and without it Vulkan does not say what a driver does with one.",
         "The view type compatibility table: 1D and 1D_ARRAY of 1D; 2D and 2D_ARRAY of 2D or 3D; CUBE and CUBE_ARRAY of "
         "2D; 3D of 3D (VUID-VkImageViewCreateInfo-subResourceRange-01021).")
{
    const DeviceFeatures f = CubeArrays(true);
    const auto a = ImageViewProblems(Desc(VK_IMAGE_TYPE_2D, 8u, 8u, 1u, 1u), View(VK_IMAGE_VIEW_TYPE_3D, 0u, 1u, 0u, 1u), f);
    CHECK_MESSAGE(OnlyVuid(a, "01021"), "a 3D view of a 2D image:" << All(a));
    if (a.size() == 1u) CHECK_MESSAGE(a[0].find("a 3D view cannot be made of a 2D image") != std::string::npos, a[0]);
    const auto b = ImageViewProblems(Desc(VK_IMAGE_TYPE_2D, 8u, 8u, 1u, 1u), View(VK_IMAGE_VIEW_TYPE_1D, 0u, 1u, 0u, 1u), f);
    CHECK_MESSAGE(OnlyVuid(b, "01021"), "a 1D view of a 2D image:" << All(b));
    const auto c = ImageViewProblems(Desc(VK_IMAGE_TYPE_1D, 8u, 1u, 1u, 1u), View(VK_IMAGE_VIEW_TYPE_2D, 0u, 1u, 0u, 1u), f);
    CHECK_MESSAGE(OnlyVuid(c, "01021"), "a 2D view of a 1D image:" << All(c));
    const auto d = ImageViewProblems(Desc(VK_IMAGE_TYPE_3D, 8u, 8u, 6u, 1u, 1u, VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT), View(VK_IMAGE_VIEW_TYPE_CUBE, 0u, 1u, 0u, 1u), f);
    CHECK_MESSAGE((!d.empty() && d[0].find("01021)") != std::string::npos), "a CUBE view of a 3D image, the type rule first:" << All(d));
}

FRG_TEST("ImageViewProblems keeps the cube rules: the flag, six layers, the feature",
         "A cube is six layers of an image made to be one; a cube array is a multiple of six, and only on a device that "
         "enabled imageCubeArray. Each mistake is a different VUID, and the message should say which.",
         "CUBE or CUBE_ARRAY without CUBE_COMPATIBLE: 01003. CUBE_ARRAY without imageCubeArray: 01004. CUBE of other than "
         "6 layers: 02960 (02962 for VK_REMAINING_ARRAY_LAYERS). CUBE_ARRAY of no multiple of 6: 02961 (02963); 0 is a "
         "multiple of 6, and a CUBE view needs no feature.")
{
    const DeviceFeatures on = CubeArrays(true), off = CubeArrays(false);
    const auto noFlag = ImageViewProblems(Desc(VK_IMAGE_TYPE_2D, 8u, 8u, 1u, 6u), View(VK_IMAGE_VIEW_TYPE_CUBE, 0u, 1u, 0u, 6u), on);
    CHECK_MESSAGE(OnlyVuid(noFlag, "01003"), "no CUBE_COMPATIBLE:" << All(noFlag));
    const ImageDesc cube12 = Desc(VK_IMAGE_TYPE_2D, 8u, 8u, 1u, 12u, 1u, VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT);
    const auto five = ImageViewProblems(cube12, View(VK_IMAGE_VIEW_TYPE_CUBE, 0u, 1u, 0u, 5u), on);
    CHECK_MESSAGE(OnlyVuid(five, "02960"), "a CUBE of 5 layers:" << All(five));
    const auto rest = ImageViewProblems(cube12, View(VK_IMAGE_VIEW_TYPE_CUBE, 0u, 1u, 2u, VK_REMAINING_ARRAY_LAYERS), on);
    CHECK_MESSAGE(OnlyVuid(rest, "02962"), "a CUBE of the remaining 10:" << All(rest));
    const auto plainCube = ImageViewProblems(cube12, View(VK_IMAGE_VIEW_TYPE_CUBE, 0u, 1u, 0u, 6u), off);
    CHECK_MESSAGE(plainCube.empty(), "a CUBE view needs no imageCubeArray:" << All(plainCube));
    const auto feature = ImageViewProblems(cube12, View(VK_IMAGE_VIEW_TYPE_CUBE_ARRAY, 0u, 1u, 0u, 12u), off);
    CHECK_MESSAGE(OnlyVuid(feature, "01004"), "CUBE_ARRAY without imageCubeArray:" << All(feature));
    if (feature.size() == 1u) CHECK(feature[0].find("SetImageCubeArray(true)") != std::string::npos);
    const auto nine = ImageViewProblems(cube12, View(VK_IMAGE_VIEW_TYPE_CUBE_ARRAY, 0u, 1u, 0u, 9u), on);
    CHECK_MESSAGE(OnlyVuid(nine, "02961"), "a CUBE_ARRAY of 9:" << All(nine));
    const auto restArray = ImageViewProblems(cube12, View(VK_IMAGE_VIEW_TYPE_CUBE_ARRAY, 0u, 1u, 3u, VK_REMAINING_ARRAY_LAYERS), on);
    CHECK_MESSAGE(OnlyVuid(restArray, "02963"), "a CUBE_ARRAY of the remaining 9:" << All(restArray));
    const auto pastEnd = ImageViewProblems(cube12, View(VK_IMAGE_VIEW_TYPE_CUBE_ARRAY, 0u, 1u, 12u, VK_REMAINING_ARRAY_LAYERS), on);
    CHECK_MESSAGE(OnlyVuid(pastEnd, "06724"), "a CUBE_ARRAY from layer 12 of 12 (0 remaining is a multiple of 6):" << All(pastEnd));
    const auto both = ImageViewProblems(Desc(VK_IMAGE_TYPE_2D, 8u, 8u, 1u, 12u), View(VK_IMAGE_VIEW_TYPE_CUBE_ARRAY, 0u, 1u, 0u, 12u), off);
    CHECK_MESSAGE((both.size() == 2u && both[0].find("01003)") != std::string::npos && both[1].find("01004)") != std::string::npos),
                  "no flag and no feature, both in that order:" << All(both));
}

FRG_TEST("ImageViewProblems keeps the rules for 2D views of a 3D image's slices",
         "One slice of a volume as a 2D image is how a renderer draws into a 3D image a slice at a time; it needs the image "
         "made for it, sees one mip level, and its slices are counted at the level it looks at.",
         "2D or 2D_ARRAY of a 3D image without 2D_ARRAY_COMPATIBLE: 06728 or 06723. levelCount not 1: 04970, "
         "VK_REMAINING_MIP_LEVELS too, even of an image of one level. The slice "
         "range against MipExtent's depth at baseMipLevel: 02724 for the first slice, 02725 for the last.")
{
    const DeviceFeatures f = CubeArrays(true);
    const auto a = ImageViewProblems(Desc(VK_IMAGE_TYPE_3D, 8u, 8u, 4u, 1u), View(VK_IMAGE_VIEW_TYPE_2D, 0u, 1u, 1u, 1u), f);
    CHECK_MESSAGE(Vuids(a, {"06728", "06724", "06725"}), "a 2D view of slice 1, no flag (the slice is then a layer, and there is one):" << All(a));
    const auto b = ImageViewProblems(Desc(VK_IMAGE_TYPE_3D, 8u, 8u, 4u, 1u), View(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 0u, 1u, 0u, 1u), f);
    CHECK_MESSAGE(OnlyVuid(b, "06723"), "a 2D_ARRAY view, no flag:" << All(b));
    const ImageDesc volume = Desc(VK_IMAGE_TYPE_3D, 8u, 8u, 4u, 1u, 3u, VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT);
    const auto c = ImageViewProblems(volume, View(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 0u, 2u, 0u, 2u), f);
    CHECK_MESSAGE(OnlyVuid(c, "04970"), "two levels:" << All(c));
    const auto c1 = ImageViewProblems(Desc(VK_IMAGE_TYPE_3D, 8u, 8u, 4u, 1u, 1u, VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT),
                                       View(VK_IMAGE_VIEW_TYPE_2D, 0u, VK_REMAINING_MIP_LEVELS, 0u, 1u), f);
    CHECK_MESSAGE(OnlyVuid(c1, "04970"), "VK_REMAINING_MIP_LEVELS of a 3D image of one level (levelCount must be 1):" << All(c1));
    const auto d = ImageViewProblems(volume, View(VK_IMAGE_VIEW_TYPE_2D, 0u, 1u, 4u, 1u), f);
    CHECK_MESSAGE(Vuids(d, {"02724", "02725"}), "slice 4 of 4, both its ends outside:" << All(d));
    const auto e = ImageViewProblems(volume, View(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 1u, 1u, 1u, 2u), f);
    CHECK_MESSAGE(OnlyVuid(e, "02725"), "slices 1 and 2 at level 1, where there are 2:" << All(e));
    if (e.size() == 1u) CHECK_MESSAGE(e[0].find("2 slices at mip level 1") != std::string::npos, e[0]);
    const auto g = ImageViewProblems(volume, View(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 2u, 1u, 0u, 1u), f);
    CHECK_MESSAGE(g.empty(), "slice 0 at level 2, where there is 1:" << All(g));
}

FRG_TEST("ImageViewProblems keeps the levels and layers inside the image",
         "A view past the last level or layer is outside the image, and Vulkan does not say what reading it does: the "
         "validation layer catches it, a run without it does not.",
         "Levels: the first below mipLevels (01478); a count of 0 is VkImageSubresourceRange's 01720; the last below "
         "mipLevels (01718) when the count is not VK_REMAINING_MIP_LEVELS. Each is checked on its own, as the validation "
         "layer does, so a first level past the end breaks two. Layers the same against arrayLayers (06724; 06725, whose "
         "text also says a count must be non-zero). 1D, 2D and 3D views see one layer (04973; 04974 for "
         "VK_REMAINING_ARRAY_LAYERS).")
{
    const DeviceFeatures f = CubeArrays(true);
    const ImageDesc image = Desc(VK_IMAGE_TYPE_2D, 8u, 8u, 1u, 4u, 3u);
    const auto a = ImageViewProblems(image, View(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 3u, 1u, 0u, 4u), f);
    CHECK_MESSAGE(Vuids(a, {"01478", "01718"}), "first level 3 of 3, both its ends outside:" << All(a));
    const auto b = ImageViewProblems(image, View(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 1u, 3u, 0u, 4u), f);
    CHECK_MESSAGE(OnlyVuid(b, "01718"), "levels 1 to 3 of 3:" << All(b));
    const auto b0 = ImageViewProblems(image, View(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 0u, 0u, 0u, 4u), f);
    CHECK_MESSAGE(OnlyVuid(b0, "01720"), "no levels:" << All(b0));
    const auto b1 = ImageViewProblems(image, View(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 3u, VK_REMAINING_MIP_LEVELS, 0u, 4u), f);
    CHECK_MESSAGE(OnlyVuid(b1, "01478"), "first level 3 of 3, all the rest (01718 is not checked for the rest):" << All(b1));
    const auto c = ImageViewProblems(image, View(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 0u, 1u, 4u, 1u), f);
    CHECK_MESSAGE(Vuids(c, {"06724", "06725"}), "first layer 4 of 4, both its ends outside:" << All(c));
    const auto d = ImageViewProblems(image, View(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 0u, 1u, 2u, 3u), f);
    CHECK_MESSAGE(OnlyVuid(d, "06725"), "layers 2 to 4 of 4:" << All(d));
    if (d.size() == 1u) CHECK_MESSAGE(d[0].find("the view sees layers 2 to 4; the image has 4") != std::string::npos, d[0]);
    const auto c1 = ImageViewProblems(image, View(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 0u, 1u, 4u, VK_REMAINING_ARRAY_LAYERS), f);
    CHECK_MESSAGE(OnlyVuid(c1, "06724"), "first layer 4 of 4, all the rest (06725 is not checked for the rest):" << All(c1));
    const auto d0 = ImageViewProblems(image, View(VK_IMAGE_VIEW_TYPE_2D_ARRAY, 0u, 1u, 0u, 0u), f);
    CHECK_MESSAGE(OnlyVuid(d0, "06725"), "no layers:" << All(d0));
    const auto e = ImageViewProblems(image, View(VK_IMAGE_VIEW_TYPE_2D, 0u, 1u, 0u, 2u), f);
    CHECK_MESSAGE(OnlyVuid(e, "04973"), "a 2D view of 2 layers:" << All(e));
    const auto g = ImageViewProblems(image, View(VK_IMAGE_VIEW_TYPE_2D, 0u, 1u, 2u, VK_REMAINING_ARRAY_LAYERS), f);
    CHECK_MESSAGE(OnlyVuid(g, "04974"), "a 2D view of the remaining 2:" << All(g));
}

FRG_TEST("ImageViewProblems keeps the rules for samples and formats",
         "A multisampled image is read sample by sample and never filtered, and Vulkan allows samples only for 2D images: "
         "its views are 2D or 2D_ARRAY. Another format than the image's is a reinterpretation of its bytes, allowed only "
         "on an image made for it.",
         "samples other than 1 and a type other than 2D or 2D_ARRAY: 04972. A format other than UNDEFINED and the image's, "
         "on an image without MUTABLE_FORMAT: 12397.")
{
    const DeviceFeatures f = CubeArrays(true);
    ImageDesc ms = Desc(VK_IMAGE_TYPE_2D, 8u, 8u, 1u, 6u);   // a 4-sample image cannot be cube-compatible (VkImageCreateInfo's 02257)
    ms.samples = VK_SAMPLE_COUNT_4_BIT;
    const auto a = ImageViewProblems(ms, View(VK_IMAGE_VIEW_TYPE_CUBE, 0u, 1u, 0u, 6u), f);
    CHECK_MESSAGE(Vuids(a, {"01003", "04972"}), "a CUBE view of a 4-sample image:" << All(a));
    ImageDesc unorm = Desc(VK_IMAGE_TYPE_2D, 8u, 8u, 1u, 1u);
    unorm.format = VK_FORMAT_R8G8B8A8_UNORM;
    ImageViewDesc srgb = View(VK_IMAGE_VIEW_TYPE_2D, 0u, 1u, 0u, 1u);
    srgb.format = VK_FORMAT_R8G8B8A8_SRGB;
    const auto b = ImageViewProblems(unorm, srgb, f);
    CHECK_MESSAGE(OnlyVuid(b, "12397"), "an SRGB view of an image that is not mutable:" << All(b));
    if (b.size() == 1u) CHECK(b[0].find("VK_FORMAT_R8G8B8A8_SRGB") != std::string::npos);
    srgb.format = VK_FORMAT_R8G8B8A8_UNORM;
    CHECK(ImageViewProblems(unorm, srgb, f).empty());
}

FRG_TEST("MakeViewCreateInfo copies the view, with the image's format for UNDEFINED",
         "The view is all a VkImageViewCreateInfo needs, except the format a caller need not repeat.",
         "image, viewType, components and subresourceRange from the arguments; format the view's, or the image's when the "
         "view's is VK_FORMAT_UNDEFINED.")
{
    ImageDesc image = Desc(VK_IMAGE_TYPE_2D, 8u, 8u, 1u, 4u, 2u);
    ImageViewDesc view = View(VK_IMAGE_VIEW_TYPE_2D, 1u, 1u, 2u, 1u);
    view.components = {VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_ONE};
    const auto handle = reinterpret_cast<VkImage>(uintptr_t(0x48));
    const VkImageViewCreateInfo i = MakeViewCreateInfo(handle, image, view);
    CHECK(i.sType == VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO);
    CHECK(i.pNext == nullptr);
    CHECK(i.image == handle);
    CHECK(i.viewType == VK_IMAGE_VIEW_TYPE_2D);
    CHECK(i.format == VK_FORMAT_R8_UNORM);
    CHECK((i.subresourceRange.baseMipLevel == 1u && i.subresourceRange.levelCount == 1u && i.subresourceRange.baseArrayLayer == 2u &&
           i.subresourceRange.layerCount == 1u && i.subresourceRange.aspectMask == VK_IMAGE_ASPECT_COLOR_BIT));
    CHECK((i.components.g == VK_COMPONENT_SWIZZLE_R && i.components.a == VK_COMPONENT_SWIZZLE_ONE));
    view.format = VK_FORMAT_R8_UINT;
    CHECK(MakeViewCreateInfo(handle, image, view).format == VK_FORMAT_R8_UINT);
}

FRG_TEST("MakeBufferImageCopy covers one level of the layers asked for, packed",
         "Filling an array a layer at a time, or a 3D image level by level, is one region each: the level's whole extent, "
         "the layers asked for, from a buffer with no gaps.",
         "imageSubresource = {desc.aspect, level, baseLayer, layerCount}; imageExtent = MipExtent(ExtentOf(desc), level), "
         "so a 3D level covers all of its slices; offsets 0; bufferRowLength and bufferImageHeight 0, tightly packed.")
{
    const VkBufferImageCopy a = MakeBufferImageCopy(Desc(VK_IMAGE_TYPE_2D, 16u, 8u, 1u, 6u, 3u), 1u, 2u, 3u, 256u);
    CHECK(a.bufferOffset == 256u);
    CHECK((a.bufferRowLength == 0u && a.bufferImageHeight == 0u));
    CHECK((a.imageSubresource.aspectMask == VK_IMAGE_ASPECT_COLOR_BIT && a.imageSubresource.mipLevel == 1u &&
           a.imageSubresource.baseArrayLayer == 2u && a.imageSubresource.layerCount == 3u));
    CHECK((a.imageOffset.x == 0 && a.imageOffset.y == 0 && a.imageOffset.z == 0));
    CHECK((a.imageExtent.width == 8u && a.imageExtent.height == 4u && a.imageExtent.depth == 1u));
    const VkBufferImageCopy b = MakeBufferImageCopy(Desc(VK_IMAGE_TYPE_3D, 16u, 16u, 8u, 1u, 2u), 1u, 0u, 1u);
    CHECK((b.imageExtent.width == 8u && b.imageExtent.height == 8u && b.imageExtent.depth == 4u));
    CHECK(b.bufferOffset == 0u);
    ImageDesc depth = Desc(VK_IMAGE_TYPE_2D, 4u, 4u, 1u, 1u);
    depth.format = VK_FORMAT_D32_SFLOAT;
    depth.aspect = VK_IMAGE_ASPECT_DEPTH_BIT;
    CHECK(MakeBufferImageCopy(depth, 0u, 0u, 1u).imageSubresource.aspectMask == VK_IMAGE_ASPECT_DEPTH_BIT);
}

// ------------------------------------------------------------------ on the GPU

namespace
{
// An R8_UNORM image of the given shape, for copies into it and sampling.
Image MakeTexture(FRG::Test::Kit& kit, const ImageDesc& shape)
{
    ImageBuilder b;
    b.SetType(shape.type).SetExtent(shape.extent.width, shape.extent.height, shape.depth).SetFormat(VK_FORMAT_R8_UNORM)
        .SetArrayLayers(shape.arrayLayers).SetMipLevels(shape.mipLevels).AddFlags(shape.flags)
        .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
    if (shape.viewType != VK_IMAGE_VIEW_TYPE_MAX_ENUM) b.SetViewType(shape.viewType);
    auto image = b.Build(kit.gpu.device, *kit.allocator);
    REQUIRE_MESSAGE(image, "no image: " << (image ? "" : image.GetError().Detail()));
    return std::move(image).Value();
}
// Fills level 0 of the image from @p bytes with the given regions, and leaves it ready to sample.
void Fill(FRG::Test::Kit& kit, const Image& image, const std::vector<uint8_t>& bytes, const std::vector<VkBufferImageCopy>& regions)
{
    Buffer staging = FRG::Test::MakeBuffer(kit, bytes.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
    std::memcpy(staging.MappedData(), bytes.data(), bytes.size());
    FRG::Test::Run(kit, [&](VkCommandBuffer cb) {
        TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        vkCmdCopyBufferToImage(cb, staging.Handle(), image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, uint32_t(regions.size()), regions.data());
        TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    });
}
// Runs one of the sampling shaders over @p view and returns the first @p count floats it wrote.
std::vector<float> Sample(FRG::Test::Kit& kit, std::span<const uint32_t> spirv, VkImageView view, Filter filter, size_t count)
{
    auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT)
                      .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(kit.gpu.device);
    auto sets = DescriptorAllocator::Create(kit.gpu.device);
    auto sampler = SamplerBuilder().SetFilter(filter).SetMipmapMode(MipmapMode::Nearest).SetAddressMode(AddressMode::ClampToEdge).Build(kit.gpu.device);
    REQUIRE((layout && sets && sampler));
    auto set = sets->Allocate(*layout);
    REQUIRE(set);
    const FRG::Test::RawCompute compute(kit.gpu.device.Handle(), spirv, layout->Handle());
    Buffer out = FRG::Test::MakeBuffer(kit, count * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
    DescriptorWriter()
        .WriteImage(0u, view, sampler->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
        .WriteBuffer(1u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(kit.gpu.device, *set);
    compute.Dispatch(kit, *set, 1u);
    std::vector<float> v(count);
    std::memcpy(v.data(), out.MappedData(), count * 4u);
    return v;
}
bool Near(float a, float b, float tolerance = 0.5f / 255.0f) { return std::abs(a - b) <= tolerance; }
float Unorm(uint8_t v) { return float(v) / 255.0f; }
} // namespace

FRG_TEST("ImageView::Create refuses a broken view before Vulkan, and makes a valid one",
         "A view the validation layer would object to should not reach Vulkan at all, on any machine: the same refusal "
         "with it or without it, naming the rule.",
         "ImageViewProblems against device.EnabledFeatures() first: InvalidArgument starting \"the image view 'name' "
         "breaks 2 rules:\" with each problem on its own line, logged once under Image, and no vkCreateImageView. A null "
         "Handle() for a valid view means Create did not keep it; a validation error at the end, that ViewDeleter does "
         "not destroy it. (Whether the debug name reaches Vulkan this test cannot see.)")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const ImageDesc shape = Desc(VK_IMAGE_TYPE_2D, 8u, 8u, 1u, 4u);
        Image image = MakeTexture(*kit, shape);
        auto sink = std::make_shared<MemorySink>();
        Log::AddSink(sink);
        ImageViewDesc faces = View(VK_IMAGE_VIEW_TYPE_CUBE, 0u, 1u, 0u, 4u);
        faces.debugName = "faces";
        auto broken = ImageView::Create(kit->gpu.device, image.Handle(), shape, faces);
        Log::ClearSinks();
        CHECK_MESSAGE(!broken, "a CUBE view of an image that is not cube-compatible was made");
        if (!broken)
        {
            CHECK(broken.GetError().Code() == ErrorCode::InvalidArgument);
            CHECK_MESSAGE(broken.GetError().Detail().find("01003") != std::string::npos, broken.GetError().Detail());
            CHECK_MESSAGE(broken.GetError().Detail().find("02960") != std::string::npos, broken.GetError().Detail());
            CHECK_MESSAGE(broken.GetError().Detail().rfind("the image view 'faces' breaks 2 rules:", 0) == 0, broken.GetError().Detail());
        }
        const auto records = sink->Records();
        CHECK_MESSAGE(std::count_if(records.begin(), records.end(), [](const LogRecord& r) { return r.level == LogLevel::Error; }) == 1,
                      "not exactly one Error record for the refusal");
        for (const LogRecord& r : records)
            if (r.level == LogLevel::Error) CHECK_MESSAGE(r.category == "Image", "the refusal was logged under " << r.category);
        auto layer = ImageView::Create(kit->gpu.device, image.Handle(), shape, View(VK_IMAGE_VIEW_TYPE_2D, 0u, 1u, 2u, 1u));
        REQUIRE_MESSAGE(layer, "a 2D view of layer 2 was refused: " << (layer ? "" : layer.GetError().Detail()));
        CHECK(layer->Handle() != VK_NULL_HANDLE);
        ImageView moved = std::move(layer).Value();
        CHECK(moved.Handle() != VK_NULL_HANDLE);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ an upload, and a mip chain

namespace
{
// A 2D RGBA8 image the transfer reads and writes (sampled too: the image's own view needs a usage that allows one).
ImageDesc TransferImage(uint32_t side, uint32_t layers, uint32_t levels)
{
    ImageDesc desc = Desc(VK_IMAGE_TYPE_2D, side, side, 1u, layers, levels);
    desc.format = VK_FORMAT_R8G8B8A8_UNORM;
    desc.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    return desc;
}
// Every level (all layers) of an image in TRANSFER_SRC_OPTIMAL, copied out one after another, then read by the CPU.
std::vector<uint8_t> LevelsOut(FRG::Test::Kit& kit, VkImage image, const ImageDesc& desc, VkDeviceSize bytes)
{
    const Buffer down = FRG::Test::MakeBuffer(kit, bytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
    FRG::Test::Run(kit, [&](VkCommandBuffer cb) {
        VkDeviceSize offset = 0u;
        for (uint32_t level = 0u; level < desc.mipLevels; ++level)
        {
            const VkBufferImageCopy r = MakeBufferImageCopy(desc, level, 0u, desc.arrayLayers, offset);
            vkCmdCopyImageToBuffer(cb, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, down.Handle(), 1u, &r);
            offset += VkDeviceSize{r.imageExtent.width} * r.imageExtent.height * 4u * desc.arrayLayers;
        }
        RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });
    REQUIRE(down.Invalidate());
    const auto* p = static_cast<const uint8_t*>(down.MappedData());
    return std::vector<uint8_t>(p, p + bytes);
}
} // namespace

FRG_TEST("RecordBufferToImage fills level 0 of every layer, and leaves the image in the layout asked for",
         "An upload is the same three commands every time: the image into TRANSFER_DST, the copy, the image into the layout "
         "it is used in next. Recorded with synchronization validation on, so a barrier too narrow is an error, not luck.",
         "From UNDEFINED, the whole image, to TRANSFER_DST_OPTIMAL; MakeBufferImageCopy(desc, 0, 0, desc.arrayLayers); then "
         "to finalLayout unless it is TRANSFER_DST_OPTIMAL. A layer holding another layer's bytes: the copy's layerCount. "
         "UNDEFINED as finalLayout is a bug: one assertion, and nothing recorded.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed, and synchronization validation is part of it");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit({}, false, true);
        const ImageDesc desc = TransferImage(4u, 2u, 1u);
        auto image = Image::Create(kit->gpu.device, *kit->allocator, desc);
        REQUIRE(image);
        std::vector<uint8_t> texels(2u * 16u * 4u);
        for (size_t i = 0; i < texels.size(); ++i) texels[i] = static_cast<uint8_t>(i < 64u ? 40u + i : 200u - (i - 64u));
        Buffer up = FRG::Test::MakeBuffer(*kit, texels.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
        REQUIRE(up.Write(std::as_bytes(std::span(texels))));
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            RecordBufferToImage(cb, up.Handle(), image->Handle(), desc, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        });
        CHECK_MESSAGE(LevelsOut(*kit, image->Handle(), desc, texels.size()) == texels, "the two layers do not hold the bytes uploaded");
        {
            FRG::Test::ExpectAssertions expect;
            FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
                RecordBufferToImage(cb, up.Handle(), image->Handle(), desc, VK_IMAGE_LAYOUT_UNDEFINED);
            });
            CHECK_MESSAGE(expect.Count() == 1, "a final layout of UNDEFINED was not asserted");
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("RecordMipChain fills every level from level 0, with a linear filter",
         "A texture seen from far away samples a small level: without the chain those levels hold nothing. Each level is "
         "the one above halved, its texels averaged by the blit's linear filter. An 8 x 8 checkerboard of black and white "
         "averages to mid-grey on every smaller level.",
         "Level i-1 into TRANSFER_SRC, the blit into level i (MipExtent of both, every layer, VK_FILTER_LINEAR), level i-1 "
         "into finalLayout; after the loop, the last level from TRANSFER_DST. A level of 0 or 255: the filter was NEAREST. "
         "A level far from mid-grey, neither 0 nor 255: it was never blitted. A layout error naming a level: a barrier's range.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed, and synchronization validation is part of it");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit({}, false, true);
        // Asked of Vulkan directly: QueryFormatFeatures is Lesson 50's.
        const VkFormatFeatureFlags needed = VK_FORMAT_FEATURE_BLIT_SRC_BIT | VK_FORMAT_FEATURE_BLIT_DST_BIT |
                                            VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
        VkFormatProperties properties{};
        vkGetPhysicalDeviceFormatProperties(kit->gpu.device.PhysicalHandle(), VK_FORMAT_R8G8B8A8_UNORM, &properties);
        FRG_REQUIRE_GPU_SUPPORT((properties.optimalTilingFeatures & needed) == needed, "this GPU cannot blit R8G8B8A8_UNORM with a linear filter");
        const ImageDesc desc = TransferImage(8u, 1u, 4u);   // 8, 4, 2, 1
        auto image = Image::Create(kit->gpu.device, *kit->allocator, desc);
        REQUIRE(image);
        std::vector<uint8_t> checker(8u * 8u * 4u);
        for (uint32_t y = 0; y < 8u; ++y)
            for (uint32_t x = 0; x < 8u; ++x)
                for (uint32_t c = 0; c < 4u; ++c) checker[(y * 8u + x) * 4u + c] = ((x + y) % 2u) ? 255u : 0u;
        Buffer up = FRG::Test::MakeBuffer(*kit, checker.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
        REQUIRE(up.Write(std::as_bytes(std::span(checker))));
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            RecordBufferToImage(cb, up.Handle(), image->Handle(), desc, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            RecordMipChain(cb, image->Handle(), desc, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        });
        const std::vector<uint8_t> all = LevelsOut(*kit, image->Handle(), desc, (64u + 16u + 4u + 1u) * 4u);
        CHECK_MESSAGE(std::equal(checker.begin(), checker.end(), all.begin()), "level 0 is not the checkerboard uploaded");
        size_t offset = checker.size();
        for (uint32_t level = 1u; level < 4u; ++level)
        {
            const uint32_t side = 8u >> level;
            const size_t count = size_t{side} * side * 4u;
            const auto [low, high] = std::minmax_element(all.begin() + static_cast<std::ptrdiff_t>(offset),
                                                         all.begin() + static_cast<std::ptrdiff_t>(offset + count));
            CHECK_MESSAGE((*low >= 126u && *high <= 129u), "level " << level << ": bytes from " << int(*low) << " to "
                                                                   << int(*high) << ", not the checkerboard's mid-grey (126 to 129)");
            offset += count;
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("RecordClearColorImage, RecordClearDepthStencilImage and RecordBlit record one command each",
         "Given in Commands/Recording.hpp. A clear sets a range of levels and layers to one value without a rendering; a blit "
         "copies one region and scales it, filtered. Each asserts the layouts it needs, and records nothing when they are "
         "wrong. Recorded with synchronization validation on.",
         "Colour: the whole image, then level 1 only, each level read back. Depth: D32_SFLOAT cleared to 0.375. Blit: a 4 x 4 "
         "pattern to 8 x 8 with NEAREST, each texel doubled. Then a wrong layout of each image and a wrong aspect: 5 assertions.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed, and synchronization validation is part of it");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit({}, false, true);
        using namespace FRG::Commands;
        // A transfer write, then another transfer write or a read of the same image.
        auto AfterTransfer = [](VkCommandBuffer cb) {
            VkMemoryBarrier2 m{};
            m.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
            m.srcStageMask = m.dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
            m.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
            m.dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT;
            VkDependencyInfo d{};
            d.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO; d.memoryBarrierCount = 1u; d.pMemoryBarriers = &m;
            vkCmdPipelineBarrier2(cb, &d);
        };

        // Colour: every level and layer red, then level 1 of both layers blue.
        const ImageDesc desc = TransferImage(4u, 2u, 2u);   // levels of 4 x 4 and 2 x 2, two layers
        auto image = Image::Create(kit->gpu.device, *kit->allocator, desc);
        REQUIRE(image);
        VkClearColorValue red{}; red.float32[0] = 1.0f; red.float32[3] = 1.0f;
        VkClearColorValue blue{}; blue.float32[2] = 1.0f; blue.float32[3] = 1.0f;
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            RecordClearColorImage(cb, image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, red);
            AfterTransfer(cb);
            RecordClearColorImage(cb, image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, blue,
                                  VkImageSubresourceRange{VK_IMAGE_ASPECT_COLOR_BIT, 1u, 1u, 0u, VK_REMAINING_ARRAY_LAYERS});
            TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        });
        const std::vector<uint8_t> levels = LevelsOut(*kit, image->Handle(), desc, (16u + 4u) * 2u * 4u);
        size_t wrong = 0u;
        for (size_t t = 0; t < levels.size() / 4u; ++t) {
            const bool level1 = t >= 32u;
            const uint8_t want[4] = {uint8_t(level1 ? 0u : 255u), 0u, uint8_t(level1 ? 255u : 0u), 255u};
            wrong += std::memcmp(&levels[t * 4u], want, 4u) != 0;
        }
        CHECK_MESSAGE(wrong == 0u, wrong << " of 40 texels are not red on level 0 and blue on level 1");

        // Depth: a D32_SFLOAT image cleared to 0.375, read back.
        ImageDesc ddesc = Desc(VK_IMAGE_TYPE_2D, 4u, 4u, 1u, 1u);
        ddesc.format = VK_FORMAT_D32_SFLOAT;
        ddesc.aspect = VK_IMAGE_ASPECT_DEPTH_BIT;   // of the image's own view: colour unless told
        ddesc.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        auto depth = Image::Create(kit->gpu.device, *kit->allocator, ddesc);
        REQUIRE_MESSAGE(depth, "the depth image could not be made: " << (depth ? "" : depth.GetError().Detail()));
        const Buffer down = FRG::Test::MakeBuffer(*kit, 16u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            TransitionImage(cb, depth->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            RecordClearDepthStencilImage(cb, depth->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VkClearDepthStencilValue{0.375f, 0u});
            TransitionImage(cb, depth->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            VkBufferImageCopy r{};
            r.imageSubresource = {VK_IMAGE_ASPECT_DEPTH_BIT, 0u, 0u, 1u};
            r.imageExtent = {4u, 4u, 1u};
            vkCmdCopyImageToBuffer(cb, depth->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, down.Handle(), 1u, &r);
            RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        });
        REQUIRE(down.Invalidate());
        float depths[16];
        std::memcpy(depths, down.MappedData(), sizeof depths);
        CHECK_MESSAGE(std::all_of(std::begin(depths), std::end(depths), [](float v) { return v == 0.375f; }),
                      "the depth image does not hold 0.375 everywhere: the first texel is " << depths[0]);

        // Blit: a 4 x 4 pattern to 8 x 8, NEAREST: texel (x, y) of the result is (x / 2, y / 2) of the source.
        VkFormatProperties properties{};
        vkGetPhysicalDeviceFormatProperties(kit->gpu.device.PhysicalHandle(), VK_FORMAT_R8G8B8A8_UNORM, &properties);
        const VkFormatFeatureFlags blit = VK_FORMAT_FEATURE_BLIT_SRC_BIT | VK_FORMAT_FEATURE_BLIT_DST_BIT;
        FRG_REQUIRE_GPU_SUPPORT((properties.optimalTilingFeatures & blit) == blit, "this GPU cannot blit R8G8B8A8_UNORM");
        const ImageDesc small = TransferImage(4u, 1u, 1u), big = TransferImage(8u, 1u, 1u);
        auto from = Image::Create(kit->gpu.device, *kit->allocator, small);
        auto to = Image::Create(kit->gpu.device, *kit->allocator, big);
        REQUIRE(from);
        REQUIRE(to);
        std::vector<uint8_t> pattern(16u * 4u);
        for (size_t i = 0; i < pattern.size(); ++i) pattern[i] = static_cast<uint8_t>(7u + 13u * i);
        Buffer up = FRG::Test::MakeBuffer(*kit, pattern.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
        REQUIRE(up.Write(std::as_bytes(std::span(pattern))));
        VkImageBlit region{};
        region.srcSubresource = region.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        region.srcOffsets[1] = {4, 4, 1};
        region.dstOffsets[1] = {8, 8, 1};
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            RecordBufferToImage(cb, up.Handle(), from->Handle(), small, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            TransitionImage(cb, to->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            RecordBlit(cb, from->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, to->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, region, VK_FILTER_NEAREST);
            TransitionImage(cb, to->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        });
        const std::vector<uint8_t> doubled = LevelsOut(*kit, to->Handle(), big, 64u * 4u);
        size_t moved = 0u;
        for (uint32_t y = 0; y < 8u; ++y)
            for (uint32_t x = 0; x < 8u; ++x)
                moved += std::memcmp(&doubled[(y * 8u + x) * 4u], &pattern[((y / 2u) * 4u + x / 2u) * 4u], 4u) != 0;
        CHECK_MESSAGE(moved == 0u, moved << " of 64 texels are not the source texel at (x / 2, y / 2)");

        {
            FRG::Test::ExpectAssertions expect;
            RecordClearColorImage(VK_NULL_HANDLE, image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, red);
            RecordClearDepthStencilImage(VK_NULL_HANDLE, depth->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VkClearDepthStencilValue{}, VK_IMAGE_ASPECT_COLOR_BIT);
            RecordBlit(VK_NULL_HANDLE, from->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, to->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, region, VK_FILTER_NEAREST);
            RecordClearDepthStencilImage(VK_NULL_HANDLE, depth->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VkClearDepthStencilValue{});
            RecordBlit(VK_NULL_HANDLE, from->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, to->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, region, VK_FILTER_NEAREST);
            CHECK_MESSAGE(expect.Count() == 5u, expect.Count() << " of the 5 broken rules were asserted");
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A 1D image is a row of texels, sampled across",
         "A 1D image is a lookup table the GPU filters: a gradient, a colour ramp, a falloff curve. It has a width and "
         "nothing else.",
         "Wrong values mean the copy did not fill the image: MakeBufferImageCopy's extent is the whole level, 4 x 1 x 1.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const ImageDesc shape = Desc(VK_IMAGE_TYPE_1D, 4u, 1u, 1u, 1u);
        Image image = MakeTexture(*kit, shape);
        const std::vector<uint8_t> texels{10u, 70u, 130u, 250u};
        Fill(*kit, image, texels, {MakeBufferImageCopy(shape, 0u, 0u, 1u)});
        const auto v = Sample(*kit, test48::k_s1d_comp, image.View(), Filter::Nearest, 4u);
        for (size_t i = 0; i < 4u; ++i)
            CHECK_MESSAGE(Near(v[i], Unorm(texels[i])), "texel " << i << ": " << v[i] * 255.0f << " of 255, not " << int(texels[i]));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A 2D array is filled a layer at a time; a layer is chosen, never blended",
         "Layers are separate pictures that share a size: a shadow map per cascade, a texture per material. Sampling "
         "picks one; a 2D view of one layer sees it alone.",
         "A layer's value in another layer means the copies' baseArrayLayer was wrong. A coordinate between two layers "
         "is rounded to the nearest layer, never blended: 1.4 is layer 1, 1.5 and 1.6 layer 2. The specification's RNE "
         "prefers ties to even and allows rounding a half up, so 2.5 may be layer 2 or 3, and is checked only to be one "
         "of them.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const ImageDesc shape = Desc(VK_IMAGE_TYPE_2D, 2u, 2u, 1u, 4u);
        Image image = MakeTexture(*kit, shape);
        const uint8_t values[4] = {20u, 80u, 140u, 200u};
        std::vector<uint8_t> bytes;
        std::vector<VkBufferImageCopy> regions;
        for (uint32_t layer = 0u; layer < 4u; ++layer)
        {
            regions.push_back(MakeBufferImageCopy(shape, 0u, layer, 1u, bytes.size()));
            bytes.insert(bytes.end(), 4u, values[layer]);
        }
        Fill(*kit, image, bytes, regions);
        const auto v = Sample(*kit, test48::k_s2darray_comp, image.View(), Filter::Linear, 8u);
        for (size_t i = 0; i < 4u; ++i)
            CHECK_MESSAGE(Near(v[i], Unorm(values[i])), "layer " << i << ": " << v[i] * 255.0f << " of 255, not " << int(values[i]));
        CHECK_MESSAGE(Near(v[4], Unorm(values[1])), "layer coordinate 1.4: " << v[4] * 255.0f << " of 255, not layer 1's 80");
        CHECK_MESSAGE(Near(v[5], Unorm(values[2])), "layer coordinate 1.5: " << v[5] * 255.0f << " of 255, not layer 2's 140");
        CHECK_MESSAGE(Near(v[6], Unorm(values[2])), "layer coordinate 1.6: " << v[6] * 255.0f << " of 255, not layer 2's 140");
        CHECK_MESSAGE((Near(v[7], Unorm(values[2])) || Near(v[7], Unorm(values[3]))), "layer coordinate 2.5: " << v[7] * 255.0f << " of 255, neither layer 2 nor 3");
        auto layer2 = ImageView::Create(kit->gpu.device, image.Handle(), shape, View(VK_IMAGE_VIEW_TYPE_2D, 0u, 1u, 2u, 1u));
        REQUIRE(layer2);
        const auto one = Sample(*kit, test48::k_s2d_comp, layer2->Handle(), Filter::Linear, 1u);
        CHECK_MESSAGE(Near(one[0], Unorm(values[2])), "a 2D view of layer 2: " << one[0] * 255.0f << " of 255");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A 3D image is filled whole, and its slices are blended in depth",
         "A 3D image is a volume: fog, a colour grading table, a voxel grid. Unlike an array's layers, its slices are one "
         "texture, and linear filtering mixes neighbouring slices.",
         "Slice values in the wrong place mean the one region did not cover the whole depth (MakeBufferImageCopy's extent "
         "at level 0 is 2 x 2 x 4). Between slices 1 and 2, depth 0.5 is their average; depth 0.4375 is three quarters "
         "of slice 1 and a quarter of slice 2.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const ImageDesc shape = Desc(VK_IMAGE_TYPE_3D, 2u, 2u, 4u, 1u);
        Image image = MakeTexture(*kit, shape);
        const uint8_t values[4] = {20u, 80u, 140u, 200u};
        std::vector<uint8_t> bytes;
        for (uint32_t slice = 0u; slice < 4u; ++slice) bytes.insert(bytes.end(), 4u, values[slice]);
        Fill(*kit, image, bytes, {MakeBufferImageCopy(shape, 0u, 0u, 1u)});
        const auto v = Sample(*kit, test48::k_s3d_comp, image.View(), Filter::Linear, 6u);
        for (size_t i = 0; i < 4u; ++i)
            CHECK_MESSAGE(Near(v[i], Unorm(values[i])), "slice " << i << ": " << v[i] * 255.0f << " of 255, not " << int(values[i]));
        CHECK_MESSAGE(Near(v[4], (Unorm(values[1]) + Unorm(values[2])) / 2.0f, 1.0f / 255.0f), "depth 0.5: " << v[4] * 255.0f << " of 255, not 110");
        CHECK_MESSAGE(Near(v[5], 0.75f * Unorm(values[1]) + 0.25f * Unorm(values[2]), 1.0f / 255.0f), "depth 0.4375: " << v[5] * 255.0f << " of 255, not 95");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("One slice of a 3D image is drawn into through a 2D view",
         "Drawing into a volume is done a slice at a time: each slice, seen through a 2D view, is an attachment like any "
         "other. The other slices are not touched.",
         "A refusal means ImageViewProblems rejected a valid 2D view of a 2D_ARRAY_COMPATIBLE image (the slice is counted "
         "against the depth). Other slices changed mean the view's range was not the one slice.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const ImageDesc shape = Desc(VK_IMAGE_TYPE_3D, 2u, 2u, 4u, 1u, 1u, VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT);
        auto built = ImageBuilder().SetType(VK_IMAGE_TYPE_3D).SetExtent(2u, 2u, 4u).SetFormat(VK_FORMAT_R8_UNORM)
                         .AddFlags(VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT)
                         .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                         .Build(kit->gpu.device, *kit->allocator);
        REQUIRE_MESSAGE(built, "no 3D image: " << (built ? "" : built.GetError().Detail()));
        auto slice = ImageView::Create(kit->gpu.device, built->Handle(), shape, View(VK_IMAGE_VIEW_TYPE_2D, 0u, 1u, 2u, 1u));
        REQUIRE_MESSAGE(slice, "a 2D view of slice 2 was refused: " << (slice ? "" : slice.GetError().Detail()));
        Buffer staging = FRG::Test::MakeBuffer(*kit, 16u, VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        std::memset(staging.MappedData(), 7, 16u);
        const VkBufferImageCopy whole = MakeBufferImageCopy(shape, 0u, 0u, 1u);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            TransitionImage(cb, built->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdCopyBufferToImage(cb, staging.Handle(), built->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &whole);
            TransitionImage(cb, built->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
            VkRenderingAttachmentInfo a{};
            a.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
            a.imageView = slice->Handle();
            a.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            a.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
            a.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            a.clearValue.color = {{1.0f, 0.0f, 0.0f, 1.0f}};
            VkRenderingInfo ri{};
            ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
            ri.renderArea = {{0, 0}, {2u, 2u}};
            ri.layerCount = 1u;
            ri.colorAttachmentCount = 1u;
            ri.pColorAttachments = &a;
            vkCmdBeginRendering(cb, &ri);
            vkCmdEndRendering(cb);
            TransitionImage(cb, built->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            vkCmdCopyImageToBuffer(cb, built->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, staging.Handle(), 1u, &whole);
            RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        });
        uint8_t out[16];
        std::memcpy(out, staging.MappedData(), 16u);
        for (uint32_t s = 0u; s < 4u; ++s)
            for (uint32_t t = 0u; t < 4u; ++t)
                CHECK_MESSAGE(out[s * 4u + t] == (s == 2u ? 255u : 7u), "slice " << s << ", texel " << t << ": " << int(out[s * 4u + t]));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A cube array is cubes of six faces, sampled by direction and cube",
         "A cube array holds several environment maps, or one shadow cube per point light, and a shader picks the cube "
         "by number. It needs the imageCubeArray feature.",
         "A face's value under another direction means the layers were filled out of order: layer 6c + f is face f "
         "(+X, -X, +Y, -Y, +Z, -Z) of cube c. A refusal names the feature: DeviceBuilder::SetImageCubeArray(true).")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        {
            auto plain = FRG::Test::MakeKit();
            VkPhysicalDeviceFeatures offered{};
            vkGetPhysicalDeviceFeatures(plain->gpu.device.PhysicalHandle(), &offered);
            FRG_REQUIRE_GPU_SUPPORT(offered.imageCubeArray == VK_TRUE, "the GPU lacks imageCubeArray");
        }
        auto kit = FRG::Test::MakeKit([](DeviceBuilder& b) { b.SetImageCubeArray(true); });
        ImageDesc shape = Desc(VK_IMAGE_TYPE_2D, 2u, 2u, 1u, 12u, 1u, VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT);
        shape.viewType = VK_IMAGE_VIEW_TYPE_CUBE_ARRAY;
        Image image = MakeTexture(*kit, shape);
        std::vector<uint8_t> bytes;
        for (uint32_t layer = 0u; layer < 12u; ++layer) bytes.insert(bytes.end(), 4u, uint8_t(10u + 20u * layer));
        Fill(*kit, image, bytes, {MakeBufferImageCopy(shape, 0u, 0u, 12u)});
        const auto v = Sample(*kit, test48::k_scubearray_comp, image.View(), Filter::Nearest, 12u);
        for (uint32_t i = 0u; i < 12u; ++i)
            CHECK_MESSAGE(Near(v[i], Unorm(uint8_t(10u + 20u * i))), "cube " << i / 6u << ", face " << i % 6u << ": " << v[i] * 255.0f << " of 255, not "
                                                                         << 10u + 20u * i);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
