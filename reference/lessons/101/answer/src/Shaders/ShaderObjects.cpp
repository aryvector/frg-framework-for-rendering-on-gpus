#include "Pch.hpp"   // the standard library, for this module (frg/src/Shaders/Pch.hpp)
#include <Shaders/ShaderObjects.hpp>

#include <Devices/Device.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Pipelines;

namespace FRG::Shaders
{

//@@ step 7
ShaderObjectSupport QueryShaderObjects(VkPhysicalDevice physical)
{
    ShaderObjectSupport support;
    uint32_t count = 0u;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, extensions.data());
    for (const VkExtensionProperties& e : extensions)
    {
        if (std::strcmp(e.extensionName, VK_EXT_SHADER_OBJECT_EXTENSION_NAME) == 0) support.shaderObjectExtension = true;
        if (std::strcmp(e.extensionName, VK_EXT_GRAPHICS_PIPELINE_LIBRARY_EXTENSION_NAME) == 0) support.libraryExtension = true;
    }
    VkPhysicalDeviceShaderObjectFeaturesEXT objects{};
    objects.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT;
    VkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT library{};
    library.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GRAPHICS_PIPELINE_LIBRARY_FEATURES_EXT;
    VkPhysicalDeviceFeatures2 features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    void** next = &features.pNext;                       // each structure only for an extension the device has
    if (support.shaderObjectExtension) { *next = &objects; next = &objects.pNext; }
    if (support.libraryExtension) { *next = &library; next = &library.pNext; }
    if (!support.shaderObjectExtension && !support.libraryExtension) return support;
    vkGetPhysicalDeviceFeatures2(physical, &features);
    support.shaderObject = objects.shaderObject == VK_TRUE;
    support.graphicsPipelineLibrary = library.graphicsPipelineLibrary == VK_TRUE;
    if (support.libraryExtension)
    {
        VkPhysicalDeviceGraphicsPipelineLibraryPropertiesEXT linking{};
        linking.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GRAPHICS_PIPELINE_LIBRARY_PROPERTIES_EXT;
        VkPhysicalDeviceProperties2 properties{};
        properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
        properties.pNext = &linking;
        vkGetPhysicalDeviceProperties2(physical, &properties);
        support.fastLinking = linking.graphicsPipelineLibraryFastLinking == VK_TRUE;
    }
    return support;
}
//@@ end

//@@ step 8
LibraryPlan PlanLibraries(uint32_t vertexShaders, uint32_t fragmentShaders, uint32_t outputs) noexcept
{
    LibraryPlan plan;
    if (vertexShaders == 0u || fragmentShaders == 0u || outputs == 0u) return plan;
    plan.parts = 1u + vertexShaders + fragmentShaders + outputs;   // one vertex input serves them all
    plan.links = vertexShaders * fragmentShaders * outputs;
    plan.wholePipelines = plan.links;
    return plan;
}

std::vector<std::string> ValidateLibraryLink(std::span<const VkGraphicsPipelineLibraryFlagsEXT> parts,
                                             bool linkTimeOptimization, bool partsRetainLinkInfo)
{
    struct Part { VkGraphicsPipelineLibraryFlagBitsEXT bit; const char* name; };
    const Part four[4] = {{VK_GRAPHICS_PIPELINE_LIBRARY_VERTEX_INPUT_INTERFACE_BIT_EXT, "vertex input interface"},
                          {VK_GRAPHICS_PIPELINE_LIBRARY_PRE_RASTERIZATION_SHADERS_BIT_EXT, "pre-rasterization shaders"},
                          {VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_SHADER_BIT_EXT, "fragment shader"},
                          {VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_OUTPUT_INTERFACE_BIT_EXT, "fragment output interface"}};
    std::vector<std::string> problems;
    for (const Part& p : four)
    {
        uint32_t holders = 0u;
        for (const VkGraphicsPipelineLibraryFlagsEXT flags : parts)
            if ((flags & p.bit) != 0u) ++holders;            // a library may hold more than one part
        if (holders == 0u) problems.push_back(std::string("no library holds the ") + p.name + " part");
        if (holders > 1u)
            problems.push_back(std::to_string(holders) + " libraries hold the " + p.name + " part");
    }
    if (linkTimeOptimization && !partsRetainLinkInfo)
        problems.push_back("link-time optimisation of libraries made without "
                           "VK_PIPELINE_CREATE_RETAIN_LINK_TIME_OPTIMIZATION_INFO_BIT_EXT "
                           "(VUID-VkGraphicsPipelineCreateInfo-flags-06609)");
    return problems;
}
//@@ end

