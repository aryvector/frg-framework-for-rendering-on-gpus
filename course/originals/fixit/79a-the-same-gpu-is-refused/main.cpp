// fixit 79a - "One buffer, two devices." Run it, read what it reports, and fix Message.hpp; leave main.cpp as it is.
// main.cpp makes two devices with VK_KHR_external_memory_win32 (on Linux, VK_KHR_external_memory_fd). The first makes a
// storage buffer of 1000 bytes for OPAQUE_WIN32 (OPAQUE_FD) memory, allocates it with your AllocateExportable, has its
// GPU write 1 to 250 into it, and exports it with your ExportMemoryWin32 (ExportMemoryFd). A Message carries the export
// to the second, which imports it with your ImportMemoryWin32 (ImportMemoryFd), binds it to a buffer of 1000 bytes of
// its own, and has its GPU copy it into memory the CPU can read.
// It passes when the second reads 1 to 250 and the validation layer said nothing.
#include "Message.hpp"

#include <Devices/Device.hpp>
#include <GpuMemory/ExternalMemory.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>   // CloseHandle
#else
#include <unistd.h>    // close
#endif

#include <cstdio>
#include <functional>
#include <string>

namespace
{
const VkDeviceSize kBufferBytes = 1000u;
#ifdef _WIN32
const VkExternalMemoryHandleTypeFlagBits kShared = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
const char* const kExtension = "VK_KHR_external_memory_win32";
#else
const VkExternalMemoryHandleTypeFlagBits kShared = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;
const char* const kExtension = "VK_KHR_external_memory_fd";
#endif

VkBuffer MakeBuffer(const FRG::Devices::Device& device, VkBufferUsageFlags usage, bool shared)
{
    VkExternalMemoryBufferCreateInfo x{VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_BUFFER_CREATE_INFO};
    x.handleTypes = kShared;
    VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.pNext = shared ? &x : nullptr;
    bi.size = kBufferBytes;
    bi.usage = usage;
    VkBuffer b = VK_NULL_HANDLE;
    vkCreateBuffer(device.Handle(), &bi, nullptr, &b);
    return b;
}

// Records body, submits it on the device's queue, and waits until the GPU has done it.
void Run(const FRG::Devices::Device& device, const std::function<void(VkCommandBuffer)>& body)
{
    VkCommandPoolCreateInfo pi{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    pi.queueFamilyIndex = device.GraphicsQueue().FamilyIndex();
    VkCommandPool pool = VK_NULL_HANDLE;
    vkCreateCommandPool(device.Handle(), &pi, nullptr, &pool);
    VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    ai.commandPool = pool;
    ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = 1u;
    VkCommandBuffer cb = VK_NULL_HANDLE;
    vkAllocateCommandBuffers(device.Handle(), &ai, &cb);
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &bi);
    body(cb);
    vkEndCommandBuffer(cb);
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1u;
    si.pCommandBuffers = &cb;
    vkQueueSubmit(device.GraphicsQueue().Handle(), 1u, &si, VK_NULL_HANDLE);
    vkQueueWaitIdle(device.GraphicsQueue().Handle());
    vkDestroyCommandPool(device.Handle(), pool, nullptr);
}

// A barrier that hands the whole buffer from queue family `from` to `to` (VK_QUEUE_FAMILY_EXTERNAL: the other device).
void Hand(VkCommandBuffer cb, VkBuffer buffer, uint32_t from, uint32_t to, VkPipelineStageFlags2 srcStage,
          VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess)
{
    VkBufferMemoryBarrier2 b{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2};
    b.srcStageMask = srcStage;
    b.srcAccessMask = srcAccess;
    b.dstStageMask = dstStage;
    b.dstAccessMask = dstAccess;
    b.srcQueueFamilyIndex = from;
    b.dstQueueFamilyIndex = to;
    b.buffer = buffer;
    b.size = VK_WHOLE_SIZE;
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    d.bufferMemoryBarrierCount = 1u;
    d.pBufferMemoryBarriers = &b;
    vkCmdPipelineBarrier2(cb, &d);
}
} // namespace

