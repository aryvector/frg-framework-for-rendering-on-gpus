// Lesson 48's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 48 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer (answer/src/Resources/ImageView.cpp), which is linked first, so the answer's
// definitions are what runs. The byhand_ traces check the By-hand answers and the further cases.
// The GPU traces (Steps 12 to 14) run on this machine's lavapipe (llvmpipe, Vulkan 1.4.318) with validation layer
// 1.4.357 and synchronization validation on, through the framework's own Instance, Device, MemoryAllocator and
// CommandPool, made as the tests' MakeKit makes them, and under a messenger that answers VK_TRUE, as the tests'
// StopReportedCalls does: a reported call stops in the layer.
#include <Commands/Command.hpp>
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Resources/ImageView.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Commands;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;

static bool Is(const std::vector<std::string>& m, std::initializer_list<std::string> exactly)
{
    if (m.size() != exactly.size()) return false;
    size_t i = 0;
    for (const std::string& e : exactly) if (m[i++] != e) return false;
    return true;
}
static bool Same(VkExtent3D e, uint32_t w, uint32_t h, uint32_t d) { return e.width == w && e.height == h && e.depth == d; }
// An image description and a view, as the tables on the page give them.
static ImageDesc Img(VkImageType type, uint32_t w, uint32_t h, uint32_t d, uint32_t layers, uint32_t levels = 1u,
                     VkImageCreateFlags flags = 0u)
{
    ImageDesc x;
    x.type = type; x.extent = {w, h}; x.depth = d; x.arrayLayers = layers; x.mipLevels = levels; x.flags = flags;
    return x;
}
static ImageViewDesc Vw(VkImageViewType type, uint32_t baseLevel, uint32_t levels, uint32_t baseLayer, uint32_t layers)
{
    ImageViewDesc v;
    v.type = type; v.range = {VK_IMAGE_ASPECT_COLOR_BIT, baseLevel, levels, baseLayer, layers};
    return v;
}
static DeviceFeatures Cubes(bool on) { DeviceFeatures f; f.imageCubeArray = on; return f; }
constexpr VkImageType T1 = VK_IMAGE_TYPE_1D, T2 = VK_IMAGE_TYPE_2D, T3 = VK_IMAGE_TYPE_3D;
constexpr VkImageViewType V1 = VK_IMAGE_VIEW_TYPE_1D, V2 = VK_IMAGE_VIEW_TYPE_2D, V3 = VK_IMAGE_VIEW_TYPE_3D,
                          VC = VK_IMAGE_VIEW_TYPE_CUBE, V1A = VK_IMAGE_VIEW_TYPE_1D_ARRAY, V2A = VK_IMAGE_VIEW_TYPE_2D_ARRAY,
                          VCA = VK_IMAGE_VIEW_TYPE_CUBE_ARRAY;
constexpr uint32_t ALL_LEVELS = VK_REMAINING_MIP_LEVELS, ALL_LAYERS = VK_REMAINING_ARRAY_LAYERS;
constexpr VkImageCreateFlags CUBE = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT, SLICES = VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT;

// =====================================================================================================================
// Step 9: the size of a level
TRACE(step9)
{
    VkExtent3D volume{256u, 64u, 16u};                    // a 3D image's level 0: 256 x 64, 16 deep
    VkExtent3D one = MipExtent(volume, 1u);               // one: 128 x 32 x 8
    CHECK(Same(one, 128u, 32u, 8u));
    VkExtent3D five = MipExtent(volume, 5u);              // five: 8 x 2 x 1: the depth stopped at 1
    CHECK(Same(five, 8u, 2u, 1u));
    WRONG("mip_no_floor", Same(five, 8u, 2u, 0u));
    VkExtent3D far = MipExtent(volume, 40u);              // far: 1 x 1 x 1
    CHECK(Same(far, 1u, 1u, 1u));
    ImageDesc desc;                                       // desc: 2D, depth 1 (the defaults)
    desc.type = VK_IMAGE_TYPE_3D;
    desc.extent = {32u, 16u};
    desc.depth = 8u;                                      // desc: a 3D image of 32 x 16, 8 deep
    VkExtent3D e = ExtentOf(desc);                        // e: 32 x 16 x 8
    CHECK(Same(e, 32u, 16u, 8u));
    WRONG("extent_depth_1", Same(e, 32u, 16u, 1u));
}

// Step 9's further cases and By-hand
TRACE(byhand_step9)
{
    CHECK(Same(MipExtent({5u, 3u, 7u}, 1u), 2u, 1u, 3u));          // halved, rounded down
    CHECK(Same(MipExtent({4096u, 1u, 1u}, 32u), 1u, 1u, 1u));
    const VkExtent3D far = MipExtent({4096u, 4096u, 1u}, 40u);
    CHECK(Same(far, 1u, 1u, 1u));
    CHECK((40u & 31u) == 8u && (4096u >> 8u) == 16u);                // arithmetic: the low five bits of 40 are 8
    // By hand: shifted by the level's low five bits: 4096 >> 8 = 16
    WRONG("mip_low_bits", Same(far, 16u, 16u, 1u));
    // the walk of the test: 256 x 64 x 16 through ten levels
    const VkExtent3D want[] = {{256u, 64u, 16u}, {128u, 32u, 8u}, {64u, 16u, 4u}, {32u, 8u, 2u}, {16u, 4u, 1u},
                               {8u, 2u, 1u}, {4u, 1u, 1u}, {2u, 1u, 1u}, {1u, 1u, 1u}, {1u, 1u, 1u}};
    bool all = true;
    for (uint32_t level = 0u; level < 10u; ++level)
        all = all && Same(MipExtent({256u, 64u, 16u}, level), want[level].width, want[level].height, want[level].depth);
    CHECK(all);
}

