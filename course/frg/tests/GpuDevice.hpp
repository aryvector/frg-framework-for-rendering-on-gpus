/**
 * @file    GpuDevice.hpp
 * @brief   An instance and a device, made with your Lesson 10 code - what every GPU test from Lesson 11 on starts from.
 * @details Validation is on wherever the layer is installed. The instance is declared first, so it outlives the device, as
 *          your own code must arrange too. A test that needs a feature passes a tweak: MakeGpu([](DeviceBuilder& b) {
 *          b.SetBufferDeviceAddress(true); }).
 */
#pragma once

#include "GpuSupport.hpp"
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>

#include <functional>
#include <optional>
#include <utility>
#include <vector>
#include <string>

namespace FRG::Test
{
using namespace FRG::Devices;

/// @brief  A messenger of the tests' own that stops, in the validation layer, every call the layer reports as an error,
///         so no driver is handed one (VK_TRUE from the callback: the layer skips the call; Lesson 108, cases 11 and
///         12). Tests make such calls on purpose, and a driver need not survive one: AMD's crashed the whole run at a
///         dispatch with no pipeline that was only recorded (9 November). Your engine's own messenger still hears
///         every report. Nothing without the validation layer and VK_EXT_debug_utils.
class StopReportedCalls final
{
public:
    StopReportedCalls() = default;
    explicit StopReportedCalls(VkInstance instance) : instance_{instance}
    {
        const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
        destroy_ = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));
        if (!create || !destroy_) return;
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        mi.pfnUserCallback = [](VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT,
                                const VkDebugUtilsMessengerCallbackDataEXT*, void*) -> VkBool32 { return VK_TRUE; };
        if (create(instance, &mi, nullptr, &messenger_) != VK_SUCCESS) messenger_ = VK_NULL_HANDLE;
    }
    StopReportedCalls(StopReportedCalls&& o) noexcept
        : instance_{o.instance_}, destroy_{o.destroy_}, messenger_{std::exchange(o.messenger_, VK_NULL_HANDLE)} {}
    StopReportedCalls& operator=(StopReportedCalls&& o) noexcept
    {
        if (this != &o) { Reset(); instance_ = o.instance_; destroy_ = o.destroy_; messenger_ = std::exchange(o.messenger_, VK_NULL_HANDLE); }
        return *this;
    }
    StopReportedCalls(const StopReportedCalls&) = delete;
    StopReportedCalls& operator=(const StopReportedCalls&) = delete;
    ~StopReportedCalls() { Reset(); }

private:
    void Reset() noexcept
    {
        if (messenger_ != VK_NULL_HANDLE) destroy_(instance_, messenger_, nullptr);
        messenger_ = VK_NULL_HANDLE;
    }
    VkInstance                          instance_{VK_NULL_HANDLE};
    PFN_vkDestroyDebugUtilsMessengerEXT destroy_{nullptr};
    VkDebugUtilsMessengerEXT            messenger_{VK_NULL_HANDLE};
};

/// @brief  A messenger of a test's own, for as long as it lives, keeping the names of the objects in the last error the
///         layer reported ("" for an object with none). Every report lists its objects, with their names. Layer 1.4.357
///         writes a name into the text only beside a handle the text names ("VkBuffer 0x20000000002[named-probe]");
///         a misaligned fill's text names no handle, so the name is only in the list (Lesson 15's renders/names2.out).
class ReportedNames final
{
public:
    explicit ReportedNames(VkInstance instance) : instance_{instance}
    {
        const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
        destroy_ = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));
        if (!create || !destroy_) return;
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        mi.pfnUserCallback = [](VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT,
                                const VkDebugUtilsMessengerCallbackDataEXT* d, void* user) -> VkBool32 {
            auto& names = *static_cast<std::vector<std::string>*>(user);
            names.clear();
            for (uint32_t i = 0; i < d->objectCount; ++i) names.emplace_back(d->pObjects[i].pObjectName ? d->pObjects[i].pObjectName : "");
            return VK_TRUE;   // the call stops in the layer, as StopReportedCalls does
        };
        mi.pUserData = &last_;
        if (create(instance, &mi, nullptr, &messenger_) != VK_SUCCESS) messenger_ = VK_NULL_HANDLE;
    }
    ~ReportedNames() { if (messenger_ != VK_NULL_HANDLE) destroy_(instance_, messenger_, nullptr); }
    ReportedNames(const ReportedNames&) = delete;
    ReportedNames& operator=(const ReportedNames&) = delete;
    [[nodiscard]] bool Ok() const noexcept { return messenger_ != VK_NULL_HANDLE; }
    [[nodiscard]] const std::vector<std::string>& Last() const noexcept { return last_; }

private:
    VkInstance                          instance_{VK_NULL_HANDLE};
    PFN_vkDestroyDebugUtilsMessengerEXT destroy_{nullptr};
    VkDebugUtilsMessengerEXT            messenger_{VK_NULL_HANDLE};
    std::vector<std::string>            last_;
};

struct Gpu final
{
    Instance          instance;   ///< first: destroyed last
    Device            device;
    StopReportedCalls stop;       ///< last: destroyed first, before the instance
};

/// @brief  Your instance and device, or a failed REQUIRE naming why - no later test step could mean anything without them.
///         With @p synchronizationValidation, the validation layer also checks every barrier (Lesson 26): a missing or
///         too narrow one is a SYNC-HAZARD error, which the tests count as a validation error.
inline Gpu MakeGpu(const std::function<void(DeviceBuilder&)>& tweak = {}, bool synchronizationValidation = false)
{
    static VkValidationFeatureEnableEXT kSync = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
    VkValidationFeaturesEXT features{};
    features.sType = VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT;
    features.enabledValidationFeatureCount = 1u;
    features.pEnabledValidationFeatures = &kSync;
    // Layer 1.4.357 checks a shader's reads and writes for hazards only with this setting on: its manifest
    // (VkLayer_khronos_validation.json, in the SDK's Bin folder) has it off by default.
    static const VkBool32 kOn = VK_TRUE;
    static const VkLayerSettingEXT kShaderAccesses{"VK_LAYER_KHRONOS_validation", "syncval_shader_accesses_heuristic",
                                                   VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1u, &kOn};
    VkLayerSettingsCreateInfoEXT settings{};
    settings.sType = VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT;
    settings.settingCount = 1u;
    settings.pSettings = &kShaderAccesses;
    InstanceBuilder ib;
    ib.SetApplicationName("frg GPU test").SetValidation(ValidationLayerAvailable());
    if (synchronizationValidation && ValidationLayerAvailable())
        ib.AddOptionalExtension("VK_EXT_validation_features").AddExtensionStruct(&features).AddExtensionStruct(&settings);
    auto instance = ib.Build();
    REQUIRE_MESSAGE(instance, "your instance could not be created, so this test cannot run: " << (instance ? "" : instance.GetError().Detail()));
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    if (tweak) tweak(builder);
    auto device = builder.Build(*instance);
    REQUIRE_MESSAGE(device, "your device could not be created, so this test cannot run: " << (device ? "" : device.GetError().Detail()));
    StopReportedCalls stop = instance->HasExtension(VK_EXT_DEBUG_UTILS_EXTENSION_NAME) ? StopReportedCalls(instance->Handle())
                                                                                      : StopReportedCalls();
    return Gpu{std::move(instance).Value(), std::move(device).Value(), std::move(stop)};
}

} // namespace FRG::Test