int main()
{
    FRG::Core::Log::SetLevel(FRG::Core::LogLevel::Warning);   // the engine's progress lines left out; its errors stay
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit79a").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); return 2; }
    auto build = [&]() {
        return FRG::Devices::DeviceBuilder().SetPresentRequired(false).AddRequiredExtension(kExtension).Build(*instance);
    };
    auto a = build();
    auto b = build();
    if (!a || !b) { std::printf("no devices with %s: this GPU cannot run the fixit\n", kExtension); return 2; }
    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
    const VkPipelineStageFlags2 copy = VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT;

    const VkBuffer from = MakeBuffer(*a, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, true);
    auto memory = FRG::GpuMemory::AllocateExportable(*a, from, 0u, false, kShared);
    if (!memory) { std::printf("AllocateExportable: %s\n", memory.GetError().Detail().c_str()); return 1; }
    vkBindBufferMemory(a->Handle(), from, memory->memory, 0u);
    uint32_t words[250];
    for (uint32_t i = 0; i < 250u; ++i) words[i] = i + 1u;
    Run(*a, [&](VkCommandBuffer cb) {   // the first GPU writes 1 to 250, then lets the buffer go to the other device
        vkCmdUpdateBuffer(cb, from, 0u, kBufferBytes, words);
        Hand(cb, from, a->GraphicsQueue().FamilyIndex(), VK_QUEUE_FAMILY_EXTERNAL, copy, VK_ACCESS_2_TRANSFER_WRITE_BIT,
             VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE);
    });
#ifdef _WIN32
    auto exported = FRG::GpuMemory::ExportMemoryWin32(*a, *memory);
#else
    auto exported = FRG::GpuMemory::ExportMemoryFd(*a, *memory);
#endif
    if (!exported) { std::printf("the export: %s\n", exported.GetError().Detail().c_str()); return 1; }
    std::printf("exported: the buffer %llu bytes, its memory %llu bytes of type %u\n", (unsigned long long)kBufferBytes,
                (unsigned long long)memory->allocationSize, memory->memoryTypeIndex);

    const Message message = MakeMessage(*exported);
    FRG::GpuMemory::ExportedMemory received = ReadMessage(message);
    std::printf("the message: %llu bytes of type %u\n", (unsigned long long)message.bytes, message.memoryType);
    std::fflush(stdout);   // before the layer's messages, which are not buffered
    const VkBuffer to = MakeBuffer(*b, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
#ifdef _WIN32
    auto imported = FRG::GpuMemory::ImportMemoryWin32(*b, received, kShared);
    CloseHandle(static_cast<HANDLE>(exported->win32Handle));   // the handle is this program's either way
#else
    auto imported = FRG::GpuMemory::ImportMemoryFd(*b, received, kShared);
    if (received.fd >= 0) close(received.fd);   // still this program's: the import was refused
#endif
    if (!imported)
    {
        std::printf("the import: %s\nFAIL: the import was refused\n", imported.GetError().Detail().c_str());
        vkDestroyBuffer(b->Handle(), to, nullptr);
        vkDestroyBuffer(a->Handle(), from, nullptr);
        vkFreeMemory(a->Handle(), memory->memory, nullptr);
        return 1;
    }
    vkBindBufferMemory(b->Handle(), to, *imported, 0u);

    // The second GPU copies the bytes into a buffer the CPU can map: this GPU's shared memory is not such memory.
    const VkBuffer seen = MakeBuffer(*b, VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
    VkMemoryRequirements r;
    vkGetBufferMemoryRequirements(b->Handle(), seen, &r);
    auto type = b->FindMemoryType(r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    if (!type) { std::printf("no memory the CPU can read: %s\n", type.GetError().Detail().c_str()); return 2; }
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = r.size;
    ai.memoryTypeIndex = *type;
    VkDeviceMemory seenMemory = VK_NULL_HANDLE;
    vkAllocateMemory(b->Handle(), &ai, nullptr, &seenMemory);
    vkBindBufferMemory(b->Handle(), seen, seenMemory, 0u);
    Run(*b, [&](VkCommandBuffer cb) {
        Hand(cb, to, VK_QUEUE_FAMILY_EXTERNAL, b->GraphicsQueue().FamilyIndex(), VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
             copy, VK_ACCESS_2_TRANSFER_READ_BIT);
        const VkBufferCopy all{0u, 0u, kBufferBytes};
        vkCmdCopyBuffer(cb, to, seen, 1u, &all);
        VkMemoryBarrier2 host{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        host.srcStageMask = copy;
        host.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        host.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
        host.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
        VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        d.memoryBarrierCount = 1u;
        d.pMemoryBarriers = &host;
        vkCmdPipelineBarrier2(cb, &d);
    });
    void* pb = nullptr;
    vkMapMemory(b->Handle(), seenMemory, 0u, VK_WHOLE_SIZE, 0u, &pb);
    uint32_t wrong = 0u;
    for (uint32_t i = 0; i < 250u; ++i) wrong += static_cast<const uint32_t*>(pb)[i] == i + 1u ? 0u : 1u;
    vkUnmapMemory(b->Handle(), seenMemory);
    std::printf("the second device read %u of 250 words right\n", 250u - wrong);
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;
    vkDestroyBuffer(b->Handle(), seen, nullptr);
    vkFreeMemory(b->Handle(), seenMemory, nullptr);
    vkDestroyBuffer(b->Handle(), to, nullptr);
    vkFreeMemory(b->Handle(), *imported, nullptr);
    vkDestroyBuffer(a->Handle(), from, nullptr);
    vkFreeMemory(a->Handle(), memory->memory, nullptr);
    if (wrong == 0u && errors == 0u) { std::printf("PASS\n"); return 0; }
    std::string why;
    if (wrong) why += std::to_string(wrong) + " of 250 words wrong";
    if (errors) why += std::string(why.empty() ? "" : "; ") + "the validation layer reported errors";
    std::printf("FAIL: %s\n", why.c_str());
    return 1;
}