// =====================================================================================================================
// Step 10: the rules
TRACE(step10)
{
    ImageDesc cubes;                                       // cubes: 2D, 1 level, 1 layer (the defaults)
    cubes.extent = {8u, 8u};
    cubes.arrayLayers = 12u;
    cubes.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;      // cubes: 8 x 8, 12 layers, made to be cubes
    DeviceFeatures enabled;                                 // enabled: imageCubeArray off (its default)
    ImageViewDesc view;                                     // view: 2D, level 0, layer 0 (the defaults)
    view.type = VK_IMAGE_VIEW_TYPE_CUBE;
    view.range.baseArrayLayer = 6u;
    view.range.layerCount = 6u;                             // view: a cube of layers 6 to 11
    std::vector<std::string> problems = ImageViewProblems(cubes, view, enabled);   // problems: empty
    CHECK(problems.empty());
    view.range.layerCount = 5u;                             // view: layers 6 to 10
    problems = ImageViewProblems(cubes, view, enabled);
        // problems: "a CUBE view sees 6 layers, not 5 (VUID-VkImageViewCreateInfo-viewType-02960)"
    CHECK(Is(problems, {"a CUBE view sees 6 layers, not 5 (VUID-VkImageViewCreateInfo-viewType-02960)"}));
    view.range.layerCount = VK_REMAINING_ARRAY_LAYERS;      // view: layers 6 to the end, 11
    problems = ImageViewProblems(cubes, view, enabled);     // problems: empty: the rest is 6
    CHECK(problems.empty());
    WRONG("rest_as_one", Is(problems, {"a CUBE view sees 6 layers, not 1 (VUID-VkImageViewCreateInfo-viewType-02962)"}));
    view.type = VK_IMAGE_VIEW_TYPE_CUBE_ARRAY;              // view: a cube array of layers 6 to 11
    problems = ImageViewProblems(cubes, view, enabled);
        // problems: "a CUBE_ARRAY view needs the imageCubeArray feature: DeviceBuilder::SetImageCubeArray(true)
        // (VUID-VkImageViewCreateInfo-viewType-01004)"
    CHECK(Is(problems, {"a CUBE_ARRAY view needs the imageCubeArray feature: DeviceBuilder::SetImageCubeArray(true) "
                        "(VUID-VkImageViewCreateInfo-viewType-01004)"}));
}

// Step 10, the first table: the type, the cube, the feature
TRACE(byhand_step10_type)
{
    const DeviceFeatures on = Cubes(true), off = Cubes(false);
    CHECK(Is(ImageViewProblems(Img(T2, 8u, 8u, 1u, 1u), Vw(V3, 0u, 1u, 0u, 1u), on),
             {"a 3D view cannot be made of a 2D image (VUID-VkImageViewCreateInfo-subResourceRange-01021)"}));
    CHECK(Is(ImageViewProblems(Img(T2, 8u, 8u, 1u, 1u), Vw(V1, 0u, 1u, 0u, 1u), on),
             {"a 1D view cannot be made of a 2D image (VUID-VkImageViewCreateInfo-subResourceRange-01021)"}));
    CHECK(Is(ImageViewProblems(Img(T1, 8u, 1u, 1u, 1u), Vw(V2, 0u, 1u, 0u, 1u), on),
             {"a 2D view cannot be made of a 1D image (VUID-VkImageViewCreateInfo-subResourceRange-01021)"}));
    CHECK(Is(ImageViewProblems(Img(T3, 8u, 8u, 6u, 1u, 1u, CUBE), Vw(VC, 0u, 1u, 0u, 1u), on),
             {"a CUBE view cannot be made of a 3D image (VUID-VkImageViewCreateInfo-subResourceRange-01021)",
              "a CUBE view sees 6 layers, not 1 (VUID-VkImageViewCreateInfo-viewType-02960)"}));
    CHECK(Is(ImageViewProblems(Img(T2, 8u, 8u, 1u, 6u), Vw(VC, 0u, 1u, 0u, 6u), on),
             {"a CUBE view needs an image made with VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT (VUID-VkImageViewCreateInfo-image-01003)"}));
    const auto both = ImageViewProblems(Img(T2, 8u, 8u, 1u, 12u), Vw(VCA, 0u, 1u, 0u, 12u), off);
    CHECK(Is(both, {"a CUBE_ARRAY view needs an image made with VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT "
                    "(VUID-VkImageViewCreateInfo-image-01003)",
                    "a CUBE_ARRAY view needs the imageCubeArray feature: DeviceBuilder::SetImageCubeArray(true) "
                    "(VUID-VkImageViewCreateInfo-viewType-01004)"}));
    // By hand: the feature's check written as else if, after the flag's: only the first
    WRONG("feature_else_if", Is(both, {"a CUBE_ARRAY view needs an image made with VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT "
                                       "(VUID-VkImageViewCreateInfo-image-01003)"}));
    CHECK(ImageViewProblems(Img(T2, 8u, 8u, 1u, 12u, 1u, CUBE), Vw(VC, 0u, 1u, 0u, 6u), off).empty());
}

