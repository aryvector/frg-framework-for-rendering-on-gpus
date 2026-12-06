/**
 * @file    FeatureStructs.hpp
 * @brief   Every Vulkan feature structure, its type, its name and its VkBool32 members, from the Vulkan registry.
 * @details Generated from the Vulkan registry (vk.xml) by the maintainer bundle's gen_device_tables.py. Do not edit.
 *          Every structure that extends VkPhysicalDeviceFeatures2 in vulkan_core.h: its type, its name, where it comes
 *          from, and its VkBool32 members by name. DeviceFeatureSet (Lesson 06) reads it to fill and to name features.
 *          Each entry is inside #ifdef of the macro vulkan_core.h defines for its extension or version, so an older
 *          Vulkan header compiles it too, with fewer entries.
 */
#pragma once

#include <cstddef>
#include <span>
#include <string_view>

#include <vulkan/vulkan_core.h>

namespace FRG::Devices
{

/// One VkBool32 member of a feature structure: where it is, and its name.
struct FeatureMember final
{
    size_t           offset;   ///< from the start of the structure
    std::string_view name;
};

/// One feature structure, as the registry describes it.
struct FeatureStructInfo final
{
    VkStructureType               sType;
    std::string_view              name;        ///< "VkPhysicalDeviceMeshShaderFeaturesEXT"
    std::string_view              extension;   ///< the extension that brings it, or empty for core Vulkan
    std::string_view              version;     ///< for core Vulkan: "1.1" ... ; empty for an extension
    size_t                        size;        ///< sizeof the structure
    std::span<const FeatureMember> members;    ///< its VkBool32 members, in order
};

/// The VkStructureType of a feature structure, by its C type: kFeatureSType<VkPhysicalDeviceMeshShaderFeaturesEXT>.
/// VkPhysicalDeviceFeatures, which has no sType of its own, travels inside VkPhysicalDeviceFeatures2: that is its type here.
template <class S> inline constexpr VkStructureType kFeatureSType = VK_STRUCTURE_TYPE_MAX_ENUM;
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
#if defined(VK_VERSION_1_1)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevice16BitStorageFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_16BIT_STORAGE_FEATURES;
#endif
#if defined(VK_EXT_4444_formats)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevice4444FormatsFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_4444_FORMATS_FEATURES_EXT;
#endif
#if defined(VK_VERSION_1_2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevice8BitStorageFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_8BIT_STORAGE_FEATURES;
#endif
#if defined(VK_EXT_astc_decode_mode)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceASTCDecodeFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ASTC_DECODE_FEATURES_EXT;
#endif
#if defined(VK_KHR_acceleration_structure)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceAccelerationStructureFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR;
#endif
#if defined(VK_EXT_device_address_binding_report)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceAddressBindingReportFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ADDRESS_BINDING_REPORT_FEATURES_EXT;
#endif
#if defined(VK_SEC_amigo_profiling)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceAmigoProfilingFeaturesSEC> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_AMIGO_PROFILING_FEATURES_SEC;
#endif
#if defined(VK_AMD_anti_lag)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceAntiLagFeaturesAMD> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ANTI_LAG_FEATURES_AMD;
#endif
#if defined(VK_EXT_attachment_feedback_loop_dynamic_state)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceAttachmentFeedbackLoopDynamicStateFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ATTACHMENT_FEEDBACK_LOOP_DYNAMIC_STATE_FEATURES_EXT;
#endif
#if defined(VK_EXT_attachment_feedback_loop_layout)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceAttachmentFeedbackLoopLayoutFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ATTACHMENT_FEEDBACK_LOOP_LAYOUT_FEATURES_EXT;
#endif
#if defined(VK_EXT_blend_operation_advanced)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceBlendOperationAdvancedFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BLEND_OPERATION_ADVANCED_FEATURES_EXT;
#endif
#if defined(VK_EXT_border_color_swizzle)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceBorderColorSwizzleFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BORDER_COLOR_SWIZZLE_FEATURES_EXT;
#endif
#if defined(VK_VERSION_1_2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceBufferDeviceAddressFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES;
#endif
#if defined(VK_EXT_buffer_device_address)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceBufferDeviceAddressFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES_EXT;
#endif
#if defined(VK_NV_cluster_acceleration_structure)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceClusterAccelerationStructureFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CLUSTER_ACCELERATION_STRUCTURE_FEATURES_NV;
#endif
#if defined(VK_HUAWEI_cluster_culling_shader)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CLUSTER_CULLING_SHADER_FEATURES_HUAWEI;
#endif
#if defined(VK_AMD_device_coherent_memory)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceCoherentMemoryFeaturesAMD> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COHERENT_MEMORY_FEATURES_AMD;
#endif
#if defined(VK_EXT_color_write_enable)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceColorWriteEnableFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COLOR_WRITE_ENABLE_FEATURES_EXT;
#endif
#if defined(VK_NV_command_buffer_inheritance)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceCommandBufferInheritanceFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COMMAND_BUFFER_INHERITANCE_FEATURES_NV;
#endif
#if defined(VK_NV_compute_occupancy_priority)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceComputeOccupancyPriorityFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COMPUTE_OCCUPANCY_PRIORITY_FEATURES_NV;
#endif
#if defined(VK_KHR_compute_shader_derivatives)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceComputeShaderDerivativesFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COMPUTE_SHADER_DERIVATIVES_FEATURES_KHR;
#endif
#if defined(VK_EXT_conditional_rendering)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceConditionalRenderingFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CONDITIONAL_RENDERING_FEATURES_EXT;
#endif
#if defined(VK_NV_cooperative_matrix2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceCooperativeMatrix2FeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_2_FEATURES_NV;
#endif
#if defined(VK_QCOM_cooperative_matrix_conversion)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceCooperativeMatrixConversionFeaturesQCOM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_CONVERSION_FEATURES_QCOM;
#endif
#if defined(VK_NV_cooperative_matrix_decode_vector)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceCooperativeMatrixDecodeVectorFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_DECODE_VECTOR_FEATURES_NV;
#endif
#if defined(VK_KHR_cooperative_matrix)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceCooperativeMatrixFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_FEATURES_KHR;
#endif
#if defined(VK_NV_cooperative_matrix)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceCooperativeMatrixFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_FEATURES_NV;
#endif
#if defined(VK_NV_cooperative_vector)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceCooperativeVectorFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_VECTOR_FEATURES_NV;
#endif
#if defined(VK_KHR_copy_memory_indirect)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceCopyMemoryIndirectFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COPY_MEMORY_INDIRECT_FEATURES_KHR;
#endif
#if defined(VK_NV_copy_memory_indirect)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceCopyMemoryIndirectFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COPY_MEMORY_INDIRECT_FEATURES_NV;
#endif
#if defined(VK_NV_corner_sampled_image)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceCornerSampledImageFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CORNER_SAMPLED_IMAGE_FEATURES_NV;
#endif
#if defined(VK_NV_coverage_reduction_mode)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceCoverageReductionModeFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COVERAGE_REDUCTION_MODE_FEATURES_NV;
#endif
#if defined(VK_QCOM_filter_cubic_clamp)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceCubicClampFeaturesQCOM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CUBIC_CLAMP_FEATURES_QCOM;
#endif
#if defined(VK_QCOM_filter_cubic_weights)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceCubicWeightsFeaturesQCOM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CUBIC_WEIGHTS_FEATURES_QCOM;
#endif
#if defined(VK_EXT_custom_border_color)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceCustomBorderColorFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CUSTOM_BORDER_COLOR_FEATURES_EXT;
#endif
#if defined(VK_EXT_custom_resolve)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceCustomResolveFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CUSTOM_RESOLVE_FEATURES_EXT;
#endif
#if defined(VK_ARM_data_graph)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDataGraphFeaturesARM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DATA_GRAPH_FEATURES_ARM;
#endif
#if defined(VK_QCOM_data_graph_model)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDataGraphModelFeaturesQCOM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DATA_GRAPH_MODEL_FEATURES_QCOM;
#endif
#if defined(VK_ARM_data_graph_neural_accelerator_statistics)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDataGraphNeuralAcceleratorStatisticsFeaturesARM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DATA_GRAPH_NEURAL_ACCELERATOR_STATISTICS_FEATURES_ARM;
#endif
#if defined(VK_ARM_data_graph_optical_flow)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDataGraphOpticalFlowFeaturesARM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DATA_GRAPH_OPTICAL_FLOW_FEATURES_ARM;
#endif
#if defined(VK_NV_dedicated_allocation_image_aliasing)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDedicatedAllocationImageAliasingFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEDICATED_ALLOCATION_IMAGE_ALIASING_FEATURES_NV;
#endif
#if defined(VK_EXT_depth_bias_control)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDepthBiasControlFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_BIAS_CONTROL_FEATURES_EXT;
#endif
#if defined(VK_EXT_depth_clamp_control)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDepthClampControlFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLAMP_CONTROL_FEATURES_EXT;
#endif
#if defined(VK_KHR_depth_clamp_zero_one)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDepthClampZeroOneFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLAMP_ZERO_ONE_FEATURES_KHR;
#endif
#if defined(VK_EXT_depth_clip_control)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDepthClipControlFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLIP_CONTROL_FEATURES_EXT;
#endif
#if defined(VK_EXT_depth_clip_enable)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDepthClipEnableFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLIP_ENABLE_FEATURES_EXT;
#endif
#if defined(VK_EXT_descriptor_buffer)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDescriptorBufferFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_BUFFER_FEATURES_EXT;
#endif
#if defined(VK_ARM_tensors)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDescriptorBufferTensorFeaturesARM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_BUFFER_TENSOR_FEATURES_ARM;
#endif
#if defined(VK_EXT_descriptor_heap)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDescriptorHeapFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_HEAP_FEATURES_EXT;
#endif
#if defined(VK_VERSION_1_2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDescriptorIndexingFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES;
#endif
#if defined(VK_NV_descriptor_pool_overallocation)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDescriptorPoolOverallocationFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_POOL_OVERALLOCATION_FEATURES_NV;
#endif
#if defined(VK_VALVE_descriptor_set_host_mapping)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDescriptorSetHostMappingFeaturesVALVE> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_SET_HOST_MAPPING_FEATURES_VALVE;
#endif
#if defined(VK_KHR_device_address_commands)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDeviceAddressCommandsFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_ADDRESS_COMMANDS_FEATURES_KHR;
#endif
#if defined(VK_NV_device_generated_commands_compute)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDeviceGeneratedCommandsComputeFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_GENERATED_COMMANDS_COMPUTE_FEATURES_NV;
#endif
#if defined(VK_EXT_device_generated_commands)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDeviceGeneratedCommandsFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_GENERATED_COMMANDS_FEATURES_EXT;
#endif
#if defined(VK_NV_device_generated_commands)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDeviceGeneratedCommandsFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_GENERATED_COMMANDS_FEATURES_NV;
#endif
#if defined(VK_EXT_device_memory_report)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDeviceMemoryReportFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_MEMORY_REPORT_FEATURES_EXT;
#endif
#if defined(VK_NV_device_diagnostics_config)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDiagnosticsConfigFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DIAGNOSTICS_CONFIG_FEATURES_NV;
#endif
#if defined(VK_VERSION_1_3)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDynamicRenderingFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES;
#endif
#if defined(VK_VERSION_1_4)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDynamicRenderingLocalReadFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_LOCAL_READ_FEATURES;
#endif
#if defined(VK_EXT_dynamic_rendering_unused_attachments)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceDynamicRenderingUnusedAttachmentsFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_UNUSED_ATTACHMENTS_FEATURES_EXT;
#endif
#if defined(VK_QCOM_elapsed_timer_query)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceElapsedTimerQueryFeaturesQCOM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ELAPSED_TIMER_QUERY_FEATURES_QCOM;
#endif
#if defined(VK_NV_scissor_exclusive)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceExclusiveScissorFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXCLUSIVE_SCISSOR_FEATURES_NV;
#endif
#if defined(VK_EXT_extended_dynamic_state2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceExtendedDynamicState2FeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_2_FEATURES_EXT;
#endif
#if defined(VK_EXT_extended_dynamic_state3)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceExtendedDynamicState3FeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_FEATURES_EXT;
#endif
#if defined(VK_EXT_extended_dynamic_state)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceExtendedDynamicStateFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT;
#endif
#if defined(VK_KHR_extended_flags)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceExtendedFlagsFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_FLAGS_FEATURES_KHR;
#endif
#if defined(VK_NV_extended_sparse_address_space)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceExtendedSparseAddressSpaceFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_SPARSE_ADDRESS_SPACE_FEATURES_NV;
#endif
#if defined(VK_NV_external_memory_rdma)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceExternalMemoryRDMAFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_MEMORY_RDMA_FEATURES_NV;
#endif
#if defined(VK_EXT_device_fault)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceFaultFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FAULT_FEATURES_EXT;
#endif
#if defined(VK_KHR_device_fault)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceFaultFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FAULT_FEATURES_KHR;
#endif
#if defined(VK_ARM_format_pack)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceFormatPackFeaturesARM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FORMAT_PACK_FEATURES_ARM;
#endif
#if defined(VK_EXT_fragment_density_map2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceFragmentDensityMap2FeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_2_FEATURES_EXT;
#endif
#if defined(VK_EXT_fragment_density_map)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceFragmentDensityMapFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_FEATURES_EXT;
#endif
#if defined(VK_VALVE_fragment_density_map_layered)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceFragmentDensityMapLayeredFeaturesVALVE> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_LAYERED_FEATURES_VALVE;
#endif
#if defined(VK_EXT_fragment_density_map_offset)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceFragmentDensityMapOffsetFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_OFFSET_FEATURES_EXT;
#endif
#if defined(VK_KHR_fragment_shader_barycentric)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceFragmentShaderBarycentricFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADER_BARYCENTRIC_FEATURES_KHR;
#endif
#if defined(VK_EXT_fragment_shader_interlock)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceFragmentShaderInterlockFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADER_INTERLOCK_FEATURES_EXT;
#endif
#if defined(VK_NV_fragment_shading_rate_enums)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceFragmentShadingRateEnumsFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_ENUMS_FEATURES_NV;
#endif
#if defined(VK_KHR_fragment_shading_rate)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceFragmentShadingRateFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_FEATURES_KHR;
#endif
#if defined(VK_EXT_frame_boundary)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceFrameBoundaryFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAME_BOUNDARY_FEATURES_EXT;
#endif
#if defined(VK_VERSION_1_4)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceGlobalPriorityQueryFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GLOBAL_PRIORITY_QUERY_FEATURES;
#endif
#if defined(VK_AMD_gpa_interface)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceGpaFeaturesAMD> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GPA_FEATURES_AMD;
#endif
#if defined(VK_EXT_graphics_pipeline_library)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GRAPHICS_PIPELINE_LIBRARY_FEATURES_EXT;
#endif
#if defined(VK_HUAWEI_hdr_vivid)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceHdrVividFeaturesHUAWEI> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_HDR_VIVID_FEATURES_HUAWEI;
#endif
#if defined(VK_VERSION_1_4)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceHostImageCopyFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_HOST_IMAGE_COPY_FEATURES;
#endif
#if defined(VK_VERSION_1_2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceHostQueryResetFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_HOST_QUERY_RESET_FEATURES;
#endif
#if defined(VK_EXT_image_2d_view_of_3d)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceImage2DViewOf3DFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_2D_VIEW_OF_3D_FEATURES_EXT;
#endif
#if defined(VK_MESA_image_alignment_control)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceImageAlignmentControlFeaturesMESA> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_ALIGNMENT_CONTROL_FEATURES_MESA;
#endif
#if defined(VK_EXT_image_compression_control)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceImageCompressionControlFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_COMPRESSION_CONTROL_FEATURES_EXT;
#endif
#if defined(VK_EXT_image_compression_control_swapchain)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceImageCompressionControlSwapchainFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_COMPRESSION_CONTROL_SWAPCHAIN_FEATURES_EXT;
#endif
#if defined(VK_QCOM_image_processing2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceImageProcessing2FeaturesQCOM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_PROCESSING_2_FEATURES_QCOM;
#endif
#if defined(VK_QCOM_image_processing3)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceImageProcessing3FeaturesQCOM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_PROCESSING_3_FEATURES_QCOM;
#endif
#if defined(VK_QCOM_image_processing)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceImageProcessingFeaturesQCOM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_PROCESSING_FEATURES_QCOM;
#endif
#if defined(VK_VERSION_1_3)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceImageRobustnessFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_ROBUSTNESS_FEATURES;
#endif
#if defined(VK_EXT_image_sliced_view_of_3d)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceImageSlicedViewOf3DFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_SLICED_VIEW_OF_3D_FEATURES_EXT;
#endif
#if defined(VK_EXT_image_view_min_lod)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceImageViewMinLodFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_VIEW_MIN_LOD_FEATURES_EXT;
#endif
#if defined(VK_VERSION_1_2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceImagelessFramebufferFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGELESS_FRAMEBUFFER_FEATURES;
#endif
#if defined(VK_VERSION_1_4)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceIndexTypeUint8Features> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INDEX_TYPE_UINT8_FEATURES;
#endif
#if defined(VK_NV_inherited_viewport_scissor)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceInheritedViewportScissorFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INHERITED_VIEWPORT_SCISSOR_FEATURES_NV;
#endif
#if defined(VK_VERSION_1_3)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceInlineUniformBlockFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INLINE_UNIFORM_BLOCK_FEATURES;
#endif
#if defined(VK_KHR_internally_synchronized_queues)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceInternallySynchronizedQueuesFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INTERNALLY_SYNCHRONIZED_QUEUES_FEATURES_KHR;
#endif
#if defined(VK_HUAWEI_invocation_mask)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceInvocationMaskFeaturesHUAWEI> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INVOCATION_MASK_FEATURES_HUAWEI;
#endif
#if defined(VK_EXT_legacy_dithering)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceLegacyDitheringFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LEGACY_DITHERING_FEATURES_EXT;
#endif
#if defined(VK_EXT_legacy_vertex_attributes)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceLegacyVertexAttributesFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LEGACY_VERTEX_ATTRIBUTES_FEATURES_EXT;
#endif
#if defined(VK_VERSION_1_4)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceLineRasterizationFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LINE_RASTERIZATION_FEATURES;
#endif
#if defined(VK_NV_linear_color_attachment)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceLinearColorAttachmentFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LINEAR_COLOR_ATTACHMENT_FEATURES_NV;
#endif
#if defined(VK_KHR_maintenance10)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceMaintenance10FeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_10_FEATURES_KHR;
#endif
#if defined(VK_KHR_maintenance11)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceMaintenance11FeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_11_FEATURES_KHR;
#endif
#if defined(VK_VERSION_1_3)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceMaintenance4Features> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_4_FEATURES;
#endif
#if defined(VK_VERSION_1_4)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceMaintenance5Features> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_5_FEATURES;
#endif
#if defined(VK_VERSION_1_4)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceMaintenance6Features> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_6_FEATURES;
#endif
#if defined(VK_KHR_maintenance7)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceMaintenance7FeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_7_FEATURES_KHR;
#endif
#if defined(VK_KHR_maintenance8)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceMaintenance8FeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_8_FEATURES_KHR;
#endif
#if defined(VK_KHR_maintenance9)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceMaintenance9FeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_9_FEATURES_KHR;
#endif
#if defined(VK_EXT_map_memory_placed)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceMapMemoryPlacedFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAP_MEMORY_PLACED_FEATURES_EXT;
#endif
#if defined(VK_EXT_memory_decompression)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceMemoryDecompressionFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_DECOMPRESSION_FEATURES_EXT;
#endif
#if defined(VK_EXT_memory_priority)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceMemoryPriorityFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PRIORITY_FEATURES_EXT;
#endif
#if defined(VK_EXT_mesh_shader)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceMeshShaderFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT;
#endif
#if defined(VK_NV_mesh_shader)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceMeshShaderFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_NV;
#endif
#if defined(VK_EXT_multi_draw)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceMultiDrawFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTI_DRAW_FEATURES_EXT;
#endif
#if defined(VK_EXT_multisampled_render_to_single_sampled)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceMultisampledRenderToSingleSampledFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTISAMPLED_RENDER_TO_SINGLE_SAMPLED_FEATURES_EXT;
#endif
#if defined(VK_EXT_multisampled_render_to_swapchain)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceMultisampledRenderToSwapchainFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTISAMPLED_RENDER_TO_SWAPCHAIN_FEATURES_EXT;
#endif
#if defined(VK_VERSION_1_1)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceMultiviewFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTIVIEW_FEATURES;
#endif
#if defined(VK_QCOM_multiview_per_view_render_areas)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceMultiviewPerViewRenderAreasFeaturesQCOM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTIVIEW_PER_VIEW_RENDER_AREAS_FEATURES_QCOM;
#endif
#if defined(VK_QCOM_multiview_per_view_viewports)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceMultiviewPerViewViewportsFeaturesQCOM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTIVIEW_PER_VIEW_VIEWPORTS_FEATURES_QCOM;
#endif
#if defined(VK_EXT_mutable_descriptor_type)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceMutableDescriptorTypeFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MUTABLE_DESCRIPTOR_TYPE_FEATURES_EXT;
#endif
#if defined(VK_EXT_nested_command_buffer)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceNestedCommandBufferFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_NESTED_COMMAND_BUFFER_FEATURES_EXT;
#endif
#if defined(VK_EXT_non_seamless_cube_map)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceNonSeamlessCubeMapFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_NON_SEAMLESS_CUBE_MAP_FEATURES_EXT;
#endif
#if defined(VK_EXT_opacity_micromap)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceOpacityMicromapFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_OPACITY_MICROMAP_FEATURES_EXT;
#endif
#if defined(VK_KHR_opacity_micromap)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceOpacityMicromapFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_OPACITY_MICROMAP_FEATURES_KHR;
#endif
#if defined(VK_NV_optical_flow)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceOpticalFlowFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_OPTICAL_FLOW_FEATURES_NV;
#endif
#if defined(VK_EXT_pageable_device_local_memory)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePageableDeviceLocalMemoryFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PAGEABLE_DEVICE_LOCAL_MEMORY_FEATURES_EXT;
#endif
#if defined(VK_NV_partitioned_acceleration_structure)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePartitionedAccelerationStructureFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PARTITIONED_ACCELERATION_STRUCTURE_FEATURES_NV;
#endif
#if defined(VK_NV_per_stage_descriptor_set)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePerStageDescriptorSetFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PER_STAGE_DESCRIPTOR_SET_FEATURES_NV;
#endif
#if defined(VK_ARM_performance_counters_by_region)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePerformanceCountersByRegionFeaturesARM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PERFORMANCE_COUNTERS_BY_REGION_FEATURES_ARM;
#endif
#if defined(VK_KHR_performance_query)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePerformanceQueryFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PERFORMANCE_QUERY_FEATURES_KHR;
#endif
#if defined(VK_KHR_pipeline_binary)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePipelineBinaryFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_BINARY_FEATURES_KHR;
#endif
#if defined(VK_SEC_pipeline_cache_incremental_mode)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePipelineCacheIncrementalModeFeaturesSEC> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_CACHE_INCREMENTAL_MODE_FEATURES_SEC;
#endif
#if defined(VK_VERSION_1_3)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePipelineCreationCacheControlFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_CREATION_CACHE_CONTROL_FEATURES;
#endif
#if defined(VK_KHR_pipeline_executable_properties)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePipelineExecutablePropertiesFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_EXECUTABLE_PROPERTIES_FEATURES_KHR;
#endif
#if defined(VK_EXT_pipeline_library_group_handles)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePipelineLibraryGroupHandlesFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_LIBRARY_GROUP_HANDLES_FEATURES_EXT;
#endif
#if defined(VK_ARM_pipeline_opacity_micromap)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePipelineOpacityMicromapFeaturesARM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_OPACITY_MICROMAP_FEATURES_ARM;
#endif
#if defined(VK_EXT_pipeline_properties)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePipelinePropertiesFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_PROPERTIES_FEATURES_EXT;
#endif
#if defined(VK_VERSION_1_4)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePipelineProtectedAccessFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_PROTECTED_ACCESS_FEATURES;
#endif
#if defined(VK_VERSION_1_4)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePipelineRobustnessFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_ROBUSTNESS_FEATURES;
#endif
#if defined(VK_NV_present_barrier)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePresentBarrierFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_BARRIER_FEATURES_NV;
#endif
#if defined(VK_KHR_present_id2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePresentId2FeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_2_FEATURES_KHR;
#endif
#if defined(VK_KHR_present_id)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePresentIdFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_FEATURES_KHR;
#endif
#if defined(VK_NV_present_metering)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePresentMeteringFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_METERING_FEATURES_NV;
#endif
#if defined(VK_KHR_present_mode_fifo_latest_ready)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePresentModeFifoLatestReadyFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_MODE_FIFO_LATEST_READY_FEATURES_KHR;
#endif
#if defined(VK_EXT_present_timing)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePresentTimingFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_TIMING_FEATURES_EXT;
#endif
#if defined(VK_KHR_present_wait2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePresentWait2FeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_WAIT_2_FEATURES_KHR;
#endif
#if defined(VK_KHR_present_wait)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePresentWaitFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_WAIT_FEATURES_KHR;
#endif
#if defined(VK_EXT_primitive_restart_index)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePrimitiveRestartIndexFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIMITIVE_RESTART_INDEX_FEATURES_EXT;
#endif
#if defined(VK_EXT_primitive_topology_list_restart)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePrimitiveTopologyListRestartFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIMITIVE_TOPOLOGY_LIST_RESTART_FEATURES_EXT;
#endif
#if defined(VK_EXT_primitives_generated_query)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePrimitivesGeneratedQueryFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIMITIVES_GENERATED_QUERY_FEATURES_EXT;
#endif
#if defined(VK_VERSION_1_3)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePrivateDataFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIVATE_DATA_FEATURES;
#endif
#if defined(VK_VERSION_1_1)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceProtectedMemoryFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROTECTED_MEMORY_FEATURES;
#endif
#if defined(VK_EXT_provoking_vertex)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceProvokingVertexFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROVOKING_VERTEX_FEATURES_EXT;
#endif
#if defined(VK_NV_push_constant_bank)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDevicePushConstantBankFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PUSH_CONSTANT_BANK_FEATURES_NV;
#endif
#if defined(VK_QCOM_queue_perf_hint)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceQueuePerfHintFeaturesQCOM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_QUEUE_PERF_HINT_FEATURES_QCOM;
#endif
#if defined(VK_EXT_rgba10x6_formats)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceRGBA10X6FormatsFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RGBA10X6_FORMATS_FEATURES_EXT;
#endif
#if defined(VK_EXT_rasterization_order_attachment_access)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceRasterizationOrderAttachmentAccessFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RASTERIZATION_ORDER_ATTACHMENT_ACCESS_FEATURES_EXT;
#endif
#if defined(VK_NV_raw_access_chains)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceRawAccessChainsFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAW_ACCESS_CHAINS_FEATURES_NV;
#endif
#if defined(VK_KHR_ray_query)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceRayQueryFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR;
#endif
#if defined(VK_EXT_ray_tracing_invocation_reorder)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceRayTracingInvocationReorderFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_INVOCATION_REORDER_FEATURES_EXT;
#endif
#if defined(VK_NV_ray_tracing_invocation_reorder)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceRayTracingInvocationReorderFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_INVOCATION_REORDER_FEATURES_NV;
#endif
#if defined(VK_NV_ray_tracing_linear_swept_spheres)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceRayTracingLinearSweptSpheresFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_LINEAR_SWEPT_SPHERES_FEATURES_NV;
#endif
#if defined(VK_KHR_ray_tracing_maintenance1)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceRayTracingMaintenance1FeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_MAINTENANCE_1_FEATURES_KHR;
#endif
#if defined(VK_NV_ray_tracing_motion_blur)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceRayTracingMotionBlurFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_MOTION_BLUR_FEATURES_NV;
#endif
#if defined(VK_KHR_ray_tracing_pipeline)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceRayTracingPipelineFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR;
#endif
#if defined(VK_KHR_ray_tracing_position_fetch)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceRayTracingPositionFetchFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_POSITION_FETCH_FEATURES_KHR;
#endif
#if defined(VK_NV_ray_tracing_validation)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceRayTracingValidationFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_VALIDATION_FEATURES_NV;
#endif
#if defined(VK_IMG_relaxed_line_rasterization)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceRelaxedLineRasterizationFeaturesIMG> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RELAXED_LINE_RASTERIZATION_FEATURES_IMG;
#endif
#if defined(VK_ARM_render_pass_striped)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceRenderPassStripedFeaturesARM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RENDER_PASS_STRIPED_FEATURES_ARM;
#endif
#if defined(VK_NV_representative_fragment_test)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceRepresentativeFragmentTestFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_REPRESENTATIVE_FRAGMENT_TEST_FEATURES_NV;
#endif
#if defined(VK_KHR_robustness2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceRobustness2FeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_KHR;
#endif
#if defined(VK_VERSION_1_1)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceSamplerYcbcrConversionFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SAMPLER_YCBCR_CONVERSION_FEATURES;
#endif
#if defined(VK_VERSION_1_2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceScalarBlockLayoutFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SCALAR_BLOCK_LAYOUT_FEATURES;
#endif
#if defined(VK_ARM_scheduling_controls)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceSchedulingControlsFeaturesARM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SCHEDULING_CONTROLS_FEATURES_ARM;
#endif
#if defined(VK_VERSION_1_2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceSeparateDepthStencilLayoutsFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SEPARATE_DEPTH_STENCIL_LAYOUTS_FEATURES;
#endif
#if defined(VK_EXT_shader_64bit_indexing)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShader64BitIndexingFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_64_BIT_INDEXING_FEATURES_EXT;
#endif
#if defined(VK_KHR_shader_abort)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderAbortFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ABORT_FEATURES_KHR;
#endif
#if defined(VK_NV_shader_atomic_float16_vector)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderAtomicFloat16VectorFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_FLOAT16_VECTOR_FEATURES_NV;
#endif
#if defined(VK_EXT_shader_atomic_float2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_FLOAT_2_FEATURES_EXT;
#endif
#if defined(VK_EXT_shader_atomic_float)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderAtomicFloatFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_FLOAT_FEATURES_EXT;
#endif
#if defined(VK_VERSION_1_2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderAtomicInt64Features> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_INT64_FEATURES;
#endif
#if defined(VK_KHR_shader_bfloat16)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderBfloat16FeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_BFLOAT16_FEATURES_KHR;
#endif
#if defined(VK_KHR_shader_clock)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderClockFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_CLOCK_FEATURES_KHR;
#endif
#if defined(VK_KHR_shader_constant_data)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderConstantDataFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_CONSTANT_DATA_FEATURES_KHR;
#endif
#if defined(VK_ARM_shader_core_builtins)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderCoreBuiltinsFeaturesARM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_CORE_BUILTINS_FEATURES_ARM;
#endif
#if defined(VK_VERSION_1_3)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderDemoteToHelperInvocationFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_DEMOTE_TO_HELPER_INVOCATION_FEATURES;
#endif
#if defined(VK_VERSION_1_1)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderDrawParametersFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_DRAW_PARAMETERS_FEATURES;
#endif
#if defined(VK_AMD_shader_early_and_late_fragment_tests)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderEarlyAndLateFragmentTestsFeaturesAMD> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_EARLY_AND_LATE_FRAGMENT_TESTS_FEATURES_AMD;
#endif
#if defined(VK_VERSION_1_4)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderExpectAssumeFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_EXPECT_ASSUME_FEATURES;
#endif
#if defined(VK_VERSION_1_2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderFloat16Int8Features> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT16_INT8_FEATURES;
#endif
#if defined(VK_EXT_shader_float8)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderFloat8FeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT8_FEATURES_EXT;
#endif
#if defined(VK_VERSION_1_4)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderFloatControls2Features> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT_CONTROLS_2_FEATURES;
#endif
#if defined(VK_KHR_shader_fma)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderFmaFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FMA_FEATURES_KHR;
#endif
#if defined(VK_EXT_shader_image_atomic_int64)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderImageAtomicInt64FeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_IMAGE_ATOMIC_INT64_FEATURES_EXT;
#endif
#if defined(VK_NV_shader_image_footprint)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderImageFootprintFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_IMAGE_FOOTPRINT_FEATURES_NV;
#endif
#if defined(VK_ARM_shader_instrumentation)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderInstrumentationFeaturesARM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_INSTRUMENTATION_FEATURES_ARM;
#endif
#if defined(VK_VERSION_1_3)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderIntegerDotProductFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_INTEGER_DOT_PRODUCT_FEATURES;
#endif
#if defined(VK_INTEL_shader_integer_functions2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderIntegerFunctions2FeaturesINTEL> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_INTEGER_FUNCTIONS_2_FEATURES_INTEL;
#endif
#if defined(VK_EXT_shader_long_vector)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderLongVectorFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_LONG_VECTOR_FEATURES_EXT;
#endif
#if defined(VK_KHR_shader_maximal_reconvergence)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderMaximalReconvergenceFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_MAXIMAL_RECONVERGENCE_FEATURES_KHR;
#endif
#if defined(VK_VALVE_shader_mixed_float_dot_product)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderMixedFloatDotProductFeaturesVALVE> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_MIXED_FLOAT_DOT_PRODUCT_FEATURES_VALVE;
#endif
#if defined(VK_EXT_shader_module_identifier)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderModuleIdentifierFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_MODULE_IDENTIFIER_FEATURES_EXT;
#endif
#if defined(VK_QCOM_shader_multiple_wait_queues)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderMultipleWaitQueuesFeaturesQCOM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_MULTIPLE_WAIT_QUEUES_FEATURES_QCOM;
#endif
#if defined(VK_EXT_shader_ocp_microscaling_types)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderOCPMicroscalingTypesFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OCP_MICROSCALING_TYPES_FEATURES_EXT;
#endif
#if defined(VK_EXT_shader_object)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderObjectFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT;
#endif
#if defined(VK_KHR_shader_quad_control)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderQuadControlFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_QUAD_CONTROL_FEATURES_KHR;
#endif
#if defined(VK_KHR_shader_relaxed_extended_instruction)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderRelaxedExtendedInstructionFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_RELAXED_EXTENDED_INSTRUCTION_FEATURES_KHR;
#endif
#if defined(VK_EXT_shader_replicated_composites)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderReplicatedCompositesFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_REPLICATED_COMPOSITES_FEATURES_EXT;
#endif
#if defined(VK_NV_shader_sm_builtins)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderSMBuiltinsFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SM_BUILTINS_FEATURES_NV;
#endif
#if defined(VK_EXT_shader_split_barrier)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderSplitBarrierFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SPLIT_BARRIER_FEATURES_EXT;
#endif
#if defined(VK_VERSION_1_2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderSubgroupExtendedTypesFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SUBGROUP_EXTENDED_TYPES_FEATURES;
#endif
#if defined(VK_EXT_shader_subgroup_partitioned)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderSubgroupPartitionedFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SUBGROUP_PARTITIONED_FEATURES_EXT;
#endif
#if defined(VK_VERSION_1_4)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderSubgroupRotateFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SUBGROUP_ROTATE_FEATURES;
#endif
#if defined(VK_KHR_shader_subgroup_uniform_control_flow)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderSubgroupUniformControlFlowFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SUBGROUP_UNIFORM_CONTROL_FLOW_FEATURES_KHR;
#endif
#if defined(VK_VERSION_1_3)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderTerminateInvocationFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_TERMINATE_INVOCATION_FEATURES;
#endif
#if defined(VK_EXT_shader_tile_image)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderTileImageFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_TILE_IMAGE_FEATURES_EXT;
#endif
#if defined(VK_EXT_shader_uniform_buffer_unsized_array)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderUniformBufferUnsizedArrayFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_UNIFORM_BUFFER_UNSIZED_ARRAY_FEATURES_EXT;
#endif
#if defined(VK_KHR_shader_untyped_pointers)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShaderUntypedPointersFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_UNTYPED_POINTERS_FEATURES_KHR;
#endif
#if defined(VK_NV_shading_rate_image)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceShadingRateImageFeaturesNV> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADING_RATE_IMAGE_FEATURES_NV;
#endif
#if defined(VK_VERSION_1_3)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceSubgroupSizeControlFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_SIZE_CONTROL_FEATURES;
#endif
#if defined(VK_EXT_subpass_merge_feedback)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceSubpassMergeFeedbackFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBPASS_MERGE_FEEDBACK_FEATURES_EXT;
#endif
#if defined(VK_HUAWEI_subpass_shading)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceSubpassShadingFeaturesHUAWEI> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBPASS_SHADING_FEATURES_HUAWEI;
#endif
#if defined(VK_KHR_swapchain_maintenance1)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_KHR;
#endif
#if defined(VK_VERSION_1_3)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceSynchronization2Features> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES;
#endif
#if defined(VK_ARM_tensors)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceTensorFeaturesARM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TENSOR_FEATURES_ARM;
#endif
#if defined(VK_EXT_texel_buffer_alignment)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceTexelBufferAlignmentFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TEXEL_BUFFER_ALIGNMENT_FEATURES_EXT;
#endif
#if defined(VK_EXT_texture_compression_astc_3d)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceTextureCompressionASTC3DFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TEXTURE_COMPRESSION_ASTC_3D_FEATURES_EXT;
#endif
#if defined(VK_VERSION_1_3)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceTextureCompressionASTCHDRFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TEXTURE_COMPRESSION_ASTC_HDR_FEATURES;
#endif
#if defined(VK_SEC_throttle_hint)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceThrottleHintFeaturesSEC> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_THROTTLE_HINT_FEATURES_SEC;
#endif
#if defined(VK_QCOM_tile_memory_heap)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceTileMemoryHeapFeaturesQCOM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TILE_MEMORY_HEAP_FEATURES_QCOM;
#endif
#if defined(VK_QCOM_tile_properties)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceTilePropertiesFeaturesQCOM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TILE_PROPERTIES_FEATURES_QCOM;
#endif
#if defined(VK_QCOM_tile_shading)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceTileShadingFeaturesQCOM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TILE_SHADING_FEATURES_QCOM;
#endif
#if defined(VK_VERSION_1_2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceTimelineSemaphoreFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TIMELINE_SEMAPHORE_FEATURES;
#endif
#if defined(VK_EXT_transform_feedback)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceTransformFeedbackFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_FEATURES_EXT;
#endif
#if defined(VK_KHR_unified_image_layouts)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceUnifiedImageLayoutsFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_UNIFIED_IMAGE_LAYOUTS_FEATURES_KHR;
#endif
#if defined(VK_VERSION_1_2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceUniformBufferStandardLayoutFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_UNIFORM_BUFFER_STANDARD_LAYOUT_FEATURES;
#endif
#if defined(VK_VERSION_1_1)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceVariablePointersFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VARIABLE_POINTERS_FEATURES;
#endif
#if defined(VK_VERSION_1_4)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceVertexAttributeDivisorFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_ATTRIBUTE_DIVISOR_FEATURES;
#endif
#if defined(VK_EXT_vertex_attribute_robustness)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceVertexAttributeRobustnessFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_ATTRIBUTE_ROBUSTNESS_FEATURES_EXT;
#endif
#if defined(VK_EXT_vertex_input_dynamic_state)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceVertexInputDynamicStateFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_INPUT_DYNAMIC_STATE_FEATURES_EXT;
#endif
#if defined(VK_KHR_video_decode_vp9)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceVideoDecodeVP9FeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_DECODE_VP9_FEATURES_KHR;
#endif
#if defined(VK_KHR_video_encode_av1)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceVideoEncodeAV1FeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_AV1_FEATURES_KHR;
#endif
#if defined(VK_KHR_video_encode_feedback2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceVideoEncodeFeedback2FeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_FEEDBACK_2_FEATURES_KHR;
#endif
#if defined(VK_KHR_video_encode_intra_refresh)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceVideoEncodeIntraRefreshFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_INTRA_REFRESH_FEATURES_KHR;
#endif
#if defined(VK_KHR_video_encode_quantization_map)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceVideoEncodeQuantizationMapFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_QUANTIZATION_MAP_FEATURES_KHR;
#endif
#if defined(VK_VALVE_video_encode_rgb_conversion)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceVideoEncodeRgbConversionFeaturesVALVE> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_RGB_CONVERSION_FEATURES_VALVE;
#endif
#if defined(VK_KHR_video_maintenance1)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceVideoMaintenance1FeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_MAINTENANCE_1_FEATURES_KHR;
#endif
#if defined(VK_KHR_video_maintenance2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceVideoMaintenance2FeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_MAINTENANCE_2_FEATURES_KHR;
#endif
#if defined(VK_VERSION_1_2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceVulkan11Features> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES;
#endif
#if defined(VK_VERSION_1_2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceVulkan12Features> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
#endif
#if defined(VK_VERSION_1_3)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceVulkan13Features> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
#endif
#if defined(VK_VERSION_1_4)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceVulkan14Features> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES;
#endif
#if defined(VK_VERSION_1_2)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceVulkanMemoryModelFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_MEMORY_MODEL_FEATURES;
#endif
#if defined(VK_KHR_workgroup_memory_explicit_layout)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceWorkgroupMemoryExplicitLayoutFeaturesKHR> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_WORKGROUP_MEMORY_EXPLICIT_LAYOUT_FEATURES_KHR;
#endif
#if defined(VK_EXT_ycbcr_2plane_444_formats)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceYcbcr2Plane444FormatsFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_YCBCR_2_PLANE_444_FORMATS_FEATURES_EXT;
#endif
#if defined(VK_QCOM_ycbcr_degamma)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceYcbcrDegammaFeaturesQCOM> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_YCBCR_DEGAMMA_FEATURES_QCOM;
#endif
#if defined(VK_EXT_ycbcr_image_arrays)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceYcbcrImageArraysFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_YCBCR_IMAGE_ARRAYS_FEATURES_EXT;
#endif
#if defined(VK_EXT_zero_initialize_device_memory)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceZeroInitializeDeviceMemoryFeaturesEXT> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ZERO_INITIALIZE_DEVICE_MEMORY_FEATURES_EXT;
#endif
#if defined(VK_VERSION_1_3)
template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceZeroInitializeWorkgroupMemoryFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ZERO_INITIALIZE_WORKGROUP_MEMORY_FEATURES;
#endif

namespace FeatureTables
{
inline constexpr FeatureMember kVkPhysicalDeviceFeatures2[] = {
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, robustBufferAccess), "robustBufferAccess"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, fullDrawIndexUint32), "fullDrawIndexUint32"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, imageCubeArray), "imageCubeArray"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, independentBlend), "independentBlend"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, geometryShader), "geometryShader"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, tessellationShader), "tessellationShader"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, sampleRateShading), "sampleRateShading"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, dualSrcBlend), "dualSrcBlend"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, logicOp), "logicOp"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, multiDrawIndirect), "multiDrawIndirect"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, drawIndirectFirstInstance), "drawIndirectFirstInstance"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, depthClamp), "depthClamp"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, depthBiasClamp), "depthBiasClamp"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, fillModeNonSolid), "fillModeNonSolid"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, depthBounds), "depthBounds"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, wideLines), "wideLines"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, largePoints), "largePoints"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, alphaToOne), "alphaToOne"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, multiViewport), "multiViewport"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, samplerAnisotropy), "samplerAnisotropy"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, textureCompressionETC2), "textureCompressionETC2"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, textureCompressionASTC_LDR), "textureCompressionASTC_LDR"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, textureCompressionBC), "textureCompressionBC"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, occlusionQueryPrecise), "occlusionQueryPrecise"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, pipelineStatisticsQuery), "pipelineStatisticsQuery"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, vertexPipelineStoresAndAtomics), "vertexPipelineStoresAndAtomics"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, fragmentStoresAndAtomics), "fragmentStoresAndAtomics"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, shaderTessellationAndGeometryPointSize), "shaderTessellationAndGeometryPointSize"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, shaderImageGatherExtended), "shaderImageGatherExtended"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, shaderStorageImageExtendedFormats), "shaderStorageImageExtendedFormats"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, shaderStorageImageMultisample), "shaderStorageImageMultisample"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, shaderStorageImageReadWithoutFormat), "shaderStorageImageReadWithoutFormat"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, shaderStorageImageWriteWithoutFormat), "shaderStorageImageWriteWithoutFormat"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, shaderUniformBufferArrayDynamicIndexing), "shaderUniformBufferArrayDynamicIndexing"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, shaderSampledImageArrayDynamicIndexing), "shaderSampledImageArrayDynamicIndexing"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, shaderStorageBufferArrayDynamicIndexing), "shaderStorageBufferArrayDynamicIndexing"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, shaderStorageImageArrayDynamicIndexing), "shaderStorageImageArrayDynamicIndexing"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, shaderClipDistance), "shaderClipDistance"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, shaderCullDistance), "shaderCullDistance"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, shaderFloat64), "shaderFloat64"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, shaderInt64), "shaderInt64"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, shaderInt16), "shaderInt16"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, shaderResourceResidency), "shaderResourceResidency"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, shaderResourceMinLod), "shaderResourceMinLod"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, sparseBinding), "sparseBinding"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, sparseResidencyBuffer), "sparseResidencyBuffer"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, sparseResidencyImage2D), "sparseResidencyImage2D"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, sparseResidencyImage3D), "sparseResidencyImage3D"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, sparseResidency2Samples), "sparseResidency2Samples"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, sparseResidency4Samples), "sparseResidency4Samples"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, sparseResidency8Samples), "sparseResidency8Samples"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, sparseResidency16Samples), "sparseResidency16Samples"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, sparseResidencyAliased), "sparseResidencyAliased"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, variableMultisampleRate), "variableMultisampleRate"},
    {offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, inheritedQueries), "inheritedQueries"},
};
#if defined(VK_VERSION_1_1)
inline constexpr FeatureMember kVkPhysicalDevice16BitStorageFeatures[] = {
    {offsetof(VkPhysicalDevice16BitStorageFeatures, storageBuffer16BitAccess), "storageBuffer16BitAccess"},
    {offsetof(VkPhysicalDevice16BitStorageFeatures, uniformAndStorageBuffer16BitAccess), "uniformAndStorageBuffer16BitAccess"},
    {offsetof(VkPhysicalDevice16BitStorageFeatures, storagePushConstant16), "storagePushConstant16"},
    {offsetof(VkPhysicalDevice16BitStorageFeatures, storageInputOutput16), "storageInputOutput16"},
};
#endif
#if defined(VK_EXT_4444_formats)
inline constexpr FeatureMember kVkPhysicalDevice4444FormatsFeaturesEXT[] = {
    {offsetof(VkPhysicalDevice4444FormatsFeaturesEXT, formatA4R4G4B4), "formatA4R4G4B4"},
    {offsetof(VkPhysicalDevice4444FormatsFeaturesEXT, formatA4B4G4R4), "formatA4B4G4R4"},
};
#endif
#if defined(VK_VERSION_1_2)
inline constexpr FeatureMember kVkPhysicalDevice8BitStorageFeatures[] = {
    {offsetof(VkPhysicalDevice8BitStorageFeatures, storageBuffer8BitAccess), "storageBuffer8BitAccess"},
    {offsetof(VkPhysicalDevice8BitStorageFeatures, uniformAndStorageBuffer8BitAccess), "uniformAndStorageBuffer8BitAccess"},
    {offsetof(VkPhysicalDevice8BitStorageFeatures, storagePushConstant8), "storagePushConstant8"},
};
#endif
#if defined(VK_EXT_astc_decode_mode)
inline constexpr FeatureMember kVkPhysicalDeviceASTCDecodeFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceASTCDecodeFeaturesEXT, decodeModeSharedExponent), "decodeModeSharedExponent"},
};
#endif
#if defined(VK_KHR_acceleration_structure)
inline constexpr FeatureMember kVkPhysicalDeviceAccelerationStructureFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceAccelerationStructureFeaturesKHR, accelerationStructure), "accelerationStructure"},
    {offsetof(VkPhysicalDeviceAccelerationStructureFeaturesKHR, accelerationStructureCaptureReplay), "accelerationStructureCaptureReplay"},
    {offsetof(VkPhysicalDeviceAccelerationStructureFeaturesKHR, accelerationStructureIndirectBuild), "accelerationStructureIndirectBuild"},
    {offsetof(VkPhysicalDeviceAccelerationStructureFeaturesKHR, accelerationStructureHostCommands), "accelerationStructureHostCommands"},
    {offsetof(VkPhysicalDeviceAccelerationStructureFeaturesKHR, descriptorBindingAccelerationStructureUpdateAfterBind), "descriptorBindingAccelerationStructureUpdateAfterBind"},
};
#endif
#if defined(VK_EXT_device_address_binding_report)
inline constexpr FeatureMember kVkPhysicalDeviceAddressBindingReportFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceAddressBindingReportFeaturesEXT, reportAddressBinding), "reportAddressBinding"},
};
#endif
#if defined(VK_SEC_amigo_profiling)
inline constexpr FeatureMember kVkPhysicalDeviceAmigoProfilingFeaturesSEC[] = {
    {offsetof(VkPhysicalDeviceAmigoProfilingFeaturesSEC, amigoProfiling), "amigoProfiling"},
};
#endif
#if defined(VK_AMD_anti_lag)
inline constexpr FeatureMember kVkPhysicalDeviceAntiLagFeaturesAMD[] = {
    {offsetof(VkPhysicalDeviceAntiLagFeaturesAMD, antiLag), "antiLag"},
};
#endif
#if defined(VK_EXT_attachment_feedback_loop_dynamic_state)
inline constexpr FeatureMember kVkPhysicalDeviceAttachmentFeedbackLoopDynamicStateFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceAttachmentFeedbackLoopDynamicStateFeaturesEXT, attachmentFeedbackLoopDynamicState), "attachmentFeedbackLoopDynamicState"},
};
#endif
#if defined(VK_EXT_attachment_feedback_loop_layout)
inline constexpr FeatureMember kVkPhysicalDeviceAttachmentFeedbackLoopLayoutFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceAttachmentFeedbackLoopLayoutFeaturesEXT, attachmentFeedbackLoopLayout), "attachmentFeedbackLoopLayout"},
};
#endif
#if defined(VK_EXT_blend_operation_advanced)
inline constexpr FeatureMember kVkPhysicalDeviceBlendOperationAdvancedFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceBlendOperationAdvancedFeaturesEXT, advancedBlendCoherentOperations), "advancedBlendCoherentOperations"},
};
#endif
#if defined(VK_EXT_border_color_swizzle)
inline constexpr FeatureMember kVkPhysicalDeviceBorderColorSwizzleFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceBorderColorSwizzleFeaturesEXT, borderColorSwizzle), "borderColorSwizzle"},
    {offsetof(VkPhysicalDeviceBorderColorSwizzleFeaturesEXT, borderColorSwizzleFromImage), "borderColorSwizzleFromImage"},
};
#endif
#if defined(VK_VERSION_1_2)
inline constexpr FeatureMember kVkPhysicalDeviceBufferDeviceAddressFeatures[] = {
    {offsetof(VkPhysicalDeviceBufferDeviceAddressFeatures, bufferDeviceAddress), "bufferDeviceAddress"},
    {offsetof(VkPhysicalDeviceBufferDeviceAddressFeatures, bufferDeviceAddressCaptureReplay), "bufferDeviceAddressCaptureReplay"},
    {offsetof(VkPhysicalDeviceBufferDeviceAddressFeatures, bufferDeviceAddressMultiDevice), "bufferDeviceAddressMultiDevice"},
};
#endif
#if defined(VK_EXT_buffer_device_address)
inline constexpr FeatureMember kVkPhysicalDeviceBufferDeviceAddressFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceBufferDeviceAddressFeaturesEXT, bufferDeviceAddress), "bufferDeviceAddress"},
    {offsetof(VkPhysicalDeviceBufferDeviceAddressFeaturesEXT, bufferDeviceAddressCaptureReplay), "bufferDeviceAddressCaptureReplay"},
    {offsetof(VkPhysicalDeviceBufferDeviceAddressFeaturesEXT, bufferDeviceAddressMultiDevice), "bufferDeviceAddressMultiDevice"},
};
#endif
#if defined(VK_NV_cluster_acceleration_structure)
inline constexpr FeatureMember kVkPhysicalDeviceClusterAccelerationStructureFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceClusterAccelerationStructureFeaturesNV, clusterAccelerationStructure), "clusterAccelerationStructure"},
};
#endif
#if defined(VK_HUAWEI_cluster_culling_shader)
inline constexpr FeatureMember kVkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI[] = {
    {offsetof(VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI, clustercullingShader), "clustercullingShader"},
    {offsetof(VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI, multiviewClusterCullingShader), "multiviewClusterCullingShader"},
};
#endif
#if defined(VK_AMD_device_coherent_memory)
inline constexpr FeatureMember kVkPhysicalDeviceCoherentMemoryFeaturesAMD[] = {
    {offsetof(VkPhysicalDeviceCoherentMemoryFeaturesAMD, deviceCoherentMemory), "deviceCoherentMemory"},
};
#endif
#if defined(VK_EXT_color_write_enable)
inline constexpr FeatureMember kVkPhysicalDeviceColorWriteEnableFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceColorWriteEnableFeaturesEXT, colorWriteEnable), "colorWriteEnable"},
};
#endif
#if defined(VK_NV_command_buffer_inheritance)
inline constexpr FeatureMember kVkPhysicalDeviceCommandBufferInheritanceFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceCommandBufferInheritanceFeaturesNV, commandBufferInheritance), "commandBufferInheritance"},
};
#endif
#if defined(VK_NV_compute_occupancy_priority)
inline constexpr FeatureMember kVkPhysicalDeviceComputeOccupancyPriorityFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceComputeOccupancyPriorityFeaturesNV, computeOccupancyPriority), "computeOccupancyPriority"},
};
#endif
#if defined(VK_KHR_compute_shader_derivatives)
inline constexpr FeatureMember kVkPhysicalDeviceComputeShaderDerivativesFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceComputeShaderDerivativesFeaturesKHR, computeDerivativeGroupQuads), "computeDerivativeGroupQuads"},
    {offsetof(VkPhysicalDeviceComputeShaderDerivativesFeaturesKHR, computeDerivativeGroupLinear), "computeDerivativeGroupLinear"},
};
#endif
#if defined(VK_EXT_conditional_rendering)
inline constexpr FeatureMember kVkPhysicalDeviceConditionalRenderingFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceConditionalRenderingFeaturesEXT, conditionalRendering), "conditionalRendering"},
    {offsetof(VkPhysicalDeviceConditionalRenderingFeaturesEXT, inheritedConditionalRendering), "inheritedConditionalRendering"},
};
#endif
#if defined(VK_NV_cooperative_matrix2)
inline constexpr FeatureMember kVkPhysicalDeviceCooperativeMatrix2FeaturesNV[] = {
    {offsetof(VkPhysicalDeviceCooperativeMatrix2FeaturesNV, cooperativeMatrixWorkgroupScope), "cooperativeMatrixWorkgroupScope"},
    {offsetof(VkPhysicalDeviceCooperativeMatrix2FeaturesNV, cooperativeMatrixFlexibleDimensions), "cooperativeMatrixFlexibleDimensions"},
    {offsetof(VkPhysicalDeviceCooperativeMatrix2FeaturesNV, cooperativeMatrixReductions), "cooperativeMatrixReductions"},
    {offsetof(VkPhysicalDeviceCooperativeMatrix2FeaturesNV, cooperativeMatrixConversions), "cooperativeMatrixConversions"},
    {offsetof(VkPhysicalDeviceCooperativeMatrix2FeaturesNV, cooperativeMatrixPerElementOperations), "cooperativeMatrixPerElementOperations"},
    {offsetof(VkPhysicalDeviceCooperativeMatrix2FeaturesNV, cooperativeMatrixTensorAddressing), "cooperativeMatrixTensorAddressing"},
    {offsetof(VkPhysicalDeviceCooperativeMatrix2FeaturesNV, cooperativeMatrixBlockLoads), "cooperativeMatrixBlockLoads"},
};
#endif
#if defined(VK_QCOM_cooperative_matrix_conversion)
inline constexpr FeatureMember kVkPhysicalDeviceCooperativeMatrixConversionFeaturesQCOM[] = {
    {offsetof(VkPhysicalDeviceCooperativeMatrixConversionFeaturesQCOM, cooperativeMatrixConversion), "cooperativeMatrixConversion"},
};
#endif
#if defined(VK_NV_cooperative_matrix_decode_vector)
inline constexpr FeatureMember kVkPhysicalDeviceCooperativeMatrixDecodeVectorFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceCooperativeMatrixDecodeVectorFeaturesNV, cooperativeMatrixDecodeVector), "cooperativeMatrixDecodeVector"},
};
#endif
#if defined(VK_KHR_cooperative_matrix)
inline constexpr FeatureMember kVkPhysicalDeviceCooperativeMatrixFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceCooperativeMatrixFeaturesKHR, cooperativeMatrix), "cooperativeMatrix"},
    {offsetof(VkPhysicalDeviceCooperativeMatrixFeaturesKHR, cooperativeMatrixRobustBufferAccess), "cooperativeMatrixRobustBufferAccess"},
};
#endif
#if defined(VK_NV_cooperative_matrix)
inline constexpr FeatureMember kVkPhysicalDeviceCooperativeMatrixFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceCooperativeMatrixFeaturesNV, cooperativeMatrix), "cooperativeMatrix"},
    {offsetof(VkPhysicalDeviceCooperativeMatrixFeaturesNV, cooperativeMatrixRobustBufferAccess), "cooperativeMatrixRobustBufferAccess"},
};
#endif
#if defined(VK_NV_cooperative_vector)
inline constexpr FeatureMember kVkPhysicalDeviceCooperativeVectorFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceCooperativeVectorFeaturesNV, cooperativeVector), "cooperativeVector"},
    {offsetof(VkPhysicalDeviceCooperativeVectorFeaturesNV, cooperativeVectorTraining), "cooperativeVectorTraining"},
};
#endif
#if defined(VK_KHR_copy_memory_indirect)
inline constexpr FeatureMember kVkPhysicalDeviceCopyMemoryIndirectFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceCopyMemoryIndirectFeaturesKHR, indirectMemoryCopy), "indirectMemoryCopy"},
    {offsetof(VkPhysicalDeviceCopyMemoryIndirectFeaturesKHR, indirectMemoryToImageCopy), "indirectMemoryToImageCopy"},
};
#endif
#if defined(VK_NV_copy_memory_indirect)
inline constexpr FeatureMember kVkPhysicalDeviceCopyMemoryIndirectFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceCopyMemoryIndirectFeaturesNV, indirectCopy), "indirectCopy"},
};
#endif
#if defined(VK_NV_corner_sampled_image)
inline constexpr FeatureMember kVkPhysicalDeviceCornerSampledImageFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceCornerSampledImageFeaturesNV, cornerSampledImage), "cornerSampledImage"},
};
#endif
#if defined(VK_NV_coverage_reduction_mode)
inline constexpr FeatureMember kVkPhysicalDeviceCoverageReductionModeFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceCoverageReductionModeFeaturesNV, coverageReductionMode), "coverageReductionMode"},
};
#endif
#if defined(VK_QCOM_filter_cubic_clamp)
inline constexpr FeatureMember kVkPhysicalDeviceCubicClampFeaturesQCOM[] = {
    {offsetof(VkPhysicalDeviceCubicClampFeaturesQCOM, cubicRangeClamp), "cubicRangeClamp"},
};
#endif
#if defined(VK_QCOM_filter_cubic_weights)
inline constexpr FeatureMember kVkPhysicalDeviceCubicWeightsFeaturesQCOM[] = {
    {offsetof(VkPhysicalDeviceCubicWeightsFeaturesQCOM, selectableCubicWeights), "selectableCubicWeights"},
};
#endif
#if defined(VK_EXT_custom_border_color)
inline constexpr FeatureMember kVkPhysicalDeviceCustomBorderColorFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceCustomBorderColorFeaturesEXT, customBorderColors), "customBorderColors"},
    {offsetof(VkPhysicalDeviceCustomBorderColorFeaturesEXT, customBorderColorWithoutFormat), "customBorderColorWithoutFormat"},
};
#endif
#if defined(VK_EXT_custom_resolve)
inline constexpr FeatureMember kVkPhysicalDeviceCustomResolveFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceCustomResolveFeaturesEXT, customResolve), "customResolve"},
};
#endif
#if defined(VK_ARM_data_graph)
inline constexpr FeatureMember kVkPhysicalDeviceDataGraphFeaturesARM[] = {
    {offsetof(VkPhysicalDeviceDataGraphFeaturesARM, dataGraph), "dataGraph"},
    {offsetof(VkPhysicalDeviceDataGraphFeaturesARM, dataGraphUpdateAfterBind), "dataGraphUpdateAfterBind"},
    {offsetof(VkPhysicalDeviceDataGraphFeaturesARM, dataGraphSpecializationConstants), "dataGraphSpecializationConstants"},
    {offsetof(VkPhysicalDeviceDataGraphFeaturesARM, dataGraphDescriptorBuffer), "dataGraphDescriptorBuffer"},
    {offsetof(VkPhysicalDeviceDataGraphFeaturesARM, dataGraphShaderModule), "dataGraphShaderModule"},
};
#endif
#if defined(VK_QCOM_data_graph_model)
inline constexpr FeatureMember kVkPhysicalDeviceDataGraphModelFeaturesQCOM[] = {
    {offsetof(VkPhysicalDeviceDataGraphModelFeaturesQCOM, dataGraphModel), "dataGraphModel"},
};
#endif
#if defined(VK_ARM_data_graph_neural_accelerator_statistics)
inline constexpr FeatureMember kVkPhysicalDeviceDataGraphNeuralAcceleratorStatisticsFeaturesARM[] = {
    {offsetof(VkPhysicalDeviceDataGraphNeuralAcceleratorStatisticsFeaturesARM, dataGraphNeuralAcceleratorStatistics), "dataGraphNeuralAcceleratorStatistics"},
};
#endif
#if defined(VK_ARM_data_graph_optical_flow)
inline constexpr FeatureMember kVkPhysicalDeviceDataGraphOpticalFlowFeaturesARM[] = {
    {offsetof(VkPhysicalDeviceDataGraphOpticalFlowFeaturesARM, dataGraphOpticalFlow), "dataGraphOpticalFlow"},
};
#endif
#if defined(VK_NV_dedicated_allocation_image_aliasing)
inline constexpr FeatureMember kVkPhysicalDeviceDedicatedAllocationImageAliasingFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceDedicatedAllocationImageAliasingFeaturesNV, dedicatedAllocationImageAliasing), "dedicatedAllocationImageAliasing"},
};
#endif
#if defined(VK_EXT_depth_bias_control)
inline constexpr FeatureMember kVkPhysicalDeviceDepthBiasControlFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceDepthBiasControlFeaturesEXT, depthBiasControl), "depthBiasControl"},
    {offsetof(VkPhysicalDeviceDepthBiasControlFeaturesEXT, leastRepresentableValueForceUnormRepresentation), "leastRepresentableValueForceUnormRepresentation"},
    {offsetof(VkPhysicalDeviceDepthBiasControlFeaturesEXT, floatRepresentation), "floatRepresentation"},
    {offsetof(VkPhysicalDeviceDepthBiasControlFeaturesEXT, depthBiasExact), "depthBiasExact"},
};
#endif
#if defined(VK_EXT_depth_clamp_control)
inline constexpr FeatureMember kVkPhysicalDeviceDepthClampControlFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceDepthClampControlFeaturesEXT, depthClampControl), "depthClampControl"},
};
#endif
#if defined(VK_KHR_depth_clamp_zero_one)
inline constexpr FeatureMember kVkPhysicalDeviceDepthClampZeroOneFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceDepthClampZeroOneFeaturesKHR, depthClampZeroOne), "depthClampZeroOne"},
};
#endif
#if defined(VK_EXT_depth_clip_control)
inline constexpr FeatureMember kVkPhysicalDeviceDepthClipControlFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceDepthClipControlFeaturesEXT, depthClipControl), "depthClipControl"},
};
#endif
#if defined(VK_EXT_depth_clip_enable)
inline constexpr FeatureMember kVkPhysicalDeviceDepthClipEnableFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceDepthClipEnableFeaturesEXT, depthClipEnable), "depthClipEnable"},
};
#endif
#if defined(VK_EXT_descriptor_buffer)
inline constexpr FeatureMember kVkPhysicalDeviceDescriptorBufferFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceDescriptorBufferFeaturesEXT, descriptorBuffer), "descriptorBuffer"},
    {offsetof(VkPhysicalDeviceDescriptorBufferFeaturesEXT, descriptorBufferCaptureReplay), "descriptorBufferCaptureReplay"},
    {offsetof(VkPhysicalDeviceDescriptorBufferFeaturesEXT, descriptorBufferImageLayoutIgnored), "descriptorBufferImageLayoutIgnored"},
    {offsetof(VkPhysicalDeviceDescriptorBufferFeaturesEXT, descriptorBufferPushDescriptors), "descriptorBufferPushDescriptors"},
};
#endif
#if defined(VK_ARM_tensors)
inline constexpr FeatureMember kVkPhysicalDeviceDescriptorBufferTensorFeaturesARM[] = {
    {offsetof(VkPhysicalDeviceDescriptorBufferTensorFeaturesARM, descriptorBufferTensorDescriptors), "descriptorBufferTensorDescriptors"},
};
#endif
#if defined(VK_EXT_descriptor_heap)
inline constexpr FeatureMember kVkPhysicalDeviceDescriptorHeapFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceDescriptorHeapFeaturesEXT, descriptorHeap), "descriptorHeap"},
    {offsetof(VkPhysicalDeviceDescriptorHeapFeaturesEXT, descriptorHeapCaptureReplay), "descriptorHeapCaptureReplay"},
};
#endif
#if defined(VK_VERSION_1_2)
inline constexpr FeatureMember kVkPhysicalDeviceDescriptorIndexingFeatures[] = {
    {offsetof(VkPhysicalDeviceDescriptorIndexingFeatures, shaderInputAttachmentArrayDynamicIndexing), "shaderInputAttachmentArrayDynamicIndexing"},
    {offsetof(VkPhysicalDeviceDescriptorIndexingFeatures, shaderUniformTexelBufferArrayDynamicIndexing), "shaderUniformTexelBufferArrayDynamicIndexing"},
    {offsetof(VkPhysicalDeviceDescriptorIndexingFeatures, shaderStorageTexelBufferArrayDynamicIndexing), "shaderStorageTexelBufferArrayDynamicIndexing"},
    {offsetof(VkPhysicalDeviceDescriptorIndexingFeatures, shaderUniformBufferArrayNonUniformIndexing), "shaderUniformBufferArrayNonUniformIndexing"},
    {offsetof(VkPhysicalDeviceDescriptorIndexingFeatures, shaderSampledImageArrayNonUniformIndexing), "shaderSampledImageArrayNonUniformIndexing"},
    {offsetof(VkPhysicalDeviceDescriptorIndexingFeatures, shaderStorageBufferArrayNonUniformIndexing), "shaderStorageBufferArrayNonUniformIndexing"},
    {offsetof(VkPhysicalDeviceDescriptorIndexingFeatures, shaderStorageImageArrayNonUniformIndexing), "shaderStorageImageArrayNonUniformIndexing"},
    {offsetof(VkPhysicalDeviceDescriptorIndexingFeatures, shaderInputAttachmentArrayNonUniformIndexing), "shaderInputAttachmentArrayNonUniformIndexing"},
    {offsetof(VkPhysicalDeviceDescriptorIndexingFeatures, shaderUniformTexelBufferArrayNonUniformIndexing), "shaderUniformTexelBufferArrayNonUniformIndexing"},
    {offsetof(VkPhysicalDeviceDescriptorIndexingFeatures, shaderStorageTexelBufferArrayNonUniformIndexing), "shaderStorageTexelBufferArrayNonUniformIndexing"},
    {offsetof(VkPhysicalDeviceDescriptorIndexingFeatures, descriptorBindingUniformBufferUpdateAfterBind), "descriptorBindingUniformBufferUpdateAfterBind"},
    {offsetof(VkPhysicalDeviceDescriptorIndexingFeatures, descriptorBindingSampledImageUpdateAfterBind), "descriptorBindingSampledImageUpdateAfterBind"},
    {offsetof(VkPhysicalDeviceDescriptorIndexingFeatures, descriptorBindingStorageImageUpdateAfterBind), "descriptorBindingStorageImageUpdateAfterBind"},
    {offsetof(VkPhysicalDeviceDescriptorIndexingFeatures, descriptorBindingStorageBufferUpdateAfterBind), "descriptorBindingStorageBufferUpdateAfterBind"},
    {offsetof(VkPhysicalDeviceDescriptorIndexingFeatures, descriptorBindingUniformTexelBufferUpdateAfterBind), "descriptorBindingUniformTexelBufferUpdateAfterBind"},
    {offsetof(VkPhysicalDeviceDescriptorIndexingFeatures, descriptorBindingStorageTexelBufferUpdateAfterBind), "descriptorBindingStorageTexelBufferUpdateAfterBind"},
    {offsetof(VkPhysicalDeviceDescriptorIndexingFeatures, descriptorBindingUpdateUnusedWhilePending), "descriptorBindingUpdateUnusedWhilePending"},
    {offsetof(VkPhysicalDeviceDescriptorIndexingFeatures, descriptorBindingPartiallyBound), "descriptorBindingPartiallyBound"},
    {offsetof(VkPhysicalDeviceDescriptorIndexingFeatures, descriptorBindingVariableDescriptorCount), "descriptorBindingVariableDescriptorCount"},
    {offsetof(VkPhysicalDeviceDescriptorIndexingFeatures, runtimeDescriptorArray), "runtimeDescriptorArray"},
};
#endif
#if defined(VK_NV_descriptor_pool_overallocation)
inline constexpr FeatureMember kVkPhysicalDeviceDescriptorPoolOverallocationFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceDescriptorPoolOverallocationFeaturesNV, descriptorPoolOverallocation), "descriptorPoolOverallocation"},
};
#endif
#if defined(VK_VALVE_descriptor_set_host_mapping)
inline constexpr FeatureMember kVkPhysicalDeviceDescriptorSetHostMappingFeaturesVALVE[] = {
    {offsetof(VkPhysicalDeviceDescriptorSetHostMappingFeaturesVALVE, descriptorSetHostMapping), "descriptorSetHostMapping"},
};
#endif
#if defined(VK_KHR_device_address_commands)
inline constexpr FeatureMember kVkPhysicalDeviceDeviceAddressCommandsFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceDeviceAddressCommandsFeaturesKHR, deviceAddressCommands), "deviceAddressCommands"},
};
#endif
#if defined(VK_NV_device_generated_commands_compute)
inline constexpr FeatureMember kVkPhysicalDeviceDeviceGeneratedCommandsComputeFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceDeviceGeneratedCommandsComputeFeaturesNV, deviceGeneratedCompute), "deviceGeneratedCompute"},
    {offsetof(VkPhysicalDeviceDeviceGeneratedCommandsComputeFeaturesNV, deviceGeneratedComputePipelines), "deviceGeneratedComputePipelines"},
    {offsetof(VkPhysicalDeviceDeviceGeneratedCommandsComputeFeaturesNV, deviceGeneratedComputeCaptureReplay), "deviceGeneratedComputeCaptureReplay"},
};
#endif
#if defined(VK_EXT_device_generated_commands)
inline constexpr FeatureMember kVkPhysicalDeviceDeviceGeneratedCommandsFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceDeviceGeneratedCommandsFeaturesEXT, deviceGeneratedCommands), "deviceGeneratedCommands"},
    {offsetof(VkPhysicalDeviceDeviceGeneratedCommandsFeaturesEXT, dynamicGeneratedPipelineLayout), "dynamicGeneratedPipelineLayout"},
};
#endif
#if defined(VK_NV_device_generated_commands)
inline constexpr FeatureMember kVkPhysicalDeviceDeviceGeneratedCommandsFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceDeviceGeneratedCommandsFeaturesNV, deviceGeneratedCommands), "deviceGeneratedCommands"},
};
#endif
#if defined(VK_EXT_device_memory_report)
inline constexpr FeatureMember kVkPhysicalDeviceDeviceMemoryReportFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceDeviceMemoryReportFeaturesEXT, deviceMemoryReport), "deviceMemoryReport"},
};
#endif
#if defined(VK_NV_device_diagnostics_config)
inline constexpr FeatureMember kVkPhysicalDeviceDiagnosticsConfigFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceDiagnosticsConfigFeaturesNV, diagnosticsConfig), "diagnosticsConfig"},
};
#endif
#if defined(VK_VERSION_1_3)
inline constexpr FeatureMember kVkPhysicalDeviceDynamicRenderingFeatures[] = {
    {offsetof(VkPhysicalDeviceDynamicRenderingFeatures, dynamicRendering), "dynamicRendering"},
};
#endif
#if defined(VK_VERSION_1_4)
inline constexpr FeatureMember kVkPhysicalDeviceDynamicRenderingLocalReadFeatures[] = {
    {offsetof(VkPhysicalDeviceDynamicRenderingLocalReadFeatures, dynamicRenderingLocalRead), "dynamicRenderingLocalRead"},
};
#endif
#if defined(VK_EXT_dynamic_rendering_unused_attachments)
inline constexpr FeatureMember kVkPhysicalDeviceDynamicRenderingUnusedAttachmentsFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceDynamicRenderingUnusedAttachmentsFeaturesEXT, dynamicRenderingUnusedAttachments), "dynamicRenderingUnusedAttachments"},
};
#endif
#if defined(VK_QCOM_elapsed_timer_query)
inline constexpr FeatureMember kVkPhysicalDeviceElapsedTimerQueryFeaturesQCOM[] = {
    {offsetof(VkPhysicalDeviceElapsedTimerQueryFeaturesQCOM, elapsedTimerQuery), "elapsedTimerQuery"},
};
#endif
#if defined(VK_NV_scissor_exclusive)
inline constexpr FeatureMember kVkPhysicalDeviceExclusiveScissorFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceExclusiveScissorFeaturesNV, exclusiveScissor), "exclusiveScissor"},
};
#endif
#if defined(VK_EXT_extended_dynamic_state2)
inline constexpr FeatureMember kVkPhysicalDeviceExtendedDynamicState2FeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceExtendedDynamicState2FeaturesEXT, extendedDynamicState2), "extendedDynamicState2"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState2FeaturesEXT, extendedDynamicState2LogicOp), "extendedDynamicState2LogicOp"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState2FeaturesEXT, extendedDynamicState2PatchControlPoints), "extendedDynamicState2PatchControlPoints"},
};
#endif
#if defined(VK_EXT_extended_dynamic_state3)
inline constexpr FeatureMember kVkPhysicalDeviceExtendedDynamicState3FeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3TessellationDomainOrigin), "extendedDynamicState3TessellationDomainOrigin"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3DepthClampEnable), "extendedDynamicState3DepthClampEnable"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3PolygonMode), "extendedDynamicState3PolygonMode"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3RasterizationSamples), "extendedDynamicState3RasterizationSamples"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3SampleMask), "extendedDynamicState3SampleMask"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3AlphaToCoverageEnable), "extendedDynamicState3AlphaToCoverageEnable"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3AlphaToOneEnable), "extendedDynamicState3AlphaToOneEnable"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3LogicOpEnable), "extendedDynamicState3LogicOpEnable"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3ColorBlendEnable), "extendedDynamicState3ColorBlendEnable"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3ColorBlendEquation), "extendedDynamicState3ColorBlendEquation"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3ColorWriteMask), "extendedDynamicState3ColorWriteMask"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3RasterizationStream), "extendedDynamicState3RasterizationStream"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3ConservativeRasterizationMode), "extendedDynamicState3ConservativeRasterizationMode"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3ExtraPrimitiveOverestimationSize), "extendedDynamicState3ExtraPrimitiveOverestimationSize"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3DepthClipEnable), "extendedDynamicState3DepthClipEnable"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3SampleLocationsEnable), "extendedDynamicState3SampleLocationsEnable"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3ColorBlendAdvanced), "extendedDynamicState3ColorBlendAdvanced"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3ProvokingVertexMode), "extendedDynamicState3ProvokingVertexMode"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3LineRasterizationMode), "extendedDynamicState3LineRasterizationMode"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3LineStippleEnable), "extendedDynamicState3LineStippleEnable"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3DepthClipNegativeOneToOne), "extendedDynamicState3DepthClipNegativeOneToOne"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3ViewportWScalingEnable), "extendedDynamicState3ViewportWScalingEnable"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3ViewportSwizzle), "extendedDynamicState3ViewportSwizzle"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3CoverageToColorEnable), "extendedDynamicState3CoverageToColorEnable"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3CoverageToColorLocation), "extendedDynamicState3CoverageToColorLocation"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3CoverageModulationMode), "extendedDynamicState3CoverageModulationMode"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3CoverageModulationTableEnable), "extendedDynamicState3CoverageModulationTableEnable"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3CoverageModulationTable), "extendedDynamicState3CoverageModulationTable"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3CoverageReductionMode), "extendedDynamicState3CoverageReductionMode"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3RepresentativeFragmentTestEnable), "extendedDynamicState3RepresentativeFragmentTestEnable"},
    {offsetof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT, extendedDynamicState3ShadingRateImageEnable), "extendedDynamicState3ShadingRateImageEnable"},
};
#endif
#if defined(VK_EXT_extended_dynamic_state)
inline constexpr FeatureMember kVkPhysicalDeviceExtendedDynamicStateFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceExtendedDynamicStateFeaturesEXT, extendedDynamicState), "extendedDynamicState"},
};
#endif
#if defined(VK_KHR_extended_flags)
inline constexpr FeatureMember kVkPhysicalDeviceExtendedFlagsFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceExtendedFlagsFeaturesKHR, extendedFlags), "extendedFlags"},
};
#endif
#if defined(VK_NV_extended_sparse_address_space)
inline constexpr FeatureMember kVkPhysicalDeviceExtendedSparseAddressSpaceFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceExtendedSparseAddressSpaceFeaturesNV, extendedSparseAddressSpace), "extendedSparseAddressSpace"},
};
#endif
#if defined(VK_NV_external_memory_rdma)
inline constexpr FeatureMember kVkPhysicalDeviceExternalMemoryRDMAFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceExternalMemoryRDMAFeaturesNV, externalMemoryRDMA), "externalMemoryRDMA"},
};
#endif
#if defined(VK_EXT_device_fault)
inline constexpr FeatureMember kVkPhysicalDeviceFaultFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceFaultFeaturesEXT, deviceFault), "deviceFault"},
    {offsetof(VkPhysicalDeviceFaultFeaturesEXT, deviceFaultVendorBinary), "deviceFaultVendorBinary"},
};
#endif
#if defined(VK_KHR_device_fault)
inline constexpr FeatureMember kVkPhysicalDeviceFaultFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceFaultFeaturesKHR, deviceFault), "deviceFault"},
    {offsetof(VkPhysicalDeviceFaultFeaturesKHR, deviceFaultVendorBinary), "deviceFaultVendorBinary"},
    {offsetof(VkPhysicalDeviceFaultFeaturesKHR, deviceFaultReportMasked), "deviceFaultReportMasked"},
    {offsetof(VkPhysicalDeviceFaultFeaturesKHR, deviceFaultDeviceLostOnMasked), "deviceFaultDeviceLostOnMasked"},
};
#endif
#if defined(VK_ARM_format_pack)
inline constexpr FeatureMember kVkPhysicalDeviceFormatPackFeaturesARM[] = {
    {offsetof(VkPhysicalDeviceFormatPackFeaturesARM, formatPack), "formatPack"},
};
#endif
#if defined(VK_EXT_fragment_density_map2)
inline constexpr FeatureMember kVkPhysicalDeviceFragmentDensityMap2FeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceFragmentDensityMap2FeaturesEXT, fragmentDensityMapDeferred), "fragmentDensityMapDeferred"},
};
#endif
#if defined(VK_EXT_fragment_density_map)
inline constexpr FeatureMember kVkPhysicalDeviceFragmentDensityMapFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceFragmentDensityMapFeaturesEXT, fragmentDensityMap), "fragmentDensityMap"},
    {offsetof(VkPhysicalDeviceFragmentDensityMapFeaturesEXT, fragmentDensityMapDynamic), "fragmentDensityMapDynamic"},
    {offsetof(VkPhysicalDeviceFragmentDensityMapFeaturesEXT, fragmentDensityMapNonSubsampledImages), "fragmentDensityMapNonSubsampledImages"},
};
#endif
#if defined(VK_VALVE_fragment_density_map_layered)
inline constexpr FeatureMember kVkPhysicalDeviceFragmentDensityMapLayeredFeaturesVALVE[] = {
    {offsetof(VkPhysicalDeviceFragmentDensityMapLayeredFeaturesVALVE, fragmentDensityMapLayered), "fragmentDensityMapLayered"},
};
#endif
#if defined(VK_EXT_fragment_density_map_offset)
inline constexpr FeatureMember kVkPhysicalDeviceFragmentDensityMapOffsetFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceFragmentDensityMapOffsetFeaturesEXT, fragmentDensityMapOffset), "fragmentDensityMapOffset"},
};
#endif
#if defined(VK_KHR_fragment_shader_barycentric)
inline constexpr FeatureMember kVkPhysicalDeviceFragmentShaderBarycentricFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceFragmentShaderBarycentricFeaturesKHR, fragmentShaderBarycentric), "fragmentShaderBarycentric"},
};
#endif
#if defined(VK_EXT_fragment_shader_interlock)
inline constexpr FeatureMember kVkPhysicalDeviceFragmentShaderInterlockFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceFragmentShaderInterlockFeaturesEXT, fragmentShaderSampleInterlock), "fragmentShaderSampleInterlock"},
    {offsetof(VkPhysicalDeviceFragmentShaderInterlockFeaturesEXT, fragmentShaderPixelInterlock), "fragmentShaderPixelInterlock"},
    {offsetof(VkPhysicalDeviceFragmentShaderInterlockFeaturesEXT, fragmentShaderShadingRateInterlock), "fragmentShaderShadingRateInterlock"},
};
#endif
#if defined(VK_NV_fragment_shading_rate_enums)
inline constexpr FeatureMember kVkPhysicalDeviceFragmentShadingRateEnumsFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceFragmentShadingRateEnumsFeaturesNV, fragmentShadingRateEnums), "fragmentShadingRateEnums"},
    {offsetof(VkPhysicalDeviceFragmentShadingRateEnumsFeaturesNV, supersampleFragmentShadingRates), "supersampleFragmentShadingRates"},
    {offsetof(VkPhysicalDeviceFragmentShadingRateEnumsFeaturesNV, noInvocationFragmentShadingRates), "noInvocationFragmentShadingRates"},
};
#endif
#if defined(VK_KHR_fragment_shading_rate)
inline constexpr FeatureMember kVkPhysicalDeviceFragmentShadingRateFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceFragmentShadingRateFeaturesKHR, pipelineFragmentShadingRate), "pipelineFragmentShadingRate"},
    {offsetof(VkPhysicalDeviceFragmentShadingRateFeaturesKHR, primitiveFragmentShadingRate), "primitiveFragmentShadingRate"},
    {offsetof(VkPhysicalDeviceFragmentShadingRateFeaturesKHR, attachmentFragmentShadingRate), "attachmentFragmentShadingRate"},
};
#endif
#if defined(VK_EXT_frame_boundary)
inline constexpr FeatureMember kVkPhysicalDeviceFrameBoundaryFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceFrameBoundaryFeaturesEXT, frameBoundary), "frameBoundary"},
};
#endif
#if defined(VK_VERSION_1_4)
inline constexpr FeatureMember kVkPhysicalDeviceGlobalPriorityQueryFeatures[] = {
    {offsetof(VkPhysicalDeviceGlobalPriorityQueryFeatures, globalPriorityQuery), "globalPriorityQuery"},
};
#endif
#if defined(VK_AMD_gpa_interface)
inline constexpr FeatureMember kVkPhysicalDeviceGpaFeaturesAMD[] = {
    {offsetof(VkPhysicalDeviceGpaFeaturesAMD, perfCounters), "perfCounters"},
    {offsetof(VkPhysicalDeviceGpaFeaturesAMD, streamingPerfCounters), "streamingPerfCounters"},
    {offsetof(VkPhysicalDeviceGpaFeaturesAMD, sqThreadTracing), "sqThreadTracing"},
    {offsetof(VkPhysicalDeviceGpaFeaturesAMD, clockModes), "clockModes"},
};
#endif
#if defined(VK_EXT_graphics_pipeline_library)
inline constexpr FeatureMember kVkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT, graphicsPipelineLibrary), "graphicsPipelineLibrary"},
};
#endif
#if defined(VK_HUAWEI_hdr_vivid)
inline constexpr FeatureMember kVkPhysicalDeviceHdrVividFeaturesHUAWEI[] = {
    {offsetof(VkPhysicalDeviceHdrVividFeaturesHUAWEI, hdrVivid), "hdrVivid"},
};
#endif
#if defined(VK_VERSION_1_4)
inline constexpr FeatureMember kVkPhysicalDeviceHostImageCopyFeatures[] = {
    {offsetof(VkPhysicalDeviceHostImageCopyFeatures, hostImageCopy), "hostImageCopy"},
};
#endif
#if defined(VK_VERSION_1_2)
inline constexpr FeatureMember kVkPhysicalDeviceHostQueryResetFeatures[] = {
    {offsetof(VkPhysicalDeviceHostQueryResetFeatures, hostQueryReset), "hostQueryReset"},
};
#endif
#if defined(VK_EXT_image_2d_view_of_3d)
inline constexpr FeatureMember kVkPhysicalDeviceImage2DViewOf3DFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceImage2DViewOf3DFeaturesEXT, image2DViewOf3D), "image2DViewOf3D"},
    {offsetof(VkPhysicalDeviceImage2DViewOf3DFeaturesEXT, sampler2DViewOf3D), "sampler2DViewOf3D"},
};
#endif
#if defined(VK_MESA_image_alignment_control)
inline constexpr FeatureMember kVkPhysicalDeviceImageAlignmentControlFeaturesMESA[] = {
    {offsetof(VkPhysicalDeviceImageAlignmentControlFeaturesMESA, imageAlignmentControl), "imageAlignmentControl"},
};
#endif
#if defined(VK_EXT_image_compression_control)
inline constexpr FeatureMember kVkPhysicalDeviceImageCompressionControlFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceImageCompressionControlFeaturesEXT, imageCompressionControl), "imageCompressionControl"},
};
#endif
#if defined(VK_EXT_image_compression_control_swapchain)
inline constexpr FeatureMember kVkPhysicalDeviceImageCompressionControlSwapchainFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceImageCompressionControlSwapchainFeaturesEXT, imageCompressionControlSwapchain), "imageCompressionControlSwapchain"},
};
#endif
#if defined(VK_QCOM_image_processing2)
inline constexpr FeatureMember kVkPhysicalDeviceImageProcessing2FeaturesQCOM[] = {
    {offsetof(VkPhysicalDeviceImageProcessing2FeaturesQCOM, textureBlockMatch2), "textureBlockMatch2"},
};
#endif
#if defined(VK_QCOM_image_processing3)
inline constexpr FeatureMember kVkPhysicalDeviceImageProcessing3FeaturesQCOM[] = {
    {offsetof(VkPhysicalDeviceImageProcessing3FeaturesQCOM, imageGatherLinear), "imageGatherLinear"},
    {offsetof(VkPhysicalDeviceImageProcessing3FeaturesQCOM, imageGatherExtendedModes), "imageGatherExtendedModes"},
    {offsetof(VkPhysicalDeviceImageProcessing3FeaturesQCOM, blockMatchExtendedClampToEdge), "blockMatchExtendedClampToEdge"},
};
#endif
#if defined(VK_QCOM_image_processing)
inline constexpr FeatureMember kVkPhysicalDeviceImageProcessingFeaturesQCOM[] = {
    {offsetof(VkPhysicalDeviceImageProcessingFeaturesQCOM, textureSampleWeighted), "textureSampleWeighted"},
    {offsetof(VkPhysicalDeviceImageProcessingFeaturesQCOM, textureBoxFilter), "textureBoxFilter"},
    {offsetof(VkPhysicalDeviceImageProcessingFeaturesQCOM, textureBlockMatch), "textureBlockMatch"},
};
#endif
#if defined(VK_VERSION_1_3)
inline constexpr FeatureMember kVkPhysicalDeviceImageRobustnessFeatures[] = {
    {offsetof(VkPhysicalDeviceImageRobustnessFeatures, robustImageAccess), "robustImageAccess"},
};
#endif
#if defined(VK_EXT_image_sliced_view_of_3d)
inline constexpr FeatureMember kVkPhysicalDeviceImageSlicedViewOf3DFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceImageSlicedViewOf3DFeaturesEXT, imageSlicedViewOf3D), "imageSlicedViewOf3D"},
};
#endif
#if defined(VK_EXT_image_view_min_lod)
inline constexpr FeatureMember kVkPhysicalDeviceImageViewMinLodFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceImageViewMinLodFeaturesEXT, minLod), "minLod"},
};
#endif
#if defined(VK_VERSION_1_2)
inline constexpr FeatureMember kVkPhysicalDeviceImagelessFramebufferFeatures[] = {
    {offsetof(VkPhysicalDeviceImagelessFramebufferFeatures, imagelessFramebuffer), "imagelessFramebuffer"},
};
#endif
#if defined(VK_VERSION_1_4)
inline constexpr FeatureMember kVkPhysicalDeviceIndexTypeUint8Features[] = {
    {offsetof(VkPhysicalDeviceIndexTypeUint8Features, indexTypeUint8), "indexTypeUint8"},
};
#endif
#if defined(VK_NV_inherited_viewport_scissor)
inline constexpr FeatureMember kVkPhysicalDeviceInheritedViewportScissorFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceInheritedViewportScissorFeaturesNV, inheritedViewportScissor2D), "inheritedViewportScissor2D"},
};
#endif
#if defined(VK_VERSION_1_3)
inline constexpr FeatureMember kVkPhysicalDeviceInlineUniformBlockFeatures[] = {
    {offsetof(VkPhysicalDeviceInlineUniformBlockFeatures, inlineUniformBlock), "inlineUniformBlock"},
    {offsetof(VkPhysicalDeviceInlineUniformBlockFeatures, descriptorBindingInlineUniformBlockUpdateAfterBind), "descriptorBindingInlineUniformBlockUpdateAfterBind"},
};
#endif
#if defined(VK_KHR_internally_synchronized_queues)
inline constexpr FeatureMember kVkPhysicalDeviceInternallySynchronizedQueuesFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceInternallySynchronizedQueuesFeaturesKHR, internallySynchronizedQueues), "internallySynchronizedQueues"},
};
#endif
#if defined(VK_HUAWEI_invocation_mask)
inline constexpr FeatureMember kVkPhysicalDeviceInvocationMaskFeaturesHUAWEI[] = {
    {offsetof(VkPhysicalDeviceInvocationMaskFeaturesHUAWEI, invocationMask), "invocationMask"},
};
#endif
#if defined(VK_EXT_legacy_dithering)
inline constexpr FeatureMember kVkPhysicalDeviceLegacyDitheringFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceLegacyDitheringFeaturesEXT, legacyDithering), "legacyDithering"},
};
#endif
#if defined(VK_EXT_legacy_vertex_attributes)
inline constexpr FeatureMember kVkPhysicalDeviceLegacyVertexAttributesFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceLegacyVertexAttributesFeaturesEXT, legacyVertexAttributes), "legacyVertexAttributes"},
};
#endif
#if defined(VK_VERSION_1_4)
inline constexpr FeatureMember kVkPhysicalDeviceLineRasterizationFeatures[] = {
    {offsetof(VkPhysicalDeviceLineRasterizationFeatures, rectangularLines), "rectangularLines"},
    {offsetof(VkPhysicalDeviceLineRasterizationFeatures, bresenhamLines), "bresenhamLines"},
    {offsetof(VkPhysicalDeviceLineRasterizationFeatures, smoothLines), "smoothLines"},
    {offsetof(VkPhysicalDeviceLineRasterizationFeatures, stippledRectangularLines), "stippledRectangularLines"},
    {offsetof(VkPhysicalDeviceLineRasterizationFeatures, stippledBresenhamLines), "stippledBresenhamLines"},
    {offsetof(VkPhysicalDeviceLineRasterizationFeatures, stippledSmoothLines), "stippledSmoothLines"},
};
#endif
#if defined(VK_NV_linear_color_attachment)
inline constexpr FeatureMember kVkPhysicalDeviceLinearColorAttachmentFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceLinearColorAttachmentFeaturesNV, linearColorAttachment), "linearColorAttachment"},
};
#endif
#if defined(VK_KHR_maintenance10)
inline constexpr FeatureMember kVkPhysicalDeviceMaintenance10FeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceMaintenance10FeaturesKHR, maintenance10), "maintenance10"},
};
#endif
#if defined(VK_KHR_maintenance11)
inline constexpr FeatureMember kVkPhysicalDeviceMaintenance11FeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceMaintenance11FeaturesKHR, maintenance11), "maintenance11"},
};
#endif
#if defined(VK_VERSION_1_3)
inline constexpr FeatureMember kVkPhysicalDeviceMaintenance4Features[] = {
    {offsetof(VkPhysicalDeviceMaintenance4Features, maintenance4), "maintenance4"},
};
#endif
#if defined(VK_VERSION_1_4)
inline constexpr FeatureMember kVkPhysicalDeviceMaintenance5Features[] = {
    {offsetof(VkPhysicalDeviceMaintenance5Features, maintenance5), "maintenance5"},
};
#endif
#if defined(VK_VERSION_1_4)
inline constexpr FeatureMember kVkPhysicalDeviceMaintenance6Features[] = {
    {offsetof(VkPhysicalDeviceMaintenance6Features, maintenance6), "maintenance6"},
};
#endif
#if defined(VK_KHR_maintenance7)
inline constexpr FeatureMember kVkPhysicalDeviceMaintenance7FeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceMaintenance7FeaturesKHR, maintenance7), "maintenance7"},
};
#endif
#if defined(VK_KHR_maintenance8)
inline constexpr FeatureMember kVkPhysicalDeviceMaintenance8FeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceMaintenance8FeaturesKHR, maintenance8), "maintenance8"},
};
#endif
#if defined(VK_KHR_maintenance9)
inline constexpr FeatureMember kVkPhysicalDeviceMaintenance9FeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceMaintenance9FeaturesKHR, maintenance9), "maintenance9"},
};
#endif
#if defined(VK_EXT_map_memory_placed)
inline constexpr FeatureMember kVkPhysicalDeviceMapMemoryPlacedFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceMapMemoryPlacedFeaturesEXT, memoryMapPlaced), "memoryMapPlaced"},
    {offsetof(VkPhysicalDeviceMapMemoryPlacedFeaturesEXT, memoryMapRangePlaced), "memoryMapRangePlaced"},
    {offsetof(VkPhysicalDeviceMapMemoryPlacedFeaturesEXT, memoryUnmapReserve), "memoryUnmapReserve"},
};
#endif
#if defined(VK_EXT_memory_decompression)
inline constexpr FeatureMember kVkPhysicalDeviceMemoryDecompressionFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceMemoryDecompressionFeaturesEXT, memoryDecompression), "memoryDecompression"},
};
#endif
#if defined(VK_EXT_memory_priority)
inline constexpr FeatureMember kVkPhysicalDeviceMemoryPriorityFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceMemoryPriorityFeaturesEXT, memoryPriority), "memoryPriority"},
};
#endif
#if defined(VK_EXT_mesh_shader)
inline constexpr FeatureMember kVkPhysicalDeviceMeshShaderFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceMeshShaderFeaturesEXT, taskShader), "taskShader"},
    {offsetof(VkPhysicalDeviceMeshShaderFeaturesEXT, meshShader), "meshShader"},
    {offsetof(VkPhysicalDeviceMeshShaderFeaturesEXT, multiviewMeshShader), "multiviewMeshShader"},
    {offsetof(VkPhysicalDeviceMeshShaderFeaturesEXT, primitiveFragmentShadingRateMeshShader), "primitiveFragmentShadingRateMeshShader"},
    {offsetof(VkPhysicalDeviceMeshShaderFeaturesEXT, meshShaderQueries), "meshShaderQueries"},
};
#endif
#if defined(VK_NV_mesh_shader)
inline constexpr FeatureMember kVkPhysicalDeviceMeshShaderFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceMeshShaderFeaturesNV, taskShader), "taskShader"},
    {offsetof(VkPhysicalDeviceMeshShaderFeaturesNV, meshShader), "meshShader"},
};
#endif
#if defined(VK_EXT_multi_draw)
inline constexpr FeatureMember kVkPhysicalDeviceMultiDrawFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceMultiDrawFeaturesEXT, multiDraw), "multiDraw"},
};
#endif
#if defined(VK_EXT_multisampled_render_to_single_sampled)
inline constexpr FeatureMember kVkPhysicalDeviceMultisampledRenderToSingleSampledFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceMultisampledRenderToSingleSampledFeaturesEXT, multisampledRenderToSingleSampled), "multisampledRenderToSingleSampled"},
};
#endif
#if defined(VK_EXT_multisampled_render_to_swapchain)
inline constexpr FeatureMember kVkPhysicalDeviceMultisampledRenderToSwapchainFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceMultisampledRenderToSwapchainFeaturesEXT, multisampledRenderToSwapchain), "multisampledRenderToSwapchain"},
};
#endif
#if defined(VK_VERSION_1_1)
inline constexpr FeatureMember kVkPhysicalDeviceMultiviewFeatures[] = {
    {offsetof(VkPhysicalDeviceMultiviewFeatures, multiview), "multiview"},
    {offsetof(VkPhysicalDeviceMultiviewFeatures, multiviewGeometryShader), "multiviewGeometryShader"},
    {offsetof(VkPhysicalDeviceMultiviewFeatures, multiviewTessellationShader), "multiviewTessellationShader"},
};
#endif
#if defined(VK_QCOM_multiview_per_view_render_areas)
inline constexpr FeatureMember kVkPhysicalDeviceMultiviewPerViewRenderAreasFeaturesQCOM[] = {
    {offsetof(VkPhysicalDeviceMultiviewPerViewRenderAreasFeaturesQCOM, multiviewPerViewRenderAreas), "multiviewPerViewRenderAreas"},
};
#endif
#if defined(VK_QCOM_multiview_per_view_viewports)
inline constexpr FeatureMember kVkPhysicalDeviceMultiviewPerViewViewportsFeaturesQCOM[] = {
    {offsetof(VkPhysicalDeviceMultiviewPerViewViewportsFeaturesQCOM, multiviewPerViewViewports), "multiviewPerViewViewports"},
};
#endif
#if defined(VK_EXT_mutable_descriptor_type)
inline constexpr FeatureMember kVkPhysicalDeviceMutableDescriptorTypeFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceMutableDescriptorTypeFeaturesEXT, mutableDescriptorType), "mutableDescriptorType"},
};
#endif
#if defined(VK_EXT_nested_command_buffer)
inline constexpr FeatureMember kVkPhysicalDeviceNestedCommandBufferFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceNestedCommandBufferFeaturesEXT, nestedCommandBuffer), "nestedCommandBuffer"},
    {offsetof(VkPhysicalDeviceNestedCommandBufferFeaturesEXT, nestedCommandBufferRendering), "nestedCommandBufferRendering"},
    {offsetof(VkPhysicalDeviceNestedCommandBufferFeaturesEXT, nestedCommandBufferSimultaneousUse), "nestedCommandBufferSimultaneousUse"},
};
#endif
#if defined(VK_EXT_non_seamless_cube_map)
inline constexpr FeatureMember kVkPhysicalDeviceNonSeamlessCubeMapFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceNonSeamlessCubeMapFeaturesEXT, nonSeamlessCubeMap), "nonSeamlessCubeMap"},
};
#endif
#if defined(VK_EXT_opacity_micromap)
inline constexpr FeatureMember kVkPhysicalDeviceOpacityMicromapFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceOpacityMicromapFeaturesEXT, micromap), "micromap"},
    {offsetof(VkPhysicalDeviceOpacityMicromapFeaturesEXT, micromapCaptureReplay), "micromapCaptureReplay"},
    {offsetof(VkPhysicalDeviceOpacityMicromapFeaturesEXT, micromapHostCommands), "micromapHostCommands"},
};
#endif
#if defined(VK_KHR_opacity_micromap)
inline constexpr FeatureMember kVkPhysicalDeviceOpacityMicromapFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceOpacityMicromapFeaturesKHR, micromap), "micromap"},
};
#endif
#if defined(VK_NV_optical_flow)
inline constexpr FeatureMember kVkPhysicalDeviceOpticalFlowFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceOpticalFlowFeaturesNV, opticalFlow), "opticalFlow"},
};
#endif
#if defined(VK_EXT_pageable_device_local_memory)
inline constexpr FeatureMember kVkPhysicalDevicePageableDeviceLocalMemoryFeaturesEXT[] = {
    {offsetof(VkPhysicalDevicePageableDeviceLocalMemoryFeaturesEXT, pageableDeviceLocalMemory), "pageableDeviceLocalMemory"},
};
#endif
#if defined(VK_NV_partitioned_acceleration_structure)
inline constexpr FeatureMember kVkPhysicalDevicePartitionedAccelerationStructureFeaturesNV[] = {
    {offsetof(VkPhysicalDevicePartitionedAccelerationStructureFeaturesNV, partitionedAccelerationStructure), "partitionedAccelerationStructure"},
};
#endif
#if defined(VK_NV_per_stage_descriptor_set)
inline constexpr FeatureMember kVkPhysicalDevicePerStageDescriptorSetFeaturesNV[] = {
    {offsetof(VkPhysicalDevicePerStageDescriptorSetFeaturesNV, perStageDescriptorSet), "perStageDescriptorSet"},
    {offsetof(VkPhysicalDevicePerStageDescriptorSetFeaturesNV, dynamicPipelineLayout), "dynamicPipelineLayout"},
};
#endif
#if defined(VK_ARM_performance_counters_by_region)
inline constexpr FeatureMember kVkPhysicalDevicePerformanceCountersByRegionFeaturesARM[] = {
    {offsetof(VkPhysicalDevicePerformanceCountersByRegionFeaturesARM, performanceCountersByRegion), "performanceCountersByRegion"},
};
#endif
#if defined(VK_KHR_performance_query)
inline constexpr FeatureMember kVkPhysicalDevicePerformanceQueryFeaturesKHR[] = {
    {offsetof(VkPhysicalDevicePerformanceQueryFeaturesKHR, performanceCounterQueryPools), "performanceCounterQueryPools"},
    {offsetof(VkPhysicalDevicePerformanceQueryFeaturesKHR, performanceCounterMultipleQueryPools), "performanceCounterMultipleQueryPools"},
};
#endif
#if defined(VK_KHR_pipeline_binary)
inline constexpr FeatureMember kVkPhysicalDevicePipelineBinaryFeaturesKHR[] = {
    {offsetof(VkPhysicalDevicePipelineBinaryFeaturesKHR, pipelineBinaries), "pipelineBinaries"},
};
#endif
#if defined(VK_SEC_pipeline_cache_incremental_mode)
inline constexpr FeatureMember kVkPhysicalDevicePipelineCacheIncrementalModeFeaturesSEC[] = {
    {offsetof(VkPhysicalDevicePipelineCacheIncrementalModeFeaturesSEC, pipelineCacheIncrementalMode), "pipelineCacheIncrementalMode"},
};
#endif
#if defined(VK_VERSION_1_3)
inline constexpr FeatureMember kVkPhysicalDevicePipelineCreationCacheControlFeatures[] = {
    {offsetof(VkPhysicalDevicePipelineCreationCacheControlFeatures, pipelineCreationCacheControl), "pipelineCreationCacheControl"},
};
#endif
#if defined(VK_KHR_pipeline_executable_properties)
inline constexpr FeatureMember kVkPhysicalDevicePipelineExecutablePropertiesFeaturesKHR[] = {
    {offsetof(VkPhysicalDevicePipelineExecutablePropertiesFeaturesKHR, pipelineExecutableInfo), "pipelineExecutableInfo"},
};
#endif
#if defined(VK_EXT_pipeline_library_group_handles)
inline constexpr FeatureMember kVkPhysicalDevicePipelineLibraryGroupHandlesFeaturesEXT[] = {
    {offsetof(VkPhysicalDevicePipelineLibraryGroupHandlesFeaturesEXT, pipelineLibraryGroupHandles), "pipelineLibraryGroupHandles"},
};
#endif
#if defined(VK_ARM_pipeline_opacity_micromap)
inline constexpr FeatureMember kVkPhysicalDevicePipelineOpacityMicromapFeaturesARM[] = {
    {offsetof(VkPhysicalDevicePipelineOpacityMicromapFeaturesARM, pipelineOpacityMicromap), "pipelineOpacityMicromap"},
};
#endif
#if defined(VK_EXT_pipeline_properties)
inline constexpr FeatureMember kVkPhysicalDevicePipelinePropertiesFeaturesEXT[] = {
    {offsetof(VkPhysicalDevicePipelinePropertiesFeaturesEXT, pipelinePropertiesIdentifier), "pipelinePropertiesIdentifier"},
};
#endif
#if defined(VK_VERSION_1_4)
inline constexpr FeatureMember kVkPhysicalDevicePipelineProtectedAccessFeatures[] = {
    {offsetof(VkPhysicalDevicePipelineProtectedAccessFeatures, pipelineProtectedAccess), "pipelineProtectedAccess"},
};
#endif
#if defined(VK_VERSION_1_4)
inline constexpr FeatureMember kVkPhysicalDevicePipelineRobustnessFeatures[] = {
    {offsetof(VkPhysicalDevicePipelineRobustnessFeatures, pipelineRobustness), "pipelineRobustness"},
};
#endif
#if defined(VK_NV_present_barrier)
inline constexpr FeatureMember kVkPhysicalDevicePresentBarrierFeaturesNV[] = {
    {offsetof(VkPhysicalDevicePresentBarrierFeaturesNV, presentBarrier), "presentBarrier"},
};
#endif
#if defined(VK_KHR_present_id2)
inline constexpr FeatureMember kVkPhysicalDevicePresentId2FeaturesKHR[] = {
    {offsetof(VkPhysicalDevicePresentId2FeaturesKHR, presentId2), "presentId2"},
};
#endif
#if defined(VK_KHR_present_id)
inline constexpr FeatureMember kVkPhysicalDevicePresentIdFeaturesKHR[] = {
    {offsetof(VkPhysicalDevicePresentIdFeaturesKHR, presentId), "presentId"},
};
#endif
#if defined(VK_NV_present_metering)
inline constexpr FeatureMember kVkPhysicalDevicePresentMeteringFeaturesNV[] = {
    {offsetof(VkPhysicalDevicePresentMeteringFeaturesNV, presentMetering), "presentMetering"},
};
#endif
#if defined(VK_KHR_present_mode_fifo_latest_ready)
inline constexpr FeatureMember kVkPhysicalDevicePresentModeFifoLatestReadyFeaturesKHR[] = {
    {offsetof(VkPhysicalDevicePresentModeFifoLatestReadyFeaturesKHR, presentModeFifoLatestReady), "presentModeFifoLatestReady"},
};
#endif
#if defined(VK_EXT_present_timing)
inline constexpr FeatureMember kVkPhysicalDevicePresentTimingFeaturesEXT[] = {
    {offsetof(VkPhysicalDevicePresentTimingFeaturesEXT, presentTiming), "presentTiming"},
    {offsetof(VkPhysicalDevicePresentTimingFeaturesEXT, presentAtAbsoluteTime), "presentAtAbsoluteTime"},
    {offsetof(VkPhysicalDevicePresentTimingFeaturesEXT, presentAtRelativeTime), "presentAtRelativeTime"},
};
#endif
#if defined(VK_KHR_present_wait2)
inline constexpr FeatureMember kVkPhysicalDevicePresentWait2FeaturesKHR[] = {
    {offsetof(VkPhysicalDevicePresentWait2FeaturesKHR, presentWait2), "presentWait2"},
};
#endif
#if defined(VK_KHR_present_wait)
inline constexpr FeatureMember kVkPhysicalDevicePresentWaitFeaturesKHR[] = {
    {offsetof(VkPhysicalDevicePresentWaitFeaturesKHR, presentWait), "presentWait"},
};
#endif
#if defined(VK_EXT_primitive_restart_index)
inline constexpr FeatureMember kVkPhysicalDevicePrimitiveRestartIndexFeaturesEXT[] = {
    {offsetof(VkPhysicalDevicePrimitiveRestartIndexFeaturesEXT, primitiveRestartIndex), "primitiveRestartIndex"},
};
#endif
#if defined(VK_EXT_primitive_topology_list_restart)
inline constexpr FeatureMember kVkPhysicalDevicePrimitiveTopologyListRestartFeaturesEXT[] = {
    {offsetof(VkPhysicalDevicePrimitiveTopologyListRestartFeaturesEXT, primitiveTopologyListRestart), "primitiveTopologyListRestart"},
    {offsetof(VkPhysicalDevicePrimitiveTopologyListRestartFeaturesEXT, primitiveTopologyPatchListRestart), "primitiveTopologyPatchListRestart"},
};
#endif
#if defined(VK_EXT_primitives_generated_query)
inline constexpr FeatureMember kVkPhysicalDevicePrimitivesGeneratedQueryFeaturesEXT[] = {
    {offsetof(VkPhysicalDevicePrimitivesGeneratedQueryFeaturesEXT, primitivesGeneratedQuery), "primitivesGeneratedQuery"},
    {offsetof(VkPhysicalDevicePrimitivesGeneratedQueryFeaturesEXT, primitivesGeneratedQueryWithRasterizerDiscard), "primitivesGeneratedQueryWithRasterizerDiscard"},
    {offsetof(VkPhysicalDevicePrimitivesGeneratedQueryFeaturesEXT, primitivesGeneratedQueryWithNonZeroStreams), "primitivesGeneratedQueryWithNonZeroStreams"},
};
#endif
#if defined(VK_VERSION_1_3)
inline constexpr FeatureMember kVkPhysicalDevicePrivateDataFeatures[] = {
    {offsetof(VkPhysicalDevicePrivateDataFeatures, privateData), "privateData"},
};
#endif
#if defined(VK_VERSION_1_1)
inline constexpr FeatureMember kVkPhysicalDeviceProtectedMemoryFeatures[] = {
    {offsetof(VkPhysicalDeviceProtectedMemoryFeatures, protectedMemory), "protectedMemory"},
};
#endif
#if defined(VK_EXT_provoking_vertex)
inline constexpr FeatureMember kVkPhysicalDeviceProvokingVertexFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceProvokingVertexFeaturesEXT, provokingVertexLast), "provokingVertexLast"},
    {offsetof(VkPhysicalDeviceProvokingVertexFeaturesEXT, transformFeedbackPreservesProvokingVertex), "transformFeedbackPreservesProvokingVertex"},
};
#endif
#if defined(VK_NV_push_constant_bank)
inline constexpr FeatureMember kVkPhysicalDevicePushConstantBankFeaturesNV[] = {
    {offsetof(VkPhysicalDevicePushConstantBankFeaturesNV, pushConstantBank), "pushConstantBank"},
};
#endif
#if defined(VK_QCOM_queue_perf_hint)
inline constexpr FeatureMember kVkPhysicalDeviceQueuePerfHintFeaturesQCOM[] = {
    {offsetof(VkPhysicalDeviceQueuePerfHintFeaturesQCOM, queuePerfHint), "queuePerfHint"},
};
#endif
#if defined(VK_EXT_rgba10x6_formats)
inline constexpr FeatureMember kVkPhysicalDeviceRGBA10X6FormatsFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceRGBA10X6FormatsFeaturesEXT, formatRgba10x6WithoutYCbCrSampler), "formatRgba10x6WithoutYCbCrSampler"},
};
#endif
#if defined(VK_EXT_rasterization_order_attachment_access)
inline constexpr FeatureMember kVkPhysicalDeviceRasterizationOrderAttachmentAccessFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceRasterizationOrderAttachmentAccessFeaturesEXT, rasterizationOrderColorAttachmentAccess), "rasterizationOrderColorAttachmentAccess"},
    {offsetof(VkPhysicalDeviceRasterizationOrderAttachmentAccessFeaturesEXT, rasterizationOrderDepthAttachmentAccess), "rasterizationOrderDepthAttachmentAccess"},
    {offsetof(VkPhysicalDeviceRasterizationOrderAttachmentAccessFeaturesEXT, rasterizationOrderStencilAttachmentAccess), "rasterizationOrderStencilAttachmentAccess"},
};
#endif
#if defined(VK_NV_raw_access_chains)
inline constexpr FeatureMember kVkPhysicalDeviceRawAccessChainsFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceRawAccessChainsFeaturesNV, shaderRawAccessChains), "shaderRawAccessChains"},
};
#endif
#if defined(VK_KHR_ray_query)
inline constexpr FeatureMember kVkPhysicalDeviceRayQueryFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceRayQueryFeaturesKHR, rayQuery), "rayQuery"},
};
#endif
#if defined(VK_EXT_ray_tracing_invocation_reorder)
inline constexpr FeatureMember kVkPhysicalDeviceRayTracingInvocationReorderFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceRayTracingInvocationReorderFeaturesEXT, rayTracingInvocationReorder), "rayTracingInvocationReorder"},
};
#endif
#if defined(VK_NV_ray_tracing_invocation_reorder)
inline constexpr FeatureMember kVkPhysicalDeviceRayTracingInvocationReorderFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceRayTracingInvocationReorderFeaturesNV, rayTracingInvocationReorder), "rayTracingInvocationReorder"},
};
#endif
#if defined(VK_NV_ray_tracing_linear_swept_spheres)
inline constexpr FeatureMember kVkPhysicalDeviceRayTracingLinearSweptSpheresFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceRayTracingLinearSweptSpheresFeaturesNV, spheres), "spheres"},
    {offsetof(VkPhysicalDeviceRayTracingLinearSweptSpheresFeaturesNV, linearSweptSpheres), "linearSweptSpheres"},
};
#endif
#if defined(VK_KHR_ray_tracing_maintenance1)
inline constexpr FeatureMember kVkPhysicalDeviceRayTracingMaintenance1FeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceRayTracingMaintenance1FeaturesKHR, rayTracingMaintenance1), "rayTracingMaintenance1"},
    {offsetof(VkPhysicalDeviceRayTracingMaintenance1FeaturesKHR, rayTracingPipelineTraceRaysIndirect2), "rayTracingPipelineTraceRaysIndirect2"},
};
#endif
#if defined(VK_NV_ray_tracing_motion_blur)
inline constexpr FeatureMember kVkPhysicalDeviceRayTracingMotionBlurFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceRayTracingMotionBlurFeaturesNV, rayTracingMotionBlur), "rayTracingMotionBlur"},
    {offsetof(VkPhysicalDeviceRayTracingMotionBlurFeaturesNV, rayTracingMotionBlurPipelineTraceRaysIndirect), "rayTracingMotionBlurPipelineTraceRaysIndirect"},
};
#endif
#if defined(VK_KHR_ray_tracing_pipeline)
inline constexpr FeatureMember kVkPhysicalDeviceRayTracingPipelineFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceRayTracingPipelineFeaturesKHR, rayTracingPipeline), "rayTracingPipeline"},
    {offsetof(VkPhysicalDeviceRayTracingPipelineFeaturesKHR, rayTracingPipelineShaderGroupHandleCaptureReplay), "rayTracingPipelineShaderGroupHandleCaptureReplay"},
    {offsetof(VkPhysicalDeviceRayTracingPipelineFeaturesKHR, rayTracingPipelineShaderGroupHandleCaptureReplayMixed), "rayTracingPipelineShaderGroupHandleCaptureReplayMixed"},
    {offsetof(VkPhysicalDeviceRayTracingPipelineFeaturesKHR, rayTracingPipelineTraceRaysIndirect), "rayTracingPipelineTraceRaysIndirect"},
    {offsetof(VkPhysicalDeviceRayTracingPipelineFeaturesKHR, rayTraversalPrimitiveCulling), "rayTraversalPrimitiveCulling"},
};
#endif
#if defined(VK_KHR_ray_tracing_position_fetch)
inline constexpr FeatureMember kVkPhysicalDeviceRayTracingPositionFetchFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceRayTracingPositionFetchFeaturesKHR, rayTracingPositionFetch), "rayTracingPositionFetch"},
};
#endif
#if defined(VK_NV_ray_tracing_validation)
inline constexpr FeatureMember kVkPhysicalDeviceRayTracingValidationFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceRayTracingValidationFeaturesNV, rayTracingValidation), "rayTracingValidation"},
};
#endif
#if defined(VK_IMG_relaxed_line_rasterization)
inline constexpr FeatureMember kVkPhysicalDeviceRelaxedLineRasterizationFeaturesIMG[] = {
    {offsetof(VkPhysicalDeviceRelaxedLineRasterizationFeaturesIMG, relaxedLineRasterization), "relaxedLineRasterization"},
};
#endif
#if defined(VK_ARM_render_pass_striped)
inline constexpr FeatureMember kVkPhysicalDeviceRenderPassStripedFeaturesARM[] = {
    {offsetof(VkPhysicalDeviceRenderPassStripedFeaturesARM, renderPassStriped), "renderPassStriped"},
};
#endif
#if defined(VK_NV_representative_fragment_test)
inline constexpr FeatureMember kVkPhysicalDeviceRepresentativeFragmentTestFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceRepresentativeFragmentTestFeaturesNV, representativeFragmentTest), "representativeFragmentTest"},
};
#endif
#if defined(VK_KHR_robustness2)
inline constexpr FeatureMember kVkPhysicalDeviceRobustness2FeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceRobustness2FeaturesKHR, robustBufferAccess2), "robustBufferAccess2"},
    {offsetof(VkPhysicalDeviceRobustness2FeaturesKHR, robustImageAccess2), "robustImageAccess2"},
    {offsetof(VkPhysicalDeviceRobustness2FeaturesKHR, nullDescriptor), "nullDescriptor"},
};
#endif
#if defined(VK_VERSION_1_1)
inline constexpr FeatureMember kVkPhysicalDeviceSamplerYcbcrConversionFeatures[] = {
    {offsetof(VkPhysicalDeviceSamplerYcbcrConversionFeatures, samplerYcbcrConversion), "samplerYcbcrConversion"},
};
#endif
#if defined(VK_VERSION_1_2)
inline constexpr FeatureMember kVkPhysicalDeviceScalarBlockLayoutFeatures[] = {
    {offsetof(VkPhysicalDeviceScalarBlockLayoutFeatures, scalarBlockLayout), "scalarBlockLayout"},
};
#endif
#if defined(VK_ARM_scheduling_controls)
inline constexpr FeatureMember kVkPhysicalDeviceSchedulingControlsFeaturesARM[] = {
    {offsetof(VkPhysicalDeviceSchedulingControlsFeaturesARM, schedulingControls), "schedulingControls"},
};
#endif
#if defined(VK_VERSION_1_2)
inline constexpr FeatureMember kVkPhysicalDeviceSeparateDepthStencilLayoutsFeatures[] = {
    {offsetof(VkPhysicalDeviceSeparateDepthStencilLayoutsFeatures, separateDepthStencilLayouts), "separateDepthStencilLayouts"},
};
#endif
#if defined(VK_EXT_shader_64bit_indexing)
inline constexpr FeatureMember kVkPhysicalDeviceShader64BitIndexingFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceShader64BitIndexingFeaturesEXT, shader64BitIndexing), "shader64BitIndexing"},
};
#endif
#if defined(VK_KHR_shader_abort)
inline constexpr FeatureMember kVkPhysicalDeviceShaderAbortFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceShaderAbortFeaturesKHR, shaderAbort), "shaderAbort"},
};
#endif
#if defined(VK_NV_shader_atomic_float16_vector)
inline constexpr FeatureMember kVkPhysicalDeviceShaderAtomicFloat16VectorFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceShaderAtomicFloat16VectorFeaturesNV, shaderFloat16VectorAtomics), "shaderFloat16VectorAtomics"},
};
#endif
#if defined(VK_EXT_shader_atomic_float2)
inline constexpr FeatureMember kVkPhysicalDeviceShaderAtomicFloat2FeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT, shaderBufferFloat16Atomics), "shaderBufferFloat16Atomics"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT, shaderBufferFloat16AtomicAdd), "shaderBufferFloat16AtomicAdd"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT, shaderBufferFloat16AtomicMinMax), "shaderBufferFloat16AtomicMinMax"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT, shaderBufferFloat32AtomicMinMax), "shaderBufferFloat32AtomicMinMax"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT, shaderBufferFloat64AtomicMinMax), "shaderBufferFloat64AtomicMinMax"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT, shaderSharedFloat16Atomics), "shaderSharedFloat16Atomics"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT, shaderSharedFloat16AtomicAdd), "shaderSharedFloat16AtomicAdd"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT, shaderSharedFloat16AtomicMinMax), "shaderSharedFloat16AtomicMinMax"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT, shaderSharedFloat32AtomicMinMax), "shaderSharedFloat32AtomicMinMax"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT, shaderSharedFloat64AtomicMinMax), "shaderSharedFloat64AtomicMinMax"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT, shaderImageFloat32AtomicMinMax), "shaderImageFloat32AtomicMinMax"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT, sparseImageFloat32AtomicMinMax), "sparseImageFloat32AtomicMinMax"},
};
#endif
#if defined(VK_EXT_shader_atomic_float)
inline constexpr FeatureMember kVkPhysicalDeviceShaderAtomicFloatFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceShaderAtomicFloatFeaturesEXT, shaderBufferFloat32Atomics), "shaderBufferFloat32Atomics"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloatFeaturesEXT, shaderBufferFloat32AtomicAdd), "shaderBufferFloat32AtomicAdd"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloatFeaturesEXT, shaderBufferFloat64Atomics), "shaderBufferFloat64Atomics"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloatFeaturesEXT, shaderBufferFloat64AtomicAdd), "shaderBufferFloat64AtomicAdd"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloatFeaturesEXT, shaderSharedFloat32Atomics), "shaderSharedFloat32Atomics"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloatFeaturesEXT, shaderSharedFloat32AtomicAdd), "shaderSharedFloat32AtomicAdd"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloatFeaturesEXT, shaderSharedFloat64Atomics), "shaderSharedFloat64Atomics"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloatFeaturesEXT, shaderSharedFloat64AtomicAdd), "shaderSharedFloat64AtomicAdd"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloatFeaturesEXT, shaderImageFloat32Atomics), "shaderImageFloat32Atomics"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloatFeaturesEXT, shaderImageFloat32AtomicAdd), "shaderImageFloat32AtomicAdd"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloatFeaturesEXT, sparseImageFloat32Atomics), "sparseImageFloat32Atomics"},
    {offsetof(VkPhysicalDeviceShaderAtomicFloatFeaturesEXT, sparseImageFloat32AtomicAdd), "sparseImageFloat32AtomicAdd"},
};
#endif
#if defined(VK_VERSION_1_2)
inline constexpr FeatureMember kVkPhysicalDeviceShaderAtomicInt64Features[] = {
    {offsetof(VkPhysicalDeviceShaderAtomicInt64Features, shaderBufferInt64Atomics), "shaderBufferInt64Atomics"},
    {offsetof(VkPhysicalDeviceShaderAtomicInt64Features, shaderSharedInt64Atomics), "shaderSharedInt64Atomics"},
};
#endif
#if defined(VK_KHR_shader_bfloat16)
inline constexpr FeatureMember kVkPhysicalDeviceShaderBfloat16FeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceShaderBfloat16FeaturesKHR, shaderBFloat16Type), "shaderBFloat16Type"},
    {offsetof(VkPhysicalDeviceShaderBfloat16FeaturesKHR, shaderBFloat16DotProduct), "shaderBFloat16DotProduct"},
    {offsetof(VkPhysicalDeviceShaderBfloat16FeaturesKHR, shaderBFloat16CooperativeMatrix), "shaderBFloat16CooperativeMatrix"},
};
#endif
#if defined(VK_KHR_shader_clock)
inline constexpr FeatureMember kVkPhysicalDeviceShaderClockFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceShaderClockFeaturesKHR, shaderSubgroupClock), "shaderSubgroupClock"},
    {offsetof(VkPhysicalDeviceShaderClockFeaturesKHR, shaderDeviceClock), "shaderDeviceClock"},
};
#endif
#if defined(VK_KHR_shader_constant_data)
inline constexpr FeatureMember kVkPhysicalDeviceShaderConstantDataFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceShaderConstantDataFeaturesKHR, shaderConstantData), "shaderConstantData"},
};
#endif
#if defined(VK_ARM_shader_core_builtins)
inline constexpr FeatureMember kVkPhysicalDeviceShaderCoreBuiltinsFeaturesARM[] = {
    {offsetof(VkPhysicalDeviceShaderCoreBuiltinsFeaturesARM, shaderCoreBuiltins), "shaderCoreBuiltins"},
};
#endif
#if defined(VK_VERSION_1_3)
inline constexpr FeatureMember kVkPhysicalDeviceShaderDemoteToHelperInvocationFeatures[] = {
    {offsetof(VkPhysicalDeviceShaderDemoteToHelperInvocationFeatures, shaderDemoteToHelperInvocation), "shaderDemoteToHelperInvocation"},
};
#endif
#if defined(VK_VERSION_1_1)
inline constexpr FeatureMember kVkPhysicalDeviceShaderDrawParametersFeatures[] = {
    {offsetof(VkPhysicalDeviceShaderDrawParametersFeatures, shaderDrawParameters), "shaderDrawParameters"},
};
#endif
#if defined(VK_AMD_shader_early_and_late_fragment_tests)
inline constexpr FeatureMember kVkPhysicalDeviceShaderEarlyAndLateFragmentTestsFeaturesAMD[] = {
    {offsetof(VkPhysicalDeviceShaderEarlyAndLateFragmentTestsFeaturesAMD, shaderEarlyAndLateFragmentTests), "shaderEarlyAndLateFragmentTests"},
};
#endif
#if defined(VK_VERSION_1_4)
inline constexpr FeatureMember kVkPhysicalDeviceShaderExpectAssumeFeatures[] = {
    {offsetof(VkPhysicalDeviceShaderExpectAssumeFeatures, shaderExpectAssume), "shaderExpectAssume"},
};
#endif
#if defined(VK_VERSION_1_2)
inline constexpr FeatureMember kVkPhysicalDeviceShaderFloat16Int8Features[] = {
    {offsetof(VkPhysicalDeviceShaderFloat16Int8Features, shaderFloat16), "shaderFloat16"},
    {offsetof(VkPhysicalDeviceShaderFloat16Int8Features, shaderInt8), "shaderInt8"},
};
#endif
#if defined(VK_EXT_shader_float8)
inline constexpr FeatureMember kVkPhysicalDeviceShaderFloat8FeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceShaderFloat8FeaturesEXT, shaderFloat8), "shaderFloat8"},
    {offsetof(VkPhysicalDeviceShaderFloat8FeaturesEXT, shaderFloat8CooperativeMatrix), "shaderFloat8CooperativeMatrix"},
};
#endif
#if defined(VK_VERSION_1_4)
inline constexpr FeatureMember kVkPhysicalDeviceShaderFloatControls2Features[] = {
    {offsetof(VkPhysicalDeviceShaderFloatControls2Features, shaderFloatControls2), "shaderFloatControls2"},
};
#endif
#if defined(VK_KHR_shader_fma)
inline constexpr FeatureMember kVkPhysicalDeviceShaderFmaFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceShaderFmaFeaturesKHR, shaderFmaFloat16), "shaderFmaFloat16"},
    {offsetof(VkPhysicalDeviceShaderFmaFeaturesKHR, shaderFmaFloat32), "shaderFmaFloat32"},
    {offsetof(VkPhysicalDeviceShaderFmaFeaturesKHR, shaderFmaFloat64), "shaderFmaFloat64"},
};
#endif
#if defined(VK_EXT_shader_image_atomic_int64)
inline constexpr FeatureMember kVkPhysicalDeviceShaderImageAtomicInt64FeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceShaderImageAtomicInt64FeaturesEXT, shaderImageInt64Atomics), "shaderImageInt64Atomics"},
    {offsetof(VkPhysicalDeviceShaderImageAtomicInt64FeaturesEXT, sparseImageInt64Atomics), "sparseImageInt64Atomics"},
};
#endif
#if defined(VK_NV_shader_image_footprint)
inline constexpr FeatureMember kVkPhysicalDeviceShaderImageFootprintFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceShaderImageFootprintFeaturesNV, imageFootprint), "imageFootprint"},
};
#endif
#if defined(VK_ARM_shader_instrumentation)
inline constexpr FeatureMember kVkPhysicalDeviceShaderInstrumentationFeaturesARM[] = {
    {offsetof(VkPhysicalDeviceShaderInstrumentationFeaturesARM, shaderInstrumentation), "shaderInstrumentation"},
};
#endif
#if defined(VK_VERSION_1_3)
inline constexpr FeatureMember kVkPhysicalDeviceShaderIntegerDotProductFeatures[] = {
    {offsetof(VkPhysicalDeviceShaderIntegerDotProductFeatures, shaderIntegerDotProduct), "shaderIntegerDotProduct"},
};
#endif
#if defined(VK_INTEL_shader_integer_functions2)
inline constexpr FeatureMember kVkPhysicalDeviceShaderIntegerFunctions2FeaturesINTEL[] = {
    {offsetof(VkPhysicalDeviceShaderIntegerFunctions2FeaturesINTEL, shaderIntegerFunctions2), "shaderIntegerFunctions2"},
};
#endif
#if defined(VK_EXT_shader_long_vector)
inline constexpr FeatureMember kVkPhysicalDeviceShaderLongVectorFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceShaderLongVectorFeaturesEXT, longVector), "longVector"},
};
#endif
#if defined(VK_KHR_shader_maximal_reconvergence)
inline constexpr FeatureMember kVkPhysicalDeviceShaderMaximalReconvergenceFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceShaderMaximalReconvergenceFeaturesKHR, shaderMaximalReconvergence), "shaderMaximalReconvergence"},
};
#endif
#if defined(VK_VALVE_shader_mixed_float_dot_product)
inline constexpr FeatureMember kVkPhysicalDeviceShaderMixedFloatDotProductFeaturesVALVE[] = {
    {offsetof(VkPhysicalDeviceShaderMixedFloatDotProductFeaturesVALVE, shaderMixedFloatDotProductFloat16AccFloat32), "shaderMixedFloatDotProductFloat16AccFloat32"},
    {offsetof(VkPhysicalDeviceShaderMixedFloatDotProductFeaturesVALVE, shaderMixedFloatDotProductFloat16AccFloat16), "shaderMixedFloatDotProductFloat16AccFloat16"},
    {offsetof(VkPhysicalDeviceShaderMixedFloatDotProductFeaturesVALVE, shaderMixedFloatDotProductBFloat16Acc), "shaderMixedFloatDotProductBFloat16Acc"},
    {offsetof(VkPhysicalDeviceShaderMixedFloatDotProductFeaturesVALVE, shaderMixedFloatDotProductFloat8AccFloat32), "shaderMixedFloatDotProductFloat8AccFloat32"},
};
#endif
#if defined(VK_EXT_shader_module_identifier)
inline constexpr FeatureMember kVkPhysicalDeviceShaderModuleIdentifierFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceShaderModuleIdentifierFeaturesEXT, shaderModuleIdentifier), "shaderModuleIdentifier"},
};
#endif
#if defined(VK_QCOM_shader_multiple_wait_queues)
inline constexpr FeatureMember kVkPhysicalDeviceShaderMultipleWaitQueuesFeaturesQCOM[] = {
    {offsetof(VkPhysicalDeviceShaderMultipleWaitQueuesFeaturesQCOM, shaderMultipleWaitQueues), "shaderMultipleWaitQueues"},
};
#endif
#if defined(VK_EXT_shader_ocp_microscaling_types)
inline constexpr FeatureMember kVkPhysicalDeviceShaderOCPMicroscalingTypesFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceShaderOCPMicroscalingTypesFeaturesEXT, shaderFloat4), "shaderFloat4"},
    {offsetof(VkPhysicalDeviceShaderOCPMicroscalingTypesFeaturesEXT, shaderFloat6), "shaderFloat6"},
    {offsetof(VkPhysicalDeviceShaderOCPMicroscalingTypesFeaturesEXT, shaderFloat8UnsignedE8M0), "shaderFloat8UnsignedE8M0"},
    {offsetof(VkPhysicalDeviceShaderOCPMicroscalingTypesFeaturesEXT, shaderMXInt8), "shaderMXInt8"},
};
#endif
#if defined(VK_EXT_shader_object)
inline constexpr FeatureMember kVkPhysicalDeviceShaderObjectFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceShaderObjectFeaturesEXT, shaderObject), "shaderObject"},
};
#endif
#if defined(VK_KHR_shader_quad_control)
inline constexpr FeatureMember kVkPhysicalDeviceShaderQuadControlFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceShaderQuadControlFeaturesKHR, shaderQuadControl), "shaderQuadControl"},
};
#endif
#if defined(VK_KHR_shader_relaxed_extended_instruction)
inline constexpr FeatureMember kVkPhysicalDeviceShaderRelaxedExtendedInstructionFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceShaderRelaxedExtendedInstructionFeaturesKHR, shaderRelaxedExtendedInstruction), "shaderRelaxedExtendedInstruction"},
};
#endif
#if defined(VK_EXT_shader_replicated_composites)
inline constexpr FeatureMember kVkPhysicalDeviceShaderReplicatedCompositesFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceShaderReplicatedCompositesFeaturesEXT, shaderReplicatedComposites), "shaderReplicatedComposites"},
};
#endif
#if defined(VK_NV_shader_sm_builtins)
inline constexpr FeatureMember kVkPhysicalDeviceShaderSMBuiltinsFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceShaderSMBuiltinsFeaturesNV, shaderSMBuiltins), "shaderSMBuiltins"},
};
#endif
#if defined(VK_EXT_shader_split_barrier)
inline constexpr FeatureMember kVkPhysicalDeviceShaderSplitBarrierFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceShaderSplitBarrierFeaturesEXT, shaderSplitBarrier), "shaderSplitBarrier"},
};
#endif
#if defined(VK_VERSION_1_2)
inline constexpr FeatureMember kVkPhysicalDeviceShaderSubgroupExtendedTypesFeatures[] = {
    {offsetof(VkPhysicalDeviceShaderSubgroupExtendedTypesFeatures, shaderSubgroupExtendedTypes), "shaderSubgroupExtendedTypes"},
};
#endif
#if defined(VK_EXT_shader_subgroup_partitioned)
inline constexpr FeatureMember kVkPhysicalDeviceShaderSubgroupPartitionedFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceShaderSubgroupPartitionedFeaturesEXT, shaderSubgroupPartitioned), "shaderSubgroupPartitioned"},
};
#endif
#if defined(VK_VERSION_1_4)
inline constexpr FeatureMember kVkPhysicalDeviceShaderSubgroupRotateFeatures[] = {
    {offsetof(VkPhysicalDeviceShaderSubgroupRotateFeatures, shaderSubgroupRotate), "shaderSubgroupRotate"},
    {offsetof(VkPhysicalDeviceShaderSubgroupRotateFeatures, shaderSubgroupRotateClustered), "shaderSubgroupRotateClustered"},
};
#endif
#if defined(VK_KHR_shader_subgroup_uniform_control_flow)
inline constexpr FeatureMember kVkPhysicalDeviceShaderSubgroupUniformControlFlowFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceShaderSubgroupUniformControlFlowFeaturesKHR, shaderSubgroupUniformControlFlow), "shaderSubgroupUniformControlFlow"},
};
#endif
#if defined(VK_VERSION_1_3)
inline constexpr FeatureMember kVkPhysicalDeviceShaderTerminateInvocationFeatures[] = {
    {offsetof(VkPhysicalDeviceShaderTerminateInvocationFeatures, shaderTerminateInvocation), "shaderTerminateInvocation"},
};
#endif
#if defined(VK_EXT_shader_tile_image)
inline constexpr FeatureMember kVkPhysicalDeviceShaderTileImageFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceShaderTileImageFeaturesEXT, shaderTileImageColorReadAccess), "shaderTileImageColorReadAccess"},
    {offsetof(VkPhysicalDeviceShaderTileImageFeaturesEXT, shaderTileImageDepthReadAccess), "shaderTileImageDepthReadAccess"},
    {offsetof(VkPhysicalDeviceShaderTileImageFeaturesEXT, shaderTileImageStencilReadAccess), "shaderTileImageStencilReadAccess"},
};
#endif
#if defined(VK_EXT_shader_uniform_buffer_unsized_array)
inline constexpr FeatureMember kVkPhysicalDeviceShaderUniformBufferUnsizedArrayFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceShaderUniformBufferUnsizedArrayFeaturesEXT, shaderUniformBufferUnsizedArray), "shaderUniformBufferUnsizedArray"},
};
#endif
#if defined(VK_KHR_shader_untyped_pointers)
inline constexpr FeatureMember kVkPhysicalDeviceShaderUntypedPointersFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceShaderUntypedPointersFeaturesKHR, shaderUntypedPointers), "shaderUntypedPointers"},
};
#endif
#if defined(VK_NV_shading_rate_image)
inline constexpr FeatureMember kVkPhysicalDeviceShadingRateImageFeaturesNV[] = {
    {offsetof(VkPhysicalDeviceShadingRateImageFeaturesNV, shadingRateImage), "shadingRateImage"},
    {offsetof(VkPhysicalDeviceShadingRateImageFeaturesNV, shadingRateCoarseSampleOrder), "shadingRateCoarseSampleOrder"},
};
#endif
#if defined(VK_VERSION_1_3)
inline constexpr FeatureMember kVkPhysicalDeviceSubgroupSizeControlFeatures[] = {
    {offsetof(VkPhysicalDeviceSubgroupSizeControlFeatures, subgroupSizeControl), "subgroupSizeControl"},
    {offsetof(VkPhysicalDeviceSubgroupSizeControlFeatures, computeFullSubgroups), "computeFullSubgroups"},
};
#endif
#if defined(VK_EXT_subpass_merge_feedback)
inline constexpr FeatureMember kVkPhysicalDeviceSubpassMergeFeedbackFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceSubpassMergeFeedbackFeaturesEXT, subpassMergeFeedback), "subpassMergeFeedback"},
};
#endif
#if defined(VK_HUAWEI_subpass_shading)
inline constexpr FeatureMember kVkPhysicalDeviceSubpassShadingFeaturesHUAWEI[] = {
    {offsetof(VkPhysicalDeviceSubpassShadingFeaturesHUAWEI, subpassShading), "subpassShading"},
};
#endif
#if defined(VK_KHR_swapchain_maintenance1)
inline constexpr FeatureMember kVkPhysicalDeviceSwapchainMaintenance1FeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR, swapchainMaintenance1), "swapchainMaintenance1"},
};
#endif
#if defined(VK_VERSION_1_3)
inline constexpr FeatureMember kVkPhysicalDeviceSynchronization2Features[] = {
    {offsetof(VkPhysicalDeviceSynchronization2Features, synchronization2), "synchronization2"},
};
#endif
#if defined(VK_ARM_tensors)
inline constexpr FeatureMember kVkPhysicalDeviceTensorFeaturesARM[] = {
    {offsetof(VkPhysicalDeviceTensorFeaturesARM, tensorNonPacked), "tensorNonPacked"},
    {offsetof(VkPhysicalDeviceTensorFeaturesARM, shaderTensorAccess), "shaderTensorAccess"},
    {offsetof(VkPhysicalDeviceTensorFeaturesARM, shaderStorageTensorArrayDynamicIndexing), "shaderStorageTensorArrayDynamicIndexing"},
    {offsetof(VkPhysicalDeviceTensorFeaturesARM, shaderStorageTensorArrayNonUniformIndexing), "shaderStorageTensorArrayNonUniformIndexing"},
    {offsetof(VkPhysicalDeviceTensorFeaturesARM, descriptorBindingStorageTensorUpdateAfterBind), "descriptorBindingStorageTensorUpdateAfterBind"},
    {offsetof(VkPhysicalDeviceTensorFeaturesARM, tensors), "tensors"},
};
#endif
#if defined(VK_EXT_texel_buffer_alignment)
inline constexpr FeatureMember kVkPhysicalDeviceTexelBufferAlignmentFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceTexelBufferAlignmentFeaturesEXT, texelBufferAlignment), "texelBufferAlignment"},
};
#endif
#if defined(VK_EXT_texture_compression_astc_3d)
inline constexpr FeatureMember kVkPhysicalDeviceTextureCompressionASTC3DFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceTextureCompressionASTC3DFeaturesEXT, textureCompressionASTC_3D), "textureCompressionASTC_3D"},
};
#endif
#if defined(VK_VERSION_1_3)
inline constexpr FeatureMember kVkPhysicalDeviceTextureCompressionASTCHDRFeatures[] = {
    {offsetof(VkPhysicalDeviceTextureCompressionASTCHDRFeatures, textureCompressionASTC_HDR), "textureCompressionASTC_HDR"},
};
#endif
#if defined(VK_SEC_throttle_hint)
inline constexpr FeatureMember kVkPhysicalDeviceThrottleHintFeaturesSEC[] = {
    {offsetof(VkPhysicalDeviceThrottleHintFeaturesSEC, throttleHint), "throttleHint"},
};
#endif
#if defined(VK_QCOM_tile_memory_heap)
inline constexpr FeatureMember kVkPhysicalDeviceTileMemoryHeapFeaturesQCOM[] = {
    {offsetof(VkPhysicalDeviceTileMemoryHeapFeaturesQCOM, tileMemoryHeap), "tileMemoryHeap"},
};
#endif
#if defined(VK_QCOM_tile_properties)
inline constexpr FeatureMember kVkPhysicalDeviceTilePropertiesFeaturesQCOM[] = {
    {offsetof(VkPhysicalDeviceTilePropertiesFeaturesQCOM, tileProperties), "tileProperties"},
};
#endif
#if defined(VK_QCOM_tile_shading)
inline constexpr FeatureMember kVkPhysicalDeviceTileShadingFeaturesQCOM[] = {
    {offsetof(VkPhysicalDeviceTileShadingFeaturesQCOM, tileShading), "tileShading"},
    {offsetof(VkPhysicalDeviceTileShadingFeaturesQCOM, tileShadingFragmentStage), "tileShadingFragmentStage"},
    {offsetof(VkPhysicalDeviceTileShadingFeaturesQCOM, tileShadingColorAttachments), "tileShadingColorAttachments"},
    {offsetof(VkPhysicalDeviceTileShadingFeaturesQCOM, tileShadingDepthAttachments), "tileShadingDepthAttachments"},
    {offsetof(VkPhysicalDeviceTileShadingFeaturesQCOM, tileShadingStencilAttachments), "tileShadingStencilAttachments"},
    {offsetof(VkPhysicalDeviceTileShadingFeaturesQCOM, tileShadingInputAttachments), "tileShadingInputAttachments"},
    {offsetof(VkPhysicalDeviceTileShadingFeaturesQCOM, tileShadingSampledAttachments), "tileShadingSampledAttachments"},
    {offsetof(VkPhysicalDeviceTileShadingFeaturesQCOM, tileShadingPerTileDraw), "tileShadingPerTileDraw"},
    {offsetof(VkPhysicalDeviceTileShadingFeaturesQCOM, tileShadingPerTileDispatch), "tileShadingPerTileDispatch"},
    {offsetof(VkPhysicalDeviceTileShadingFeaturesQCOM, tileShadingDispatchTile), "tileShadingDispatchTile"},
    {offsetof(VkPhysicalDeviceTileShadingFeaturesQCOM, tileShadingApron), "tileShadingApron"},
    {offsetof(VkPhysicalDeviceTileShadingFeaturesQCOM, tileShadingAnisotropicApron), "tileShadingAnisotropicApron"},
    {offsetof(VkPhysicalDeviceTileShadingFeaturesQCOM, tileShadingAtomicOps), "tileShadingAtomicOps"},
    {offsetof(VkPhysicalDeviceTileShadingFeaturesQCOM, tileShadingImageProcessing), "tileShadingImageProcessing"},
};
#endif
#if defined(VK_VERSION_1_2)
inline constexpr FeatureMember kVkPhysicalDeviceTimelineSemaphoreFeatures[] = {
    {offsetof(VkPhysicalDeviceTimelineSemaphoreFeatures, timelineSemaphore), "timelineSemaphore"},
};
#endif
#if defined(VK_EXT_transform_feedback)
inline constexpr FeatureMember kVkPhysicalDeviceTransformFeedbackFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceTransformFeedbackFeaturesEXT, transformFeedback), "transformFeedback"},
    {offsetof(VkPhysicalDeviceTransformFeedbackFeaturesEXT, geometryStreams), "geometryStreams"},
};
#endif
#if defined(VK_KHR_unified_image_layouts)
inline constexpr FeatureMember kVkPhysicalDeviceUnifiedImageLayoutsFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceUnifiedImageLayoutsFeaturesKHR, unifiedImageLayouts), "unifiedImageLayouts"},
    {offsetof(VkPhysicalDeviceUnifiedImageLayoutsFeaturesKHR, unifiedImageLayoutsVideo), "unifiedImageLayoutsVideo"},
};
#endif
#if defined(VK_VERSION_1_2)
inline constexpr FeatureMember kVkPhysicalDeviceUniformBufferStandardLayoutFeatures[] = {
    {offsetof(VkPhysicalDeviceUniformBufferStandardLayoutFeatures, uniformBufferStandardLayout), "uniformBufferStandardLayout"},
};
#endif
#if defined(VK_VERSION_1_1)
inline constexpr FeatureMember kVkPhysicalDeviceVariablePointersFeatures[] = {
    {offsetof(VkPhysicalDeviceVariablePointersFeatures, variablePointersStorageBuffer), "variablePointersStorageBuffer"},
    {offsetof(VkPhysicalDeviceVariablePointersFeatures, variablePointers), "variablePointers"},
};
#endif
#if defined(VK_VERSION_1_4)
inline constexpr FeatureMember kVkPhysicalDeviceVertexAttributeDivisorFeatures[] = {
    {offsetof(VkPhysicalDeviceVertexAttributeDivisorFeatures, vertexAttributeInstanceRateDivisor), "vertexAttributeInstanceRateDivisor"},
    {offsetof(VkPhysicalDeviceVertexAttributeDivisorFeatures, vertexAttributeInstanceRateZeroDivisor), "vertexAttributeInstanceRateZeroDivisor"},
};
#endif
#if defined(VK_EXT_vertex_attribute_robustness)
inline constexpr FeatureMember kVkPhysicalDeviceVertexAttributeRobustnessFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceVertexAttributeRobustnessFeaturesEXT, vertexAttributeRobustness), "vertexAttributeRobustness"},
};
#endif
#if defined(VK_EXT_vertex_input_dynamic_state)
inline constexpr FeatureMember kVkPhysicalDeviceVertexInputDynamicStateFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceVertexInputDynamicStateFeaturesEXT, vertexInputDynamicState), "vertexInputDynamicState"},
};
#endif
#if defined(VK_KHR_video_decode_vp9)
inline constexpr FeatureMember kVkPhysicalDeviceVideoDecodeVP9FeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceVideoDecodeVP9FeaturesKHR, videoDecodeVP9), "videoDecodeVP9"},
};
#endif
#if defined(VK_KHR_video_encode_av1)
inline constexpr FeatureMember kVkPhysicalDeviceVideoEncodeAV1FeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceVideoEncodeAV1FeaturesKHR, videoEncodeAV1), "videoEncodeAV1"},
};
#endif
#if defined(VK_KHR_video_encode_feedback2)
inline constexpr FeatureMember kVkPhysicalDeviceVideoEncodeFeedback2FeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceVideoEncodeFeedback2FeaturesKHR, videoEncodeFeedback2), "videoEncodeFeedback2"},
};
#endif
#if defined(VK_KHR_video_encode_intra_refresh)
inline constexpr FeatureMember kVkPhysicalDeviceVideoEncodeIntraRefreshFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceVideoEncodeIntraRefreshFeaturesKHR, videoEncodeIntraRefresh), "videoEncodeIntraRefresh"},
};
#endif
#if defined(VK_KHR_video_encode_quantization_map)
inline constexpr FeatureMember kVkPhysicalDeviceVideoEncodeQuantizationMapFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceVideoEncodeQuantizationMapFeaturesKHR, videoEncodeQuantizationMap), "videoEncodeQuantizationMap"},
};
#endif
#if defined(VK_VALVE_video_encode_rgb_conversion)
inline constexpr FeatureMember kVkPhysicalDeviceVideoEncodeRgbConversionFeaturesVALVE[] = {
    {offsetof(VkPhysicalDeviceVideoEncodeRgbConversionFeaturesVALVE, videoEncodeRgbConversion), "videoEncodeRgbConversion"},
};
#endif
#if defined(VK_KHR_video_maintenance1)
inline constexpr FeatureMember kVkPhysicalDeviceVideoMaintenance1FeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceVideoMaintenance1FeaturesKHR, videoMaintenance1), "videoMaintenance1"},
};
#endif
#if defined(VK_KHR_video_maintenance2)
inline constexpr FeatureMember kVkPhysicalDeviceVideoMaintenance2FeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceVideoMaintenance2FeaturesKHR, videoMaintenance2), "videoMaintenance2"},
};
#endif
#if defined(VK_VERSION_1_2)
inline constexpr FeatureMember kVkPhysicalDeviceVulkan11Features[] = {
    {offsetof(VkPhysicalDeviceVulkan11Features, storageBuffer16BitAccess), "storageBuffer16BitAccess"},
    {offsetof(VkPhysicalDeviceVulkan11Features, uniformAndStorageBuffer16BitAccess), "uniformAndStorageBuffer16BitAccess"},
    {offsetof(VkPhysicalDeviceVulkan11Features, storagePushConstant16), "storagePushConstant16"},
    {offsetof(VkPhysicalDeviceVulkan11Features, storageInputOutput16), "storageInputOutput16"},
    {offsetof(VkPhysicalDeviceVulkan11Features, multiview), "multiview"},
    {offsetof(VkPhysicalDeviceVulkan11Features, multiviewGeometryShader), "multiviewGeometryShader"},
    {offsetof(VkPhysicalDeviceVulkan11Features, multiviewTessellationShader), "multiviewTessellationShader"},
    {offsetof(VkPhysicalDeviceVulkan11Features, variablePointersStorageBuffer), "variablePointersStorageBuffer"},
    {offsetof(VkPhysicalDeviceVulkan11Features, variablePointers), "variablePointers"},
    {offsetof(VkPhysicalDeviceVulkan11Features, protectedMemory), "protectedMemory"},
    {offsetof(VkPhysicalDeviceVulkan11Features, samplerYcbcrConversion), "samplerYcbcrConversion"},
    {offsetof(VkPhysicalDeviceVulkan11Features, shaderDrawParameters), "shaderDrawParameters"},
};
#endif
#if defined(VK_VERSION_1_2)
inline constexpr FeatureMember kVkPhysicalDeviceVulkan12Features[] = {
    {offsetof(VkPhysicalDeviceVulkan12Features, samplerMirrorClampToEdge), "samplerMirrorClampToEdge"},
    {offsetof(VkPhysicalDeviceVulkan12Features, drawIndirectCount), "drawIndirectCount"},
    {offsetof(VkPhysicalDeviceVulkan12Features, storageBuffer8BitAccess), "storageBuffer8BitAccess"},
    {offsetof(VkPhysicalDeviceVulkan12Features, uniformAndStorageBuffer8BitAccess), "uniformAndStorageBuffer8BitAccess"},
    {offsetof(VkPhysicalDeviceVulkan12Features, storagePushConstant8), "storagePushConstant8"},
    {offsetof(VkPhysicalDeviceVulkan12Features, shaderBufferInt64Atomics), "shaderBufferInt64Atomics"},
    {offsetof(VkPhysicalDeviceVulkan12Features, shaderSharedInt64Atomics), "shaderSharedInt64Atomics"},
    {offsetof(VkPhysicalDeviceVulkan12Features, shaderFloat16), "shaderFloat16"},
    {offsetof(VkPhysicalDeviceVulkan12Features, shaderInt8), "shaderInt8"},
    {offsetof(VkPhysicalDeviceVulkan12Features, descriptorIndexing), "descriptorIndexing"},
    {offsetof(VkPhysicalDeviceVulkan12Features, shaderInputAttachmentArrayDynamicIndexing), "shaderInputAttachmentArrayDynamicIndexing"},
    {offsetof(VkPhysicalDeviceVulkan12Features, shaderUniformTexelBufferArrayDynamicIndexing), "shaderUniformTexelBufferArrayDynamicIndexing"},
    {offsetof(VkPhysicalDeviceVulkan12Features, shaderStorageTexelBufferArrayDynamicIndexing), "shaderStorageTexelBufferArrayDynamicIndexing"},
    {offsetof(VkPhysicalDeviceVulkan12Features, shaderUniformBufferArrayNonUniformIndexing), "shaderUniformBufferArrayNonUniformIndexing"},
    {offsetof(VkPhysicalDeviceVulkan12Features, shaderSampledImageArrayNonUniformIndexing), "shaderSampledImageArrayNonUniformIndexing"},
    {offsetof(VkPhysicalDeviceVulkan12Features, shaderStorageBufferArrayNonUniformIndexing), "shaderStorageBufferArrayNonUniformIndexing"},
    {offsetof(VkPhysicalDeviceVulkan12Features, shaderStorageImageArrayNonUniformIndexing), "shaderStorageImageArrayNonUniformIndexing"},
    {offsetof(VkPhysicalDeviceVulkan12Features, shaderInputAttachmentArrayNonUniformIndexing), "shaderInputAttachmentArrayNonUniformIndexing"},
    {offsetof(VkPhysicalDeviceVulkan12Features, shaderUniformTexelBufferArrayNonUniformIndexing), "shaderUniformTexelBufferArrayNonUniformIndexing"},
    {offsetof(VkPhysicalDeviceVulkan12Features, shaderStorageTexelBufferArrayNonUniformIndexing), "shaderStorageTexelBufferArrayNonUniformIndexing"},
    {offsetof(VkPhysicalDeviceVulkan12Features, descriptorBindingUniformBufferUpdateAfterBind), "descriptorBindingUniformBufferUpdateAfterBind"},
    {offsetof(VkPhysicalDeviceVulkan12Features, descriptorBindingSampledImageUpdateAfterBind), "descriptorBindingSampledImageUpdateAfterBind"},
    {offsetof(VkPhysicalDeviceVulkan12Features, descriptorBindingStorageImageUpdateAfterBind), "descriptorBindingStorageImageUpdateAfterBind"},
    {offsetof(VkPhysicalDeviceVulkan12Features, descriptorBindingStorageBufferUpdateAfterBind), "descriptorBindingStorageBufferUpdateAfterBind"},
    {offsetof(VkPhysicalDeviceVulkan12Features, descriptorBindingUniformTexelBufferUpdateAfterBind), "descriptorBindingUniformTexelBufferUpdateAfterBind"},
    {offsetof(VkPhysicalDeviceVulkan12Features, descriptorBindingStorageTexelBufferUpdateAfterBind), "descriptorBindingStorageTexelBufferUpdateAfterBind"},
    {offsetof(VkPhysicalDeviceVulkan12Features, descriptorBindingUpdateUnusedWhilePending), "descriptorBindingUpdateUnusedWhilePending"},
    {offsetof(VkPhysicalDeviceVulkan12Features, descriptorBindingPartiallyBound), "descriptorBindingPartiallyBound"},
    {offsetof(VkPhysicalDeviceVulkan12Features, descriptorBindingVariableDescriptorCount), "descriptorBindingVariableDescriptorCount"},
    {offsetof(VkPhysicalDeviceVulkan12Features, runtimeDescriptorArray), "runtimeDescriptorArray"},
    {offsetof(VkPhysicalDeviceVulkan12Features, samplerFilterMinmax), "samplerFilterMinmax"},
    {offsetof(VkPhysicalDeviceVulkan12Features, scalarBlockLayout), "scalarBlockLayout"},
    {offsetof(VkPhysicalDeviceVulkan12Features, imagelessFramebuffer), "imagelessFramebuffer"},
    {offsetof(VkPhysicalDeviceVulkan12Features, uniformBufferStandardLayout), "uniformBufferStandardLayout"},
    {offsetof(VkPhysicalDeviceVulkan12Features, shaderSubgroupExtendedTypes), "shaderSubgroupExtendedTypes"},
    {offsetof(VkPhysicalDeviceVulkan12Features, separateDepthStencilLayouts), "separateDepthStencilLayouts"},
    {offsetof(VkPhysicalDeviceVulkan12Features, hostQueryReset), "hostQueryReset"},
    {offsetof(VkPhysicalDeviceVulkan12Features, timelineSemaphore), "timelineSemaphore"},
    {offsetof(VkPhysicalDeviceVulkan12Features, bufferDeviceAddress), "bufferDeviceAddress"},
    {offsetof(VkPhysicalDeviceVulkan12Features, bufferDeviceAddressCaptureReplay), "bufferDeviceAddressCaptureReplay"},
    {offsetof(VkPhysicalDeviceVulkan12Features, bufferDeviceAddressMultiDevice), "bufferDeviceAddressMultiDevice"},
    {offsetof(VkPhysicalDeviceVulkan12Features, vulkanMemoryModel), "vulkanMemoryModel"},
    {offsetof(VkPhysicalDeviceVulkan12Features, vulkanMemoryModelDeviceScope), "vulkanMemoryModelDeviceScope"},
    {offsetof(VkPhysicalDeviceVulkan12Features, vulkanMemoryModelAvailabilityVisibilityChains), "vulkanMemoryModelAvailabilityVisibilityChains"},
    {offsetof(VkPhysicalDeviceVulkan12Features, shaderOutputViewportIndex), "shaderOutputViewportIndex"},
    {offsetof(VkPhysicalDeviceVulkan12Features, shaderOutputLayer), "shaderOutputLayer"},
    {offsetof(VkPhysicalDeviceVulkan12Features, subgroupBroadcastDynamicId), "subgroupBroadcastDynamicId"},
};
#endif
#if defined(VK_VERSION_1_3)
inline constexpr FeatureMember kVkPhysicalDeviceVulkan13Features[] = {
    {offsetof(VkPhysicalDeviceVulkan13Features, robustImageAccess), "robustImageAccess"},
    {offsetof(VkPhysicalDeviceVulkan13Features, inlineUniformBlock), "inlineUniformBlock"},
    {offsetof(VkPhysicalDeviceVulkan13Features, descriptorBindingInlineUniformBlockUpdateAfterBind), "descriptorBindingInlineUniformBlockUpdateAfterBind"},
    {offsetof(VkPhysicalDeviceVulkan13Features, pipelineCreationCacheControl), "pipelineCreationCacheControl"},
    {offsetof(VkPhysicalDeviceVulkan13Features, privateData), "privateData"},
    {offsetof(VkPhysicalDeviceVulkan13Features, shaderDemoteToHelperInvocation), "shaderDemoteToHelperInvocation"},
    {offsetof(VkPhysicalDeviceVulkan13Features, shaderTerminateInvocation), "shaderTerminateInvocation"},
    {offsetof(VkPhysicalDeviceVulkan13Features, subgroupSizeControl), "subgroupSizeControl"},
    {offsetof(VkPhysicalDeviceVulkan13Features, computeFullSubgroups), "computeFullSubgroups"},
    {offsetof(VkPhysicalDeviceVulkan13Features, synchronization2), "synchronization2"},
    {offsetof(VkPhysicalDeviceVulkan13Features, textureCompressionASTC_HDR), "textureCompressionASTC_HDR"},
    {offsetof(VkPhysicalDeviceVulkan13Features, shaderZeroInitializeWorkgroupMemory), "shaderZeroInitializeWorkgroupMemory"},
    {offsetof(VkPhysicalDeviceVulkan13Features, dynamicRendering), "dynamicRendering"},
    {offsetof(VkPhysicalDeviceVulkan13Features, shaderIntegerDotProduct), "shaderIntegerDotProduct"},
    {offsetof(VkPhysicalDeviceVulkan13Features, maintenance4), "maintenance4"},
};
#endif
#if defined(VK_VERSION_1_4)
inline constexpr FeatureMember kVkPhysicalDeviceVulkan14Features[] = {
    {offsetof(VkPhysicalDeviceVulkan14Features, globalPriorityQuery), "globalPriorityQuery"},
    {offsetof(VkPhysicalDeviceVulkan14Features, shaderSubgroupRotate), "shaderSubgroupRotate"},
    {offsetof(VkPhysicalDeviceVulkan14Features, shaderSubgroupRotateClustered), "shaderSubgroupRotateClustered"},
    {offsetof(VkPhysicalDeviceVulkan14Features, shaderFloatControls2), "shaderFloatControls2"},
    {offsetof(VkPhysicalDeviceVulkan14Features, shaderExpectAssume), "shaderExpectAssume"},
    {offsetof(VkPhysicalDeviceVulkan14Features, rectangularLines), "rectangularLines"},
    {offsetof(VkPhysicalDeviceVulkan14Features, bresenhamLines), "bresenhamLines"},
    {offsetof(VkPhysicalDeviceVulkan14Features, smoothLines), "smoothLines"},
    {offsetof(VkPhysicalDeviceVulkan14Features, stippledRectangularLines), "stippledRectangularLines"},
    {offsetof(VkPhysicalDeviceVulkan14Features, stippledBresenhamLines), "stippledBresenhamLines"},
    {offsetof(VkPhysicalDeviceVulkan14Features, stippledSmoothLines), "stippledSmoothLines"},
    {offsetof(VkPhysicalDeviceVulkan14Features, vertexAttributeInstanceRateDivisor), "vertexAttributeInstanceRateDivisor"},
    {offsetof(VkPhysicalDeviceVulkan14Features, vertexAttributeInstanceRateZeroDivisor), "vertexAttributeInstanceRateZeroDivisor"},
    {offsetof(VkPhysicalDeviceVulkan14Features, indexTypeUint8), "indexTypeUint8"},
    {offsetof(VkPhysicalDeviceVulkan14Features, dynamicRenderingLocalRead), "dynamicRenderingLocalRead"},
    {offsetof(VkPhysicalDeviceVulkan14Features, maintenance5), "maintenance5"},
    {offsetof(VkPhysicalDeviceVulkan14Features, maintenance6), "maintenance6"},
    {offsetof(VkPhysicalDeviceVulkan14Features, pipelineProtectedAccess), "pipelineProtectedAccess"},
    {offsetof(VkPhysicalDeviceVulkan14Features, pipelineRobustness), "pipelineRobustness"},
    {offsetof(VkPhysicalDeviceVulkan14Features, hostImageCopy), "hostImageCopy"},
    {offsetof(VkPhysicalDeviceVulkan14Features, pushDescriptor), "pushDescriptor"},
};
#endif
#if defined(VK_VERSION_1_2)
inline constexpr FeatureMember kVkPhysicalDeviceVulkanMemoryModelFeatures[] = {
    {offsetof(VkPhysicalDeviceVulkanMemoryModelFeatures, vulkanMemoryModel), "vulkanMemoryModel"},
    {offsetof(VkPhysicalDeviceVulkanMemoryModelFeatures, vulkanMemoryModelDeviceScope), "vulkanMemoryModelDeviceScope"},
    {offsetof(VkPhysicalDeviceVulkanMemoryModelFeatures, vulkanMemoryModelAvailabilityVisibilityChains), "vulkanMemoryModelAvailabilityVisibilityChains"},
};
#endif
#if defined(VK_KHR_workgroup_memory_explicit_layout)
inline constexpr FeatureMember kVkPhysicalDeviceWorkgroupMemoryExplicitLayoutFeaturesKHR[] = {
    {offsetof(VkPhysicalDeviceWorkgroupMemoryExplicitLayoutFeaturesKHR, workgroupMemoryExplicitLayout), "workgroupMemoryExplicitLayout"},
    {offsetof(VkPhysicalDeviceWorkgroupMemoryExplicitLayoutFeaturesKHR, workgroupMemoryExplicitLayoutScalarBlockLayout), "workgroupMemoryExplicitLayoutScalarBlockLayout"},
    {offsetof(VkPhysicalDeviceWorkgroupMemoryExplicitLayoutFeaturesKHR, workgroupMemoryExplicitLayout8BitAccess), "workgroupMemoryExplicitLayout8BitAccess"},
    {offsetof(VkPhysicalDeviceWorkgroupMemoryExplicitLayoutFeaturesKHR, workgroupMemoryExplicitLayout16BitAccess), "workgroupMemoryExplicitLayout16BitAccess"},
};
#endif
#if defined(VK_EXT_ycbcr_2plane_444_formats)
inline constexpr FeatureMember kVkPhysicalDeviceYcbcr2Plane444FormatsFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceYcbcr2Plane444FormatsFeaturesEXT, ycbcr2plane444Formats), "ycbcr2plane444Formats"},
};
#endif
#if defined(VK_QCOM_ycbcr_degamma)
inline constexpr FeatureMember kVkPhysicalDeviceYcbcrDegammaFeaturesQCOM[] = {
    {offsetof(VkPhysicalDeviceYcbcrDegammaFeaturesQCOM, ycbcrDegamma), "ycbcrDegamma"},
};
#endif
#if defined(VK_EXT_ycbcr_image_arrays)
inline constexpr FeatureMember kVkPhysicalDeviceYcbcrImageArraysFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceYcbcrImageArraysFeaturesEXT, ycbcrImageArrays), "ycbcrImageArrays"},
};
#endif
#if defined(VK_EXT_zero_initialize_device_memory)
inline constexpr FeatureMember kVkPhysicalDeviceZeroInitializeDeviceMemoryFeaturesEXT[] = {
    {offsetof(VkPhysicalDeviceZeroInitializeDeviceMemoryFeaturesEXT, zeroInitializeDeviceMemory), "zeroInitializeDeviceMemory"},
};
#endif
#if defined(VK_VERSION_1_3)
inline constexpr FeatureMember kVkPhysicalDeviceZeroInitializeWorkgroupMemoryFeatures[] = {
    {offsetof(VkPhysicalDeviceZeroInitializeWorkgroupMemoryFeatures, shaderZeroInitializeWorkgroupMemory), "shaderZeroInitializeWorkgroupMemory"},
};
#endif
} // namespace FeatureTables

