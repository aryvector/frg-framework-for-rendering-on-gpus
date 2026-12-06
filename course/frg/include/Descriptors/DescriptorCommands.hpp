/**
 * @file    DescriptorCommands.hpp
 * @brief   Sets bound with dynamic offsets, descriptors pushed into a command buffer, and descriptors copied from set to
 *          set.
 * @details Design discussion: lessons/32-push-descriptors-dynamic-offsets-and-descriptor-copies.html
 */
#pragma once

#include <Descriptors/DescriptorSetLayout.hpp>
#include <Core/Result.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace FRG::Devices
{
class Device;
} // namespace FRG::Devices

namespace FRG::Descriptors
{


// ------------------------------------------------------------------------------------------------- dynamic offsets

/// @brief   True for VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC and VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC: the two
///          types whose binding takes an offset each time the set is bound.
[[nodiscard]] bool IsDynamicBuffer(VkDescriptorType type) noexcept;

/// @brief   How many dynamic offsets binding a set of these bindings takes: one per element of every dynamic binding.
[[nodiscard]] uint32_t CountDynamicOffsets(const std::vector<DescriptorBinding>& bindings) noexcept;

/// @brief   @p size rounded up to a multiple of @p alignment (a power of two, or 0 or 1 for none): the distance between
///          two slices of one buffer that a dynamic offset steps through.
[[nodiscard]] VkDeviceSize DynamicStride(VkDeviceSize size, VkDeviceSize alignment) noexcept;

/**
 * @brief   Checks @p offsets as vkCmdBindDescriptorSets would take them for one set of @p bindings.
 * @return  One message per problem; empty when the offsets fit.
 * @par What to check
 * As many offsets as CountDynamicOffsets (VUID-vkCmdBindDescriptorSets-dynamicOffsetCount-00359). The offsets belong to
 * the dynamic bindings in order of binding number, and within an array in order of element, whatever order the bindings
 * were declared in. Each is a multiple of minUniformBufferOffsetAlignment for a dynamic uniform buffer (VUID 01971) and
 * of minStorageBufferOffsetAlignment for a dynamic storage buffer (VUID 01972).
 * @par Not checked
 * VUID 01979 and 06715, which need the buffer's size and the range each binding was written with.
 */
[[nodiscard]] std::vector<std::string> ValidateDynamicOffsets(const std::vector<DescriptorBinding>& bindings,
                                                              std::span<const uint32_t> offsets,
                                                              const VkPhysicalDeviceLimits& limits);

/// @brief   vkCmdBindDescriptorSets of one set at @p setIndex, with its dynamic offsets (none for a set without dynamic
///          buffers).
void BindDescriptorSet(VkCommandBuffer commandBuffer, VkPipelineBindPoint bindPoint, VkPipelineLayout layout,
                       uint32_t setIndex, VkDescriptorSet set,
                       std::span<const uint32_t> dynamicOffsets = std::span<const uint32_t>()) noexcept;

// ------------------------------------------------------------------------------------------------- push descriptors

/**
 * @brief   The most descriptors a push set layout may hold: VkPhysicalDevicePushDescriptorPropertiesKHR::
 *          maxPushDescriptors, read with vkGetPhysicalDeviceProperties2.
 * @return  0 when the physical device does not list VK_KHR_push_descriptor (vkEnumerateDeviceExtensionProperties): the
 *          structure is then not chained at all, because Vulkan allows a structure in a pNext chain only where its
 *          extension (or the core version that has it) is supported. The engine reads it only through the extension,
 *          as PushDescriptors pushes only through it.
 */
[[nodiscard]] uint32_t MaxPushDescriptors(const Devices::Device& device);

/**
 * @brief   The rules of a set layout made for push descriptors that its description alone shows, which Vulkan checks
 *          only through the validation layer.
 * @return  One message per rule broken; empty when the description keeps them all.
 * @par What to check
 * The flags contain VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR (otherwise it is not a push set layout at
 * all), and not VK_DESCRIPTOR_SET_LAYOUT_CREATE_HOST_ONLY_POOL_BIT_EXT (VUID-VkDescriptorSetLayoutCreateInfo-flags-04590).
 * No binding is a dynamic buffer (flags-00280), an inline uniform block (flags-02208) or a mutable descriptor
 * (flags-04591), and none has an update-after-bind, update-unused-while-pending or variable-count binding flag
 * (VUID-VkDescriptorSetLayoutBindingFlagsCreateInfo-flags-03003). The counts of all bindings add up to no more than
 * @p maxPushDescriptors (flags-00281).
 * @par Not checked
 * flags-10354 (Vulkan 1.4's pushDescriptor feature), which needs the device.
 */
[[nodiscard]] std::vector<std::string> ValidatePushDescriptorLayout(const DescriptorSetLayoutDesc& desc,
                                                                    uint32_t maxPushDescriptors);

/**
 * @brief   Records @p writer's writes into @p commandBuffer as the descriptors of set @p set of @p layout, with
 *          vkCmdPushDescriptorSetKHR: no set is allocated or written; the descriptors are part of the commands.
 * @return  FeatureUnsupported, logged, when the device has no vkCmdPushDescriptorSetKHR (VK_KHR_push_descriptor not
 *          enabled: DeviceBuilder::AddRequiredExtension(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME), or, in an app, the
 *          DeviceFeatureSet given to App::CreateDevice with `.RequireExtension(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME)`). InvalidArgument,
 *          logged, when @p writer holds no writes: a push takes at least one
 *          (VUID-vkCmdPushDescriptorSet-descriptorWriteCount-arraylength).
 * @details @p set must be the number of @p layout's push set layout (VUID-vkCmdPushDescriptorSet-set-00364, 00365):
 *          the pipeline layout is a handle here, so that is the caller's to keep.
 */
[[nodiscard]] Core::Result<void> PushDescriptors(const Devices::Device& device, VkCommandBuffer commandBuffer, VkPipelineBindPoint bindPoint,
                                           VkPipelineLayout layout, uint32_t set, const DescriptorWriter& writer);

// ------------------------------------------------------------------------------------------------- descriptor copies

/// One copy: @p count descriptors from a binding and element of one set to a binding and element of another (or the
/// same) set.
struct DescriptorCopy final
{
    uint32_t srcBinding{0u};
    uint32_t srcElement{0u};
    uint32_t dstBinding{0u};
    uint32_t dstElement{0u};
    uint32_t count{1u};
};

/**
 * @brief   Checks one copy against the bindings of the source and destination set layouts.
 * @param   sameSet  whether the copy's source and destination are one set.
 * @return  One message per problem; empty when the copy fits.
 * @par What to check
 * Both bindings exist (VUID-VkCopyDescriptorSet-srcBinding-00345, dstBinding-00347) and have descriptors
 * (srcBinding-12533, dstBinding-12534: rules newer than the 1.4.357 registry this course was checked with, which does
 * not have them; the 1.4.357 validation layer said nothing of a copy from a binding of count 0, as Lesson 32 measured).
 * The copy carries at least one descriptor: the engine's own rule, with no VUID,
 * since Vulkan allows a count of 0 and a copy of nothing is almost always a mistake. Its ranges stay within each binding
 * (srcArrayElement-00346, dstArrayElement-00348; the engine copies within one binding, as it writes within one), the two
 * types are the same (dstBinding-02632), a SAMPLER destination has no immutable samplers (dstBinding-02753), and,
 * within one set, the two ranges do not overlap (srcSet-00349).
 * @par Not checked
 * The rules the bindings do not show: the set layouts' and pools' update-after-bind and host-only flags (srcSet-01918,
 * 04885, 01920, 04887) and mutable descriptors (dstSet-04612, srcSet-04613, dstSet-04614). Nor inline uniform blocks
 * (srcBinding-02223, dstBinding-02224, srcBinding-02225), which the course does not use.
 */
[[nodiscard]] std::vector<std::string> ValidateDescriptorCopy(const std::vector<DescriptorBinding>& src,
                                                              const std::vector<DescriptorBinding>& dst,
                                                              const DescriptorCopy& copy, bool sameSet);

/// @brief   The VkCopyDescriptorSet of one copy from @p src to @p dst.
[[nodiscard]] VkCopyDescriptorSet MakeDescriptorCopy(VkDescriptorSet src, VkDescriptorSet dst, const DescriptorCopy& copy) noexcept;

/// @brief   Every copy of @p copies, from @p src to @p dst, in one vkUpdateDescriptorSets.
void CopyDescriptors(const Devices::Device& device, VkDescriptorSet src, VkDescriptorSet dst, std::span<const DescriptorCopy> copies);

} // namespace FRG::Descriptors