// Step 10, the second table: 2D views of a 3D image's slices
TRACE(byhand_step10_slices)
{
    const DeviceFeatures on = Cubes(true);
    CHECK(Is(ImageViewProblems(Img(T3, 8u, 8u, 4u, 1u), Vw(V2, 0u, 1u, 0u, 1u), on),
             {"a 2D view of a 3D image needs an image made with VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT "
              "(VUID-VkImageViewCreateInfo-image-06728)"}));
    CHECK(Is(ImageViewProblems(Img(T3, 8u, 8u, 4u, 1u), Vw(V2, 0u, 1u, 1u, 1u), on),
             {"a 2D view of a 3D image needs an image made with VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT "
              "(VUID-VkImageViewCreateInfo-image-06728)",
              "the view starts at layer 1; the image has 1 (VUID-VkImageViewCreateInfo-image-06724)",
              "the view sees layers 1 to 1; the image has 1 (VUID-VkImageViewCreateInfo-subresourceRange-06725)"}));
    CHECK(Is(ImageViewProblems(Img(T3, 8u, 8u, 4u, 1u), Vw(V2A, 0u, 1u, 0u, 1u), on),
             {"a 2D_ARRAY view of a 3D image needs an image made with VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT "
              "(VUID-VkImageViewCreateInfo-image-06723)"}));
    const ImageDesc volume = Img(T3, 8u, 8u, 4u, 1u, 3u, SLICES);
    CHECK(Is(ImageViewProblems(volume, Vw(V2A, 0u, 2u, 0u, 2u), on),
             {"a 2D_ARRAY view of a 3D image sees one mip level, not 2 (VUID-VkImageViewCreateInfo-image-04970)"}));
    const auto rest = ImageViewProblems(Img(T3, 8u, 8u, 4u, 1u, 1u, SLICES), Vw(V2, 0u, ALL_LEVELS, 0u, 1u), on);
    CHECK(Is(rest, {"a 2D view of a 3D image sees one mip level, not VK_REMAINING_MIP_LEVELS "
                    "(VUID-VkImageViewCreateInfo-image-04970)"}));
    // By hand: "the rest" worked out before 04970, as the validation layer does: one level, so nothing
    WRONG("levels_rest_worked_out", rest.empty());
    // By hand: VK_REMAINING_MIP_LEVELS taken as a count for 01718: 0 + 4294967295 levels
    WRONG("levels_rest_as_count",
          Is(rest, {"the view sees mip levels 0 to 4294967294; the image has 1 (VUID-VkImageViewCreateInfo-subresourceRange-01718)",
                    "a 2D view of a 3D image sees one mip level, not VK_REMAINING_MIP_LEVELS "
                    "(VUID-VkImageViewCreateInfo-image-04970)"}));
    CHECK(VK_REMAINING_MIP_LEVELS == 4294967295u);
    CHECK(Is(ImageViewProblems(volume, Vw(V2, 0u, 1u, 4u, 1u), on),
             {"the view starts at slice 4; the 3D image has 4 slices at mip level 0 (VUID-VkImageViewCreateInfo-image-02724)",
              "the view sees slices 4 to 4; the 3D image has 4 slices at mip level 0 "
              "(VUID-VkImageViewCreateInfo-subresourceRange-02725)"}));
    const auto level1 = ImageViewProblems(volume, Vw(V2A, 1u, 1u, 1u, 2u), on);
    CHECK(Is(level1, {"the view sees slices 1 to 2; the 3D image has 2 slices at mip level 1 "
                      "(VUID-VkImageViewCreateInfo-subresourceRange-02725)"}));
    // By hand: the slices counted at level 0, the image's depth: 4, so slices 1 and 2 fit
    WRONG("slices_at_level0", level1.empty());
    CHECK(ImageViewProblems(volume, Vw(V2A, 2u, 1u, 0u, 1u), on).empty());
}

// Step 10, the third table: levels and layers inside the image
TRACE(byhand_step10_ranges)
{
    const DeviceFeatures on = Cubes(true);
    const ImageDesc image = Img(T2, 8u, 8u, 1u, 4u, 3u);
    CHECK(Is(ImageViewProblems(image, Vw(V2A, 3u, 1u, 0u, 4u), on),
             {"the view starts at mip level 3; the image has 3 (VUID-VkImageViewCreateInfo-subresourceRange-01478)",
              "the view sees mip levels 3 to 3; the image has 3 (VUID-VkImageViewCreateInfo-subresourceRange-01718)"}));
    CHECK(Is(ImageViewProblems(image, Vw(V2A, 1u, 3u, 0u, 4u), on),
             {"the view sees mip levels 1 to 3; the image has 3 (VUID-VkImageViewCreateInfo-subresourceRange-01718)"}));
    CHECK(Is(ImageViewProblems(image, Vw(V2A, 0u, 0u, 0u, 4u), on),
             {"the view sees no mip levels (VUID-VkImageSubresourceRange-levelCount-01720)"}));
    CHECK(Is(ImageViewProblems(image, Vw(V2A, 3u, ALL_LEVELS, 0u, 4u), on),
             {"the view starts at mip level 3; the image has 3 (VUID-VkImageViewCreateInfo-subresourceRange-01478)"}));
    CHECK(Is(ImageViewProblems(image, Vw(V2A, 0u, 1u, 4u, 1u), on),
             {"the view starts at layer 4; the image has 4 (VUID-VkImageViewCreateInfo-image-06724)",
              "the view sees layers 4 to 4; the image has 4 (VUID-VkImageViewCreateInfo-subresourceRange-06725)"}));
    const auto past = ImageViewProblems(image, Vw(V2A, 0u, 1u, 2u, 3u), on);
    CHECK(Is(past, {"the view sees layers 2 to 4; the image has 4 (VUID-VkImageViewCreateInfo-subresourceRange-06725)"}));
    // By hand: "first to last" written with the last as first + count
    WRONG("range_last_plus_one",
          Is(past, {"the view sees layers 2 to 5; the image has 4 (VUID-VkImageViewCreateInfo-subresourceRange-06725)"}));
    CHECK(Is(ImageViewProblems(image, Vw(V2A, 0u, 1u, 4u, ALL_LAYERS), on),
             {"the view starts at layer 4; the image has 4 (VUID-VkImageViewCreateInfo-image-06724)"}));
    CHECK(Is(ImageViewProblems(image, Vw(V2A, 0u, 1u, 0u, 0u), on),
             {"the view sees layers none; the image has 4 (VUID-VkImageViewCreateInfo-subresourceRange-06725)"}));
    CHECK(Is(ImageViewProblems(image, Vw(V2, 0u, 1u, 0u, 2u), on),
             {"a 2D view sees one layer, not 2 (VUID-VkImageViewCreateInfo-imageViewType-04973)"}));
    CHECK(Is(ImageViewProblems(image, Vw(V2, 0u, 1u, 2u, ALL_LAYERS), on),
             {"a 2D view sees one layer, not 2 (VUID-VkImageViewCreateInfo-imageViewType-04974)"}));
}