//@@ step 9
Result<ShaderObjects> ShaderObjects::Load(const Device& device)
{
    ShaderObjects out;
    const VkDevice d = device.Handle();
    auto load = [d](const char* name) { return vkGetDeviceProcAddr(d, name); };
    out.create_ = reinterpret_cast<PFN_vkCreateShadersEXT>(load("vkCreateShadersEXT"));
    out.destroy_ = reinterpret_cast<PFN_vkDestroyShaderEXT>(load("vkDestroyShaderEXT"));
    out.bind_ = reinterpret_cast<PFN_vkCmdBindShadersEXT>(load("vkCmdBindShadersEXT"));
    out.polygonMode_ = reinterpret_cast<PFN_vkCmdSetPolygonModeEXT>(load("vkCmdSetPolygonModeEXT"));
    out.samples_ = reinterpret_cast<PFN_vkCmdSetRasterizationSamplesEXT>(load("vkCmdSetRasterizationSamplesEXT"));
    out.sampleMask_ = reinterpret_cast<PFN_vkCmdSetSampleMaskEXT>(load("vkCmdSetSampleMaskEXT"));
    out.alphaToCoverage_ = reinterpret_cast<PFN_vkCmdSetAlphaToCoverageEnableEXT>(load("vkCmdSetAlphaToCoverageEnableEXT"));
    out.blendEnable_ = reinterpret_cast<PFN_vkCmdSetColorBlendEnableEXT>(load("vkCmdSetColorBlendEnableEXT"));
    out.blendEquation_ = reinterpret_cast<PFN_vkCmdSetColorBlendEquationEXT>(load("vkCmdSetColorBlendEquationEXT"));
    out.writeMask_ = reinterpret_cast<PFN_vkCmdSetColorWriteMaskEXT>(load("vkCmdSetColorWriteMaskEXT"));
    out.vertexInput_ = reinterpret_cast<PFN_vkCmdSetVertexInputEXT>(load("vkCmdSetVertexInputEXT"));
    out.depthClamp_ = reinterpret_cast<PFN_vkCmdSetDepthClampEnableEXT>(load("vkCmdSetDepthClampEnableEXT"));
    out.alphaToOne_ = reinterpret_cast<PFN_vkCmdSetAlphaToOneEnableEXT>(load("vkCmdSetAlphaToOneEnableEXT"));
    if (!out.create_ || !out.destroy_ || !out.bind_ || !out.polygonMode_ || !out.samples_ || !out.sampleMask_ ||
        !out.alphaToCoverage_ || !out.blendEnable_ || !out.blendEquation_ || !out.writeMask_ || !out.vertexInput_ ||
        !out.depthClamp_ || !out.alphaToOne_)
        return Error(ErrorCode::FeatureUnsupported, "the device was made without VK_EXT_shader_object");
    out.depthClampFeature_ = device.EnabledFeatures().depthClamp;   // each adds a state a draw needs
    out.alphaToOneFeature_ = device.EnabledFeatures().alphaToOne;
    return out;
}

Result<ShaderPair> ShaderObjects::CreatePair(VkDevice device, std::span<const uint32_t> vertex, std::span<const uint32_t> fragment,
                                             std::span<const VkPushConstantRange> pushConstants,
                                             std::span<const VkDescriptorSetLayout> setLayouts, bool linked) const
{
    VkShaderCreateInfoEXT info[2]{};
    for (int k = 0; k < 2; ++k)
    {
        const std::span<const uint32_t> code = k == 0 ? vertex : fragment;
        info[k].sType = VK_STRUCTURE_TYPE_SHADER_CREATE_INFO_EXT;
        info[k].flags = linked ? VkShaderCreateFlagsEXT{VK_SHADER_CREATE_LINK_STAGE_BIT_EXT} : 0u;
        info[k].stage = k == 0 ? VK_SHADER_STAGE_VERTEX_BIT : VK_SHADER_STAGE_FRAGMENT_BIT;
        info[k].nextStage = k == 0 ? VkShaderStageFlags{VK_SHADER_STAGE_FRAGMENT_BIT} : 0u;   // what may follow it
        info[k].codeType = VK_SHADER_CODE_TYPE_SPIRV_EXT;
        info[k].codeSize = code.size_bytes();
        info[k].pCode = code.data();
        info[k].pName = "main";
        info[k].setLayoutCount = uint32_t(setLayouts.size());
        info[k].pSetLayouts = setLayouts.data();
        info[k].pushConstantRangeCount = uint32_t(pushConstants.size());
        info[k].pPushConstantRanges = pushConstants.data();
    }
    VkShaderEXT made[2]{VK_NULL_HANDLE, VK_NULL_HANDLE};
    const VkResult r = create_(device, 2u, info, nullptr, made);
    if (r != VK_SUCCESS)
    {
        for (const VkShaderEXT s : made)
            if (s != VK_NULL_HANDLE) destroy_(device, s, nullptr);
        return Error(ErrorCode::VulkanCallFailed, "vkCreateShadersEXT failed", r);
    }
    return ShaderPair{made[0], made[1]};
}

