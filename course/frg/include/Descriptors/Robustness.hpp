/**
 * @file    Robustness.hpp
 * @brief   What a shader reads and writes past the end of its descriptor's range, and descriptors with nothing in them:
 *          the device's robustness features, a device made with the ones asked for, the bytes a bounds check allows,
 *          and the rules of a descriptor written with VK_NULL_HANDLE.
 * @details Design discussion: lessons/78-robustness-and-null-descriptors.html
 *
 *          Without robustness, a read or write past the range of a buffer descriptor is undefined: on the course's GPU,
 *          reads past the range came back with what was in the buffer, while a write there was dropped (Lesson 78,
 *          Step 2). robustBufferAccess (Vulkan 1.0) makes it defined but loose; robustBufferAccess2 and robustImageAccess2
 *          (VK_EXT_robustness2) make it tight: "out of bounds writes must be discarded, out of bound reads must return
 *          zero". The nullDescriptor feature lets a descriptor be written with no resource at all, so a slot can be left
 *          empty on purpose: its reads return zero and its writes are dropped.
 */
#pragma once

#include <Core/Result.hpp>

#include <vulkan/vulkan.h>

#include <span>
#include <string>
#include <vector>

namespace FRG::Devices
{
class DeviceBuilder;
} // namespace FRG::Devices

namespace FRG::Descriptors
{


/// @brief The robustness a physical device supports, and the alignments its bounds checks round a range up to.
struct RobustnessSupport final
{
    bool robustBufferAccess{false};    ///< Vulkan 1.0's feature
    bool robustness2{false};           ///< the device has VK_EXT_robustness2; without it the three below are false
    bool robustBufferAccess2{false};
    bool robustImageAccess2{false};
    bool nullDescriptor{false};
    /// robustStorageBufferAccessSizeAlignment: 1 or 4. 1 without the extension, where it does not apply.
    VkDeviceSize storageAlignment{1u};
    /// robustUniformBufferAccessSizeAlignment: a power of two from 1 to 256. 1 without the extension.
    VkDeviceSize uniformAlignment{1u};
};

/**
 * @brief   What @p physical supports. VK_EXT_robustness2's features and properties are asked for only when the device
 *          has the extension, as Lesson 74's QueryHeapBudgets asks for a budget; without it, the three features are false
 *          and both alignments 1.
 */
[[nodiscard]] RobustnessSupport QueryRobustness(VkPhysicalDevice physical);

/// @brief The robustness a program asks for.
struct RobustnessRequest final
{
    bool bufferAccess{false};    ///< robustBufferAccess: reads past the range defined, but loosely
    bool bufferAccess2{false};   ///< robustBufferAccess2: reads past the range are 0, writes dropped
    bool imageAccess2{false};    ///< robustImageAccess2: the same for image loads and stores out of bounds
    bool nullDescriptor{false};  ///< descriptors may be written with VK_NULL_HANDLE
};

/// @brief What a device must be made with for a request: each feature to enable, and whether the extension is needed.
struct RobustnessPlan final
{
    bool robustBufferAccess{false};
    bool robustBufferAccess2{false};
    bool robustImageAccess2{false};
    bool nullDescriptor{false};
    bool needsRobustness2{false};   ///< VK_EXT_robustness2: for any of the three features above that it holds
};

/**
 * @brief   The features @p request needs on a device with @p support.
 * @details bufferAccess2 brings robustBufferAccess with it: Vulkan requires it
 *          (VUID-VkPhysicalDeviceRobustness2FeaturesKHR-robustBufferAccess2-04000). The extension is needed for
 *          robustBufferAccess2, robustImageAccess2 or nullDescriptor, and only then.
 * @return  FeatureUnsupported when the device lacks a feature the plan needs; its detail names every one it lacks, in
 *          the order of RobustnessPlan's members ("the device lacks robustBufferAccess2, nullDescriptor").
 */
[[nodiscard]] Core::Result<RobustnessPlan> PlanRobustness(const RobustnessSupport& support, const RobustnessRequest& request);

/// @brief The structures a plan chains into the device's creation. Each must live until DeviceBuilder::Build returns,
///        so this is neither copied nor moved once handed to ApplyRobustness.
struct RobustnessChain final
{
    VkPhysicalDeviceFeatures2 core{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, nullptr, {}};
    VkPhysicalDeviceRobustness2FeaturesEXT robustness2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT, nullptr,
                                                       VK_FALSE, VK_FALSE, VK_FALSE};