// Step 10, the fourth table: how many layers a cube sees; samples; formats
TRACE(byhand_step10_counts)
{
    const DeviceFeatures on = Cubes(true);
    const ImageDesc cubes = Img(T2, 8u, 8u, 1u, 12u, 1u, CUBE);
    CHECK(Is(ImageViewProblems(cubes, Vw(VC, 0u, 1u, 2u, ALL_LAYERS), on),
             {"a CUBE view sees 6 layers, not 10 (VUID-VkImageViewCreateInfo-viewType-02962)"}));
    CHECK(Is(ImageViewProblems(cubes, Vw(VCA, 0u, 1u, 0u, 9u), on),
             {"a CUBE_ARRAY view sees a multiple of 6 layers, not 9 (VUID-VkImageViewCreateInfo-viewType-02961)"}));
    CHECK(Is(ImageViewProblems(cubes, Vw(VCA, 0u, 1u, 3u, ALL_LAYERS), on),
             {"a CUBE_ARRAY view sees a multiple of 6 layers, not 9 (VUID-VkImageViewCreateInfo-viewType-02963)"}));
    CHECK(Is(ImageViewProblems(cubes, Vw(VCA, 0u, 1u, 12u, ALL_LAYERS), on),
             {"the view starts at layer 12; the image has 12 (VUID-VkImageViewCreateInfo-image-06724)"}));
    const auto twelve = ImageViewProblems(cubes, Vw(VCA, 0u, 1u, 0u, ALL_LAYERS), on);
    CHECK(twelve.empty());
    // By hand: "the rest" taken as 1 for the counting rules: a cube array of the rest, 12, is refused
    WRONG("rest_as_one", Is(twelve, {"a CUBE_ARRAY view sees a multiple of 6 layers, not 1 "
                                     "(VUID-VkImageViewCreateInfo-viewType-02963)"}));
    ImageDesc ms = Img(T2, 8u, 8u, 1u, 6u);
    ms.samples = VK_SAMPLE_COUNT_4_BIT;
    CHECK(Is(ImageViewProblems(ms, Vw(VC, 0u, 1u, 0u, 6u), on),
             {"a CUBE view needs an image made with VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT (VUID-VkImageViewCreateInfo-image-01003)",
              "an image of 4 samples has only 2D and 2D_ARRAY views, not CUBE (VUID-VkImageViewCreateInfo-image-04972)"}));
    ImageDesc unorm = Img(T2, 8u, 8u, 1u, 1u);
    unorm.format = VK_FORMAT_R8G8B8A8_UNORM;
    ImageViewDesc srgb = Vw(V2, 0u, 1u, 0u, 1u);
    srgb.format = VK_FORMAT_R8G8B8A8_SRGB;
    CHECK(Is(ImageViewProblems(unorm, srgb, on),
             {"the view's format VK_FORMAT_R8G8B8A8_SRGB is not the image's VK_FORMAT_R8G8B8A8_UNORM, and the image was not "
              "made with VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT (VUID-VkImageViewCreateInfo-image-12397)"}));
    unorm.flags = VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT;
    CHECK(ImageViewProblems(unorm, srgb, on).empty());
    unorm.flags = 0u;
    srgb.format = VK_FORMAT_R8G8B8A8_UNORM;
    CHECK(ImageViewProblems(unorm, srgb, on).empty());
    srgb.format = VK_FORMAT_UNDEFINED;
    CHECK(ImageViewProblems(unorm, srgb, on).empty());
}

// Step 10: the views that keep every rule (the test's own list)
TRACE(byhand_step10_valid)
{
    const DeviceFeatures on = Cubes(true);
    ImageDesc ms1 = Img(T2, 8u, 8u, 1u, 1u), ms2 = Img(T2, 8u, 8u, 1u, 2u);
    ms1.samples = ms2.samples = VK_SAMPLE_COUNT_4_BIT;
    ImageDesc mutableUnorm = Img(T2, 8u, 8u, 1u, 1u, 1u, VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT);
    mutableUnorm.format = VK_FORMAT_R8G8B8A8_UNORM;
    ImageViewDesc srgb = Vw(V2, 0u, 1u, 0u, 1u);
    srgb.format = VK_FORMAT_R8G8B8A8_SRGB;
    CHECK(ImageViewProblems(Img(T1, 64u, 1u, 1u, 1u), Vw(V1, 0u, 1u, 0u, 1u), on).empty());
    CHECK(ImageViewProblems(Img(T1, 64u, 1u, 1u, 4u), Vw(V1A, 0u, 1u, 0u, 4u), on).empty());
    CHECK(ImageViewProblems(Img(T2, 8u, 8u, 1u, 4u), Vw(V2, 0u, 1u, 3u, 1u), on).empty());
    CHECK(ImageViewProblems(Img(T2, 8u, 8u, 1u, 4u, 4u), Vw(V2A, 1u, ALL_LEVELS, 1u, ALL_LAYERS), on).empty());
    CHECK(ImageViewProblems(Img(T2, 8u, 8u, 1u, 6u, 1u, CUBE), Vw(VC, 0u, 1u, 0u, 6u), on).empty());
    CHECK(ImageViewProblems(Img(T2, 8u, 8u, 1u, 6u, 1u, CUBE), Vw(V2, 0u, 1u, 4u, 1u), on).empty());
    CHECK(ImageViewProblems(Img(T3, 8u, 8u, 4u, 1u, 3u), Vw(V3, 0u, 3u, 0u, 1u), on).empty());
    CHECK(ImageViewProblems(Img(T3, 8u, 8u, 4u, 1u, 1u, SLICES), Vw(V2, 0u, 1u, 3u, 1u), on).empty());
    CHECK(ImageViewProblems(Img(T3, 8u, 8u, 4u, 1u, 2u, SLICES), Vw(V2A, 1u, 1u, 0u, 2u), on).empty());
    CHECK(ImageViewProblems(ms1, Vw(V2, 0u, 1u, 0u, 1u), on).empty());
    CHECK(ImageViewProblems(ms2, Vw(V2A, 0u, 1u, 0u, 2u), on).empty());
    CHECK(ImageViewProblems(mutableUnorm, srgb, on).empty());
}

