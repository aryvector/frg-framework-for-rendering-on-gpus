// Lesson 52: the tests of PlanTexture, each asking the device before it tests what needs the device.
#include "GpuKit.hpp"
#include "PlanTexture.hpp"
#include "TestSupport.hpp"
#include <Formats/FormatSupport.hpp>
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>

#include <initializer_list>
#include <utility>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Resources;
using namespace FRG::Formats;
using namespace Subject;      // the code under test (subject/)

namespace
{
//@@ step 10
// What the GPU has, asked of the GPU itself: a device made without a feature still has a GPU that has it.
VkPhysicalDeviceFeatures GpuFeatures(const FRG::Test::Kit& kit)
{
    VkPhysicalDeviceFeatures has{};
    vkGetPhysicalDeviceFeatures(kit.gpu.device.PhysicalHandle(), &has);
    return has;
}
//@@ end

//@@ step 8
// The largest 2D image of 8-bit colour the device can make, with the usage a texture has.
VkExtent3D Largest(const FRG::Test::Kit& kit)
{
    ImageDesc probe;
    probe.format = VK_FORMAT_R8G8B8A8_UNORM;
    probe.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    probe.extent = {1u, 1u};
    Result<ImageLimits> limits = QueryImageLimits(kit.gpu.device.PhysicalHandle(), probe);
    REQUIRE_MESSAGE(limits, "no limits for a texture of R8G8B8A8_UNORM: " << (limits ? "" : limits.GetError().Detail()));
    return limits->maxExtent;
}
//@@ end

//@@ step 9
// Whether the device filters R32G32B32A32_SFLOAT, which Vulkan does not require.
bool FiltersR32(const FRG::Test::Kit& kit)
{
    const VkFormatFeatureFlags2 filtered = VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
    return (QueryFormatFeatures(kit.gpu.device.PhysicalHandle(), VK_FORMAT_R32G32B32A32_SFLOAT).optimal & filtered) == filtered;
}
//@@ end

//@@ step 8
// The plan, or a failed REQUIRE naming why there is none.
TexturePlan Plan(const FRG::Test::Kit& kit, const TextureRequest& request)
{
    Result<TexturePlan> plan = PlanTexture(kit.gpu.device, request);
    REQUIRE_MESSAGE(plan, request.width << " x " << request.height << ": no plan: " << (plan ? "" : plan.GetError().Detail()));
    return std::move(plan).Value();
}
//@@ end
} // namespace

