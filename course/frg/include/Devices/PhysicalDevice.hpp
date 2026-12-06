/**
 * @file    PhysicalDevice.hpp
 * @brief   Describing and choosing a GPU.
 * @details The policy is separated from the enumeration so that "reject a GPU
 *          without subgroup ballot" can be tested on a machine with no such GPU.
 *          Design discussion: lessons/06-device-and-features.html
 */
#pragma once

#include <Devices/ApiVersion.hpp>
#include <Core/Flags.hpp>
#include <Core/Result.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace FRG::Devices
{

enum class DeviceType { Other, IntegratedGpu, DiscreteGpu, VirtualGpu, Cpu };

/// @brief Subgroup operation categories. Each value is the bit Vulkan uses in VkSubgroupFeatureFlagBits, so the mask
///        Vulkan reports can be taken as it is (SubgroupOps::FromMask).
enum class SubgroupOp : uint32_t
{
    Basic           = 1u << 0,   ///< VK_SUBGROUP_FEATURE_BASIC_BIT
    Vote            = 1u << 1,   ///< VK_SUBGROUP_FEATURE_VOTE_BIT
    Arithmetic      = 1u << 2,   ///< VK_SUBGROUP_FEATURE_ARITHMETIC_BIT
    Ballot          = 1u << 3,   ///< VK_SUBGROUP_FEATURE_BALLOT_BIT
    Shuffle         = 1u << 4,   ///< VK_SUBGROUP_FEATURE_SHUFFLE_BIT
    ShuffleRelative = 1u << 5,   ///< VK_SUBGROUP_FEATURE_SHUFFLE_RELATIVE_BIT
    Clustered       = 1u << 6,   ///< VK_SUBGROUP_FEATURE_CLUSTERED_BIT
    Quad            = 1u << 7,   ///< VK_SUBGROUP_FEATURE_QUAD_BIT
};
/// Two operations, a | b, make a set of them: Flags<SubgroupOp>.
/// It calls Flags' operator| (Core/Flags.hpp, Lesson 06), which has no body until you write it. MSVC 19.51 says
/// nothing about that at /W3 or /W4, with or without a call to this function (measured 3 December 2026), and no
/// test calls it before Lesson 06 (HEADERS.md, "Verification").
///
[[nodiscard]] constexpr Core::Flags<SubgroupOp> operator|(SubgroupOp a, SubgroupOp b) noexcept
{
    return Core::Flags<SubgroupOp>{a} | Core::Flags<SubgroupOp>{b};
}
// The mask Vulkan reports is read as it is, so every value must be Vulkan's own bit.
static_assert(static_cast<uint32_t>(SubgroupOp::ShuffleRelative) == VK_SUBGROUP_FEATURE_SHUFFLE_RELATIVE_BIT);
static_assert(static_cast<uint32_t>(SubgroupOp::Clustered) == VK_SUBGROUP_FEATURE_CLUSTERED_BIT);
static_assert(static_cast<uint32_t>(SubgroupOp::Quad) == VK_SUBGROUP_FEATURE_QUAD_BIT);
static_assert(static_cast<uint32_t>(SubgroupOp::Shuffle) == VK_SUBGROUP_FEATURE_SHUFFLE_BIT);
static_assert(static_cast<uint32_t>(SubgroupOp::Ballot) == VK_SUBGROUP_FEATURE_BALLOT_BIT);
static_assert(static_cast<uint32_t>(SubgroupOp::Arithmetic) == VK_SUBGROUP_FEATURE_ARITHMETIC_BIT);
static_assert(static_cast<uint32_t>(SubgroupOp::Vote) == VK_SUBGROUP_FEATURE_VOTE_BIT);
static_assert(static_cast<uint32_t>(SubgroupOp::Basic) == VK_SUBGROUP_FEATURE_BASIC_BIT);
using SubgroupOps = Core::Flags<SubgroupOp>;

/// @brief What one queue family can do.
struct QueueFamilyDescription final
{
    bool     graphics{false};
    bool     compute{false};
    bool     transfer{false};
    bool     present{false};   ///< Relative to the surface we were given.
    uint32_t queueCount{0u};
};

/// @brief Everything the selection policy may know about a candidate.
struct DeviceDescription final
{
    VkPhysicalDevice handle{VK_NULL_HANDLE};  ///< Null in tests.
    std::string      name;
    DeviceType       type{DeviceType::Other};
    ApiVersion       apiVersion;
    uint64_t         deviceLocalBytes{0u};
    uint32_t         subgroupSize{0u};
    SubgroupOps      subgroupOps;
    std::vector<std::string>            extensions;
    std::vector<QueueFamilyDescription> queueFamilies;
};

/// @brief What a device must offer to be usable.
struct DeviceRequirements final
{
    ApiVersion  minimumApiVersion{kApiFloor};
    bool        needsPresent{true};
    bool        needsCompute{false};
    SubgroupOps requiredSubgroupOps;
    std::vector<std::string> requiredExtensions;
};

/// @brief The judgement on one device.
struct DeviceVerdict final
{
    bool        suitable{false};
    int         score{0};        ///< Meaningful only when suitable.
    std::string rejectReason;    ///< Empty when suitable.
    std::optional<uint32_t> queueFamily;  ///< Satisfies every requirement at once.
};

/**
 * @brief   Judges one device.
 * @details Rejection always explains itself: "no suitable GPU found" with no
 *          reason is among the least actionable errors an application can emit.
 *          Scoring, for suitable devices only: discrete beats integrated beats
 *          the rest, and device-local memory breaks ties within a type.
 *
 * @par What must hold
 * A device that fails a requirement is not suitable, is not scored, and its rejectReason says why. The checks come
 * in this order, and the reason names the first that fails: the API version (a Vulkan version, at least the floor),
 * the required extensions, the subgroup operations, then a queue family meeting every demand simultaneously. That
 * last one is the bug this exists to prevent. A suitable device has the first such family in @c queueFamily, and a
 * score.
 */
[[nodiscard]] DeviceVerdict ScoreDevice(const DeviceDescription& device,
                                        const DeviceRequirements& requirements);

/// @brief Index of the best suitable device, or nothing. Ties break by lowest index.
[[nodiscard]] std::optional<size_t>
    SelectBestDevice(const std::vector<DeviceDescription>& devices,
                     const DeviceRequirements& requirements);

/// @brief One line per candidate and its reason, for the failure message.
[[nodiscard]] std::string
    DescribeRejections(const std::vector<DeviceDescription>& devices,
                       const DeviceRequirements& requirements);

/// @brief Fills a DeviceDescription by querying Vulkan.
[[nodiscard]] DeviceDescription DescribePhysicalDevice(VkPhysicalDevice device,
                                                       VkSurfaceKHR surface);

} // namespace FRG::Devices