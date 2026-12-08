// Lesson 52's traces, each with a check for every state its comments claim (frgtools/traces.py 52 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. This is a testing lesson: the traces show the
// code under test, PlanTexture (the course's testing/52-ask-before-you-test/subject/PlanTexture.cpp), from outside,
// and what each planted bug (planted/01.cpp to 07.cpp) does with the same calls. Each planted file is compiled here as
// it is, its PlanTexture renamed PlantedNN by a macro, and the CHECK lines call it beside the correct one; so no
// variants.py VARIANTS are needed. renders/PlanTexture.hpp lets the planted files' #include find the subject's header.
// They run on this machine's lavapipe (llvmpipe, Vulkan 1.4.318) as it is, through the framework's own Instance and
// Device (the reference engine), made with the validation layer on. `kit` stands in for frg/tests/GpuKit.hpp's
// FRG::Test::MakeKit(), which needs doctest: the same device (no feature turned on unless a tweak asks) and allocator.
// The other worlds (the pretend GPUs) are not run here: the page quotes renders/make.out and renders/matrix.out for them.
#include "PlanTexture.hpp"
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <Formats/FormatSupport.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>
#include <optional>
#include <string>

#include "C:/home/you/gpud-course/testing/52-ask-before-you-test/subject/PlanTexture.cpp"
#define PlanTexture Planted01
#include "C:/home/you/gpud-course/testing/52-ask-before-you-test/planted/01.cpp"
#undef PlanTexture
#define PlanTexture Planted02
#include "C:/home/you/gpud-course/testing/52-ask-before-you-test/planted/02.cpp"
#undef PlanTexture
#define PlanTexture Planted03
#include "C:/home/you/gpud-course/testing/52-ask-before-you-test/planted/03.cpp"
#undef PlanTexture
#define PlanTexture Planted04
#include "C:/home/you/gpud-course/testing/52-ask-before-you-test/planted/04.cpp"
#undef PlanTexture
#define PlanTexture Planted05
#include "C:/home/you/gpud-course/testing/52-ask-before-you-test/planted/05.cpp"
#undef PlanTexture
#define PlanTexture Planted06
#include "C:/home/you/gpud-course/testing/52-ask-before-you-test/planted/06.cpp"
#undef PlanTexture
#define PlanTexture Planted07
#include "C:/home/you/gpud-course/testing/52-ask-before-you-test/planted/07.cpp"
#undef PlanTexture

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Formats;
using namespace Subject;

namespace
{
const int unbuffered = std::setvbuf(stdout, nullptr, _IONBF, 0);

struct Gpu
{
    Instance instance;
    Device   device;
};
struct Kit
{
    Gpu                            gpu;
    std::optional<MemoryAllocator> allocator;
    ~Kit() { allocator.reset(); }
};
std::unique_ptr<Kit> MakeKit(const std::function<void(DeviceBuilder&)>& tweak = {})
{
    InstanceBuilder ib;
    ib.SetApplicationName("lesson 52 traces").SetValidation(true);
    auto instance = ib.Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    if (tweak) tweak(builder);
    auto device = builder.Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
    auto kit = std::unique_ptr<Kit>(new Kit{Gpu{std::move(instance).Value(), std::move(device).Value()}, std::nullopt});
    auto allocator = AllocatorBuilder().Build(kit->gpu.device);
    if (!allocator) { std::printf("no allocator: %s\n", allocator.GetError().Detail().c_str()); std::exit(2); }
    kit->allocator.emplace(std::move(allocator).Value());
    return kit;
}

bool Has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }
template <typename T> std::string Detail(const Result<T>& r) { return r ? std::string("(a value)") : r.GetError().Detail(); }
template <typename T> bool Is(const Result<T>& r, ErrorCode code) { return !r && r.GetError().Code() == code; }
bool Plan(const Result<TexturePlan>& p, uint32_t w, uint32_t h, uint32_t levels)
{
    return p && p->image.extent.width == w && p->image.extent.height == h && p->image.mipLevels == levels;
}
// The refusal CheckImageSupport gives a plan, as PlanTexture passes it on: its whole detail, every reason in order.
bool Refused(const Result<TexturePlan>& p, std::initializer_list<std::string> reasons)
{
    std::string want = "the image 'texture' cannot be made on this device: " + std::to_string(reasons.size()) +
                       (reasons.size() == 1u ? " reason:" : " reasons:");
    for (const std::string& r : reasons) want += "\n  " + r;
    const bool ok = Is(p, ErrorCode::NotSupported) && Detail(p) == want;
    if (!ok) std::printf("  (refusal expected; got: %s)\n", Detail(p).c_str());
    return ok;
}
const std::string kHeight65536 = "the height 65536 is more than this kind of image can have, 16384 (VUID-VkImageCreateInfo-extent-02253)";
const std::string kWidth32768 = "the width 32768 is more than this kind of image can have, 16384 (VUID-VkImageCreateInfo-extent-02252)";
const std::string kHeight32768 = "the height 32768 is more than this kind of image can have, 16384 (VUID-VkImageCreateInfo-extent-02253)";
const std::string kWidth24576 = "the width 24576 is more than this kind of image can have, 16384 (VUID-VkImageCreateInfo-extent-02252)";
std::string Levels(int n) { return "mipLevels " + std::to_string(n) + " is more than this kind of image can have, 15 (VUID-VkImageCreateInfo-mipLevels-02255)"; }
} // namespace