// =====================================================================================================================
// Step 11: the create info, and the copy of a level
TRACE(step11)
{
    ImageDesc array;                                       // array: 2D, R8G8B8A8_UNORM, colour aspect (the defaults)
    array.extent = {16u, 8u};
    array.mipLevels = 3u;
    array.arrayLayers = 6u;                                // array: 16 x 8, 3 levels, 6 layers
    ImageViewDesc layer2;                                  // layer2: 2D, format UNDEFINED, level 0, layer 0
    layer2.range.baseArrayLayer = 2u;                      // layer2: layer 2
    layer2.components = {VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_ONE};
                                                           // layer2: grey from red, opaque
    VkImage image = reinterpret_cast<VkImage>(uintptr_t{0x48});      // a made-up handle: nothing here calls Vulkan
    VkImageViewCreateInfo info = MakeViewCreateInfo(image, array, layer2);
        // info: sType IMAGE_VIEW_CREATE_INFO, pNext null, image 0x48, viewType 2D, format R8G8B8A8_UNORM,
        // components and subresourceRange layer2's
    CHECK(info.sType == VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO && info.pNext == nullptr && info.flags == 0u);
    CHECK(info.image == image && info.viewType == VK_IMAGE_VIEW_TYPE_2D && info.format == VK_FORMAT_R8G8B8A8_UNORM);
    CHECK(std::memcmp(&info.components, &layer2.components, sizeof info.components) == 0);
    CHECK(std::memcmp(&info.subresourceRange, &layer2.range, sizeof info.subresourceRange) == 0);
    WRONG("format_from_view", info.format == VK_FORMAT_UNDEFINED);
    VkBufferImageCopy copy = MakeBufferImageCopy(array, 1u, 2u, 3u, 256u);
        // copy: from byte 256, packed (row length 0, image height 0); colour, level 1, layers 2 to 4;
        // image offset 0, 0, 0; extent 8 x 4 x 1, all of level 1
    CHECK(copy.bufferOffset == 256u && copy.bufferRowLength == 0u && copy.bufferImageHeight == 0u);
    CHECK(copy.imageSubresource.aspectMask == VK_IMAGE_ASPECT_COLOR_BIT && copy.imageSubresource.mipLevel == 1u &&
          copy.imageSubresource.baseArrayLayer == 2u && copy.imageSubresource.layerCount == 3u);
    CHECK(copy.imageOffset.x == 0 && copy.imageOffset.y == 0 && copy.imageOffset.z == 0);
    CHECK(Same(copy.imageExtent, 8u, 4u, 1u));
    WRONG("extent_level0", Same(copy.imageExtent, 16u, 8u, 1u));
}

// Step 11's further cases and By-hand
TRACE(byhand_step11)
{
    ImageDesc array = Img(T2, 16u, 8u, 1u, 6u, 3u);
    ImageViewDesc view = Vw(V2, 0u, 1u, 2u, 1u);
    view.format = VK_FORMAT_R8G8B8A8_SRGB;
    CHECK(MakeViewCreateInfo(reinterpret_cast<VkImage>(uintptr_t{0x48}), array, view).format == VK_FORMAT_R8G8B8A8_SRGB);
    const VkBufferImageCopy level1 = MakeBufferImageCopy(Img(T3, 16u, 16u, 8u, 1u, 2u), 1u, 0u, 1u);
    CHECK(Same(level1.imageExtent, 8u, 8u, 4u) && level1.bufferOffset == 0u);
    // By hand: the extent made with a depth of 1: one slice of level 1's 4
    WRONG("extent_flat", Same(level1.imageExtent, 8u, 8u, 1u));
    ImageDesc depth = Img(T2, 4u, 4u, 1u, 1u);
    depth.format = VK_FORMAT_D32_SFLOAT;
    depth.aspect = VK_IMAGE_ASPECT_DEPTH_BIT;
    CHECK(MakeBufferImageCopy(depth, 0u, 0u, 1u).imageSubresource.aspectMask == VK_IMAGE_ASPECT_DEPTH_BIT);
}

// =====================================================================================================================
// The GPU traces: Steps 12 to 14
static std::vector<std::string> g_reports;
static VKAPI_ATTR VkBool32 VKAPI_CALL Keep(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                           const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (!(severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)) return VK_FALSE;
    g_reports.push_back(data->pMessageIdName ? data->pMessageIdName : "");
    if (*::trace::Variant())   // a wrong version prints each report whole: the By-hand answers quote them
        std::printf("  report: %s\n    %.600s\n", g_reports.back().c_str(), data->pMessage ? data->pMessage : "");
    return VK_TRUE;
}
static bool Reported(const std::string& id)
{
    return std::any_of(g_reports.begin(), g_reports.end(), [&](const std::string& r) { return r.find(id) != std::string::npos; });
}
struct Kit
{
    Instance instance;
    Device   device;
    std::optional<MemoryAllocator> allocator;
    std::optional<CommandPool>     pool;
    VkDebugUtilsMessengerEXT       keep{VK_NULL_HANDLE};
    ~Kit()
    {
        pool.reset();
        allocator.reset();
        const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance.Handle(), "vkDestroyDebugUtilsMessengerEXT"));
        if (keep && destroy) destroy(instance.Handle(), keep, nullptr);
    }
};
static Kit* g_kit = nullptr;
static std::unique_ptr<Kit> MakeKit(bool cubeArrays = false)
{
    static VkValidationFeatureEnableEXT kSync = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
    static VkValidationFeaturesEXT features{};
    features.sType = VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT;
    features.enabledValidationFeatureCount = 1u;
    features.pEnabledValidationFeatures = &kSync;
    static const VkBool32 kOn = VK_TRUE;
    static const VkLayerSettingEXT kShaderAccesses{"VK_LAYER_KHRONOS_validation", "syncval_shader_accesses_heuristic",
                                                   VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1u, &kOn};
    static VkLayerSettingsCreateInfoEXT settings{};
    settings.sType = VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT;
    settings.settingCount = 1u;
    settings.pSettings = &kShaderAccesses;
    InstanceBuilder ib;
    ib.SetApplicationName("lesson 48 traces").SetValidation(true);
    ib.AddOptionalExtension("VK_EXT_validation_features").AddExtensionStruct(&features).AddExtensionStruct(&settings);
    auto instance = ib.Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    if (cubeArrays) builder.SetImageCubeArray(true);
    auto device = builder.Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
    std::unique_ptr<Kit> kit(new Kit{std::move(instance).Value(), std::move(device).Value(), std::nullopt, std::nullopt});
    kit->allocator.emplace(AllocatorBuilder().Build(kit->device).Value());
    CommandPoolDesc desc;
    desc.queueFamily = kit->device.GraphicsQueue().FamilyIndex();
    kit->pool.emplace(CommandPool::Create(kit->device, desc).Value());
    VkDebugUtilsMessengerCreateInfoEXT mi{};
    mi.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    mi.pfnUserCallback = Keep;
    const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(kit->instance.Handle(), "vkCreateDebugUtilsMessengerEXT"));
    if (create) create(kit->instance.Handle(), &mi, nullptr, &kit->keep);
    g_kit = kit.get();
    g_reports.clear();
    return kit;
}
#define KIT(...)                                                                    \
    auto kit = MakeKit(__VA_ARGS__);                                                \
    [[maybe_unused]] const Device& device = kit->device;                            \
    [[maybe_unused]] MemoryAllocator& allocator = *kit->allocator;                  \
    [[maybe_unused]] CommandPool& pool = *kit->pool

