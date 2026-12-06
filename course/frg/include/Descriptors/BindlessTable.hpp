/**
 * @file    BindlessTable.hpp
 * @brief   One descriptor set holding every texture, indexed from the shader.
 * @details Design discussion: lessons/42-the-bindless-table.html. Written in Lesson 42, from Lesson 30's set layouts and
 *          descriptor allocator and Lesson 41's index allocator.
 */
#pragma once

#include <Descriptors/BindlessIndex.hpp>         // the table's slots: Lesson 41's allocator
#include <Descriptors/DescriptorSetLayout.hpp>   // DescriptorBinding is used by value below
#include <Core/Result.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace FRG::Devices
{
class Device;
} // namespace FRG::Devices

namespace FRG::Descriptors
{

class DescriptorSetLayout;


/**
 * @brief   A single descriptor set containing every texture in the scene.
 *
 * @details Shaders index the array with an integer, so changing material costs
 *          a push constant rather than a descriptor set bind, and draws
 *          stop needing to be sorted by material at all.
 *
 * @warning Requires a device made with the six Vulkan 1.2 features of
 *          descriptor indexing (MissingDescriptorIndexing names them). A program
 *          that makes its own device asks with DeviceBuilder::SetDescriptorIndexing(true);
 *          an app asks in the DeviceFeatureSet it gives App::CreateDevice, with
 *          DescriptorIndexing(). Create reads Device::EnabledVulkan12Features,
 *          so either way counts, and refuses a device without them, naming each
 *          one missing, rather than leaving the absence to the driver.
 */
class BindlessTable final
{
public:
    /// @param capacity       Textures the table holds at most: the variable count of its one binding.
    /// @param framesInFlight How many frames a removed texture's slot waits before it is given out again (Lesson 41).
    [[nodiscard]] static Core::Result<BindlessTable> Create(const Devices::Device& device, uint32_t capacity,
                                                      uint32_t framesInFlight);

    ~BindlessTable() = default;
    BindlessTable(const BindlessTable&)            = delete;
    BindlessTable& operator=(const BindlessTable&) = delete;
    BindlessTable(BindlessTable&&) noexcept        = default;
    BindlessTable& operator=(BindlessTable&&) noexcept = default;

    /**
     * @brief   Places a texture in the table: takes a slot and writes the texture's descriptor into it.
     * @return  The index to push to the shader, or an error when full.
     * @note    A removed index comes back only framesInFlight EndFrames later,
     *          because a shader may still read it in a frame in flight.
     */
    [[nodiscard]] Core::Result<uint32_t> Add(VkImageView view, VkSampler sampler);

    /// @brief  Gives a texture's index back; it is given out again once the frames that could read it have finished.
    /// @return false, and nothing changes, when the index is not in use.
    [[nodiscard]] bool Remove(uint32_t index);

    /// @brief  Once a frame, after the frame's last Remove: advances the slots' frame count (Lesson 41).
    void EndFrame();

    [[nodiscard]] VkDescriptorSet Handle() const noexcept;
    [[nodiscard]] uint32_t Capacity() const noexcept;
    [[nodiscard]] uint32_t Used() const noexcept;     ///< textures in the table now
    [[nodiscard]] uint32_t Pending() const noexcept;  ///< removed, and waiting for the frames in flight
    /// The table's layout, for the pipeline layout of every pipeline that reads it. It lives as long as the table: a set may not be
    /// updated once its layout is destroyed.
    [[nodiscard]] VkDescriptorSetLayout Layout() const noexcept;

private:
    BindlessTable() = default;

    std::optional<DescriptorAllocator> sets_;          ///< Lesson 30's allocator: one update-after-bind pool, one set
    VkDescriptorSet        set_{VK_NULL_HANDLE};
    uint32_t               capacity_{0u};
    BindlessIndexAllocator slots_{0u, 0u};             ///< Lesson 41's: which index is free, in use, or waiting
    DescriptorSetLayout    layout_;                    ///< owned: Add updates the set, which needs its layout alive
    VkDevice               device_{VK_NULL_HANDLE};    ///< Add writes descriptors
};

/// @brief One pending change to the table: put this image in this slot.
struct BindlessUpdate final
{
    uint32_t    index{0u};
    VkImageView view{VK_NULL_HANDLE};
    VkSampler   sampler{VK_NULL_HANDLE};
};

/// @brief A run of consecutive updates that one VkWriteDescriptorSet covers.
struct WriteRun final
{
    uint32_t firstIndex{0u};
    uint32_t count{0u};
};

/**
 * @brief   The binding flags a bindless array binding must declare.
 *
 * @details Four flags: three allow a use the table makes, and the fourth lets
 *          the size be chosen at allocation. With any one left out, the layer
 *          reported nothing (Lesson 42, Step 3).
 *          @c PARTIALLY_BOUND allows slots nobody has written, which is the
 *          normal state of a table sized for growth. @c UPDATE_AFTER_BIND and
 *          @c UPDATE_UNUSED_WHILE_PENDING allow writing entries while command
 *          buffers referencing the set are recorded or in flight.
 *          @c VARIABLE_DESCRIPTOR_COUNT lets the size be chosen at allocation,
 *          up to the layout's count.
 *
 * @par What to check
 * Return the flags as a value, so a caller can pass it to SetBindingFlags and
 * log what it is about to request.
 */
[[nodiscard]] VkDescriptorBindingFlags RequiredBindingFlags() noexcept;

/**
 * @brief   The features of descriptor indexing a BindlessTable needs that @p enabled does not have, by their names in
 *          VkPhysicalDeviceVulkan12Features, in this order, joined by ", ": runtimeDescriptorArray,
 *          descriptorBindingPartiallyBound, descriptorBindingSampledImageUpdateAfterBind,
 *          descriptorBindingUpdateUnusedWhilePending, descriptorBindingVariableDescriptorCount,
 *          shaderSampledImageArrayNonUniformIndexing. Empty when it has all six. (Not descriptorIndexing itself:
 *          enabling it turns none of them on, and the table uses none of it.)
 */
[[nodiscard]] std::string MissingDescriptorIndexing(const VkPhysicalDeviceVulkan12Features& enabled);

/**
 * @brief   Groups updates into the fewest descriptor writes that cover them.
 *
 * @details One VkWriteDescriptorSet can update a consecutive run of array
 *          elements. Updating a thousand textures one write at a time is a
 *          thousand writes; grouped, it is one write per run of consecutive indices.
 *
 * @par What must hold
 * The runs are in order of index. Each covers consecutive indices, and a new run starts wherever the next distinct
 * index is not one past the previous. A duplicate index is the same element again: it must not lengthen the run, which
 * stays one longer per distinct index. No updates: no runs.
 */
[[nodiscard]] std::vector<WriteRun> GroupWrites(std::vector<BindlessUpdate> updates);

} // namespace FRG::Descriptors