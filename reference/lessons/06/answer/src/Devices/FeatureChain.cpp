#include "Pch.hpp"   // the standard library, for this module (frg/src/Devices/Pch.hpp)
#include <Devices/FeatureChain.hpp>
#include <Core/Log.hpp>
#include <Core/VkNames.hpp>

using namespace FRG::Core;

namespace FRG::Devices
{
//@@ step 12
bool FeatureChain::Contains(uint32_t sType) const noexcept
{
    for (const ChainNode* node : nodes_)
        if (node->sType == sType)
            return true;
    return false;
}

bool FeatureChain::Add(ChainNode* node)
{
    if (!node)
        return false;                     // nothing to add: allowed, and nothing changes
    if (Contains(node->sType))
        return false;                     // checked before anything is touched
    node->pNext = nullptr;                // whatever it pointed at before, it now ends the chain
    if (!nodes_.empty())
        nodes_.back()->pNext = node;
    nodes_.push_back(node);
    return true;
}

ChainNode* FeatureChain::Head() const noexcept
{
    return nodes_.empty() ? nullptr : nodes_.front();
}

size_t FeatureChain::Length() const noexcept
{
    return nodes_.size();
}

void FeatureChain::Reset() noexcept
{
    for (ChainNode* node : nodes_)
        node->pNext = nullptr;            // unlink first: the nodes outlive the chain
    nodes_.clear();
}
//@@ end

//@@ step 13
bool CanChainVulkan11Features(ApiVersion deviceVersion) noexcept
{
    return deviceVersion.IsVulkan() && deviceVersion >= ApiVersion{1u, 2u};   // this structure came with Vulkan 1.2
}

bool CanChainVulkan12Features(ApiVersion deviceVersion) noexcept
{
    return deviceVersion.IsVulkan() && deviceVersion >= ApiVersion{1u, 2u};
}

bool CanChainVulkan13Features(ApiVersion deviceVersion) noexcept
{
    return deviceVersion.IsVulkan() && deviceVersion >= ApiVersion{1u, 3u};
}
//@@ end

//@@ step 14
void AppendExtensionStruct(std::vector<void*>& structures, void* structure)
{
    if (!structure)
    {
        AssertionFailed("structure != nullptr", "AddExtensionStruct was given a null structure");
        return;
    }
    const VkStructureType type = static_cast<const VkBaseInStructure*>(structure)->sType;
    for (void* added : structures)
    {
        if (added == structure)
        {
            AssertionFailed("unique sType", "the same structure was added twice");
            return;
        }
        // Only a few types may appear twice in one chain (MayRepeatInChain, from the Vulkan registry).
        if (static_cast<const VkBaseInStructure*>(added)->sType == type && !MayRepeatInChain(type))
        {
            AssertionFailed("unique sType", "a structure of type VK_STRUCTURE_TYPE " + std::to_string(int(type)) +
                                                " is already in the chain, and Vulkan allows that type only once");
            return;
        }
    }
    structures.push_back(structure);
}

void* LinkExtensionStructs(const std::vector<void*>& structures, void* tail) noexcept
{
    // From the last to the first: each one's pNext is the one after it, and the last one's is tail.
    void* next = tail;
    for (size_t i = structures.size(); i-- > 0;)
    {
        static_cast<VkBaseOutStructure*>(structures[i])->pNext = static_cast<VkBaseOutStructure*>(next);
        next = structures[i];
    }
    return next;                          // the first structure, or tail if there were none
}
//@@ end
} // namespace FRG::Devices
