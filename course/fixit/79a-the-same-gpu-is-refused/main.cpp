// fixit 79a - "One buffer, two devices." Run it, read what it reports, and fix Message.hpp; leave main.cpp as it is.
// main.cpp makes two devices with VK_KHR_external_memory_fd. The first makes a storage buffer of 1000 bytes for
// OPAQUE_FD memory, allocates it with your AllocateExportable, writes 1 to 250 into it and exports it with your
// ExportMemoryFd. A Message carries the export to the second, which imports it with your ImportMemoryFd, binds it to a
// buffer of 1000 bytes of its own, and reads it. It passes when the second reads 1 to 250 and the validation layer said
// nothing.
#include "Message.hpp"

#include <Devices/Device.hpp>
#include <GpuMemory/ExternalMemory.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>

#include <cstdio>
#include <string>

#if !defined(_WIN32)
#include <unistd.h>
#endif

namespace
{
const VkDeviceSize kBufferBytes = 1000u;

VkBuffer MakeShared(const FRG::Devices::Device& device)
{
    VkExternalMemoryBufferCreateInfo x{VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_BUFFER_CREATE_INFO};
    x.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;
    VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.pNext = &x;
    bi.size = kBufferBytes;
    bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    VkBuffer b = VK_NULL_HANDLE;
    vkCreateBuffer(device.Handle(), &bi, nullptr, &b);
    return b;
}
} // namespace

int main()
{
    FRG::Core::Log::SetLevel(FRG::Core::LogLevel::Warning);   // the engine's progress lines left out; its errors stay
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit79a").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); return 2; }
    auto build = [&]() {
        return FRG::Devices::DeviceBuilder().SetPresentRequired(false).AddRequiredExtension(VK_KHR_EXTERNAL_MEMORY_FD_EXTENSION_NAME).Build(*instance);
    };
    auto a = build();
    auto b = build();
    if (!a || !b) { std::printf("no devices with VK_KHR_external_memory_fd: this GPU cannot run the fixit\n"); return 2; }
    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();

    const VkBuffer from = MakeShared(*a);
    auto memory = FRG::GpuMemory::AllocateExportable(*a, from, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, false);
    if (!memory) { std::printf("AllocateExportable: %s\n", memory.GetError().Detail().c_str()); return 1; }
    vkBindBufferMemory(a->Handle(), from, memory->memory, 0u);
    void* pa = nullptr;
    vkMapMemory(a->Handle(), memory->memory, 0u, VK_WHOLE_SIZE, 0u, &pa);
    for (uint32_t i = 0; i < 250u; ++i) static_cast<uint32_t*>(pa)[i] = i + 1u;
    vkUnmapMemory(a->Handle(), memory->memory);
    auto exported = FRG::GpuMemory::ExportMemoryFd(*a, *memory);
    if (!exported) { std::printf("ExportMemoryFd: %s\n", exported.GetError().Detail().c_str()); return 1; }
    std::printf("exported: the buffer %llu bytes, its memory %llu bytes of type %u\n", (unsigned long long)kBufferBytes,
                (unsigned long long)memory->allocationSize, memory->memoryTypeIndex);

    const Message message = MakeMessage(*exported);
    FRG::GpuMemory::ExportedMemory received = ReadMessage(message);
    std::printf("the message: %llu bytes of type %u\n", (unsigned long long)message.bytes, message.memoryType);
    std::fflush(stdout);   // before the layer's messages, which are not buffered
    const VkBuffer to = MakeShared(*b);
    auto imported = FRG::GpuMemory::ImportMemoryFd(*b, received, VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT);
    if (!imported)
    {
        std::printf("ImportMemoryFd: %s\nFAIL: the import was refused\n", imported.GetError().Detail().c_str());
#if !defined(_WIN32)
        close(received.fd);   // refused: the descriptor is still this program's
#endif
        vkDestroyBuffer(b->Handle(), to, nullptr);
        vkDestroyBuffer(a->Handle(), from, nullptr);
        vkFreeMemory(a->Handle(), memory->memory, nullptr);
        return 1;
    }
    vkBindBufferMemory(b->Handle(), to, *imported, 0u);
    void* pb = nullptr;
    vkMapMemory(b->Handle(), *imported, 0u, VK_WHOLE_SIZE, 0u, &pb);
    uint32_t wrong = 0u;
    for (uint32_t i = 0; i < 250u; ++i) wrong += static_cast<const uint32_t*>(pb)[i] == i + 1u ? 0u : 1u;
    vkUnmapMemory(b->Handle(), *imported);
    std::printf("the second device read %u of 250 words right\n", 250u - wrong);
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;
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
