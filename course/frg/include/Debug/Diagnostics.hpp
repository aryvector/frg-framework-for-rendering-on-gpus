/**
 * @file    Diagnostics.hpp
 * @brief   What helps when a GPU goes wrong: names and labels for Vulkan objects and for regions of work
 *          (VK_EXT_debug_utils), a queue's labels kept balanced, the device lost recognised, and a device fault
 *          (VK_EXT_device_fault) read and described.
 * @details Design discussion: lessons/108-device-lost-device-fault-and-debug-labels.html
 *
 *          A name given with vkSetDebugUtilsObjectNameEXT appears among the objects of the layer's reports about that
 *          object (Lesson 108, Step 2). Labels mark regions of a command buffer or a queue; they may be split across
 *          command buffers, but "When viewed from the linear series of submissions to a single queue, the calls to
 *          vkCmdBeginDebugUtilsLabelEXT and vkCmdEndDebugUtilsLabelEXT must be matched and balanced". The layer,
 *          version 1.4.357, reports an end with nothing open only when the command buffer is submitted, and a label
 *          left open not at all, and it runs only when validating (Lesson 108, Step 3): QueueLabels follows both, with
 *          the layer or without it. A device fault
 *          says what the GPU was doing when the device was lost; the course's GPU does not offer the extension, so no
 *          fault was read for this course.
 */
#pragma once

#include <Core/Result.hpp>

#include <vulkan/vulkan.h>

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace FRG::Debug
{

/// @brief VK_EXT_debug_utils's naming and labelling commands, from the instance: an instance made without the extension
///        has none of them.
class DebugUtils final
{
public:
    /// @return FeatureUnsupported when @p instance was made without VK_EXT_debug_utils.
    [[nodiscard]] static Core::Result<DebugUtils> Load(VkInstance instance);

    /// @brief Gives the object @p handle of @p type the name @p name, which the layer's reports then list among their objects.
    [[nodiscard]] VkResult Name(VkDevice device, VkObjectType type, uint64_t handle, const char* name) const;
    /// @brief Records the start of a labelled region named @p name, in @p colour (RGBA, all 0: none).
    void Begin(VkCommandBuffer cmd, const char* name, std::array<float, 4> colour = {}) const;
    /// @brief Records the end of the innermost open region.
    void End(VkCommandBuffer cmd) const;
    /// @brief Records a single label, a point, not a region.
    void Insert(VkCommandBuffer cmd, const char* name) const;
    /// @brief The same for a queue: a region around submissions.
    void BeginQueue(VkQueue queue, const char* name) const;
    void EndQueue(VkQueue queue) const;

private:
    PFN_vkSetDebugUtilsObjectNameEXT name_{nullptr};
    PFN_vkCmdBeginDebugUtilsLabelEXT begin_{nullptr};
    PFN_vkCmdEndDebugUtilsLabelEXT end_{nullptr};
    PFN_vkCmdInsertDebugUtilsLabelEXT insert_{nullptr};
    PFN_vkQueueBeginDebugUtilsLabelEXT queueBegin_{nullptr};
    PFN_vkQueueEndDebugUtilsLabelEXT queueEnd_{nullptr};
};

/// One label command in a command buffer: a region begun, with its name, or the innermost one ended.
struct LabelEvent final
{
    bool        begin{true};
    std::string name;   ///< for a begin
};

/// @brief A queue's labels, followed in submission order: what is open, and what breaks the balance.
class QueueLabels final
{
public:
    /// @brief The label commands of one command buffer, as it is submitted. @return a problem for each end with
    ///        nothing open on the queue (VUID-vkCmdEndDebugUtilsLabelEXT-commandBuffer-01912); the end is then ignored.
    std::vector<std::string> Submit(std::span<const LabelEvent> events);
    /// @brief The regions open now, outermost first.
    [[nodiscard]] const std::vector<std::string>& Open() const noexcept { return open_; }
    /// @brief Where the queue is: the open regions joined by " > ", "" when none: what to print when a device is lost.
    [[nodiscard]] std::string Where() const;

private:
    std::vector<std::string> open_;
};

/// @brief Whether @p result says the device is lost: VK_ERROR_DEVICE_LOST, and nothing else.
[[nodiscard]] bool IsDeviceLost(VkResult result) noexcept;

/// @brief What the device supports of VK_EXT_device_fault.
struct DeviceFaultSupport final
{
    bool extension{false};
    bool deviceFault{false};               ///< the feature: vkGetDeviceFaultInfoEXT
    bool deviceFaultVendorBinary{false};   ///< the feature: a vendor's binary crash dump too
};

/// @brief What @p physical supports; the features are asked for only when it has the extension.
[[nodiscard]] DeviceFaultSupport QueryDeviceFault(VkPhysicalDevice physical);

/// The addresses a fault's reported address may stand for, both included.
struct AddressRange final
{
    VkDeviceAddress lower{0u};
    VkDeviceAddress upper{0u};
};

/// @brief The range the specification gives: `reportedAddress & ~(addressPrecision - 1)` to
///        `reportedAddress | (addressPrecision - 1)`. A precision of 0, which is no power of two, is taken as 1.
[[nodiscard]] AddressRange FaultAddressRange(VkDeviceAddress reported, VkDeviceSize precision) noexcept;

/// A buffer the application knows by name and device address, to say which one a fault fell in.
struct KnownRegion final
{
    std::string     name;
    VkDeviceAddress address{0u};
    VkDeviceSize    size{0u};
};

/**
 * @brief   A device fault as lines a person can read: @p description; then each address, its type's name
 *          (VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT and the rest), its range in hexadecimal, and the regions of
 *          @p regions the range overlaps, by name; then each vendor fault's description, code and data.
 */
[[nodiscard]] std::vector<std::string> DescribeFault(std::string_view description, std::span<const VkDeviceFaultAddressInfoEXT> addresses,
                                                     std::span<const VkDeviceFaultVendorInfoEXT> vendor,
                                                     std::span<const KnownRegion> regions);

} // namespace FRG::Debug