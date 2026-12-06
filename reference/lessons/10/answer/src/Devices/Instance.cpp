#include "Pch.hpp"   // the standard library, for this module (frg/src/Devices/Pch.hpp)
#include <Devices/Instance.hpp>
#include <Devices/Extensions.hpp>
#include <Devices/FeatureChain.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;

namespace FRG::Devices
{
//@@ step 24
FRG_LOG_CATEGORY_FILE(Instance)

namespace
{
MessageSeverity ToSeverity(VkDebugUtilsMessageSeverityFlagBitsEXT severity) noexcept
{
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) return MessageSeverity::Error;
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) return MessageSeverity::Warning;
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT) return MessageSeverity::Info;
    return MessageSeverity::Verbose;
}

// What the validation layer calls, on the thread that made the Vulkan call it is reporting on. @p user is the
// messenger's pUserData: the Instance's heap copy of your callback, or null for the log.
VKAPI_ATTR VkBool32 VKAPI_CALL MessengerCallback(VkDebugUtilsMessageSeverityFlagBitsEXT severity,
                                                 VkDebugUtilsMessageTypeFlagsEXT /*types*/,
                                                 const VkDebugUtilsMessengerCallbackDataEXT* data, void* user)
{
    const char* message = data && data->pMessage ? data->pMessage : "";
    if (user)
        (*static_cast<DebugCallback*>(user))(ToSeverity(severity), message);
    else
        LogValidationMessage(LogLevelFor(ToSeverity(severity)), message);   // logged, and an error counted
    return VK_FALSE;   // never ask Vulkan to abort the call: a layer message is a report, not a veto
}
} // namespace

void Instance::InstanceDeleter::operator()(VkInstance handle) const noexcept
{
    if (handle)
        vkDestroyInstance(handle, nullptr);
}

void Instance::MessengerDeleter::operator()(VkDebugUtilsMessengerEXT handle) const noexcept
{
    if (!handle || !owner)
        return;
    // An extension's function: the loader hands it out by name, for this instance.
    const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(owner, "vkDestroyDebugUtilsMessengerEXT"));
    if (destroy)
        destroy(owner, handle, nullptr);
}
//@@ end

//@@ step 25
namespace
{
std::string VersionText(ApiVersion version)
{
    return std::to_string(version.Major()) + "." + std::to_string(version.Minor());
}

std::string Joined(const std::vector<std::string>& names)
{
    std::string all;
    for (const std::string& name : names)
        all += (all.empty() ? "" : ", ") + name;
    return all;
}

bool Has(const std::vector<std::string>& names, const char* name)
{
    return std::find(names.begin(), names.end(), name) != names.end();
}
} // namespace

