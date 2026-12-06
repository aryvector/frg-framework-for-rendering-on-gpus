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
    if (asked(LayerTool::DebugPrintf))
    {
        if (asked(LayerTool::GpuAssisted))   // layer 1.3.275 turns printf off itself; say so, and leave it out
            plan.problems.push_back("debug printf left out: layer 1.3.275 turns it off with GPU-assisted validation "
                                    "(VUID-VkValidationFeaturesEXT-pEnabledValidationFeatures-02968, in its specification)");
        else
            plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT);
    }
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
    if (!plan.problems.empty()) return Error(ErrorCode::InvalidArgument, plan.problems.front());
    const std::string enables = LayerToolEnables(plan);
    const char* manifest = std::getenv("VK_LAYER_ENABLES");   // read by the layer in place of this framework's variable
    if (!enables.empty() && manifest != nullptr && *manifest != '\0' && enables != manifest)
        return Error(ErrorCode::NotSupported, "VK_LAYER_ENABLES is set to " + std::string(manifest) +
                                                  ", which the layer reads in place of VK_KHRONOS_VALIDATION_ENABLES: "
                                                  "the tools asked for would not run");
    _putenv_s("VK_KHRONOS_VALIDATION_ENABLES", enables.c_str());          // an empty value removes it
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
    if (message.id != "WARNING-DEBUG-PRINTF" && message.id != "VVL-DEBUG-PRINTF") return {};   // not printf's setup error
    const std::string_view all = message.text;
    const size_t header = all.find("DebugPrintf:\n");   // layer 1.4.357: the call, then this line, then the words
    if (header != std::string_view::npos) return std::string(all.substr(header + 13u));
    const size_t id = all.find("MessageID = ");   // layer 1.3.275: one line, the words after the bar that follows the ID
    if (id == std::string_view::npos) return {};
    const size_t bar = all.find("| ", id);
    if (bar == std::string_view::npos) return {};
    std::string_view text = all.substr(bar + 2u);
    const size_t call = text.find("(): ");
    if (text.starts_with("vk") && call != std::string_view::npos) text.remove_prefix(call + 4u);   // the call it came from
    while (!text.empty() && text.front() == ' ') text.remove_prefix(1u);
    return std::string(text);
}
//@@ end

} // namespace FRG::Debug