// =====================================================================================================================
// Step 8: two tests that run everywhere
TRACE(step8_fit)
{
    auto kit = MakeKit();                                                        //~
    const uint64_t errorsBefore = ValidationErrorsOnThisThread();                //~
    ImageDesc ofPlan;                                  // 2D, R8G8B8A8_UNORM, extent 0 x 0: the extent is not asked about
    CHECK(ofPlan.type == VK_IMAGE_TYPE_2D && ofPlan.format == VK_FORMAT_R8G8B8A8_UNORM && ofPlan.extent.width == 0u && ofPlan.extent.height == 0u);
    ofPlan.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    VkExtent3D most = QueryImageLimits(kit->gpu.device.PhysicalHandle(), ofPlan)->maxExtent;   // 16384 x 16384 x 1
    CHECK(most.width == 16384u && most.height == 16384u && most.depth == 1u);
    Result<TexturePlan> wide = PlanTexture(kit->gpu.device, {4u * most.width, 2u * most.height});
        // wide: 16384 x 8192, 15 mip levels: 65536 x 32768 halved twice
    CHECK(Plan(wide, 16384u, 8192u, 15u) && wide->image.format == VK_FORMAT_R8G8B8A8_UNORM);
    Result<TexturePlan> tall = PlanTexture(kit->gpu.device, {most.width, 4u * most.height});
        // tall: 4096 x 16384, 15 mip levels
    CHECK(Plan(tall, 4096u, 16384u, 15u));
    Result<TexturePlan> thin = PlanTexture(kit->gpu.device, {3u * most.width, 7u});
        // thin: 12288 x 1, 14 mip levels: 49152 x 7 halved twice, and 7 / 4 rounded down
    CHECK(Plan(thin, 12288u, 1u, 14u));
    Result<Image> image = Image::Create(kit->gpu.device, *kit->allocator, thin->image);   // made
    CHECK(image.HasValue());
    CHECK(ValidationErrorsOnThisThread() == errorsBefore);
}

// Step 8's further case: the second test's kinds of request (its hint: 8-bit, sRGB, HDR, a cube, an odd size) each give a
// plan whose image is made, with no validation error.
TRACE(byhand_step8_images)
{
    auto kit = MakeKit();
    TextureRequest srgb{1000u, 600u};
    srgb.srgb = true;
    TextureRequest hdr{512u, 512u};
    hdr.hdr = true;
    TextureRequest cube{256u, 256u};
    cube.cubes = 1u;
    for (const TextureRequest& r : {TextureRequest{1000u, 600u}, srgb, hdr, cube, TextureRequest{3u * 16384u, 7u}})
    {
        Result<TexturePlan> plan = PlanTexture(kit->gpu.device, r);
        CHECK(plan.HasValue());
        if (!plan) continue;
        const uint64_t before = ValidationErrorsOnThisThread();
        Result<Image> image = Image::Create(kit->gpu.device, *kit->allocator, plan->image);
        CHECK(image.HasValue() && ValidationErrorsOnThisThread() == before);
    }
    Result<TexturePlan> s = PlanTexture(kit->gpu.device, srgb);
    Result<TexturePlan> c = PlanTexture(kit->gpu.device, cube);
    CHECK(s && s->image.format == VK_FORMAT_R8G8B8A8_SRGB);
    CHECK(c && c->image.viewType == VK_IMAGE_VIEW_TYPE_CUBE && c->image.arrayLayers == 6u);
}

