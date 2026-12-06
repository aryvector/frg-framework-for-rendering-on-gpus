// Lesson 11, Steps 3, 5 and 13: where the reference allocator puts a 3-byte allocation and a real 1000-byte storage
// buffer, what it counts as used, where a device-local allocation lands after them, and the Info line for a block
// size below 1 MiB. Built against the reference engine by layout.py (maintainer only; its output is layout.out). The
// log goes to a MemorySink and is printed without its times, so the output is the same on every run.
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <cstdio>
#include <memory>
using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;

int main()
{
    auto sink = std::make_shared<MemorySink>();
    Log::AddSink(sink);
    auto instance = InstanceBuilder().SetValidation(true).Build();
    if (!instance) return 1;
    auto device = DeviceBuilder().SetPresentRequired(false).Build(*instance);
    if (!device) return 1;
    {
        auto allocator = MemoryAllocator::Create(*device);
        auto tiny = allocator->Allocate(3u, 1u, ~0u, MemoryUsage::HostVisible);
        VkBufferCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        info.size = 1000u;
        info.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
        VkBuffer buffer = VK_NULL_HANDLE;
        vkCreateBuffer(device->Handle(), &info, nullptr, &buffer);
        VkMemoryRequirements needs{};
        vkGetBufferMemoryRequirements(device->Handle(), buffer, &needs);
        std::printf("1000-byte storage buffer: size %llu, alignment %llu\n", (unsigned long long)needs.size,
                    (unsigned long long)needs.alignment);
        auto storage = allocator->Allocate(needs.size, needs.alignment, needs.memoryTypeBits, MemoryUsage::HostVisible);
        vkBindBufferMemory(device->Handle(), buffer, storage->memory, storage->offset);
        std::printf("3 bytes at offset %llu; the buffer at offset %llu\n", (unsigned long long)tiny->offset,
                    (unsigned long long)storage->offset);
        AllocatorStats s = allocator->Stats();
        std::printf("Stats: %llu block, %llu bytes used, %llu live, largest free range %llu\n", (unsigned long long)s.blockCount,
                    (unsigned long long)s.usedBytes, (unsigned long long)s.liveAllocations, (unsigned long long)s.largestFreeRange);
        auto local = allocator->Allocate(3u, 1u, ~0u, MemoryUsage::DeviceLocal);
        std::printf("device local, 3 bytes: block %u (the host-visible ones: block %u), offset %llu, mapped: %s\n",
                    local->blockIndex, tiny->blockIndex, (unsigned long long)local->offset, local->mapped ? "yes" : "no");
        vkDestroyBuffer(device->Handle(), buffer, nullptr);
        allocator->Free(*tiny); allocator->Free(*storage); allocator->Free(*local);
    }
    {
        auto small = AllocatorBuilder().SetBlockSize(512u << 10).Build(*device);   // 512 KiB blocks
        (void)small;
    }
    for (const LogRecord& r : sink->Records())
        if (r.category == "Memory" || r.level >= LogLevel::Warning)
            std::printf("log %s: %s\n", r.category.c_str(), r.message.c_str());
    return 0;
}
