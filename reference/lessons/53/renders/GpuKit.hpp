// For traces.cpp only (renders/.noship): the course's frg/tests/GpuKit.hpp without doctest, so that the subject's
// #include "GpuKit.hpp" finds a Kit outside a test program. The same members the subject uses (gpu.device, allocator,
// pool), made as MakeGpu and MakeKit make them: the validation layer on, no feature turned on, the tests' messenger
// (StopReportedCalls returns VK_TRUE: a reported call is stopped in the layer). A failure ends the program (exit 2).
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
#include <memory>
#include <optional>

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
    std::optional<CommandPool>     pool;
    explicit Kit(Gpu&& g) : gpu(std::move(g)) {}
    Kit(const Kit&) = delete;
    Kit& operator=(const Kit&) = delete;
    ~Kit() { pool.reset(); allocator.reset(); }
};

[[noreturn]] inline void Stop(const char* what, const std::string& detail)
{
    std::printf("%s: %s\n", what, detail.c_str());
    std::exit(2);
}

inline std::unique_ptr<Kit> MakeKit()
{
    InstanceBuilder ib;
    ib.SetApplicationName("lesson 53 traces").SetValidation(true);
    auto instance = ib.Build();
    if (!instance) Stop("no instance", instance.GetError().Detail());
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    auto device = builder.Build(*instance);
    if (!device) Stop("no device", device.GetError().Detail());
    StopReportedCalls stop(instance->Handle());
    auto kit = std::make_unique<Kit>(Gpu{std::move(instance).Value(), std::move(device).Value(), std::move(stop)});
    auto allocator = AllocatorBuilder().Build(kit->gpu.device);
    if (!allocator) Stop("no allocator", allocator.GetError().Detail());
    kit->allocator.emplace(std::move(allocator).Value());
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

} // namespace FRG::Test