Result<Instance> Instance::Create(const InstanceDesc& desc)
{
    const auto fail = [](Error error) {
        LogError() << LogCategory() << error << End();          // logged once, here, then returned
        return error;
    };

    // 1 and 2: the loader's version, and the lower of it and what was asked for, refused below the minimum.
    uint32_t loaderPacked = VK_API_VERSION_1_0;                 // a 1.0 loader has no vkEnumerateInstanceVersion
    if (const auto enumerate = reinterpret_cast<PFN_vkEnumerateInstanceVersion>(
            vkGetInstanceProcAddr(nullptr, "vkEnumerateInstanceVersion")))
        enumerate(&loaderPacked);
    const ApiVersion loader = ApiVersion::FromPacked(loaderPacked).WithoutPatch();
    const ApiVersion desired = desc.desiredApiVersion.WithoutPatch();
    const ApiVersion negotiated = desired < loader ? desired : loader;
    if (desired < desc.minimumApiVersion.WithoutPatch())        // your own two versions disagree: not the loader's fault
        return fail(Error(ErrorCode::InvalidArgument, "the desired Vulkan " + VersionText(desired) + " is below the minimum " +
                                                          VersionText(desc.minimumApiVersion)));
    if (negotiated < desc.minimumApiVersion.WithoutPatch())     // so the loader is below the minimum
        return fail(Error(ErrorCode::LoaderTooOld, "the loader offers Vulkan " + VersionText(loader) + "; at least " +
                                                       VersionText(desc.minimumApiVersion) + " is required"));

    // 3: plan the extensions and layers. Validation adds two optional names: a machine without the SDK still runs.
    std::vector<std::string> optionalExtensions = desc.optionalExtensions;
    std::vector<std::string> optionalLayers = desc.optionalLayers;
    if (desc.enableValidation)
    {
        optionalLayers.push_back("VK_LAYER_KHRONOS_validation");
        optionalExtensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    }
    // The layers first: a layer that will be enabled offers extensions of its own (the validation layer's
    // VK_EXT_validation_features), and those count as present too.
    const ExtensionPlan layers = PlanLayers(EnumerateInstanceLayers(), desc.requiredLayers, optionalLayers);
    std::vector<std::string> offered = EnumerateInstanceExtensions();
    for (const std::string& layer : layers.enable)
        for (std::string& name : EnumerateInstanceExtensions(layer.c_str())) offered.push_back(std::move(name));
    const ExtensionPlan extensions = PlanExtensions(offered, desc.requiredExtensions, optionalExtensions);
    // A missing layer first: its own extensions are missing too, and the layer is what to name.
    if (!layers.missingRequired.empty())
        return fail(Error(ErrorCode::LayerMissing, "required layers missing: " + Joined(layers.missingRequired)));
    if (!extensions.missingRequired.empty())
        return fail(Error(ErrorCode::ExtensionMissing,
                          "required instance extensions missing: " + Joined(extensions.missingRequired)));

    // 4: the create info. The name arrays point into the plans' strings, which live until this function returns.
    std::vector<const char*> extensionNames, layerNames;
    for (const std::string& name : extensions.enable) extensionNames.push_back(name.c_str());
    for (const std::string& name : layers.enable) layerNames.push_back(name.c_str());

    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = desc.applicationName.c_str();
    app.applicationVersion = desc.applicationVersion;
    app.pEngineName = desc.engineName.c_str();
    app.engineVersion = desc.engineVersion;
    app.apiVersion = negotiated.Packed();

    VkInstanceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    info.flags = desc.flags;
    info.pApplicationInfo = &app;
    info.enabledExtensionCount = static_cast<uint32_t>(extensionNames.size());
    info.ppEnabledExtensionNames = extensionNames.data();
    info.enabledLayerCount = static_cast<uint32_t>(layerNames.size());
    info.ppEnabledLayerNames = layerNames.data();

    // 4, continued: a messenger's create info, chained into this call so that what happens inside vkCreateInstance
    // and vkDestroyInstance is heard too; 6, below, makes the lasting messenger from the same structure.
    Instance out;
    const bool validating = desc.enableValidation && Has(extensions.enable, VK_EXT_DEBUG_UTILS_EXTENSION_NAME) &&
                            Has(layers.enable, "VK_LAYER_KHRONOS_validation");
    if (validating && desc.debugCallback)
        out.callback_ = std::make_unique<DebugCallback>(desc.debugCallback);   // on the heap: it must never move
    VkDebugUtilsMessengerCreateInfoEXT messengerInfo{};
    messengerInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    messengerInfo.messageSeverity = desc.messageSeverities;
    messengerInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                                VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    messengerInfo.pfnUserCallback = MessengerCallback;
    messengerInfo.pUserData = out.callback_.get();              // null: the callback logs
    // Your structures in order, then the messenger's as the tail (Lesson 06, Step 14).
    info.pNext = LinkExtensionStructs(desc.extensionStructs, validating ? static_cast<void*>(&messengerInfo) : nullptr);

    // 5: the call, and what the instance has.
    VkInstance handle = VK_NULL_HANDLE;
    if (const VkResult result = vkCreateInstance(&info, nullptr, &handle); result < 0)
        return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateInstance", result));
    out.instance_.Reset(handle);
    out.negotiatedVersion_ = negotiated;
    out.enabledExtensions_ = extensions.enable;

    // 6: the lasting messenger, from the same create info, no longer chained to anything.
    if (validating)
    {
        messengerInfo.pNext = nullptr;
        const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(handle, "vkCreateDebugUtilsMessengerEXT"));
        if (!create)
            return fail(Error(ErrorCode::VulkanCallFailed, "vkGetInstanceProcAddr(vkCreateDebugUtilsMessengerEXT)"));
        VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
        if (const VkResult result = create(handle, &messengerInfo, nullptr, &messenger); result < 0)
            return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateDebugUtilsMessengerEXT", result));
        out.messenger_ = UniqueHandle<VkDebugUtilsMessengerEXT, MessengerDeleter>(messenger, MessengerDeleter{handle});
    }

    // 7: one Info line.
    LogInfo() << LogCategory() << "Instance created: Vulkan " << VersionText(negotiated) << ", "
              << static_cast<uint64_t>(extensions.enable.size())
              << (extensions.enable.size() == 1 ? " extension" : " extensions") << ", validation "
              << (validating ? "on" : "off") << End();
    return out;
}

Result<Instance> InstanceBuilder::Build() const
{
    return Instance::Create(desc_);
}
//@@ end

//@@ step 26
VkInstance Instance::Handle() const noexcept
{
    return instance_.Get();
}

ApiVersion Instance::NegotiatedVersion() const noexcept
{
    return negotiatedVersion_;
}

bool Instance::HasExtension(const std::string& name) const noexcept
{
    return std::find(enabledExtensions_.begin(), enabledExtensions_.end(), name) != enabledExtensions_.end();
}

std::vector<VkPhysicalDevice> Instance::EnumeratePhysicalDevices() const
{
    uint32_t count = 0;
    if (vkEnumeratePhysicalDevices(instance_.Get(), &count, nullptr) != VK_SUCCESS)
        return {};
    std::vector<VkPhysicalDevice> devices(count);
    if (vkEnumeratePhysicalDevices(instance_.Get(), &count, devices.data()) < 0)
        return {};
    devices.resize(count);                                      // the second call says how many it really wrote
    return devices;
}
//@@ end
} // namespace FRG::Devices
