// Lesson 72, Step 11's rule on asking the refusals of a real command buffer: what a vkCmd* call does with
// VK_NULL_HANDLE as its command buffer, through the Vulkan loader. PrefixSum::Record's first command is
// vkCmdBindDescriptorSets, and planted bugs 10 and 11 reach it for a count the correct code refuses.
// Built and run by nullcb.sh, which prints the exit code and what the loader wrote to stderr.
#include <vulkan/vulkan.h>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>

static void OnSignal(int s)
{
    const char m[] = "signal caught: SIGSEGV\n";
    if (s == SIGSEGV) write(1, m, sizeof m - 1);
    _exit(3);
}

int main()
{
    uint32_t version = 0u;
    vkEnumerateInstanceVersion(&version);
    std::printf("the loader: Vulkan %u.%u.%u\n", VK_API_VERSION_MAJOR(version), VK_API_VERSION_MINOR(version),
                VK_API_VERSION_PATCH(version));
    std::signal(SIGSEGV, OnSignal);
    std::printf("calling vkCmdBindDescriptorSets(VK_NULL_HANDLE, ...)\n");
    std::fflush(stdout);
    vkCmdBindDescriptorSets(VK_NULL_HANDLE, VK_PIPELINE_BIND_POINT_COMPUTE, VK_NULL_HANDLE, 0u, 0u, nullptr, 0u, nullptr);
    std::printf("returned\n");
    return 0;
}
