// Review 79: without the layer, does lavapipe bind a 1024-byte buffer to a 512-byte import, and what does word 255 read?
#include <vulkan/vulkan.h>
#include <cstdio>
#include <cstdint>
struct G { VkInstance i; VkPhysicalDevice p; VkDevice d; };
static G Make() {
    G g{}; VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO}; app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ici.pApplicationInfo = &app; vkCreateInstance(&ici, nullptr, &g.i);
    uint32_t n = 1; vkEnumeratePhysicalDevices(g.i, &n, &g.p);
    float pr = 1; VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; qi.queueCount = 1; qi.pQueuePriorities = &pr;
    const char* de = VK_KHR_EXTERNAL_MEMORY_FD_EXTENSION_NAME;
    VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &de;
    vkCreateDevice(g.p, &di, nullptr, &g.d); return g;
}
static VkBuffer Buf(VkDevice d) {
    VkExternalMemoryBufferCreateInfo x{VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_BUFFER_CREATE_INFO}; x.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;
    VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, &x}; bi.size = 1024; bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    VkBuffer b; vkCreateBuffer(d, &bi, nullptr, &b); return b;
}
int main() {
    G a = Make(), b = Make();
    VkBuffer from = Buf(a.d), to = Buf(b.d);
    VkExportMemoryAllocateInfo ex{VK_STRUCTURE_TYPE_EXPORT_MEMORY_ALLOCATE_INFO}; ex.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, &ex}; ai.allocationSize = 1024; ai.memoryTypeIndex = 0;
    VkDeviceMemory m; vkAllocateMemory(a.d, &ai, nullptr, &m); vkBindBufferMemory(a.d, from, m, 0);
    void* pa; vkMapMemory(a.d, m, 0, VK_WHOLE_SIZE, 0, &pa); for (uint32_t k = 0; k < 256; ++k) ((uint32_t*)pa)[k] = k + 1;
    auto getFd = (PFN_vkGetMemoryFdKHR)vkGetDeviceProcAddr(a.d, "vkGetMemoryFdKHR");
    VkMemoryGetFdInfoKHR gi{VK_STRUCTURE_TYPE_MEMORY_GET_FD_INFO_KHR}; gi.memory = m; gi.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;
    int fd = -1; getFd(a.d, &gi, &fd);
    VkImportMemoryFdInfoKHR im{VK_STRUCTURE_TYPE_IMPORT_MEMORY_FD_INFO_KHR}; im.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT; im.fd = fd;
    VkMemoryAllocateInfo bi{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, &im}; bi.allocationSize = 512; bi.memoryTypeIndex = 0;
    VkDeviceMemory mi; std::printf("import 512: %d\n", vkAllocateMemory(b.d, &bi, nullptr, &mi));
    std::printf("bind 1024-byte buffer, no layer: %d\n", vkBindBufferMemory(b.d, to, mi, 0));
    void* pb; vkMapMemory(b.d, mi, 0, VK_WHOLE_SIZE, 0, &pb);
    std::printf("word 0 %u, word 255 %u\n", ((uint32_t*)pb)[0], ((uint32_t*)pb)[255]);
    ((uint32_t*)pb)[1] = 1000; std::printf("exporter word 1: %u\n", ((uint32_t*)pa)[1]);
    return 0;
}
