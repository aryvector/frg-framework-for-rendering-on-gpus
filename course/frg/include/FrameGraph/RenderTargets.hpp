/**
 * @file    RenderTargets.hpp
 * @brief   Sizing, usage, memory sharing and resizing for render targets.
 * @details Design discussion: lessons/94-render-target-management.html
 *
 *          A render target is an image a pass draws into and a later pass reads. Its size follows the output's, at a
 *          scale; its usage is every way the frame uses it; and targets live in different passes can share memory.
 *          Each of the three has a mistake the picture does not show, or shows only at some sizes (Lesson 94, Steps 2
 *          to 4).
 */
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <vulkan/vulkan.h>

namespace FRG::FrameGraph
{

/// @brief How a target's size is decided.
struct TargetSize final
{
    enum class Mode { Absolute, RelativeToOutput };
    enum class Rounding { Down, Up };
    Mode     mode{Mode::RelativeToOutput};
    uint32_t width{0u};                  ///< Absolute only.
    uint32_t height{0u};                 ///< Absolute only.
    float    scale{1.0f};                ///< Relative only: 0.5 is half resolution.
    Rounding rounding{Rounding::Up};
};

/**
 * @brief   The extent a target has for a given output extent.
 *
 * @par What must hold
 * Absolute targets are their own width and height. Relative targets are each axis of the output times @c scale,
 * rounded as asked, and never below 1.
 *
 * @warning Half of an odd size is not a whole number. Rounding 127 down gives 63, and a pass reading texel x / 2 for
 *          pixel x asks for texel 63 at its last column, one past the end: black on lavapipe (the maintainer's
 *          software GPU), and nothing from validation layer 1.4.357 (Lesson 94, Step 2). A reader that divides wants Up.
 */
[[nodiscard]] VkExtent2D ResolveExtent(const TargetSize& size, VkExtent2D output) noexcept;

/// @brief One way a pass uses a target.
enum class TargetUse
{
    ColourWrite,   ///< Colour attachment.
    DepthWrite,    ///< Depth attachment.
    Sampled,       ///< Read by a shader through a sampler or texelFetch.
    Storage,       ///< Read or written as a storage image.
    CopySource,    ///< Copied or read back.
};

/**
 * @brief   The usage flags a target needs: one bit for every way it is used.
 *
 * @details The union is the whole rule, and the bug is always a missing bit:
 *          a target written as a colour attachment and later sampled needs
 *          both, and creating it with only the first is a validation error at
 *          the first descriptor write — a long way from where the image was made.
 */
[[nodiscard]] VkImageUsageFlags RequiredUsage(const std::vector<TargetUse>& uses) noexcept;

/**
 * @brief   Uses that cannot belong to one image.
 *
 * @par What to check
 * - No use at all: "no use: an image's usage cannot be 0".
 * - Written as both kinds of attachment: "written as both a colour and a depth attachment: a format is one or the other".
 */
[[nodiscard]] std::vector<std::string> ValidateUses(const std::vector<TargetUse>& uses);

/// @brief When a target is live within a frame, and what it costs.
struct TargetLifetime final
{
    uint32_t     firstPass{0u};
    uint32_t     lastPass{0u};      ///< Inclusive.
    VkDeviceSize bytes{0u};
    bool         loadsPreviousContents{false};   ///< First use reads what was there.
};

/// @brief Which memory slot each target lives in.
struct AliasPlan final
{
    std::vector<uint32_t>     slotOf;      ///< One per target.
    std::vector<VkDeviceSize> slotBytes;   ///< The largest occupant of each slot.
    VkDeviceSize              totalBytes{0u};
};

/**
 * @brief   Share memory between targets whose lifetimes do not overlap.
 *
 * @par What must hold
 * The targets are placed in order of first use, those with the same first use in the order given. Each goes into the
 * first slot whose last occupant's @c lastPass is before this target's @c firstPass, the slot growing to the larger of
 * the two; when none is free, into a new slot. Two targets used in one pass are live together. (A target that loads its
 * previous contents is the exception: see the details below.)
 *
 * @note    The first free slot, not the one nearest in size: the same lives give the same slots whatever the sizes. It
 *          is not always the least memory: Lesson 94, Step 4's frame takes 58579200 bytes this way, 50284800 with the
 *          lighting in the normal's slot. Each slot is memory of its own, every occupant bound at its offset 0.
 *
 * @details A target that loads its previous contents gets a slot of its own, which no later target takes: what it
 *          loads is what it held last frame, and an image bound to memory another image wrote finds that image's
 *          contents there (Lesson 94, Step 4).
 */
[[nodiscard]] AliasPlan PlanAliases(const std::vector<TargetLifetime>& targets);

/**
 * @brief   Every way an alias plan is unsafe.
 *
 * @par What to check, in this order
 * - A slot for every target: "the plan places 5 targets, the frame has 6"; "target 2 is in slot 7, the plan has 3".
 * - Each slot as large as each of its targets: "slot 1 holds 518400 bytes, target 4 needs 16588800".
 * - The total the slots' sum: "the plan's total is 100 bytes, its slots add to 120".
 * - No two targets of one slot live in one pass, said for each pair: "targets 1 and 4 share slot 0 and are both live in
 *   pass 2", the first pass they share.
 * - No target that loads its previous contents in a slot with another: "target 5 loads what it held last frame, and
 *   slot 2 holds target 3 too". That holds for the slot's first occupant as well: at the start of a frame, a slot holds
 *   what its last occupant wrote the frame before.
 */
[[nodiscard]] std::vector<std::string> ValidateAliases(const std::vector<TargetLifetime>& targets,
                                                       const AliasPlan& plan);

/**
 * @brief   Which targets must be recreated when the output changes size.
 *
 * @details Only relative targets, and only those whose resolved extent actually
 *          changes: at half resolution rounding up, 127 and 128 both give 64,
 *          and recreating that target would throw away a correct image for
 *          nothing.
 */
[[nodiscard]] std::vector<uint32_t> TargetsToRecreate(const std::vector<TargetSize>& sizes,
                                                      VkExtent2D oldOutput, VkExtent2D newOutput);

} // namespace FRG::FrameGraph