void ShaderObjects::Destroy(VkDevice device, const ShaderPair& pair) const
{
    if (pair.vertex != VK_NULL_HANDLE) destroy_(device, pair.vertex, nullptr);
    if (pair.fragment != VK_NULL_HANDLE) destroy_(device, pair.fragment, nullptr);
}

void ShaderObjects::Bind(VkCommandBuffer cmd, const ShaderPair& pair) const
{
    const VkShaderStageFlagBits stages[5] = {VK_SHADER_STAGE_VERTEX_BIT, VK_SHADER_STAGE_FRAGMENT_BIT,
                                             VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT,
                                             VK_SHADER_STAGE_GEOMETRY_BIT};
    const VkShaderEXT shaders[5] = {pair.vertex, pair.fragment, VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE};
    bind_(cmd, 5u, stages, shaders);
}
//@@ end

//@@ step 10
void ShaderObjects::RecordState(VkCommandBuffer cmd, VkExtent2D extent, const DrawState& draw) const
{
    const VkViewport viewport{0.0f, 0.0f, float(extent.width), float(extent.height), 0.0f, 1.0f};
    const VkRect2D scissor{{0, 0}, extent};
    vkCmdSetViewportWithCount(cmd, 1u, &viewport);
    vkCmdSetScissorWithCount(cmd, 1u, &scissor);
    vkCmdSetRasterizerDiscardEnable(cmd, VK_FALSE);
    RecordDrawState(cmd, draw);                                   // Lesson 100's six
    vkCmdSetDepthBoundsTestEnable(cmd, VK_FALSE);
    vkCmdSetStencilTestEnable(cmd, VK_FALSE);
    vkCmdSetStencilOp(cmd, VK_STENCIL_FACE_FRONT_AND_BACK, VK_STENCIL_OP_KEEP, VK_STENCIL_OP_KEEP, VK_STENCIL_OP_KEEP,
                      VK_COMPARE_OP_ALWAYS);
    vkCmdSetDepthBiasEnable(cmd, VK_FALSE);
    vkCmdSetPrimitiveRestartEnable(cmd, VK_FALSE);
    if (depthClampFeature_) depthClamp_(cmd, VK_FALSE);          // asked for only on a device made with the feature
    if (alphaToOneFeature_) alphaToOne_(cmd, VK_FALSE);
    polygonMode_(cmd, VK_POLYGON_MODE_FILL);
    samples_(cmd, VK_SAMPLE_COUNT_1_BIT);
    const VkSampleMask all = 0xFFFFFFFFu;
    sampleMask_(cmd, VK_SAMPLE_COUNT_1_BIT, &all);
    alphaToCoverage_(cmd, VK_FALSE);
    const VkBool32 off = VK_FALSE;
    blendEnable_(cmd, 0u, 1u, &off);
    const VkColorBlendEquationEXT replace{VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ZERO, VK_BLEND_OP_ADD,
                                          VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ZERO, VK_BLEND_OP_ADD};
    blendEquation_(cmd, 0u, 1u, &replace);
    const VkColorComponentFlags rgba = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT |
                                       VK_COLOR_COMPONENT_A_BIT;
    writeMask_(cmd, 0u, 1u, &rgba);
    vertexInput_(cmd, 0u, nullptr, 0u, nullptr);
}
//@@ end

} // namespace FRG::Shaders