// Step 8's table: the planted bugs, the same requests, on this GPU.
TRACE(byhand_step8_table)
{
    auto kit = MakeKit();
    const VkExtent3D most{16384u, 16384u, 1u};
    CHECK(Plan(Planted03(kit->gpu.device, {4u * most.width, 2u * most.height}), 16384u, 8192u, 15u));   // 03: wide is right
    CHECK(Refused(Planted03(kit->gpu.device, {most.width, 4u * most.height}), {kHeight65536, Levels(17)}));
    CHECK(Plan(Planted03(kit->gpu.device, {3u * most.width, 7u}), 12288u, 1u, 14u));
    CHECK(Refused(Planted04(kit->gpu.device, {4u * most.width, 2u * most.height}), {Levels(17)}));
    CHECK(Refused(Planted04(kit->gpu.device, {most.width, 4u * most.height}), {Levels(17)}));
    CHECK(Refused(Planted04(kit->gpu.device, {3u * most.width, 7u}), {Levels(16)}));
    CHECK(Refused(Planted07(kit->gpu.device, {4u * most.width, 2u * most.height}), {kWidth32768, Levels(16)}));
    CHECK(Refused(Planted07(kit->gpu.device, {most.width, 4u * most.height}), {kHeight32768, Levels(16)}));
    CHECK(Refused(Planted07(kit->gpu.device, {3u * most.width, 7u}), {kWidth24576}));
    CHECK(Plan(Planted05(kit->gpu.device, {4u * most.width, 2u * most.height}), 16384u, 8192u, 15u));   // 05: right here
    CHECK(Plan(Planted05(kit->gpu.device, {most.width, 4u * most.height}), 4096u, 16384u, 15u));
    CHECK(Plan(Planted05(kit->gpu.device, {3u * most.width, 7u}), 12288u, 1u, 14u));
    // By hand: a fixed 20000 x 20000. Bug 03's plan is the correct one; bug 04's is 10000 x 10000 with 15 levels, not 14.
    CHECK(Plan(PlanTexture(kit->gpu.device, {20000u, 20000u}), 10000u, 10000u, 14u));
    CHECK(Plan(Planted03(kit->gpu.device, {20000u, 20000u}), 10000u, 10000u, 14u));
    CHECK(Plan(Planted04(kit->gpu.device, {20000u, 20000u}), 10000u, 10000u, 15u) && MipLevelCount({10000u, 10000u}) == 14u);
}

// By hand, Step 8: a test of `wide` alone does not catch bug 03; skipping a missing plan catches none of the four here.
TRACE(byhand_step8_wide_only)
{
    auto kit = MakeKit();
    const VkExtent3D most{16384u, 16384u, 1u};
    Result<TexturePlan> good = PlanTexture(kit->gpu.device, {4u * most.width, 2u * most.height});
    Result<TexturePlan> bug = Planted03(kit->gpu.device, {4u * most.width, 2u * most.height});
    CHECK(good && bug && good->image.extent.width == bug->image.extent.width && good->image.extent.height == bug->image.extent.height &&
          good->image.mipLevels == bug->image.mipLevels);
    // Every plan bugs 03, 04 and 07 do return for the three requests is the correct plan (the rest are refusals).
    for (auto r : {TextureRequest{4u * most.width, 2u * most.height}, TextureRequest{most.width, 4u * most.height},
                   TextureRequest{3u * most.width, 7u}})
    {
        Result<TexturePlan> right = PlanTexture(kit->gpu.device, r);
        for (Result<TexturePlan> (*planted)(const Device&, const TextureRequest&) : {&Planted03, &Planted04, &Planted05, &Planted07})
        {
            Result<TexturePlan> p = planted(kit->gpu.device, r);
            CHECK(!p || (p->image.extent.width == right->image.extent.width && p->image.extent.height == right->image.extent.height &&
                         p->image.mipLevels == right->image.mipLevels));
        }
    }
}

