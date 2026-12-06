/**
 * @file    DeviceFunctions.hpp
 * @brief   A device's extension functions, asked for once, by name.
 * @details Core Vulkan's commands (1.0 to 1.4) come from the loader's library and are called directly. An
 *          extension's commands do not: each must be asked for with vkGetDeviceProcAddr, and a function the
 *          device does not have comes back null. DeviceFunctions asks for every one at once, after the device is
 *          made, so an app writes `functions.vkCmdDrawMeshTasksEXT(cb, 1, 1, 1)`, and Require says plainly when
 *          one is missing. Lesson 10 writes Load, Require and LoadedCount.
 *
 *          The members and kDeviceFunctions are generated from the Vulkan registry (vk.xml) by the maintainer
 *          bundle's gen_device_tables.py: every device-level command of an extension in vulkan_core.h. Each is
 *          inside #ifdef of its extension's macro, so an older Vulkan header compiles it too, with fewer.
 */
#pragma once

#include <Core/Result.hpp>

#include <cstddef>
#include <string_view>

#include <vulkan/vulkan_core.h>

namespace FRG::Devices
{

/**
 * @brief   Every device-level command an extension brings, as a function pointer: null until Load finds it.
 */
struct DeviceFunctions final
{
    /**
     * @brief   Asks @p device for every function below, once, with vkGetDeviceProcAddr. One the device does not have
     *          (its extension not enabled, or unknown to the driver) stays null.
     * @par What must hold
     * Every entry of kDeviceFunctions is asked for, by its name, and stored at its offset. Nothing is logged.
     */
    [[nodiscard]] static DeviceFunctions Load(VkDevice device);

    /**
     * @brief   Success if the function @p name ("vkCmdDrawMeshTasksEXT") was loaded. Otherwise an Error,
     *          NotSupported: "vkCmdDrawMeshTasksEXT was not loaded: enable VK_EXT_mesh_shader on the device";
     *          or, for a name not in the list, InvalidArgument: "vkFoo is not a device extension function".
     * @par What must hold
     * Not logged: the caller decides whether a missing function is a failure.
     */
    [[nodiscard]] Core::Result<void> Require(std::string_view name) const;

