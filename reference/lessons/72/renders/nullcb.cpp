// Lesson 72, Step 11's By-hand question on asking the refusals of VK_NULL_HANDLE: what a vkCmd* call does with
// VK_NULL_HANDLE as its command buffer, through the Vulkan loader. PrefixSum::Record's first command is
// vkCmdBindDescriptorSets, and planted bugs 10 and 11 reach it for a count the correct code refuses.
// Built and run by nullcb.py, which prints the exit code and what the loader wrote to stderr.
#include <vulkan/vulkan.h>
#include <cstdint>
#include <cstdio>

int main()
{
    uint32_t version = 0u;
    vkEnumerateInstanceVersion(&version);
    std::printf("the loader: Vulkan %u.%u.%u\n", VK_API_VERSION_MAJOR(version), VK_API_VERSION_MINOR(version),
                VK_API_VERSION_PATCH(version));
    std::printf("calling vkCmdBindDescriptorSets(VK_NULL_HANDLE, ...)\n");
    std::fflush(stdout);
    vkCmdBindDescriptorSets(VK_NULL_HANDLE, VK_PIPELINE_BIND_POINT_COMPUTE, VK_NULL_HANDLE, 0u, 0u, nullptr, 0u, nullptr);
    std::printf("returned\n");
    return 0;
}
