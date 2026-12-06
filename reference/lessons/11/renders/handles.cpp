// Does a new vkAllocateMemory return the handle value of memory just freed? Without and with the validation layer:
// 1000 times, allocate 1 MiB, free it, allocate 1 MiB again; count the times the second value equals the first, and
// the times it equals any value freed before it in the run (the one just freed included).
#include <vulkan/vulkan.h>
#include <cstdio>
#include <set>
static int Run(bool validate)
{
    const char* layer = "VK_LAYER_KHRONOS_validation";
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO}; app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ici.pApplicationInfo = &app;
    if (validate) { ici.enabledLayerCount = 1; ici.ppEnabledLayerNames = &layer; }
    VkInstance inst; if (vkCreateInstance(&ici, nullptr, &inst)) return 1;
    uint32_t n = 1; VkPhysicalDevice pd; vkEnumeratePhysicalDevices(inst, &n, &pd);
    float prio = 1.0f; VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; q.queueCount = 1; q.pQueuePriorities = &prio;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &q;
    VkDevice dev; if (vkCreateDevice(pd, &dci, nullptr, &dev)) return 1;
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; ai.allocationSize = 1u << 20; ai.memoryTypeIndex = 0;
    int same = 0, earlier = 0;
    std::set<VkDeviceMemory> freed;
    for (int k = 0; k < 1000; ++k) {
        VkDeviceMemory a, b;
        if (vkAllocateMemory(dev, &ai, nullptr, &a)) return 1;
        vkFreeMemory(dev, a, nullptr);
        freed.insert(a);
        if (vkAllocateMemory(dev, &ai, nullptr, &b)) return 1;
        same += a == b;
        earlier += freed.count(b) ? 1 : 0;
        vkFreeMemory(dev, b, nullptr);
        freed.insert(b);
    }
    std::printf("validation %-3s: of 1000 new allocations, %d got the value just freed, %d any value freed before it\n",
                validate ? "on" : "off", same, earlier);
    vkDestroyDevice(dev, nullptr); vkDestroyInstance(inst, nullptr);
    return 0;
}
int main() { return Run(false) | Run(true); }
