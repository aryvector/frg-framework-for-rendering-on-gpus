/**
 * @file    Test10Creation.cpp
 * @brief   Lesson 10. Creating the instance and the device for real - now that a failure has somewhere to go.
 * @details Instance::Create and Device::Create return a Result, and a Result is written in this lesson; so this is where
 *          they are written, and tested against the real loader and GPU. GPU tests: without a Vulkan device they are
 *          recorded as skipped (GpuSupport.hpp); with one, a validation error during a test fails it.
 */
#include "TestSupport.hpp"
#include "GpuSupport.hpp"
#include <Devices/Instance.hpp>
#include <Devices/Device.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Core/Log.hpp>
#include <Devices/ApiVersion.hpp>
#include <Devices/Extensions.hpp>
#include <Devices/DeviceFeatureSet.hpp>
#include <Devices/DeviceFunctions.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

// A version prints as "1.3" in a failed check, not as {?}. Here, not in TestSupport.hpp: it calls Lesson 05's own functions,
// and Lesson 01's tests include TestSupport.hpp too.
namespace doctest {
template <> struct StringMaker<FRG::Devices::ApiVersion> {
    static String convert(const FRG::Devices::ApiVersion& v) { return (std::to_string(v.Major()) + "." + std::to_string(v.Minor())).c_str(); }
};
} // namespace doctest

using namespace FRG::Core;
using namespace FRG::Devices;

