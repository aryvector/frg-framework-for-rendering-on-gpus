#include "Pch.hpp"   // the standard library, for this module (frg/src/Debug/Pch.hpp)
#include <Debug/LayerTools.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;

namespace FRG::Debug
{

//@@ step 8
LayerToolPlan PlanLayerTools(std::span<const LayerTool> tools)
{
    auto asked = [&](LayerTool t) { return std::find(tools.begin(), tools.end(), t) != tools.end(); };
    LayerToolPlan plan;
    if (asked(LayerTool::Synchronization)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT);
    if (asked(LayerTool::GpuAssisted)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT);
    if (asked(LayerTool::DebugPrintf)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT);
    if (asked(LayerTool::BestPractices)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT);
    return plan;
}

std::string LayerToolEnables(const LayerToolPlan& plan)
{
    std::string text;
    for (const VkValidationFeatureEnableEXT e : plan.enables)
    {
        const char* name = e == VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT ? "VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT"
                           : e == VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT              ? "VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT"
                           : e == VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT              ? "VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT"
                                                                                             : "VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT";
        text += (text.empty() ? "" : ",") + std::string(name);
    }
    return text;
}

Result<void> RequestLayerTools(const LayerToolPlan& plan)
{
    const std::string enables = LayerToolEnables(plan);
    const char* manifest = std::getenv("VK_LAYER_ENABLES");   // read by the layer in place of this framework's variable
    if (!enables.empty() && manifest != nullptr && *manifest != '\0' && enables != manifest)
        return Error(ErrorCode::NotSupported, "VK_LAYER_ENABLES is set to " + std::string(manifest) +
                                                  ", which the layer reads in place of VK_KHRONOS_VALIDATION_ENABLES: "
                                                  "the tools asked for would not run");
#ifdef _WIN32
    _putenv_s("VK_KHRONOS_VALIDATION_ENABLES", enables.c_str());          // an empty value removes it
#else
    if (enables.empty()) unsetenv("VK_KHRONOS_VALIDATION_ENABLES");       // setenv would leave it set, and empty
    else setenv("VK_KHRONOS_VALIDATION_ENABLES", enables.c_str(), 1);
#endif
    return {};
}
//@@ end

//@@ step 9
namespace
{
MessageSeverity SeverityOf(VkDebugUtilsMessageSeverityFlagBitsEXT s) noexcept
{
    if (s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) return MessageSeverity::Error;
    if (s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) return MessageSeverity::Warning;
    if (s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT) return MessageSeverity::Info;
    return MessageSeverity::Verbose;
}

VKAPI_ATTR VkBool32 VKAPI_CALL OnLayerMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                              const VkDebugUtilsMessengerCallbackDataEXT* data, void* user)
{
    LayerMessage m;
    m.severity = SeverityOf(severity);
    if (data && data->pMessageIdName) m.id = data->pMessageIdName;
    if (data && data->pMessage) m.text = data->pMessage;
    (*static_cast<LayerMessageCallback*>(user))(m);
    return VK_FALSE;   // what the specification asks of an application: the call goes on
}
} // namespace

void LayerListener::MessengerDeleter::operator()(VkDebugUtilsMessengerEXT handle) const noexcept
{
    const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(owner, "vkDestroyDebugUtilsMessengerEXT"));
    if (destroy) destroy(owner, handle, nullptr);
}

Result<LayerListener> LayerListener::Create(const Instance& instance, VkDebugUtilsMessageSeverityFlagsEXT severities,
                                            LayerMessageCallback callback)
{
    if (!callback) return Error(ErrorCode::InvalidArgument, "a listener needs a callback");
    if (severities == 0u) return Error(ErrorCode::InvalidArgument, "a listener needs at least one severity");
    // NULL for a command of an extension the instance did not enable: the specification's table for vkGetInstanceProcAddr.
    const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance.Handle(), "vkCreateDebugUtilsMessengerEXT"));
    if (!create) return Error(ErrorCode::NotSupported, "the instance has no VK_EXT_debug_utils: it was made without validation");
    LayerListener out;
    out.callback_ = std::make_unique<LayerMessageCallback>(std::move(callback));
    VkDebugUtilsMessengerCreateInfoEXT info{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    info.messageSeverity = severities;
    info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                       VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    info.pfnUserCallback = OnLayerMessage;
    info.pUserData = out.callback_.get();
    VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
    const VkResult r = create(instance.Handle(), &info, nullptr, &messenger);
    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkCreateDebugUtilsMessengerEXT", r);
    out.messenger_ = UniqueHandle<VkDebugUtilsMessengerEXT, MessengerDeleter>(messenger, MessengerDeleter{instance.Handle()});
    return out;
}

std::optional<LayerTool> ToolOf(std::string_view messageId) noexcept
{
    if (messageId.starts_with("SYNC-")) return LayerTool::Synchronization;
    if (messageId.find("BestPractices") != std::string_view::npos) return LayerTool::BestPractices;
    if (messageId.find("DEBUG-PRINTF") != std::string_view::npos) return LayerTool::DebugPrintf;
    return std::nullopt;   // a VUID: the core checks', or GPU-assisted validation's
}

std::string PrintfText(const LayerMessage& message)
{
    if (message.id != "VVL-DEBUG-PRINTF") return {};   // a shader's print, and nothing else
    const size_t header = message.text.find("DebugPrintf:\n");   // the call, then this line, then the words
    if (header == std::string::npos) return {};
    return message.text.substr(header + 13u);
}
//@@ end

} // namespace FRG::Debug
