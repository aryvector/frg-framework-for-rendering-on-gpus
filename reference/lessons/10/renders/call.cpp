// Lesson 10, Step 6: Core::Call, what an app writes where the engine writes FRG_CHECK. The block between the markers
// is the page's. FakeCreatePool stands in for a Vulkan call that fails, so no device is needed.
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <cstdio>
#include <vulkan/vulkan_core.h>
using namespace FRG::Core;

VkResult FakeCreatePool(VkQueryPool* pool) { *pool = VK_NULL_HANDLE; return VK_ERROR_OUT_OF_DEVICE_MEMORY; }

// ---- the page's block
Result<void> MakePool(VkQueryPool& pool)
{
    if (Result<void> made = Call("vkCreateQueryPool", [&] { return FakeCreatePool(&pool); }); !made)
        return made;
    return Ok();
}
// ---- end of the page's block

int main()
{
    VkQueryPool pool = VK_NULL_HANDLE;
    const Result<void> r = MakePool(pool);
    std::printf("MakePool, its ToString():\n%s\n", r.GetError().ToString().c_str());
    return 0;
}
