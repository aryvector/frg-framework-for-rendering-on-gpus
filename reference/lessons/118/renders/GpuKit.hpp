// For traces.cpp only (renders/.noship; Lesson 113's, with ownBlocks added): the course's frg/tests/GpuKit.hpp without
// doctest, so that a trace can make a Kit outside a test program. The same members (gpu.device, allocator, ownBlocks,
// pool), made as MakeGpu and MakeKit make them: the validation layer on, no feature turned on, the tests' messenger
// (StopReportedCalls returns VK_TRUE: a reported call is stopped in the layer), and with MakeKit's third argument the
// layer's synchronization checks with syncval_shader_accesses_heuristic on (GpuDevice.hpp's MakeGpu). Run records,
// submits and waits as GpuKit.hpp's does. A failure ends the program (exit 2).
#pragma once

#include <Commands/Command.hpp>
#include <Core/Log.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Buffer.hpp>
#include <vulkan/vulkan.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace FRG::Test
{
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;

// frg/tests/GpuDevice.hpp's StopReportedCalls: a messenger for validation errors that returns VK_TRUE.
class StopReportedCalls final
{
public:
    StopReportedCalls() = default;
    explicit StopReportedCalls(VkInstance instance) : instance_(instance)
    {
        auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
        destroy_ = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));
        if (!create || !destroy_) return;
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        mi.pfnUserCallback = [](VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT,
                                const VkDebugUtilsMessengerCallbackDataEXT*, void*) -> VkBool32 { return VK_TRUE; };
        create(instance, &mi, nullptr, &messenger_);
    }
    StopReportedCalls(StopReportedCalls&& o) noexcept : instance_(o.instance_), destroy_(o.destroy_), messenger_(o.messenger_)
    {
        o.messenger_ = VK_NULL_HANDLE;
    }
    StopReportedCalls(const StopReportedCalls&) = delete;
    StopReportedCalls& operator=(const StopReportedCalls&) = delete;
    ~StopReportedCalls()
    {
        if (messenger_ != VK_NULL_HANDLE) destroy_(instance_, messenger_, nullptr);
    }

private:
    VkInstance instance_{VK_NULL_HANDLE};
    PFN_vkDestroyDebugUtilsMessengerEXT destroy_{nullptr};
    VkDebugUtilsMessengerEXT messenger_{VK_NULL_HANDLE};
};

struct Gpu final
{
    Instance          instance;
    Device            device;
    StopReportedCalls stop;
};

struct Kit final
{
    Gpu                            gpu;
    std::optional<MemoryAllocator> allocator;
    std::optional<MemoryAllocator> ownBlocks;   // one block per buffer: build input, as GpuKit.hpp's
    std::optional<CommandPool>     pool;
    explicit Kit(Gpu&& g) : gpu(std::move(g)) {}
    Kit(const Kit&) = delete;
    Kit& operator=(const Kit&) = delete;
    ~Kit() { pool.reset(); ownBlocks.reset(); allocator.reset(); }
};

[[noreturn]] inline void Stop(const char* what, const std::string& detail)
{
    std::printf("%s: %s\n", what, detail.c_str());
    std::exit(2);
}

// frg/tests/GpuSupport.hpp's, without its advice line.
inline bool ValidationLayerAvailable()
{
    uint32_t count = 0u;
    if (vkEnumerateInstanceLayerProperties(&count, nullptr) != VK_SUCCESS) return false;
    std::vector<VkLayerProperties> layers(count);
    vkEnumerateInstanceLayerProperties(&count, layers.data());
    for (const VkLayerProperties& l : layers)
        if (std::strcmp(l.layerName, "VK_LAYER_KHRONOS_validation") == 0) return true;
    return false;
}

inline std::unique_ptr<Kit> MakeKit(const std::function<void(DeviceBuilder&)>& tweak = {}, bool deviceAddresses = false,
                                    bool synchronizationValidation = false)
{
    static VkValidationFeatureEnableEXT kSync = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
    VkValidationFeaturesEXT features{};
    features.sType = VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT;
    features.enabledValidationFeatureCount = 1u;
    features.pEnabledValidationFeatures = &kSync;
    static const VkBool32 kOn = VK_TRUE;
    static const VkLayerSettingEXT kShaderAccesses{"VK_LAYER_KHRONOS_validation", "syncval_shader_accesses_heuristic",
                                                   VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1u, &kOn};
    VkLayerSettingsCreateInfoEXT settings{};
    settings.sType = VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT;
    settings.settingCount = 1u;
    settings.pSettings = &kShaderAccesses;
    InstanceBuilder ib;
    ib.SetApplicationName("lesson 118 traces").SetValidation(true);
    if (synchronizationValidation)
        ib.AddOptionalExtension("VK_EXT_validation_features").AddExtensionStruct(&features).AddExtensionStruct(&settings);
    auto instance = ib.Build();
    if (!instance) Stop("no instance", instance.GetError().Detail());
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    if (tweak) tweak(builder);
    auto device = builder.Build(*instance);
    if (!device) Stop("no device", device.GetError().Detail());
    StopReportedCalls stop(instance->Handle());
    auto kit = std::make_unique<Kit>(Gpu{std::move(instance).Value(), std::move(device).Value(), std::move(stop)});
    auto allocator = AllocatorBuilder().SetDeviceAddresses(deviceAddresses).Build(kit->gpu.device);
    if (!allocator) Stop("no allocator", allocator.GetError().Detail());
    kit->allocator.emplace(std::move(allocator).Value());
    auto own = AllocatorBuilder().SetDeviceAddresses(deviceAddresses).SetBlockSize(1u).Build(kit->gpu.device);
    if (!own) Stop("no allocator", own.GetError().Detail());
    kit->ownBlocks.emplace(std::move(own).Value());
    CommandPoolDesc desc;
    desc.queueFamily = kit->gpu.device.GraphicsQueue().FamilyIndex();
    auto pool = CommandPool::Create(kit->gpu.device, desc);
    if (!pool) Stop("no command pool", pool.GetError().Detail());
    kit->pool.emplace(std::move(pool).Value());
    return kit;
}

inline Buffer MakeBuffer(Kit& kit, VkDeviceSize size, VkBufferUsageFlags usage, MemoryUsage memory)
{
    auto b = BufferBuilder().SetSize(size).AddUsage(usage).SetMemory(memory).Build(kit.gpu.device, *kit.allocator);
    if (!b) Stop("no buffer", b.GetError().Detail());
    return std::move(b).Value();
}

inline void Run(Kit& kit, const std::function<void(VkCommandBuffer)>& record)
{
    auto ran = ImmediateSubmit(kit.gpu.device, *kit.pool, record);
    if (!ran) Stop("the commands did not run", ran.GetError().Detail());
}

// frg/tests/GpuSupport.hpp's, as it is there.
struct ValidationWatch final
{
    uint64_t start = ::FRG::Core::ValidationErrorsOnThisThread();
    [[nodiscard]] uint64_t New() const noexcept { return ::FRG::Core::ValidationErrorsOnThisThread() - start; }
};

} // namespace FRG::Test