/// Every feature structure, VkPhysicalDeviceFeatures2 (Vulkan 1.0's features) first.
inline constexpr FeatureStructInfo kFeatureStructs[] = {
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, "VkPhysicalDeviceFeatures", "", "1.0", sizeof(VkPhysicalDeviceFeatures2), FeatureTables::kVkPhysicalDeviceFeatures2},
#if defined(VK_VERSION_1_1)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_16BIT_STORAGE_FEATURES, "VkPhysicalDevice16BitStorageFeatures", "", "1.1", sizeof(VkPhysicalDevice16BitStorageFeatures), FeatureTables::kVkPhysicalDevice16BitStorageFeatures},
#endif
#if defined(VK_EXT_4444_formats)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_4444_FORMATS_FEATURES_EXT, "VkPhysicalDevice4444FormatsFeaturesEXT", "VK_EXT_4444_formats", "", sizeof(VkPhysicalDevice4444FormatsFeaturesEXT), FeatureTables::kVkPhysicalDevice4444FormatsFeaturesEXT},
#endif
#if defined(VK_VERSION_1_2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_8BIT_STORAGE_FEATURES, "VkPhysicalDevice8BitStorageFeatures", "", "1.2", sizeof(VkPhysicalDevice8BitStorageFeatures), FeatureTables::kVkPhysicalDevice8BitStorageFeatures},
#endif
#if defined(VK_EXT_astc_decode_mode)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ASTC_DECODE_FEATURES_EXT, "VkPhysicalDeviceASTCDecodeFeaturesEXT", "VK_EXT_astc_decode_mode", "", sizeof(VkPhysicalDeviceASTCDecodeFeaturesEXT), FeatureTables::kVkPhysicalDeviceASTCDecodeFeaturesEXT},
#endif
#if defined(VK_KHR_acceleration_structure)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR, "VkPhysicalDeviceAccelerationStructureFeaturesKHR", "VK_KHR_acceleration_structure", "", sizeof(VkPhysicalDeviceAccelerationStructureFeaturesKHR), FeatureTables::kVkPhysicalDeviceAccelerationStructureFeaturesKHR},
#endif
#if defined(VK_EXT_device_address_binding_report)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ADDRESS_BINDING_REPORT_FEATURES_EXT, "VkPhysicalDeviceAddressBindingReportFeaturesEXT", "VK_EXT_device_address_binding_report", "", sizeof(VkPhysicalDeviceAddressBindingReportFeaturesEXT), FeatureTables::kVkPhysicalDeviceAddressBindingReportFeaturesEXT},
#endif
#if defined(VK_SEC_amigo_profiling)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_AMIGO_PROFILING_FEATURES_SEC, "VkPhysicalDeviceAmigoProfilingFeaturesSEC", "VK_SEC_amigo_profiling", "", sizeof(VkPhysicalDeviceAmigoProfilingFeaturesSEC), FeatureTables::kVkPhysicalDeviceAmigoProfilingFeaturesSEC},
#endif
#if defined(VK_AMD_anti_lag)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ANTI_LAG_FEATURES_AMD, "VkPhysicalDeviceAntiLagFeaturesAMD", "VK_AMD_anti_lag", "", sizeof(VkPhysicalDeviceAntiLagFeaturesAMD), FeatureTables::kVkPhysicalDeviceAntiLagFeaturesAMD},
#endif
#if defined(VK_EXT_attachment_feedback_loop_dynamic_state)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ATTACHMENT_FEEDBACK_LOOP_DYNAMIC_STATE_FEATURES_EXT, "VkPhysicalDeviceAttachmentFeedbackLoopDynamicStateFeaturesEXT", "VK_EXT_attachment_feedback_loop_dynamic_state", "", sizeof(VkPhysicalDeviceAttachmentFeedbackLoopDynamicStateFeaturesEXT), FeatureTables::kVkPhysicalDeviceAttachmentFeedbackLoopDynamicStateFeaturesEXT},
#endif
#if defined(VK_EXT_attachment_feedback_loop_layout)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ATTACHMENT_FEEDBACK_LOOP_LAYOUT_FEATURES_EXT, "VkPhysicalDeviceAttachmentFeedbackLoopLayoutFeaturesEXT", "VK_EXT_attachment_feedback_loop_layout", "", sizeof(VkPhysicalDeviceAttachmentFeedbackLoopLayoutFeaturesEXT), FeatureTables::kVkPhysicalDeviceAttachmentFeedbackLoopLayoutFeaturesEXT},
#endif
#if defined(VK_EXT_blend_operation_advanced)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BLEND_OPERATION_ADVANCED_FEATURES_EXT, "VkPhysicalDeviceBlendOperationAdvancedFeaturesEXT", "VK_EXT_blend_operation_advanced", "", sizeof(VkPhysicalDeviceBlendOperationAdvancedFeaturesEXT), FeatureTables::kVkPhysicalDeviceBlendOperationAdvancedFeaturesEXT},
#endif
#if defined(VK_EXT_border_color_swizzle)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BORDER_COLOR_SWIZZLE_FEATURES_EXT, "VkPhysicalDeviceBorderColorSwizzleFeaturesEXT", "VK_EXT_border_color_swizzle", "", sizeof(VkPhysicalDeviceBorderColorSwizzleFeaturesEXT), FeatureTables::kVkPhysicalDeviceBorderColorSwizzleFeaturesEXT},
#endif
#if defined(VK_VERSION_1_2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES, "VkPhysicalDeviceBufferDeviceAddressFeatures", "", "1.2", sizeof(VkPhysicalDeviceBufferDeviceAddressFeatures), FeatureTables::kVkPhysicalDeviceBufferDeviceAddressFeatures},
#endif
#if defined(VK_EXT_buffer_device_address)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES_EXT, "VkPhysicalDeviceBufferDeviceAddressFeaturesEXT", "VK_EXT_buffer_device_address", "", sizeof(VkPhysicalDeviceBufferDeviceAddressFeaturesEXT), FeatureTables::kVkPhysicalDeviceBufferDeviceAddressFeaturesEXT},
#endif
#if defined(VK_NV_cluster_acceleration_structure)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CLUSTER_ACCELERATION_STRUCTURE_FEATURES_NV, "VkPhysicalDeviceClusterAccelerationStructureFeaturesNV", "VK_NV_cluster_acceleration_structure", "", sizeof(VkPhysicalDeviceClusterAccelerationStructureFeaturesNV), FeatureTables::kVkPhysicalDeviceClusterAccelerationStructureFeaturesNV},
#endif
#if defined(VK_HUAWEI_cluster_culling_shader)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CLUSTER_CULLING_SHADER_FEATURES_HUAWEI, "VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI", "VK_HUAWEI_cluster_culling_shader", "", sizeof(VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI), FeatureTables::kVkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI},
#endif
#if defined(VK_AMD_device_coherent_memory)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COHERENT_MEMORY_FEATURES_AMD, "VkPhysicalDeviceCoherentMemoryFeaturesAMD", "VK_AMD_device_coherent_memory", "", sizeof(VkPhysicalDeviceCoherentMemoryFeaturesAMD), FeatureTables::kVkPhysicalDeviceCoherentMemoryFeaturesAMD},
#endif
#if defined(VK_EXT_color_write_enable)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COLOR_WRITE_ENABLE_FEATURES_EXT, "VkPhysicalDeviceColorWriteEnableFeaturesEXT", "VK_EXT_color_write_enable", "", sizeof(VkPhysicalDeviceColorWriteEnableFeaturesEXT), FeatureTables::kVkPhysicalDeviceColorWriteEnableFeaturesEXT},
#endif
#if defined(VK_NV_command_buffer_inheritance)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COMMAND_BUFFER_INHERITANCE_FEATURES_NV, "VkPhysicalDeviceCommandBufferInheritanceFeaturesNV", "VK_NV_command_buffer_inheritance", "", sizeof(VkPhysicalDeviceCommandBufferInheritanceFeaturesNV), FeatureTables::kVkPhysicalDeviceCommandBufferInheritanceFeaturesNV},
#endif
#if defined(VK_NV_compute_occupancy_priority)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COMPUTE_OCCUPANCY_PRIORITY_FEATURES_NV, "VkPhysicalDeviceComputeOccupancyPriorityFeaturesNV", "VK_NV_compute_occupancy_priority", "", sizeof(VkPhysicalDeviceComputeOccupancyPriorityFeaturesNV), FeatureTables::kVkPhysicalDeviceComputeOccupancyPriorityFeaturesNV},
#endif
#if defined(VK_KHR_compute_shader_derivatives)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COMPUTE_SHADER_DERIVATIVES_FEATURES_KHR, "VkPhysicalDeviceComputeShaderDerivativesFeaturesKHR", "VK_KHR_compute_shader_derivatives", "", sizeof(VkPhysicalDeviceComputeShaderDerivativesFeaturesKHR), FeatureTables::kVkPhysicalDeviceComputeShaderDerivativesFeaturesKHR},
#endif
#if defined(VK_EXT_conditional_rendering)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CONDITIONAL_RENDERING_FEATURES_EXT, "VkPhysicalDeviceConditionalRenderingFeaturesEXT", "VK_EXT_conditional_rendering", "", sizeof(VkPhysicalDeviceConditionalRenderingFeaturesEXT), FeatureTables::kVkPhysicalDeviceConditionalRenderingFeaturesEXT},
#endif
#if defined(VK_NV_cooperative_matrix2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_2_FEATURES_NV, "VkPhysicalDeviceCooperativeMatrix2FeaturesNV", "VK_NV_cooperative_matrix2", "", sizeof(VkPhysicalDeviceCooperativeMatrix2FeaturesNV), FeatureTables::kVkPhysicalDeviceCooperativeMatrix2FeaturesNV},
#endif
#if defined(VK_QCOM_cooperative_matrix_conversion)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_CONVERSION_FEATURES_QCOM, "VkPhysicalDeviceCooperativeMatrixConversionFeaturesQCOM", "VK_QCOM_cooperative_matrix_conversion", "", sizeof(VkPhysicalDeviceCooperativeMatrixConversionFeaturesQCOM), FeatureTables::kVkPhysicalDeviceCooperativeMatrixConversionFeaturesQCOM},
#endif
#if defined(VK_NV_cooperative_matrix_decode_vector)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_DECODE_VECTOR_FEATURES_NV, "VkPhysicalDeviceCooperativeMatrixDecodeVectorFeaturesNV", "VK_NV_cooperative_matrix_decode_vector", "", sizeof(VkPhysicalDeviceCooperativeMatrixDecodeVectorFeaturesNV), FeatureTables::kVkPhysicalDeviceCooperativeMatrixDecodeVectorFeaturesNV},
#endif
#if defined(VK_KHR_cooperative_matrix)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_FEATURES_KHR, "VkPhysicalDeviceCooperativeMatrixFeaturesKHR", "VK_KHR_cooperative_matrix", "", sizeof(VkPhysicalDeviceCooperativeMatrixFeaturesKHR), FeatureTables::kVkPhysicalDeviceCooperativeMatrixFeaturesKHR},
#endif
#if defined(VK_NV_cooperative_matrix)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_FEATURES_NV, "VkPhysicalDeviceCooperativeMatrixFeaturesNV", "VK_NV_cooperative_matrix", "", sizeof(VkPhysicalDeviceCooperativeMatrixFeaturesNV), FeatureTables::kVkPhysicalDeviceCooperativeMatrixFeaturesNV},
#endif
#if defined(VK_NV_cooperative_vector)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_VECTOR_FEATURES_NV, "VkPhysicalDeviceCooperativeVectorFeaturesNV", "VK_NV_cooperative_vector", "", sizeof(VkPhysicalDeviceCooperativeVectorFeaturesNV), FeatureTables::kVkPhysicalDeviceCooperativeVectorFeaturesNV},
#endif
#if defined(VK_KHR_copy_memory_indirect)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COPY_MEMORY_INDIRECT_FEATURES_KHR, "VkPhysicalDeviceCopyMemoryIndirectFeaturesKHR", "VK_KHR_copy_memory_indirect", "", sizeof(VkPhysicalDeviceCopyMemoryIndirectFeaturesKHR), FeatureTables::kVkPhysicalDeviceCopyMemoryIndirectFeaturesKHR},
#endif
#if defined(VK_NV_copy_memory_indirect)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COPY_MEMORY_INDIRECT_FEATURES_NV, "VkPhysicalDeviceCopyMemoryIndirectFeaturesNV", "VK_NV_copy_memory_indirect", "", sizeof(VkPhysicalDeviceCopyMemoryIndirectFeaturesNV), FeatureTables::kVkPhysicalDeviceCopyMemoryIndirectFeaturesNV},
#endif
#if defined(VK_NV_corner_sampled_image)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CORNER_SAMPLED_IMAGE_FEATURES_NV, "VkPhysicalDeviceCornerSampledImageFeaturesNV", "VK_NV_corner_sampled_image", "", sizeof(VkPhysicalDeviceCornerSampledImageFeaturesNV), FeatureTables::kVkPhysicalDeviceCornerSampledImageFeaturesNV},
#endif
#if defined(VK_NV_coverage_reduction_mode)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COVERAGE_REDUCTION_MODE_FEATURES_NV, "VkPhysicalDeviceCoverageReductionModeFeaturesNV", "VK_NV_coverage_reduction_mode", "", sizeof(VkPhysicalDeviceCoverageReductionModeFeaturesNV), FeatureTables::kVkPhysicalDeviceCoverageReductionModeFeaturesNV},
#endif
#if defined(VK_QCOM_filter_cubic_clamp)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CUBIC_CLAMP_FEATURES_QCOM, "VkPhysicalDeviceCubicClampFeaturesQCOM", "VK_QCOM_filter_cubic_clamp", "", sizeof(VkPhysicalDeviceCubicClampFeaturesQCOM), FeatureTables::kVkPhysicalDeviceCubicClampFeaturesQCOM},
#endif
#if defined(VK_QCOM_filter_cubic_weights)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CUBIC_WEIGHTS_FEATURES_QCOM, "VkPhysicalDeviceCubicWeightsFeaturesQCOM", "VK_QCOM_filter_cubic_weights", "", sizeof(VkPhysicalDeviceCubicWeightsFeaturesQCOM), FeatureTables::kVkPhysicalDeviceCubicWeightsFeaturesQCOM},
#endif
#if defined(VK_EXT_custom_border_color)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CUSTOM_BORDER_COLOR_FEATURES_EXT, "VkPhysicalDeviceCustomBorderColorFeaturesEXT", "VK_EXT_custom_border_color", "", sizeof(VkPhysicalDeviceCustomBorderColorFeaturesEXT), FeatureTables::kVkPhysicalDeviceCustomBorderColorFeaturesEXT},
#endif
#if defined(VK_EXT_custom_resolve)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CUSTOM_RESOLVE_FEATURES_EXT, "VkPhysicalDeviceCustomResolveFeaturesEXT", "VK_EXT_custom_resolve", "", sizeof(VkPhysicalDeviceCustomResolveFeaturesEXT), FeatureTables::kVkPhysicalDeviceCustomResolveFeaturesEXT},
#endif
#if defined(VK_ARM_data_graph)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DATA_GRAPH_FEATURES_ARM, "VkPhysicalDeviceDataGraphFeaturesARM", "VK_ARM_data_graph", "", sizeof(VkPhysicalDeviceDataGraphFeaturesARM), FeatureTables::kVkPhysicalDeviceDataGraphFeaturesARM},
#endif
#if defined(VK_QCOM_data_graph_model)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DATA_GRAPH_MODEL_FEATURES_QCOM, "VkPhysicalDeviceDataGraphModelFeaturesQCOM", "VK_QCOM_data_graph_model", "", sizeof(VkPhysicalDeviceDataGraphModelFeaturesQCOM), FeatureTables::kVkPhysicalDeviceDataGraphModelFeaturesQCOM},
#endif
#if defined(VK_ARM_data_graph_neural_accelerator_statistics)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DATA_GRAPH_NEURAL_ACCELERATOR_STATISTICS_FEATURES_ARM, "VkPhysicalDeviceDataGraphNeuralAcceleratorStatisticsFeaturesARM", "VK_ARM_data_graph_neural_accelerator_statistics", "", sizeof(VkPhysicalDeviceDataGraphNeuralAcceleratorStatisticsFeaturesARM), FeatureTables::kVkPhysicalDeviceDataGraphNeuralAcceleratorStatisticsFeaturesARM},
#endif
#if defined(VK_ARM_data_graph_optical_flow)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DATA_GRAPH_OPTICAL_FLOW_FEATURES_ARM, "VkPhysicalDeviceDataGraphOpticalFlowFeaturesARM", "VK_ARM_data_graph_optical_flow", "", sizeof(VkPhysicalDeviceDataGraphOpticalFlowFeaturesARM), FeatureTables::kVkPhysicalDeviceDataGraphOpticalFlowFeaturesARM},
#endif
#if defined(VK_NV_dedicated_allocation_image_aliasing)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEDICATED_ALLOCATION_IMAGE_ALIASING_FEATURES_NV, "VkPhysicalDeviceDedicatedAllocationImageAliasingFeaturesNV", "VK_NV_dedicated_allocation_image_aliasing", "", sizeof(VkPhysicalDeviceDedicatedAllocationImageAliasingFeaturesNV), FeatureTables::kVkPhysicalDeviceDedicatedAllocationImageAliasingFeaturesNV},
#endif
#if defined(VK_EXT_depth_bias_control)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_BIAS_CONTROL_FEATURES_EXT, "VkPhysicalDeviceDepthBiasControlFeaturesEXT", "VK_EXT_depth_bias_control", "", sizeof(VkPhysicalDeviceDepthBiasControlFeaturesEXT), FeatureTables::kVkPhysicalDeviceDepthBiasControlFeaturesEXT},
#endif
#if defined(VK_EXT_depth_clamp_control)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLAMP_CONTROL_FEATURES_EXT, "VkPhysicalDeviceDepthClampControlFeaturesEXT", "VK_EXT_depth_clamp_control", "", sizeof(VkPhysicalDeviceDepthClampControlFeaturesEXT), FeatureTables::kVkPhysicalDeviceDepthClampControlFeaturesEXT},
#endif
#if defined(VK_KHR_depth_clamp_zero_one)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLAMP_ZERO_ONE_FEATURES_KHR, "VkPhysicalDeviceDepthClampZeroOneFeaturesKHR", "VK_KHR_depth_clamp_zero_one", "", sizeof(VkPhysicalDeviceDepthClampZeroOneFeaturesKHR), FeatureTables::kVkPhysicalDeviceDepthClampZeroOneFeaturesKHR},
#endif
#if defined(VK_EXT_depth_clip_control)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLIP_CONTROL_FEATURES_EXT, "VkPhysicalDeviceDepthClipControlFeaturesEXT", "VK_EXT_depth_clip_control", "", sizeof(VkPhysicalDeviceDepthClipControlFeaturesEXT), FeatureTables::kVkPhysicalDeviceDepthClipControlFeaturesEXT},
#endif
#if defined(VK_EXT_depth_clip_enable)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLIP_ENABLE_FEATURES_EXT, "VkPhysicalDeviceDepthClipEnableFeaturesEXT", "VK_EXT_depth_clip_enable", "", sizeof(VkPhysicalDeviceDepthClipEnableFeaturesEXT), FeatureTables::kVkPhysicalDeviceDepthClipEnableFeaturesEXT},
#endif
#if defined(VK_EXT_descriptor_buffer)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_BUFFER_FEATURES_EXT, "VkPhysicalDeviceDescriptorBufferFeaturesEXT", "VK_EXT_descriptor_buffer", "", sizeof(VkPhysicalDeviceDescriptorBufferFeaturesEXT), FeatureTables::kVkPhysicalDeviceDescriptorBufferFeaturesEXT},
#endif
#if defined(VK_ARM_tensors)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_BUFFER_TENSOR_FEATURES_ARM, "VkPhysicalDeviceDescriptorBufferTensorFeaturesARM", "VK_ARM_tensors", "", sizeof(VkPhysicalDeviceDescriptorBufferTensorFeaturesARM), FeatureTables::kVkPhysicalDeviceDescriptorBufferTensorFeaturesARM},
#endif
#if defined(VK_EXT_descriptor_heap)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_HEAP_FEATURES_EXT, "VkPhysicalDeviceDescriptorHeapFeaturesEXT", "VK_EXT_descriptor_heap", "", sizeof(VkPhysicalDeviceDescriptorHeapFeaturesEXT), FeatureTables::kVkPhysicalDeviceDescriptorHeapFeaturesEXT},
#endif
#if defined(VK_VERSION_1_2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES, "VkPhysicalDeviceDescriptorIndexingFeatures", "", "1.2", sizeof(VkPhysicalDeviceDescriptorIndexingFeatures), FeatureTables::kVkPhysicalDeviceDescriptorIndexingFeatures},
#endif
#if defined(VK_NV_descriptor_pool_overallocation)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_POOL_OVERALLOCATION_FEATURES_NV, "VkPhysicalDeviceDescriptorPoolOverallocationFeaturesNV", "VK_NV_descriptor_pool_overallocation", "", sizeof(VkPhysicalDeviceDescriptorPoolOverallocationFeaturesNV), FeatureTables::kVkPhysicalDeviceDescriptorPoolOverallocationFeaturesNV},
#endif
#if defined(VK_VALVE_descriptor_set_host_mapping)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_SET_HOST_MAPPING_FEATURES_VALVE, "VkPhysicalDeviceDescriptorSetHostMappingFeaturesVALVE", "VK_VALVE_descriptor_set_host_mapping", "", sizeof(VkPhysicalDeviceDescriptorSetHostMappingFeaturesVALVE), FeatureTables::kVkPhysicalDeviceDescriptorSetHostMappingFeaturesVALVE},
#endif
#if defined(VK_KHR_device_address_commands)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_ADDRESS_COMMANDS_FEATURES_KHR, "VkPhysicalDeviceDeviceAddressCommandsFeaturesKHR", "VK_KHR_device_address_commands", "", sizeof(VkPhysicalDeviceDeviceAddressCommandsFeaturesKHR), FeatureTables::kVkPhysicalDeviceDeviceAddressCommandsFeaturesKHR},
#endif
#if defined(VK_NV_device_generated_commands_compute)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_GENERATED_COMMANDS_COMPUTE_FEATURES_NV, "VkPhysicalDeviceDeviceGeneratedCommandsComputeFeaturesNV", "VK_NV_device_generated_commands_compute", "", sizeof(VkPhysicalDeviceDeviceGeneratedCommandsComputeFeaturesNV), FeatureTables::kVkPhysicalDeviceDeviceGeneratedCommandsComputeFeaturesNV},
#endif
#if defined(VK_EXT_device_generated_commands)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_GENERATED_COMMANDS_FEATURES_EXT, "VkPhysicalDeviceDeviceGeneratedCommandsFeaturesEXT", "VK_EXT_device_generated_commands", "", sizeof(VkPhysicalDeviceDeviceGeneratedCommandsFeaturesEXT), FeatureTables::kVkPhysicalDeviceDeviceGeneratedCommandsFeaturesEXT},
#endif
#if defined(VK_NV_device_generated_commands)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_GENERATED_COMMANDS_FEATURES_NV, "VkPhysicalDeviceDeviceGeneratedCommandsFeaturesNV", "VK_NV_device_generated_commands", "", sizeof(VkPhysicalDeviceDeviceGeneratedCommandsFeaturesNV), FeatureTables::kVkPhysicalDeviceDeviceGeneratedCommandsFeaturesNV},
#endif
#if defined(VK_EXT_device_memory_report)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_MEMORY_REPORT_FEATURES_EXT, "VkPhysicalDeviceDeviceMemoryReportFeaturesEXT", "VK_EXT_device_memory_report", "", sizeof(VkPhysicalDeviceDeviceMemoryReportFeaturesEXT), FeatureTables::kVkPhysicalDeviceDeviceMemoryReportFeaturesEXT},
#endif
#if defined(VK_NV_device_diagnostics_config)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DIAGNOSTICS_CONFIG_FEATURES_NV, "VkPhysicalDeviceDiagnosticsConfigFeaturesNV", "VK_NV_device_diagnostics_config", "", sizeof(VkPhysicalDeviceDiagnosticsConfigFeaturesNV), FeatureTables::kVkPhysicalDeviceDiagnosticsConfigFeaturesNV},
#endif
#if defined(VK_VERSION_1_3)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES, "VkPhysicalDeviceDynamicRenderingFeatures", "", "1.3", sizeof(VkPhysicalDeviceDynamicRenderingFeatures), FeatureTables::kVkPhysicalDeviceDynamicRenderingFeatures},
#endif
#if defined(VK_VERSION_1_4)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_LOCAL_READ_FEATURES, "VkPhysicalDeviceDynamicRenderingLocalReadFeatures", "", "1.4", sizeof(VkPhysicalDeviceDynamicRenderingLocalReadFeatures), FeatureTables::kVkPhysicalDeviceDynamicRenderingLocalReadFeatures},
#endif
#if defined(VK_EXT_dynamic_rendering_unused_attachments)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_UNUSED_ATTACHMENTS_FEATURES_EXT, "VkPhysicalDeviceDynamicRenderingUnusedAttachmentsFeaturesEXT", "VK_EXT_dynamic_rendering_unused_attachments", "", sizeof(VkPhysicalDeviceDynamicRenderingUnusedAttachmentsFeaturesEXT), FeatureTables::kVkPhysicalDeviceDynamicRenderingUnusedAttachmentsFeaturesEXT},
#endif
#if defined(VK_QCOM_elapsed_timer_query)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ELAPSED_TIMER_QUERY_FEATURES_QCOM, "VkPhysicalDeviceElapsedTimerQueryFeaturesQCOM", "VK_QCOM_elapsed_timer_query", "", sizeof(VkPhysicalDeviceElapsedTimerQueryFeaturesQCOM), FeatureTables::kVkPhysicalDeviceElapsedTimerQueryFeaturesQCOM},
#endif
#if defined(VK_NV_scissor_exclusive)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXCLUSIVE_SCISSOR_FEATURES_NV, "VkPhysicalDeviceExclusiveScissorFeaturesNV", "VK_NV_scissor_exclusive", "", sizeof(VkPhysicalDeviceExclusiveScissorFeaturesNV), FeatureTables::kVkPhysicalDeviceExclusiveScissorFeaturesNV},
#endif
#if defined(VK_EXT_extended_dynamic_state2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_2_FEATURES_EXT, "VkPhysicalDeviceExtendedDynamicState2FeaturesEXT", "VK_EXT_extended_dynamic_state2", "", sizeof(VkPhysicalDeviceExtendedDynamicState2FeaturesEXT), FeatureTables::kVkPhysicalDeviceExtendedDynamicState2FeaturesEXT},
#endif
#if defined(VK_EXT_extended_dynamic_state3)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_FEATURES_EXT, "VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", "VK_EXT_extended_dynamic_state3", "", sizeof(VkPhysicalDeviceExtendedDynamicState3FeaturesEXT), FeatureTables::kVkPhysicalDeviceExtendedDynamicState3FeaturesEXT},
#endif
#if defined(VK_EXT_extended_dynamic_state)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT, "VkPhysicalDeviceExtendedDynamicStateFeaturesEXT", "VK_EXT_extended_dynamic_state", "", sizeof(VkPhysicalDeviceExtendedDynamicStateFeaturesEXT), FeatureTables::kVkPhysicalDeviceExtendedDynamicStateFeaturesEXT},
#endif
#if defined(VK_KHR_extended_flags)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_FLAGS_FEATURES_KHR, "VkPhysicalDeviceExtendedFlagsFeaturesKHR", "VK_KHR_extended_flags", "", sizeof(VkPhysicalDeviceExtendedFlagsFeaturesKHR), FeatureTables::kVkPhysicalDeviceExtendedFlagsFeaturesKHR},
#endif
#if defined(VK_NV_extended_sparse_address_space)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_SPARSE_ADDRESS_SPACE_FEATURES_NV, "VkPhysicalDeviceExtendedSparseAddressSpaceFeaturesNV", "VK_NV_extended_sparse_address_space", "", sizeof(VkPhysicalDeviceExtendedSparseAddressSpaceFeaturesNV), FeatureTables::kVkPhysicalDeviceExtendedSparseAddressSpaceFeaturesNV},
#endif
#if defined(VK_NV_external_memory_rdma)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_MEMORY_RDMA_FEATURES_NV, "VkPhysicalDeviceExternalMemoryRDMAFeaturesNV", "VK_NV_external_memory_rdma", "", sizeof(VkPhysicalDeviceExternalMemoryRDMAFeaturesNV), FeatureTables::kVkPhysicalDeviceExternalMemoryRDMAFeaturesNV},
#endif
#if defined(VK_EXT_device_fault)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FAULT_FEATURES_EXT, "VkPhysicalDeviceFaultFeaturesEXT", "VK_EXT_device_fault", "", sizeof(VkPhysicalDeviceFaultFeaturesEXT), FeatureTables::kVkPhysicalDeviceFaultFeaturesEXT},
#endif
#if defined(VK_KHR_device_fault)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FAULT_FEATURES_KHR, "VkPhysicalDeviceFaultFeaturesKHR", "VK_KHR_device_fault", "", sizeof(VkPhysicalDeviceFaultFeaturesKHR), FeatureTables::kVkPhysicalDeviceFaultFeaturesKHR},
#endif
#if defined(VK_ARM_format_pack)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FORMAT_PACK_FEATURES_ARM, "VkPhysicalDeviceFormatPackFeaturesARM", "VK_ARM_format_pack", "", sizeof(VkPhysicalDeviceFormatPackFeaturesARM), FeatureTables::kVkPhysicalDeviceFormatPackFeaturesARM},
#endif
#if defined(VK_EXT_fragment_density_map2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_2_FEATURES_EXT, "VkPhysicalDeviceFragmentDensityMap2FeaturesEXT", "VK_EXT_fragment_density_map2", "", sizeof(VkPhysicalDeviceFragmentDensityMap2FeaturesEXT), FeatureTables::kVkPhysicalDeviceFragmentDensityMap2FeaturesEXT},
#endif
#if defined(VK_EXT_fragment_density_map)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_FEATURES_EXT, "VkPhysicalDeviceFragmentDensityMapFeaturesEXT", "VK_EXT_fragment_density_map", "", sizeof(VkPhysicalDeviceFragmentDensityMapFeaturesEXT), FeatureTables::kVkPhysicalDeviceFragmentDensityMapFeaturesEXT},
#endif
#if defined(VK_VALVE_fragment_density_map_layered)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_LAYERED_FEATURES_VALVE, "VkPhysicalDeviceFragmentDensityMapLayeredFeaturesVALVE", "VK_VALVE_fragment_density_map_layered", "", sizeof(VkPhysicalDeviceFragmentDensityMapLayeredFeaturesVALVE), FeatureTables::kVkPhysicalDeviceFragmentDensityMapLayeredFeaturesVALVE},
#endif
#if defined(VK_EXT_fragment_density_map_offset)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_OFFSET_FEATURES_EXT, "VkPhysicalDeviceFragmentDensityMapOffsetFeaturesEXT", "VK_EXT_fragment_density_map_offset", "", sizeof(VkPhysicalDeviceFragmentDensityMapOffsetFeaturesEXT), FeatureTables::kVkPhysicalDeviceFragmentDensityMapOffsetFeaturesEXT},
#endif
#if defined(VK_KHR_fragment_shader_barycentric)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADER_BARYCENTRIC_FEATURES_KHR, "VkPhysicalDeviceFragmentShaderBarycentricFeaturesKHR", "VK_KHR_fragment_shader_barycentric", "", sizeof(VkPhysicalDeviceFragmentShaderBarycentricFeaturesKHR), FeatureTables::kVkPhysicalDeviceFragmentShaderBarycentricFeaturesKHR},
#endif
#if defined(VK_EXT_fragment_shader_interlock)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADER_INTERLOCK_FEATURES_EXT, "VkPhysicalDeviceFragmentShaderInterlockFeaturesEXT", "VK_EXT_fragment_shader_interlock", "", sizeof(VkPhysicalDeviceFragmentShaderInterlockFeaturesEXT), FeatureTables::kVkPhysicalDeviceFragmentShaderInterlockFeaturesEXT},
#endif
#if defined(VK_NV_fragment_shading_rate_enums)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_ENUMS_FEATURES_NV, "VkPhysicalDeviceFragmentShadingRateEnumsFeaturesNV", "VK_NV_fragment_shading_rate_enums", "", sizeof(VkPhysicalDeviceFragmentShadingRateEnumsFeaturesNV), FeatureTables::kVkPhysicalDeviceFragmentShadingRateEnumsFeaturesNV},
#endif
#if defined(VK_KHR_fragment_shading_rate)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_FEATURES_KHR, "VkPhysicalDeviceFragmentShadingRateFeaturesKHR", "VK_KHR_fragment_shading_rate", "", sizeof(VkPhysicalDeviceFragmentShadingRateFeaturesKHR), FeatureTables::kVkPhysicalDeviceFragmentShadingRateFeaturesKHR},
#endif
#if defined(VK_EXT_frame_boundary)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAME_BOUNDARY_FEATURES_EXT, "VkPhysicalDeviceFrameBoundaryFeaturesEXT", "VK_EXT_frame_boundary", "", sizeof(VkPhysicalDeviceFrameBoundaryFeaturesEXT), FeatureTables::kVkPhysicalDeviceFrameBoundaryFeaturesEXT},
#endif
#if defined(VK_VERSION_1_4)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GLOBAL_PRIORITY_QUERY_FEATURES, "VkPhysicalDeviceGlobalPriorityQueryFeatures", "", "1.4", sizeof(VkPhysicalDeviceGlobalPriorityQueryFeatures), FeatureTables::kVkPhysicalDeviceGlobalPriorityQueryFeatures},
#endif
#if defined(VK_AMD_gpa_interface)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GPA_FEATURES_AMD, "VkPhysicalDeviceGpaFeaturesAMD", "VK_AMD_gpa_interface", "", sizeof(VkPhysicalDeviceGpaFeaturesAMD), FeatureTables::kVkPhysicalDeviceGpaFeaturesAMD},
#endif
#if defined(VK_EXT_graphics_pipeline_library)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GRAPHICS_PIPELINE_LIBRARY_FEATURES_EXT, "VkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT", "VK_EXT_graphics_pipeline_library", "", sizeof(VkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT), FeatureTables::kVkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT},
#endif
#if defined(VK_HUAWEI_hdr_vivid)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_HDR_VIVID_FEATURES_HUAWEI, "VkPhysicalDeviceHdrVividFeaturesHUAWEI", "VK_HUAWEI_hdr_vivid", "", sizeof(VkPhysicalDeviceHdrVividFeaturesHUAWEI), FeatureTables::kVkPhysicalDeviceHdrVividFeaturesHUAWEI},
#endif
#if defined(VK_VERSION_1_4)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_HOST_IMAGE_COPY_FEATURES, "VkPhysicalDeviceHostImageCopyFeatures", "", "1.4", sizeof(VkPhysicalDeviceHostImageCopyFeatures), FeatureTables::kVkPhysicalDeviceHostImageCopyFeatures},
#endif
#if defined(VK_VERSION_1_2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_HOST_QUERY_RESET_FEATURES, "VkPhysicalDeviceHostQueryResetFeatures", "", "1.2", sizeof(VkPhysicalDeviceHostQueryResetFeatures), FeatureTables::kVkPhysicalDeviceHostQueryResetFeatures},
#endif
#if defined(VK_EXT_image_2d_view_of_3d)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_2D_VIEW_OF_3D_FEATURES_EXT, "VkPhysicalDeviceImage2DViewOf3DFeaturesEXT", "VK_EXT_image_2d_view_of_3d", "", sizeof(VkPhysicalDeviceImage2DViewOf3DFeaturesEXT), FeatureTables::kVkPhysicalDeviceImage2DViewOf3DFeaturesEXT},
#endif
#if defined(VK_MESA_image_alignment_control)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_ALIGNMENT_CONTROL_FEATURES_MESA, "VkPhysicalDeviceImageAlignmentControlFeaturesMESA", "VK_MESA_image_alignment_control", "", sizeof(VkPhysicalDeviceImageAlignmentControlFeaturesMESA), FeatureTables::kVkPhysicalDeviceImageAlignmentControlFeaturesMESA},
#endif
#if defined(VK_EXT_image_compression_control)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_COMPRESSION_CONTROL_FEATURES_EXT, "VkPhysicalDeviceImageCompressionControlFeaturesEXT", "VK_EXT_image_compression_control", "", sizeof(VkPhysicalDeviceImageCompressionControlFeaturesEXT), FeatureTables::kVkPhysicalDeviceImageCompressionControlFeaturesEXT},
#endif
#if defined(VK_EXT_image_compression_control_swapchain)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_COMPRESSION_CONTROL_SWAPCHAIN_FEATURES_EXT, "VkPhysicalDeviceImageCompressionControlSwapchainFeaturesEXT", "VK_EXT_image_compression_control_swapchain", "", sizeof(VkPhysicalDeviceImageCompressionControlSwapchainFeaturesEXT), FeatureTables::kVkPhysicalDeviceImageCompressionControlSwapchainFeaturesEXT},
#endif
#if defined(VK_QCOM_image_processing2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_PROCESSING_2_FEATURES_QCOM, "VkPhysicalDeviceImageProcessing2FeaturesQCOM", "VK_QCOM_image_processing2", "", sizeof(VkPhysicalDeviceImageProcessing2FeaturesQCOM), FeatureTables::kVkPhysicalDeviceImageProcessing2FeaturesQCOM},
#endif
#if defined(VK_QCOM_image_processing3)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_PROCESSING_3_FEATURES_QCOM, "VkPhysicalDeviceImageProcessing3FeaturesQCOM", "VK_QCOM_image_processing3", "", sizeof(VkPhysicalDeviceImageProcessing3FeaturesQCOM), FeatureTables::kVkPhysicalDeviceImageProcessing3FeaturesQCOM},
#endif
#if defined(VK_QCOM_image_processing)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_PROCESSING_FEATURES_QCOM, "VkPhysicalDeviceImageProcessingFeaturesQCOM", "VK_QCOM_image_processing", "", sizeof(VkPhysicalDeviceImageProcessingFeaturesQCOM), FeatureTables::kVkPhysicalDeviceImageProcessingFeaturesQCOM},
#endif
#if defined(VK_VERSION_1_3)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_ROBUSTNESS_FEATURES, "VkPhysicalDeviceImageRobustnessFeatures", "", "1.3", sizeof(VkPhysicalDeviceImageRobustnessFeatures), FeatureTables::kVkPhysicalDeviceImageRobustnessFeatures},
#endif
#if defined(VK_EXT_image_sliced_view_of_3d)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_SLICED_VIEW_OF_3D_FEATURES_EXT, "VkPhysicalDeviceImageSlicedViewOf3DFeaturesEXT", "VK_EXT_image_sliced_view_of_3d", "", sizeof(VkPhysicalDeviceImageSlicedViewOf3DFeaturesEXT), FeatureTables::kVkPhysicalDeviceImageSlicedViewOf3DFeaturesEXT},
#endif
#if defined(VK_EXT_image_view_min_lod)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_VIEW_MIN_LOD_FEATURES_EXT, "VkPhysicalDeviceImageViewMinLodFeaturesEXT", "VK_EXT_image_view_min_lod", "", sizeof(VkPhysicalDeviceImageViewMinLodFeaturesEXT), FeatureTables::kVkPhysicalDeviceImageViewMinLodFeaturesEXT},
#endif
#if defined(VK_VERSION_1_2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGELESS_FRAMEBUFFER_FEATURES, "VkPhysicalDeviceImagelessFramebufferFeatures", "", "1.2", sizeof(VkPhysicalDeviceImagelessFramebufferFeatures), FeatureTables::kVkPhysicalDeviceImagelessFramebufferFeatures},
#endif
#if defined(VK_VERSION_1_4)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INDEX_TYPE_UINT8_FEATURES, "VkPhysicalDeviceIndexTypeUint8Features", "", "1.4", sizeof(VkPhysicalDeviceIndexTypeUint8Features), FeatureTables::kVkPhysicalDeviceIndexTypeUint8Features},
#endif
#if defined(VK_NV_inherited_viewport_scissor)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INHERITED_VIEWPORT_SCISSOR_FEATURES_NV, "VkPhysicalDeviceInheritedViewportScissorFeaturesNV", "VK_NV_inherited_viewport_scissor", "", sizeof(VkPhysicalDeviceInheritedViewportScissorFeaturesNV), FeatureTables::kVkPhysicalDeviceInheritedViewportScissorFeaturesNV},
#endif
#if defined(VK_VERSION_1_3)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INLINE_UNIFORM_BLOCK_FEATURES, "VkPhysicalDeviceInlineUniformBlockFeatures", "", "1.3", sizeof(VkPhysicalDeviceInlineUniformBlockFeatures), FeatureTables::kVkPhysicalDeviceInlineUniformBlockFeatures},
#endif
#if defined(VK_KHR_internally_synchronized_queues)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INTERNALLY_SYNCHRONIZED_QUEUES_FEATURES_KHR, "VkPhysicalDeviceInternallySynchronizedQueuesFeaturesKHR", "VK_KHR_internally_synchronized_queues", "", sizeof(VkPhysicalDeviceInternallySynchronizedQueuesFeaturesKHR), FeatureTables::kVkPhysicalDeviceInternallySynchronizedQueuesFeaturesKHR},
#endif
#if defined(VK_HUAWEI_invocation_mask)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INVOCATION_MASK_FEATURES_HUAWEI, "VkPhysicalDeviceInvocationMaskFeaturesHUAWEI", "VK_HUAWEI_invocation_mask", "", sizeof(VkPhysicalDeviceInvocationMaskFeaturesHUAWEI), FeatureTables::kVkPhysicalDeviceInvocationMaskFeaturesHUAWEI},
#endif
#if defined(VK_EXT_legacy_dithering)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LEGACY_DITHERING_FEATURES_EXT, "VkPhysicalDeviceLegacyDitheringFeaturesEXT", "VK_EXT_legacy_dithering", "", sizeof(VkPhysicalDeviceLegacyDitheringFeaturesEXT), FeatureTables::kVkPhysicalDeviceLegacyDitheringFeaturesEXT},
#endif
#if defined(VK_EXT_legacy_vertex_attributes)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LEGACY_VERTEX_ATTRIBUTES_FEATURES_EXT, "VkPhysicalDeviceLegacyVertexAttributesFeaturesEXT", "VK_EXT_legacy_vertex_attributes", "", sizeof(VkPhysicalDeviceLegacyVertexAttributesFeaturesEXT), FeatureTables::kVkPhysicalDeviceLegacyVertexAttributesFeaturesEXT},
#endif
#if defined(VK_VERSION_1_4)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LINE_RASTERIZATION_FEATURES, "VkPhysicalDeviceLineRasterizationFeatures", "", "1.4", sizeof(VkPhysicalDeviceLineRasterizationFeatures), FeatureTables::kVkPhysicalDeviceLineRasterizationFeatures},
#endif
#if defined(VK_NV_linear_color_attachment)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LINEAR_COLOR_ATTACHMENT_FEATURES_NV, "VkPhysicalDeviceLinearColorAttachmentFeaturesNV", "VK_NV_linear_color_attachment", "", sizeof(VkPhysicalDeviceLinearColorAttachmentFeaturesNV), FeatureTables::kVkPhysicalDeviceLinearColorAttachmentFeaturesNV},
#endif
#if defined(VK_KHR_maintenance10)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_10_FEATURES_KHR, "VkPhysicalDeviceMaintenance10FeaturesKHR", "VK_KHR_maintenance10", "", sizeof(VkPhysicalDeviceMaintenance10FeaturesKHR), FeatureTables::kVkPhysicalDeviceMaintenance10FeaturesKHR},
#endif
#if defined(VK_KHR_maintenance11)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_11_FEATURES_KHR, "VkPhysicalDeviceMaintenance11FeaturesKHR", "VK_KHR_maintenance11", "", sizeof(VkPhysicalDeviceMaintenance11FeaturesKHR), FeatureTables::kVkPhysicalDeviceMaintenance11FeaturesKHR},
#endif
#if defined(VK_VERSION_1_3)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_4_FEATURES, "VkPhysicalDeviceMaintenance4Features", "", "1.3", sizeof(VkPhysicalDeviceMaintenance4Features), FeatureTables::kVkPhysicalDeviceMaintenance4Features},
#endif
#if defined(VK_VERSION_1_4)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_5_FEATURES, "VkPhysicalDeviceMaintenance5Features", "", "1.4", sizeof(VkPhysicalDeviceMaintenance5Features), FeatureTables::kVkPhysicalDeviceMaintenance5Features},
#endif
#if defined(VK_VERSION_1_4)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_6_FEATURES, "VkPhysicalDeviceMaintenance6Features", "", "1.4", sizeof(VkPhysicalDeviceMaintenance6Features), FeatureTables::kVkPhysicalDeviceMaintenance6Features},
#endif
#if defined(VK_KHR_maintenance7)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_7_FEATURES_KHR, "VkPhysicalDeviceMaintenance7FeaturesKHR", "VK_KHR_maintenance7", "", sizeof(VkPhysicalDeviceMaintenance7FeaturesKHR), FeatureTables::kVkPhysicalDeviceMaintenance7FeaturesKHR},
#endif
#if defined(VK_KHR_maintenance8)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_8_FEATURES_KHR, "VkPhysicalDeviceMaintenance8FeaturesKHR", "VK_KHR_maintenance8", "", sizeof(VkPhysicalDeviceMaintenance8FeaturesKHR), FeatureTables::kVkPhysicalDeviceMaintenance8FeaturesKHR},
#endif
#if defined(VK_KHR_maintenance9)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_9_FEATURES_KHR, "VkPhysicalDeviceMaintenance9FeaturesKHR", "VK_KHR_maintenance9", "", sizeof(VkPhysicalDeviceMaintenance9FeaturesKHR), FeatureTables::kVkPhysicalDeviceMaintenance9FeaturesKHR},
#endif
#if defined(VK_EXT_map_memory_placed)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAP_MEMORY_PLACED_FEATURES_EXT, "VkPhysicalDeviceMapMemoryPlacedFeaturesEXT", "VK_EXT_map_memory_placed", "", sizeof(VkPhysicalDeviceMapMemoryPlacedFeaturesEXT), FeatureTables::kVkPhysicalDeviceMapMemoryPlacedFeaturesEXT},
#endif
#if defined(VK_EXT_memory_decompression)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_DECOMPRESSION_FEATURES_EXT, "VkPhysicalDeviceMemoryDecompressionFeaturesEXT", "VK_EXT_memory_decompression", "", sizeof(VkPhysicalDeviceMemoryDecompressionFeaturesEXT), FeatureTables::kVkPhysicalDeviceMemoryDecompressionFeaturesEXT},
#endif
#if defined(VK_EXT_memory_priority)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PRIORITY_FEATURES_EXT, "VkPhysicalDeviceMemoryPriorityFeaturesEXT", "VK_EXT_memory_priority", "", sizeof(VkPhysicalDeviceMemoryPriorityFeaturesEXT), FeatureTables::kVkPhysicalDeviceMemoryPriorityFeaturesEXT},
#endif
#if defined(VK_EXT_mesh_shader)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT, "VkPhysicalDeviceMeshShaderFeaturesEXT", "VK_EXT_mesh_shader", "", sizeof(VkPhysicalDeviceMeshShaderFeaturesEXT), FeatureTables::kVkPhysicalDeviceMeshShaderFeaturesEXT},
#endif
#if defined(VK_NV_mesh_shader)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_NV, "VkPhysicalDeviceMeshShaderFeaturesNV", "VK_NV_mesh_shader", "", sizeof(VkPhysicalDeviceMeshShaderFeaturesNV), FeatureTables::kVkPhysicalDeviceMeshShaderFeaturesNV},
#endif
#if defined(VK_EXT_multi_draw)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTI_DRAW_FEATURES_EXT, "VkPhysicalDeviceMultiDrawFeaturesEXT", "VK_EXT_multi_draw", "", sizeof(VkPhysicalDeviceMultiDrawFeaturesEXT), FeatureTables::kVkPhysicalDeviceMultiDrawFeaturesEXT},
#endif
#if defined(VK_EXT_multisampled_render_to_single_sampled)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTISAMPLED_RENDER_TO_SINGLE_SAMPLED_FEATURES_EXT, "VkPhysicalDeviceMultisampledRenderToSingleSampledFeaturesEXT", "VK_EXT_multisampled_render_to_single_sampled", "", sizeof(VkPhysicalDeviceMultisampledRenderToSingleSampledFeaturesEXT), FeatureTables::kVkPhysicalDeviceMultisampledRenderToSingleSampledFeaturesEXT},
#endif
#if defined(VK_EXT_multisampled_render_to_swapchain)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTISAMPLED_RENDER_TO_SWAPCHAIN_FEATURES_EXT, "VkPhysicalDeviceMultisampledRenderToSwapchainFeaturesEXT", "VK_EXT_multisampled_render_to_swapchain", "", sizeof(VkPhysicalDeviceMultisampledRenderToSwapchainFeaturesEXT), FeatureTables::kVkPhysicalDeviceMultisampledRenderToSwapchainFeaturesEXT},
#endif
#if defined(VK_VERSION_1_1)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTIVIEW_FEATURES, "VkPhysicalDeviceMultiviewFeatures", "", "1.1", sizeof(VkPhysicalDeviceMultiviewFeatures), FeatureTables::kVkPhysicalDeviceMultiviewFeatures},
#endif
#if defined(VK_QCOM_multiview_per_view_render_areas)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTIVIEW_PER_VIEW_RENDER_AREAS_FEATURES_QCOM, "VkPhysicalDeviceMultiviewPerViewRenderAreasFeaturesQCOM", "VK_QCOM_multiview_per_view_render_areas", "", sizeof(VkPhysicalDeviceMultiviewPerViewRenderAreasFeaturesQCOM), FeatureTables::kVkPhysicalDeviceMultiviewPerViewRenderAreasFeaturesQCOM},
#endif
#if defined(VK_QCOM_multiview_per_view_viewports)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTIVIEW_PER_VIEW_VIEWPORTS_FEATURES_QCOM, "VkPhysicalDeviceMultiviewPerViewViewportsFeaturesQCOM", "VK_QCOM_multiview_per_view_viewports", "", sizeof(VkPhysicalDeviceMultiviewPerViewViewportsFeaturesQCOM), FeatureTables::kVkPhysicalDeviceMultiviewPerViewViewportsFeaturesQCOM},
#endif
#if defined(VK_EXT_mutable_descriptor_type)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MUTABLE_DESCRIPTOR_TYPE_FEATURES_EXT, "VkPhysicalDeviceMutableDescriptorTypeFeaturesEXT", "VK_EXT_mutable_descriptor_type", "", sizeof(VkPhysicalDeviceMutableDescriptorTypeFeaturesEXT), FeatureTables::kVkPhysicalDeviceMutableDescriptorTypeFeaturesEXT},
#endif
#if defined(VK_EXT_nested_command_buffer)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_NESTED_COMMAND_BUFFER_FEATURES_EXT, "VkPhysicalDeviceNestedCommandBufferFeaturesEXT", "VK_EXT_nested_command_buffer", "", sizeof(VkPhysicalDeviceNestedCommandBufferFeaturesEXT), FeatureTables::kVkPhysicalDeviceNestedCommandBufferFeaturesEXT},
#endif
#if defined(VK_EXT_non_seamless_cube_map)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_NON_SEAMLESS_CUBE_MAP_FEATURES_EXT, "VkPhysicalDeviceNonSeamlessCubeMapFeaturesEXT", "VK_EXT_non_seamless_cube_map", "", sizeof(VkPhysicalDeviceNonSeamlessCubeMapFeaturesEXT), FeatureTables::kVkPhysicalDeviceNonSeamlessCubeMapFeaturesEXT},
#endif
#if defined(VK_EXT_opacity_micromap)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_OPACITY_MICROMAP_FEATURES_EXT, "VkPhysicalDeviceOpacityMicromapFeaturesEXT", "VK_EXT_opacity_micromap", "", sizeof(VkPhysicalDeviceOpacityMicromapFeaturesEXT), FeatureTables::kVkPhysicalDeviceOpacityMicromapFeaturesEXT},
#endif
#if defined(VK_KHR_opacity_micromap)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_OPACITY_MICROMAP_FEATURES_KHR, "VkPhysicalDeviceOpacityMicromapFeaturesKHR", "VK_KHR_opacity_micromap", "", sizeof(VkPhysicalDeviceOpacityMicromapFeaturesKHR), FeatureTables::kVkPhysicalDeviceOpacityMicromapFeaturesKHR},
#endif
#if defined(VK_NV_optical_flow)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_OPTICAL_FLOW_FEATURES_NV, "VkPhysicalDeviceOpticalFlowFeaturesNV", "VK_NV_optical_flow", "", sizeof(VkPhysicalDeviceOpticalFlowFeaturesNV), FeatureTables::kVkPhysicalDeviceOpticalFlowFeaturesNV},
#endif
#if defined(VK_EXT_pageable_device_local_memory)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PAGEABLE_DEVICE_LOCAL_MEMORY_FEATURES_EXT, "VkPhysicalDevicePageableDeviceLocalMemoryFeaturesEXT", "VK_EXT_pageable_device_local_memory", "", sizeof(VkPhysicalDevicePageableDeviceLocalMemoryFeaturesEXT), FeatureTables::kVkPhysicalDevicePageableDeviceLocalMemoryFeaturesEXT},
#endif
#if defined(VK_NV_partitioned_acceleration_structure)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PARTITIONED_ACCELERATION_STRUCTURE_FEATURES_NV, "VkPhysicalDevicePartitionedAccelerationStructureFeaturesNV", "VK_NV_partitioned_acceleration_structure", "", sizeof(VkPhysicalDevicePartitionedAccelerationStructureFeaturesNV), FeatureTables::kVkPhysicalDevicePartitionedAccelerationStructureFeaturesNV},
#endif
#if defined(VK_NV_per_stage_descriptor_set)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PER_STAGE_DESCRIPTOR_SET_FEATURES_NV, "VkPhysicalDevicePerStageDescriptorSetFeaturesNV", "VK_NV_per_stage_descriptor_set", "", sizeof(VkPhysicalDevicePerStageDescriptorSetFeaturesNV), FeatureTables::kVkPhysicalDevicePerStageDescriptorSetFeaturesNV},
#endif
#if defined(VK_ARM_performance_counters_by_region)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PERFORMANCE_COUNTERS_BY_REGION_FEATURES_ARM, "VkPhysicalDevicePerformanceCountersByRegionFeaturesARM", "VK_ARM_performance_counters_by_region", "", sizeof(VkPhysicalDevicePerformanceCountersByRegionFeaturesARM), FeatureTables::kVkPhysicalDevicePerformanceCountersByRegionFeaturesARM},
#endif
#if defined(VK_KHR_performance_query)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PERFORMANCE_QUERY_FEATURES_KHR, "VkPhysicalDevicePerformanceQueryFeaturesKHR", "VK_KHR_performance_query", "", sizeof(VkPhysicalDevicePerformanceQueryFeaturesKHR), FeatureTables::kVkPhysicalDevicePerformanceQueryFeaturesKHR},
#endif
#if defined(VK_KHR_pipeline_binary)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_BINARY_FEATURES_KHR, "VkPhysicalDevicePipelineBinaryFeaturesKHR", "VK_KHR_pipeline_binary", "", sizeof(VkPhysicalDevicePipelineBinaryFeaturesKHR), FeatureTables::kVkPhysicalDevicePipelineBinaryFeaturesKHR},
#endif
#if defined(VK_SEC_pipeline_cache_incremental_mode)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_CACHE_INCREMENTAL_MODE_FEATURES_SEC, "VkPhysicalDevicePipelineCacheIncrementalModeFeaturesSEC", "VK_SEC_pipeline_cache_incremental_mode", "", sizeof(VkPhysicalDevicePipelineCacheIncrementalModeFeaturesSEC), FeatureTables::kVkPhysicalDevicePipelineCacheIncrementalModeFeaturesSEC},
#endif
#if defined(VK_VERSION_1_3)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_CREATION_CACHE_CONTROL_FEATURES, "VkPhysicalDevicePipelineCreationCacheControlFeatures", "", "1.3", sizeof(VkPhysicalDevicePipelineCreationCacheControlFeatures), FeatureTables::kVkPhysicalDevicePipelineCreationCacheControlFeatures},
#endif
#if defined(VK_KHR_pipeline_executable_properties)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_EXECUTABLE_PROPERTIES_FEATURES_KHR, "VkPhysicalDevicePipelineExecutablePropertiesFeaturesKHR", "VK_KHR_pipeline_executable_properties", "", sizeof(VkPhysicalDevicePipelineExecutablePropertiesFeaturesKHR), FeatureTables::kVkPhysicalDevicePipelineExecutablePropertiesFeaturesKHR},
#endif
#if defined(VK_EXT_pipeline_library_group_handles)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_LIBRARY_GROUP_HANDLES_FEATURES_EXT, "VkPhysicalDevicePipelineLibraryGroupHandlesFeaturesEXT", "VK_EXT_pipeline_library_group_handles", "", sizeof(VkPhysicalDevicePipelineLibraryGroupHandlesFeaturesEXT), FeatureTables::kVkPhysicalDevicePipelineLibraryGroupHandlesFeaturesEXT},
#endif
#if defined(VK_ARM_pipeline_opacity_micromap)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_OPACITY_MICROMAP_FEATURES_ARM, "VkPhysicalDevicePipelineOpacityMicromapFeaturesARM", "VK_ARM_pipeline_opacity_micromap", "", sizeof(VkPhysicalDevicePipelineOpacityMicromapFeaturesARM), FeatureTables::kVkPhysicalDevicePipelineOpacityMicromapFeaturesARM},
#endif
#if defined(VK_EXT_pipeline_properties)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_PROPERTIES_FEATURES_EXT, "VkPhysicalDevicePipelinePropertiesFeaturesEXT", "VK_EXT_pipeline_properties", "", sizeof(VkPhysicalDevicePipelinePropertiesFeaturesEXT), FeatureTables::kVkPhysicalDevicePipelinePropertiesFeaturesEXT},
#endif
#if defined(VK_VERSION_1_4)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_PROTECTED_ACCESS_FEATURES, "VkPhysicalDevicePipelineProtectedAccessFeatures", "", "1.4", sizeof(VkPhysicalDevicePipelineProtectedAccessFeatures), FeatureTables::kVkPhysicalDevicePipelineProtectedAccessFeatures},
#endif
#if defined(VK_VERSION_1_4)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_ROBUSTNESS_FEATURES, "VkPhysicalDevicePipelineRobustnessFeatures", "", "1.4", sizeof(VkPhysicalDevicePipelineRobustnessFeatures), FeatureTables::kVkPhysicalDevicePipelineRobustnessFeatures},
#endif
#if defined(VK_NV_present_barrier)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_BARRIER_FEATURES_NV, "VkPhysicalDevicePresentBarrierFeaturesNV", "VK_NV_present_barrier", "", sizeof(VkPhysicalDevicePresentBarrierFeaturesNV), FeatureTables::kVkPhysicalDevicePresentBarrierFeaturesNV},
#endif
#if defined(VK_KHR_present_id2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_2_FEATURES_KHR, "VkPhysicalDevicePresentId2FeaturesKHR", "VK_KHR_present_id2", "", sizeof(VkPhysicalDevicePresentId2FeaturesKHR), FeatureTables::kVkPhysicalDevicePresentId2FeaturesKHR},
#endif
#if defined(VK_KHR_present_id)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_FEATURES_KHR, "VkPhysicalDevicePresentIdFeaturesKHR", "VK_KHR_present_id", "", sizeof(VkPhysicalDevicePresentIdFeaturesKHR), FeatureTables::kVkPhysicalDevicePresentIdFeaturesKHR},
#endif
#if defined(VK_NV_present_metering)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_METERING_FEATURES_NV, "VkPhysicalDevicePresentMeteringFeaturesNV", "VK_NV_present_metering", "", sizeof(VkPhysicalDevicePresentMeteringFeaturesNV), FeatureTables::kVkPhysicalDevicePresentMeteringFeaturesNV},
#endif
#if defined(VK_KHR_present_mode_fifo_latest_ready)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_MODE_FIFO_LATEST_READY_FEATURES_KHR, "VkPhysicalDevicePresentModeFifoLatestReadyFeaturesKHR", "VK_KHR_present_mode_fifo_latest_ready", "", sizeof(VkPhysicalDevicePresentModeFifoLatestReadyFeaturesKHR), FeatureTables::kVkPhysicalDevicePresentModeFifoLatestReadyFeaturesKHR},
#endif
#if defined(VK_EXT_present_timing)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_TIMING_FEATURES_EXT, "VkPhysicalDevicePresentTimingFeaturesEXT", "VK_EXT_present_timing", "", sizeof(VkPhysicalDevicePresentTimingFeaturesEXT), FeatureTables::kVkPhysicalDevicePresentTimingFeaturesEXT},
#endif
#if defined(VK_KHR_present_wait2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_WAIT_2_FEATURES_KHR, "VkPhysicalDevicePresentWait2FeaturesKHR", "VK_KHR_present_wait2", "", sizeof(VkPhysicalDevicePresentWait2FeaturesKHR), FeatureTables::kVkPhysicalDevicePresentWait2FeaturesKHR},
#endif
#if defined(VK_KHR_present_wait)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_WAIT_FEATURES_KHR, "VkPhysicalDevicePresentWaitFeaturesKHR", "VK_KHR_present_wait", "", sizeof(VkPhysicalDevicePresentWaitFeaturesKHR), FeatureTables::kVkPhysicalDevicePresentWaitFeaturesKHR},
#endif
#if defined(VK_EXT_primitive_restart_index)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIMITIVE_RESTART_INDEX_FEATURES_EXT, "VkPhysicalDevicePrimitiveRestartIndexFeaturesEXT", "VK_EXT_primitive_restart_index", "", sizeof(VkPhysicalDevicePrimitiveRestartIndexFeaturesEXT), FeatureTables::kVkPhysicalDevicePrimitiveRestartIndexFeaturesEXT},
#endif
#if defined(VK_EXT_primitive_topology_list_restart)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIMITIVE_TOPOLOGY_LIST_RESTART_FEATURES_EXT, "VkPhysicalDevicePrimitiveTopologyListRestartFeaturesEXT", "VK_EXT_primitive_topology_list_restart", "", sizeof(VkPhysicalDevicePrimitiveTopologyListRestartFeaturesEXT), FeatureTables::kVkPhysicalDevicePrimitiveTopologyListRestartFeaturesEXT},
#endif
#if defined(VK_EXT_primitives_generated_query)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIMITIVES_GENERATED_QUERY_FEATURES_EXT, "VkPhysicalDevicePrimitivesGeneratedQueryFeaturesEXT", "VK_EXT_primitives_generated_query", "", sizeof(VkPhysicalDevicePrimitivesGeneratedQueryFeaturesEXT), FeatureTables::kVkPhysicalDevicePrimitivesGeneratedQueryFeaturesEXT},
#endif
#if defined(VK_VERSION_1_3)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIVATE_DATA_FEATURES, "VkPhysicalDevicePrivateDataFeatures", "", "1.3", sizeof(VkPhysicalDevicePrivateDataFeatures), FeatureTables::kVkPhysicalDevicePrivateDataFeatures},
#endif
#if defined(VK_VERSION_1_1)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROTECTED_MEMORY_FEATURES, "VkPhysicalDeviceProtectedMemoryFeatures", "", "1.1", sizeof(VkPhysicalDeviceProtectedMemoryFeatures), FeatureTables::kVkPhysicalDeviceProtectedMemoryFeatures},
#endif
#if defined(VK_EXT_provoking_vertex)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROVOKING_VERTEX_FEATURES_EXT, "VkPhysicalDeviceProvokingVertexFeaturesEXT", "VK_EXT_provoking_vertex", "", sizeof(VkPhysicalDeviceProvokingVertexFeaturesEXT), FeatureTables::kVkPhysicalDeviceProvokingVertexFeaturesEXT},
#endif
#if defined(VK_NV_push_constant_bank)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PUSH_CONSTANT_BANK_FEATURES_NV, "VkPhysicalDevicePushConstantBankFeaturesNV", "VK_NV_push_constant_bank", "", sizeof(VkPhysicalDevicePushConstantBankFeaturesNV), FeatureTables::kVkPhysicalDevicePushConstantBankFeaturesNV},
#endif
#if defined(VK_QCOM_queue_perf_hint)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_QUEUE_PERF_HINT_FEATURES_QCOM, "VkPhysicalDeviceQueuePerfHintFeaturesQCOM", "VK_QCOM_queue_perf_hint", "", sizeof(VkPhysicalDeviceQueuePerfHintFeaturesQCOM), FeatureTables::kVkPhysicalDeviceQueuePerfHintFeaturesQCOM},
#endif
#if defined(VK_EXT_rgba10x6_formats)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RGBA10X6_FORMATS_FEATURES_EXT, "VkPhysicalDeviceRGBA10X6FormatsFeaturesEXT", "VK_EXT_rgba10x6_formats", "", sizeof(VkPhysicalDeviceRGBA10X6FormatsFeaturesEXT), FeatureTables::kVkPhysicalDeviceRGBA10X6FormatsFeaturesEXT},
#endif
#if defined(VK_EXT_rasterization_order_attachment_access)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RASTERIZATION_ORDER_ATTACHMENT_ACCESS_FEATURES_EXT, "VkPhysicalDeviceRasterizationOrderAttachmentAccessFeaturesEXT", "VK_EXT_rasterization_order_attachment_access", "", sizeof(VkPhysicalDeviceRasterizationOrderAttachmentAccessFeaturesEXT), FeatureTables::kVkPhysicalDeviceRasterizationOrderAttachmentAccessFeaturesEXT},
#endif
#if defined(VK_NV_raw_access_chains)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAW_ACCESS_CHAINS_FEATURES_NV, "VkPhysicalDeviceRawAccessChainsFeaturesNV", "VK_NV_raw_access_chains", "", sizeof(VkPhysicalDeviceRawAccessChainsFeaturesNV), FeatureTables::kVkPhysicalDeviceRawAccessChainsFeaturesNV},
#endif
#if defined(VK_KHR_ray_query)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR, "VkPhysicalDeviceRayQueryFeaturesKHR", "VK_KHR_ray_query", "", sizeof(VkPhysicalDeviceRayQueryFeaturesKHR), FeatureTables::kVkPhysicalDeviceRayQueryFeaturesKHR},
#endif
#if defined(VK_EXT_ray_tracing_invocation_reorder)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_INVOCATION_REORDER_FEATURES_EXT, "VkPhysicalDeviceRayTracingInvocationReorderFeaturesEXT", "VK_EXT_ray_tracing_invocation_reorder", "", sizeof(VkPhysicalDeviceRayTracingInvocationReorderFeaturesEXT), FeatureTables::kVkPhysicalDeviceRayTracingInvocationReorderFeaturesEXT},
#endif
#if defined(VK_NV_ray_tracing_invocation_reorder)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_INVOCATION_REORDER_FEATURES_NV, "VkPhysicalDeviceRayTracingInvocationReorderFeaturesNV", "VK_NV_ray_tracing_invocation_reorder", "", sizeof(VkPhysicalDeviceRayTracingInvocationReorderFeaturesNV), FeatureTables::kVkPhysicalDeviceRayTracingInvocationReorderFeaturesNV},
#endif
#if defined(VK_NV_ray_tracing_linear_swept_spheres)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_LINEAR_SWEPT_SPHERES_FEATURES_NV, "VkPhysicalDeviceRayTracingLinearSweptSpheresFeaturesNV", "VK_NV_ray_tracing_linear_swept_spheres", "", sizeof(VkPhysicalDeviceRayTracingLinearSweptSpheresFeaturesNV), FeatureTables::kVkPhysicalDeviceRayTracingLinearSweptSpheresFeaturesNV},
#endif
#if defined(VK_KHR_ray_tracing_maintenance1)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_MAINTENANCE_1_FEATURES_KHR, "VkPhysicalDeviceRayTracingMaintenance1FeaturesKHR", "VK_KHR_ray_tracing_maintenance1", "", sizeof(VkPhysicalDeviceRayTracingMaintenance1FeaturesKHR), FeatureTables::kVkPhysicalDeviceRayTracingMaintenance1FeaturesKHR},
#endif
#if defined(VK_NV_ray_tracing_motion_blur)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_MOTION_BLUR_FEATURES_NV, "VkPhysicalDeviceRayTracingMotionBlurFeaturesNV", "VK_NV_ray_tracing_motion_blur", "", sizeof(VkPhysicalDeviceRayTracingMotionBlurFeaturesNV), FeatureTables::kVkPhysicalDeviceRayTracingMotionBlurFeaturesNV},
#endif
#if defined(VK_KHR_ray_tracing_pipeline)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR, "VkPhysicalDeviceRayTracingPipelineFeaturesKHR", "VK_KHR_ray_tracing_pipeline", "", sizeof(VkPhysicalDeviceRayTracingPipelineFeaturesKHR), FeatureTables::kVkPhysicalDeviceRayTracingPipelineFeaturesKHR},
#endif
#if defined(VK_KHR_ray_tracing_position_fetch)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_POSITION_FETCH_FEATURES_KHR, "VkPhysicalDeviceRayTracingPositionFetchFeaturesKHR", "VK_KHR_ray_tracing_position_fetch", "", sizeof(VkPhysicalDeviceRayTracingPositionFetchFeaturesKHR), FeatureTables::kVkPhysicalDeviceRayTracingPositionFetchFeaturesKHR},
#endif
#if defined(VK_NV_ray_tracing_validation)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_VALIDATION_FEATURES_NV, "VkPhysicalDeviceRayTracingValidationFeaturesNV", "VK_NV_ray_tracing_validation", "", sizeof(VkPhysicalDeviceRayTracingValidationFeaturesNV), FeatureTables::kVkPhysicalDeviceRayTracingValidationFeaturesNV},
#endif
#if defined(VK_IMG_relaxed_line_rasterization)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RELAXED_LINE_RASTERIZATION_FEATURES_IMG, "VkPhysicalDeviceRelaxedLineRasterizationFeaturesIMG", "VK_IMG_relaxed_line_rasterization", "", sizeof(VkPhysicalDeviceRelaxedLineRasterizationFeaturesIMG), FeatureTables::kVkPhysicalDeviceRelaxedLineRasterizationFeaturesIMG},
#endif
#if defined(VK_ARM_render_pass_striped)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RENDER_PASS_STRIPED_FEATURES_ARM, "VkPhysicalDeviceRenderPassStripedFeaturesARM", "VK_ARM_render_pass_striped", "", sizeof(VkPhysicalDeviceRenderPassStripedFeaturesARM), FeatureTables::kVkPhysicalDeviceRenderPassStripedFeaturesARM},
#endif
#if defined(VK_NV_representative_fragment_test)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_REPRESENTATIVE_FRAGMENT_TEST_FEATURES_NV, "VkPhysicalDeviceRepresentativeFragmentTestFeaturesNV", "VK_NV_representative_fragment_test", "", sizeof(VkPhysicalDeviceRepresentativeFragmentTestFeaturesNV), FeatureTables::kVkPhysicalDeviceRepresentativeFragmentTestFeaturesNV},
#endif
#if defined(VK_KHR_robustness2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_KHR, "VkPhysicalDeviceRobustness2FeaturesKHR", "VK_KHR_robustness2", "", sizeof(VkPhysicalDeviceRobustness2FeaturesKHR), FeatureTables::kVkPhysicalDeviceRobustness2FeaturesKHR},
#endif
#if defined(VK_VERSION_1_1)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SAMPLER_YCBCR_CONVERSION_FEATURES, "VkPhysicalDeviceSamplerYcbcrConversionFeatures", "", "1.1", sizeof(VkPhysicalDeviceSamplerYcbcrConversionFeatures), FeatureTables::kVkPhysicalDeviceSamplerYcbcrConversionFeatures},
#endif
#if defined(VK_VERSION_1_2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SCALAR_BLOCK_LAYOUT_FEATURES, "VkPhysicalDeviceScalarBlockLayoutFeatures", "", "1.2", sizeof(VkPhysicalDeviceScalarBlockLayoutFeatures), FeatureTables::kVkPhysicalDeviceScalarBlockLayoutFeatures},
#endif
#if defined(VK_ARM_scheduling_controls)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SCHEDULING_CONTROLS_FEATURES_ARM, "VkPhysicalDeviceSchedulingControlsFeaturesARM", "VK_ARM_scheduling_controls", "", sizeof(VkPhysicalDeviceSchedulingControlsFeaturesARM), FeatureTables::kVkPhysicalDeviceSchedulingControlsFeaturesARM},
#endif
#if defined(VK_VERSION_1_2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SEPARATE_DEPTH_STENCIL_LAYOUTS_FEATURES, "VkPhysicalDeviceSeparateDepthStencilLayoutsFeatures", "", "1.2", sizeof(VkPhysicalDeviceSeparateDepthStencilLayoutsFeatures), FeatureTables::kVkPhysicalDeviceSeparateDepthStencilLayoutsFeatures},
#endif
#if defined(VK_EXT_shader_64bit_indexing)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_64_BIT_INDEXING_FEATURES_EXT, "VkPhysicalDeviceShader64BitIndexingFeaturesEXT", "VK_EXT_shader_64bit_indexing", "", sizeof(VkPhysicalDeviceShader64BitIndexingFeaturesEXT), FeatureTables::kVkPhysicalDeviceShader64BitIndexingFeaturesEXT},
#endif
#if defined(VK_KHR_shader_abort)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ABORT_FEATURES_KHR, "VkPhysicalDeviceShaderAbortFeaturesKHR", "VK_KHR_shader_abort", "", sizeof(VkPhysicalDeviceShaderAbortFeaturesKHR), FeatureTables::kVkPhysicalDeviceShaderAbortFeaturesKHR},
#endif
#if defined(VK_NV_shader_atomic_float16_vector)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_FLOAT16_VECTOR_FEATURES_NV, "VkPhysicalDeviceShaderAtomicFloat16VectorFeaturesNV", "VK_NV_shader_atomic_float16_vector", "", sizeof(VkPhysicalDeviceShaderAtomicFloat16VectorFeaturesNV), FeatureTables::kVkPhysicalDeviceShaderAtomicFloat16VectorFeaturesNV},
#endif
#if defined(VK_EXT_shader_atomic_float2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_FLOAT_2_FEATURES_EXT, "VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT", "VK_EXT_shader_atomic_float2", "", sizeof(VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT), FeatureTables::kVkPhysicalDeviceShaderAtomicFloat2FeaturesEXT},
#endif
#if defined(VK_EXT_shader_atomic_float)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_FLOAT_FEATURES_EXT, "VkPhysicalDeviceShaderAtomicFloatFeaturesEXT", "VK_EXT_shader_atomic_float", "", sizeof(VkPhysicalDeviceShaderAtomicFloatFeaturesEXT), FeatureTables::kVkPhysicalDeviceShaderAtomicFloatFeaturesEXT},
#endif
#if defined(VK_VERSION_1_2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_INT64_FEATURES, "VkPhysicalDeviceShaderAtomicInt64Features", "", "1.2", sizeof(VkPhysicalDeviceShaderAtomicInt64Features), FeatureTables::kVkPhysicalDeviceShaderAtomicInt64Features},
#endif
#if defined(VK_KHR_shader_bfloat16)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_BFLOAT16_FEATURES_KHR, "VkPhysicalDeviceShaderBfloat16FeaturesKHR", "VK_KHR_shader_bfloat16", "", sizeof(VkPhysicalDeviceShaderBfloat16FeaturesKHR), FeatureTables::kVkPhysicalDeviceShaderBfloat16FeaturesKHR},
#endif
#if defined(VK_KHR_shader_clock)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_CLOCK_FEATURES_KHR, "VkPhysicalDeviceShaderClockFeaturesKHR", "VK_KHR_shader_clock", "", sizeof(VkPhysicalDeviceShaderClockFeaturesKHR), FeatureTables::kVkPhysicalDeviceShaderClockFeaturesKHR},
#endif
#if defined(VK_KHR_shader_constant_data)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_CONSTANT_DATA_FEATURES_KHR, "VkPhysicalDeviceShaderConstantDataFeaturesKHR", "VK_KHR_shader_constant_data", "", sizeof(VkPhysicalDeviceShaderConstantDataFeaturesKHR), FeatureTables::kVkPhysicalDeviceShaderConstantDataFeaturesKHR},
#endif
#if defined(VK_ARM_shader_core_builtins)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_CORE_BUILTINS_FEATURES_ARM, "VkPhysicalDeviceShaderCoreBuiltinsFeaturesARM", "VK_ARM_shader_core_builtins", "", sizeof(VkPhysicalDeviceShaderCoreBuiltinsFeaturesARM), FeatureTables::kVkPhysicalDeviceShaderCoreBuiltinsFeaturesARM},
#endif
#if defined(VK_VERSION_1_3)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_DEMOTE_TO_HELPER_INVOCATION_FEATURES, "VkPhysicalDeviceShaderDemoteToHelperInvocationFeatures", "", "1.3", sizeof(VkPhysicalDeviceShaderDemoteToHelperInvocationFeatures), FeatureTables::kVkPhysicalDeviceShaderDemoteToHelperInvocationFeatures},
#endif
#if defined(VK_VERSION_1_1)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_DRAW_PARAMETERS_FEATURES, "VkPhysicalDeviceShaderDrawParametersFeatures", "", "1.1", sizeof(VkPhysicalDeviceShaderDrawParametersFeatures), FeatureTables::kVkPhysicalDeviceShaderDrawParametersFeatures},
#endif
#if defined(VK_AMD_shader_early_and_late_fragment_tests)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_EARLY_AND_LATE_FRAGMENT_TESTS_FEATURES_AMD, "VkPhysicalDeviceShaderEarlyAndLateFragmentTestsFeaturesAMD", "VK_AMD_shader_early_and_late_fragment_tests", "", sizeof(VkPhysicalDeviceShaderEarlyAndLateFragmentTestsFeaturesAMD), FeatureTables::kVkPhysicalDeviceShaderEarlyAndLateFragmentTestsFeaturesAMD},
#endif
#if defined(VK_VERSION_1_4)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_EXPECT_ASSUME_FEATURES, "VkPhysicalDeviceShaderExpectAssumeFeatures", "", "1.4", sizeof(VkPhysicalDeviceShaderExpectAssumeFeatures), FeatureTables::kVkPhysicalDeviceShaderExpectAssumeFeatures},
#endif
#if defined(VK_VERSION_1_2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT16_INT8_FEATURES, "VkPhysicalDeviceShaderFloat16Int8Features", "", "1.2", sizeof(VkPhysicalDeviceShaderFloat16Int8Features), FeatureTables::kVkPhysicalDeviceShaderFloat16Int8Features},
#endif
#if defined(VK_EXT_shader_float8)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT8_FEATURES_EXT, "VkPhysicalDeviceShaderFloat8FeaturesEXT", "VK_EXT_shader_float8", "", sizeof(VkPhysicalDeviceShaderFloat8FeaturesEXT), FeatureTables::kVkPhysicalDeviceShaderFloat8FeaturesEXT},
#endif
#if defined(VK_VERSION_1_4)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT_CONTROLS_2_FEATURES, "VkPhysicalDeviceShaderFloatControls2Features", "", "1.4", sizeof(VkPhysicalDeviceShaderFloatControls2Features), FeatureTables::kVkPhysicalDeviceShaderFloatControls2Features},
#endif
#if defined(VK_KHR_shader_fma)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FMA_FEATURES_KHR, "VkPhysicalDeviceShaderFmaFeaturesKHR", "VK_KHR_shader_fma", "", sizeof(VkPhysicalDeviceShaderFmaFeaturesKHR), FeatureTables::kVkPhysicalDeviceShaderFmaFeaturesKHR},
#endif
#if defined(VK_EXT_shader_image_atomic_int64)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_IMAGE_ATOMIC_INT64_FEATURES_EXT, "VkPhysicalDeviceShaderImageAtomicInt64FeaturesEXT", "VK_EXT_shader_image_atomic_int64", "", sizeof(VkPhysicalDeviceShaderImageAtomicInt64FeaturesEXT), FeatureTables::kVkPhysicalDeviceShaderImageAtomicInt64FeaturesEXT},
#endif
#if defined(VK_NV_shader_image_footprint)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_IMAGE_FOOTPRINT_FEATURES_NV, "VkPhysicalDeviceShaderImageFootprintFeaturesNV", "VK_NV_shader_image_footprint", "", sizeof(VkPhysicalDeviceShaderImageFootprintFeaturesNV), FeatureTables::kVkPhysicalDeviceShaderImageFootprintFeaturesNV},
#endif
#if defined(VK_ARM_shader_instrumentation)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_INSTRUMENTATION_FEATURES_ARM, "VkPhysicalDeviceShaderInstrumentationFeaturesARM", "VK_ARM_shader_instrumentation", "", sizeof(VkPhysicalDeviceShaderInstrumentationFeaturesARM), FeatureTables::kVkPhysicalDeviceShaderInstrumentationFeaturesARM},
#endif
#if defined(VK_VERSION_1_3)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_INTEGER_DOT_PRODUCT_FEATURES, "VkPhysicalDeviceShaderIntegerDotProductFeatures", "", "1.3", sizeof(VkPhysicalDeviceShaderIntegerDotProductFeatures), FeatureTables::kVkPhysicalDeviceShaderIntegerDotProductFeatures},
#endif
#if defined(VK_INTEL_shader_integer_functions2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_INTEGER_FUNCTIONS_2_FEATURES_INTEL, "VkPhysicalDeviceShaderIntegerFunctions2FeaturesINTEL", "VK_INTEL_shader_integer_functions2", "", sizeof(VkPhysicalDeviceShaderIntegerFunctions2FeaturesINTEL), FeatureTables::kVkPhysicalDeviceShaderIntegerFunctions2FeaturesINTEL},
#endif
#if defined(VK_EXT_shader_long_vector)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_LONG_VECTOR_FEATURES_EXT, "VkPhysicalDeviceShaderLongVectorFeaturesEXT", "VK_EXT_shader_long_vector", "", sizeof(VkPhysicalDeviceShaderLongVectorFeaturesEXT), FeatureTables::kVkPhysicalDeviceShaderLongVectorFeaturesEXT},
#endif
#if defined(VK_KHR_shader_maximal_reconvergence)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_MAXIMAL_RECONVERGENCE_FEATURES_KHR, "VkPhysicalDeviceShaderMaximalReconvergenceFeaturesKHR", "VK_KHR_shader_maximal_reconvergence", "", sizeof(VkPhysicalDeviceShaderMaximalReconvergenceFeaturesKHR), FeatureTables::kVkPhysicalDeviceShaderMaximalReconvergenceFeaturesKHR},
#endif
#if defined(VK_VALVE_shader_mixed_float_dot_product)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_MIXED_FLOAT_DOT_PRODUCT_FEATURES_VALVE, "VkPhysicalDeviceShaderMixedFloatDotProductFeaturesVALVE", "VK_VALVE_shader_mixed_float_dot_product", "", sizeof(VkPhysicalDeviceShaderMixedFloatDotProductFeaturesVALVE), FeatureTables::kVkPhysicalDeviceShaderMixedFloatDotProductFeaturesVALVE},
#endif
#if defined(VK_EXT_shader_module_identifier)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_MODULE_IDENTIFIER_FEATURES_EXT, "VkPhysicalDeviceShaderModuleIdentifierFeaturesEXT", "VK_EXT_shader_module_identifier", "", sizeof(VkPhysicalDeviceShaderModuleIdentifierFeaturesEXT), FeatureTables::kVkPhysicalDeviceShaderModuleIdentifierFeaturesEXT},
#endif
#if defined(VK_QCOM_shader_multiple_wait_queues)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_MULTIPLE_WAIT_QUEUES_FEATURES_QCOM, "VkPhysicalDeviceShaderMultipleWaitQueuesFeaturesQCOM", "VK_QCOM_shader_multiple_wait_queues", "", sizeof(VkPhysicalDeviceShaderMultipleWaitQueuesFeaturesQCOM), FeatureTables::kVkPhysicalDeviceShaderMultipleWaitQueuesFeaturesQCOM},
#endif
#if defined(VK_EXT_shader_ocp_microscaling_types)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OCP_MICROSCALING_TYPES_FEATURES_EXT, "VkPhysicalDeviceShaderOCPMicroscalingTypesFeaturesEXT", "VK_EXT_shader_ocp_microscaling_types", "", sizeof(VkPhysicalDeviceShaderOCPMicroscalingTypesFeaturesEXT), FeatureTables::kVkPhysicalDeviceShaderOCPMicroscalingTypesFeaturesEXT},
#endif
#if defined(VK_EXT_shader_object)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT, "VkPhysicalDeviceShaderObjectFeaturesEXT", "VK_EXT_shader_object", "", sizeof(VkPhysicalDeviceShaderObjectFeaturesEXT), FeatureTables::kVkPhysicalDeviceShaderObjectFeaturesEXT},
#endif
#if defined(VK_KHR_shader_quad_control)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_QUAD_CONTROL_FEATURES_KHR, "VkPhysicalDeviceShaderQuadControlFeaturesKHR", "VK_KHR_shader_quad_control", "", sizeof(VkPhysicalDeviceShaderQuadControlFeaturesKHR), FeatureTables::kVkPhysicalDeviceShaderQuadControlFeaturesKHR},
#endif
#if defined(VK_KHR_shader_relaxed_extended_instruction)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_RELAXED_EXTENDED_INSTRUCTION_FEATURES_KHR, "VkPhysicalDeviceShaderRelaxedExtendedInstructionFeaturesKHR", "VK_KHR_shader_relaxed_extended_instruction", "", sizeof(VkPhysicalDeviceShaderRelaxedExtendedInstructionFeaturesKHR), FeatureTables::kVkPhysicalDeviceShaderRelaxedExtendedInstructionFeaturesKHR},
#endif
#if defined(VK_EXT_shader_replicated_composites)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_REPLICATED_COMPOSITES_FEATURES_EXT, "VkPhysicalDeviceShaderReplicatedCompositesFeaturesEXT", "VK_EXT_shader_replicated_composites", "", sizeof(VkPhysicalDeviceShaderReplicatedCompositesFeaturesEXT), FeatureTables::kVkPhysicalDeviceShaderReplicatedCompositesFeaturesEXT},
#endif
#if defined(VK_NV_shader_sm_builtins)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SM_BUILTINS_FEATURES_NV, "VkPhysicalDeviceShaderSMBuiltinsFeaturesNV", "VK_NV_shader_sm_builtins", "", sizeof(VkPhysicalDeviceShaderSMBuiltinsFeaturesNV), FeatureTables::kVkPhysicalDeviceShaderSMBuiltinsFeaturesNV},
#endif
#if defined(VK_EXT_shader_split_barrier)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SPLIT_BARRIER_FEATURES_EXT, "VkPhysicalDeviceShaderSplitBarrierFeaturesEXT", "VK_EXT_shader_split_barrier", "", sizeof(VkPhysicalDeviceShaderSplitBarrierFeaturesEXT), FeatureTables::kVkPhysicalDeviceShaderSplitBarrierFeaturesEXT},
#endif
#if defined(VK_VERSION_1_2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SUBGROUP_EXTENDED_TYPES_FEATURES, "VkPhysicalDeviceShaderSubgroupExtendedTypesFeatures", "", "1.2", sizeof(VkPhysicalDeviceShaderSubgroupExtendedTypesFeatures), FeatureTables::kVkPhysicalDeviceShaderSubgroupExtendedTypesFeatures},
#endif
#if defined(VK_EXT_shader_subgroup_partitioned)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SUBGROUP_PARTITIONED_FEATURES_EXT, "VkPhysicalDeviceShaderSubgroupPartitionedFeaturesEXT", "VK_EXT_shader_subgroup_partitioned", "", sizeof(VkPhysicalDeviceShaderSubgroupPartitionedFeaturesEXT), FeatureTables::kVkPhysicalDeviceShaderSubgroupPartitionedFeaturesEXT},
#endif
#if defined(VK_VERSION_1_4)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SUBGROUP_ROTATE_FEATURES, "VkPhysicalDeviceShaderSubgroupRotateFeatures", "", "1.4", sizeof(VkPhysicalDeviceShaderSubgroupRotateFeatures), FeatureTables::kVkPhysicalDeviceShaderSubgroupRotateFeatures},
#endif
#if defined(VK_KHR_shader_subgroup_uniform_control_flow)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SUBGROUP_UNIFORM_CONTROL_FLOW_FEATURES_KHR, "VkPhysicalDeviceShaderSubgroupUniformControlFlowFeaturesKHR", "VK_KHR_shader_subgroup_uniform_control_flow", "", sizeof(VkPhysicalDeviceShaderSubgroupUniformControlFlowFeaturesKHR), FeatureTables::kVkPhysicalDeviceShaderSubgroupUniformControlFlowFeaturesKHR},
#endif
#if defined(VK_VERSION_1_3)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_TERMINATE_INVOCATION_FEATURES, "VkPhysicalDeviceShaderTerminateInvocationFeatures", "", "1.3", sizeof(VkPhysicalDeviceShaderTerminateInvocationFeatures), FeatureTables::kVkPhysicalDeviceShaderTerminateInvocationFeatures},
#endif
#if defined(VK_EXT_shader_tile_image)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_TILE_IMAGE_FEATURES_EXT, "VkPhysicalDeviceShaderTileImageFeaturesEXT", "VK_EXT_shader_tile_image", "", sizeof(VkPhysicalDeviceShaderTileImageFeaturesEXT), FeatureTables::kVkPhysicalDeviceShaderTileImageFeaturesEXT},
#endif
#if defined(VK_EXT_shader_uniform_buffer_unsized_array)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_UNIFORM_BUFFER_UNSIZED_ARRAY_FEATURES_EXT, "VkPhysicalDeviceShaderUniformBufferUnsizedArrayFeaturesEXT", "VK_EXT_shader_uniform_buffer_unsized_array", "", sizeof(VkPhysicalDeviceShaderUniformBufferUnsizedArrayFeaturesEXT), FeatureTables::kVkPhysicalDeviceShaderUniformBufferUnsizedArrayFeaturesEXT},
#endif
#if defined(VK_KHR_shader_untyped_pointers)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_UNTYPED_POINTERS_FEATURES_KHR, "VkPhysicalDeviceShaderUntypedPointersFeaturesKHR", "VK_KHR_shader_untyped_pointers", "", sizeof(VkPhysicalDeviceShaderUntypedPointersFeaturesKHR), FeatureTables::kVkPhysicalDeviceShaderUntypedPointersFeaturesKHR},
#endif
#if defined(VK_NV_shading_rate_image)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADING_RATE_IMAGE_FEATURES_NV, "VkPhysicalDeviceShadingRateImageFeaturesNV", "VK_NV_shading_rate_image", "", sizeof(VkPhysicalDeviceShadingRateImageFeaturesNV), FeatureTables::kVkPhysicalDeviceShadingRateImageFeaturesNV},
#endif
#if defined(VK_VERSION_1_3)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_SIZE_CONTROL_FEATURES, "VkPhysicalDeviceSubgroupSizeControlFeatures", "", "1.3", sizeof(VkPhysicalDeviceSubgroupSizeControlFeatures), FeatureTables::kVkPhysicalDeviceSubgroupSizeControlFeatures},
#endif
#if defined(VK_EXT_subpass_merge_feedback)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBPASS_MERGE_FEEDBACK_FEATURES_EXT, "VkPhysicalDeviceSubpassMergeFeedbackFeaturesEXT", "VK_EXT_subpass_merge_feedback", "", sizeof(VkPhysicalDeviceSubpassMergeFeedbackFeaturesEXT), FeatureTables::kVkPhysicalDeviceSubpassMergeFeedbackFeaturesEXT},
#endif
#if defined(VK_HUAWEI_subpass_shading)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBPASS_SHADING_FEATURES_HUAWEI, "VkPhysicalDeviceSubpassShadingFeaturesHUAWEI", "VK_HUAWEI_subpass_shading", "", sizeof(VkPhysicalDeviceSubpassShadingFeaturesHUAWEI), FeatureTables::kVkPhysicalDeviceSubpassShadingFeaturesHUAWEI},
#endif
#if defined(VK_KHR_swapchain_maintenance1)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_KHR, "VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR", "VK_KHR_swapchain_maintenance1", "", sizeof(VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR), FeatureTables::kVkPhysicalDeviceSwapchainMaintenance1FeaturesKHR},
#endif
#if defined(VK_VERSION_1_3)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES, "VkPhysicalDeviceSynchronization2Features", "", "1.3", sizeof(VkPhysicalDeviceSynchronization2Features), FeatureTables::kVkPhysicalDeviceSynchronization2Features},
#endif
#if defined(VK_ARM_tensors)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TENSOR_FEATURES_ARM, "VkPhysicalDeviceTensorFeaturesARM", "VK_ARM_tensors", "", sizeof(VkPhysicalDeviceTensorFeaturesARM), FeatureTables::kVkPhysicalDeviceTensorFeaturesARM},
#endif
#if defined(VK_EXT_texel_buffer_alignment)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TEXEL_BUFFER_ALIGNMENT_FEATURES_EXT, "VkPhysicalDeviceTexelBufferAlignmentFeaturesEXT", "VK_EXT_texel_buffer_alignment", "", sizeof(VkPhysicalDeviceTexelBufferAlignmentFeaturesEXT), FeatureTables::kVkPhysicalDeviceTexelBufferAlignmentFeaturesEXT},
#endif
#if defined(VK_EXT_texture_compression_astc_3d)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TEXTURE_COMPRESSION_ASTC_3D_FEATURES_EXT, "VkPhysicalDeviceTextureCompressionASTC3DFeaturesEXT", "VK_EXT_texture_compression_astc_3d", "", sizeof(VkPhysicalDeviceTextureCompressionASTC3DFeaturesEXT), FeatureTables::kVkPhysicalDeviceTextureCompressionASTC3DFeaturesEXT},
#endif
#if defined(VK_VERSION_1_3)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TEXTURE_COMPRESSION_ASTC_HDR_FEATURES, "VkPhysicalDeviceTextureCompressionASTCHDRFeatures", "", "1.3", sizeof(VkPhysicalDeviceTextureCompressionASTCHDRFeatures), FeatureTables::kVkPhysicalDeviceTextureCompressionASTCHDRFeatures},
#endif
#if defined(VK_SEC_throttle_hint)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_THROTTLE_HINT_FEATURES_SEC, "VkPhysicalDeviceThrottleHintFeaturesSEC", "VK_SEC_throttle_hint", "", sizeof(VkPhysicalDeviceThrottleHintFeaturesSEC), FeatureTables::kVkPhysicalDeviceThrottleHintFeaturesSEC},
#endif
#if defined(VK_QCOM_tile_memory_heap)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TILE_MEMORY_HEAP_FEATURES_QCOM, "VkPhysicalDeviceTileMemoryHeapFeaturesQCOM", "VK_QCOM_tile_memory_heap", "", sizeof(VkPhysicalDeviceTileMemoryHeapFeaturesQCOM), FeatureTables::kVkPhysicalDeviceTileMemoryHeapFeaturesQCOM},
#endif
#if defined(VK_QCOM_tile_properties)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TILE_PROPERTIES_FEATURES_QCOM, "VkPhysicalDeviceTilePropertiesFeaturesQCOM", "VK_QCOM_tile_properties", "", sizeof(VkPhysicalDeviceTilePropertiesFeaturesQCOM), FeatureTables::kVkPhysicalDeviceTilePropertiesFeaturesQCOM},
#endif
#if defined(VK_QCOM_tile_shading)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TILE_SHADING_FEATURES_QCOM, "VkPhysicalDeviceTileShadingFeaturesQCOM", "VK_QCOM_tile_shading", "", sizeof(VkPhysicalDeviceTileShadingFeaturesQCOM), FeatureTables::kVkPhysicalDeviceTileShadingFeaturesQCOM},
#endif
#if defined(VK_VERSION_1_2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TIMELINE_SEMAPHORE_FEATURES, "VkPhysicalDeviceTimelineSemaphoreFeatures", "", "1.2", sizeof(VkPhysicalDeviceTimelineSemaphoreFeatures), FeatureTables::kVkPhysicalDeviceTimelineSemaphoreFeatures},
#endif
#if defined(VK_EXT_transform_feedback)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_FEATURES_EXT, "VkPhysicalDeviceTransformFeedbackFeaturesEXT", "VK_EXT_transform_feedback", "", sizeof(VkPhysicalDeviceTransformFeedbackFeaturesEXT), FeatureTables::kVkPhysicalDeviceTransformFeedbackFeaturesEXT},
#endif
#if defined(VK_KHR_unified_image_layouts)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_UNIFIED_IMAGE_LAYOUTS_FEATURES_KHR, "VkPhysicalDeviceUnifiedImageLayoutsFeaturesKHR", "VK_KHR_unified_image_layouts", "", sizeof(VkPhysicalDeviceUnifiedImageLayoutsFeaturesKHR), FeatureTables::kVkPhysicalDeviceUnifiedImageLayoutsFeaturesKHR},
#endif
#if defined(VK_VERSION_1_2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_UNIFORM_BUFFER_STANDARD_LAYOUT_FEATURES, "VkPhysicalDeviceUniformBufferStandardLayoutFeatures", "", "1.2", sizeof(VkPhysicalDeviceUniformBufferStandardLayoutFeatures), FeatureTables::kVkPhysicalDeviceUniformBufferStandardLayoutFeatures},
#endif
#if defined(VK_VERSION_1_1)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VARIABLE_POINTERS_FEATURES, "VkPhysicalDeviceVariablePointersFeatures", "", "1.1", sizeof(VkPhysicalDeviceVariablePointersFeatures), FeatureTables::kVkPhysicalDeviceVariablePointersFeatures},
#endif
#if defined(VK_VERSION_1_4)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_ATTRIBUTE_DIVISOR_FEATURES, "VkPhysicalDeviceVertexAttributeDivisorFeatures", "", "1.4", sizeof(VkPhysicalDeviceVertexAttributeDivisorFeatures), FeatureTables::kVkPhysicalDeviceVertexAttributeDivisorFeatures},
#endif
#if defined(VK_EXT_vertex_attribute_robustness)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_ATTRIBUTE_ROBUSTNESS_FEATURES_EXT, "VkPhysicalDeviceVertexAttributeRobustnessFeaturesEXT", "VK_EXT_vertex_attribute_robustness", "", sizeof(VkPhysicalDeviceVertexAttributeRobustnessFeaturesEXT), FeatureTables::kVkPhysicalDeviceVertexAttributeRobustnessFeaturesEXT},
#endif
#if defined(VK_EXT_vertex_input_dynamic_state)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_INPUT_DYNAMIC_STATE_FEATURES_EXT, "VkPhysicalDeviceVertexInputDynamicStateFeaturesEXT", "VK_EXT_vertex_input_dynamic_state", "", sizeof(VkPhysicalDeviceVertexInputDynamicStateFeaturesEXT), FeatureTables::kVkPhysicalDeviceVertexInputDynamicStateFeaturesEXT},
#endif
#if defined(VK_KHR_video_decode_vp9)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_DECODE_VP9_FEATURES_KHR, "VkPhysicalDeviceVideoDecodeVP9FeaturesKHR", "VK_KHR_video_decode_vp9", "", sizeof(VkPhysicalDeviceVideoDecodeVP9FeaturesKHR), FeatureTables::kVkPhysicalDeviceVideoDecodeVP9FeaturesKHR},
#endif
#if defined(VK_KHR_video_encode_av1)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_AV1_FEATURES_KHR, "VkPhysicalDeviceVideoEncodeAV1FeaturesKHR", "VK_KHR_video_encode_av1", "", sizeof(VkPhysicalDeviceVideoEncodeAV1FeaturesKHR), FeatureTables::kVkPhysicalDeviceVideoEncodeAV1FeaturesKHR},
#endif
#if defined(VK_KHR_video_encode_feedback2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_FEEDBACK_2_FEATURES_KHR, "VkPhysicalDeviceVideoEncodeFeedback2FeaturesKHR", "VK_KHR_video_encode_feedback2", "", sizeof(VkPhysicalDeviceVideoEncodeFeedback2FeaturesKHR), FeatureTables::kVkPhysicalDeviceVideoEncodeFeedback2FeaturesKHR},
#endif
#if defined(VK_KHR_video_encode_intra_refresh)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_INTRA_REFRESH_FEATURES_KHR, "VkPhysicalDeviceVideoEncodeIntraRefreshFeaturesKHR", "VK_KHR_video_encode_intra_refresh", "", sizeof(VkPhysicalDeviceVideoEncodeIntraRefreshFeaturesKHR), FeatureTables::kVkPhysicalDeviceVideoEncodeIntraRefreshFeaturesKHR},
#endif
#if defined(VK_KHR_video_encode_quantization_map)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_QUANTIZATION_MAP_FEATURES_KHR, "VkPhysicalDeviceVideoEncodeQuantizationMapFeaturesKHR", "VK_KHR_video_encode_quantization_map", "", sizeof(VkPhysicalDeviceVideoEncodeQuantizationMapFeaturesKHR), FeatureTables::kVkPhysicalDeviceVideoEncodeQuantizationMapFeaturesKHR},
#endif
#if defined(VK_VALVE_video_encode_rgb_conversion)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_RGB_CONVERSION_FEATURES_VALVE, "VkPhysicalDeviceVideoEncodeRgbConversionFeaturesVALVE", "VK_VALVE_video_encode_rgb_conversion", "", sizeof(VkPhysicalDeviceVideoEncodeRgbConversionFeaturesVALVE), FeatureTables::kVkPhysicalDeviceVideoEncodeRgbConversionFeaturesVALVE},
#endif
#if defined(VK_KHR_video_maintenance1)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_MAINTENANCE_1_FEATURES_KHR, "VkPhysicalDeviceVideoMaintenance1FeaturesKHR", "VK_KHR_video_maintenance1", "", sizeof(VkPhysicalDeviceVideoMaintenance1FeaturesKHR), FeatureTables::kVkPhysicalDeviceVideoMaintenance1FeaturesKHR},
#endif
#if defined(VK_KHR_video_maintenance2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_MAINTENANCE_2_FEATURES_KHR, "VkPhysicalDeviceVideoMaintenance2FeaturesKHR", "VK_KHR_video_maintenance2", "", sizeof(VkPhysicalDeviceVideoMaintenance2FeaturesKHR), FeatureTables::kVkPhysicalDeviceVideoMaintenance2FeaturesKHR},
#endif
#if defined(VK_VERSION_1_2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES, "VkPhysicalDeviceVulkan11Features", "", "1.2", sizeof(VkPhysicalDeviceVulkan11Features), FeatureTables::kVkPhysicalDeviceVulkan11Features},
#endif
#if defined(VK_VERSION_1_2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, "VkPhysicalDeviceVulkan12Features", "", "1.2", sizeof(VkPhysicalDeviceVulkan12Features), FeatureTables::kVkPhysicalDeviceVulkan12Features},
#endif
#if defined(VK_VERSION_1_3)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, "VkPhysicalDeviceVulkan13Features", "", "1.3", sizeof(VkPhysicalDeviceVulkan13Features), FeatureTables::kVkPhysicalDeviceVulkan13Features},
#endif
#if defined(VK_VERSION_1_4)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES, "VkPhysicalDeviceVulkan14Features", "", "1.4", sizeof(VkPhysicalDeviceVulkan14Features), FeatureTables::kVkPhysicalDeviceVulkan14Features},
#endif
#if defined(VK_VERSION_1_2)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_MEMORY_MODEL_FEATURES, "VkPhysicalDeviceVulkanMemoryModelFeatures", "", "1.2", sizeof(VkPhysicalDeviceVulkanMemoryModelFeatures), FeatureTables::kVkPhysicalDeviceVulkanMemoryModelFeatures},
#endif
#if defined(VK_KHR_workgroup_memory_explicit_layout)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_WORKGROUP_MEMORY_EXPLICIT_LAYOUT_FEATURES_KHR, "VkPhysicalDeviceWorkgroupMemoryExplicitLayoutFeaturesKHR", "VK_KHR_workgroup_memory_explicit_layout", "", sizeof(VkPhysicalDeviceWorkgroupMemoryExplicitLayoutFeaturesKHR), FeatureTables::kVkPhysicalDeviceWorkgroupMemoryExplicitLayoutFeaturesKHR},
#endif
#if defined(VK_EXT_ycbcr_2plane_444_formats)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_YCBCR_2_PLANE_444_FORMATS_FEATURES_EXT, "VkPhysicalDeviceYcbcr2Plane444FormatsFeaturesEXT", "VK_EXT_ycbcr_2plane_444_formats", "", sizeof(VkPhysicalDeviceYcbcr2Plane444FormatsFeaturesEXT), FeatureTables::kVkPhysicalDeviceYcbcr2Plane444FormatsFeaturesEXT},
#endif
#if defined(VK_QCOM_ycbcr_degamma)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_YCBCR_DEGAMMA_FEATURES_QCOM, "VkPhysicalDeviceYcbcrDegammaFeaturesQCOM", "VK_QCOM_ycbcr_degamma", "", sizeof(VkPhysicalDeviceYcbcrDegammaFeaturesQCOM), FeatureTables::kVkPhysicalDeviceYcbcrDegammaFeaturesQCOM},
#endif
#if defined(VK_EXT_ycbcr_image_arrays)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_YCBCR_IMAGE_ARRAYS_FEATURES_EXT, "VkPhysicalDeviceYcbcrImageArraysFeaturesEXT", "VK_EXT_ycbcr_image_arrays", "", sizeof(VkPhysicalDeviceYcbcrImageArraysFeaturesEXT), FeatureTables::kVkPhysicalDeviceYcbcrImageArraysFeaturesEXT},
#endif
#if defined(VK_EXT_zero_initialize_device_memory)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ZERO_INITIALIZE_DEVICE_MEMORY_FEATURES_EXT, "VkPhysicalDeviceZeroInitializeDeviceMemoryFeaturesEXT", "VK_EXT_zero_initialize_device_memory", "", sizeof(VkPhysicalDeviceZeroInitializeDeviceMemoryFeaturesEXT), FeatureTables::kVkPhysicalDeviceZeroInitializeDeviceMemoryFeaturesEXT},
#endif
#if defined(VK_VERSION_1_3)
    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ZERO_INITIALIZE_WORKGROUP_MEMORY_FEATURES, "VkPhysicalDeviceZeroInitializeWorkgroupMemoryFeatures", "", "1.3", sizeof(VkPhysicalDeviceZeroInitializeWorkgroupMemoryFeatures), FeatureTables::kVkPhysicalDeviceZeroInitializeWorkgroupMemoryFeatures},
#endif
};

} // namespace FRG::Devices
