// Lesson 114's two hints make claims about compiler warnings; warnings.sh compiles this file to check them.
// F: Step 8's hint, a ?: that mixes the enumerator VK_GEOMETRY_OPAQUE_BIT_KHR with 0u.
// G: Step 9's hint, a uint32_t stored in the record's 24-bit and 8-bit bitfields.
#include <vulkan/vulkan.h>
#include <cstdint>
VkGeometryFlagsKHR F(bool o) { return o ? VK_GEOMETRY_OPAQUE_BIT_KHR : 0u; }
void G(VkAccelerationStructureInstanceKHR& i, uint32_t v)
{
    i.instanceCustomIndex = v;
    i.instanceShaderBindingTableRecordOffset = v;
    i.mask = v;
    i.flags = v;
}
int main() { VkAccelerationStructureInstanceKHR i{}; G(i, 1u << 24); return int(i.instanceCustomIndex) + int(F(true)); }