TEST_SUITE("L52")
{

//@@ step 8
FRG_TEST("PlanTexture fits a texture too large for the device, and keeps its shape",
         "A texture made for one GPU is loaded on another: one too large for it must shrink, not fail, and not turn "
         "into a different picture.",
         "Ask the device its largest image (QueryImageLimits) and ask for more than that, wide and tall. The plan must "
         "fit, keep width : height, and have the full mip chain of the size that fits.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const VkExtent3D most = Largest(*kit);
        for (const auto& [w, h] : {std::pair{4u * most.width, 2u * most.height}, std::pair{most.width, 4u * most.height}})
        {
            const TexturePlan plan = Plan(*kit, {w, h});
            const VkExtent2D got = plan.image.extent;
            CHECK_MESSAGE((got.width <= most.width && got.height <= most.height), w << " x " << h << " became " << got.width << " x " << got.height);
            CHECK_MESSAGE(uint64_t(got.width) * h == uint64_t(got.height) * w, w << " x " << h << " became " << got.width << " x " << got.height);
            CHECK(plan.image.mipLevels == MipLevelCount(got));
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
//@@ end

//@@ step 8
FRG_TEST("Every plan PlanTexture makes is an image the device can make",
         "A plan is only worth having if the image can be made from it: the device's own answer, not the plan's.",
         "For a few requests (8-bit, sRGB, HDR, a cube, an odd size), make the image with Image::Create from the plan's "
         "ImageDesc, and let the validation layer judge.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        TextureRequest srgb{1000u, 600u};
        srgb.srgb = true;
        TextureRequest hdr{512u, 512u};
        hdr.hdr = true;
        TextureRequest cube{256u, 256u};
        cube.cubes = 1u;
        for (const TextureRequest& r : {TextureRequest{1000u, 600u}, srgb, hdr, cube, TextureRequest{3u * Largest(*kit).width, 7u}})
        {
            const TexturePlan plan = Plan(*kit, r);
            Result<Image> image = Image::Create(kit->gpu.device, *kit->allocator, plan.image);
            CHECK_MESSAGE(image, r.width << " x " << r.height << ": " << (image ? "" : image.GetError().Detail()));
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
//@@ end

//@@ step 9
FRG_TEST("PlanTexture picks 32-bit floats where the device can filter them",
         "R32G32B32A32_SFLOAT keeps every bit of an HDR texture, and it is the right choice wherever it can be filtered.",
         "Only on a device that can filter it (QueryFormatFeatures: SAMPLED_IMAGE and SAMPLED_IMAGE_FILTER_LINEAR); "
         "elsewhere this test has nothing to check, and says so with FRG_REQUIRE_GPU_SUPPORT.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        FRG_REQUIRE_GPU_SUPPORT(FiltersR32(*kit), "this GPU cannot filter R32G32B32A32_SFLOAT");
        TextureRequest hdr{512u, 512u};
        hdr.hdr = true;
        CHECK(Plan(*kit, hdr).image.format == VK_FORMAT_R32G32B32A32_SFLOAT);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
//@@ end

//@@ step 9
FRG_TEST("PlanTexture takes 16-bit floats where 32-bit ones cannot be filtered",
         "On a GPU that cannot filter R32G32B32A32_SFLOAT, a texture of it would be read unfiltered, or not at all: "
         "R16G16B16A16_SFLOAT, whose filtering Vulkan requires, is the one to use.",
         "Only on a device that cannot filter R32G32B32A32_SFLOAT; elsewhere skip, saying why. The plan's format is "
         "R16G16B16A16_SFLOAT.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        FRG_REQUIRE_GPU_SUPPORT(!FiltersR32(*kit), "this GPU filters R32G32B32A32_SFLOAT, so there is no fallback to see");
        TextureRequest hdr{512u, 512u};
        hdr.hdr = true;
        CHECK(Plan(*kit, hdr).image.format == VK_FORMAT_R16G16B16A16_SFLOAT);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
//@@ end

//@@ step 10
FRG_TEST("PlanTexture makes a cube array on a device with imageCubeArray",
         "A cube array needs a feature, not only a GPU that has it: the device must be created with it on.",
         "Ask the GPU first (vkGetPhysicalDeviceFeatures); without imageCubeArray, skip. With it, make a kit whose device "
         "turns it on (SetImageCubeArray), plan two cubes, and make the image: a CUBE_ARRAY view of 12 layers.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        FRG_REQUIRE_GPU_SUPPORT(GpuFeatures(*FRG::Test::MakeKit()).imageCubeArray, "this GPU has no imageCubeArray");
        auto kit = FRG::Test::MakeKit([](DeviceBuilder& b) { b.SetImageCubeArray(true); });
        TextureRequest two{256u, 256u};
        two.cubes = 2u;
        const TexturePlan plan = Plan(*kit, two);
        CHECK(plan.image.viewType == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY);
        CHECK(plan.image.arrayLayers == 12u);
        Result<Image> image = Image::Create(kit->gpu.device, *kit->allocator, plan.image);
        CHECK_MESSAGE(image, (image ? "" : image.GetError().Detail()));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
//@@ end

//@@ step 10
FRG_TEST("PlanTexture refuses a cube array on a device made without imageCubeArray",
         "What the GPU has and what the device was created with are different questions: a cube array view on a device "
         "without the feature is invalid however capable the GPU is.",
         "A kit made without SetImageCubeArray, on any GPU: two cubes are refused, NotSupported, the feature named.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        TextureRequest two{256u, 256u};
        two.cubes = 2u;
        Result<TexturePlan> plan = PlanTexture(kit->gpu.device, two);
        CHECK_MESSAGE(!plan, "two cubes were planned on a device without imageCubeArray");
        if (!plan)
        {
            CHECK(plan.GetError().Code() == ErrorCode::NotSupported);
            CHECK_MESSAGE(plan.GetError().Detail().find("imageCubeArray") != std::string::npos, plan.GetError().Detail());
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
//@@ end

//@@ step 11
FRG_TEST("PlanTexture keeps anisotropy within the device's limit",
         "Anisotropy above the device's maxSamplerAnisotropy is invalid (VUID-VkSamplerCreateInfo-anisotropyEnable-01071).",
         "Ask the GPU for samplerAnisotropy; without it, skip. With it, a device that turns it on: ask for more than "
         "the limit, expect the limit, and make the sampler with it.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        FRG_REQUIRE_GPU_SUPPORT(GpuFeatures(*FRG::Test::MakeKit()).samplerAnisotropy, "this GPU has no samplerAnisotropy");
        auto kit = FRG::Test::MakeKit([](DeviceBuilder& b) { b.SetSamplerAnisotropy(true); });
        const float most = kit->gpu.device.Properties().limits.maxSamplerAnisotropy;
        TextureRequest sharp{512u, 512u};
        sharp.anisotropy = 4.0f * most;
        const TexturePlan plan = Plan(*kit, sharp);
        CHECK(plan.anisotropy == most);
        SamplerDesc desc;
        desc.maxAnisotropy = plan.anisotropy;
        Result<Sampler> sampler = Sampler::Create(kit->gpu.device, desc);
        CHECK_MESSAGE(sampler, (sampler ? "" : sampler.GetError().Detail()));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
//@@ end

//@@ step 11
FRG_TEST("PlanTexture turns anisotropy off on a device made without samplerAnisotropy",
         "A sampler with anisotropy on a device without the feature is invalid "
         "(VUID-VkSamplerCreateInfo-anisotropyEnable-01070): the plan must say 1.",
         "A kit made without SetSamplerAnisotropy, on any GPU: ask for 8, expect 1, and make the sampler with it.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        TextureRequest sharp{512u, 512u};
        sharp.anisotropy = 8.0f;
        const TexturePlan plan = Plan(*kit, sharp);
        CHECK(plan.anisotropy == 1.0f);
        SamplerDesc desc;
        desc.maxAnisotropy = plan.anisotropy;
        Result<Sampler> sampler = Sampler::Create(kit->gpu.device, desc);
        CHECK_MESSAGE(sampler, (sampler ? "" : sampler.GetError().Detail()));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
//@@ end

} // TEST_SUITE
