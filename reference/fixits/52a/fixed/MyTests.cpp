// A colleague's tests of PlanTexture's anisotropy (Lesson 52), fixed. As shipped, the first was skipped on every GPU: it
// asked the kit's device, made without samplerAnisotropy. Now it asks the GPU, and where the GPU has the feature, makes a
// kit with it turned on and runs. Run: FixIt.bat 52a.
#include "GpuKit.hpp"
#include "PlanTexture.hpp"
#include "TestSupport.hpp"
#include <Resources/Sampler.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Resources;
using namespace Subject;      // the code under test (subject/)

TEST_SUITE("L52")
{

FRG_TEST("PlanTexture keeps anisotropy within the device's limit",
         "Anisotropy above the device's maxSamplerAnisotropy is invalid (VUID-VkSamplerCreateInfo-anisotropyEnable-01071).",
         "Only where there is anisotropic filtering; skipped elsewhere, saying why.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        VkPhysicalDeviceFeatures has{};   // what the GPU has: a device made without the feature still has a GPU with it
        vkGetPhysicalDeviceFeatures(FRG::Test::MakeKit()->gpu.device.PhysicalHandle(), &has);
        FRG_REQUIRE_GPU_SUPPORT(has.samplerAnisotropy, "this GPU has no samplerAnisotropy");
        auto kit = FRG::Test::MakeKit([](DeviceBuilder& b) { b.SetSamplerAnisotropy(true); });
        const float most = kit->gpu.device.Properties().limits.maxSamplerAnisotropy;
        TextureRequest sharp{512u, 512u};
        sharp.anisotropy = 4.0f * most;
        Result<TexturePlan> plan = PlanTexture(kit->gpu.device, sharp);
        REQUIRE_MESSAGE(plan, (plan ? "" : plan.GetError().Detail()));
        CHECK(plan->anisotropy == most);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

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
        Result<TexturePlan> plan = PlanTexture(kit->gpu.device, sharp);
        REQUIRE_MESSAGE(plan, (plan ? "" : plan.GetError().Detail()));
        CHECK(plan->anisotropy == 1.0f);
        SamplerDesc desc;
        desc.maxAnisotropy = plan->anisotropy;
        Result<Sampler> sampler = Sampler::Create(kit->gpu.device, desc);
        CHECK_MESSAGE(sampler, (sampler ? "" : sampler.GetError().Detail()));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
