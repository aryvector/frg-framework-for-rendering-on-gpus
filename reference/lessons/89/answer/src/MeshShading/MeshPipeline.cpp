#include "Pch.hpp"   // the standard library, for this module (frg/src/MeshShading/Pch.hpp)
#include <MeshShading/MeshPipeline.hpp>



namespace FRG::MeshShading
{

//@@ step 7
MeshSupport QueryMeshSupport(VkPhysicalDevice physical)
{
    MeshSupport support;
    uint32_t count = 0u;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, extensions.data());
    for (const VkExtensionProperties& e : extensions)
        if (std::strcmp(e.extensionName, VK_EXT_MESH_SHADER_EXTENSION_NAME) == 0) support.extension = true;
    if (!support.extension) return support;   // the structures below are the extension's
    VkPhysicalDeviceMeshShaderFeaturesEXT features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT;
    VkPhysicalDeviceFeatures2 features2{};
    features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features2.pNext = &features;
    vkGetPhysicalDeviceFeatures2(physical, &features2);
    support.meshShader = features.meshShader == VK_TRUE;
    support.taskShader = features.taskShader == VK_TRUE;
    VkPhysicalDeviceMeshShaderPropertiesEXT properties{};
    properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_PROPERTIES_EXT;
    VkPhysicalDeviceProperties2 properties2{};
    properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    properties2.pNext = &properties;
    vkGetPhysicalDeviceProperties2(physical, &properties2);
    MeshLimits& l = support.limits;
    for (int k = 0; k < 3; ++k)
    {
        l.maxMeshWorkGroupCount[k] = properties.maxMeshWorkGroupCount[k];
        l.maxTaskWorkGroupCount[k] = properties.maxTaskWorkGroupCount[k];
    }
    l.maxMeshWorkGroupTotalCount = properties.maxMeshWorkGroupTotalCount;
    l.maxTaskWorkGroupTotalCount = properties.maxTaskWorkGroupTotalCount;
    l.maxMeshOutputVertices = properties.maxMeshOutputVertices;
    l.maxMeshOutputPrimitives = properties.maxMeshOutputPrimitives;
    return support;
}
//@@ end

//@@ step 8
std::vector<std::string> ValidateMeshStages(const MeshPipelineStages& stages)
{
    std::vector<std::string> problems;
    if (stages.vertex && (stages.task || stages.mesh))
        problems.push_back("a vertex shader beside a task or mesh shader (VUID-VkGraphicsPipelineCreateInfo-pStages-02095)");
    if (!stages.mesh && !stages.vertex)
        problems.push_back("no mesh shader and no vertex shader (VUID-VkGraphicsPipelineCreateInfo-stage-02096)");
    return problems;
}

VkShaderStageFlags PushConstantStages(const MeshPipelineStages& stages) noexcept
{
    VkShaderStageFlags flags = 0u;
    if (stages.task) flags |= VK_SHADER_STAGE_TASK_BIT_EXT;
    if (stages.mesh) flags |= VK_SHADER_STAGE_MESH_BIT_EXT;
    if (stages.fragment) flags |= VK_SHADER_STAGE_FRAGMENT_BIT;
    return flags;   // never VERTEX: there is no vertex stage to read it
}
//@@ end

//@@ step 9
GroupCount SplitGroupCount(uint32_t groups, const MeshLimits& limits, bool taskShader) noexcept
{
    if (groups == 0u) return {};
    const uint32_t* count = taskShader ? limits.maxTaskWorkGroupCount : limits.maxMeshWorkGroupCount;
    const uint32_t total = taskShader ? limits.maxTaskWorkGroupTotalCount : limits.maxMeshWorkGroupTotalCount;
    if (count[0] == 0u) return {};   // no limits read: no mesh shaders
    if (groups <= count[0]) return {groups, 1u, 1u};
    const uint64_t rows = (uint64_t(groups) + count[0] - 1u) / count[0];   // 64 bits: the sum can pass 2^32
    const uint64_t columns = (uint64_t(groups) + rows - 1u) / rows;   // as few as cover groups in that many rows
    if (rows > count[1] || columns * rows > total) return {};
    return {uint32_t(columns), uint32_t(rows), 1u};
}
//@@ end

//@@ step 10
bool NeedsMaintenance4(const std::vector<uint32_t>& spirv) noexcept
{
    size_t i = 5u;   // past the header
    while (i < spirv.size())
    {
        const uint32_t words = spirv[i] >> 16u, opcode = spirv[i] & 0xFFFFu;
        if (words == 0u || i + words > spirv.size()) return false;   // malformed: stop rather than loop or overrun
        if (opcode == 331u && words >= 3u && spirv[i + 2u] == 38u) return true;   // OpExecutionModeId LocalSizeId
        i += words;
    }
    return false;
}
//@@ end

} // namespace FRG::MeshShading
