/**
 * @file    SceneUpdate.hpp
 * @brief   Uploading only what changed in a GPU scene, to every copy that needs it.
 * @details Design discussion: lessons/106-scene-update-and-dirty-tracking.html
 *
 *          Lesson 88 put the scene in GPU buffers. Objects move every frame, and a renderer with a thousand objects of
 *          which a few dozen moved should not copy a thousand. This tracks what changed, turns it into few copy ranges,
 *          and makes sure every frame in flight gets it, which is the part that is easy to get wrong (Lesson 106,
 *          Step 3).
 */
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <vulkan/vulkan.h>

namespace FRG::GpuDriven
{

/// @brief One region to copy, in bytes: the same offset in the staging buffer
///        and in the frame's scene buffer, which share a layout.
struct CopyRange final
{
    VkDeviceSize offset{0u};
    VkDeviceSize size{0u};
};

/**
 * @brief   Which objects each frame-in-flight's copy of the scene is missing.
 *
 * @details With N frames in flight there are N copies of the scene buffer, one
 *          per frame slot (Lesson 37), because the GPU may still be reading
 *          last frame's while this frame's is written. A change must reach every
 *          one of them, each on its own frame.
 */
class DirtyTracker final
{
public:
    /// @param framesInFlight  The frame slots, 1 to 32: one bit each in a uint32_t. 0 is taken as 1, more than 32 as 32.
    DirtyTracker(uint32_t objectCount, uint32_t framesInFlight);

    /**
     * @brief   Object @p object changed; every frame slot's copy is now stale.
     * @return  false, changing nothing, if the object does not exist.
     */
    bool MarkDirty(uint32_t object);

    /// @brief Whether frame slot @p slot's copy is missing @p object. False for an object or a slot that does not exist.
    [[nodiscard]] bool IsStale(uint32_t object, uint32_t slot) const;

    /**
     * @brief   The ranges frame slot @p slot must copy, and that slot marked
     *          up to date. Other slots are untouched.
     *
     * @par What must hold
     * A slot that does not exist: no ranges, and nothing changed. Otherwise the ranges, in object order, cover every
     * object stale in @p slot, each stale object being @p objectSize bytes at object x objectSize. A stale object joins
     * the previous range when at most @p maxGap clean objects lie between them, the range then reaching to the end of
     * this object: copying a few unchanged objects can be cheaper than another copy region. Afterwards no object is
     * stale in @p slot, and every other slot's stale bits are as they were.
     *
     * @warning Clearing every slot's bit here is the classic bug: the slot that uploads is right, and the others miss
     *          every change made while it was another slot's turn. Measured over six frames with two in flight: frames
     *          1 to 5 each wrong by 80 to 192 pixels, fewer bytes copied, and nothing from the 1.4.357 validation
     *          layer, listening for errors only (Lesson 106, Step 3).
     */
    [[nodiscard]] std::vector<CopyRange> TakeUploads(uint32_t slot, VkDeviceSize objectSize,
                                                     uint32_t maxGap);

private:
    uint32_t              objectCount_;
    uint32_t              framesInFlight_;
    std::vector<uint32_t> staleSlots_;   ///< Per object: bit s set = slot s is missing it.
};

/// @brief Total bytes the ranges copy.
[[nodiscard]] VkDeviceSize UploadBytes(const std::vector<CopyRange>& ranges) noexcept;

/**
 * @brief   What stops a list of ranges being handed to one vkCmdCopyBuffer into a buffer of @p bufferSize bytes: a
 *          range of size 0, a range past the end, two ranges that share bytes. An empty list is no problem, and no
 *          copy: vkCmdCopyBuffer needs at least one region (VUID-vkCmdCopyBuffer-regionCount-arraylength), so it is
 *          recorded only when there is a range.
 *
 * @par What to say, in this order
 * - For each range, in order: of size 0, "range 2 is empty"; past the end, "range 0, bytes 960 to 1088, runs past the
 *   buffer's 1024".
 * - Then each pair that shares bytes, the earlier range first: "ranges 0 and 1 both write bytes 64 to 128".
 *
 * @details The specification, since 1.4.358 (in these words since 1.4.360; still in 1.4.369, 21 November 2026): "Each
 *          memory location accessed by this command must not be accessed by more than one destination region"
 *          (VUID-vkCmdCopyBuffer-pRegions-12482).
 *          A rule newer than both registries this course was checked with, 1.3.275 and 1.4.357, neither of which has
 *          that statement; the 1.4.357 validation layer, listening for errors only, reported no error for two regions
 *          that overlap (Lesson 106, Step 4). This check does not depend on the version.
 */
[[nodiscard]] std::vector<std::string> ValidateRanges(const std::vector<CopyRange>& ranges,
                                                      VkDeviceSize bufferSize);

} // namespace FRG::GpuDriven