    RobustnessChain() = default;
    RobustnessChain(const RobustnessChain&) = delete;
    RobustnessChain& operator=(const RobustnessChain&) = delete;
};

/**
 * @brief   Tells @p builder to make the device with @p plan, through @p chain.
 * @details With robustBufferAccess: chain.core, that feature set, given to AddExtensionStruct (the engine merges it into
 *          its own Vulkan 1.0 features). A program that enables other Vulkan 1.0 features sets them in chain.core too:
 *          a second VkPhysicalDeviceFeatures2 given to AddExtensionStruct is a FRG_ASSERT. With needsRobustness2: chain.robustness2, its three features as
 *          planned, given to AddExtensionStruct, and VK_EXT_robustness2 to AddRequiredExtension. Nothing else.
 *          An app made with App::CreateDevice has no DeviceBuilder to give this: it asks for the plan's features in
 *          its DeviceFeatureSet, `.Require(&VkPhysicalDeviceFeatures::robustBufferAccess)`, and with
 *          needsRobustness2 `.RequireExtension(VK_EXT_ROBUSTNESS_2_EXTENSION_NAME)` and
 *          `.Require(&VkPhysicalDeviceRobustness2FeaturesEXT::robustBufferAccess2)` (robustImageAccess2 and
 *          nullDescriptor the same way), each one the plan holds.
 */
void ApplyRobustness(Devices::DeviceBuilder& builder, const RobustnessPlan& plan, RobustnessChain& chain);

/**
 * @brief   The bytes from @p offset that robustBufferAccess2's bounds check lets a shader reach, for a descriptor of
 *          @p range bytes at @p offset in a buffer of @p bufferBytes: the range (VK_WHOLE_SIZE: the rest of the buffer)
 *          "rounded up to" a multiple of @p alignment (RobustnessSupport::storageAlignment or uniformAlignment). Past
 *          them, reads are 0 and writes dropped. A shader reading bytes inside them, past the range, may read the buffer:
 *          what the rounding means, not seen on the course's GPU, whose alignments are 1 (Lesson 78, Step 2).
 * @pre     @p alignment is a power of two; @p offset is at most @p bufferBytes.
 */
[[nodiscard]] VkDeviceSize RobustRangeBytes(VkDeviceSize bufferBytes, VkDeviceSize offset, VkDeviceSize range,
                                            VkDeviceSize alignment) noexcept;

/// @brief A buffer descriptor with no buffer: offset 0 and VK_WHOLE_SIZE, as Vulkan requires of one
///        (VUID-VkDescriptorBufferInfo-buffer-02999). Needs the nullDescriptor feature.
[[nodiscard]] inline VkDescriptorBufferInfo NullBufferInfo() noexcept
{
    return {VK_NULL_HANDLE, 0u, VK_WHOLE_SIZE};
}

/**
 * @brief   What is wrong with the descriptors written with no resource in @p writes, on a device whose nullDescriptor
 *          feature is @p nullDescriptorEnabled; empty when nothing is. Each problem names the write and its element by
 *          their indices and ends with the VUID of the rule it breaks (the one the validation layer reports for it;
 *          02999 with the feature off is the exception: layer 1.4.357 reported 02998 there, and no 02999):
 *          * a buffer of VK_NULL_HANDLE (uniform or storage, dynamic or not) without the feature (02998), and, with or
 *            without it, at an offset other than 0 or a range other than VK_WHOLE_SIZE (02999);
 *          * an image view of VK_NULL_HANDLE for a combined image sampler, a sampled or a storage image, without the
 *            feature (VUID-VkWriteDescriptorSet-descriptorType-02997); for an input attachment, ever (07683);
 *          * a texel buffer view of VK_NULL_HANDLE, uniform or storage, without the feature (02995).
 *          Descriptors of other types, and writes with no array of infos for their type, are not looked at.
 */
[[nodiscard]] std::vector<std::string> ValidateNullDescriptors(std::span<const VkWriteDescriptorSet> writes,
                                                               bool nullDescriptorEnabled);

} // namespace FRG::Descriptors