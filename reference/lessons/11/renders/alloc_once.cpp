#include <vulkan/vulkan.h>
#include <chrono>
#include <cstdio>
#include <vector>
int main(){
 VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO}; app.apiVersion = VK_API_VERSION_1_3;
 VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ci.pApplicationInfo=&app; VkInstance inst; vkCreateInstance(&ci,nullptr,&inst);
 uint32_t n=1; VkPhysicalDevice g; vkEnumeratePhysicalDevices(inst,&n,&g);
 VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(g,&p);
 printf("maxMemoryAllocationCount %u\n", p.limits.maxMemoryAllocationCount);
 printf("bufferImageGranularity %llu minStorageBufferOffsetAlignment %llu\n", (unsigned long long)p.limits.bufferImageGranularity, (unsigned long long)p.limits.minStorageBufferOffsetAlignment);
 float pr=1; VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; q.queueCount=1; q.pQueuePriorities=&pr;
 VkDeviceCreateInfo d{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; d.queueCreateInfoCount=1; d.pQueueCreateInfos=&q; VkDevice dev; vkCreateDevice(g,&d,nullptr,&dev);
 VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO}; bi.size=1000; bi.usage=VK_BUFFER_USAGE_STORAGE_BUFFER_BIT; VkBuffer b; vkCreateBuffer(dev,&bi,nullptr,&b);
 VkMemoryRequirements req; vkGetBufferMemoryRequirements(dev,b,&req); printf("1000-byte storage buffer: size %llu alignment %llu bits 0x%x\n",(unsigned long long)req.size,(unsigned long long)req.alignment,req.memoryTypeBits);
 vkDestroyBuffer(dev,b,nullptr);
 // time vkAllocateMemory + vkFreeMemory of 4 KiB, 1000 times
 VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; ai.allocationSize=4096; ai.memoryTypeIndex=0;
 std::vector<VkDeviceMemory> mem(1000);
 auto t0=std::chrono::steady_clock::now();
 for (auto& m: mem) vkAllocateMemory(dev,&ai,nullptr,&m);
 auto t1=std::chrono::steady_clock::now();
 for (auto& m: mem) vkFreeMemory(dev,m,nullptr);
 printf("vkAllocateMemory 4 KiB: %.2f us each\n", std::chrono::duration<double,std::micro>(t1-t0).count()/1000);
 vkDestroyDevice(dev,nullptr); vkDestroyInstance(inst,nullptr);
}
