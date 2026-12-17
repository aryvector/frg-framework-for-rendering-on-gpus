// Lesson 114's Step 9 By hand says whether cl warns here; clwarnings.py compiles this file with cl to check it.
// G: a uint32_t stored in the record's 24-bit and 8-bit bitfields.
#include <vulkan/vulkan.h>
#include <cstdint>
void G(VkAccelerationStructureInstanceKHR& i, uint32_t v)
{
    i.instanceCustomIndex = v;
    i.instanceShaderBindingTableRecordOffset = v;
    i.mask = v;
    i.flags = v;
}
int main() { VkAccelerationStructureInstanceKHR i{}; G(i, 1u << 24); return int(i.instanceCustomIndex); }
