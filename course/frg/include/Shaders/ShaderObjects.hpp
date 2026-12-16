/**
 * @file    ShaderObjects.hpp
 * @brief   Drawing with no graphics pipeline at all (VK_EXT_shader_object), and pipelines linked from parts
 *          (VK_EXT_graphics_pipeline_library): what the device supports, how many parts and links a set of shaders
 *          needs, the rules of a link, and shader objects created, bound and given every state a draw needs.
 * @details Design discussion: lessons/101-shader-objects-and-pipeline-libraries.html
 *
 *          A shader object is one compiled stage, made by vkCreateShadersEXT and bound with vkCmdBindShadersEXT; with
 *          no pipeline bound, every state a pipeline would have fixed is dynamic, and a draw needs each of them set that
 *          the current values make active (Lesson 100's rule, for all of them: Lesson 101, Step 3 lists the VUIDs). A pipeline library is a pipeline
 *          made of one or more of the four parts of a graphics pipeline, vertex input, pre-rasterization shaders,
 *          fragment shader and fragment output; a complete pipeline is linked from libraries that hold the four between
 *          them.
 */
#pragma once

#include <Pipelines/DynamicState.hpp>
#include <Core/Result.hpp>

#include <vulkan/vulkan.h>

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace FRG::Devices
{
class Device;
} // namespace FRG::Devices

namespace FRG::Shaders
{


/// @brief What the device supports of shader objects and pipeline libraries.
struct ShaderObjectSupport final
{
    bool shaderObjectExtension{false};   ///< the device has VK_EXT_shader_object
    bool shaderObject{false};            ///< its feature
    bool libraryExtension{false};        ///< the device has VK_EXT_graphics_pipeline_library
    bool graphicsPipelineLibrary{false}; ///< its feature
    bool fastLinking{false};             ///< graphicsPipelineLibraryFastLinking: a link without optimisation is quick
};

/// @brief What @p physical supports; each extension's structures are asked for only when it has the extension.
[[nodiscard]] ShaderObjectSupport QueryShaderObjects(VkPhysicalDevice physical);

/// @brief What a set of shaders costs built as libraries, against whole pipelines.
struct LibraryPlan final
{
    /// library parts built: one vertex input (one vertex layout for all), one per vertex shader, fragment shader and output
    uint32_t parts{0u};
    uint32_t links{0u};            ///< pipelines linked from them: one per combination
    uint32_t wholePipelines{0u};   ///< pipelines built whole instead, each compiling its shaders again
};

/// @brief The plan for @p vertexShaders x @p fragmentShaders x @p outputs combinations (Lesson 101, Step 4: 3 x 3 x 1
///        is 8 parts and 9 links). Nothing at all when any count is 0. One vertex input part serves every combination
///        as long as every vertex shader reads the same vertex layout; shaders with different inputs need a vertex
///        input part each, which this plan does not count.
[[nodiscard]] LibraryPlan PlanLibraries(uint32_t vertexShaders, uint32_t fragmentShaders, uint32_t outputs) noexcept;

/**
 * @brief   What is wrong with linking a complete pipeline from libraries made with the part flags @p parts; empty when
 *          nothing:
 *          * each of the four parts of a graphics pipeline held by no library, or by more than one. Held twice is
 *            against VUID-VkGraphicsPipelineCreateInfo-pLibraries-06611. Held by none, the specification asks for
 *            the vertex input and pre-rasterization parts only under conditions on the libraries' flags, and for
 *            the fragment shader and fragment output parts with the rasterizer on (VUID-VkGraphicsPipelineCreateInfo-flags-08909); FRG
 *            asks for all four, its pipelines having a vertex shader and the rasterizer on. Layer 1.4.357 reports a
 *            link without its fragment output part (08909), but the call returned VK_SUCCESS on the course's GPU
 *            when it was let through (Lesson 101, Step 4): FRG checks it itself, from the part
 *            flags, with no VUID in its words;
 *          * @p linkTimeOptimization with libraries made without VK_PIPELINE_CREATE_RETAIN_LINK_TIME_OPTIMIZATION_INFO_BIT_EXT
 *            (@p partsRetainLinkInfo false): VUID-VkGraphicsPipelineCreateInfo-flags-06609.
 */
[[nodiscard]] std::vector<std::string> ValidateLibraryLink(std::span<const VkGraphicsPipelineLibraryFlagsEXT> parts,
                                                           bool linkTimeOptimization, bool partsRetainLinkInfo);

/// @brief A vertex and a fragment shader object, the vertex shader's next stage the fragment.
struct ShaderPair final
{
    VkShaderEXT vertex{VK_NULL_HANDLE};
    VkShaderEXT fragment{VK_NULL_HANDLE};
};

/// @brief The extension's commands, from the device: a device made without it has none of them.
class ShaderObjects final
{
public:
    /// @return FeatureUnsupported when the device was made without VK_EXT_shader_object. Keeps whether @p device was
    ///         made with the depthClamp and alphaToOne features (Device::EnabledFeatures, as DeviceBuilder::SetDepthClamp
    ///         and SetAlphaToOne turn them on, or an app's DeviceFeatureSet with
    ///         `.Require(&VkPhysicalDeviceFeatures::depthClamp)` and `.Require(&VkPhysicalDeviceFeatures::alphaToOne)`):
    ///         each adds a state RecordState must set.
    [[nodiscard]] static Core::Result<ShaderObjects> Load(const Devices::Device& device);

