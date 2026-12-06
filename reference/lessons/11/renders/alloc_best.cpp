#include <vulkan/vulkan.h>
#include <chrono>
#include <cstdio>
#include <vector>
#include <algorithm>
#define CK(x) do{VkResult r_=(x); if(r_){std::printf("%s -> %d\n",#x,r_); return 1;}}while(0)
int main(){
 VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO}; app.apiVersion = VK_API_VERSION_1_3;
 VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ci.pApplicationInfo=&app; VkInstance inst; CK(vkCreateInstance(&ci,nullptr,&inst));
 uint32_t n=0; vkEnumeratePhysicalDevices(inst,&n,nullptr); std::vector<VkPhysicalDevice> gs(n); vkEnumeratePhysicalDevices(inst,&n,gs.data());
 VkPhysicalDevice g=gs[0];
 VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(g,&p);
 std::printf("devices %u: %s api %u.%u.%u\n", n, p.deviceName, VK_API_VERSION_MAJOR(p.apiVersion),VK_API_VERSION_MINOR(p.apiVersion),VK_API_VERSION_PATCH(p.apiVersion));
 std::printf("maxMemoryAllocationCount %u\nbufferImageGranularity %llu\nminStorageBufferOffsetAlignment %llu\nnonCoherentAtomSize %llu\n", p.limits.maxMemoryAllocationCount,
   (unsigned long long)p.limits.bufferImageGranularity,(unsigned long long)p.limits.minStorageBufferOffsetAlignment,(unsigned long long)p.limits.nonCoherentAtomSize);
 VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(g,&mp);
 for(uint32_t i=0;i<mp.memoryTypeCount;++i) std::printf("type %u heap %u flags 0x%x\n", i, mp.memoryTypes[i].heapIndex, mp.memoryTypes[i].propertyFlags);
 for(uint32_t i=0;i<mp.memoryHeapCount;++i) std::printf("heap %u size %llu flags 0x%x\n", i, (unsigned long long)mp.memoryHeaps[i].size, mp.memoryHeaps[i].flags);
 float pr=1; VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; q.queueCount=1; q.pQueuePriorities=&pr;
 VkDeviceCreateInfo d{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; d.queueCreateInfoCount=1; d.pQueueCreateInfos=&q; VkDevice dev; CK(vkCreateDevice(g,&d,nullptr,&dev));
 for (VkDeviceSize sz : {1000ull, 3ull, 24ull, 256ull, 4096ull}) for (VkBufferUsageFlags u : {VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT}){
 VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO}; bi.size=sz; bi.usage=u; VkBuffer b; CK(vkCreateBuffer(dev,&bi,nullptr,&b));
 VkMemoryRequirements req; vkGetBufferMemoryRequirements(dev,b,&req); std::printf("buffer %llu usage 0x%x: size %llu alignment %llu bits 0x%x\n",(unsigned long long)sz,u,(unsigned long long)req.size,(unsigned long long)req.alignment,req.memoryTypeBits);
 vkDestroyBuffer(dev,b,nullptr);}
 for (VkFormat f : {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_D32_SFLOAT, VK_FORMAT_R8_UNORM, VK_FORMAT_R32G32B32A32_SFLOAT, VK_FORMAT_BC1_RGB_UNORM_BLOCK}) for (uint32_t s : {1u, 4u, 16u, 256u, 1000u}) for (VkImageTiling t : {VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_TILING_LINEAR}) {
  VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO}; ii.imageType=VK_IMAGE_TYPE_2D; ii.format=f; ii.extent={s,s,1}; ii.mipLevels=1; ii.arrayLayers=1; ii.samples=VK_SAMPLE_COUNT_1_BIT; ii.tiling=t;
  ii.usage = f==VK_FORMAT_D32_SFLOAT ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT : VK_IMAGE_USAGE_SAMPLED_BIT;
  VkImageFormatProperties ifp; if (vkGetPhysicalDeviceImageFormatProperties(g,f,ii.imageType,t,ii.usage,0,&ifp)) continue;
  VkImage im; if (vkCreateImage(dev,&ii,nullptr,&im)) continue; VkMemoryRequirements r; vkGetImageMemoryRequirements(dev,im,&r);
  std::printf("image fmt %d %ux%u tiling %d: size %llu alignment %llu\n", f, s, s, t, (unsigned long long)r.size, (unsigned long long)r.alignment); vkDestroyImage(dev,im,nullptr); }
 // timing: vkAllocateMemory 4 KiB, N alive at once, several runs
 VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; ai.allocationSize=4096; ai.memoryTypeIndex=0;
 for (int N : {100, 1000, 5000}) { double best=1e30, bestf=1e30;
 for (int rep=0; rep<7; ++rep){
 std::vector<VkDeviceMemory> mem(N);
 auto t0=std::chrono::steady_clock::now();
 for (auto& m: mem) CK(vkAllocateMemory(dev,&ai,nullptr,&m));
 auto t1=std::chrono::steady_clock::now();
 for (auto& m: mem) vkFreeMemory(dev,m,nullptr);
 auto t2=std::chrono::steady_clock::now();
 best=std::min(best,std::chrono::duration<double,std::micro>(t1-t0).count()/N);
 bestf=std::min(bestf,std::chrono::duration<double,std::micro>(t2-t1).count()/N);}
 std::printf("vkAllocateMemory 4 KiB, %d alive: best %.2f us each; vkFreeMemory %.2f us\n", N, best, bestf);}
 // handle reuse
 VkDeviceMemory a,b; CK(vkAllocateMemory(dev,&ai,nullptr,&a)); vkFreeMemory(dev,a,nullptr); CK(vkAllocateMemory(dev,&ai,nullptr,&b));
 std::printf("handle reuse after free: first %p second %p %s\n",(void*)a,(void*)b, a==b?"SAME":"different"); vkFreeMemory(dev,b,nullptr);
 ai.allocationSize = 64u<<20; CK(vkAllocateMemory(dev,&ai,nullptr,&a)); vkFreeMemory(dev,a,nullptr); CK(vkAllocateMemory(dev,&ai,nullptr,&b));
 std::printf("64MiB handle reuse after free: first %p second %p %s\n",(void*)a,(void*)b, a==b?"SAME":"different"); vkFreeMemory(dev,b,nullptr);
 vkDestroyDevice(dev,nullptr); vkDestroyInstance(inst,nullptr);
}
