/**
 * @file    Test05Instance.cpp
 * @brief   Lesson 05. Extension negotiation and API version selection.
 * @details All pure logic. No driver, no loader, no GPU. Instance::Create itself returns a Result, which you write in
 *          Lesson 10 - so it is written, and tested on a real loader, there (Test10Creation.cpp).
 */
#include "TestSupport.hpp"
#include <Devices/Instance.hpp>
#include <Devices/ApiVersion.hpp>
#include <Devices/Extensions.hpp>

#include <algorithm>
#include <compare>

using namespace FRG::Core;
using namespace FRG::Devices;

TEST_SUITE("L05")
{

static bool Has(const std::vector<std::string>& list, const std::string& name)
{
    return std::find(list.begin(), list.end(), name) != list.end();
}

// ------------------------------------------------------------------ version

FRG_TEST("A version compares by major and minor only",
         "The specification does not treat the patch field as a compatibility "
         "field, so 1.3.275 and 1.3.0 are the same Vulkan.",
         "Compare Major, then Minor. Comparing the packed word directly lets "
         "patch and variant join in.")
{
    CHECK(ApiVersion{1u, 3u} < ApiVersion{1u, 4u});
    CHECK(ApiVersion{2u, 0u} > ApiVersion{1u, 9u});
    CHECK(ApiVersion{1u, 3u, 275u} == ApiVersion{1u, 3u, 0u});
    CHECK_FALSE(ApiVersion{1u, 3u, 275u} > ApiVersion{1u, 3u, 0u});         // patch takes no part in <=> either
    CHECK(std::is_eq(ApiVersion{1u, 3u, 275u} <=> ApiVersion{1u, 3u, 0u}));
    CHECK_FALSE(ApiVersion(1u, 3u, 0u, 1u) > ApiVersion{1u, 4u});            // nor does the variant
}

FRG_TEST("A version can be taken apart and put back together",
         "Every version arrives from Vulkan as a packed word, and goes back to "
         "Vulkan the same way.",
         "FromPacked is one line. It exists rather than a converting "
         "constructor so that ApiVersion{x} cannot be misread as major = x.")
{
    const ApiVersion version = ApiVersion::FromPacked(ApiVersion{1u, 3u, 275u}.Packed());
    CHECK(version.Major() == 1u);
    CHECK(version.Minor() == 3u);
    CHECK(version.Patch() == 275u);
    CHECK(version.IsVulkan());
}

FRG_TEST("Clearing the patch field leaves everything else alone",
         "The patch number is ignored when an instance is created, and two "
         "versions that differ only in patch are the same Vulkan, so the engine "
         "drops it before it compares or reports a version.",
         "Keep every bit of the packed word except the low 12, the patch: the variant "
         "stays too. Do not mutate: the method is const for a reason.")
{
    const ApiVersion trimmed = ApiVersion{1u, 4u, 99u}.WithoutPatch();
    CHECK(trimmed.Major() == 1u);
    CHECK(trimmed.Minor() == 4u);
    CHECK(trimmed.Patch() == 0u);
    CHECK(ApiVersion(1u, 3u, 7u, 1u).WithoutPatch().Packed() == ApiVersion(1u, 3u, 0u, 1u).Packed());   // variant kept
}

FRG_TEST("A non-zero variant is not a newer Vulkan",
         "A non-zero variant denotes a different API that happens to share the "
         "encoding. Comparing it against Vulkan versions is meaningless.",
         "IsVulkan is the guard. Check it before trusting any comparison on a "
         "version you did not construct yourself.")
{
    CHECK_FALSE(ApiVersion(1u, 3u, 0u, 1u).IsVulkan());
    CHECK(ApiVersion(1u, 3u).IsVulkan());
}

// --------------------------------------------------------------- extensions

FRG_TEST("Required extensions that exist are enabled",
         "This is the ordinary path: everything asked for is present, so "
         "everything asked for is turned on.",
         "Walk required, check membership in available, append to enable.")
{
    const auto plan = PlanExtensions({"VK_KHR_surface", "VK_KHR_win32_surface"},
                                     {"VK_KHR_surface"}, {});
    CHECK(plan.Ok());
    CHECK(plan.enable.size() == 1u);
    CHECK(Has(plan.enable, "VK_KHR_surface"));
}

FRG_TEST("Every missing required extension is reported, not just the first",
         "A caller wants to tell the user everything that is wrong at once, "
         "rather than making them fix one, rerun, and find another.",
         "Do not return early on the first failure. Collect them all, then "
         "decide whether the plan is usable.")
{
    const auto plan = PlanExtensions({}, {"A", "B", "C"}, {});
    CHECK_FALSE(plan.Ok());
    CHECK(plan.missingRequired.size() == 3u);
}

FRG_TEST("A missing optional extension never fails the plan",
         "Optional means optional. The validation layer is absent on a machine "
         "without the Vulkan SDK, and the application should still run.",
         "Absent optional names go to missingOptional, which nothing consults "
         "when deciding whether the plan is usable.")
{
    const auto plan = PlanExtensions({}, {}, {"VK_EXT_debug_utils"});
    CHECK(plan.Ok());
    CHECK(plan.enable.empty());
    CHECK(plan.missingOptional.size() == 1u);
}

FRG_TEST("A name is never enabled twice",
         "A name listed twice gains nothing, and what a loader or driver does "
         "with a duplicate in ppEnabledExtensionNames is not something to depend "
         "on, so the plan never lists one twice. A missing name asked for twice "
         "is reported once, and as required if it was asked for as required.",
         "The interesting case is a name appearing in both required and "
         "optional. Decide which list wins before you write the loop.")
{
    const auto plan = PlanExtensions({"VK_KHR_surface"},
                                     {"VK_KHR_surface", "VK_KHR_surface"},
                                     {"VK_KHR_surface"});
    CHECK(plan.enable.size() == 1u);
    CHECK(plan.missingOptional.empty());
    const auto missing = PlanExtensions({}, {"X", "X"}, {"X"});
    CHECK(missing.missingRequired == std::vector<std::string>{"X"});
    CHECK(missing.missingOptional.empty());
}

FRG_TEST("Extension names are matched exactly",
         "Vulkan extension names are case sensitive. A forgiving comparison "
         "finds the extension here and then fails inside vkCreateInstance "
         "with a far worse message.",
         "Use plain string equality. Do not fold case.")
{
    CHECK_FALSE(PlanExtensions({"VK_KHR_surface"}, {"vk_khr_surface"}, {}).Ok());
}

FRG_TEST("The enabled list has a stable, predictable order",
         "Deterministic output is what makes logs comparable between runs and "
         "makes a bug reproducible rather than intermittent.",
         "Required first in the order requested, then optional in the order "
         "requested. If this fails while duplicates pass, you probably reached "
         "for a set and lost ordering.")
{
    const auto plan = PlanExtensions({"C", "B", "A", "D"}, {"B", "A"}, {"D", "C"});
    REQUIRE(plan.enable.size() == 4u);
    CHECK(plan.enable[0] == "B");
    CHECK(plan.enable[1] == "A");
    CHECK(plan.enable[2] == "D");
    CHECK(plan.enable[3] == "C");
}

FRG_TEST("Layer planning follows the same rules as extensions",
         "Layers and extensions are negotiated identically, so they should "
         "behave identically rather than diverging over time.",
         "If you wrote this twice you now have two copies of the same rules. "
         "What is the shared piece?")
{
    const auto plan = PlanLayers({"VK_LAYER_KHRONOS_validation"},
                                 {}, {"VK_LAYER_KHRONOS_validation"});
    CHECK(plan.Ok());
    CHECK(plan.enable.size() == 1u);
}

FRG_TEST("Validation messages are logged at the matching level",
         "With no callback given, the instance's messenger sends each message to the log — verbose ones as "
         "Debug, errors as Error, so an error is counted against the call that caused it (Lesson 10).",
         "A switch from MessageSeverity to LogLevel.")
{
    CHECK(LogLevelFor(MessageSeverity::Verbose) == LogLevel::Debug);
    CHECK(LogLevelFor(MessageSeverity::Info) == LogLevel::Info);
    CHECK(LogLevelFor(MessageSeverity::Warning) == LogLevel::Warning);
    CHECK(LogLevelFor(MessageSeverity::Error) == LogLevel::Error);
}

FRG_TEST("An instance builder starts from InstanceDesc's defaults",
         "A builder with nothing set must describe exactly the instance an empty InstanceDesc does: an app "
         "that sets nothing gets the same instance either way.",
         "The builder holds an InstanceDesc, default-constructed.")
{
    const InstanceDesc plain;
    const InstanceDesc built = InstanceBuilder().Desc();          // a temporary builder: Desc() by value
    CHECK(built.applicationName == plain.applicationName);
    CHECK(built.enableValidation == plain.enableValidation);
    CHECK(built.messageSeverities == plain.messageSeverities);
    CHECK(built.flags == 0u);
    CHECK(built.extensionStructs.empty());
}

FRG_TEST("Every instance setter lands in its field",
         "The builder is only a readable way to fill InstanceDesc: each setter must change its field and "
         "nothing else, versions packed as Vulkan packs them.",
         "One assignment per setter; VK_MAKE_API_VERSION(0, major, minor, patch) for the versions.")
{
    DebugCallback callback = [](MessageSeverity, const char*) {};
    const auto b = InstanceBuilder()
        .SetApplicationName("Shadows").SetApplicationVersion(1, 2, 3)
        .SetEngineName("frg-test").SetEngineVersion(0, 9, 1)
        .SetDesiredApiVersion(ApiVersion{1, 3, 0}).SetMinimumApiVersion(ApiVersion{1, 2, 0})
        .SetValidation(false).SetMessageSeverities(VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
        .SetDebugCallback(callback);
    const InstanceDesc& d = b.Desc();
    CHECK(d.applicationName == "Shadows");
    CHECK(d.applicationVersion == VK_MAKE_API_VERSION(0, 1, 2, 3));
    CHECK(d.engineName == "frg-test");
    CHECK(d.engineVersion == VK_MAKE_API_VERSION(0, 0, 9, 1));
    CHECK(d.desiredApiVersion == ApiVersion{1, 3, 0});
    CHECK(d.minimumApiVersion == ApiVersion{1, 2, 0});
    CHECK_FALSE(d.enableValidation);
    CHECK(d.messageSeverities == VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT);
    CHECK(static_cast<bool>(d.debugCallback));
}

FRG_TEST("Extensions and layers keep their order, required apart from optional",
         "The order they were added is the order they are planned and reported in; required and optional "
         "stay in their own lists, because only a missing required one fails creation.",
         "push_back onto the matching list.")
{
    const auto b = InstanceBuilder()
        .AddRequiredExtension("VK_KHR_surface").AddOptionalExtension("VK_EXT_debug_utils").AddRequiredExtension("VK_KHR_win32_surface")
        .AddRequiredLayer("VK_LAYER_KHRONOS_validation").AddOptionalLayer("VK_LAYER_LUNARG_monitor");
    CHECK(b.Desc().requiredExtensions == std::vector<std::string>{"VK_KHR_surface", "VK_KHR_win32_surface"});
    CHECK(b.Desc().optionalExtensions == std::vector<std::string>{"VK_EXT_debug_utils"});
    CHECK(b.Desc().requiredLayers == std::vector<std::string>{"VK_LAYER_KHRONOS_validation"});
    CHECK(b.Desc().optionalLayers == std::vector<std::string>{"VK_LAYER_LUNARG_monitor"});
}

FRG_TEST("Instance flags accumulate",
         "AddFlags ORs into what is there, so two parts of a program can each add the bit they need — "
         "and a bit added to Vulkan after this engine was written still gets through.",
         "desc.flags |= flags.")
{
    const auto b = InstanceBuilder().AddFlags(VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR).AddFlags(0x80000000u);
    CHECK(b.Desc().flags == (VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR | 0x80000000u));
}

FRG_TEST("Your own structures chain in the order you add them",
         "A VkValidationFeaturesEXT to turn on synchronization validation, say: the builder cannot have a "
         "setter for every extension, so it chains yours.",
         "Keep the pointers, in order; Create links them into pNext.")
{
    VkValidationFeaturesEXT features{};           features.sType = VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT;
    VkLayerSettingsCreateInfoEXT settings{};      settings.sType = VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT;
    const auto b = InstanceBuilder().AddExtensionStruct(&features).AddExtensionStruct(&settings);
    REQUIRE(b.Desc().extensionStructs.size() == 2u);
    CHECK(b.Desc().extensionStructs[0] == &features);
    CHECK(b.Desc().extensionStructs[1] == &settings);
}

FRG_TEST("A structure type twice, or no structure, is a bug",
         "Vulkan allows most structure types only once in a chain, and a null pointer is not a structure. "
         "Both are the program's mistake, caught where it was made; the chain is left as it was.",
         "Read sType through VkBaseInStructure; FRG_ASSERT, and do not add.")
{
    FRG::Test::ExpectAssertions expect;
    VkValidationFeaturesEXT a{}, b{};
    a.sType = b.sType = VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT;
    const auto builder = InstanceBuilder().AddExtensionStruct(&a).AddExtensionStruct(&b).AddExtensionStruct(nullptr);
    CHECK(builder.Desc().extensionStructs.size() == 1u);
    REQUIRE(expect.Count() == 2u);
    CHECK(expect.fired[0].message.find("VK_STRUCTURE_TYPE") != std::string::npos);
    CHECK(expect.fired[1].message.find("null") != std::string::npos);
}

FRG_TEST("A type Vulkan allows more than once can be chained more than once",
         "A few structure types may repeat in a chain: two VkDebugUtilsMessengerCreateInfoEXT, say, give two "
         "messengers for vkCreateInstance. The registry marks them; MayRepeatInChain in VkNames.hpp lists them. "
         "The same structure twice is still a bug: it would point at itself.",
         "Refuse a repeated sType only when MayRepeatInChain(type) is false; always refuse the same pointer.")
{
    FRG::Test::ExpectAssertions expect;
    VkDebugUtilsMessengerCreateInfoEXT a{}, b{};
    a.sType = b.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    const auto builder = InstanceBuilder().AddExtensionStruct(&a).AddExtensionStruct(&b).AddExtensionStruct(&a);
    REQUIRE(builder.Desc().extensionStructs.size() == 2u);
    CHECK(builder.Desc().extensionStructs[0] == &a);
    CHECK(builder.Desc().extensionStructs[1] == &b);
    CHECK(expect.Count() == 1u);                       // only the same structure added again
}

} // TEST_SUITE
