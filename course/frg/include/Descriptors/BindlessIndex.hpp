/**
 * @file    BindlessIndex.hpp
 * @brief   Handing out and recycling indices into a bindless table.
 * @details Design discussion: lessons/41-bindless-indexing.html. Written in Lesson 41; Lesson 42's table holds what
 *          the indices point at.
 */
#pragma once

#include <cstdint>
#include <optional>
#include <vector>

namespace FRG::Descriptors
{

/**
 * @brief   Allocates slots in a fixed-capacity table, and reclaims them safely.
 *
 * @warning The slot cannot be reused immediately. A shader running for a frame
 *          still in flight may hold that index, so reusing it points that draw
 *          at a different texture. This class therefore defers reuse by a
 *          number of frames you choose — which is Lesson 37's rule applied to
 *          integers rather than to buffers.
 */
class BindlessIndexAllocator final
{
public:
    /// @param capacity      Slots in the table.
    /// @param framesInFlight How long a released slot must wait before reuse.
    BindlessIndexAllocator(uint32_t capacity, uint32_t framesInFlight);

    /**
     * @brief   Takes a free slot.
     * @return  The index, or nothing when the table is full.
     * @par What must hold
     * A slot released and free for reuse again is handed out before one never handed out; otherwise a long-running
     * application grows the table for ever even though slots are being freed.
     */
    [[nodiscard]] std::optional<uint32_t> Acquire();

    /**
     * @brief   Marks a slot for reuse once enough frames have passed.
     * @return  false, and nothing changes, when the slot is not in use: outside the table, never handed out, or
     *          released already. A second release would put one slot on the free list twice, and two owners would get
     *          it.
     */
    [[nodiscard]] bool Release(uint32_t index);

    /**
     * @brief   Advances the frame counter, moving eligible slots to free.
     * @par What must hold
     * A slot released during frame N becomes reusable at frame
     * N + framesInFlight. Anything sooner risks a draw in flight holding it.
     * Call it once a frame, after the frame's last Release and before the
     * next frame's first Acquire. Release applies the same rule, so with 0
     * frames in flight a slot is free the moment it is released.
     */
    void EndFrame();

    [[nodiscard]] uint32_t Capacity() const noexcept;
    [[nodiscard]] uint32_t InUse() const noexcept;
    /// @brief Slots released but not yet eligible for reuse.
    [[nodiscard]] uint32_t Pending() const noexcept;

private:
    struct PendingSlot final
    {
        uint32_t index{0u};
        uint64_t releasedOnFrame{0u};
    };

    uint32_t              capacity_{0u};
    uint32_t              framesInFlight_{2u};
    uint32_t              nextUnused_{0u};
    uint64_t              frame_{0u};
    std::vector<uint32_t> free_;
    std::vector<PendingSlot> pending_;
    std::vector<bool>     held_;                     ///< one per slot: handed out and not yet released
    uint32_t              inUse_{0u};
};

} // namespace FRG::Descriptors