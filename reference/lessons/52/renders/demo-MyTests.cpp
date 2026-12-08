// Lesson 52: your tests of PlanTexture (subject/PlanTexture.hpp). Write each body; keep each title as it is, because the
// judge looks the tests up by title. As shipped, every test checks nothing, so each passes everywhere and proves nothing:
// run JudgeTests.bat 52 to see what that misses.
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

TEST_SUITE("L52")
{

FRG_TEST("PlanTexture fits a texture too large for the device, and keeps its shape",
         "A texture made for one GPU is loaded on another: one too large for it must shrink, not fail, and not turn "
         "into a different picture.",
         "Ask the device its largest image (QueryImageLimits) and ask for more than that, wide and tall. The plan must "
         "fit, keep width : height, and have the full mip chain of the size that fits.")
{
    // your test
}

FRG_TEST("Every plan PlanTexture makes is an image the device can make",
         "A plan is only worth having if the image can be made from it: the device's own answer, not the plan's.",
         "For a few requests (8-bit, sRGB, HDR, a cube, an odd size), make the image with Image::Create from the plan's "
         "ImageDesc, and let the validation layer judge.")
{
    // your test
}

FRG_TEST("PlanTexture picks 32-bit floats where the device can filter them",
         "R32G32B32A32_SFLOAT keeps every bit of an HDR texture, and it is the right choice wherever it can be filtered.",
         "Only on a device that can filter it (QueryFormatFeatures: SAMPLED_IMAGE and SAMPLED_IMAGE_FILTER_LINEAR); "
         "elsewhere this test has nothing to check, and says so with FRG_REQUIRE_GPU_SUPPORT.")
{
    // your test
}

FRG_TEST("PlanTexture takes 16-bit floats where 32-bit ones cannot be filtered",
         "On a GPU that cannot filter R32G32B32A32_SFLOAT, a texture of it would be read unfiltered, or not at all: "
         "R16G16B16A16_SFLOAT, whose filtering Vulkan requires, is the one to use.",
         "Only on a device that cannot filter R32G32B32A32_SFLOAT; elsewhere skip, saying why. The plan's format is "
         "R16G16B16A16_SFLOAT.")
{
    // your test
}

FRG_TEST("PlanTexture makes a cube array on a device with imageCubeArray",
         "A cube array needs a feature, not only a GPU that has it: the device must be created with it on.",
         "Ask the GPU first (vkGetPhysicalDeviceFeatures); without imageCubeArray, skip. With it, make a kit whose device "
         "turns it on (SetImageCubeArray), plan two cubes, and make the image: a CUBE_ARRAY view of 12 layers.")
{
    // your test
}

FRG_TEST("PlanTexture refuses a cube array on a device made without imageCubeArray",
         "What the GPU has and what the device was created with are different questions: a cube array view on a device "
         "without the feature is invalid however capable the GPU is.",
         "A kit made without SetImageCubeArray, on any GPU: two cubes are refused, NotSupported, the feature named.")
{
    // your test
}

FRG_TEST("PlanTexture keeps anisotropy within the device's limit",
         "Anisotropy above the device's maxSamplerAnisotropy is invalid (VUID-VkSamplerCreateInfo-anisotropyEnable-01071).",
         "Ask the GPU for samplerAnisotropy; without it, skip. With it, a device that turns it on: ask for more than "
         "the limit, expect the limit, and make the sampler with it.")
{
    // your test
}

FRG_TEST("PlanTexture turns anisotropy off on a device made without samplerAnisotropy",
         "A sampler with anisotropy on a device without the feature is invalid "
         "(VUID-VkSamplerCreateInfo-anisotropyEnable-01070): the plan must say 1.",
         "A kit made without SetSamplerAnisotropy, on any GPU: ask for 8, expect 1, and make the sampler with it.")
{
    // your test
}

// Two tests that are not the lesson's: what each tool prints, judged (Lesson 52, Step 7; renders/judged.py).
FRG_TEST("Demo: what CHECK, CHECK_MESSAGE and REQUIRE_MESSAGE print",
         "A demonstration for Lesson 52, Step 7, not one of the lesson's tests.",
         "Read what the judge says about each line.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        Result<TexturePlan> plan = PlanTexture(kit->gpu.device, {1000u, 600u});
        REQUIRE_MESSAGE(plan, "1000 x 600: no plan");
        CHECK(plan->image.mipLevels == 10u);
        CHECK(plan->image.mipLevels == 11u);
        CHECK_MESSAGE(plan->image.mipLevels == 11u, "1000 x 600 has " << plan->image.mipLevels << " mip levels");
        Result<TexturePlan> none = PlanTexture(kit->gpu.device, {0u, 600u});
        REQUIRE_MESSAGE(none, "0 x 600: no plan: " << none.GetError().Detail());
        CHECK(plan->image.mipLevels == 12u);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Demo: what a skip prints",
         "A demonstration for Lesson 52, Step 7, not one of the lesson's tests.",
         "Read what the judge says about it.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(false, "a demonstration: this test always skips");
}

} // TEST_SUITE
