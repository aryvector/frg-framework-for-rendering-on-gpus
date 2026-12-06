// Lesson 15's other measurements, raw Vulkan and no validation layer, on the course's machine:
//   1. the memory types (Step 1: one type, every property at once);
//   2. vkGetBufferMemoryRequirements' size against the buffer's own, for every size 1 to 1024, with each usage the
//      lesson's tests use (Step 14: "the two are always equal");
//   3. vkGetBufferDeviceAddress asked, invalidly, about a buffer made without SHADER_DEVICE_ADDRESS usage (Step 18);
//   4. fixit 15a's address MappedData() + offset at offset 2^64 - 4, the same expression, compiled as FixIt.bat compiles
//      (cl /std:c++20 /EHsc /Zi /W3, no optimisation): where it lands, relative to the buffer's start.
#include <vulkan/vulkan.h>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <vector>

int main()
{
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    VkInstance instance;
    if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) { std::printf("no instance\n"); return 1; }
    uint32_t n = 1;
    VkPhysicalDevice pd;
    vkEnumeratePhysicalDevices(instance, &n, &pd);

    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(pd, &mp);
    std::printf("1. memory types: %u\n", mp.memoryTypeCount);
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
        std::printf("   type %u: flags 0x%x (device local %d, host visible %d, coherent %d, cached %d)\n", i,
                    mp.memoryTypes[i].propertyFlags,
                    !!(mp.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT),
                    !!(mp.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT),
                    !!(mp.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT),
                    !!(mp.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_CACHED_BIT));

    VkPhysicalDeviceVulkan12Features f12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
    f12.bufferDeviceAddress = VK_TRUE;
    float priority = 1.0f;
    VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    q.queueCount = 1;
    q.pQueuePriorities = &priority;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    dci.pNext = &f12;
    dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &q;
    VkDevice device;
    if (vkCreateDevice(pd, &dci, nullptr, &device) != VK_SUCCESS) { std::printf("no device\n"); return 1; }

    struct Usage { VkBufferUsageFlags bits; const char* name; };
    const Usage usages[] = {
        {VK_BUFFER_USAGE_TRANSFER_SRC_BIT, "TRANSFER_SRC"},
        {VK_BUFFER_USAGE_TRANSFER_DST_BIT, "TRANSFER_DST"},
        {VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, "TRANSFER_SRC | TRANSFER_DST"},
        {VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "STORAGE_BUFFER"},
        {VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, "STORAGE_BUFFER | SHADER_DEVICE_ADDRESS"},
        {VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "VERTEX_BUFFER"},
    };
    std::printf("2. requirements.size against the buffer's size, sizes 1 to 1024:\n");
    for (const Usage& u : usages)
    {
        int equal = 0, larger = 0;
        for (VkDeviceSize size = 1; size <= 1024; ++size)
        {
            VkBufferCreateInfo bci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
            bci.size = size;
            bci.usage = u.bits;
            VkBuffer b;
            vkCreateBuffer(device, &bci, nullptr, &b);
            VkMemoryRequirements req;
            vkGetBufferMemoryRequirements(device, b, &req);
            (req.size == size ? equal : larger) += 1;
            vkDestroyBuffer(device, b, nullptr);
        }
        std::printf("   %-40s equal %4d, different %d\n", u.name, equal, larger);
    }

    std::printf("3. vkGetBufferDeviceAddress, memory allocated with the device-address flag:\n");
    for (const Usage& u : {usages[4], usages[3]})
    {
        VkBufferCreateInfo bci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bci.size = 256;
        bci.usage = u.bits;
        VkBuffer b;
        vkCreateBuffer(device, &bci, nullptr, &b);
        VkMemoryRequirements req;
        vkGetBufferMemoryRequirements(device, b, &req);
        VkMemoryAllocateFlagsInfo flags{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO};
        flags.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.pNext = &flags;
        ai.allocationSize = req.size;
        VkDeviceMemory memory;
        vkAllocateMemory(device, &ai, nullptr, &memory);
        vkBindBufferMemory(device, b, memory, 0);
        VkBufferDeviceAddressInfo info{VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};
        info.buffer = b;
        const VkDeviceAddress address = vkGetBufferDeviceAddress(device, &info);
        std::printf("   %-40s %s\n", u.name, address == 0 ? "0" : "a number other than 0");
        vkDestroyBuffer(device, b, nullptr);
        vkFreeMemory(device, memory, nullptr);
    }
    vkDestroyDevice(device, nullptr);
    vkDestroyInstance(instance, nullptr);

    std::vector<std::byte> block(512);
    void* mapped = block.data() + 256;                  // a buffer's mapping, with other memory before it
    const VkDeviceSize offset = UINT64_MAX - 3u;        // 2^64 - 4, fixit 15a's third case
    std::byte* address = static_cast<std::byte*>(mapped) + offset;
    std::printf("4. MappedData() + (2^64 - 4) lands %lld bytes from the buffer's start\n",
                static_cast<long long>(reinterpret_cast<intptr_t>(address) - reinterpret_cast<intptr_t>(mapped)));
    return 0;
}