TEST_SUITE("L10")
{

// ------------------------------------------------------------------ the instance, on the real loader

// The loader's own version: what negotiation must stay within.
static ApiVersion LoaderVersion()
{
    uint32_t packed = VK_API_VERSION_1_0;
    vkEnumerateInstanceVersion(&packed);
    return ApiVersion::FromPacked(packed);
}

// Sets an environment variable for this process, or removes it (nullptr).
static void SetVariable(const char* name, const char* value)
{
#ifdef _WIN32
    _putenv_s(name, value ? value : "");
#else
    if (value && *value) setenv(name, value, 1);
    else unsetenv(name);
#endif
}

// Does an error's text name something? Printed as a sentence, not as two npos values.
static bool Mentions(const Error& e, const char* what) { return e.Detail().find(what) != std::string::npos; }

// One invalid call the validation layer always reports: a queue priority of 2, where 0 to 1 is allowed
// (VUID-VkDeviceQueueCreateInfo-pQueuePriorities-00383). If a device is made anyway, it is destroyed.
static void MakeOneValidationError(VkInstance instance)
{
    uint32_t count = 1u;
    VkPhysicalDevice gpu = VK_NULL_HANDLE;
    vkEnumeratePhysicalDevices(instance, &count, &gpu);
    const float priority = 2.0f;
    VkDeviceQueueCreateInfo queue{};
    queue.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queue.queueCount = 1u;
    queue.pQueuePriorities = &priority;
    VkDeviceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    info.queueCreateInfoCount = 1u;
    info.pQueueCreateInfos = &queue;
    VkDevice device = VK_NULL_HANDLE;
    if (vkCreateDevice(gpu, &info, nullptr, &device) == VK_SUCCESS) vkDestroyDevice(device, nullptr);
}

FRG_TEST("An instance is created, and says what it negotiated",
         "Everything else in the engine starts here. The version it reports is the one the rest of the engine may use - "
         "not the one you asked for, which the loader may not have.",
         "A version above the loader's means NegotiatedVersion returns what was asked for, not what negotiation settled "
         "on: store min(desired, loader) at creation and return that. VK_EXT_debug_utils is enabled exactly when "
         "validation is - the messenger needs it.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    const bool validation = FRG::Test::ValidationLayerAvailable();
    auto instance = InstanceBuilder().SetApplicationName("lesson05 test").SetValidation(validation).Build();
    REQUIRE_MESSAGE(instance, (instance ? "" : instance.GetError().Detail()));
    CHECK(instance->Handle() != VK_NULL_HANDLE);
    const ApiVersion negotiated = instance->NegotiatedVersion();
    CHECK_MESSAGE(negotiated >= kApiFloor, "negotiated " << negotiated.Major() << "." << negotiated.Minor() << ", below the minimum");
    CHECK_MESSAGE(negotiated <= LoaderVersion(), "negotiated " << negotiated.Major() << "." << negotiated.Minor() << ", above the loader's "
                  << LoaderVersion().Major() << "." << LoaderVersion().Minor() << " - the version asked for, not the one agreed");
    CHECK(negotiated <= kApiDesired);
    CHECK(instance->HasExtension(VK_EXT_DEBUG_UTILS_EXTENSION_NAME) == validation);
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A required extension that does not exist stops creation, and every one missing is named",
         "A learner told \"an extension is missing\" has to guess which. Told the name - every name, not just the first - "
         "they can look it up.",
         "An error naming only the first means the loop stopped at it: collect every required extension the loader does "
         "not list, then return ExtensionMissing with all of them in the message.")
{
    FRG_REQUIRE_GPU();
    auto instance = InstanceBuilder().SetValidation(false).AddRequiredExtension("VK_FRG_no_such_extension")
                                     .AddRequiredExtension("VK_FRG_nor_this_one").Build();
    REQUIRE_FALSE_MESSAGE(instance, "the instance was created: a missing required extension did not stop it");
    CHECK(instance.GetError().Code() == ErrorCode::ExtensionMissing);
    CHECK_MESSAGE(Mentions(instance.GetError(), "VK_FRG_no_such_extension"), "the error does not name the first; it said: " << instance.GetError().Detail());
    CHECK_MESSAGE(Mentions(instance.GetError(), "VK_FRG_nor_this_one"), "the error does not name the second; it said: " << instance.GetError().Detail());
}

FRG_TEST("An optional extension that does not exist is left out, not fatal",
         "Optional means \"use it if it is there\": an engine that fails without a nice-to-have runs on fewer machines.",
         "Creation failing here means the optional list was checked as if it were required. Only a missing required "
         "extension is an error; a missing optional one is simply not enabled - and HasExtension says so.")
{
    FRG_REQUIRE_GPU();
    auto instance = InstanceBuilder().SetValidation(false).AddOptionalExtension("VK_FRG_no_such_extension").Build();
    REQUIRE_MESSAGE(instance, "creation failed over an optional extension: " << (instance ? "" : instance.GetError().Detail()));
    CHECK_FALSE(instance->HasExtension("VK_FRG_no_such_extension"));
}

FRG_TEST("An extension a layer offers is enabled with that layer",
         "A layer brings extensions of its own: the validation layer offers VK_EXT_validation_features, which turns on "
         "its synchronization checks (Lesson 37's framework asks for it), and the loader's own list does not hold it.",
         "Not enabled with validation on: the plan looked only at the loader's list. Plan the layers first, then add "
         "EnumerateInstanceExtensions(layer) of each layer to be enabled to the extensions offered.")
{
    FRG_REQUIRE_GPU();
    uint32_t count = 0u;
    if (vkEnumerateInstanceExtensionProperties("VK_LAYER_KHRONOS_validation", &count, nullptr) != VK_SUCCESS || count == 0u)
    {
        MESSAGE("the validation layer is not installed here: nothing to check");
        return;
    }
    std::vector<VkExtensionProperties> offered(count);
    vkEnumerateInstanceExtensionProperties("VK_LAYER_KHRONOS_validation", &count, offered.data());
    const bool offers = std::any_of(offered.begin(), offered.begin() + count, [](const VkExtensionProperties& e) {
        return std::string(e.extensionName) == "VK_EXT_validation_features"; });
    if (!offers)
    {
        MESSAGE("this validation layer does not offer VK_EXT_validation_features: nothing to check");
        return;
    }
    const std::vector<std::string> layerOwn = EnumerateInstanceExtensions("VK_LAYER_KHRONOS_validation");
    CHECK_MESSAGE(std::find(layerOwn.begin(), layerOwn.end(), "VK_EXT_validation_features") != layerOwn.end(),
                  "EnumerateInstanceExtensions(\"VK_LAYER_KHRONOS_validation\") does not list VK_EXT_validation_features");
    auto validating = InstanceBuilder().SetValidation(true).AddOptionalExtension("VK_EXT_validation_features").Build();
    REQUIRE_MESSAGE(validating, (validating ? "" : validating.GetError().Detail()));
    CHECK_MESSAGE(validating->HasExtension("VK_EXT_validation_features"),
                  "validation on, and the validation layer's own extension was not enabled");
    auto plain = InstanceBuilder().SetValidation(false).AddOptionalExtension("VK_EXT_validation_features").Build();
    REQUIRE_MESSAGE(plain, (plain ? "" : plain.GetError().Detail()));
    const std::vector<std::string> loaderOwn = EnumerateInstanceExtensions();
    const bool loaderOffers = std::find(loaderOwn.begin(), loaderOwn.end(), "VK_EXT_validation_features") != loaderOwn.end();
    const bool enabledWithout = plain->HasExtension("VK_EXT_validation_features");
    CHECK_MESSAGE(enabledWithout == loaderOffers, "validation off: enabled " << enabledWithout << ", though the loader itself offers it: " << loaderOffers);
}

FRG_TEST("A required layer that does not exist stops creation; an optional one does not, and without the validation layer validation is off",
         "Layers are planned exactly like extensions, and fail the same way: a missing required layer names itself. The "
         "validation layer is an optional one: asked for and absent, the instance is made, and must not claim to validate.",
         "Created anyway, or failed with VulkanCallFailed: the layers were never checked, and vkCreateInstance met the "
         "missing one first. Plan them like extensions: LayerMissing for a required layer, silence for an optional one. "
         "\"validation on\" without the layer means validating was taken from the request alone: take it from the plans.")
{
    FRG_REQUIRE_GPU();
    auto required = InstanceBuilder().SetValidation(false).AddRequiredLayer("VK_LAYER_FRG_no_such_layer").Build();
    REQUIRE_FALSE_MESSAGE(required, "the instance was created: a missing required layer did not stop it");
    CHECK_MESSAGE(required.GetError().Code() == ErrorCode::LayerMissing, "failed, but not as LayerMissing: " << required.GetError().Detail());
    CHECK_MESSAGE(Mentions(required.GetError(), "VK_LAYER_FRG_no_such_layer"), "the error does not name the layer: " << required.GetError().Detail());
    // A missing layer is named before missing extensions: the extensions a layer offers are missing with it.
    auto both = InstanceBuilder().SetValidation(false).AddRequiredLayer("VK_LAYER_FRG_no_such_layer")
                    .AddRequiredExtension("VK_FRG_no_such_extension").Build();
    REQUIRE_FALSE(both);
    CHECK_MESSAGE(both.GetError().Code() == ErrorCode::LayerMissing,
                  "a layer and an extension both missing: the layer is named first, and it said: " << both.GetError().Detail());
    auto optional = InstanceBuilder().SetValidation(false).AddOptionalLayer("VK_LAYER_FRG_no_such_layer").Build();
    CHECK_MESSAGE(optional, (optional ? "" : optional.GetError().Detail()));

    // The validation layer hidden from the loader (VK_LOADER_LAYERS_DISABLE, loader 1.3.234 and later): validation asked
    // for, the instance made, and its Info line saying "validation off". A loader that ignores the variable skips this.
    const char* had = std::getenv("VK_LOADER_LAYERS_DISABLE");
    const std::string saved = had ? had : "";
    SetVariable("VK_LOADER_LAYERS_DISABLE", "VK_LAYER_KHRONOS_validation");
    const std::vector<std::string> layers = EnumerateInstanceLayers();
    if (std::find(layers.begin(), layers.end(), "VK_LAYER_KHRONOS_validation") == layers.end())
    {
        auto sink = std::make_shared<MemorySink>();
        Log::AddSink(sink);
        auto unvalidated = InstanceBuilder().SetValidation(true).Build();
        Log::ClearSinks();
        CHECK_MESSAGE(unvalidated, "creation failed without the validation layer: " << (unvalidated ? "" : unvalidated.GetError().Detail()));
        const auto records = sink->Records();
        const auto line = std::find_if(records.begin(), records.end(), [](const LogRecord& r) { return r.message.rfind("Instance created: ", 0) == 0; });
        REQUIRE_MESSAGE(line != records.end(), "no Info line beginning \"Instance created: \"");
        CHECK_MESSAGE(line->message.find("validation off") != std::string::npos,
                      "the layer is not there, and the instance says: " << line->message);
    }
    else
        MESSAGE("this loader ignores VK_LOADER_LAYERS_DISABLE: the validation layer could not be hidden");
    SetVariable("VK_LOADER_LAYERS_DISABLE", had ? saved.c_str() : nullptr);
}

FRG_TEST("A minimum version the loader cannot give stops creation, and so does a minimum above the desired version",
         "An engine written for Vulkan 1.3 must not start on a 1.0 loader and fail later, somewhere confusing. A desired "
         "version below the minimum is the caller's own two numbers disagreeing: the loader is not to blame.",
         "Created anyway means the minimum was never compared. Negotiate first - the loader's version, clamped to the "
         "desired one - and below the minimum return LoaderTooOld, before calling vkCreateInstance. LoaderTooOld for a "
         "desired 1.2 and a minimum 1.3 means the two were never compared: InvalidArgument, before negotiating.")
{
    FRG_REQUIRE_GPU();
    auto instance = InstanceBuilder().SetValidation(false).SetMinimumApiVersion(ApiVersion{9u, 9u})
                                     .SetDesiredApiVersion(ApiVersion{9u, 9u}).Build();
    REQUIRE_FALSE_MESSAGE(instance, "the instance was created at a version the loader cannot give: the minimum was never compared");
    CHECK(instance.GetError().Code() == ErrorCode::LoaderTooOld);
    auto backwards = InstanceBuilder().SetValidation(false).SetMinimumApiVersion(ApiVersion{1u, 3u})
                                      .SetDesiredApiVersion(ApiVersion{1u, 2u}).Build();
    REQUIRE_FALSE_MESSAGE(backwards, "the instance was created with a desired version below the minimum");
    CHECK_MESSAGE(backwards.GetError().Code() == ErrorCode::InvalidArgument,
                  "failed, but not as InvalidArgument: " << backwards.GetError().Detail());
    CHECK(backwards.GetError().Detail() == "the desired Vulkan 1.2 is below the minimum 1.3");
}

FRG_TEST("A validation error reaches the log, and is counted",
         "The messenger is how Vulkan tells you that you broke a rule. Wired wrongly, the layer still finds the mistake "
         "and nobody hears it - the most expensive kind of silence.",
         "An error count that does not move means no messenger exists. After vkCreateInstance, when validation is on and "
         "both the layer and VK_EXT_debug_utils were enabled, create one for desc.messageSeverities whose callback hands "
         "the message to LogValidationMessage at LogLevelFor(severity).")
{
    FRG_REQUIRE_GPU();
    if (!FRG::Test::ValidationLayerAvailable()) return;
    auto instance = InstanceBuilder().SetValidation(true).Build();
    REQUIRE_MESSAGE(instance, (instance ? "" : instance.GetError().Detail()));
    const uint64_t before = ValidationErrorsOnThisThread();
    MakeOneValidationError(instance->Handle());
    CHECK_MESSAGE(ValidationErrorsOnThisThread() > before, "the layer found an invalid queue priority, and the log counted nothing");
    CHECK_MESSAGE(LastValidationErrorOnThisThread().find("00383") != std::string::npos,
                  "the last error counted is not the queue-priority one: " << LastValidationErrorOnThisThread());
}

FRG_TEST("A callback of your own receives the messages instead of the log",
         "A tool that collects validation messages - a test harness, an editor - needs them, not a log line.",
         "Nothing heard means no messenger, or one that ignores its user data. When desc.debugCallback is set, the "
         "messenger's user data points at a copy the Instance owns, and the callback calls it instead of the log.")
{
    FRG_REQUIRE_GPU();
    if (!FRG::Test::ValidationLayerAvailable()) return;
    int heard = 0;
    auto instance = InstanceBuilder().SetValidation(true)
                        .SetDebugCallback([&](MessageSeverity, const char*) { ++heard; }).Build();
    REQUIRE_MESSAGE(instance, (instance ? "" : instance.GetError().Detail()));
    const uint64_t logged = ValidationErrorsOnThisThread();
    MakeOneValidationError(instance->Handle());
    CHECK_MESSAGE(heard > 0, "the layer found an invalid queue priority, and your callback heard nothing");
    CHECK_MESSAGE(ValidationErrorsOnThisThread() == logged, "the message went to the log as well as to your callback");
}

FRG_TEST("The instance lists the physical devices Vulkan sees",
         "Choosing a GPU (Lesson 06) starts from this list. Missing one means an engine that ignores the user's best card.",
         "Null handles, the right number of them, mean the list was counted and never filled. Ask "
         "vkEnumeratePhysicalDevices twice: once for the count, once to fill a vector that size.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    auto instance = InstanceBuilder().SetValidation(FRG::Test::ValidationLayerAvailable()).Build();
    REQUIRE_MESSAGE(instance, (instance ? "" : instance.GetError().Detail()));
    uint32_t count = 0u;
    vkEnumeratePhysicalDevices(instance->Handle(), &count, nullptr);
    std::vector<VkPhysicalDevice> direct(count);
    vkEnumeratePhysicalDevices(instance->Handle(), &count, direct.data());
    const std::vector<VkPhysicalDevice> yours = instance->EnumeratePhysicalDevices();
    CHECK_MESSAGE(yours == direct, "your list differs from Vulkan's - " << yours.size() << " entries"
                  << (yours.empty() || yours.front() ? "" : ", the first a null handle"));
    CHECK_FALSE(yours.empty());
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Creating and destroying an instance reports nothing",
         "The validation layer checks destruction too: a messenger never destroyed, or destroyed after its instance, is "
         "reported as the instance goes.",
         "A message as the instance goes means the messenger was still alive: MessengerDeleter must call "
         "vkDestroyDebugUtilsMessengerEXT with its owner, and the members' order in the header makes it run first.")
{
    FRG_REQUIRE_GPU();
    if (!FRG::Test::ValidationLayerAvailable()) return;
    int heard = 0;
    {
        auto instance = InstanceBuilder().SetValidation(true)
                            .SetDebugCallback([&](MessageSeverity s, const char*) { if (s == MessageSeverity::Error) ++heard; }).Build();
        REQUIRE_MESSAGE(instance, (instance ? "" : instance.GetError().Detail()));
    }
    CHECK_MESSAGE(heard == 0, "the layer reported " << heard << " error(s) as the instance was destroyed - a messenger left alive");
}

FRG_TEST("Something left alive when the instance goes is still reported",
         "A device never destroyed is reported by vkDestroyInstance - after the persistent messenger is gone. Unless "
         "something is still listening then, the one report that catches the leak goes nowhere.",
         "Nothing heard means only the persistent messenger exists. Chain a VkDebugUtilsMessengerCreateInfoEXT into "
         "VkInstanceCreateInfo's pNext as well: it hears what happens inside vkCreateInstance and vkDestroyInstance.")
{
    FRG_REQUIRE_GPU();
    if (!FRG::Test::ValidationLayerAvailable()) return;
    int heard = 0;
    {
        auto instance = InstanceBuilder().SetValidation(true)
                            .SetDebugCallback([&](MessageSeverity s, const char*) { if (s == MessageSeverity::Error) ++heard; }).Build();
        REQUIRE_MESSAGE(instance, (instance ? "" : instance.GetError().Detail()));
        uint32_t count = 1u;
        VkPhysicalDevice gpu = VK_NULL_HANDLE;
        vkEnumeratePhysicalDevices(instance->Handle(), &count, &gpu);
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo queue{};
        queue.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queue.queueCount = 1u;
        queue.pQueuePriorities = &priority;
        VkDeviceCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        info.queueCreateInfoCount = 1u;
        info.pQueueCreateInfos = &queue;
        VkDevice leaked = VK_NULL_HANDLE;
        REQUIRE(vkCreateDevice(gpu, &info, nullptr, &leaked) == VK_SUCCESS);   // never destroyed, on purpose
    }
    CHECK_MESSAGE(heard > 0, "a device was left alive, and nothing was reported as the instance went");
}

FRG_TEST("The loader's extensions and layers are listed as Vulkan lists them",
         "Every plan in Lesson 05 is made against these two lists. A name missing from them is an extension the engine "
         "believes absent - refused when required, silently skipped when optional.",
         "An empty or short list means one of Vulkan's two calls was skipped: ask for the count, then fill an array of "
         "that size, and copy every name.")
{
    FRG_REQUIRE_GPU();
    uint32_t count = 0u;
    vkEnumerateInstanceExtensionProperties(nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateInstanceExtensionProperties(nullptr, &count, extensions.data());
    const std::vector<std::string> yours = EnumerateInstanceExtensions();
    REQUIRE_MESSAGE(yours.size() == count, yours.size() << " extensions listed; the loader offers " << count);
    for (const VkExtensionProperties& e : extensions)
        CHECK_MESSAGE(std::find(yours.begin(), yours.end(), std::string(e.extensionName)) != yours.end(), e.extensionName << " is missing from your list");
    uint32_t layerCount = 0u;
    vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
    CHECK_MESSAGE(EnumerateInstanceLayers().size() == layerCount, EnumerateInstanceLayers().size() << " layers listed; the loader offers " << layerCount);
}

FRG_TEST("A moved instance keeps delivering to its callback",
         "Instances are returned by value, so every one is moved at least once. A messenger pointing into the old "
         "object's memory calls through a dangling pointer - a crash, or worse, on the first message.",
         "If this test crashes rather than fails, the messenger's user data points at something that died - a local in "
         "Create, or the Instance itself. Keep the callback on the heap (callback_) and give the messenger that address: "
         "moving the Instance moves the pointer, not the callback.")
{
    FRG_REQUIRE_GPU();
    if (!FRG::Test::ValidationLayerAvailable()) return;
    int heard = 0;
    auto made = InstanceBuilder().SetValidation(true).SetDebugCallback([&](MessageSeverity, const char*) { ++heard; }).Build();
    REQUIRE_MESSAGE(made, (made ? "" : made.GetError().Detail()));
    Instance moved = std::move(made).Value();
    Instance again = std::move(moved);
    MakeOneValidationError(again.Handle());
    CHECK_MESSAGE(heard > 0, "after two moves, your callback heard nothing");
}

// ------------------------------------------------------------------ the device, on the real GPU

// An instance for the device tests: validation on where the layer is installed. Its own tests are above.
static Instance TestInstance()
{
    auto made = InstanceBuilder().SetApplicationName("lesson10 device tests").SetValidation(FRG::Test::ValidationLayerAvailable()).Build();
    REQUIRE_MESSAGE(made, "the instance could not be created, so no device test can run: " << (made ? "" : made.GetError().Detail()));
    return std::move(made).Value();
}

// discard, as glslangValidator 15.4.0 compiles it with -V --target-env vulkan1.3 (SPIR-V 1.6): OpDemoteToHelperInvocation,
// with the DemoteToHelperInvocation capability. Up to 15.3 it is OpTerminateInvocation, which needs no feature.
//   #version 450
//   layout(location = 0) out vec4 colour;
//   void main() { if (gl_FragCoord.x < 1.0) discard; colour = vec4(1.0); }
static constexpr uint32_t kDiscardFrom154[] = {
    0x07230203u, 0x00010600u, 0x0008000bu, 0x00000017u, 0x00000000u, 0x00020011u, 0x00000001u, 0x00020011u,
    0x00001503u, 0x0006000bu, 0x00000001u, 0x4c534c47u, 0x6474732eu, 0x3035342eu, 0x00000000u, 0x0003000eu,
    0x00000000u, 0x00000001u, 0x0007000fu, 0x00000004u, 0x00000004u, 0x6e69616du, 0x00000000u, 0x00000009u,
    0x00000015u, 0x00030010u, 0x00000004u, 0x00000007u, 0x00030003u, 0x00000002u, 0x000001c2u, 0x00040005u,
    0x00000004u, 0x6e69616du, 0x00000000u, 0x00060005u, 0x00000009u, 0x465f6c67u, 0x43676172u, 0x64726f6fu,
    0x00000000u, 0x00040005u, 0x00000015u, 0x6f6c6f63u, 0x00007275u, 0x00040047u, 0x00000009u, 0x0000000bu,
    0x0000000fu, 0x00040047u, 0x00000015u, 0x0000001eu, 0x00000000u, 0x00020013u, 0x00000002u, 0x00030021u,
    0x00000003u, 0x00000002u, 0x00030016u, 0x00000006u, 0x00000020u, 0x00040017u, 0x00000007u, 0x00000006u,
    0x00000004u, 0x00040020u, 0x00000008u, 0x00000001u, 0x00000007u, 0x0004003bu, 0x00000008u, 0x00000009u,
    0x00000001u, 0x00040015u, 0x0000000au, 0x00000020u, 0x00000000u, 0x0004002bu, 0x0000000au, 0x0000000bu,
    0x00000000u, 0x00040020u, 0x0000000cu, 0x00000001u, 0x00000006u, 0x0004002bu, 0x00000006u, 0x0000000fu,
    0x3f800000u, 0x00020014u, 0x00000010u, 0x00040020u, 0x00000014u, 0x00000003u, 0x00000007u, 0x0004003bu,
    0x00000014u, 0x00000015u, 0x00000003u, 0x0007002cu, 0x00000007u, 0x00000016u, 0x0000000fu, 0x0000000fu,
    0x0000000fu, 0x0000000fu, 0x00050036u, 0x00000002u, 0x00000004u, 0x00000000u, 0x00000003u, 0x000200f8u,
    0x00000005u, 0x00050041u, 0x0000000cu, 0x0000000du, 0x00000009u, 0x0000000bu, 0x0004003du, 0x00000006u,
    0x0000000eu, 0x0000000du, 0x000500b8u, 0x00000010u, 0x00000011u, 0x0000000eu, 0x0000000fu, 0x000300f7u,
    0x00000013u, 0x00000000u, 0x000400fau, 0x00000011u, 0x00000012u, 0x00000013u, 0x000200f8u, 0x00000012u,
    0x00011504u, 0x000200f9u, 0x00000013u, 0x000200f8u, 0x00000013u, 0x0003003eu, 0x00000015u, 0x00000016u,
    0x000100fdu, 0x00010038u
};

// Every Vulkan 1.2 feature this GPU reports, by position: the feature structure is its header, then only VkBool32 fields.
static std::vector<VkBool32> Vulkan12Features(VkPhysicalDevice gpu)
{
    VkPhysicalDeviceVulkan12Features f12{};
    f12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
    VkPhysicalDeviceFeatures2 f{};
    f.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    f.pNext = &f12;
    vkGetPhysicalDeviceFeatures2(gpu, &f);
    // Up to just past the last field, not sizeof: sizeof counts the padding after it, which is no feature.
    const VkBool32* first = &f12.samplerMirrorClampToEdge;
    const size_t count = (offsetof(VkPhysicalDeviceVulkan12Features, subgroupBroadcastDynamicId) + sizeof(VkBool32) -
                          offsetof(VkPhysicalDeviceVulkan12Features, samplerMirrorClampToEdge)) / sizeof(VkBool32);
    return {first, first + count};
}

FRG_TEST("A device is created on a GPU that can draw, with its queue, at the priority asked for",
         "Every buffer, image and pipeline from Lesson 11 on is made from this device, and every command goes to this queue.",
         "A null queue means vkGetDeviceQueue was never called, or asked for another family. Create one queue in "
         "desc.queueFamilyIndex at desc.queuePriority, then fetch queue 0 of that family, and keep the family beside it. "
         "No layer error for a priority of 2 means the priority never reached vkCreateDevice: point pQueuePriorities "
         "at desc.queuePriority.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    const Instance instance = TestInstance();
    auto device = DeviceBuilder().SetPresentRequired(false).Build(instance);
    REQUIRE_MESSAGE(device, "no device: " << (device ? "" : device.GetError().Detail()));
    CHECK(device->Handle() != VK_NULL_HANDLE);
    const std::vector<VkPhysicalDevice> gpus = instance.EnumeratePhysicalDevices();
    CHECK_MESSAGE(std::find(gpus.begin(), gpus.end(), device->PhysicalHandle()) != gpus.end(), "PhysicalHandle is none of the instance's GPUs");
    const Queue& queue = device->GraphicsQueue();
    REQUIRE_MESSAGE(queue.Handle() != VK_NULL_HANDLE, "the device has no queue");
    VkQueue direct = VK_NULL_HANDLE;
    vkGetDeviceQueue(device->Handle(), queue.FamilyIndex(), 0u, &direct);
    CHECK_MESSAGE(queue.Handle() == direct, "GraphicsQueue is not queue 0 of family " << queue.FamilyIndex());
    uint32_t count = 0u;
    vkGetPhysicalDeviceQueueFamilyProperties(device->PhysicalHandle(), &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(device->PhysicalHandle(), &count, families.data());
    REQUIRE(queue.FamilyIndex() < count);
    CHECK_MESSAGE((families[queue.FamilyIndex()].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0u, "family " << queue.FamilyIndex() << " cannot do graphics");
    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(device->PhysicalHandle(), &props);
    CHECK_MESSAGE(std::string(device->Properties().deviceName) == props.deviceName, "Properties() is not this GPU's");
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);

    // The priority reaches vkCreateDevice: 2, outside 0 to 1, is VUID-VkDeviceQueueCreateInfo-pQueuePriorities-00383.
    // DeviceBuilder::SetQueuePriority refuses 2 with an assertion, so this description is filled by hand.
    if (!FRG::Test::ValidationLayerAvailable()) return;
    DeviceDesc desc;
    desc.physicalDevice = device->PhysicalHandle();
    desc.queueFamilyIndex = queue.FamilyIndex();
    desc.queuePriority = 2.0f;
    const uint64_t before = ValidationErrorsOnThisThread();
    {
        auto invalid = Device::Create(instance, desc);
    }
    CHECK_MESSAGE(ValidationErrorsOnThisThread() > before, "a queue priority of 2 reached the layer as no error: was it passed at all?");
    CHECK_MESSAGE(LastValidationErrorOnThisThread().find("00383") != std::string::npos,
                  "the last error counted is not the queue-priority one: " << LastValidationErrorOnThisThread());
}

FRG_TEST("Build says which GPU it chose, and why",
         "On a laptop with two GPUs, the first question about any bug is which one ran it. The log must answer it before anyone "
         "has to ask.",
         "No such line means Build chose silently. After selecting, log at Info in the category Device: \"Selected \", the "
         "GPU's name, its type, its Vulkan version and the queue family chosen.")
{
    FRG_REQUIRE_GPU();
    const Instance instance = TestInstance();
    auto sink = std::make_shared<MemorySink>();
    Log::AddSink(sink);
    auto device = DeviceBuilder().SetPresentRequired(false).Build(instance);
    Log::ClearSinks();
    REQUIRE(device);
    const std::string name = device->Properties().deviceName;
    const auto records = sink->Records();
    const auto said = std::find_if(records.begin(), records.end(), [&](const LogRecord& r) {
        return r.level == LogLevel::Info && r.message.rfind("Selected " + name, 0) == 0; });
    REQUIRE_MESSAGE(said != records.end(), "no Info line beginning \"Selected " << name << "\"");
    CHECK_MESSAGE(said->category == "Device", "the line is in category " << said->category << ", not Device");
    CHECK_MESSAGE(said->message.find("queue family " + std::to_string(device->GraphicsQueue().FamilyIndex())) != std::string::npos,
                  "the line does not name the queue family: " << said->message);
}

FRG_TEST("The features asked for are the features enabled - and work",
         "A feature recorded as on but never passed to vkCreateDevice is a lie the first use exposes: the validation "
         "layer reports it at the call that needs it, far from the mistake.",
         "A validation error at vkCreateSemaphore means the feature was recorded but never reached vkCreateDevice. Timeline "
         "semaphores live in VkPhysicalDeviceVulkan12Features: chain that structure whenever any of its features is wanted "
         "- including this one. A validation error at vkCreateShaderModule means shaderDemoteToHelperInvocation, on by "
         "default, never reached vkCreateDevice: it is a Vulkan 1.3 feature, set in VkPhysicalDeviceVulkan13Features "
         "beside dynamicRendering.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    const Instance instance = TestInstance();
    auto device = DeviceBuilder().SetPresentRequired(false).SetTimelineSemaphores(true).Build(instance);
    REQUIRE_MESSAGE(device, "no device: " << (device ? "" : device.GetError().Detail()));
    CHECK(device->EnabledFeatures().timelineSemaphores);
    CHECK(device->EnabledFeatures().dynamicRendering);
    CHECK_FALSE(device->EnabledFeatures().multiview);
    // Use it: a timeline semaphore is invalid on a device created without the feature, and the layer says so.
    VkSemaphoreTypeCreateInfo type{};
    type.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
    type.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
    VkSemaphoreCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    info.pNext = &type;
    VkSemaphore semaphore = VK_NULL_HANDLE;
    CHECK(vkCreateSemaphore(device->Handle(), &info, nullptr, &semaphore) == VK_SUCCESS);
    vkDestroySemaphore(device->Handle(), semaphore, nullptr);
    // And a default: a module holding discard as glslang 15.4 and later compile it needs shaderDemoteToHelperInvocation
    // (VUID-VkShaderModuleCreateInfo-pCode-08740), and the layer says so at vkCreateShaderModule.
    CHECK(device->EnabledFeatures().shaderDemoteToHelperInvocation);
    VkShaderModuleCreateInfo module{};
    module.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    module.codeSize = sizeof(kDiscardFrom154);
    module.pCode = kDiscardFrom154;
    VkShaderModule shader = VK_NULL_HANDLE;
    CHECK(vkCreateShaderModule(device->Handle(), &module, nullptr, &shader) == VK_SUCCESS);
    vkDestroyShaderModule(device->Handle(), shader, nullptr);
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A device extension that does not exist stops creation, and is named",
         "Asked for by name and missing, an extension must say so by name - from selection, and from creation if you "
         "chose the GPU yourself.",
         "\"Made a device without a required extension\" means Device::Create trusted selection to have checked. It cannot: "
         "you may have chosen the GPU yourself. Plan the extensions in Create too, and return ExtensionMissing naming each "
         "missing one. Build refuses every GPU first, with NoSuitableDevice and DescribeRejections.")
{
    FRG_REQUIRE_GPU();
    const Instance instance = TestInstance();
    auto selected = DeviceBuilder().SetPresentRequired(false).AddRequiredExtension("VK_FRG_no_such_extension").Build(instance);
    REQUIRE_FALSE_MESSAGE(selected, "a device was created without a required extension");
    CHECK(selected.GetError().Code() == ErrorCode::NoSuitableDevice);
    CHECK_MESSAGE(Mentions(selected.GetError(), "VK_FRG_no_such_extension"), "the error does not name the extension: " << selected.GetError().Detail());
    DeviceDesc desc;
    desc.physicalDevice = instance.EnumeratePhysicalDevices().front();
    desc.requiredExtensions = {"VK_FRG_no_such_extension"};
    auto created = Device::Create(instance, desc);
    REQUIRE_FALSE_MESSAGE(created, "Device::Create made a device without a required extension");
    CHECK_MESSAGE(created.GetError().Code() == ErrorCode::ExtensionMissing, "failed, but not as ExtensionMissing: " << created.GetError().Detail());
    CHECK_MESSAGE(Mentions(created.GetError(), "VK_FRG_no_such_extension"), "the error does not name the extension: " << created.GetError().Detail());
}

FRG_TEST("An optional device extension that does not exist is left out, not fatal",
         "The same rule as the instance's: optional means use it if it is there.",
         "Creation failing here means the optional list was checked as if it were required: plan it apart, and enable only "
         "what the GPU lists.")
{
    FRG_REQUIRE_GPU();
    const Instance instance = TestInstance();
    auto device = DeviceBuilder().SetPresentRequired(false).AddOptionalExtension("VK_FRG_no_such_extension").Build(instance);
    CHECK_MESSAGE(device, "creation failed over an optional extension: " << (device ? "" : device.GetError().Detail()));
}

FRG_TEST("A feature this GPU does not have stops creation, and is named",
         "A feature switched on that the GPU lacks is invalid Vulkan: some drivers refuse it, some take it and misbehave. "
         "The engine must refuse first, and say which.",
         "Failing as VulkanCallFailed from vkCreateDevice means the driver refused what the engine should have: the "
         "request was never compared with what the GPU has. Query its features first; anything asked for and absent is "
         "FeatureUnsupported - including each field of a Vulkan 1.2 structure of your own, merged into the engine's.")
{
    FRG_REQUIRE_GPU();
    const Instance instance = TestInstance();
    const VkPhysicalDevice gpu = instance.EnumeratePhysicalDevices().front();
    const std::vector<VkBool32> have = Vulkan12Features(gpu);
    const auto missing = std::find(have.begin(), have.end(), VkBool32(VK_FALSE));
    if (missing == have.end()) { MESSAGE("this GPU has every Vulkan 1.2 feature: nothing to refuse"); return; }
    VkPhysicalDeviceVulkan12Features ask{};
    ask.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
    (&ask.samplerMirrorClampToEdge)[missing - have.begin()] = VK_TRUE;
    DeviceDesc desc;
    desc.physicalDevice = gpu;
    desc.extensionStructs = {&ask};
    auto device = Device::Create(instance, desc);
    REQUIRE_FALSE_MESSAGE(device, "a device was created with Vulkan 1.2 feature " << (missing - have.begin()) << ", which this GPU reports it lacks");
    CHECK_MESSAGE(device.GetError().Code() == ErrorCode::FeatureUnsupported, "failed, but not as FeatureUnsupported: " << device.GetError().Detail());
}

FRG_TEST("Your own Vulkan 1.2 feature structure is merged with the engine's, not refused",
         "Some features have no setter - vulkanMemoryModel, say. Passed as your own structure, it must reach the device "
         "alongside the engine's own Vulkan 1.2 features: Vulkan refuses the same structure chained twice.",
         "Refused, or a validation error, means your structure and the engine's were both chained - two of one type. A "
         "caller's Vulkan 1.1, 1.2 or 1.3 structure is not chained: its requests are ORed into the engine's structure of "
         "that type, which is chained once. Refused for a feature it never asked for: the merge walked past the last "
         "field into the padding; stop at the last field's end, not at sizeof.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    const Instance instance = TestInstance();
    const VkPhysicalDevice gpu = instance.EnumeratePhysicalDevices().front();
    VkPhysicalDeviceVulkan12Features own{};
    own.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
    const size_t field = offsetof(VkPhysicalDeviceVulkan12Features, vulkanMemoryModel) - offsetof(VkPhysicalDeviceVulkan12Features, samplerMirrorClampToEdge);
    if (!Vulkan12Features(gpu)[field / sizeof(VkBool32)]) { MESSAGE("this GPU lacks vulkanMemoryModel: nothing to merge"); return; }
    own.vulkanMemoryModel = VK_TRUE;
    auto device = DeviceBuilder().SetPhysicalDevice(gpu).SetPresentRequired(false).SetTimelineSemaphores(true).AddExtensionStruct(&own).Build(instance);
    REQUIRE_MESSAGE(device, "your structure and the engine's did not make one device: " << (device ? "" : device.GetError().Detail()));
    CHECK(device->EnabledFeatures().timelineSemaphores);
    // The 4 bytes of padding after the last field are no feature: filled with 0xFF, only the 47 fields cleared but
    // vulkanMemoryModel, the structure asks for nothing else. A merge that walks to sizeof reads the padding as a 48th.
    VkPhysicalDeviceVulkan12Features padded;
    std::memset(&padded, 0xFF, sizeof padded);
    padded.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
    padded.pNext = nullptr;
    std::memset(&padded.samplerMirrorClampToEdge, 0, offsetof(VkPhysicalDeviceVulkan12Features, subgroupBroadcastDynamicId) +
                sizeof(VkBool32) - offsetof(VkPhysicalDeviceVulkan12Features, samplerMirrorClampToEdge));
    padded.vulkanMemoryModel = VK_TRUE;
    auto again = DeviceBuilder().SetPhysicalDevice(gpu).SetPresentRequired(false).AddExtensionStruct(&padded).Build(instance);
    CHECK_MESSAGE(again, "a structure asking only for vulkanMemoryModel was refused: " << (again ? "" : again.GetError().Detail()));
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A structure Vulkan allows twice reaches the device twice",
         "A few structures may appear more than once in one chain: VkDevicePrivateDataCreateInfo, a request for "
         "private-data slots, is one. The builder accepts a second (Lesson 06), so creating the device must chain both "
         "rather than refuse the second.",
         "Refused with InvalidArgument: Create's check for a repeated type must ask MayRepeatInChain. Created, but the "
         "first request not pointing at the second: your structures went through a FeatureChain, which keeps one of "
         "each type and drops the rest. Link yours with LinkExtensionStructs, the engine's feature chain as the tail.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    const Instance instance = TestInstance();
    const VkPhysicalDevice gpu = instance.EnumeratePhysicalDevices().front();
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(gpu, &properties);
    if (ApiVersion::FromPacked(properties.apiVersion) < ApiVersion{1u, 3u}) { MESSAGE("this GPU is below Vulkan 1.3: no privateData to ask for"); return; }
    VkPhysicalDeviceVulkan13Features features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    features.privateData = VK_TRUE;                       // required of every Vulkan 1.3 device
    VkDevicePrivateDataCreateInfo first{};
    first.sType = VK_STRUCTURE_TYPE_DEVICE_PRIVATE_DATA_CREATE_INFO;
    first.privateDataSlotRequestCount = 1u;
    VkDevicePrivateDataCreateInfo second = first;
    auto device = DeviceBuilder().SetPhysicalDevice(gpu).SetPresentRequired(false)
                      .AddExtensionStruct(&features).AddExtensionStruct(&first).AddExtensionStruct(&second).Build(instance);
    REQUIRE_MESSAGE(device, "two private-data requests did not make a device: " << (device ? "" : device.GetError().Detail()));
    CHECK_MESSAGE(first.pNext == &second, "the first request does not point at the second: the second was not chained");
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("FindMemoryType takes the first type that fits, and says when none does",
         "Every allocation from Lesson 11 on starts here. Vulkan orders memory types so the earlier ones are preferable: "
         "the first fit is the best fit.",
         "A type found with typeBits 0, or one typeBits excludes, means the bit test is missing; a later type when every "
         "type fits means the walk runs backwards. Walk memoryTypes from 0: a type qualifies when its bit is set in "
         "typeBits and it has every requested flag. None qualifying is an error, not index 0.")
{
    FRG_REQUIRE_GPU();
    const Instance instance = TestInstance();
    auto device = DeviceBuilder().SetPresentRequired(false).Build(instance);
    REQUIRE(device);
    VkPhysicalDeviceMemoryProperties memory{};
    vkGetPhysicalDeviceMemoryProperties(device->PhysicalHandle(), &memory);
    const VkMemoryPropertyFlags want = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    uint32_t expected = UINT32_MAX;
    for (uint32_t i = 0; i < memory.memoryTypeCount && expected == UINT32_MAX; ++i)
        if ((memory.memoryTypes[i].propertyFlags & want) == want) expected = i;
    REQUIRE(expected != UINT32_MAX);
    auto found = device->FindMemoryType(~0u, want);
    REQUIRE_MESSAGE(found, "no host-visible, coherent type found, though type " << expected << " is one");
    CHECK_MESSAGE(*found == expected, "type " << *found << " chosen; the first that fits is " << expected);
    auto excluded = device->FindMemoryType(~0u & ~(1u << expected), want);
    if (excluded) CHECK_MESSAGE(*excluded != expected, "type " << expected << " chosen though typeBits excludes it");
    auto none = device->FindMemoryType(0u, want);
    CHECK_MESSAGE(!none, "a type was found with typeBits 0 - index " << (none ? *none : 0u));
    // Asking for no particular properties, every type fits: the first is type 0. On a GPU with one type (lavapipe) this
    // cannot tell first from last; on one with several, it can.
    auto any = device->FindMemoryType(~0u, 0u);
    REQUIRE(any);
    CHECK_MESSAGE(*any == 0u, "type " << *any << " chosen when every type fits; the first is 0 - is the walk going backwards?");
}

FRG_TEST("FindSupportedFormat takes the first candidate this GPU supports",
         "Format support varies by GPU: a hardcoded format works on the machine it was written on and fails on the next.",
         "Ask vkGetPhysicalDeviceFormatProperties for each candidate in order; compare the tiling's feature flags - "
         "optimalTilingFeatures or linearTilingFeatures - with those asked for. None: an error listing what was tried.")
{
    FRG_REQUIRE_GPU();
    const Instance instance = TestInstance();
    auto device = DeviceBuilder().SetPresentRequired(false).Build(instance);
    REQUIRE(device);
    const std::vector<VkFormat> candidates{VK_FORMAT_R64G64B64A64_SFLOAT, VK_FORMAT_R16G16B16A16_SFLOAT, VK_FORMAT_R8G8B8A8_UNORM};
    const VkFormatFeatureFlags want = VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT;
    VkFormat expected = VK_FORMAT_UNDEFINED;
    for (VkFormat f : candidates) {
        VkFormatProperties props{};
        vkGetPhysicalDeviceFormatProperties(device->PhysicalHandle(), f, &props);
        if ((props.optimalTilingFeatures & want) == want) { expected = f; break; }
    }
    REQUIRE(expected != VK_FORMAT_UNDEFINED);
    auto found = device->FindSupportedFormat(candidates, VK_IMAGE_TILING_OPTIMAL, want);
    REQUIRE_MESSAGE(found, "none found, though format " << int(expected) << " qualifies");
    CHECK_MESSAGE(*found == expected, "format " << int(*found) << " chosen; the first this GPU supports is " << int(expected));
    auto none = device->FindSupportedFormat({VK_FORMAT_UNDEFINED}, VK_IMAGE_TILING_OPTIMAL, want);
    CHECK_MESSAGE(!none, "VK_FORMAT_UNDEFINED was accepted as a colour attachment");
}

FRG_TEST("The depth format and the sample count are ones this GPU can really use",
         "A depth format the GPU cannot attach, or a sample count it cannot render, fails the first frame - on someone "
         "else's machine.",
         "No depth format at all means FindSupportedFormat read the wrong tiling's features: optimal images use "
         "optimalTilingFeatures, linear ones linearTilingFeatures. MaxUsableSampleCount: the highest bit set in both "
         "framebufferColorSampleCounts and framebufferDepthSampleCounts - either alone can promise what the other refuses.")
{
    FRG_REQUIRE_GPU();
    const Instance instance = TestInstance();
    auto device = DeviceBuilder().SetPresentRequired(false).Build(instance);
    REQUIRE(device);
    auto depth = device->FindSupportedDepthFormat();
    REQUIRE_MESSAGE(depth, "no depth format found: " << (depth ? "" : depth.GetError().Detail()));
    VkFormatProperties props{};
    vkGetPhysicalDeviceFormatProperties(device->PhysicalHandle(), *depth, &props);
    CHECK_MESSAGE((props.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) != 0u,
                  "format " << int(*depth) << " cannot be a depth attachment on this GPU");
    const VkPhysicalDeviceLimits& limits = device->Properties().limits;
    const VkSampleCountFlags both = limits.framebufferColorSampleCounts & limits.framebufferDepthSampleCounts;
    VkSampleCountFlagBits expected = VK_SAMPLE_COUNT_1_BIT;
    for (VkSampleCountFlagBits b : {VK_SAMPLE_COUNT_64_BIT, VK_SAMPLE_COUNT_32_BIT, VK_SAMPLE_COUNT_16_BIT, VK_SAMPLE_COUNT_8_BIT, VK_SAMPLE_COUNT_4_BIT, VK_SAMPLE_COUNT_2_BIT})
        if (both & b) { expected = b; break; }
    CHECK_MESSAGE(device->MaxUsableSampleCount() == expected, "sample count " << int(device->MaxUsableSampleCount()) << "; both colour and depth allow " << int(expected));
}

FRG_TEST("DescribePhysicalDevice reports what Vulkan reports",
         "Selection judges GPUs by these descriptions. A field read wrongly here is a GPU judged wrongly - rejected, or "
         "chosen for something it cannot do.",
         "Zero extensions against Vulkan's many means the list was counted and never fetched. Name and type from the "
         "properties, the version unpacked from apiVersion, then every extension and every queue family - each list read "
         "with Vulkan's two-call pattern.")
{
    FRG_REQUIRE_GPU();
    const Instance instance = TestInstance();
    const VkPhysicalDevice gpu = instance.EnumeratePhysicalDevices().front();
    const DeviceDescription d = DescribePhysicalDevice(gpu, VK_NULL_HANDLE);
    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(gpu, &props);
    CHECK(d.handle == gpu);
    CHECK_MESSAGE(d.name == props.deviceName, "name '" << d.name << "', Vulkan says '" << props.deviceName << "'");
    CHECK_MESSAGE(d.apiVersion == ApiVersion::FromPacked(props.apiVersion), "version differs from Vulkan's");
    uint32_t extensions = 0u, families = 0u;
    vkEnumerateDeviceExtensionProperties(gpu, nullptr, &extensions, nullptr);
    vkGetPhysicalDeviceQueueFamilyProperties(gpu, &families, nullptr);
    CHECK_MESSAGE(d.extensions.size() == extensions, d.extensions.size() << " extensions; Vulkan lists " << extensions);
    CHECK_MESSAGE(d.queueFamilies.size() == families, d.queueFamilies.size() << " queue families; Vulkan lists " << families);
}

FRG_TEST("Waiting for an idle device and queue succeeds; creating and destroying reports nothing",
         "Shutdown waits for the GPU, then destroys: both must be clean, or every app ends in validation errors.",
         "An error as the instance goes means the device was still alive: its deleter must call vkDestroyDevice, and run "
         "before the instance's - which declaring the instance first in your code gives you. WaitIdle is vkDeviceWaitIdle "
         "or vkQueueWaitIdle through FRG_CHECK.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {   // Both inside: a device never destroyed is reported as its instance goes, so the check comes after both.
        const Instance instance = TestInstance();
        auto device = DeviceBuilder().SetPresentRequired(false).Build(instance);
        REQUIRE(device);
        CHECK(device->WaitIdle());
        CHECK(device->GraphicsQueue().WaitIdle());
        const VkQueue queue = device->GraphicsQueue().Handle();
        Device moved = std::move(device).Value();
        CHECK_MESSAGE(moved.GraphicsQueue().Handle() == queue, "the moved device has a different queue");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

namespace
{
bool GpuHasExtension(VkPhysicalDevice gpu, std::string_view name)
{
    uint32_t n = 0u;
    vkEnumerateDeviceExtensionProperties(gpu, nullptr, &n, nullptr);
    std::vector<VkExtensionProperties> props(n);
    vkEnumerateDeviceExtensionProperties(gpu, nullptr, &n, props.data());
    return std::any_of(props.begin(), props.end(), [&](const VkExtensionProperties& p) { return name == p.extensionName; });
}

/// Counts the errors logged while it lives (and keeps them off the console).
struct CountLoggedErrors final
{
    std::shared_ptr<MemorySink> sink = std::make_shared<MemorySink>();
    CountLoggedErrors() { Log::AddSink(sink); }
    ~CountLoggedErrors() { Log::ClearSinks(); }
    [[nodiscard]] size_t Errors() const
    {
        const auto records = sink->Records();
        return static_cast<size_t>(std::count_if(records.begin(), records.end(), [](const LogRecord& r) { return r.level >= LogLevel::Error; }));
    }
};
} // namespace

FRG_TEST("Missing names what a GPU lacks, and only what is required",
         "Choosing a GPU, or telling a person why none will do, needs the list in words: \"extension "
         "VK_FRG_no_such_extension\", \"feature clustercullingShader (VK_HUAWEI_cluster_culling_shader)\".",
         "Required extensions first, by vkEnumerateDeviceExtensionProperties. Then one zeroed structure per type "
         "the GPU can know, chained behind a VkPhysicalDeviceFeatures2 for vkGetPhysicalDeviceFeatures2; a type "
         "whose extension the GPU lacks is not chained, and its features are missing.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    const Instance instance = TestInstance();
    const VkPhysicalDevice gpu = instance.EnumeratePhysicalDevices().at(0);
    DeviceFeatureSet set;
    set.Require(&VkPhysicalDeviceFeatures::robustBufferAccess)               // every GPU has it: the specification requires it
       .RequireExtension("VK_FRG_no_such_extension")
       .Optional(&VkPhysicalDeviceVulkan12Features::shaderFloat16)
       .OptionalExtension("VK_FRG_no_such_optional_extension");
    const bool huawei = GpuHasExtension(gpu, "VK_HUAWEI_cluster_culling_shader");
    set.Require(&VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI::clustercullingShader);
    const std::vector<std::string> missing = set.Missing(gpu);
    REQUIRE_FALSE(missing.empty());
    CHECK(missing[0] == "extension VK_FRG_no_such_extension");
    if (!huawei) {
        REQUIRE(missing.size() == 2u);
        CHECK(missing[1] == "feature clustercullingShader (VK_HUAWEI_cluster_culling_shader)");
    }
    DeviceFeatureSet nothing;
    nothing.Require(&VkPhysicalDeviceFeatures::robustBufferAccess);
    CHECK(nothing.Missing(gpu).empty());
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("ApplyTo enables what was asked and the GPU has; a GPU lacking a requirement is refused",
         "The app asks once; the device then has every required feature, and each optional one the GPU offers, and "
         "the app can ask IsEnabled before using an optional one.",
         "Missing first: anything missing is FeatureUnsupported, logged. Then the GPU, compute if asked, the "
         "extensions, and the structures for the required features and the optional ones the GPU has, each given "
         "to AddExtensionStruct. Keep the structures in the set: Build reads them later.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    const Instance instance = TestInstance();
    const VkPhysicalDevice gpu = instance.EnumeratePhysicalDevices().at(0);
    const bool huawei = GpuHasExtension(gpu, "VK_HUAWEI_cluster_culling_shader");
    DeviceFeatureSet set;
    set.Require(&VkPhysicalDeviceFeatures::robustBufferAccess)
       .Optional(&VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI::clustercullingShader);
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    REQUIRE(set.ApplyTo(builder, gpu));
    CHECK(builder.PhysicalDeviceChosen());
    auto device = builder.Build(instance);
    REQUIRE_MESSAGE(device, "no device: " << (device ? "" : device.GetError().Detail()));
    CHECK(set.IsEnabled(&VkPhysicalDeviceFeatures::robustBufferAccess));
    CHECK(set.IsEnabled(&VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI::clustercullingShader) == huawei);
    CHECK_FALSE(set.IsEnabled(&VkPhysicalDeviceFeatures::wideLines));                 // never asked for

    CountLoggedErrors logged;   // the refusal is logged once
    DeviceFeatureSet impossible;
    impossible.RequireExtension("VK_FRG_no_such_extension");
    DeviceBuilder untouched;
    const Result<void> refused = impossible.ApplyTo(untouched, gpu);
    REQUIRE_FALSE(refused.HasValue());
    CHECK(refused.GetError().Code() == ErrorCode::FeatureUnsupported);
    CHECK(refused.GetError().Detail().find("lacks: extension VK_FRG_no_such_extension") != std::string::npos);
    CHECK_FALSE(untouched.PhysicalDeviceChosen());
    CHECK(logged.Errors() == 1u);
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("DeviceFunctions loads what the device enabled, and Require names what it did not",
         "An extension's functions are not in the loader's library: they are asked for, by name, from the device. "
         "Asked for once, kept, and a missing one said plainly before it is called through a null pointer.",
         "Load: every entry of kDeviceFunctions, vkGetDeviceProcAddr by its name, stored at its offset. Require: "
         "find the entry; NotSupported if its pointer is null, InvalidArgument if there is no such entry.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    const Instance instance = TestInstance();
    auto plain = DeviceBuilder().SetPresentRequired(false).Build(instance);
    REQUIRE(plain);
    const DeviceFunctions none = DeviceFunctions::Load(plain->Handle());
    CHECK(none.LoadedCount() == 0u);
    const Result<void> missing = none.Require("vkCmdDrawMeshTasksEXT");
    REQUIRE_FALSE(missing.HasValue());
    CHECK(missing.GetError().Code() == ErrorCode::NotSupported);
    CHECK(missing.GetError().Detail() == "vkCmdDrawMeshTasksEXT was not loaded: enable VK_EXT_mesh_shader on the device");
    const Result<void> unknown = none.Require("vkFoo");
    REQUIRE_FALSE(unknown.HasValue());
    CHECK(unknown.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(unknown.GetError().Detail() == "vkFoo is not a device extension function");
    if (!GpuHasExtension(plain->PhysicalHandle(), "VK_EXT_mesh_shader")) {
        MESSAGE("this GPU has no VK_EXT_mesh_shader: the loading half is not checked");
        return;
    }
    auto mesh = DeviceBuilder().SetPresentRequired(false).AddRequiredExtension("VK_EXT_mesh_shader").Build(instance);
    REQUIRE(mesh);
    const DeviceFunctions loaded = DeviceFunctions::Load(mesh->Handle());
    CHECK(loaded.vkCmdDrawMeshTasksEXT != nullptr);
    CHECK(loaded.vkCmdDrawMeshTasksIndirectEXT != nullptr);
    CHECK(loaded.Require("vkCmdDrawMeshTasksEXT").HasValue());
    CHECK(loaded.LoadedCount() >= 3u);
    CHECK(loaded.vkCmdSetLineStippleEnableEXT == nullptr);                            // VK_EXT_extended_dynamic_state3 not enabled
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