    /// @brief How many of the functions below are not null.
    [[nodiscard]] size_t LoadedCount() const noexcept;

#if defined(VK_AMD_anti_lag)
    PFN_vkAntiLagUpdateAMD vkAntiLagUpdateAMD{nullptr};
#endif
#if defined(VK_AMD_buffer_marker)
    PFN_vkCmdWriteBufferMarker2AMD vkCmdWriteBufferMarker2AMD{nullptr};
#endif
#if defined(VK_AMD_buffer_marker)
    PFN_vkCmdWriteBufferMarkerAMD vkCmdWriteBufferMarkerAMD{nullptr};
#endif
#if defined(VK_AMD_display_native_hdr)
    PFN_vkSetLocalDimmingAMD vkSetLocalDimmingAMD{nullptr};
#endif
#if defined(VK_AMD_gpa_interface)
    PFN_vkCmdBeginGpaSampleAMD vkCmdBeginGpaSampleAMD{nullptr};
#endif
#if defined(VK_AMD_gpa_interface)
    PFN_vkCmdBeginGpaSessionAMD vkCmdBeginGpaSessionAMD{nullptr};
#endif
#if defined(VK_AMD_gpa_interface)
    PFN_vkCmdCopyGpaSessionResultsAMD vkCmdCopyGpaSessionResultsAMD{nullptr};
#endif
#if defined(VK_AMD_gpa_interface)
    PFN_vkCmdEndGpaSampleAMD vkCmdEndGpaSampleAMD{nullptr};
#endif
#if defined(VK_AMD_gpa_interface)
    PFN_vkCmdEndGpaSessionAMD vkCmdEndGpaSessionAMD{nullptr};
#endif
#if defined(VK_AMD_gpa_interface)
    PFN_vkCreateGpaSessionAMD vkCreateGpaSessionAMD{nullptr};
#endif
#if defined(VK_AMD_gpa_interface)
    PFN_vkDestroyGpaSessionAMD vkDestroyGpaSessionAMD{nullptr};
#endif
#if defined(VK_AMD_gpa_interface)
    PFN_vkGetGpaDeviceClockInfoAMD vkGetGpaDeviceClockInfoAMD{nullptr};
#endif
#if defined(VK_AMD_gpa_interface)
    PFN_vkGetGpaSessionResultsAMD vkGetGpaSessionResultsAMD{nullptr};
#endif
#if defined(VK_AMD_gpa_interface)
    PFN_vkGetGpaSessionStatusAMD vkGetGpaSessionStatusAMD{nullptr};
#endif
#if defined(VK_AMD_gpa_interface)
    PFN_vkResetGpaSessionAMD vkResetGpaSessionAMD{nullptr};
#endif
#if defined(VK_AMD_gpa_interface)
    PFN_vkSetGpaDeviceClockModeAMD vkSetGpaDeviceClockModeAMD{nullptr};
#endif
#if defined(VK_AMD_shader_info)
    PFN_vkGetShaderInfoAMD vkGetShaderInfoAMD{nullptr};
#endif
#if defined(VK_ARM_data_graph)
    PFN_vkBindDataGraphPipelineSessionMemoryARM vkBindDataGraphPipelineSessionMemoryARM{nullptr};
#endif
#if defined(VK_ARM_data_graph)
    PFN_vkCmdDispatchDataGraphARM vkCmdDispatchDataGraphARM{nullptr};
#endif
#if defined(VK_ARM_data_graph)
    PFN_vkCreateDataGraphPipelineSessionARM vkCreateDataGraphPipelineSessionARM{nullptr};
#endif
#if defined(VK_ARM_data_graph)
    PFN_vkCreateDataGraphPipelinesARM vkCreateDataGraphPipelinesARM{nullptr};
#endif
#if defined(VK_ARM_data_graph)
    PFN_vkDestroyDataGraphPipelineSessionARM vkDestroyDataGraphPipelineSessionARM{nullptr};
#endif
#if defined(VK_ARM_data_graph)
    PFN_vkGetDataGraphPipelineAvailablePropertiesARM vkGetDataGraphPipelineAvailablePropertiesARM{nullptr};
#endif
#if defined(VK_ARM_data_graph)
    PFN_vkGetDataGraphPipelinePropertiesARM vkGetDataGraphPipelinePropertiesARM{nullptr};
#endif
#if defined(VK_ARM_data_graph)
    PFN_vkGetDataGraphPipelineSessionBindPointRequirementsARM vkGetDataGraphPipelineSessionBindPointRequirementsARM{nullptr};
#endif
#if defined(VK_ARM_data_graph)
    PFN_vkGetDataGraphPipelineSessionMemoryRequirementsARM vkGetDataGraphPipelineSessionMemoryRequirementsARM{nullptr};
#endif
#if defined(VK_ARM_scheduling_controls) && (VK_HEADER_VERSION > 275)
    PFN_vkCmdSetDispatchParametersARM vkCmdSetDispatchParametersARM{nullptr};
#endif
#if defined(VK_ARM_shader_instrumentation)
    PFN_vkClearShaderInstrumentationMetricsARM vkClearShaderInstrumentationMetricsARM{nullptr};
#endif
#if defined(VK_ARM_shader_instrumentation)
    PFN_vkCmdBeginShaderInstrumentationARM vkCmdBeginShaderInstrumentationARM{nullptr};
#endif
#if defined(VK_ARM_shader_instrumentation)
    PFN_vkCmdEndShaderInstrumentationARM vkCmdEndShaderInstrumentationARM{nullptr};
#endif
#if defined(VK_ARM_shader_instrumentation)
    PFN_vkCreateShaderInstrumentationARM vkCreateShaderInstrumentationARM{nullptr};
#endif
#if defined(VK_ARM_shader_instrumentation)
    PFN_vkDestroyShaderInstrumentationARM vkDestroyShaderInstrumentationARM{nullptr};
#endif
#if defined(VK_ARM_shader_instrumentation)
    PFN_vkGetShaderInstrumentationValuesARM vkGetShaderInstrumentationValuesARM{nullptr};
#endif
#if defined(VK_ARM_tensors)
    PFN_vkBindTensorMemoryARM vkBindTensorMemoryARM{nullptr};
#endif
#if defined(VK_ARM_tensors)
    PFN_vkCmdCopyTensorARM vkCmdCopyTensorARM{nullptr};
#endif
#if defined(VK_ARM_tensors)
    PFN_vkCreateTensorARM vkCreateTensorARM{nullptr};
#endif
#if defined(VK_ARM_tensors)
    PFN_vkCreateTensorViewARM vkCreateTensorViewARM{nullptr};
#endif
#if defined(VK_ARM_tensors)
    PFN_vkDestroyTensorARM vkDestroyTensorARM{nullptr};
#endif
#if defined(VK_ARM_tensors)
    PFN_vkDestroyTensorViewARM vkDestroyTensorViewARM{nullptr};
#endif
#if defined(VK_ARM_tensors)
    PFN_vkGetDeviceTensorMemoryRequirementsARM vkGetDeviceTensorMemoryRequirementsARM{nullptr};
#endif
#if defined(VK_ARM_tensors)
    PFN_vkGetTensorMemoryRequirementsARM vkGetTensorMemoryRequirementsARM{nullptr};
#endif
#if defined(VK_ARM_tensors)
    PFN_vkGetTensorOpaqueCaptureDescriptorDataARM vkGetTensorOpaqueCaptureDescriptorDataARM{nullptr};
#endif
#if defined(VK_ARM_tensors)
    PFN_vkGetTensorViewOpaqueCaptureDescriptorDataARM vkGetTensorViewOpaqueCaptureDescriptorDataARM{nullptr};
#endif
#if defined(VK_EXT_attachment_feedback_loop_dynamic_state)
    PFN_vkCmdSetAttachmentFeedbackLoopEnableEXT vkCmdSetAttachmentFeedbackLoopEnableEXT{nullptr};
#endif
#if defined(VK_EXT_color_write_enable)
    PFN_vkCmdSetColorWriteEnableEXT vkCmdSetColorWriteEnableEXT{nullptr};
#endif
#if defined(VK_EXT_conditional_rendering)
    PFN_vkCmdBeginConditionalRenderingEXT vkCmdBeginConditionalRenderingEXT{nullptr};
#endif
#if defined(VK_EXT_conditional_rendering)
    PFN_vkCmdEndConditionalRenderingEXT vkCmdEndConditionalRenderingEXT{nullptr};
#endif
#if defined(VK_EXT_custom_resolve)
    PFN_vkCmdBeginCustomResolveEXT vkCmdBeginCustomResolveEXT{nullptr};
#endif
#if defined(VK_EXT_debug_marker)
    PFN_vkCmdDebugMarkerBeginEXT vkCmdDebugMarkerBeginEXT{nullptr};
#endif
#if defined(VK_EXT_debug_marker)
    PFN_vkCmdDebugMarkerEndEXT vkCmdDebugMarkerEndEXT{nullptr};
#endif
#if defined(VK_EXT_debug_marker)
    PFN_vkCmdDebugMarkerInsertEXT vkCmdDebugMarkerInsertEXT{nullptr};
#endif
#if defined(VK_EXT_debug_marker)
    PFN_vkDebugMarkerSetObjectNameEXT vkDebugMarkerSetObjectNameEXT{nullptr};
#endif
#if defined(VK_EXT_debug_marker)
    PFN_vkDebugMarkerSetObjectTagEXT vkDebugMarkerSetObjectTagEXT{nullptr};
#endif
#if defined(VK_EXT_depth_bias_control)
    PFN_vkCmdSetDepthBias2EXT vkCmdSetDepthBias2EXT{nullptr};
#endif
#if defined(VK_EXT_depth_clamp_control)
    PFN_vkCmdSetDepthClampRangeEXT vkCmdSetDepthClampRangeEXT{nullptr};
#endif
#if defined(VK_EXT_descriptor_buffer)
    PFN_vkCmdBindDescriptorBufferEmbeddedSamplersEXT vkCmdBindDescriptorBufferEmbeddedSamplersEXT{nullptr};
#endif
#if defined(VK_EXT_descriptor_buffer)
    PFN_vkCmdBindDescriptorBuffersEXT vkCmdBindDescriptorBuffersEXT{nullptr};
#endif
#if defined(VK_EXT_descriptor_buffer)
    PFN_vkCmdSetDescriptorBufferOffsetsEXT vkCmdSetDescriptorBufferOffsetsEXT{nullptr};
#endif
#if defined(VK_EXT_descriptor_buffer)
    PFN_vkGetAccelerationStructureOpaqueCaptureDescriptorDataEXT vkGetAccelerationStructureOpaqueCaptureDescriptorDataEXT{nullptr};
#endif
#if defined(VK_EXT_descriptor_buffer)
    PFN_vkGetBufferOpaqueCaptureDescriptorDataEXT vkGetBufferOpaqueCaptureDescriptorDataEXT{nullptr};
#endif
#if defined(VK_EXT_descriptor_buffer)
    PFN_vkGetDescriptorEXT vkGetDescriptorEXT{nullptr};
#endif
#if defined(VK_EXT_descriptor_buffer)
    PFN_vkGetDescriptorSetLayoutBindingOffsetEXT vkGetDescriptorSetLayoutBindingOffsetEXT{nullptr};
#endif
#if defined(VK_EXT_descriptor_buffer)
    PFN_vkGetDescriptorSetLayoutSizeEXT vkGetDescriptorSetLayoutSizeEXT{nullptr};
#endif
#if defined(VK_EXT_descriptor_buffer)
    PFN_vkGetImageOpaqueCaptureDescriptorDataEXT vkGetImageOpaqueCaptureDescriptorDataEXT{nullptr};
#endif
#if defined(VK_EXT_descriptor_buffer)
    PFN_vkGetImageViewOpaqueCaptureDescriptorDataEXT vkGetImageViewOpaqueCaptureDescriptorDataEXT{nullptr};
#endif
#if defined(VK_EXT_descriptor_buffer)
    PFN_vkGetSamplerOpaqueCaptureDescriptorDataEXT vkGetSamplerOpaqueCaptureDescriptorDataEXT{nullptr};
#endif
#if defined(VK_EXT_descriptor_heap)
    PFN_vkCmdBindResourceHeapEXT vkCmdBindResourceHeapEXT{nullptr};
#endif
#if defined(VK_EXT_descriptor_heap)
    PFN_vkCmdBindSamplerHeapEXT vkCmdBindSamplerHeapEXT{nullptr};
#endif
#if defined(VK_EXT_descriptor_heap)
    PFN_vkCmdPushDataEXT vkCmdPushDataEXT{nullptr};
#endif
#if defined(VK_EXT_descriptor_heap)
    PFN_vkGetImageOpaqueCaptureDataEXT vkGetImageOpaqueCaptureDataEXT{nullptr};
#endif
#if defined(VK_EXT_descriptor_heap)
    PFN_vkGetTensorOpaqueCaptureDataARM vkGetTensorOpaqueCaptureDataARM{nullptr};
#endif
#if defined(VK_EXT_descriptor_heap)
    PFN_vkRegisterCustomBorderColorEXT vkRegisterCustomBorderColorEXT{nullptr};
#endif
#if defined(VK_EXT_descriptor_heap)
    PFN_vkUnregisterCustomBorderColorEXT vkUnregisterCustomBorderColorEXT{nullptr};
#endif
#if defined(VK_EXT_descriptor_heap)
    PFN_vkWriteResourceDescriptorsEXT vkWriteResourceDescriptorsEXT{nullptr};
#endif
#if defined(VK_EXT_descriptor_heap)
    PFN_vkWriteSamplerDescriptorsEXT vkWriteSamplerDescriptorsEXT{nullptr};
#endif
#if defined(VK_EXT_device_fault)
    PFN_vkGetDeviceFaultInfoEXT vkGetDeviceFaultInfoEXT{nullptr};
#endif
#if defined(VK_EXT_device_generated_commands)
    PFN_vkCmdExecuteGeneratedCommandsEXT vkCmdExecuteGeneratedCommandsEXT{nullptr};
#endif
#if defined(VK_EXT_device_generated_commands)
    PFN_vkCmdPreprocessGeneratedCommandsEXT vkCmdPreprocessGeneratedCommandsEXT{nullptr};
#endif
#if defined(VK_EXT_device_generated_commands)
    PFN_vkCreateIndirectCommandsLayoutEXT vkCreateIndirectCommandsLayoutEXT{nullptr};
#endif
#if defined(VK_EXT_device_generated_commands)
    PFN_vkCreateIndirectExecutionSetEXT vkCreateIndirectExecutionSetEXT{nullptr};
#endif
#if defined(VK_EXT_device_generated_commands)
    PFN_vkDestroyIndirectCommandsLayoutEXT vkDestroyIndirectCommandsLayoutEXT{nullptr};
#endif
#if defined(VK_EXT_device_generated_commands)
    PFN_vkDestroyIndirectExecutionSetEXT vkDestroyIndirectExecutionSetEXT{nullptr};
#endif
#if defined(VK_EXT_device_generated_commands)
    PFN_vkGetGeneratedCommandsMemoryRequirementsEXT vkGetGeneratedCommandsMemoryRequirementsEXT{nullptr};
#endif
#if defined(VK_EXT_device_generated_commands)
    PFN_vkUpdateIndirectExecutionSetPipelineEXT vkUpdateIndirectExecutionSetPipelineEXT{nullptr};
#endif
#if defined(VK_EXT_device_generated_commands)
    PFN_vkUpdateIndirectExecutionSetShaderEXT vkUpdateIndirectExecutionSetShaderEXT{nullptr};
#endif
#if defined(VK_EXT_discard_rectangles)
    PFN_vkCmdSetDiscardRectangleEXT vkCmdSetDiscardRectangleEXT{nullptr};
#endif
#if defined(VK_EXT_discard_rectangles)
    PFN_vkCmdSetDiscardRectangleEnableEXT vkCmdSetDiscardRectangleEnableEXT{nullptr};
#endif
#if defined(VK_EXT_discard_rectangles)
    PFN_vkCmdSetDiscardRectangleModeEXT vkCmdSetDiscardRectangleModeEXT{nullptr};
#endif
#if defined(VK_EXT_display_control)
    PFN_vkDisplayPowerControlEXT vkDisplayPowerControlEXT{nullptr};
#endif
#if defined(VK_EXT_display_control)
    PFN_vkGetSwapchainCounterEXT vkGetSwapchainCounterEXT{nullptr};
#endif
#if defined(VK_EXT_display_control)
    PFN_vkRegisterDeviceEventEXT vkRegisterDeviceEventEXT{nullptr};
#endif
#if defined(VK_EXT_display_control)
    PFN_vkRegisterDisplayEventEXT vkRegisterDisplayEventEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state2)
    PFN_vkCmdSetLogicOpEXT vkCmdSetLogicOpEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state2)
    PFN_vkCmdSetPatchControlPointsEXT vkCmdSetPatchControlPointsEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetAlphaToCoverageEnableEXT vkCmdSetAlphaToCoverageEnableEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetAlphaToOneEnableEXT vkCmdSetAlphaToOneEnableEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetColorBlendAdvancedEXT vkCmdSetColorBlendAdvancedEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetColorBlendEnableEXT vkCmdSetColorBlendEnableEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetColorBlendEquationEXT vkCmdSetColorBlendEquationEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetColorWriteMaskEXT vkCmdSetColorWriteMaskEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetConservativeRasterizationModeEXT vkCmdSetConservativeRasterizationModeEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetCoverageModulationModeNV vkCmdSetCoverageModulationModeNV{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetCoverageModulationTableEnableNV vkCmdSetCoverageModulationTableEnableNV{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetCoverageModulationTableNV vkCmdSetCoverageModulationTableNV{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetCoverageReductionModeNV vkCmdSetCoverageReductionModeNV{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetCoverageToColorEnableNV vkCmdSetCoverageToColorEnableNV{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetCoverageToColorLocationNV vkCmdSetCoverageToColorLocationNV{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetDepthClampEnableEXT vkCmdSetDepthClampEnableEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetDepthClipEnableEXT vkCmdSetDepthClipEnableEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetDepthClipNegativeOneToOneEXT vkCmdSetDepthClipNegativeOneToOneEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetExtraPrimitiveOverestimationSizeEXT vkCmdSetExtraPrimitiveOverestimationSizeEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetLineRasterizationModeEXT vkCmdSetLineRasterizationModeEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetLineStippleEnableEXT vkCmdSetLineStippleEnableEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetLogicOpEnableEXT vkCmdSetLogicOpEnableEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetPolygonModeEXT vkCmdSetPolygonModeEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetProvokingVertexModeEXT vkCmdSetProvokingVertexModeEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetRasterizationSamplesEXT vkCmdSetRasterizationSamplesEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetRasterizationStreamEXT vkCmdSetRasterizationStreamEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetRepresentativeFragmentTestEnableNV vkCmdSetRepresentativeFragmentTestEnableNV{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetSampleLocationsEnableEXT vkCmdSetSampleLocationsEnableEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetSampleMaskEXT vkCmdSetSampleMaskEXT{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetShadingRateImageEnableNV vkCmdSetShadingRateImageEnableNV{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetViewportSwizzleNV vkCmdSetViewportSwizzleNV{nullptr};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    PFN_vkCmdSetViewportWScalingEnableNV vkCmdSetViewportWScalingEnableNV{nullptr};
#endif
#if defined(VK_EXT_external_memory_host)
    PFN_vkGetMemoryHostPointerPropertiesEXT vkGetMemoryHostPointerPropertiesEXT{nullptr};
#endif
#if defined(VK_EXT_hdr_metadata)
    PFN_vkSetHdrMetadataEXT vkSetHdrMetadataEXT{nullptr};
#endif
#if defined(VK_EXT_image_drm_format_modifier)
    PFN_vkGetImageDrmFormatModifierPropertiesEXT vkGetImageDrmFormatModifierPropertiesEXT{nullptr};
#endif
#if defined(VK_EXT_memory_decompression)
    PFN_vkCmdDecompressMemoryEXT vkCmdDecompressMemoryEXT{nullptr};
#endif
#if defined(VK_EXT_memory_decompression)
    PFN_vkCmdDecompressMemoryIndirectCountEXT vkCmdDecompressMemoryIndirectCountEXT{nullptr};
#endif
#if defined(VK_EXT_mesh_shader)
    PFN_vkCmdDrawMeshTasksEXT vkCmdDrawMeshTasksEXT{nullptr};
#endif
#if defined(VK_EXT_mesh_shader)
    PFN_vkCmdDrawMeshTasksIndirectCountEXT vkCmdDrawMeshTasksIndirectCountEXT{nullptr};
#endif
#if defined(VK_EXT_mesh_shader)
    PFN_vkCmdDrawMeshTasksIndirectEXT vkCmdDrawMeshTasksIndirectEXT{nullptr};
#endif
#if defined(VK_EXT_multi_draw)
    PFN_vkCmdDrawMultiEXT vkCmdDrawMultiEXT{nullptr};
#endif
#if defined(VK_EXT_multi_draw)
    PFN_vkCmdDrawMultiIndexedEXT vkCmdDrawMultiIndexedEXT{nullptr};
#endif
#if defined(VK_EXT_opacity_micromap)
    PFN_vkBuildMicromapsEXT vkBuildMicromapsEXT{nullptr};
#endif
#if defined(VK_EXT_opacity_micromap)
    PFN_vkCmdBuildMicromapsEXT vkCmdBuildMicromapsEXT{nullptr};
#endif
#if defined(VK_EXT_opacity_micromap)
    PFN_vkCmdCopyMemoryToMicromapEXT vkCmdCopyMemoryToMicromapEXT{nullptr};
#endif
#if defined(VK_EXT_opacity_micromap)
    PFN_vkCmdCopyMicromapEXT vkCmdCopyMicromapEXT{nullptr};
#endif
#if defined(VK_EXT_opacity_micromap)
    PFN_vkCmdCopyMicromapToMemoryEXT vkCmdCopyMicromapToMemoryEXT{nullptr};
#endif
#if defined(VK_EXT_opacity_micromap)
    PFN_vkCmdWriteMicromapsPropertiesEXT vkCmdWriteMicromapsPropertiesEXT{nullptr};
#endif
#if defined(VK_EXT_opacity_micromap)
    PFN_vkCopyMemoryToMicromapEXT vkCopyMemoryToMicromapEXT{nullptr};
#endif
#if defined(VK_EXT_opacity_micromap)
    PFN_vkCopyMicromapEXT vkCopyMicromapEXT{nullptr};
#endif
#if defined(VK_EXT_opacity_micromap)
    PFN_vkCopyMicromapToMemoryEXT vkCopyMicromapToMemoryEXT{nullptr};
#endif
#if defined(VK_EXT_opacity_micromap)
    PFN_vkCreateMicromapEXT vkCreateMicromapEXT{nullptr};
#endif
#if defined(VK_EXT_opacity_micromap)
    PFN_vkDestroyMicromapEXT vkDestroyMicromapEXT{nullptr};
#endif
#if defined(VK_EXT_opacity_micromap)
    PFN_vkGetDeviceMicromapCompatibilityEXT vkGetDeviceMicromapCompatibilityEXT{nullptr};
#endif
#if defined(VK_EXT_opacity_micromap)
    PFN_vkGetMicromapBuildSizesEXT vkGetMicromapBuildSizesEXT{nullptr};
#endif
#if defined(VK_EXT_opacity_micromap)
    PFN_vkWriteMicromapsPropertiesEXT vkWriteMicromapsPropertiesEXT{nullptr};
#endif
#if defined(VK_EXT_pageable_device_local_memory)
    PFN_vkSetDeviceMemoryPriorityEXT vkSetDeviceMemoryPriorityEXT{nullptr};
#endif
#if defined(VK_EXT_pipeline_properties)
    PFN_vkGetPipelinePropertiesEXT vkGetPipelinePropertiesEXT{nullptr};
#endif
#if defined(VK_EXT_present_timing)
    PFN_vkGetPastPresentationTimingEXT vkGetPastPresentationTimingEXT{nullptr};
#endif
#if defined(VK_EXT_present_timing)
    PFN_vkGetSwapchainTimeDomainPropertiesEXT vkGetSwapchainTimeDomainPropertiesEXT{nullptr};
#endif
#if defined(VK_EXT_present_timing)
    PFN_vkGetSwapchainTimingPropertiesEXT vkGetSwapchainTimingPropertiesEXT{nullptr};
#endif
#if defined(VK_EXT_present_timing)
    PFN_vkSetSwapchainPresentTimingQueueSizeEXT vkSetSwapchainPresentTimingQueueSizeEXT{nullptr};
#endif
#if defined(VK_EXT_primitive_restart_index)
    PFN_vkCmdSetPrimitiveRestartIndexEXT vkCmdSetPrimitiveRestartIndexEXT{nullptr};
#endif
#if defined(VK_EXT_sample_locations)
    PFN_vkCmdSetSampleLocationsEXT vkCmdSetSampleLocationsEXT{nullptr};
#endif
#if defined(VK_EXT_shader_module_identifier)
    PFN_vkGetShaderModuleCreateInfoIdentifierEXT vkGetShaderModuleCreateInfoIdentifierEXT{nullptr};
#endif
#if defined(VK_EXT_shader_module_identifier)
    PFN_vkGetShaderModuleIdentifierEXT vkGetShaderModuleIdentifierEXT{nullptr};
#endif
#if defined(VK_EXT_shader_object)
    PFN_vkCmdBindShadersEXT vkCmdBindShadersEXT{nullptr};
#endif
#if defined(VK_EXT_shader_object)
    PFN_vkCmdSetTessellationDomainOriginEXT vkCmdSetTessellationDomainOriginEXT{nullptr};
#endif
#if defined(VK_EXT_shader_object)
    PFN_vkCreateShadersEXT vkCreateShadersEXT{nullptr};
#endif
#if defined(VK_EXT_shader_object)
    PFN_vkDestroyShaderEXT vkDestroyShaderEXT{nullptr};
#endif
#if defined(VK_EXT_shader_object)
    PFN_vkGetShaderBinaryDataEXT vkGetShaderBinaryDataEXT{nullptr};
#endif
#if defined(VK_EXT_transform_feedback)
    PFN_vkCmdBeginQueryIndexedEXT vkCmdBeginQueryIndexedEXT{nullptr};
#endif
#if defined(VK_EXT_transform_feedback)
    PFN_vkCmdBeginTransformFeedbackEXT vkCmdBeginTransformFeedbackEXT{nullptr};
#endif
#if defined(VK_EXT_transform_feedback)
    PFN_vkCmdBindTransformFeedbackBuffersEXT vkCmdBindTransformFeedbackBuffersEXT{nullptr};
#endif
#if defined(VK_EXT_transform_feedback)
    PFN_vkCmdDrawIndirectByteCountEXT vkCmdDrawIndirectByteCountEXT{nullptr};
#endif
#if defined(VK_EXT_transform_feedback)
    PFN_vkCmdEndQueryIndexedEXT vkCmdEndQueryIndexedEXT{nullptr};
#endif
#if defined(VK_EXT_transform_feedback)
    PFN_vkCmdEndTransformFeedbackEXT vkCmdEndTransformFeedbackEXT{nullptr};
#endif
#if defined(VK_EXT_validation_cache)
    PFN_vkCreateValidationCacheEXT vkCreateValidationCacheEXT{nullptr};
#endif
#if defined(VK_EXT_validation_cache)
    PFN_vkDestroyValidationCacheEXT vkDestroyValidationCacheEXT{nullptr};
#endif
#if defined(VK_EXT_validation_cache)
    PFN_vkGetValidationCacheDataEXT vkGetValidationCacheDataEXT{nullptr};
#endif
#if defined(VK_EXT_validation_cache)
    PFN_vkMergeValidationCachesEXT vkMergeValidationCachesEXT{nullptr};
#endif
#if defined(VK_EXT_vertex_input_dynamic_state)
    PFN_vkCmdSetVertexInputEXT vkCmdSetVertexInputEXT{nullptr};
#endif
#if defined(VK_GOOGLE_display_timing)
    PFN_vkGetPastPresentationTimingGOOGLE vkGetPastPresentationTimingGOOGLE{nullptr};
#endif
#if defined(VK_GOOGLE_display_timing)
    PFN_vkGetRefreshCycleDurationGOOGLE vkGetRefreshCycleDurationGOOGLE{nullptr};
#endif
#if defined(VK_HUAWEI_cluster_culling_shader)
    PFN_vkCmdDrawClusterHUAWEI vkCmdDrawClusterHUAWEI{nullptr};
#endif
#if defined(VK_HUAWEI_cluster_culling_shader)
    PFN_vkCmdDrawClusterIndirectHUAWEI vkCmdDrawClusterIndirectHUAWEI{nullptr};
#endif
#if defined(VK_HUAWEI_invocation_mask)
    PFN_vkCmdBindInvocationMaskHUAWEI vkCmdBindInvocationMaskHUAWEI{nullptr};
#endif
#if defined(VK_HUAWEI_subpass_shading)
    PFN_vkCmdSubpassShadingHUAWEI vkCmdSubpassShadingHUAWEI{nullptr};
#endif
#if defined(VK_HUAWEI_subpass_shading)
    PFN_vkGetDeviceSubpassShadingMaxWorkgroupSizeHUAWEI vkGetDeviceSubpassShadingMaxWorkgroupSizeHUAWEI{nullptr};
#endif
#if defined(VK_INTEL_performance_query)
    PFN_vkAcquirePerformanceConfigurationINTEL vkAcquirePerformanceConfigurationINTEL{nullptr};
#endif
#if defined(VK_INTEL_performance_query)
    PFN_vkCmdSetPerformanceMarkerINTEL vkCmdSetPerformanceMarkerINTEL{nullptr};
#endif
#if defined(VK_INTEL_performance_query)
    PFN_vkCmdSetPerformanceOverrideINTEL vkCmdSetPerformanceOverrideINTEL{nullptr};
#endif
#if defined(VK_INTEL_performance_query)
    PFN_vkCmdSetPerformanceStreamMarkerINTEL vkCmdSetPerformanceStreamMarkerINTEL{nullptr};
#endif
#if defined(VK_INTEL_performance_query)
    PFN_vkGetPerformanceParameterINTEL vkGetPerformanceParameterINTEL{nullptr};
#endif
#if defined(VK_INTEL_performance_query)
    PFN_vkInitializePerformanceApiINTEL vkInitializePerformanceApiINTEL{nullptr};
#endif
#if defined(VK_INTEL_performance_query)
    PFN_vkQueueSetPerformanceConfigurationINTEL vkQueueSetPerformanceConfigurationINTEL{nullptr};
#endif
#if defined(VK_INTEL_performance_query)
    PFN_vkReleasePerformanceConfigurationINTEL vkReleasePerformanceConfigurationINTEL{nullptr};
#endif
#if defined(VK_INTEL_performance_query)
    PFN_vkUninitializePerformanceApiINTEL vkUninitializePerformanceApiINTEL{nullptr};
#endif
#if defined(VK_KHR_acceleration_structure)
    PFN_vkBuildAccelerationStructuresKHR vkBuildAccelerationStructuresKHR{nullptr};
#endif
#if defined(VK_KHR_acceleration_structure)
    PFN_vkCmdBuildAccelerationStructuresIndirectKHR vkCmdBuildAccelerationStructuresIndirectKHR{nullptr};
#endif
#if defined(VK_KHR_acceleration_structure)
    PFN_vkCmdBuildAccelerationStructuresKHR vkCmdBuildAccelerationStructuresKHR{nullptr};
#endif
#if defined(VK_KHR_acceleration_structure)
    PFN_vkCmdCopyAccelerationStructureKHR vkCmdCopyAccelerationStructureKHR{nullptr};
#endif
#if defined(VK_KHR_acceleration_structure)
    PFN_vkCmdCopyAccelerationStructureToMemoryKHR vkCmdCopyAccelerationStructureToMemoryKHR{nullptr};
#endif
#if defined(VK_KHR_acceleration_structure)
    PFN_vkCmdCopyMemoryToAccelerationStructureKHR vkCmdCopyMemoryToAccelerationStructureKHR{nullptr};
#endif
#if defined(VK_KHR_acceleration_structure)
    PFN_vkCmdWriteAccelerationStructuresPropertiesKHR vkCmdWriteAccelerationStructuresPropertiesKHR{nullptr};
#endif
#if defined(VK_KHR_acceleration_structure)
    PFN_vkCopyAccelerationStructureKHR vkCopyAccelerationStructureKHR{nullptr};
#endif
#if defined(VK_KHR_acceleration_structure)
    PFN_vkCopyAccelerationStructureToMemoryKHR vkCopyAccelerationStructureToMemoryKHR{nullptr};
#endif
#if defined(VK_KHR_acceleration_structure)
    PFN_vkCopyMemoryToAccelerationStructureKHR vkCopyMemoryToAccelerationStructureKHR{nullptr};
#endif
#if defined(VK_KHR_acceleration_structure)
    PFN_vkCreateAccelerationStructureKHR vkCreateAccelerationStructureKHR{nullptr};
#endif
#if defined(VK_KHR_acceleration_structure)
    PFN_vkDestroyAccelerationStructureKHR vkDestroyAccelerationStructureKHR{nullptr};
#endif
#if defined(VK_KHR_acceleration_structure)
    PFN_vkGetAccelerationStructureBuildSizesKHR vkGetAccelerationStructureBuildSizesKHR{nullptr};
#endif
#if defined(VK_KHR_acceleration_structure)
    PFN_vkGetAccelerationStructureDeviceAddressKHR vkGetAccelerationStructureDeviceAddressKHR{nullptr};
#endif
#if defined(VK_KHR_acceleration_structure)
    PFN_vkGetDeviceAccelerationStructureCompatibilityKHR vkGetDeviceAccelerationStructureCompatibilityKHR{nullptr};
#endif
#if defined(VK_KHR_acceleration_structure)
    PFN_vkWriteAccelerationStructuresPropertiesKHR vkWriteAccelerationStructuresPropertiesKHR{nullptr};
#endif
#if defined(VK_KHR_calibrated_timestamps)
    PFN_vkGetCalibratedTimestampsKHR vkGetCalibratedTimestampsKHR{nullptr};
#endif
#if defined(VK_KHR_copy_memory_indirect)
    PFN_vkCmdCopyMemoryIndirectKHR vkCmdCopyMemoryIndirectKHR{nullptr};
#endif
#if defined(VK_KHR_copy_memory_indirect)
    PFN_vkCmdCopyMemoryToImageIndirectKHR vkCmdCopyMemoryToImageIndirectKHR{nullptr};
#endif
#if defined(VK_KHR_deferred_host_operations)
    PFN_vkCreateDeferredOperationKHR vkCreateDeferredOperationKHR{nullptr};
#endif
#if defined(VK_KHR_deferred_host_operations)
    PFN_vkDeferredOperationJoinKHR vkDeferredOperationJoinKHR{nullptr};
#endif
#if defined(VK_KHR_deferred_host_operations)
    PFN_vkDestroyDeferredOperationKHR vkDestroyDeferredOperationKHR{nullptr};
#endif
#if defined(VK_KHR_deferred_host_operations)
    PFN_vkGetDeferredOperationMaxConcurrencyKHR vkGetDeferredOperationMaxConcurrencyKHR{nullptr};
#endif
#if defined(VK_KHR_deferred_host_operations)
    PFN_vkGetDeferredOperationResultKHR vkGetDeferredOperationResultKHR{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCmdBeginConditionalRendering2EXT vkCmdBeginConditionalRendering2EXT{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCmdBeginTransformFeedback2EXT vkCmdBeginTransformFeedback2EXT{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCmdBindIndexBuffer3KHR vkCmdBindIndexBuffer3KHR{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCmdBindTransformFeedbackBuffers2EXT vkCmdBindTransformFeedbackBuffers2EXT{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCmdBindVertexBuffers3KHR vkCmdBindVertexBuffers3KHR{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCmdCopyImageToMemoryKHR vkCmdCopyImageToMemoryKHR{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCmdCopyMemoryKHR vkCmdCopyMemoryKHR{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCmdCopyMemoryToImageKHR vkCmdCopyMemoryToImageKHR{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCmdCopyQueryPoolResultsToMemoryKHR vkCmdCopyQueryPoolResultsToMemoryKHR{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCmdDispatchIndirect2KHR vkCmdDispatchIndirect2KHR{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCmdDrawIndexedIndirect2KHR vkCmdDrawIndexedIndirect2KHR{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCmdDrawIndexedIndirectCount2KHR vkCmdDrawIndexedIndirectCount2KHR{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCmdDrawIndirect2KHR vkCmdDrawIndirect2KHR{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCmdDrawIndirectByteCount2EXT vkCmdDrawIndirectByteCount2EXT{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCmdDrawIndirectCount2KHR vkCmdDrawIndirectCount2KHR{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCmdDrawMeshTasksIndirect2EXT vkCmdDrawMeshTasksIndirect2EXT{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCmdDrawMeshTasksIndirectCount2EXT vkCmdDrawMeshTasksIndirectCount2EXT{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCmdEndTransformFeedback2EXT vkCmdEndTransformFeedback2EXT{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCmdFillMemoryKHR vkCmdFillMemoryKHR{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCmdUpdateMemoryKHR vkCmdUpdateMemoryKHR{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCmdWriteMarkerToMemoryAMD vkCmdWriteMarkerToMemoryAMD{nullptr};
#endif
#if defined(VK_KHR_device_address_commands)
    PFN_vkCreateAccelerationStructure2KHR vkCreateAccelerationStructure2KHR{nullptr};
#endif
#if defined(VK_KHR_device_fault)
    PFN_vkGetDeviceFaultDebugInfoKHR vkGetDeviceFaultDebugInfoKHR{nullptr};
#endif
#if defined(VK_KHR_device_fault)
    PFN_vkGetDeviceFaultReportsKHR vkGetDeviceFaultReportsKHR{nullptr};
#endif
#if defined(VK_KHR_display_swapchain)
    PFN_vkCreateSharedSwapchainsKHR vkCreateSharedSwapchainsKHR{nullptr};
#endif
#if defined(VK_KHR_external_fence_fd)
    PFN_vkGetFenceFdKHR vkGetFenceFdKHR{nullptr};
#endif
#if defined(VK_KHR_external_fence_fd)
    PFN_vkImportFenceFdKHR vkImportFenceFdKHR{nullptr};
#endif
#if defined(VK_KHR_external_memory_fd)
    PFN_vkGetMemoryFdKHR vkGetMemoryFdKHR{nullptr};
#endif
#if defined(VK_KHR_external_memory_fd)
    PFN_vkGetMemoryFdPropertiesKHR vkGetMemoryFdPropertiesKHR{nullptr};
#endif
#if defined(VK_KHR_external_semaphore_fd)
    PFN_vkGetSemaphoreFdKHR vkGetSemaphoreFdKHR{nullptr};
#endif
#if defined(VK_KHR_external_semaphore_fd)
    PFN_vkImportSemaphoreFdKHR vkImportSemaphoreFdKHR{nullptr};
#endif
#if defined(VK_KHR_fragment_shading_rate)
    PFN_vkCmdSetFragmentShadingRateKHR vkCmdSetFragmentShadingRateKHR{nullptr};
#endif
#if defined(VK_KHR_maintenance10)
    PFN_vkCmdEndRendering2KHR vkCmdEndRendering2KHR{nullptr};
#endif
#if defined(VK_KHR_maintenance6)
    PFN_vkCmdBindDescriptorBufferEmbeddedSamplers2EXT vkCmdBindDescriptorBufferEmbeddedSamplers2EXT{nullptr};
#endif
#if defined(VK_KHR_maintenance6)
    PFN_vkCmdSetDescriptorBufferOffsets2EXT vkCmdSetDescriptorBufferOffsets2EXT{nullptr};
#endif
#if defined(VK_KHR_performance_query)
    PFN_vkAcquireProfilingLockKHR vkAcquireProfilingLockKHR{nullptr};
#endif
#if defined(VK_KHR_performance_query)
    PFN_vkReleaseProfilingLockKHR vkReleaseProfilingLockKHR{nullptr};
#endif
#if defined(VK_KHR_pipeline_binary)
    PFN_vkCreatePipelineBinariesKHR vkCreatePipelineBinariesKHR{nullptr};
#endif
#if defined(VK_KHR_pipeline_binary)
    PFN_vkDestroyPipelineBinaryKHR vkDestroyPipelineBinaryKHR{nullptr};
#endif
#if defined(VK_KHR_pipeline_binary)
    PFN_vkGetPipelineBinaryDataKHR vkGetPipelineBinaryDataKHR{nullptr};
#endif
#if defined(VK_KHR_pipeline_binary)
    PFN_vkGetPipelineKeyKHR vkGetPipelineKeyKHR{nullptr};
#endif
#if defined(VK_KHR_pipeline_binary)
    PFN_vkReleaseCapturedPipelineDataKHR vkReleaseCapturedPipelineDataKHR{nullptr};
#endif
#if defined(VK_KHR_pipeline_executable_properties)
    PFN_vkGetPipelineExecutableInternalRepresentationsKHR vkGetPipelineExecutableInternalRepresentationsKHR{nullptr};
#endif
#if defined(VK_KHR_pipeline_executable_properties)
    PFN_vkGetPipelineExecutablePropertiesKHR vkGetPipelineExecutablePropertiesKHR{nullptr};
#endif
#if defined(VK_KHR_pipeline_executable_properties)
    PFN_vkGetPipelineExecutableStatisticsKHR vkGetPipelineExecutableStatisticsKHR{nullptr};
#endif
#if defined(VK_KHR_present_wait)
    PFN_vkWaitForPresentKHR vkWaitForPresentKHR{nullptr};
#endif
#if defined(VK_KHR_present_wait2)
    PFN_vkWaitForPresent2KHR vkWaitForPresent2KHR{nullptr};
#endif
#if defined(VK_KHR_ray_tracing_maintenance1)
    PFN_vkCmdTraceRaysIndirect2KHR vkCmdTraceRaysIndirect2KHR{nullptr};
#endif
#if defined(VK_KHR_ray_tracing_pipeline)
    PFN_vkCmdSetRayTracingPipelineStackSizeKHR vkCmdSetRayTracingPipelineStackSizeKHR{nullptr};
#endif
#if defined(VK_KHR_ray_tracing_pipeline)
    PFN_vkCmdTraceRaysIndirectKHR vkCmdTraceRaysIndirectKHR{nullptr};
#endif
#if defined(VK_KHR_ray_tracing_pipeline)
    PFN_vkCmdTraceRaysKHR vkCmdTraceRaysKHR{nullptr};
#endif
#if defined(VK_KHR_ray_tracing_pipeline)
    PFN_vkCreateRayTracingPipelinesKHR vkCreateRayTracingPipelinesKHR{nullptr};
#endif
#if defined(VK_KHR_ray_tracing_pipeline)
    PFN_vkGetRayTracingCaptureReplayShaderGroupHandlesKHR vkGetRayTracingCaptureReplayShaderGroupHandlesKHR{nullptr};
#endif
#if defined(VK_KHR_ray_tracing_pipeline)
    PFN_vkGetRayTracingShaderGroupHandlesKHR vkGetRayTracingShaderGroupHandlesKHR{nullptr};
#endif
#if defined(VK_KHR_ray_tracing_pipeline)
    PFN_vkGetRayTracingShaderGroupStackSizeKHR vkGetRayTracingShaderGroupStackSizeKHR{nullptr};
#endif
#if defined(VK_KHR_shared_presentable_image)
    PFN_vkGetSwapchainStatusKHR vkGetSwapchainStatusKHR{nullptr};
#endif
#if defined(VK_KHR_swapchain)
    PFN_vkAcquireNextImage2KHR vkAcquireNextImage2KHR{nullptr};
#endif
#if defined(VK_KHR_swapchain)
    PFN_vkAcquireNextImageKHR vkAcquireNextImageKHR{nullptr};
#endif
#if defined(VK_KHR_swapchain)
    PFN_vkCreateSwapchainKHR vkCreateSwapchainKHR{nullptr};
#endif
#if defined(VK_KHR_swapchain)
    PFN_vkDestroySwapchainKHR vkDestroySwapchainKHR{nullptr};
#endif
#if defined(VK_KHR_swapchain)
    PFN_vkGetDeviceGroupPresentCapabilitiesKHR vkGetDeviceGroupPresentCapabilitiesKHR{nullptr};
#endif
#if defined(VK_KHR_swapchain)
    PFN_vkGetDeviceGroupSurfacePresentModesKHR vkGetDeviceGroupSurfacePresentModesKHR{nullptr};
#endif
#if defined(VK_KHR_swapchain)
    PFN_vkGetSwapchainImagesKHR vkGetSwapchainImagesKHR{nullptr};
#endif
#if defined(VK_KHR_swapchain)
    PFN_vkQueuePresentKHR vkQueuePresentKHR{nullptr};
#endif
#if defined(VK_KHR_swapchain_maintenance1)
    PFN_vkReleaseSwapchainImagesKHR vkReleaseSwapchainImagesKHR{nullptr};
#endif
#if defined(VK_KHR_video_decode_queue)
    PFN_vkCmdDecodeVideoKHR vkCmdDecodeVideoKHR{nullptr};
#endif
#if defined(VK_KHR_video_encode_queue)
    PFN_vkCmdEncodeVideoKHR vkCmdEncodeVideoKHR{nullptr};
#endif
#if defined(VK_KHR_video_encode_queue)
    PFN_vkGetEncodedVideoSessionParametersKHR vkGetEncodedVideoSessionParametersKHR{nullptr};
#endif
#if defined(VK_KHR_video_queue)
    PFN_vkBindVideoSessionMemoryKHR vkBindVideoSessionMemoryKHR{nullptr};
#endif
#if defined(VK_KHR_video_queue)
    PFN_vkCmdBeginVideoCodingKHR vkCmdBeginVideoCodingKHR{nullptr};
#endif
#if defined(VK_KHR_video_queue)
    PFN_vkCmdControlVideoCodingKHR vkCmdControlVideoCodingKHR{nullptr};
#endif
#if defined(VK_KHR_video_queue)
    PFN_vkCmdEndVideoCodingKHR vkCmdEndVideoCodingKHR{nullptr};
#endif
#if defined(VK_KHR_video_queue)
    PFN_vkCreateVideoSessionKHR vkCreateVideoSessionKHR{nullptr};
#endif
#if defined(VK_KHR_video_queue)
    PFN_vkCreateVideoSessionParametersKHR vkCreateVideoSessionParametersKHR{nullptr};
#endif
#if defined(VK_KHR_video_queue)
    PFN_vkDestroyVideoSessionKHR vkDestroyVideoSessionKHR{nullptr};
#endif
#if defined(VK_KHR_video_queue)
    PFN_vkDestroyVideoSessionParametersKHR vkDestroyVideoSessionParametersKHR{nullptr};
#endif
#if defined(VK_KHR_video_queue)
    PFN_vkGetVideoSessionMemoryRequirementsKHR vkGetVideoSessionMemoryRequirementsKHR{nullptr};
#endif
#if defined(VK_KHR_video_queue)
    PFN_vkUpdateVideoSessionParametersKHR vkUpdateVideoSessionParametersKHR{nullptr};
#endif
#if defined(VK_NVX_binary_import)
    PFN_vkCmdCuLaunchKernelNVX vkCmdCuLaunchKernelNVX{nullptr};
#endif
#if defined(VK_NVX_binary_import)
    PFN_vkCreateCuFunctionNVX vkCreateCuFunctionNVX{nullptr};
#endif
#if defined(VK_NVX_binary_import)
    PFN_vkCreateCuModuleNVX vkCreateCuModuleNVX{nullptr};
#endif
#if defined(VK_NVX_binary_import)
    PFN_vkDestroyCuFunctionNVX vkDestroyCuFunctionNVX{nullptr};
#endif
#if defined(VK_NVX_binary_import)
    PFN_vkDestroyCuModuleNVX vkDestroyCuModuleNVX{nullptr};
#endif
#if defined(VK_NVX_image_view_handle) && (VK_HEADER_VERSION > 275)
    PFN_vkGetDeviceCombinedImageSamplerIndexNVX vkGetDeviceCombinedImageSamplerIndexNVX{nullptr};
#endif
#if defined(VK_NVX_image_view_handle)
    PFN_vkGetImageViewAddressNVX vkGetImageViewAddressNVX{nullptr};
#endif
#if defined(VK_NVX_image_view_handle) && (VK_HEADER_VERSION > 275)
    PFN_vkGetImageViewHandle64NVX vkGetImageViewHandle64NVX{nullptr};
#endif
#if defined(VK_NVX_image_view_handle) && (VK_HEADER_VERSION > 275)
    PFN_vkGetImageViewHandleNVX vkGetImageViewHandleNVX{nullptr};
#endif
#if defined(VK_NV_clip_space_w_scaling)
    PFN_vkCmdSetViewportWScalingNV vkCmdSetViewportWScalingNV{nullptr};
#endif
#if defined(VK_NV_cluster_acceleration_structure)
    PFN_vkCmdBuildClusterAccelerationStructureIndirectNV vkCmdBuildClusterAccelerationStructureIndirectNV{nullptr};
#endif
#if defined(VK_NV_cluster_acceleration_structure)
    PFN_vkGetClusterAccelerationStructureBuildSizesNV vkGetClusterAccelerationStructureBuildSizesNV{nullptr};
#endif
#if defined(VK_NV_compute_occupancy_priority)
    PFN_vkCmdSetComputeOccupancyPriorityNV vkCmdSetComputeOccupancyPriorityNV{nullptr};
#endif
#if defined(VK_NV_cooperative_vector)
    PFN_vkCmdConvertCooperativeVectorMatrixNV vkCmdConvertCooperativeVectorMatrixNV{nullptr};
#endif
#if defined(VK_NV_cooperative_vector)
    PFN_vkConvertCooperativeVectorMatrixNV vkConvertCooperativeVectorMatrixNV{nullptr};
#endif
#if defined(VK_NV_copy_memory_indirect)
    PFN_vkCmdCopyMemoryIndirectNV vkCmdCopyMemoryIndirectNV{nullptr};
#endif
#if defined(VK_NV_copy_memory_indirect)
    PFN_vkCmdCopyMemoryToImageIndirectNV vkCmdCopyMemoryToImageIndirectNV{nullptr};
#endif
#if defined(VK_NV_device_diagnostic_checkpoints)
    PFN_vkCmdSetCheckpointNV vkCmdSetCheckpointNV{nullptr};
#endif
#if defined(VK_NV_device_diagnostic_checkpoints)
    PFN_vkGetQueueCheckpointData2NV vkGetQueueCheckpointData2NV{nullptr};
#endif
#if defined(VK_NV_device_diagnostic_checkpoints)
    PFN_vkGetQueueCheckpointDataNV vkGetQueueCheckpointDataNV{nullptr};
#endif
#if defined(VK_NV_device_generated_commands)
    PFN_vkCmdBindPipelineShaderGroupNV vkCmdBindPipelineShaderGroupNV{nullptr};
#endif
#if defined(VK_NV_device_generated_commands)
    PFN_vkCmdExecuteGeneratedCommandsNV vkCmdExecuteGeneratedCommandsNV{nullptr};
#endif
#if defined(VK_NV_device_generated_commands)
    PFN_vkCmdPreprocessGeneratedCommandsNV vkCmdPreprocessGeneratedCommandsNV{nullptr};
#endif
#if defined(VK_NV_device_generated_commands)
    PFN_vkCreateIndirectCommandsLayoutNV vkCreateIndirectCommandsLayoutNV{nullptr};
#endif
#if defined(VK_NV_device_generated_commands)
    PFN_vkDestroyIndirectCommandsLayoutNV vkDestroyIndirectCommandsLayoutNV{nullptr};
#endif
#if defined(VK_NV_device_generated_commands)
    PFN_vkGetGeneratedCommandsMemoryRequirementsNV vkGetGeneratedCommandsMemoryRequirementsNV{nullptr};
#endif
#if defined(VK_NV_device_generated_commands_compute)
    PFN_vkCmdUpdatePipelineIndirectBufferNV vkCmdUpdatePipelineIndirectBufferNV{nullptr};
#endif
#if defined(VK_NV_device_generated_commands_compute)
    PFN_vkGetPipelineIndirectDeviceAddressNV vkGetPipelineIndirectDeviceAddressNV{nullptr};
#endif
#if defined(VK_NV_device_generated_commands_compute)
    PFN_vkGetPipelineIndirectMemoryRequirementsNV vkGetPipelineIndirectMemoryRequirementsNV{nullptr};
#endif
#if defined(VK_NV_external_compute_queue)
    PFN_vkCreateExternalComputeQueueNV vkCreateExternalComputeQueueNV{nullptr};
#endif
#if defined(VK_NV_external_compute_queue)
    PFN_vkDestroyExternalComputeQueueNV vkDestroyExternalComputeQueueNV{nullptr};
#endif
#if defined(VK_NV_external_memory_rdma)
    PFN_vkGetMemoryRemoteAddressNV vkGetMemoryRemoteAddressNV{nullptr};
#endif
#if defined(VK_NV_fragment_shading_rate_enums)
    PFN_vkCmdSetFragmentShadingRateEnumNV vkCmdSetFragmentShadingRateEnumNV{nullptr};
#endif
#if defined(VK_NV_low_latency) && (VK_HEADER_VERSION > 275)
    PFN_vkGetLatencyTimingsLegacyNV vkGetLatencyTimingsLegacyNV{nullptr};
#endif
#if defined(VK_NV_low_latency) && (VK_HEADER_VERSION > 275)
    PFN_vkGetSleepStatusLegacyNV vkGetSleepStatusLegacyNV{nullptr};
#endif
#if defined(VK_NV_low_latency) && (VK_HEADER_VERSION > 275)
    PFN_vkLatencySleepLegacyNV vkLatencySleepLegacyNV{nullptr};
#endif
#if defined(VK_NV_low_latency) && (VK_HEADER_VERSION > 275)
    PFN_vkQueueNotifyOutOfBandLegacyNV vkQueueNotifyOutOfBandLegacyNV{nullptr};
#endif
#if defined(VK_NV_low_latency) && (VK_HEADER_VERSION > 275)
    PFN_vkSetLatencyMarkerLegacyNV vkSetLatencyMarkerLegacyNV{nullptr};
#endif
#if defined(VK_NV_low_latency) && (VK_HEADER_VERSION > 275)
    PFN_vkSetLatencySleepModeLegacyNV vkSetLatencySleepModeLegacyNV{nullptr};
#endif
#if defined(VK_NV_low_latency) && (VK_HEADER_VERSION > 275)
    PFN_vkShutdownLatencyDeviceLegacyNV vkShutdownLatencyDeviceLegacyNV{nullptr};
#endif
#if defined(VK_NV_low_latency2) && (VK_HEADER_VERSION > 275)
    PFN_vkGetLatencyTimingsNV vkGetLatencyTimingsNV{nullptr};
#endif
#if defined(VK_NV_low_latency2) && (VK_HEADER_VERSION > 275)
    PFN_vkLatencySleepNV vkLatencySleepNV{nullptr};
#endif
#if defined(VK_NV_low_latency2) && (VK_HEADER_VERSION > 275)
    PFN_vkQueueNotifyOutOfBandNV vkQueueNotifyOutOfBandNV{nullptr};
#endif
#if defined(VK_NV_low_latency2) && (VK_HEADER_VERSION > 275)
    PFN_vkSetLatencyMarkerNV vkSetLatencyMarkerNV{nullptr};
#endif
#if defined(VK_NV_low_latency2) && (VK_HEADER_VERSION > 275)
    PFN_vkSetLatencySleepModeNV vkSetLatencySleepModeNV{nullptr};
#endif
#if defined(VK_NV_memory_decompression)
    PFN_vkCmdDecompressMemoryIndirectCountNV vkCmdDecompressMemoryIndirectCountNV{nullptr};
#endif
#if defined(VK_NV_memory_decompression)
    PFN_vkCmdDecompressMemoryNV vkCmdDecompressMemoryNV{nullptr};
#endif
#if defined(VK_NV_mesh_shader)
    PFN_vkCmdDrawMeshTasksIndirectCountNV vkCmdDrawMeshTasksIndirectCountNV{nullptr};
#endif
#if defined(VK_NV_mesh_shader)
    PFN_vkCmdDrawMeshTasksIndirectNV vkCmdDrawMeshTasksIndirectNV{nullptr};
#endif
#if defined(VK_NV_mesh_shader)
    PFN_vkCmdDrawMeshTasksNV vkCmdDrawMeshTasksNV{nullptr};
#endif
#if defined(VK_NV_optical_flow)
    PFN_vkBindOpticalFlowSessionImageNV vkBindOpticalFlowSessionImageNV{nullptr};
#endif
#if defined(VK_NV_optical_flow)
    PFN_vkCmdOpticalFlowExecuteNV vkCmdOpticalFlowExecuteNV{nullptr};
#endif
#if defined(VK_NV_optical_flow)
    PFN_vkCreateOpticalFlowSessionNV vkCreateOpticalFlowSessionNV{nullptr};
#endif
#if defined(VK_NV_optical_flow)
    PFN_vkDestroyOpticalFlowSessionNV vkDestroyOpticalFlowSessionNV{nullptr};
#endif
#if defined(VK_NV_partitioned_acceleration_structure)
    PFN_vkCmdBuildPartitionedAccelerationStructuresNV vkCmdBuildPartitionedAccelerationStructuresNV{nullptr};
#endif
#if defined(VK_NV_partitioned_acceleration_structure)
    PFN_vkGetPartitionedAccelerationStructuresBuildSizesNV vkGetPartitionedAccelerationStructuresBuildSizesNV{nullptr};
#endif
#if defined(VK_NV_ray_tracing)
    PFN_vkBindAccelerationStructureMemoryNV vkBindAccelerationStructureMemoryNV{nullptr};
#endif
#if defined(VK_NV_ray_tracing)
    PFN_vkCmdBuildAccelerationStructureNV vkCmdBuildAccelerationStructureNV{nullptr};
#endif
#if defined(VK_NV_ray_tracing)
    PFN_vkCmdCopyAccelerationStructureNV vkCmdCopyAccelerationStructureNV{nullptr};
#endif
#if defined(VK_NV_ray_tracing)
    PFN_vkCmdTraceRaysNV vkCmdTraceRaysNV{nullptr};
#endif
#if defined(VK_NV_ray_tracing)
    PFN_vkCmdWriteAccelerationStructuresPropertiesNV vkCmdWriteAccelerationStructuresPropertiesNV{nullptr};
#endif
#if defined(VK_NV_ray_tracing)
    PFN_vkCompileDeferredNV vkCompileDeferredNV{nullptr};
#endif
#if defined(VK_NV_ray_tracing)
    PFN_vkCreateAccelerationStructureNV vkCreateAccelerationStructureNV{nullptr};
#endif
#if defined(VK_NV_ray_tracing)
    PFN_vkCreateRayTracingPipelinesNV vkCreateRayTracingPipelinesNV{nullptr};
#endif
#if defined(VK_NV_ray_tracing)
    PFN_vkDestroyAccelerationStructureNV vkDestroyAccelerationStructureNV{nullptr};
#endif
#if defined(VK_NV_ray_tracing)
    PFN_vkGetAccelerationStructureHandleNV vkGetAccelerationStructureHandleNV{nullptr};
#endif
#if defined(VK_NV_ray_tracing)
    PFN_vkGetAccelerationStructureMemoryRequirementsNV vkGetAccelerationStructureMemoryRequirementsNV{nullptr};
#endif
#if defined(VK_NV_scissor_exclusive)
    PFN_vkCmdSetExclusiveScissorEnableNV vkCmdSetExclusiveScissorEnableNV{nullptr};
#endif
#if defined(VK_NV_scissor_exclusive)
    PFN_vkCmdSetExclusiveScissorNV vkCmdSetExclusiveScissorNV{nullptr};
#endif
#if defined(VK_NV_shading_rate_image)
    PFN_vkCmdBindShadingRateImageNV vkCmdBindShadingRateImageNV{nullptr};
#endif
#if defined(VK_NV_shading_rate_image)
    PFN_vkCmdSetCoarseSampleOrderNV vkCmdSetCoarseSampleOrderNV{nullptr};
#endif
#if defined(VK_NV_shading_rate_image)
    PFN_vkCmdSetViewportShadingRatePaletteNV vkCmdSetViewportShadingRatePaletteNV{nullptr};
#endif
#if defined(VK_QCOM_queue_perf_hint)
    PFN_vkQueueSetPerfHintQCOM vkQueueSetPerfHintQCOM{nullptr};
#endif
#if defined(VK_QCOM_tile_memory_heap)
    PFN_vkCmdBindTileMemoryQCOM vkCmdBindTileMemoryQCOM{nullptr};
#endif
#if defined(VK_QCOM_tile_properties)
    PFN_vkGetDynamicRenderingTilePropertiesQCOM vkGetDynamicRenderingTilePropertiesQCOM{nullptr};
#endif
#if defined(VK_QCOM_tile_properties)
    PFN_vkGetFramebufferTilePropertiesQCOM vkGetFramebufferTilePropertiesQCOM{nullptr};
#endif
#if defined(VK_QCOM_tile_shading)
    PFN_vkCmdBeginPerTileExecutionQCOM vkCmdBeginPerTileExecutionQCOM{nullptr};
#endif
#if defined(VK_QCOM_tile_shading)
    PFN_vkCmdDispatchTileQCOM vkCmdDispatchTileQCOM{nullptr};
#endif
#if defined(VK_QCOM_tile_shading)
    PFN_vkCmdEndPerTileExecutionQCOM vkCmdEndPerTileExecutionQCOM{nullptr};
#endif
#if defined(VK_VALVE_descriptor_set_host_mapping)
    PFN_vkGetDescriptorSetHostMappingVALVE vkGetDescriptorSetHostMappingVALVE{nullptr};
#endif
#if defined(VK_VALVE_descriptor_set_host_mapping)
    PFN_vkGetDescriptorSetLayoutHostMappingInfoVALVE vkGetDescriptorSetLayoutHostMappingInfoVALVE{nullptr};
#endif
};

/// One generated function: its name, the extension that brings it, and where DeviceFunctions keeps it.
struct DeviceFunctionEntry final
{
    const char*      name;
    std::string_view extension;
    size_t           offset;   ///< offsetof(DeviceFunctions, the member of that name)
};

/// Every member of DeviceFunctions, in the order above.
inline constexpr DeviceFunctionEntry kDeviceFunctions[] = {
#if defined(VK_AMD_anti_lag)
    {"vkAntiLagUpdateAMD", "VK_AMD_anti_lag", offsetof(DeviceFunctions, vkAntiLagUpdateAMD)},
#endif
#if defined(VK_AMD_buffer_marker)
    {"vkCmdWriteBufferMarker2AMD", "VK_AMD_buffer_marker", offsetof(DeviceFunctions, vkCmdWriteBufferMarker2AMD)},
#endif
#if defined(VK_AMD_buffer_marker)
    {"vkCmdWriteBufferMarkerAMD", "VK_AMD_buffer_marker", offsetof(DeviceFunctions, vkCmdWriteBufferMarkerAMD)},
#endif
#if defined(VK_AMD_display_native_hdr)
    {"vkSetLocalDimmingAMD", "VK_AMD_display_native_hdr", offsetof(DeviceFunctions, vkSetLocalDimmingAMD)},
#endif
#if defined(VK_AMD_gpa_interface)
    {"vkCmdBeginGpaSampleAMD", "VK_AMD_gpa_interface", offsetof(DeviceFunctions, vkCmdBeginGpaSampleAMD)},
#endif
#if defined(VK_AMD_gpa_interface)
    {"vkCmdBeginGpaSessionAMD", "VK_AMD_gpa_interface", offsetof(DeviceFunctions, vkCmdBeginGpaSessionAMD)},
#endif
#if defined(VK_AMD_gpa_interface)
    {"vkCmdCopyGpaSessionResultsAMD", "VK_AMD_gpa_interface", offsetof(DeviceFunctions, vkCmdCopyGpaSessionResultsAMD)},
#endif
#if defined(VK_AMD_gpa_interface)
    {"vkCmdEndGpaSampleAMD", "VK_AMD_gpa_interface", offsetof(DeviceFunctions, vkCmdEndGpaSampleAMD)},
#endif
#if defined(VK_AMD_gpa_interface)
    {"vkCmdEndGpaSessionAMD", "VK_AMD_gpa_interface", offsetof(DeviceFunctions, vkCmdEndGpaSessionAMD)},
#endif
#if defined(VK_AMD_gpa_interface)
    {"vkCreateGpaSessionAMD", "VK_AMD_gpa_interface", offsetof(DeviceFunctions, vkCreateGpaSessionAMD)},
#endif
#if defined(VK_AMD_gpa_interface)
    {"vkDestroyGpaSessionAMD", "VK_AMD_gpa_interface", offsetof(DeviceFunctions, vkDestroyGpaSessionAMD)},
#endif
#if defined(VK_AMD_gpa_interface)
    {"vkGetGpaDeviceClockInfoAMD", "VK_AMD_gpa_interface", offsetof(DeviceFunctions, vkGetGpaDeviceClockInfoAMD)},
#endif
#if defined(VK_AMD_gpa_interface)
    {"vkGetGpaSessionResultsAMD", "VK_AMD_gpa_interface", offsetof(DeviceFunctions, vkGetGpaSessionResultsAMD)},
#endif
#if defined(VK_AMD_gpa_interface)
    {"vkGetGpaSessionStatusAMD", "VK_AMD_gpa_interface", offsetof(DeviceFunctions, vkGetGpaSessionStatusAMD)},
#endif
#if defined(VK_AMD_gpa_interface)
    {"vkResetGpaSessionAMD", "VK_AMD_gpa_interface", offsetof(DeviceFunctions, vkResetGpaSessionAMD)},
#endif
#if defined(VK_AMD_gpa_interface)
    {"vkSetGpaDeviceClockModeAMD", "VK_AMD_gpa_interface", offsetof(DeviceFunctions, vkSetGpaDeviceClockModeAMD)},
#endif
#if defined(VK_AMD_shader_info)
    {"vkGetShaderInfoAMD", "VK_AMD_shader_info", offsetof(DeviceFunctions, vkGetShaderInfoAMD)},
#endif
#if defined(VK_ARM_data_graph)
    {"vkBindDataGraphPipelineSessionMemoryARM", "VK_ARM_data_graph", offsetof(DeviceFunctions, vkBindDataGraphPipelineSessionMemoryARM)},
#endif
#if defined(VK_ARM_data_graph)
    {"vkCmdDispatchDataGraphARM", "VK_ARM_data_graph", offsetof(DeviceFunctions, vkCmdDispatchDataGraphARM)},
#endif
#if defined(VK_ARM_data_graph)
    {"vkCreateDataGraphPipelineSessionARM", "VK_ARM_data_graph", offsetof(DeviceFunctions, vkCreateDataGraphPipelineSessionARM)},
#endif
#if defined(VK_ARM_data_graph)
    {"vkCreateDataGraphPipelinesARM", "VK_ARM_data_graph", offsetof(DeviceFunctions, vkCreateDataGraphPipelinesARM)},
#endif
#if defined(VK_ARM_data_graph)
    {"vkDestroyDataGraphPipelineSessionARM", "VK_ARM_data_graph", offsetof(DeviceFunctions, vkDestroyDataGraphPipelineSessionARM)},
#endif
#if defined(VK_ARM_data_graph)
    {"vkGetDataGraphPipelineAvailablePropertiesARM", "VK_ARM_data_graph", offsetof(DeviceFunctions, vkGetDataGraphPipelineAvailablePropertiesARM)},
#endif
#if defined(VK_ARM_data_graph)
    {"vkGetDataGraphPipelinePropertiesARM", "VK_ARM_data_graph", offsetof(DeviceFunctions, vkGetDataGraphPipelinePropertiesARM)},
#endif
#if defined(VK_ARM_data_graph)
    {"vkGetDataGraphPipelineSessionBindPointRequirementsARM", "VK_ARM_data_graph", offsetof(DeviceFunctions, vkGetDataGraphPipelineSessionBindPointRequirementsARM)},
#endif
#if defined(VK_ARM_data_graph)
    {"vkGetDataGraphPipelineSessionMemoryRequirementsARM", "VK_ARM_data_graph", offsetof(DeviceFunctions, vkGetDataGraphPipelineSessionMemoryRequirementsARM)},
#endif
#if defined(VK_ARM_scheduling_controls) && (VK_HEADER_VERSION > 275)
    {"vkCmdSetDispatchParametersARM", "VK_ARM_scheduling_controls", offsetof(DeviceFunctions, vkCmdSetDispatchParametersARM)},
#endif
#if defined(VK_ARM_shader_instrumentation)
    {"vkClearShaderInstrumentationMetricsARM", "VK_ARM_shader_instrumentation", offsetof(DeviceFunctions, vkClearShaderInstrumentationMetricsARM)},
#endif
#if defined(VK_ARM_shader_instrumentation)
    {"vkCmdBeginShaderInstrumentationARM", "VK_ARM_shader_instrumentation", offsetof(DeviceFunctions, vkCmdBeginShaderInstrumentationARM)},
#endif
#if defined(VK_ARM_shader_instrumentation)
    {"vkCmdEndShaderInstrumentationARM", "VK_ARM_shader_instrumentation", offsetof(DeviceFunctions, vkCmdEndShaderInstrumentationARM)},
#endif
#if defined(VK_ARM_shader_instrumentation)
    {"vkCreateShaderInstrumentationARM", "VK_ARM_shader_instrumentation", offsetof(DeviceFunctions, vkCreateShaderInstrumentationARM)},
#endif
#if defined(VK_ARM_shader_instrumentation)
    {"vkDestroyShaderInstrumentationARM", "VK_ARM_shader_instrumentation", offsetof(DeviceFunctions, vkDestroyShaderInstrumentationARM)},
#endif
#if defined(VK_ARM_shader_instrumentation)
    {"vkGetShaderInstrumentationValuesARM", "VK_ARM_shader_instrumentation", offsetof(DeviceFunctions, vkGetShaderInstrumentationValuesARM)},
#endif
#if defined(VK_ARM_tensors)
    {"vkBindTensorMemoryARM", "VK_ARM_tensors", offsetof(DeviceFunctions, vkBindTensorMemoryARM)},
#endif
#if defined(VK_ARM_tensors)
    {"vkCmdCopyTensorARM", "VK_ARM_tensors", offsetof(DeviceFunctions, vkCmdCopyTensorARM)},
#endif
#if defined(VK_ARM_tensors)
    {"vkCreateTensorARM", "VK_ARM_tensors", offsetof(DeviceFunctions, vkCreateTensorARM)},
#endif
#if defined(VK_ARM_tensors)
    {"vkCreateTensorViewARM", "VK_ARM_tensors", offsetof(DeviceFunctions, vkCreateTensorViewARM)},
#endif
#if defined(VK_ARM_tensors)
    {"vkDestroyTensorARM", "VK_ARM_tensors", offsetof(DeviceFunctions, vkDestroyTensorARM)},
#endif
#if defined(VK_ARM_tensors)
    {"vkDestroyTensorViewARM", "VK_ARM_tensors", offsetof(DeviceFunctions, vkDestroyTensorViewARM)},
#endif
#if defined(VK_ARM_tensors)
    {"vkGetDeviceTensorMemoryRequirementsARM", "VK_ARM_tensors", offsetof(DeviceFunctions, vkGetDeviceTensorMemoryRequirementsARM)},
#endif
#if defined(VK_ARM_tensors)
    {"vkGetTensorMemoryRequirementsARM", "VK_ARM_tensors", offsetof(DeviceFunctions, vkGetTensorMemoryRequirementsARM)},
#endif
#if defined(VK_ARM_tensors)
    {"vkGetTensorOpaqueCaptureDescriptorDataARM", "VK_ARM_tensors", offsetof(DeviceFunctions, vkGetTensorOpaqueCaptureDescriptorDataARM)},
#endif
#if defined(VK_ARM_tensors)
    {"vkGetTensorViewOpaqueCaptureDescriptorDataARM", "VK_ARM_tensors", offsetof(DeviceFunctions, vkGetTensorViewOpaqueCaptureDescriptorDataARM)},
#endif
#if defined(VK_EXT_attachment_feedback_loop_dynamic_state)
    {"vkCmdSetAttachmentFeedbackLoopEnableEXT", "VK_EXT_attachment_feedback_loop_dynamic_state", offsetof(DeviceFunctions, vkCmdSetAttachmentFeedbackLoopEnableEXT)},
#endif
#if defined(VK_EXT_color_write_enable)
    {"vkCmdSetColorWriteEnableEXT", "VK_EXT_color_write_enable", offsetof(DeviceFunctions, vkCmdSetColorWriteEnableEXT)},
#endif
#if defined(VK_EXT_conditional_rendering)
    {"vkCmdBeginConditionalRenderingEXT", "VK_EXT_conditional_rendering", offsetof(DeviceFunctions, vkCmdBeginConditionalRenderingEXT)},
#endif
#if defined(VK_EXT_conditional_rendering)
    {"vkCmdEndConditionalRenderingEXT", "VK_EXT_conditional_rendering", offsetof(DeviceFunctions, vkCmdEndConditionalRenderingEXT)},
#endif
#if defined(VK_EXT_custom_resolve)
    {"vkCmdBeginCustomResolveEXT", "VK_EXT_custom_resolve", offsetof(DeviceFunctions, vkCmdBeginCustomResolveEXT)},
#endif
#if defined(VK_EXT_debug_marker)
    {"vkCmdDebugMarkerBeginEXT", "VK_EXT_debug_marker", offsetof(DeviceFunctions, vkCmdDebugMarkerBeginEXT)},
#endif
#if defined(VK_EXT_debug_marker)
    {"vkCmdDebugMarkerEndEXT", "VK_EXT_debug_marker", offsetof(DeviceFunctions, vkCmdDebugMarkerEndEXT)},
#endif
#if defined(VK_EXT_debug_marker)
    {"vkCmdDebugMarkerInsertEXT", "VK_EXT_debug_marker", offsetof(DeviceFunctions, vkCmdDebugMarkerInsertEXT)},
#endif
#if defined(VK_EXT_debug_marker)
    {"vkDebugMarkerSetObjectNameEXT", "VK_EXT_debug_marker", offsetof(DeviceFunctions, vkDebugMarkerSetObjectNameEXT)},
#endif
#if defined(VK_EXT_debug_marker)
    {"vkDebugMarkerSetObjectTagEXT", "VK_EXT_debug_marker", offsetof(DeviceFunctions, vkDebugMarkerSetObjectTagEXT)},
#endif
#if defined(VK_EXT_depth_bias_control)
    {"vkCmdSetDepthBias2EXT", "VK_EXT_depth_bias_control", offsetof(DeviceFunctions, vkCmdSetDepthBias2EXT)},
#endif
#if defined(VK_EXT_depth_clamp_control)
    {"vkCmdSetDepthClampRangeEXT", "VK_EXT_depth_clamp_control", offsetof(DeviceFunctions, vkCmdSetDepthClampRangeEXT)},
#endif
#if defined(VK_EXT_descriptor_buffer)
    {"vkCmdBindDescriptorBufferEmbeddedSamplersEXT", "VK_EXT_descriptor_buffer", offsetof(DeviceFunctions, vkCmdBindDescriptorBufferEmbeddedSamplersEXT)},
#endif
#if defined(VK_EXT_descriptor_buffer)
    {"vkCmdBindDescriptorBuffersEXT", "VK_EXT_descriptor_buffer", offsetof(DeviceFunctions, vkCmdBindDescriptorBuffersEXT)},
#endif
#if defined(VK_EXT_descriptor_buffer)
    {"vkCmdSetDescriptorBufferOffsetsEXT", "VK_EXT_descriptor_buffer", offsetof(DeviceFunctions, vkCmdSetDescriptorBufferOffsetsEXT)},
#endif
#if defined(VK_EXT_descriptor_buffer)
    {"vkGetAccelerationStructureOpaqueCaptureDescriptorDataEXT", "VK_EXT_descriptor_buffer", offsetof(DeviceFunctions, vkGetAccelerationStructureOpaqueCaptureDescriptorDataEXT)},
#endif
#if defined(VK_EXT_descriptor_buffer)
    {"vkGetBufferOpaqueCaptureDescriptorDataEXT", "VK_EXT_descriptor_buffer", offsetof(DeviceFunctions, vkGetBufferOpaqueCaptureDescriptorDataEXT)},
#endif
#if defined(VK_EXT_descriptor_buffer)
    {"vkGetDescriptorEXT", "VK_EXT_descriptor_buffer", offsetof(DeviceFunctions, vkGetDescriptorEXT)},
#endif
#if defined(VK_EXT_descriptor_buffer)
    {"vkGetDescriptorSetLayoutBindingOffsetEXT", "VK_EXT_descriptor_buffer", offsetof(DeviceFunctions, vkGetDescriptorSetLayoutBindingOffsetEXT)},
#endif
#if defined(VK_EXT_descriptor_buffer)
    {"vkGetDescriptorSetLayoutSizeEXT", "VK_EXT_descriptor_buffer", offsetof(DeviceFunctions, vkGetDescriptorSetLayoutSizeEXT)},
#endif
#if defined(VK_EXT_descriptor_buffer)
    {"vkGetImageOpaqueCaptureDescriptorDataEXT", "VK_EXT_descriptor_buffer", offsetof(DeviceFunctions, vkGetImageOpaqueCaptureDescriptorDataEXT)},
#endif
#if defined(VK_EXT_descriptor_buffer)
    {"vkGetImageViewOpaqueCaptureDescriptorDataEXT", "VK_EXT_descriptor_buffer", offsetof(DeviceFunctions, vkGetImageViewOpaqueCaptureDescriptorDataEXT)},
#endif
#if defined(VK_EXT_descriptor_buffer)
    {"vkGetSamplerOpaqueCaptureDescriptorDataEXT", "VK_EXT_descriptor_buffer", offsetof(DeviceFunctions, vkGetSamplerOpaqueCaptureDescriptorDataEXT)},
#endif
#if defined(VK_EXT_descriptor_heap)
    {"vkCmdBindResourceHeapEXT", "VK_EXT_descriptor_heap", offsetof(DeviceFunctions, vkCmdBindResourceHeapEXT)},
#endif
#if defined(VK_EXT_descriptor_heap)
    {"vkCmdBindSamplerHeapEXT", "VK_EXT_descriptor_heap", offsetof(DeviceFunctions, vkCmdBindSamplerHeapEXT)},
#endif
#if defined(VK_EXT_descriptor_heap)
    {"vkCmdPushDataEXT", "VK_EXT_descriptor_heap", offsetof(DeviceFunctions, vkCmdPushDataEXT)},
#endif
#if defined(VK_EXT_descriptor_heap)
    {"vkGetImageOpaqueCaptureDataEXT", "VK_EXT_descriptor_heap", offsetof(DeviceFunctions, vkGetImageOpaqueCaptureDataEXT)},
#endif
#if defined(VK_EXT_descriptor_heap)
    {"vkGetTensorOpaqueCaptureDataARM", "VK_EXT_descriptor_heap", offsetof(DeviceFunctions, vkGetTensorOpaqueCaptureDataARM)},
#endif
#if defined(VK_EXT_descriptor_heap)
    {"vkRegisterCustomBorderColorEXT", "VK_EXT_descriptor_heap", offsetof(DeviceFunctions, vkRegisterCustomBorderColorEXT)},
#endif
#if defined(VK_EXT_descriptor_heap)
    {"vkUnregisterCustomBorderColorEXT", "VK_EXT_descriptor_heap", offsetof(DeviceFunctions, vkUnregisterCustomBorderColorEXT)},
#endif
#if defined(VK_EXT_descriptor_heap)
    {"vkWriteResourceDescriptorsEXT", "VK_EXT_descriptor_heap", offsetof(DeviceFunctions, vkWriteResourceDescriptorsEXT)},
#endif
#if defined(VK_EXT_descriptor_heap)
    {"vkWriteSamplerDescriptorsEXT", "VK_EXT_descriptor_heap", offsetof(DeviceFunctions, vkWriteSamplerDescriptorsEXT)},
#endif
#if defined(VK_EXT_device_fault)
    {"vkGetDeviceFaultInfoEXT", "VK_EXT_device_fault", offsetof(DeviceFunctions, vkGetDeviceFaultInfoEXT)},
#endif
#if defined(VK_EXT_device_generated_commands)
    {"vkCmdExecuteGeneratedCommandsEXT", "VK_EXT_device_generated_commands", offsetof(DeviceFunctions, vkCmdExecuteGeneratedCommandsEXT)},
#endif
#if defined(VK_EXT_device_generated_commands)
    {"vkCmdPreprocessGeneratedCommandsEXT", "VK_EXT_device_generated_commands", offsetof(DeviceFunctions, vkCmdPreprocessGeneratedCommandsEXT)},
#endif
#if defined(VK_EXT_device_generated_commands)
    {"vkCreateIndirectCommandsLayoutEXT", "VK_EXT_device_generated_commands", offsetof(DeviceFunctions, vkCreateIndirectCommandsLayoutEXT)},
#endif
#if defined(VK_EXT_device_generated_commands)
    {"vkCreateIndirectExecutionSetEXT", "VK_EXT_device_generated_commands", offsetof(DeviceFunctions, vkCreateIndirectExecutionSetEXT)},
#endif
#if defined(VK_EXT_device_generated_commands)
    {"vkDestroyIndirectCommandsLayoutEXT", "VK_EXT_device_generated_commands", offsetof(DeviceFunctions, vkDestroyIndirectCommandsLayoutEXT)},
#endif
#if defined(VK_EXT_device_generated_commands)
    {"vkDestroyIndirectExecutionSetEXT", "VK_EXT_device_generated_commands", offsetof(DeviceFunctions, vkDestroyIndirectExecutionSetEXT)},
#endif
#if defined(VK_EXT_device_generated_commands)
    {"vkGetGeneratedCommandsMemoryRequirementsEXT", "VK_EXT_device_generated_commands", offsetof(DeviceFunctions, vkGetGeneratedCommandsMemoryRequirementsEXT)},
#endif
#if defined(VK_EXT_device_generated_commands)
    {"vkUpdateIndirectExecutionSetPipelineEXT", "VK_EXT_device_generated_commands", offsetof(DeviceFunctions, vkUpdateIndirectExecutionSetPipelineEXT)},
#endif
#if defined(VK_EXT_device_generated_commands)
    {"vkUpdateIndirectExecutionSetShaderEXT", "VK_EXT_device_generated_commands", offsetof(DeviceFunctions, vkUpdateIndirectExecutionSetShaderEXT)},
#endif
#if defined(VK_EXT_discard_rectangles)
    {"vkCmdSetDiscardRectangleEXT", "VK_EXT_discard_rectangles", offsetof(DeviceFunctions, vkCmdSetDiscardRectangleEXT)},
#endif
#if defined(VK_EXT_discard_rectangles)
    {"vkCmdSetDiscardRectangleEnableEXT", "VK_EXT_discard_rectangles", offsetof(DeviceFunctions, vkCmdSetDiscardRectangleEnableEXT)},
#endif
#if defined(VK_EXT_discard_rectangles)
    {"vkCmdSetDiscardRectangleModeEXT", "VK_EXT_discard_rectangles", offsetof(DeviceFunctions, vkCmdSetDiscardRectangleModeEXT)},
#endif
#if defined(VK_EXT_display_control)
    {"vkDisplayPowerControlEXT", "VK_EXT_display_control", offsetof(DeviceFunctions, vkDisplayPowerControlEXT)},
#endif
#if defined(VK_EXT_display_control)
    {"vkGetSwapchainCounterEXT", "VK_EXT_display_control", offsetof(DeviceFunctions, vkGetSwapchainCounterEXT)},
#endif
#if defined(VK_EXT_display_control)
    {"vkRegisterDeviceEventEXT", "VK_EXT_display_control", offsetof(DeviceFunctions, vkRegisterDeviceEventEXT)},
#endif
#if defined(VK_EXT_display_control)
    {"vkRegisterDisplayEventEXT", "VK_EXT_display_control", offsetof(DeviceFunctions, vkRegisterDisplayEventEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state2)
    {"vkCmdSetLogicOpEXT", "VK_EXT_extended_dynamic_state2", offsetof(DeviceFunctions, vkCmdSetLogicOpEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state2)
    {"vkCmdSetPatchControlPointsEXT", "VK_EXT_extended_dynamic_state2", offsetof(DeviceFunctions, vkCmdSetPatchControlPointsEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetAlphaToCoverageEnableEXT", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetAlphaToCoverageEnableEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetAlphaToOneEnableEXT", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetAlphaToOneEnableEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetColorBlendAdvancedEXT", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetColorBlendAdvancedEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetColorBlendEnableEXT", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetColorBlendEnableEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetColorBlendEquationEXT", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetColorBlendEquationEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetColorWriteMaskEXT", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetColorWriteMaskEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetConservativeRasterizationModeEXT", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetConservativeRasterizationModeEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetCoverageModulationModeNV", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetCoverageModulationModeNV)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetCoverageModulationTableEnableNV", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetCoverageModulationTableEnableNV)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetCoverageModulationTableNV", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetCoverageModulationTableNV)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetCoverageReductionModeNV", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetCoverageReductionModeNV)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetCoverageToColorEnableNV", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetCoverageToColorEnableNV)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetCoverageToColorLocationNV", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetCoverageToColorLocationNV)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetDepthClampEnableEXT", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetDepthClampEnableEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetDepthClipEnableEXT", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetDepthClipEnableEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetDepthClipNegativeOneToOneEXT", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetDepthClipNegativeOneToOneEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetExtraPrimitiveOverestimationSizeEXT", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetExtraPrimitiveOverestimationSizeEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetLineRasterizationModeEXT", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetLineRasterizationModeEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetLineStippleEnableEXT", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetLineStippleEnableEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetLogicOpEnableEXT", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetLogicOpEnableEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetPolygonModeEXT", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetPolygonModeEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetProvokingVertexModeEXT", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetProvokingVertexModeEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetRasterizationSamplesEXT", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetRasterizationSamplesEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetRasterizationStreamEXT", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetRasterizationStreamEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetRepresentativeFragmentTestEnableNV", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetRepresentativeFragmentTestEnableNV)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetSampleLocationsEnableEXT", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetSampleLocationsEnableEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetSampleMaskEXT", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetSampleMaskEXT)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetShadingRateImageEnableNV", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetShadingRateImageEnableNV)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetViewportSwizzleNV", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetViewportSwizzleNV)},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {"vkCmdSetViewportWScalingEnableNV", "VK_EXT_extended_dynamic_state3", offsetof(DeviceFunctions, vkCmdSetViewportWScalingEnableNV)},
#endif
#if defined(VK_EXT_external_memory_host)
    {"vkGetMemoryHostPointerPropertiesEXT", "VK_EXT_external_memory_host", offsetof(DeviceFunctions, vkGetMemoryHostPointerPropertiesEXT)},
#endif
#if defined(VK_EXT_hdr_metadata)
    {"vkSetHdrMetadataEXT", "VK_EXT_hdr_metadata", offsetof(DeviceFunctions, vkSetHdrMetadataEXT)},
#endif
#if defined(VK_EXT_image_drm_format_modifier)
    {"vkGetImageDrmFormatModifierPropertiesEXT", "VK_EXT_image_drm_format_modifier", offsetof(DeviceFunctions, vkGetImageDrmFormatModifierPropertiesEXT)},
#endif
#if defined(VK_EXT_memory_decompression)
    {"vkCmdDecompressMemoryEXT", "VK_EXT_memory_decompression", offsetof(DeviceFunctions, vkCmdDecompressMemoryEXT)},
#endif
#if defined(VK_EXT_memory_decompression)
    {"vkCmdDecompressMemoryIndirectCountEXT", "VK_EXT_memory_decompression", offsetof(DeviceFunctions, vkCmdDecompressMemoryIndirectCountEXT)},
#endif
#if defined(VK_EXT_mesh_shader)
    {"vkCmdDrawMeshTasksEXT", "VK_EXT_mesh_shader", offsetof(DeviceFunctions, vkCmdDrawMeshTasksEXT)},
#endif
#if defined(VK_EXT_mesh_shader)
    {"vkCmdDrawMeshTasksIndirectCountEXT", "VK_EXT_mesh_shader", offsetof(DeviceFunctions, vkCmdDrawMeshTasksIndirectCountEXT)},
#endif
#if defined(VK_EXT_mesh_shader)
    {"vkCmdDrawMeshTasksIndirectEXT", "VK_EXT_mesh_shader", offsetof(DeviceFunctions, vkCmdDrawMeshTasksIndirectEXT)},
#endif
#if defined(VK_EXT_multi_draw)
    {"vkCmdDrawMultiEXT", "VK_EXT_multi_draw", offsetof(DeviceFunctions, vkCmdDrawMultiEXT)},
#endif
#if defined(VK_EXT_multi_draw)
    {"vkCmdDrawMultiIndexedEXT", "VK_EXT_multi_draw", offsetof(DeviceFunctions, vkCmdDrawMultiIndexedEXT)},
#endif
#if defined(VK_EXT_opacity_micromap)
    {"vkBuildMicromapsEXT", "VK_EXT_opacity_micromap", offsetof(DeviceFunctions, vkBuildMicromapsEXT)},
#endif
#if defined(VK_EXT_opacity_micromap)
    {"vkCmdBuildMicromapsEXT", "VK_EXT_opacity_micromap", offsetof(DeviceFunctions, vkCmdBuildMicromapsEXT)},
#endif
#if defined(VK_EXT_opacity_micromap)
    {"vkCmdCopyMemoryToMicromapEXT", "VK_EXT_opacity_micromap", offsetof(DeviceFunctions, vkCmdCopyMemoryToMicromapEXT)},
#endif
#if defined(VK_EXT_opacity_micromap)
    {"vkCmdCopyMicromapEXT", "VK_EXT_opacity_micromap", offsetof(DeviceFunctions, vkCmdCopyMicromapEXT)},
#endif
#if defined(VK_EXT_opacity_micromap)
    {"vkCmdCopyMicromapToMemoryEXT", "VK_EXT_opacity_micromap", offsetof(DeviceFunctions, vkCmdCopyMicromapToMemoryEXT)},
#endif
#if defined(VK_EXT_opacity_micromap)
    {"vkCmdWriteMicromapsPropertiesEXT", "VK_EXT_opacity_micromap", offsetof(DeviceFunctions, vkCmdWriteMicromapsPropertiesEXT)},
#endif
#if defined(VK_EXT_opacity_micromap)
    {"vkCopyMemoryToMicromapEXT", "VK_EXT_opacity_micromap", offsetof(DeviceFunctions, vkCopyMemoryToMicromapEXT)},
#endif
#if defined(VK_EXT_opacity_micromap)
    {"vkCopyMicromapEXT", "VK_EXT_opacity_micromap", offsetof(DeviceFunctions, vkCopyMicromapEXT)},
#endif
#if defined(VK_EXT_opacity_micromap)
    {"vkCopyMicromapToMemoryEXT", "VK_EXT_opacity_micromap", offsetof(DeviceFunctions, vkCopyMicromapToMemoryEXT)},
#endif
#if defined(VK_EXT_opacity_micromap)
    {"vkCreateMicromapEXT", "VK_EXT_opacity_micromap", offsetof(DeviceFunctions, vkCreateMicromapEXT)},
#endif
#if defined(VK_EXT_opacity_micromap)
    {"vkDestroyMicromapEXT", "VK_EXT_opacity_micromap", offsetof(DeviceFunctions, vkDestroyMicromapEXT)},
#endif
#if defined(VK_EXT_opacity_micromap)
    {"vkGetDeviceMicromapCompatibilityEXT", "VK_EXT_opacity_micromap", offsetof(DeviceFunctions, vkGetDeviceMicromapCompatibilityEXT)},
#endif
#if defined(VK_EXT_opacity_micromap)
    {"vkGetMicromapBuildSizesEXT", "VK_EXT_opacity_micromap", offsetof(DeviceFunctions, vkGetMicromapBuildSizesEXT)},
#endif
#if defined(VK_EXT_opacity_micromap)
    {"vkWriteMicromapsPropertiesEXT", "VK_EXT_opacity_micromap", offsetof(DeviceFunctions, vkWriteMicromapsPropertiesEXT)},
#endif
#if defined(VK_EXT_pageable_device_local_memory)
    {"vkSetDeviceMemoryPriorityEXT", "VK_EXT_pageable_device_local_memory", offsetof(DeviceFunctions, vkSetDeviceMemoryPriorityEXT)},
#endif
#if defined(VK_EXT_pipeline_properties)
    {"vkGetPipelinePropertiesEXT", "VK_EXT_pipeline_properties", offsetof(DeviceFunctions, vkGetPipelinePropertiesEXT)},
#endif
#if defined(VK_EXT_present_timing)
    {"vkGetPastPresentationTimingEXT", "VK_EXT_present_timing", offsetof(DeviceFunctions, vkGetPastPresentationTimingEXT)},
#endif
#if defined(VK_EXT_present_timing)
    {"vkGetSwapchainTimeDomainPropertiesEXT", "VK_EXT_present_timing", offsetof(DeviceFunctions, vkGetSwapchainTimeDomainPropertiesEXT)},
#endif
#if defined(VK_EXT_present_timing)
    {"vkGetSwapchainTimingPropertiesEXT", "VK_EXT_present_timing", offsetof(DeviceFunctions, vkGetSwapchainTimingPropertiesEXT)},
#endif
#if defined(VK_EXT_present_timing)
    {"vkSetSwapchainPresentTimingQueueSizeEXT", "VK_EXT_present_timing", offsetof(DeviceFunctions, vkSetSwapchainPresentTimingQueueSizeEXT)},
#endif
#if defined(VK_EXT_primitive_restart_index)
    {"vkCmdSetPrimitiveRestartIndexEXT", "VK_EXT_primitive_restart_index", offsetof(DeviceFunctions, vkCmdSetPrimitiveRestartIndexEXT)},
#endif
#if defined(VK_EXT_sample_locations)
    {"vkCmdSetSampleLocationsEXT", "VK_EXT_sample_locations", offsetof(DeviceFunctions, vkCmdSetSampleLocationsEXT)},
#endif
#if defined(VK_EXT_shader_module_identifier)
    {"vkGetShaderModuleCreateInfoIdentifierEXT", "VK_EXT_shader_module_identifier", offsetof(DeviceFunctions, vkGetShaderModuleCreateInfoIdentifierEXT)},
#endif
#if defined(VK_EXT_shader_module_identifier)
    {"vkGetShaderModuleIdentifierEXT", "VK_EXT_shader_module_identifier", offsetof(DeviceFunctions, vkGetShaderModuleIdentifierEXT)},
#endif
#if defined(VK_EXT_shader_object)
    {"vkCmdBindShadersEXT", "VK_EXT_shader_object", offsetof(DeviceFunctions, vkCmdBindShadersEXT)},
#endif
#if defined(VK_EXT_shader_object)
    {"vkCmdSetTessellationDomainOriginEXT", "VK_EXT_shader_object", offsetof(DeviceFunctions, vkCmdSetTessellationDomainOriginEXT)},
#endif
#if defined(VK_EXT_shader_object)
    {"vkCreateShadersEXT", "VK_EXT_shader_object", offsetof(DeviceFunctions, vkCreateShadersEXT)},
#endif
#if defined(VK_EXT_shader_object)
    {"vkDestroyShaderEXT", "VK_EXT_shader_object", offsetof(DeviceFunctions, vkDestroyShaderEXT)},
#endif
#if defined(VK_EXT_shader_object)
    {"vkGetShaderBinaryDataEXT", "VK_EXT_shader_object", offsetof(DeviceFunctions, vkGetShaderBinaryDataEXT)},
#endif
#if defined(VK_EXT_transform_feedback)
    {"vkCmdBeginQueryIndexedEXT", "VK_EXT_transform_feedback", offsetof(DeviceFunctions, vkCmdBeginQueryIndexedEXT)},
#endif
#if defined(VK_EXT_transform_feedback)
    {"vkCmdBeginTransformFeedbackEXT", "VK_EXT_transform_feedback", offsetof(DeviceFunctions, vkCmdBeginTransformFeedbackEXT)},
#endif
#if defined(VK_EXT_transform_feedback)
    {"vkCmdBindTransformFeedbackBuffersEXT", "VK_EXT_transform_feedback", offsetof(DeviceFunctions, vkCmdBindTransformFeedbackBuffersEXT)},
#endif
#if defined(VK_EXT_transform_feedback)
    {"vkCmdDrawIndirectByteCountEXT", "VK_EXT_transform_feedback", offsetof(DeviceFunctions, vkCmdDrawIndirectByteCountEXT)},
#endif
#if defined(VK_EXT_transform_feedback)
    {"vkCmdEndQueryIndexedEXT", "VK_EXT_transform_feedback", offsetof(DeviceFunctions, vkCmdEndQueryIndexedEXT)},
#endif
#if defined(VK_EXT_transform_feedback)
    {"vkCmdEndTransformFeedbackEXT", "VK_EXT_transform_feedback", offsetof(DeviceFunctions, vkCmdEndTransformFeedbackEXT)},
#endif
#if defined(VK_EXT_validation_cache)
    {"vkCreateValidationCacheEXT", "VK_EXT_validation_cache", offsetof(DeviceFunctions, vkCreateValidationCacheEXT)},
#endif
#if defined(VK_EXT_validation_cache)
    {"vkDestroyValidationCacheEXT", "VK_EXT_validation_cache", offsetof(DeviceFunctions, vkDestroyValidationCacheEXT)},
#endif
#if defined(VK_EXT_validation_cache)
    {"vkGetValidationCacheDataEXT", "VK_EXT_validation_cache", offsetof(DeviceFunctions, vkGetValidationCacheDataEXT)},
#endif
#if defined(VK_EXT_validation_cache)
    {"vkMergeValidationCachesEXT", "VK_EXT_validation_cache", offsetof(DeviceFunctions, vkMergeValidationCachesEXT)},
#endif
#if defined(VK_EXT_vertex_input_dynamic_state)
    {"vkCmdSetVertexInputEXT", "VK_EXT_vertex_input_dynamic_state", offsetof(DeviceFunctions, vkCmdSetVertexInputEXT)},
#endif
#if defined(VK_GOOGLE_display_timing)
    {"vkGetPastPresentationTimingGOOGLE", "VK_GOOGLE_display_timing", offsetof(DeviceFunctions, vkGetPastPresentationTimingGOOGLE)},
#endif
#if defined(VK_GOOGLE_display_timing)
    {"vkGetRefreshCycleDurationGOOGLE", "VK_GOOGLE_display_timing", offsetof(DeviceFunctions, vkGetRefreshCycleDurationGOOGLE)},
#endif
#if defined(VK_HUAWEI_cluster_culling_shader)
    {"vkCmdDrawClusterHUAWEI", "VK_HUAWEI_cluster_culling_shader", offsetof(DeviceFunctions, vkCmdDrawClusterHUAWEI)},
#endif
#if defined(VK_HUAWEI_cluster_culling_shader)
    {"vkCmdDrawClusterIndirectHUAWEI", "VK_HUAWEI_cluster_culling_shader", offsetof(DeviceFunctions, vkCmdDrawClusterIndirectHUAWEI)},
#endif
#if defined(VK_HUAWEI_invocation_mask)
    {"vkCmdBindInvocationMaskHUAWEI", "VK_HUAWEI_invocation_mask", offsetof(DeviceFunctions, vkCmdBindInvocationMaskHUAWEI)},
#endif
#if defined(VK_HUAWEI_subpass_shading)
    {"vkCmdSubpassShadingHUAWEI", "VK_HUAWEI_subpass_shading", offsetof(DeviceFunctions, vkCmdSubpassShadingHUAWEI)},
#endif
#if defined(VK_HUAWEI_subpass_shading)
    {"vkGetDeviceSubpassShadingMaxWorkgroupSizeHUAWEI", "VK_HUAWEI_subpass_shading", offsetof(DeviceFunctions, vkGetDeviceSubpassShadingMaxWorkgroupSizeHUAWEI)},
#endif
#if defined(VK_INTEL_performance_query)
    {"vkAcquirePerformanceConfigurationINTEL", "VK_INTEL_performance_query", offsetof(DeviceFunctions, vkAcquirePerformanceConfigurationINTEL)},
#endif
#if defined(VK_INTEL_performance_query)
    {"vkCmdSetPerformanceMarkerINTEL", "VK_INTEL_performance_query", offsetof(DeviceFunctions, vkCmdSetPerformanceMarkerINTEL)},
#endif
#if defined(VK_INTEL_performance_query)
    {"vkCmdSetPerformanceOverrideINTEL", "VK_INTEL_performance_query", offsetof(DeviceFunctions, vkCmdSetPerformanceOverrideINTEL)},
#endif
#if defined(VK_INTEL_performance_query)
    {"vkCmdSetPerformanceStreamMarkerINTEL", "VK_INTEL_performance_query", offsetof(DeviceFunctions, vkCmdSetPerformanceStreamMarkerINTEL)},
#endif
#if defined(VK_INTEL_performance_query)
    {"vkGetPerformanceParameterINTEL", "VK_INTEL_performance_query", offsetof(DeviceFunctions, vkGetPerformanceParameterINTEL)},
#endif
#if defined(VK_INTEL_performance_query)
    {"vkInitializePerformanceApiINTEL", "VK_INTEL_performance_query", offsetof(DeviceFunctions, vkInitializePerformanceApiINTEL)},
#endif
#if defined(VK_INTEL_performance_query)
    {"vkQueueSetPerformanceConfigurationINTEL", "VK_INTEL_performance_query", offsetof(DeviceFunctions, vkQueueSetPerformanceConfigurationINTEL)},
#endif
#if defined(VK_INTEL_performance_query)
    {"vkReleasePerformanceConfigurationINTEL", "VK_INTEL_performance_query", offsetof(DeviceFunctions, vkReleasePerformanceConfigurationINTEL)},
#endif
#if defined(VK_INTEL_performance_query)
    {"vkUninitializePerformanceApiINTEL", "VK_INTEL_performance_query", offsetof(DeviceFunctions, vkUninitializePerformanceApiINTEL)},
#endif
#if defined(VK_KHR_acceleration_structure)
    {"vkBuildAccelerationStructuresKHR", "VK_KHR_acceleration_structure", offsetof(DeviceFunctions, vkBuildAccelerationStructuresKHR)},
#endif
#if defined(VK_KHR_acceleration_structure)
    {"vkCmdBuildAccelerationStructuresIndirectKHR", "VK_KHR_acceleration_structure", offsetof(DeviceFunctions, vkCmdBuildAccelerationStructuresIndirectKHR)},
#endif
#if defined(VK_KHR_acceleration_structure)
    {"vkCmdBuildAccelerationStructuresKHR", "VK_KHR_acceleration_structure", offsetof(DeviceFunctions, vkCmdBuildAccelerationStructuresKHR)},
#endif
#if defined(VK_KHR_acceleration_structure)
    {"vkCmdCopyAccelerationStructureKHR", "VK_KHR_acceleration_structure", offsetof(DeviceFunctions, vkCmdCopyAccelerationStructureKHR)},
#endif
#if defined(VK_KHR_acceleration_structure)
    {"vkCmdCopyAccelerationStructureToMemoryKHR", "VK_KHR_acceleration_structure", offsetof(DeviceFunctions, vkCmdCopyAccelerationStructureToMemoryKHR)},
#endif
#if defined(VK_KHR_acceleration_structure)
    {"vkCmdCopyMemoryToAccelerationStructureKHR", "VK_KHR_acceleration_structure", offsetof(DeviceFunctions, vkCmdCopyMemoryToAccelerationStructureKHR)},
#endif
#if defined(VK_KHR_acceleration_structure)
    {"vkCmdWriteAccelerationStructuresPropertiesKHR", "VK_KHR_acceleration_structure", offsetof(DeviceFunctions, vkCmdWriteAccelerationStructuresPropertiesKHR)},
#endif
#if defined(VK_KHR_acceleration_structure)
    {"vkCopyAccelerationStructureKHR", "VK_KHR_acceleration_structure", offsetof(DeviceFunctions, vkCopyAccelerationStructureKHR)},
#endif
#if defined(VK_KHR_acceleration_structure)
    {"vkCopyAccelerationStructureToMemoryKHR", "VK_KHR_acceleration_structure", offsetof(DeviceFunctions, vkCopyAccelerationStructureToMemoryKHR)},
#endif
#if defined(VK_KHR_acceleration_structure)
    {"vkCopyMemoryToAccelerationStructureKHR", "VK_KHR_acceleration_structure", offsetof(DeviceFunctions, vkCopyMemoryToAccelerationStructureKHR)},
#endif
#if defined(VK_KHR_acceleration_structure)
    {"vkCreateAccelerationStructureKHR", "VK_KHR_acceleration_structure", offsetof(DeviceFunctions, vkCreateAccelerationStructureKHR)},
#endif
#if defined(VK_KHR_acceleration_structure)
    {"vkDestroyAccelerationStructureKHR", "VK_KHR_acceleration_structure", offsetof(DeviceFunctions, vkDestroyAccelerationStructureKHR)},
#endif
#if defined(VK_KHR_acceleration_structure)
    {"vkGetAccelerationStructureBuildSizesKHR", "VK_KHR_acceleration_structure", offsetof(DeviceFunctions, vkGetAccelerationStructureBuildSizesKHR)},
#endif
#if defined(VK_KHR_acceleration_structure)
    {"vkGetAccelerationStructureDeviceAddressKHR", "VK_KHR_acceleration_structure", offsetof(DeviceFunctions, vkGetAccelerationStructureDeviceAddressKHR)},
#endif
#if defined(VK_KHR_acceleration_structure)
    {"vkGetDeviceAccelerationStructureCompatibilityKHR", "VK_KHR_acceleration_structure", offsetof(DeviceFunctions, vkGetDeviceAccelerationStructureCompatibilityKHR)},
#endif
#if defined(VK_KHR_acceleration_structure)
    {"vkWriteAccelerationStructuresPropertiesKHR", "VK_KHR_acceleration_structure", offsetof(DeviceFunctions, vkWriteAccelerationStructuresPropertiesKHR)},
#endif
#if defined(VK_KHR_calibrated_timestamps)
    {"vkGetCalibratedTimestampsKHR", "VK_KHR_calibrated_timestamps", offsetof(DeviceFunctions, vkGetCalibratedTimestampsKHR)},
#endif
#if defined(VK_KHR_copy_memory_indirect)
    {"vkCmdCopyMemoryIndirectKHR", "VK_KHR_copy_memory_indirect", offsetof(DeviceFunctions, vkCmdCopyMemoryIndirectKHR)},
#endif
#if defined(VK_KHR_copy_memory_indirect)
    {"vkCmdCopyMemoryToImageIndirectKHR", "VK_KHR_copy_memory_indirect", offsetof(DeviceFunctions, vkCmdCopyMemoryToImageIndirectKHR)},
#endif
#if defined(VK_KHR_deferred_host_operations)
    {"vkCreateDeferredOperationKHR", "VK_KHR_deferred_host_operations", offsetof(DeviceFunctions, vkCreateDeferredOperationKHR)},
#endif
#if defined(VK_KHR_deferred_host_operations)
    {"vkDeferredOperationJoinKHR", "VK_KHR_deferred_host_operations", offsetof(DeviceFunctions, vkDeferredOperationJoinKHR)},
#endif
#if defined(VK_KHR_deferred_host_operations)
    {"vkDestroyDeferredOperationKHR", "VK_KHR_deferred_host_operations", offsetof(DeviceFunctions, vkDestroyDeferredOperationKHR)},
#endif
#if defined(VK_KHR_deferred_host_operations)
    {"vkGetDeferredOperationMaxConcurrencyKHR", "VK_KHR_deferred_host_operations", offsetof(DeviceFunctions, vkGetDeferredOperationMaxConcurrencyKHR)},
#endif
#if defined(VK_KHR_deferred_host_operations)
    {"vkGetDeferredOperationResultKHR", "VK_KHR_deferred_host_operations", offsetof(DeviceFunctions, vkGetDeferredOperationResultKHR)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCmdBeginConditionalRendering2EXT", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCmdBeginConditionalRendering2EXT)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCmdBeginTransformFeedback2EXT", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCmdBeginTransformFeedback2EXT)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCmdBindIndexBuffer3KHR", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCmdBindIndexBuffer3KHR)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCmdBindTransformFeedbackBuffers2EXT", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCmdBindTransformFeedbackBuffers2EXT)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCmdBindVertexBuffers3KHR", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCmdBindVertexBuffers3KHR)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCmdCopyImageToMemoryKHR", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCmdCopyImageToMemoryKHR)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCmdCopyMemoryKHR", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCmdCopyMemoryKHR)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCmdCopyMemoryToImageKHR", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCmdCopyMemoryToImageKHR)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCmdCopyQueryPoolResultsToMemoryKHR", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCmdCopyQueryPoolResultsToMemoryKHR)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCmdDispatchIndirect2KHR", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCmdDispatchIndirect2KHR)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCmdDrawIndexedIndirect2KHR", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCmdDrawIndexedIndirect2KHR)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCmdDrawIndexedIndirectCount2KHR", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCmdDrawIndexedIndirectCount2KHR)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCmdDrawIndirect2KHR", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCmdDrawIndirect2KHR)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCmdDrawIndirectByteCount2EXT", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCmdDrawIndirectByteCount2EXT)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCmdDrawIndirectCount2KHR", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCmdDrawIndirectCount2KHR)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCmdDrawMeshTasksIndirect2EXT", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCmdDrawMeshTasksIndirect2EXT)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCmdDrawMeshTasksIndirectCount2EXT", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCmdDrawMeshTasksIndirectCount2EXT)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCmdEndTransformFeedback2EXT", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCmdEndTransformFeedback2EXT)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCmdFillMemoryKHR", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCmdFillMemoryKHR)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCmdUpdateMemoryKHR", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCmdUpdateMemoryKHR)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCmdWriteMarkerToMemoryAMD", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCmdWriteMarkerToMemoryAMD)},
#endif
#if defined(VK_KHR_device_address_commands)
    {"vkCreateAccelerationStructure2KHR", "VK_KHR_device_address_commands", offsetof(DeviceFunctions, vkCreateAccelerationStructure2KHR)},
#endif
#if defined(VK_KHR_device_fault)
    {"vkGetDeviceFaultDebugInfoKHR", "VK_KHR_device_fault", offsetof(DeviceFunctions, vkGetDeviceFaultDebugInfoKHR)},
#endif
#if defined(VK_KHR_device_fault)
    {"vkGetDeviceFaultReportsKHR", "VK_KHR_device_fault", offsetof(DeviceFunctions, vkGetDeviceFaultReportsKHR)},
#endif
#if defined(VK_KHR_display_swapchain)
    {"vkCreateSharedSwapchainsKHR", "VK_KHR_display_swapchain", offsetof(DeviceFunctions, vkCreateSharedSwapchainsKHR)},
#endif
#if defined(VK_KHR_external_fence_fd)
    {"vkGetFenceFdKHR", "VK_KHR_external_fence_fd", offsetof(DeviceFunctions, vkGetFenceFdKHR)},
#endif
#if defined(VK_KHR_external_fence_fd)
    {"vkImportFenceFdKHR", "VK_KHR_external_fence_fd", offsetof(DeviceFunctions, vkImportFenceFdKHR)},
#endif
#if defined(VK_KHR_external_memory_fd)
    {"vkGetMemoryFdKHR", "VK_KHR_external_memory_fd", offsetof(DeviceFunctions, vkGetMemoryFdKHR)},
#endif
#if defined(VK_KHR_external_memory_fd)
    {"vkGetMemoryFdPropertiesKHR", "VK_KHR_external_memory_fd", offsetof(DeviceFunctions, vkGetMemoryFdPropertiesKHR)},
#endif
#if defined(VK_KHR_external_semaphore_fd)
    {"vkGetSemaphoreFdKHR", "VK_KHR_external_semaphore_fd", offsetof(DeviceFunctions, vkGetSemaphoreFdKHR)},
#endif
#if defined(VK_KHR_external_semaphore_fd)
    {"vkImportSemaphoreFdKHR", "VK_KHR_external_semaphore_fd", offsetof(DeviceFunctions, vkImportSemaphoreFdKHR)},
#endif
#if defined(VK_KHR_fragment_shading_rate)
    {"vkCmdSetFragmentShadingRateKHR", "VK_KHR_fragment_shading_rate", offsetof(DeviceFunctions, vkCmdSetFragmentShadingRateKHR)},
#endif
#if defined(VK_KHR_maintenance10)
    {"vkCmdEndRendering2KHR", "VK_KHR_maintenance10", offsetof(DeviceFunctions, vkCmdEndRendering2KHR)},
#endif
#if defined(VK_KHR_maintenance6)
    {"vkCmdBindDescriptorBufferEmbeddedSamplers2EXT", "VK_KHR_maintenance6", offsetof(DeviceFunctions, vkCmdBindDescriptorBufferEmbeddedSamplers2EXT)},
#endif
#if defined(VK_KHR_maintenance6)
    {"vkCmdSetDescriptorBufferOffsets2EXT", "VK_KHR_maintenance6", offsetof(DeviceFunctions, vkCmdSetDescriptorBufferOffsets2EXT)},
#endif
#if defined(VK_KHR_performance_query)
    {"vkAcquireProfilingLockKHR", "VK_KHR_performance_query", offsetof(DeviceFunctions, vkAcquireProfilingLockKHR)},
#endif
#if defined(VK_KHR_performance_query)
    {"vkReleaseProfilingLockKHR", "VK_KHR_performance_query", offsetof(DeviceFunctions, vkReleaseProfilingLockKHR)},
#endif
#if defined(VK_KHR_pipeline_binary)
    {"vkCreatePipelineBinariesKHR", "VK_KHR_pipeline_binary", offsetof(DeviceFunctions, vkCreatePipelineBinariesKHR)},
#endif
#if defined(VK_KHR_pipeline_binary)
    {"vkDestroyPipelineBinaryKHR", "VK_KHR_pipeline_binary", offsetof(DeviceFunctions, vkDestroyPipelineBinaryKHR)},
#endif
#if defined(VK_KHR_pipeline_binary)
    {"vkGetPipelineBinaryDataKHR", "VK_KHR_pipeline_binary", offsetof(DeviceFunctions, vkGetPipelineBinaryDataKHR)},
#endif
#if defined(VK_KHR_pipeline_binary)
    {"vkGetPipelineKeyKHR", "VK_KHR_pipeline_binary", offsetof(DeviceFunctions, vkGetPipelineKeyKHR)},
#endif
#if defined(VK_KHR_pipeline_binary)
    {"vkReleaseCapturedPipelineDataKHR", "VK_KHR_pipeline_binary", offsetof(DeviceFunctions, vkReleaseCapturedPipelineDataKHR)},
#endif
#if defined(VK_KHR_pipeline_executable_properties)
    {"vkGetPipelineExecutableInternalRepresentationsKHR", "VK_KHR_pipeline_executable_properties", offsetof(DeviceFunctions, vkGetPipelineExecutableInternalRepresentationsKHR)},
#endif
#if defined(VK_KHR_pipeline_executable_properties)
    {"vkGetPipelineExecutablePropertiesKHR", "VK_KHR_pipeline_executable_properties", offsetof(DeviceFunctions, vkGetPipelineExecutablePropertiesKHR)},
#endif
#if defined(VK_KHR_pipeline_executable_properties)
    {"vkGetPipelineExecutableStatisticsKHR", "VK_KHR_pipeline_executable_properties", offsetof(DeviceFunctions, vkGetPipelineExecutableStatisticsKHR)},
#endif
#if defined(VK_KHR_present_wait)
    {"vkWaitForPresentKHR", "VK_KHR_present_wait", offsetof(DeviceFunctions, vkWaitForPresentKHR)},
#endif
#if defined(VK_KHR_present_wait2)
    {"vkWaitForPresent2KHR", "VK_KHR_present_wait2", offsetof(DeviceFunctions, vkWaitForPresent2KHR)},
#endif
#if defined(VK_KHR_ray_tracing_maintenance1)
    {"vkCmdTraceRaysIndirect2KHR", "VK_KHR_ray_tracing_maintenance1", offsetof(DeviceFunctions, vkCmdTraceRaysIndirect2KHR)},
#endif
#if defined(VK_KHR_ray_tracing_pipeline)
    {"vkCmdSetRayTracingPipelineStackSizeKHR", "VK_KHR_ray_tracing_pipeline", offsetof(DeviceFunctions, vkCmdSetRayTracingPipelineStackSizeKHR)},
#endif
#if defined(VK_KHR_ray_tracing_pipeline)
    {"vkCmdTraceRaysIndirectKHR", "VK_KHR_ray_tracing_pipeline", offsetof(DeviceFunctions, vkCmdTraceRaysIndirectKHR)},
#endif
#if defined(VK_KHR_ray_tracing_pipeline)
    {"vkCmdTraceRaysKHR", "VK_KHR_ray_tracing_pipeline", offsetof(DeviceFunctions, vkCmdTraceRaysKHR)},
#endif
#if defined(VK_KHR_ray_tracing_pipeline)
    {"vkCreateRayTracingPipelinesKHR", "VK_KHR_ray_tracing_pipeline", offsetof(DeviceFunctions, vkCreateRayTracingPipelinesKHR)},
#endif
#if defined(VK_KHR_ray_tracing_pipeline)
    {"vkGetRayTracingCaptureReplayShaderGroupHandlesKHR", "VK_KHR_ray_tracing_pipeline", offsetof(DeviceFunctions, vkGetRayTracingCaptureReplayShaderGroupHandlesKHR)},
#endif
#if defined(VK_KHR_ray_tracing_pipeline)
    {"vkGetRayTracingShaderGroupHandlesKHR", "VK_KHR_ray_tracing_pipeline", offsetof(DeviceFunctions, vkGetRayTracingShaderGroupHandlesKHR)},
#endif
#if defined(VK_KHR_ray_tracing_pipeline)
    {"vkGetRayTracingShaderGroupStackSizeKHR", "VK_KHR_ray_tracing_pipeline", offsetof(DeviceFunctions, vkGetRayTracingShaderGroupStackSizeKHR)},
#endif
#if defined(VK_KHR_shared_presentable_image)
    {"vkGetSwapchainStatusKHR", "VK_KHR_shared_presentable_image", offsetof(DeviceFunctions, vkGetSwapchainStatusKHR)},
#endif
#if defined(VK_KHR_swapchain)
    {"vkAcquireNextImage2KHR", "VK_KHR_swapchain", offsetof(DeviceFunctions, vkAcquireNextImage2KHR)},
#endif
#if defined(VK_KHR_swapchain)
    {"vkAcquireNextImageKHR", "VK_KHR_swapchain", offsetof(DeviceFunctions, vkAcquireNextImageKHR)},
#endif
#if defined(VK_KHR_swapchain)
    {"vkCreateSwapchainKHR", "VK_KHR_swapchain", offsetof(DeviceFunctions, vkCreateSwapchainKHR)},
#endif
#if defined(VK_KHR_swapchain)
    {"vkDestroySwapchainKHR", "VK_KHR_swapchain", offsetof(DeviceFunctions, vkDestroySwapchainKHR)},
#endif
#if defined(VK_KHR_swapchain)
    {"vkGetDeviceGroupPresentCapabilitiesKHR", "VK_KHR_swapchain", offsetof(DeviceFunctions, vkGetDeviceGroupPresentCapabilitiesKHR)},
#endif
#if defined(VK_KHR_swapchain)
    {"vkGetDeviceGroupSurfacePresentModesKHR", "VK_KHR_swapchain", offsetof(DeviceFunctions, vkGetDeviceGroupSurfacePresentModesKHR)},
#endif
#if defined(VK_KHR_swapchain)
    {"vkGetSwapchainImagesKHR", "VK_KHR_swapchain", offsetof(DeviceFunctions, vkGetSwapchainImagesKHR)},
#endif
#if defined(VK_KHR_swapchain)
    {"vkQueuePresentKHR", "VK_KHR_swapchain", offsetof(DeviceFunctions, vkQueuePresentKHR)},
#endif
#if defined(VK_KHR_swapchain_maintenance1)
    {"vkReleaseSwapchainImagesKHR", "VK_KHR_swapchain_maintenance1", offsetof(DeviceFunctions, vkReleaseSwapchainImagesKHR)},
#endif
#if defined(VK_KHR_video_decode_queue)
    {"vkCmdDecodeVideoKHR", "VK_KHR_video_decode_queue", offsetof(DeviceFunctions, vkCmdDecodeVideoKHR)},
#endif
#if defined(VK_KHR_video_encode_queue)
    {"vkCmdEncodeVideoKHR", "VK_KHR_video_encode_queue", offsetof(DeviceFunctions, vkCmdEncodeVideoKHR)},
#endif
#if defined(VK_KHR_video_encode_queue)
    {"vkGetEncodedVideoSessionParametersKHR", "VK_KHR_video_encode_queue", offsetof(DeviceFunctions, vkGetEncodedVideoSessionParametersKHR)},
#endif
#if defined(VK_KHR_video_queue)
    {"vkBindVideoSessionMemoryKHR", "VK_KHR_video_queue", offsetof(DeviceFunctions, vkBindVideoSessionMemoryKHR)},
#endif
#if defined(VK_KHR_video_queue)
    {"vkCmdBeginVideoCodingKHR", "VK_KHR_video_queue", offsetof(DeviceFunctions, vkCmdBeginVideoCodingKHR)},
#endif
#if defined(VK_KHR_video_queue)
    {"vkCmdControlVideoCodingKHR", "VK_KHR_video_queue", offsetof(DeviceFunctions, vkCmdControlVideoCodingKHR)},
#endif
#if defined(VK_KHR_video_queue)
    {"vkCmdEndVideoCodingKHR", "VK_KHR_video_queue", offsetof(DeviceFunctions, vkCmdEndVideoCodingKHR)},
#endif
#if defined(VK_KHR_video_queue)
    {"vkCreateVideoSessionKHR", "VK_KHR_video_queue", offsetof(DeviceFunctions, vkCreateVideoSessionKHR)},
#endif
#if defined(VK_KHR_video_queue)
    {"vkCreateVideoSessionParametersKHR", "VK_KHR_video_queue", offsetof(DeviceFunctions, vkCreateVideoSessionParametersKHR)},
#endif
#if defined(VK_KHR_video_queue)
    {"vkDestroyVideoSessionKHR", "VK_KHR_video_queue", offsetof(DeviceFunctions, vkDestroyVideoSessionKHR)},
#endif
#if defined(VK_KHR_video_queue)
    {"vkDestroyVideoSessionParametersKHR", "VK_KHR_video_queue", offsetof(DeviceFunctions, vkDestroyVideoSessionParametersKHR)},
#endif
#if defined(VK_KHR_video_queue)
    {"vkGetVideoSessionMemoryRequirementsKHR", "VK_KHR_video_queue", offsetof(DeviceFunctions, vkGetVideoSessionMemoryRequirementsKHR)},
#endif
#if defined(VK_KHR_video_queue)
    {"vkUpdateVideoSessionParametersKHR", "VK_KHR_video_queue", offsetof(DeviceFunctions, vkUpdateVideoSessionParametersKHR)},
#endif
#if defined(VK_NVX_binary_import)
    {"vkCmdCuLaunchKernelNVX", "VK_NVX_binary_import", offsetof(DeviceFunctions, vkCmdCuLaunchKernelNVX)},
#endif
#if defined(VK_NVX_binary_import)
    {"vkCreateCuFunctionNVX", "VK_NVX_binary_import", offsetof(DeviceFunctions, vkCreateCuFunctionNVX)},
#endif
#if defined(VK_NVX_binary_import)
    {"vkCreateCuModuleNVX", "VK_NVX_binary_import", offsetof(DeviceFunctions, vkCreateCuModuleNVX)},
#endif
#if defined(VK_NVX_binary_import)
    {"vkDestroyCuFunctionNVX", "VK_NVX_binary_import", offsetof(DeviceFunctions, vkDestroyCuFunctionNVX)},
#endif
#if defined(VK_NVX_binary_import)
    {"vkDestroyCuModuleNVX", "VK_NVX_binary_import", offsetof(DeviceFunctions, vkDestroyCuModuleNVX)},
#endif
#if defined(VK_NVX_image_view_handle) && (VK_HEADER_VERSION > 275)
    {"vkGetDeviceCombinedImageSamplerIndexNVX", "VK_NVX_image_view_handle", offsetof(DeviceFunctions, vkGetDeviceCombinedImageSamplerIndexNVX)},
#endif
#if defined(VK_NVX_image_view_handle)
    {"vkGetImageViewAddressNVX", "VK_NVX_image_view_handle", offsetof(DeviceFunctions, vkGetImageViewAddressNVX)},
#endif
#if defined(VK_NVX_image_view_handle) && (VK_HEADER_VERSION > 275)
    {"vkGetImageViewHandle64NVX", "VK_NVX_image_view_handle", offsetof(DeviceFunctions, vkGetImageViewHandle64NVX)},
#endif
#if defined(VK_NVX_image_view_handle) && (VK_HEADER_VERSION > 275)
    {"vkGetImageViewHandleNVX", "VK_NVX_image_view_handle", offsetof(DeviceFunctions, vkGetImageViewHandleNVX)},
#endif
#if defined(VK_NV_clip_space_w_scaling)
    {"vkCmdSetViewportWScalingNV", "VK_NV_clip_space_w_scaling", offsetof(DeviceFunctions, vkCmdSetViewportWScalingNV)},
#endif
#if defined(VK_NV_cluster_acceleration_structure)
    {"vkCmdBuildClusterAccelerationStructureIndirectNV", "VK_NV_cluster_acceleration_structure", offsetof(DeviceFunctions, vkCmdBuildClusterAccelerationStructureIndirectNV)},
#endif
#if defined(VK_NV_cluster_acceleration_structure)
    {"vkGetClusterAccelerationStructureBuildSizesNV", "VK_NV_cluster_acceleration_structure", offsetof(DeviceFunctions, vkGetClusterAccelerationStructureBuildSizesNV)},
#endif
#if defined(VK_NV_compute_occupancy_priority)
    {"vkCmdSetComputeOccupancyPriorityNV", "VK_NV_compute_occupancy_priority", offsetof(DeviceFunctions, vkCmdSetComputeOccupancyPriorityNV)},
#endif
#if defined(VK_NV_cooperative_vector)
    {"vkCmdConvertCooperativeVectorMatrixNV", "VK_NV_cooperative_vector", offsetof(DeviceFunctions, vkCmdConvertCooperativeVectorMatrixNV)},
#endif
#if defined(VK_NV_cooperative_vector)
    {"vkConvertCooperativeVectorMatrixNV", "VK_NV_cooperative_vector", offsetof(DeviceFunctions, vkConvertCooperativeVectorMatrixNV)},
#endif
#if defined(VK_NV_copy_memory_indirect)
    {"vkCmdCopyMemoryIndirectNV", "VK_NV_copy_memory_indirect", offsetof(DeviceFunctions, vkCmdCopyMemoryIndirectNV)},
#endif
#if defined(VK_NV_copy_memory_indirect)
    {"vkCmdCopyMemoryToImageIndirectNV", "VK_NV_copy_memory_indirect", offsetof(DeviceFunctions, vkCmdCopyMemoryToImageIndirectNV)},
#endif
#if defined(VK_NV_device_diagnostic_checkpoints)
    {"vkCmdSetCheckpointNV", "VK_NV_device_diagnostic_checkpoints", offsetof(DeviceFunctions, vkCmdSetCheckpointNV)},
#endif
#if defined(VK_NV_device_diagnostic_checkpoints)
    {"vkGetQueueCheckpointData2NV", "VK_NV_device_diagnostic_checkpoints", offsetof(DeviceFunctions, vkGetQueueCheckpointData2NV)},
#endif
#if defined(VK_NV_device_diagnostic_checkpoints)
    {"vkGetQueueCheckpointDataNV", "VK_NV_device_diagnostic_checkpoints", offsetof(DeviceFunctions, vkGetQueueCheckpointDataNV)},
#endif
#if defined(VK_NV_device_generated_commands)
    {"vkCmdBindPipelineShaderGroupNV", "VK_NV_device_generated_commands", offsetof(DeviceFunctions, vkCmdBindPipelineShaderGroupNV)},
#endif
#if defined(VK_NV_device_generated_commands)
    {"vkCmdExecuteGeneratedCommandsNV", "VK_NV_device_generated_commands", offsetof(DeviceFunctions, vkCmdExecuteGeneratedCommandsNV)},
#endif
#if defined(VK_NV_device_generated_commands)
    {"vkCmdPreprocessGeneratedCommandsNV", "VK_NV_device_generated_commands", offsetof(DeviceFunctions, vkCmdPreprocessGeneratedCommandsNV)},
#endif
#if defined(VK_NV_device_generated_commands)
    {"vkCreateIndirectCommandsLayoutNV", "VK_NV_device_generated_commands", offsetof(DeviceFunctions, vkCreateIndirectCommandsLayoutNV)},
#endif
#if defined(VK_NV_device_generated_commands)
    {"vkDestroyIndirectCommandsLayoutNV", "VK_NV_device_generated_commands", offsetof(DeviceFunctions, vkDestroyIndirectCommandsLayoutNV)},
#endif
#if defined(VK_NV_device_generated_commands)
    {"vkGetGeneratedCommandsMemoryRequirementsNV", "VK_NV_device_generated_commands", offsetof(DeviceFunctions, vkGetGeneratedCommandsMemoryRequirementsNV)},
#endif
#if defined(VK_NV_device_generated_commands_compute)
    {"vkCmdUpdatePipelineIndirectBufferNV", "VK_NV_device_generated_commands_compute", offsetof(DeviceFunctions, vkCmdUpdatePipelineIndirectBufferNV)},
#endif
#if defined(VK_NV_device_generated_commands_compute)
    {"vkGetPipelineIndirectDeviceAddressNV", "VK_NV_device_generated_commands_compute", offsetof(DeviceFunctions, vkGetPipelineIndirectDeviceAddressNV)},
#endif
#if defined(VK_NV_device_generated_commands_compute)
    {"vkGetPipelineIndirectMemoryRequirementsNV", "VK_NV_device_generated_commands_compute", offsetof(DeviceFunctions, vkGetPipelineIndirectMemoryRequirementsNV)},
#endif
#if defined(VK_NV_external_compute_queue)
    {"vkCreateExternalComputeQueueNV", "VK_NV_external_compute_queue", offsetof(DeviceFunctions, vkCreateExternalComputeQueueNV)},
#endif
#if defined(VK_NV_external_compute_queue)
    {"vkDestroyExternalComputeQueueNV", "VK_NV_external_compute_queue", offsetof(DeviceFunctions, vkDestroyExternalComputeQueueNV)},
#endif
#if defined(VK_NV_external_memory_rdma)
    {"vkGetMemoryRemoteAddressNV", "VK_NV_external_memory_rdma", offsetof(DeviceFunctions, vkGetMemoryRemoteAddressNV)},
#endif
#if defined(VK_NV_fragment_shading_rate_enums)
    {"vkCmdSetFragmentShadingRateEnumNV", "VK_NV_fragment_shading_rate_enums", offsetof(DeviceFunctions, vkCmdSetFragmentShadingRateEnumNV)},
#endif
#if defined(VK_NV_low_latency) && (VK_HEADER_VERSION > 275)
    {"vkGetLatencyTimingsLegacyNV", "VK_NV_low_latency", offsetof(DeviceFunctions, vkGetLatencyTimingsLegacyNV)},
#endif
#if defined(VK_NV_low_latency) && (VK_HEADER_VERSION > 275)
    {"vkGetSleepStatusLegacyNV", "VK_NV_low_latency", offsetof(DeviceFunctions, vkGetSleepStatusLegacyNV)},
#endif
#if defined(VK_NV_low_latency) && (VK_HEADER_VERSION > 275)
    {"vkLatencySleepLegacyNV", "VK_NV_low_latency", offsetof(DeviceFunctions, vkLatencySleepLegacyNV)},
#endif
#if defined(VK_NV_low_latency) && (VK_HEADER_VERSION > 275)
    {"vkQueueNotifyOutOfBandLegacyNV", "VK_NV_low_latency", offsetof(DeviceFunctions, vkQueueNotifyOutOfBandLegacyNV)},
#endif
#if defined(VK_NV_low_latency) && (VK_HEADER_VERSION > 275)
    {"vkSetLatencyMarkerLegacyNV", "VK_NV_low_latency", offsetof(DeviceFunctions, vkSetLatencyMarkerLegacyNV)},
#endif
#if defined(VK_NV_low_latency) && (VK_HEADER_VERSION > 275)
    {"vkSetLatencySleepModeLegacyNV", "VK_NV_low_latency", offsetof(DeviceFunctions, vkSetLatencySleepModeLegacyNV)},
#endif
#if defined(VK_NV_low_latency) && (VK_HEADER_VERSION > 275)
    {"vkShutdownLatencyDeviceLegacyNV", "VK_NV_low_latency", offsetof(DeviceFunctions, vkShutdownLatencyDeviceLegacyNV)},
#endif
#if defined(VK_NV_low_latency2) && (VK_HEADER_VERSION > 275)
    {"vkGetLatencyTimingsNV", "VK_NV_low_latency2", offsetof(DeviceFunctions, vkGetLatencyTimingsNV)},
#endif
#if defined(VK_NV_low_latency2) && (VK_HEADER_VERSION > 275)
    {"vkLatencySleepNV", "VK_NV_low_latency2", offsetof(DeviceFunctions, vkLatencySleepNV)},
#endif
#if defined(VK_NV_low_latency2) && (VK_HEADER_VERSION > 275)
    {"vkQueueNotifyOutOfBandNV", "VK_NV_low_latency2", offsetof(DeviceFunctions, vkQueueNotifyOutOfBandNV)},
#endif
#if defined(VK_NV_low_latency2) && (VK_HEADER_VERSION > 275)
    {"vkSetLatencyMarkerNV", "VK_NV_low_latency2", offsetof(DeviceFunctions, vkSetLatencyMarkerNV)},
#endif
#if defined(VK_NV_low_latency2) && (VK_HEADER_VERSION > 275)
    {"vkSetLatencySleepModeNV", "VK_NV_low_latency2", offsetof(DeviceFunctions, vkSetLatencySleepModeNV)},
#endif
#if defined(VK_NV_memory_decompression)
    {"vkCmdDecompressMemoryIndirectCountNV", "VK_NV_memory_decompression", offsetof(DeviceFunctions, vkCmdDecompressMemoryIndirectCountNV)},
#endif
#if defined(VK_NV_memory_decompression)
    {"vkCmdDecompressMemoryNV", "VK_NV_memory_decompression", offsetof(DeviceFunctions, vkCmdDecompressMemoryNV)},
#endif
#if defined(VK_NV_mesh_shader)
    {"vkCmdDrawMeshTasksIndirectCountNV", "VK_NV_mesh_shader", offsetof(DeviceFunctions, vkCmdDrawMeshTasksIndirectCountNV)},
#endif
#if defined(VK_NV_mesh_shader)
    {"vkCmdDrawMeshTasksIndirectNV", "VK_NV_mesh_shader", offsetof(DeviceFunctions, vkCmdDrawMeshTasksIndirectNV)},
#endif
#if defined(VK_NV_mesh_shader)
    {"vkCmdDrawMeshTasksNV", "VK_NV_mesh_shader", offsetof(DeviceFunctions, vkCmdDrawMeshTasksNV)},
#endif
#if defined(VK_NV_optical_flow)
    {"vkBindOpticalFlowSessionImageNV", "VK_NV_optical_flow", offsetof(DeviceFunctions, vkBindOpticalFlowSessionImageNV)},
#endif
#if defined(VK_NV_optical_flow)
    {"vkCmdOpticalFlowExecuteNV", "VK_NV_optical_flow", offsetof(DeviceFunctions, vkCmdOpticalFlowExecuteNV)},
#endif
#if defined(VK_NV_optical_flow)
    {"vkCreateOpticalFlowSessionNV", "VK_NV_optical_flow", offsetof(DeviceFunctions, vkCreateOpticalFlowSessionNV)},
#endif
#if defined(VK_NV_optical_flow)
    {"vkDestroyOpticalFlowSessionNV", "VK_NV_optical_flow", offsetof(DeviceFunctions, vkDestroyOpticalFlowSessionNV)},
#endif
#if defined(VK_NV_partitioned_acceleration_structure)
    {"vkCmdBuildPartitionedAccelerationStructuresNV", "VK_NV_partitioned_acceleration_structure", offsetof(DeviceFunctions, vkCmdBuildPartitionedAccelerationStructuresNV)},
#endif
#if defined(VK_NV_partitioned_acceleration_structure)
    {"vkGetPartitionedAccelerationStructuresBuildSizesNV", "VK_NV_partitioned_acceleration_structure", offsetof(DeviceFunctions, vkGetPartitionedAccelerationStructuresBuildSizesNV)},
#endif
#if defined(VK_NV_ray_tracing)
    {"vkBindAccelerationStructureMemoryNV", "VK_NV_ray_tracing", offsetof(DeviceFunctions, vkBindAccelerationStructureMemoryNV)},
#endif
#if defined(VK_NV_ray_tracing)
    {"vkCmdBuildAccelerationStructureNV", "VK_NV_ray_tracing", offsetof(DeviceFunctions, vkCmdBuildAccelerationStructureNV)},
#endif
#if defined(VK_NV_ray_tracing)
    {"vkCmdCopyAccelerationStructureNV", "VK_NV_ray_tracing", offsetof(DeviceFunctions, vkCmdCopyAccelerationStructureNV)},
#endif
#if defined(VK_NV_ray_tracing)
    {"vkCmdTraceRaysNV", "VK_NV_ray_tracing", offsetof(DeviceFunctions, vkCmdTraceRaysNV)},
#endif
#if defined(VK_NV_ray_tracing)
    {"vkCmdWriteAccelerationStructuresPropertiesNV", "VK_NV_ray_tracing", offsetof(DeviceFunctions, vkCmdWriteAccelerationStructuresPropertiesNV)},
#endif
#if defined(VK_NV_ray_tracing)
    {"vkCompileDeferredNV", "VK_NV_ray_tracing", offsetof(DeviceFunctions, vkCompileDeferredNV)},
#endif
#if defined(VK_NV_ray_tracing)
    {"vkCreateAccelerationStructureNV", "VK_NV_ray_tracing", offsetof(DeviceFunctions, vkCreateAccelerationStructureNV)},
#endif
#if defined(VK_NV_ray_tracing)
    {"vkCreateRayTracingPipelinesNV", "VK_NV_ray_tracing", offsetof(DeviceFunctions, vkCreateRayTracingPipelinesNV)},
#endif
#if defined(VK_NV_ray_tracing)
    {"vkDestroyAccelerationStructureNV", "VK_NV_ray_tracing", offsetof(DeviceFunctions, vkDestroyAccelerationStructureNV)},
#endif
#if defined(VK_NV_ray_tracing)
    {"vkGetAccelerationStructureHandleNV", "VK_NV_ray_tracing", offsetof(DeviceFunctions, vkGetAccelerationStructureHandleNV)},
#endif
#if defined(VK_NV_ray_tracing)
    {"vkGetAccelerationStructureMemoryRequirementsNV", "VK_NV_ray_tracing", offsetof(DeviceFunctions, vkGetAccelerationStructureMemoryRequirementsNV)},
#endif
#if defined(VK_NV_scissor_exclusive)
    {"vkCmdSetExclusiveScissorEnableNV", "VK_NV_scissor_exclusive", offsetof(DeviceFunctions, vkCmdSetExclusiveScissorEnableNV)},
#endif
#if defined(VK_NV_scissor_exclusive)
    {"vkCmdSetExclusiveScissorNV", "VK_NV_scissor_exclusive", offsetof(DeviceFunctions, vkCmdSetExclusiveScissorNV)},
#endif
#if defined(VK_NV_shading_rate_image)
    {"vkCmdBindShadingRateImageNV", "VK_NV_shading_rate_image", offsetof(DeviceFunctions, vkCmdBindShadingRateImageNV)},
#endif
#if defined(VK_NV_shading_rate_image)
    {"vkCmdSetCoarseSampleOrderNV", "VK_NV_shading_rate_image", offsetof(DeviceFunctions, vkCmdSetCoarseSampleOrderNV)},
#endif
#if defined(VK_NV_shading_rate_image)
    {"vkCmdSetViewportShadingRatePaletteNV", "VK_NV_shading_rate_image", offsetof(DeviceFunctions, vkCmdSetViewportShadingRatePaletteNV)},
#endif
#if defined(VK_QCOM_queue_perf_hint)
    {"vkQueueSetPerfHintQCOM", "VK_QCOM_queue_perf_hint", offsetof(DeviceFunctions, vkQueueSetPerfHintQCOM)},
#endif
#if defined(VK_QCOM_tile_memory_heap)
    {"vkCmdBindTileMemoryQCOM", "VK_QCOM_tile_memory_heap", offsetof(DeviceFunctions, vkCmdBindTileMemoryQCOM)},
#endif
#if defined(VK_QCOM_tile_properties)
    {"vkGetDynamicRenderingTilePropertiesQCOM", "VK_QCOM_tile_properties", offsetof(DeviceFunctions, vkGetDynamicRenderingTilePropertiesQCOM)},
#endif
#if defined(VK_QCOM_tile_properties)
    {"vkGetFramebufferTilePropertiesQCOM", "VK_QCOM_tile_properties", offsetof(DeviceFunctions, vkGetFramebufferTilePropertiesQCOM)},
#endif
#if defined(VK_QCOM_tile_shading)
    {"vkCmdBeginPerTileExecutionQCOM", "VK_QCOM_tile_shading", offsetof(DeviceFunctions, vkCmdBeginPerTileExecutionQCOM)},
#endif
#if defined(VK_QCOM_tile_shading)
    {"vkCmdDispatchTileQCOM", "VK_QCOM_tile_shading", offsetof(DeviceFunctions, vkCmdDispatchTileQCOM)},
#endif
#if defined(VK_QCOM_tile_shading)
    {"vkCmdEndPerTileExecutionQCOM", "VK_QCOM_tile_shading", offsetof(DeviceFunctions, vkCmdEndPerTileExecutionQCOM)},
#endif
#if defined(VK_VALVE_descriptor_set_host_mapping)
    {"vkGetDescriptorSetHostMappingVALVE", "VK_VALVE_descriptor_set_host_mapping", offsetof(DeviceFunctions, vkGetDescriptorSetHostMappingVALVE)},
#endif
#if defined(VK_VALVE_descriptor_set_host_mapping)
    {"vkGetDescriptorSetLayoutHostMappingInfoVALVE", "VK_VALVE_descriptor_set_host_mapping", offsetof(DeviceFunctions, vkGetDescriptorSetLayoutHostMappingInfoVALVE)},
#endif
};

} // namespace FRG::Devices
