// TheirTests.cpp - the colleague's tests. All of them pass.
#include "Check.hpp"
#include "UnderTest.hpp"
#include <cstdint>

static VkDeviceMemory Memory() { return reinterpret_cast<VkDeviceMemory>(uintptr_t{0x1234u}); }

TEST("a range in whole atoms is left as it is")
{
    const VkMappedMemoryRange r = MakeRange(Memory(), 4096u, 128u, 64u, 64u);
    CHECK(r.offset == 128u);
    CHECK(r.size == 64u);
}
TEST("a short range at the start of an atom grows to the whole atom")
{
    const VkMappedMemoryRange r = MakeRange(Memory(), 4096u, 0u, 50u, 64u);
    CHECK(r.offset == 0u);
    CHECK(r.size == 64u);
}
TEST("the range stops at the end of the memory")
{
    const VkMappedMemoryRange r = MakeRange(Memory(), 4090u, 4032u, 50u, 64u);
    CHECK(r.offset == 4032u);
    CHECK(r.offset + r.size == 4090u);
}
TEST("VK_WHOLE_SIZE stays VK_WHOLE_SIZE")
{
    const VkMappedMemoryRange r = MakeRange(Memory(), 4096u, 256u, VK_WHOLE_SIZE, 64u);
    CHECK(r.offset == 256u);
    CHECK(r.size == VK_WHOLE_SIZE);
}
TEST("atoms of one byte change nothing")
{
    const VkMappedMemoryRange r = MakeRange(Memory(), 4096u, 101u, 7u, 1u);
    CHECK(r.offset == 101u);
    CHECK(r.size == 7u);
}