// A log sink and an assertion counter, for what the traces claim of them.
struct Captured
{
    std::shared_ptr<MemorySink> sink = std::make_shared<MemorySink>();
    Captured() { Log::AddSink(sink); }
    ~Captured() { Log::ClearSinks(); }
    size_t Errors(const char* category = nullptr) const
    {
        size_t n = 0;
        for (const LogRecord& r : sink->Records())
            n += r.level == LogLevel::Error && (!category || r.category == category);
        return n;
    }
    bool Holds(const char* text) const
    {
        for (const LogRecord& r : sink->Records()) if (r.message.find(text) != std::string::npos) return true;
        return false;
    }
};
// A host-visible buffer holding these bytes (Lesson 15's helpers).
static Buffer Upload(const std::vector<uint8_t>& bytes)
{
    Buffer b = BufferBuilder().SetSize(bytes.size()).AddUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT)
                   .SetMemory(MemoryUsage::HostVisible).Build(g_kit->device, *g_kit->allocator).Value();
    std::memcpy(b.MappedData(), bytes.data(), bytes.size());
    return b;
}
static ErrorCode g_copyOut = ErrorCode::None;   // what LevelsOut's ImmediateSubmit returned: None for success
// Every level (all layers) of an image in TRANSFER_SRC_OPTIMAL, copied out one after another, as the tests' LevelsOut.
static std::vector<uint8_t> LevelsOut(VkImage image, const ImageDesc& desc)
{
    VkDeviceSize bytes = 0u;
    for (uint32_t level = 0u; level < desc.mipLevels; ++level)
    {
        const VkExtent3D e = MipExtent(ExtentOf(desc), level);
        bytes += VkDeviceSize{e.width} * e.height * 4u * desc.arrayLayers;
    }
    Buffer down = BufferBuilder().SetSize(bytes).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(MemoryUsage::HostCached)
                      .Build(g_kit->device, *g_kit->allocator).Value();
    std::memset(down.MappedData(), 0xEE, bytes);
    auto ran = ImmediateSubmit(g_kit->device, *g_kit->pool, [&](VkCommandBuffer cb) {
        VkDeviceSize offset = 0u;
        for (uint32_t level = 0u; level < desc.mipLevels; ++level)
        {
            const VkBufferImageCopy r = MakeBufferImageCopy(desc, level, 0u, desc.arrayLayers, offset);
            vkCmdCopyImageToBuffer(cb, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, down.Handle(), 1u, &r);
            offset += VkDeviceSize{r.imageExtent.width} * r.imageExtent.height * 4u * desc.arrayLayers;
        }
        RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });
    g_copyOut = ran ? ErrorCode::None : ran.GetError().Code();
    if (*::trace::Variant())
        std::printf("  [LevelsOut%s] the copy out: %s\n", ::trace::Variant(), std::string(ran ? "success" : NameOf(g_copyOut)).c_str());
    (void)down.Invalidate();
    const auto* p = static_cast<const uint8_t*>(down.MappedData());
    return std::vector<uint8_t>(p, p + bytes);
}
static void Range(const std::vector<uint8_t>& v, size_t from, size_t count, int& low, int& high)
{
    low = 256; high = -1;
    for (size_t i = from; i < from + count && i < v.size(); ++i) { low = std::min<int>(low, v[i]); high = std::max<int>(high, v[i]); }
}

// The wrong versions of Steps 9 to 11 change functions the GPU traces call: the GPU traces run only for the answer and
// for the wrong versions they are about.
static bool SkipGpu()
{
    const char* v = ::trace::Variant();
    static const char* const gpu[] = {"rules_not_asked", "features_off", "deleter_noop", "one_layer", "blit_nearest",
                                      "whole_image_barrier", "no_last_move"};
    if (!*v) return false;
    for (const char* g : gpu) if (std::strcmp(v, g) == 0) return false;
    return true;
}

