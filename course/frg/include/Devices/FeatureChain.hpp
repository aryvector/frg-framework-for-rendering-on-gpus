/**
 * @file    FeatureChain.hpp
 * @brief   Building Vulkan pNext chains without getting them wrong.
 * @details FeatureChain links the engine's own feature structures: it refuses a
 *          second node of a type it holds, and clears each node's old pNext, so
 *          neither a duplicate nor a loop through a stale pointer can get in. Your
 *          own structures are kept by AppendExtensionStruct and linked by
 *          LinkExtensionStructs, which allow the few types Vulkan lets repeat.
 *          Design discussion: lessons/06-device-and-features.html
 */
#pragma once

#include <Devices/ApiVersion.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

#include <vulkan/vulkan_core.h>

namespace FRG::Devices
{

/**
 * @brief The common prefix of every extensible Vulkan structure.
 * @note  Real structs are reinterpreted through this. The layout matches
 *        because every Vulkan structure begins with these two members.
 */
struct ChainNode final
{
    uint32_t sType{0u};
    void*    pNext{nullptr};
};

/**
 * @brief   An ordered pNext chain.
 * @warning Does not own the nodes. Vulkan reads them during the create call and
 *          never afterwards, so they normally live on the caller's stack. The
 *          chain must not outlive them.
 */
class FeatureChain final
{
public:
    FeatureChain() = default;

    FeatureChain(const FeatureChain&)            = delete;
    FeatureChain& operator=(const FeatureChain&) = delete;
    FeatureChain(FeatureChain&&) noexcept        = default;
    FeatureChain& operator=(FeatureChain&&) noexcept = default;

    /**
     * @brief   Appends a node.
     * @return  False, changing nothing, if @p node is null or its sType is
     *          already present.
     * @details Accepting null lets callers write
     *          @c Add(wanted ? &features : nullptr) without a branch.
     *          Duplicate sTypes are invalid per the spec and silently accepting
     *          one produces driver-dependent behaviour.
     */
    /**
     * @par What must hold
     * A null @p node, or one whose @c sType is already in the chain, is refused, and nothing changes,
     * not even the previous tail's pNext: changed before the refusal, it would leave the chain in a
     * state the caller did not ask for. An accepted node is the new tail: the previous tail's pNext
     * points at it, and its own pNext is null, whatever it pointed at before.
     */
    bool Add(ChainNode* node);

    /// @brief First node, or null. This goes in the create-info's pNext.
    [[nodiscard]] ChainNode* Head() const noexcept;

    [[nodiscard]] size_t Length() const noexcept;
    [[nodiscard]] bool   Contains(uint32_t sType) const noexcept;

    /// @brief Unlinks every node (each one's pNext set to null) and forgets them. The nodes are not freed: the chain never owned them.
    void Reset() noexcept;

    /**
     * @brief   Detects a cycle in a chain, including one built by hand.
     * @details Optional: no lesson's tests need it, and `TestEngine.bat bonus`
     *          checks it. @ref Add cannot produce a cycle, but a caller who
     *          links nodes directly can — and Vulkan does not return an error
     *          for one, it follows the chain for ever.
     *
     * @par What must hold
     * True when following pNext from @p head comes back to a node already passed; false when it reaches
     * a null pNext, a null @p head included. It must return on a cycle too, not follow it for ever.
     * Tortoise-and-hare or a visited set both do; the chain is short enough that neither cost matters.
     */
    [[nodiscard]] static bool HasCycle(const ChainNode* head) noexcept;

private:
    std::vector<ChainNode*> nodes_;
};

/// @brief Whether a version's feature struct may legally be chained for a device of @p deviceVersion.
/// VkPhysicalDeviceVulkan11Features and VkPhysicalDeviceVulkan12Features were both added in Vulkan 1.2,
/// so both need a 1.2 device; VkPhysicalDeviceVulkan13Features needs 1.3. A version that is not Vulkan
/// (a non-zero variant) can chain none of them.
/// @warning Chaining a struct the device's version does not know breaks the specification's rule that every
///          structure in a pNext chain is defined by a supported core version or an enabled extension. A driver
///          that does not know it must skip it, so what it asks for is silently off.
[[nodiscard]] bool CanChainVulkan11Features(ApiVersion deviceVersion) noexcept;
[[nodiscard]] bool CanChainVulkan12Features(ApiVersion deviceVersion) noexcept;
[[nodiscard]] bool CanChainVulkan13Features(ApiVersion deviceVersion) noexcept;

/**
 * @brief   Appends @p structure — one of yours that extends a create-info — to @p structures, the list
 *          every builder keeps for AddExtensionStruct. A null structure, the same structure twice, or a
 *          second structure of an sType Vulkan allows only once in a chain (every type but the few
 *          MayRepeatInChain names) is a bug: FRG_ASSERT, and the list is left as it was.
 *          The sType is read through VkBaseInStructure: every structure that can extend another begins
 *          with sType and pNext.
 */
void AppendExtensionStruct(std::vector<void*>& structures, void* structure);

/**
 * @brief   Links @p structures into a pNext chain in order — each one's pNext set to the next, the
 *          last one's to @p tail — and returns the first, or @p tail if there are none. What a
 *          create-info's pNext is set to. The structures are modified: their pNext is overwritten.
 */
[[nodiscard]] void* LinkExtensionStructs(const std::vector<void*>& structures, void* tail = nullptr) noexcept;

} // namespace FRG::Devices