    /// @brief A vertex shader from @p vertex and a fragment shader from @p fragment (SPIR-V words, entry point
    ///        "main"), with @p pushConstants and @p setLayouts; with @p linked, made together, each with
    ///        VK_SHADER_CREATE_LINK_STAGE_BIT_EXT. @return the VkResult of vkCreateShadersEXT as an error otherwise.
    [[nodiscard]] Core::Result<ShaderPair> CreatePair(VkDevice device, std::span<const uint32_t> vertex, std::span<const uint32_t> fragment,
                                                std::span<const VkPushConstantRange> pushConstants,
                                                std::span<const VkDescriptorSetLayout> setLayouts, bool linked) const;
    /// @brief Destroys both shaders of @p pair; a null one is skipped.
    void Destroy(VkDevice device, const ShaderPair& pair) const;

    /// @brief Records @p pair bound to the vertex and fragment stages, and nothing bound to the tessellation and
    ///        geometry stages: on a device made with tessellationShader and geometryShader, a draw needs those bound,
    ///        to nothing if unused (VUID-vkCmdDraw-None-08685 to 08687, Lesson 101, Step 3). The task and mesh stages
    ///        are not bound: a device made with taskShader or meshShader needs them bound too (08689, 08690).
    void Bind(VkCommandBuffer cmd, const ShaderPair& pair) const;

    /**
     * @brief   Records every state a draw with a vertex and a fragment shader object needs, for one colour attachment,
     *          one sample and no vertex buffers: a viewport and scissor of @p extent, the rasterizer on, Lesson 100's
     *          six from @p draw, the depth bounds test, the stencil test and depth bias off, a stencil op, primitive
     *          restart off, depth clamp off and alpha to one off when the device was made with those features,
     *          polygons filled, the sample mask all ones, alpha to coverage off, blending off with an equation that
     *          replaces, every colour component written, and no vertex input.
     *          Every state, that is, on a device made with no other feature or extension that adds one: logicOp
     *          (07626), depthClipEnable (07633), depthClipControl (07639), and the provoking-vertex, line-rasterization,
     *          conservative-rasterization, sample-locations and discard-rectangle extensions each add a state this
     *          does not set (VUID-vkCmdDraw-None-...).
     */
    void RecordState(VkCommandBuffer cmd, VkExtent2D extent, const Pipelines::DrawState& draw) const;

private:
    PFN_vkCreateShadersEXT create_{nullptr};
    PFN_vkDestroyShaderEXT destroy_{nullptr};
    PFN_vkCmdBindShadersEXT bind_{nullptr};
    PFN_vkCmdSetPolygonModeEXT polygonMode_{nullptr};
    PFN_vkCmdSetRasterizationSamplesEXT samples_{nullptr};
    PFN_vkCmdSetSampleMaskEXT sampleMask_{nullptr};
    PFN_vkCmdSetAlphaToCoverageEnableEXT alphaToCoverage_{nullptr};
    PFN_vkCmdSetColorBlendEnableEXT blendEnable_{nullptr};
    PFN_vkCmdSetColorBlendEquationEXT blendEquation_{nullptr};
    PFN_vkCmdSetColorWriteMaskEXT writeMask_{nullptr};
    PFN_vkCmdSetVertexInputEXT vertexInput_{nullptr};
    PFN_vkCmdSetDepthClampEnableEXT depthClamp_{nullptr};
    PFN_vkCmdSetAlphaToOneEnableEXT alphaToOne_{nullptr};
    bool depthClampFeature_{false};   // the device was made with depthClamp
    bool alphaToOneFeature_{false};   // and with alphaToOne
};

} // namespace FRG::Shaders