// Step 12: a view of your own
TRACE(step12)
{
    if (SkipGpu()) return;                                                                                         //~
    KIT();                                                                                                         //~
    Captured log;                                                                                                  //~
    ImageDesc shape;                                        // shape: 2D, R8G8B8A8_UNORM, 1 level, 1 layer (the defaults)
    shape.extent = {8u, 8u};
    shape.arrayLayers = 4u;
    shape.usage = VK_IMAGE_USAGE_SAMPLED_BIT;               // shape: 8 x 8, 4 layers, to be sampled
    Image image = Image::Create(device, allocator, shape).Value();   // image: made (Lesson 26), with its own view
    ImageViewDesc faces;                                    // faces: 2D, level 0, layer 0 (the defaults)
    faces.type = VK_IMAGE_VIEW_TYPE_CUBE;
    faces.range.layerCount = 4u;
    faces.debugName = "faces";                              // faces: a cube of layers 0 to 3, named
    Result<ImageView> broken = ImageView::Create(device, image.Handle(), shape, faces);
        // broken: an InvalidArgument error, "the image view 'faces' breaks 2 rules:" and two lines, 01003's and 02960's;
        // one Error record, category Image; no vkCreateImageView, so the validation layer reports nothing
    CHECK(!broken && broken.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(!broken && broken.GetError().Detail() ==
          "the image view 'faces' breaks 2 rules:\n"
          "  a CUBE view needs an image made with VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT (VUID-VkImageViewCreateInfo-image-01003)\n"
          "  a CUBE view sees 6 layers, not 4 (VUID-VkImageViewCreateInfo-viewType-02960)");
    CHECK(log.Errors() == 1u && log.Errors("Image") == 1u);
    CHECK(g_reports.empty());
    // By hand: the rules not asked: Vulkan is called, the layer reports 02960 alone and stops the call   //~
    if (*::trace::Variant() && !broken)   //~
        std::printf("  [step12%s] %s, detail '%s', VkResult %d\n", ::trace::Variant(),   //~
                    std::string(NameOf(broken.GetError().Code())).c_str(), broken.GetError().Detail().c_str(),   //~
                    static_cast<int>(broken.GetError().Vk()));   //~
    WRONG("rules_not_asked", !broken && broken.GetError().Code() == ErrorCode::VulkanCallFailed &&
                             broken.GetError().Detail() == "vkCreateImageView" &&
                             broken.GetError().Vk() == VK_ERROR_VALIDATION_FAILED_EXT);
    WRONG("rules_not_asked", g_reports.size() == 1u && Reported("VUID-VkImageViewCreateInfo-viewType-02960"));
    ImageViewDesc layer2;                                   // layer2: 2D, level 0, layer 0
    layer2.range.baseArrayLayer = 2u;                       // layer2: a 2D view of layer 2
    Result<ImageView> view = ImageView::Create(device, image.Handle(), shape, layer2);   // view: made, Handle() not null
    CHECK(view && view->Handle() != VK_NULL_HANDLE);
    ImageView kept = std::move(view).Value();               // kept: holds the handle now
    CHECK(kept.Handle() != VK_NULL_HANDLE);
    CHECK(g_reports.empty());
}

// Step 12's further cases: one rule, no name
TRACE(byhand_step12_text)
{
    if (SkipGpu() || *::trace::Variant()) return;
    KIT();
    Captured log;
    ImageDesc shape = Img(T2, 8u, 8u, 1u, 4u);
    shape.usage = VK_IMAGE_USAGE_SAMPLED_BIT;
    Image image = Image::Create(device, allocator, shape).Value();
    const auto one = ImageView::Create(device, image.Handle(), shape, Vw(V2, 0u, 1u, 0u, 2u));
    CHECK(!one && one.GetError().Detail() ==
          "the image view breaks 1 rule:\n  a 2D view sees one layer, not 2 (VUID-VkImageViewCreateInfo-imageViewType-04973)");
}

// Step 12's By-hand: the features the device enabled, not none
TRACE(byhand_step12_features)
{
    if (SkipGpu()) return;
    KIT(true);
    ImageDesc shape = Img(T2, 8u, 8u, 1u, 12u, 1u, CUBE);
    shape.usage = VK_IMAGE_USAGE_SAMPLED_BIT;
    Image image = Image::Create(device, allocator, shape).Value();
    const auto made = ImageView::Create(device, image.Handle(), shape, Vw(VCA, 0u, 1u, 0u, 12u));
    CHECK(made && made->Handle() != VK_NULL_HANDLE && g_reports.empty());
    WRONG("features_off", !made && made.GetError().Detail() ==
          "the image view breaks 1 rule:\n  a CUBE_ARRAY view needs the imageCubeArray feature: "
          "DeviceBuilder::SetImageCubeArray(true) (VUID-VkImageViewCreateInfo-viewType-01004)");
}

// Step 12's By-hand: a deleter that destroys nothing leaves the view alive when the device goes
TRACE(byhand_step12_deleter)
{
    if (SkipGpu()) return;
    Captured log;
    {
        KIT();
        ImageDesc shape = Img(T2, 8u, 8u, 1u, 1u);
        shape.usage = VK_IMAGE_USAGE_SAMPLED_BIT;
        Image image = Image::Create(device, allocator, shape).Value();
        const auto made = ImageView::Create(device, image.Handle(), shape, Vw(V2, 0u, 1u, 0u, 1u));
        CHECK(made && made->Handle() != VK_NULL_HANDLE);
    }
    CHECK(!log.Holds("VUID-vkDestroyDevice-device-05137"));
    WRONG("deleter_noop", log.Holds("VUID-vkDestroyDevice-device-05137") && log.Holds("VkImageView"));
}

// Step 13: an upload, recorded
TRACE(step13)
{
    if (SkipGpu()) return;                                                                                         //~
    KIT();                                                                                                         //~
    std::vector<uint8_t> bytes(128u);                                                                              //~
    for (size_t i = 0; i < bytes.size(); ++i) bytes[i] = static_cast<uint8_t>(i < 64u ? 40u + i : 200u - (i - 64u));   //~
    Buffer up = Upload(bytes);                                                                                     //~
    ImageDesc desc;                                         // desc: 2D, R8G8B8A8_UNORM, 1 level, 1 layer (the defaults)
    desc.extent = {4u, 4u};
    desc.arrayLayers = 2u;
    desc.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    Image image = Image::Create(device, allocator, desc).Value();   // image: 4 x 4, 2 layers of 64 bytes, nothing in them
    VkImageLayout next = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;      // next: the image's next use is a copy out of it
    Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        RecordBufferToImage(cb, up.Handle(), image.Handle(), desc, next);
    });   // ran: success; layer 0 holds up's first 64 bytes, layer 1 the next 64; the image in TRANSFER_SRC_OPTIMAL
    const std::vector<uint8_t> back = LevelsOut(image.Handle(), desc);                                             //~
    CHECK(ran && back == bytes && g_reports.empty());
    // By hand: one layer copied: layer 1 is not the bytes uploaded   //~
    int low = 0, high = 0;   //~
    Range(back, 64u, 64u, low, high);   //~
    std::printf("  [step13%s] layer 1's bytes: %d to %d\n", ::trace::Variant(), low, high);   //~
    WRONG("one_layer", std::equal(bytes.begin(), bytes.begin() + 64, back.begin()) && low == 0 && high == 0 && g_reports.empty());
}

