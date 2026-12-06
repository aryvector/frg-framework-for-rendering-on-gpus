#include "Check.hpp"
#include "UnderTest.hpp"
#include <cstdint>

static VkDeviceMemory Memory() { return reinterpret_cast<VkDeviceMemory>(uintptr_t{0x1234u}); }

TEST("every byte asked for is inside the range, even when the range crosses an atom")
{
    // Offset 100, size 50: bytes 100 to 149, in atoms 64 to 127 and 128 to 191.
    const VkMappedMemoryRange r = MakeRange(Memory(), 4096u, 100u, 50u, 64u);
    CHECK(r.offset <= 100u);                 // starts at or before the first byte asked for
    CHECK(r.offset + r.size >= 150u);        // ends at or after the last
}
