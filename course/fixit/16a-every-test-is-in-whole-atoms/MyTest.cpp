// MyTest.cpp - yours. Write one test that FAILS on QuickRange and PASSES on your FRG::GpuMemory::MakeMappedRange.
#include "Check.hpp"
#include "UnderTest.hpp"
#include <cstdint>

static VkDeviceMemory Memory() { return reinterpret_cast<VkDeviceMemory>(uintptr_t{0x1234u}); }

TEST("my test")
{
    const VkMappedMemoryRange r = MakeRange(Memory(), 4096u, 0u, 64u, 64u);
    (void)r;
    // ...
}
