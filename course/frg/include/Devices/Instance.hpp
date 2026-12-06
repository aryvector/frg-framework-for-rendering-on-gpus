/**
 * @file    Instance.hpp
 * @brief   The Vulkan instance: per-process API initialisation.
 * @details Owns VkInstance and, when validation is on, the debug messenger.
 *          Design discussion: lessons/05-instance.html
 */
#pragma once

#include <Core/Log.hpp>
#include <Devices/ApiVersion.hpp>
#include <Core/Result.hpp>
#include <Core/UniqueHandle.hpp>

#include <vulkan/vulkan.h>

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace FRG::Devices
{

/// @brief Severity of a message from the validation layers.
enum class MessageSeverity { Verbose, Info, Warning, Error };

/// @brief Called for each validation message. Must not throw.
using DebugCallback = std::function<void(MessageSeverity, const char* message)>;

/// @brief   The log level a validation message is written at: Verbose as Debug, Info as Info,
///          Warning as Warning, Error as Error — so an error is counted (LogValidationMessage).
[[nodiscard]] Core::LogLevel LogLevelFor(MessageSeverity severity) noexcept;

/// @brief Everything needed to create an Instance.
struct InstanceDesc final
{
    std::string applicationName{"frg application"};
    uint32_t    applicationVersion{0u};
    std::string engineName{"frg"};
    uint32_t    engineVersion{0u};

    /// Highest version we are designed against. Clamped to the loader's.
    ApiVersion  desiredApiVersion{kApiDesired};
    /// Lowest version we can work at. Creation fails below this.
    ApiVersion  minimumApiVersion{kApiFloor};

    std::vector<std::string> requiredExtensions;
    std::vector<std::string> optionalExtensions;
    std::vector<std::string> requiredLayers;
    std::vector<std::string> optionalLayers;

    bool          enableValidation{true};
    DebugCallback debugCallback;  ///< Null means LogValidationMessage(LogLevelFor(severity), message): the log.
    /// Which severities the messenger asks the layer for. Warnings and errors by default.
    VkDebugUtilsMessageSeverityFlagsEXT messageSeverities{VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                                                          VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT};
    /// VkInstanceCreateInfo::flags — raw, so bits added after this engine was written still work.
    VkInstanceCreateFlags flags{0u};
    /// Structures of your own that extend VkInstanceCreateInfo — VkValidationFeaturesEXT, say —
    /// chained into its pNext in this order. Each begins with sType and pNext, as every Vulkan
    /// structure that can extend another does. They must live until Create returns.
    std::vector<void*> extensionStructs;
};

/**
 * @brief   Owns a VkInstance for the lifetime of the object.
 * @note    Non-copyable, movable. Destroying it invalidates every object
 *          created from it, so it must outlive all of them.
 */
class Instance final
{
public:
    /**
     * @brief   Creates an instance.
     * @return  The instance, or an Error explaining what stopped it.
     *
     * @par What must hold
     * The instance's API version is the lower of the loader's and @c desiredApiVersion, without the patch: a
     * @c desiredApiVersion below @c minimumApiVersion is InvalidArgument, a loader below it LoaderTooOld. It enables
     * the required extensions and layers and the optional ones present; a required one missing is ExtensionMissing or
     * LayerMissing. The layers are planned first: an extension a layer to be enabled offers is present too
     * (EnumerateInstanceExtensions of that layer), as the validation layer's VK_EXT_validation_features is. It is made with @c desc.flags and the structures in @c desc.extensionStructs linked into its pNext
     * in order with LinkExtensionStructs (Lesson 06).
     * When validating, a VkDebugUtilsMessengerCreateInfoEXT for @c desc.messageSeverities is chained after those
     * structures (LinkExtensionStructs's tail), so that what happens inside vkCreateInstance and vkDestroyInstance is
     * reported too — a device never destroyed is reported only there, after the persistent messenger is gone. Once the
     * instance exists, that persistent messenger is made from the same create info.
     * A negative VkResult from vkCreateInstance or vkCreateDebugUtilsMessengerEXT is VulkanCallFailed, logged and
     * returned: checked by hand, because FRG_CHECK would return it from Create before Create could log it.
     *
     * @par What to log
     * On success, one Info line: "Instance created: Vulkan 1.3, 1 extension, validation on".
     * On failure, the error, once, as LogError() << LogCategory() << error << End() — then return
     * it. A missing required extension names every one missing, not just the first.
     */
    [[nodiscard]] static Core::Result<Instance> Create(const InstanceDesc& desc);

    ~Instance() = default;
    Instance(const Instance&)            = delete;
    Instance& operator=(const Instance&) = delete;
    Instance(Instance&&) noexcept        = default;
    Instance& operator=(Instance&&) noexcept = default;

    [[nodiscard]] VkInstance Handle() const noexcept;

    /// @brief The version actually negotiated, which may be below what you asked for.
    [[nodiscard]] ApiVersion NegotiatedVersion() const noexcept;

    /// @brief True when @p name was enabled at creation.
    [[nodiscard]] bool HasExtension(const std::string& name) const noexcept;

    /// @brief Physical devices this instance can see. Queries Vulkan each call.
    [[nodiscard]] std::vector<VkPhysicalDevice> EnumeratePhysicalDevices() const;

private:
    Instance() = default;

    struct InstanceDeleter final
    {
        void operator()(VkInstance handle) const noexcept;
    };
    struct MessengerDeleter final
    {
        VkInstance owner{VK_NULL_HANDLE};
        void operator()(VkDebugUtilsMessengerEXT handle) const noexcept;
    };

    /// InstanceDesc::debugCallback, if one was given: the messenger's user data points here. On the heap, so moving the
    /// Instance does not move what the messenger points at. Declared FIRST, so it is destroyed LAST: the layer can still
    /// call it while the messenger and the instance are being destroyed — declared last, it was freed before them, and a
    /// messenger never destroyed made vkDestroyInstance call a freed callback (found 28 September, by a mutation run).
    std::unique_ptr<DebugCallback> callback_;
    Core::UniqueHandle<VkInstance, InstanceDeleter> instance_;
    Core::UniqueHandle<VkDebugUtilsMessengerEXT, MessengerDeleter> messenger_;
    ApiVersion               negotiatedVersion_;
    std::vector<std::string> enabledExtensions_;
};

/**
 * @brief   Declares an instance setting by setting, then creates it. Every field of InstanceDesc has a
 *          setter; Desc() is what they built — for a test, or to create from data instead.
 * @details Build() calls Instance::Create, which logs what it did — one Info line: the negotiated
 *          version, how many extensions are enabled, whether validation is on — or, on failure,
 *          the error, once. Build itself logs nothing more: only the public call you made logs.
 */
class InstanceBuilder final
{
public:
    /// The class's log category: every member function's LogCategory() says "Instance".
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory() noexcept { return {"Instance"}; }
    /// Another category, named on the spot.
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory(std::string_view other) noexcept { return {other}; }
    InstanceBuilder& SetApplicationName(std::string name);
    InstanceBuilder& SetApplicationVersion(uint32_t major, uint32_t minor, uint32_t patch);  ///< VK_MAKE_API_VERSION(0, ...)
    InstanceBuilder& SetEngineName(std::string name);   ///< VkApplicationInfo's engine name, which drivers and tools may show; "frg" by default
    InstanceBuilder& SetEngineVersion(uint32_t major, uint32_t minor, uint32_t patch);   ///< VkApplicationInfo's engine version, packed with VK_MAKE_API_VERSION
    InstanceBuilder& SetDesiredApiVersion(ApiVersion version);   ///< the Vulkan version asked for; negotiated down to what the loader offers
    InstanceBuilder& SetMinimumApiVersion(ApiVersion version);   ///< the lowest Vulkan version accepted; below it, Create fails
    InstanceBuilder& AddRequiredExtension(std::string name);   ///< creation fails without it
    InstanceBuilder& AddOptionalExtension(std::string name);   ///< enabled if present
    InstanceBuilder& AddRequiredLayer(std::string name);   ///< a layer that must be present; missing, Create fails
    InstanceBuilder& AddOptionalLayer(std::string name);   ///< a layer enabled when present, and skipped with a log line when not
    InstanceBuilder& SetValidation(bool enabled);
    InstanceBuilder& SetMessageSeverities(VkDebugUtilsMessageSeverityFlagsEXT severities);   ///< which validation messages reach the callback; warnings and errors by default
    InstanceBuilder& SetDebugCallback(DebugCallback callback); ///< instead of the log
    InstanceBuilder& AddFlags(VkInstanceCreateFlags flags);    ///< ORed into what is there
    /**
     * @brief   A structure of yours chained into VkInstanceCreateInfo::pNext, after any added before.
     *          A null structure, the same structure twice, or a second structure of an sType Vulkan allows
     *          only once in a chain is a bug: FRG_ASSERT, and nothing is added. A few types may repeat
     *          (VkDebugUtilsMessengerCreateInfoEXT, VkLayerSettingsCreateInfoEXT): MayRepeatInChain in
     *          VkNames.hpp says which.
     */
    InstanceBuilder& AddExtensionStruct(void* structure);

    /// What the setters built: by reference from a builder you keep, by value from a temporary one —
    /// so `InstanceBuilder().SetValidation(false).Desc()` cannot leave a dangling reference.
    [[nodiscard]] const InstanceDesc& Desc() const & noexcept { return desc_; }
    [[nodiscard]] InstanceDesc Desc() && { return std::move(desc_); }
    /// Instance::Create(Desc()).
    [[nodiscard]] Core::Result<Instance> Build() const;

private:
    InstanceDesc desc_;
};

} // namespace FRG::Devices