// Step 13's further case: an invalid final layout
TRACE(byhand_step13_undefined)
{
    if (SkipGpu() || *::trace::Variant()) return;
    KIT();
    ImageDesc desc = Img(T2, 4u, 4u, 1u, 2u);
    desc.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    Image image = Image::Create(device, allocator, desc).Value();
    Buffer up = Upload(std::vector<uint8_t>(128u, 7u));
    int assertions = 0;
    SetAssertHandler([&assertions](const AssertionInfo&) { ++assertions; });
    uint32_t recorded = 0u;
    auto ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        RecordBufferToImage(cb, up.Handle(), image.Handle(), desc, VK_IMAGE_LAYOUT_UNDEFINED);
        recorded = 1u;
    });
    SetAssertHandler(nullptr);
    CHECK(ran && recorded == 1u && assertions == 1 && g_reports.empty());
}

// Step 14: a mip chain, recorded
static std::vector<uint8_t> Checkerboard()
{
    std::vector<uint8_t> c(8u * 8u * 4u);
    for (uint32_t y = 0; y < 8u; ++y)
        for (uint32_t x = 0; x < 8u; ++x)
            for (uint32_t k = 0; k < 4u; ++k) c[(y * 8u + x) * 4u + k] = ((x + y) % 2u) ? 255u : 0u;
    return c;
}
TRACE(step14)
{
    if (SkipGpu()) return;                                                                                         //~
    KIT();                                                                                                         //~
    const std::vector<uint8_t> bytes = Checkerboard();                                                             //~
    Buffer checker = Upload(bytes);                                                                                //~
    ImageDesc desc;                                         // desc: 2D, R8G8B8A8_UNORM, 1 level, 1 layer (the defaults)
    desc.extent = {8u, 8u};
    desc.mipLevels = 4u;
    desc.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    Image image = Image::Create(device, allocator, desc).Value();   // image: 4 levels, 8, 4, 2 and 1 texels wide
    VkImageLayout next = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;      // next: the image's next use is a copy out of it
    Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        RecordBufferToImage(cb, checker.Handle(), image.Handle(), desc, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        RecordMipChain(cb, image.Handle(), desc, next);
    });   // ran: success; level 0 the checkerboard; every level in TRANSFER_SRC
          // levels 1 to 3: every byte 128 on the course's GPU (the test accepts 126 to 129)
    const std::vector<uint8_t> back = LevelsOut(image.Handle(), desc);                                             //~
    int l1 = 0, h1 = 0, l2 = 0, h2 = 0, l3 = 0, h3 = 0;   //~
    Range(back, 256u, 64u, l1, h1);   //~
    Range(back, 320u, 16u, l2, h2);   //~
    Range(back, 336u, 4u, l3, h3);   //~
    std::printf("  [step14%s] levels 1, 2, 3: %d-%d, %d-%d, %d-%d; reports %zu\n", ::trace::Variant(), l1, h1, l2, h2, l3, h3,   //~
                g_reports.size());   //~
    for (const std::string& r : g_reports) std::printf("    %s\n", r.c_str());   //~
    CHECK(ran && std::equal(bytes.begin(), bytes.end(), back.begin()));
    CHECK(l1 == 128 && h1 == 128 && l2 == 128 && h2 == 128 && l3 == 128 && h3 == 128);
    CHECK(g_reports.empty());
    // By hand: NEAREST copies one texel of each 2 x 2, here a black one: every byte of levels 1 to 3 is 0   //~
    WRONG("blit_nearest", h1 == 0 && h2 == 0 && h3 == 0 && g_reports.empty());
    // By hand: every barrier over the whole image: 00226 at each of the 3 blits, and 01197 three times   //~
    WRONG("whole_image_barrier", g_reports.size() == 6u && l1 == 0 && h1 == 0 && h2 == 0 && h3 == 0 &&
                                 std::count(g_reports.begin(), g_reports.end(), "VUID-VkImageMemoryBarrier2-oldLayout-01197") == 3 &&
                                 std::count(g_reports.begin(), g_reports.end(), "VUID-vkCmdBlitImage-dstImageLayout-00226") == 3);
    // By hand: the last level left in TRANSFER_DST: 09600 at the copy's submission, which the driver ran anyway   //~
    WRONG("no_last_move", g_reports.size() == 1u && Reported("VUID-vkCmdDraw-None-09600") &&
                          g_copyOut == ErrorCode::ValidationFailed &&
                          l1 == 128 && h1 == 128 && l2 == 128 && h2 == 128 && l3 == 128 && h3 == 128);
}

// Step 14's further cases: one level; an invalid final layout
TRACE(byhand_step14)
{
    if (SkipGpu() || *::trace::Variant()) return;
    KIT();
    ImageDesc desc = Img(T2, 8u, 8u, 1u, 2u, 1u);
    desc.format = VK_FORMAT_R8G8B8A8_UNORM;
    desc.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    Image image = Image::Create(device, allocator, desc).Value();
    std::vector<uint8_t> two = Checkerboard();
    two.insert(two.end(), two.begin(), two.end());
    Buffer up = Upload(two);
    auto ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        RecordBufferToImage(cb, up.Handle(), image.Handle(), desc, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        RecordMipChain(cb, image.Handle(), desc, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);   // one level: only the move
    });
    CHECK(ran && LevelsOut(image.Handle(), desc) == two && g_reports.empty());
    int assertions = 0;
    SetAssertHandler([&assertions](const AssertionInfo&) { ++assertions; });
    auto bad = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        RecordMipChain(cb, image.Handle(), desc, VK_IMAGE_LAYOUT_PREINITIALIZED);
    });
    SetAssertHandler(nullptr);
    CHECK(bad && assertions == 1 && g_reports.empty());
}