// By hand, Step 8: 32-bit products on a GPU whose limit were 65536: both sides of wide's shape check wrap to 0.
TRACE(byhand_step8_products)
{
    const uint32_t m = 65536u;
    const uint32_t w = 4u * m, h = 2u * m;        // 262144 x 131072 asked
    const uint32_t gw = m, gh = m / 2u;           // 65536 x 32768 planned
    CHECK(w == 262144u && h == 131072u);
    CHECK(uint32_t(gw * h) == 0u && uint32_t(gh * w) == 0u);           // 2^33 each: 0 in 32 bits
    CHECK(uint32_t(gw * h) == uint32_t((gh / 2u) * w));                // a plan of the wrong shape, 65536 x 16384: 0 == 0
    // In 64 bits it is caught: the right plan's two products are both 2^33; the wrong plan's are 2^33 and 2^32.
    CHECK(uint64_t(gw) * h == 8589934592ull && uint64_t(gh) * w == 8589934592ull);
    CHECK(uint64_t(gw) * h == 8589934592ull && uint64_t(gh / 2u) * w == 4294967296ull);
    // On this GPU (16384) the largest product is 16384 x 32768 = 2^29: no wrap.
    CHECK(uint64_t(16384u) * (2u * 16384u) == (1ull << 29));
}

// =====================================================================================================================
// Step 9: a format feature, both ways
TRACE(step9_float)
{
    auto kit = MakeKit();                                                        //~
    FormatFeatures r32 = QueryFormatFeatures(kit->gpu.device.PhysicalHandle(), VK_FORMAT_R32G32B32A32_SFLOAT);
        // r32.optimal 0x40018000dd83: SAMPLED_IMAGE and SAMPLED_IMAGE_FILTER_LINEAR both in it
    CHECK(r32.optimal == 0x40018000dd83ull);
    CHECK((r32.optimal & VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT) != 0u && (r32.optimal & VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT) != 0u);
    TextureRequest sky{1024u, 1024u};
    sky.hdr = true;
    Result<TexturePlan> plan = PlanTexture(kit->gpu.device, sky);   // plan->image.format VK_FORMAT_R32G32B32A32_SFLOAT
    CHECK(plan && plan->image.format == VK_FORMAT_R32G32B32A32_SFLOAT);
}

// Step 9's table: bug 02 on this GPU gives the same format; got: prints a format as its number.
TRACE(byhand_step9_table)
{
    auto kit = MakeKit();
    TextureRequest hdr{512u, 512u};
    hdr.hdr = true;
    CHECK(Planted02(kit->gpu.device, hdr) && Planted02(kit->gpu.device, hdr)->image.format == VK_FORMAT_R32G32B32A32_SFLOAT);
    CHECK(int(VK_FORMAT_R32G32B32A32_SFLOAT) == 109 && int(VK_FORMAT_R16G16B16A16_SFLOAT) == 97);
}

// By hand, Step 9: the smaller GPU's set (renders/make.out line 19) lacks only bit 12, FILTER_LINEAR; SAMPLED_IMAGE stays.
TRACE(byhand_step9_bits)
{
    const VkFormatFeatureFlags2 here = 0x40018000dd83ull, smaller = 0x40018000cd83ull;
    CHECK((here ^ smaller) == 0x1000ull && VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT == 0x1000ull);
    const VkFormatFeatureFlags2 both = VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
    CHECK((smaller & both) != 0u && (smaller & both) != both);   // "either" says yes, "both" says no
    CHECK((here & both) == both);
}

// =====================================================================================================================
// Step 10: supported, and enabled
TRACE(step10_cubes)
{
    auto kit = MakeKit();                                                        //~
    auto cubeKit = MakeKit([](DeviceBuilder& b) { b.SetImageCubeArray(true); });   //~
    const uint64_t errorsBefore = ValidationErrorsOnThisThread();                //~
    VkPhysicalDeviceFeatures gpuHas{};
    vkGetPhysicalDeviceFeatures(kit->gpu.device.PhysicalHandle(), &gpuHas);   // imageCubeArray VK_TRUE: the GPU has it
    CHECK(gpuHas.imageCubeArray == VK_TRUE);
    bool made = kit->gpu.device.EnabledFeatures().imageCubeArray;          // false: kit's device was made without it
    CHECK(!made);
    TextureRequest pair{128u, 128u};
    pair.cubes = 2u;
    Result<TexturePlan> refused = PlanTexture(kit->gpu.device, pair);
        // NotSupported: "a cube array needs the imageCubeArray feature, and this device was created without it"
    CHECK(Is(refused, ErrorCode::NotSupported) &&
          refused.GetError().Detail() == "a cube array needs the imageCubeArray feature, and this device was created without it");
    Result<TexturePlan> plan = PlanTexture(cubeKit->gpu.device, pair);   // VK_IMAGE_VIEW_TYPE_CUBE_ARRAY, 12 layers
    CHECK(plan && plan->image.viewType == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY && plan->image.arrayLayers == 12u);
    CHECK(cubeKit->gpu.device.EnabledFeatures().imageCubeArray);
    Result<Image> image = Image::Create(cubeKit->gpu.device, *cubeKit->allocator, plan->image);   // made
    CHECK(image.HasValue() && ValidationErrorsOnThisThread() == errorsBefore);
}

