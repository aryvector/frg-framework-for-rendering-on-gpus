#include "Pch.hpp"   // the standard library, for this module (frg/src/Pipelines/Pch.hpp)
#include <Pipelines/DynamicState.hpp>



namespace FRG::Pipelines
{

//@@ step 9
DynamicStateSupport QueryDynamicState(VkPhysicalDevice physical)
{
    DynamicStateSupport support;
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(physical, &properties);
    support.core13 = properties.apiVersion >= VK_API_VERSION_1_3;
    uint32_t count = 0u;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, extensions.data());
    for (const VkExtensionProperties& e : extensions)
        if (std::strcmp(e.extensionName, VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME) == 0) support.extension3 = true;
    if (!support.extension3) return support;
    VkPhysicalDeviceExtendedDynamicState3FeaturesEXT features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_FEATURES_EXT;
    VkPhysicalDeviceFeatures2 features2{};
    features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features2.pNext = &features;
    vkGetPhysicalDeviceFeatures2(physical, &features2);
    VkPhysicalDeviceExtendedDynamicState3PropertiesEXT limits{};
    limits.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_PROPERTIES_EXT;
    VkPhysicalDeviceProperties2 properties2{};
    properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    properties2.pNext = &limits;
    vkGetPhysicalDeviceProperties2(physical, &properties2);
    support.polygonMode = features.extendedDynamicState3PolygonMode == VK_TRUE;
    support.topologyUnrestricted = limits.dynamicPrimitiveTopologyUnrestricted == VK_TRUE;
    return support;
}
//@@ end

//@@ step 10
bool Mirrors(std::span<const float, 16> m) noexcept
{
    // column-major: element (row r, column c) is m[c * 4 + r]. The upper 3 x 3, a b c its first row, d e f the second,
    // g h i the third; its determinant expanded along the first row
    const float a = m[0], b = m[4], c = m[8];
    const float d = m[1], e = m[5], f = m[9];
    const float g = m[2], h = m[6], i = m[10];
    const float determinant = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
    return determinant < 0.0f;
}

VkFrontFace FrontFaceFor(VkFrontFace modelFront, bool mirrors) noexcept
{
    if (!mirrors) return modelFront;
    return modelFront == VK_FRONT_FACE_COUNTER_CLOCKWISE ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE;
}
//@@ end

//@@ step 11
namespace
{
bool Has(const std::vector<VkDynamicState>& v, VkDynamicState s)
{
    return std::find(v.begin(), v.end(), s) != v.end();
}

std::string Named(VkDynamicState s)
{
    switch (s)
    {
        case VK_DYNAMIC_STATE_VIEWPORT: return "VK_DYNAMIC_STATE_VIEWPORT";
        case VK_DYNAMIC_STATE_SCISSOR: return "VK_DYNAMIC_STATE_SCISSOR";
        case VK_DYNAMIC_STATE_CULL_MODE: return "VK_DYNAMIC_STATE_CULL_MODE";
        case VK_DYNAMIC_STATE_FRONT_FACE: return "VK_DYNAMIC_STATE_FRONT_FACE";
        case VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY: return "VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY";
        case VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE: return "VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE";
        case VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE: return "VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE";
        case VK_DYNAMIC_STATE_DEPTH_COMPARE_OP: return "VK_DYNAMIC_STATE_DEPTH_COMPARE_OP";
        default: return "dynamic state " + std::to_string(int(s));
    }
}

const char* MissingVuid(VkDynamicState s)   // the VUIDs Lesson 100 measured; others have one too, not measured here
{
    switch (s)
    {
        case VK_DYNAMIC_STATE_VIEWPORT: return " (VUID-vkCmdDraw-None-07831)";
        case VK_DYNAMIC_STATE_SCISSOR: return " (VUID-vkCmdDraw-None-07832)";
        case VK_DYNAMIC_STATE_CULL_MODE: return " (VUID-vkCmdDraw-None-07840)";
        case VK_DYNAMIC_STATE_FRONT_FACE: return " (VUID-vkCmdDraw-None-07841)";
        case VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY: return " (VUID-vkCmdDraw-None-07842)";
        case VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE: return " (VUID-vkCmdDraw-None-07843)";
        case VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE: return " (VUID-vkCmdDraw-None-07844)";
        case VK_DYNAMIC_STATE_DEPTH_COMPARE_OP: return " (VUID-vkCmdDraw-None-07845)";
        default: return "";
    }
}
} // namespace

void DynamicStateTracker::BindPipeline(std::span<const VkDynamicState> dynamicStates)
{
    bound_ = true;
    dynamic_.assign(dynamicStates.begin(), dynamicStates.end());
    // a value set earlier stays valid only for a state this pipeline also leaves dynamic
    std::erase_if(valid_, [&](VkDynamicState s) { return !Has(dynamic_, s); });
    sinceBind_.clear();
}

void DynamicStateTracker::Set(VkDynamicState state)
{
    if (!Has(valid_, state)) valid_.push_back(state);
    if (!Has(sinceBind_, state)) sinceBind_.push_back(state);
}

std::vector<std::string> DynamicStateTracker::CheckDraw() const
{
    std::vector<std::string> problems;
    if (!bound_)
    {
        problems.push_back("no pipeline is bound");
        return problems;
    }
    for (const VkDynamicState s : dynamic_)
        if (!Has(valid_, s))
            problems.push_back(Named(s) + " is dynamic in the bound pipeline and has no value set" + MissingVuid(s));
    for (const VkDynamicState s : sinceBind_)
        if (!Has(dynamic_, s))
            problems.push_back(Named(s) + " was set, but the bound pipeline has it static (VUID-vkCmdDraw-None-08608)");
    return problems;
}
//@@ end

//@@ step 12
std::array<VkDynamicState, 6> DrawStateDynamics() noexcept
{
    return {VK_DYNAMIC_STATE_CULL_MODE,         VK_DYNAMIC_STATE_FRONT_FACE,         VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY,
            VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE, VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE, VK_DYNAMIC_STATE_DEPTH_COMPARE_OP};
}

void RecordDrawState(VkCommandBuffer cmd, const DrawState& state, DynamicStateTracker* tracker)
{
    vkCmdSetCullMode(cmd, state.cullMode);
    vkCmdSetFrontFace(cmd, state.frontFace);
    vkCmdSetPrimitiveTopology(cmd, state.topology);
    vkCmdSetDepthTestEnable(cmd, state.depthTest ? VK_TRUE : VK_FALSE);
    vkCmdSetDepthWriteEnable(cmd, state.depthWrite ? VK_TRUE : VK_FALSE);
    vkCmdSetDepthCompareOp(cmd, state.depthCompare);
    if (tracker)
        for (const VkDynamicState s : DrawStateDynamics()) tracker->Set(s);
    if (state.stencil)
        RecordStencilState(cmd, *state.stencil, tracker);
}
//@@ end

} // namespace FRG::Pipelines
