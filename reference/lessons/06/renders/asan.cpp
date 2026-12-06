// Lesson 06, Step 17 (a By-hand answer): one request with a known type and an offset past the end of its structure (64, in a
// 40-byte VkPhysicalDeviceMeshShaderFeaturesEXT), handed straight to MakeStructures. Built and run by make.py.
#include <Devices/DeviceFeatureSet.hpp>
#include <cstdio>
namespace FRG::Core {
void AssertionFailed(std::string_view, std::string_view, std::source_location) {}   // not reached here
}
int main()
{
    using namespace FRG::Devices;
    std::printf("sizeof(VkPhysicalDeviceMeshShaderFeaturesEXT) = %zu\n", sizeof(VkPhysicalDeviceMeshShaderFeaturesEXT));
    const FeatureRequest wrong[] = {{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT, 64u, true}};
    const FeatureStructures made = DeviceFeatureSet::MakeStructures(wrong);
    std::printf("structures made: %zu\n", made.Count());
}