// Step 10's table: bug 01 on a plain kit, and one cube.
TRACE(byhand_step10_table)
{
    auto kit = MakeKit();
    TextureRequest two{256u, 256u};
    two.cubes = 2u;
    // Bug 01 asks the GPU: on kit's device, made without the feature, it plans the cube array anyway.
    Result<TexturePlan> bug = Planted01(kit->gpu.device, two);
    CHECK(bug && bug->image.viewType == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY && bug->image.arrayLayers == 12u);
    // One cube needs no feature.
    TextureRequest one{256u, 256u};
    one.cubes = 1u;
    Result<TexturePlan> cube = PlanTexture(kit->gpu.device, one);
    CHECK(cube && cube->image.viewType == VK_IMAGE_VIEW_TYPE_CUBE && cube->image.arrayLayers == 6u);
}

// =====================================================================================================================
// Step 11: anisotropy, a feature and a limit
TRACE(step11_aniso)
{
    auto kit = MakeKit();                                                        //~
    auto anisoKit = MakeKit([](DeviceBuilder& b) { b.SetSamplerAnisotropy(true); });   //~
    const uint64_t errorsBefore = ValidationErrorsOnThisThread();                //~
    float most = anisoKit->gpu.device.Properties().limits.maxSamplerAnisotropy;   // 16
    CHECK(most == 16.0f);
    TextureRequest grass{1024u, 1024u};
    grass.anisotropy = 4.0f * most;
    Result<TexturePlan> plan = PlanTexture(anisoKit->gpu.device, grass);   // plan->anisotropy 16: the limit
    CHECK(plan && plan->anisotropy == 16.0f);
    Result<TexturePlan> none = PlanTexture(kit->gpu.device, grass);        // none->anisotropy 1: kit was made without it
    CHECK(none && none->anisotropy == 1.0f);
    SamplerDesc fromPlan;
    fromPlan.maxAnisotropy = plan->anisotropy;
    Result<Sampler> sampler = Sampler::Create(anisoKit->gpu.device, fromPlan);   // made
    CHECK(sampler.HasValue() && ValidationErrorsOnThisThread() == errorsBefore);
}

// Step 11's cases: bug 06 on a plain kit, and its sampler.
TRACE(byhand_step11_cases)
{
    auto kit = MakeKit();
    TextureRequest sharp{512u, 512u};
    sharp.anisotropy = 64.0f;
    // Bug 06 ignores the device's features: on kit's device it keeps the request, clamped to the limit.
    Result<TexturePlan> bug = Planted06(kit->gpu.device, sharp);
    CHECK(bug && bug->anisotropy == 16.0f);
    TextureRequest eight{512u, 512u};
    eight.anisotropy = 8.0f;
    CHECK(Planted06(kit->gpu.device, eight) && Planted06(kit->gpu.device, eight)->anisotropy == 8.0f);
    CHECK(PlanTexture(kit->gpu.device, eight) && PlanTexture(kit->gpu.device, eight)->anisotropy == 1.0f);
    // A sampler of 8 on kit's device, made without the feature: the validation layer reports 01070. (FRG's own messenger
    // lets the call through, so here it is made; the tests' messenger stops it: renders/matrix.out, bug 06.)
    SamplerDesc eightDesc;
    eightDesc.maxAnisotropy = 8.0f;
    const uint64_t before = ValidationErrorsOnThisThread();
    Result<Sampler> reported = Sampler::Create(kit->gpu.device, eightDesc);
    CHECK(ValidationErrorsOnThisThread() == before + 1u && Has(LastValidationErrorOnThisThread(), "samplerAnisotropy feature was not enabled") &&
          Has(LastValidationErrorOnThisThread(), "VUID-VkSamplerCreateInfo-anisotropyEnable-01070"));
}
