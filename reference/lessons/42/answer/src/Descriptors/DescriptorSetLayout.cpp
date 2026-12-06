#include "Pch.hpp"   // the standard library, for this module (frg/src/Descriptors/Pch.hpp)
#include <Descriptors/DescriptorSetLayout.hpp>

#include <Devices/Device.hpp>
#include <Devices/FeatureChain.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;

namespace FRG::Descriptors
{

// Lesson 30's DescriptorTypeName, in your file's unnamed namespace already.
namespace
{
// A descriptor type's name, for messages: the common ones by name, any other by its number.
std::string DescriptorTypeName(VkDescriptorType type)
{
    switch (type)
    {
    case VK_DESCRIPTOR_TYPE_SAMPLER:                return "sampler";
    case VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER: return "combined image sampler";
    case VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE:          return "sampled image";
    case VK_DESCRIPTOR_TYPE_STORAGE_IMAGE:          return "storage image";
    case VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER:         return "uniform buffer";
    case VK_DESCRIPTOR_TYPE_STORAGE_BUFFER:         return "storage buffer";
    case VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC: return "dynamic uniform buffer";
    case VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC: return "dynamic storage buffer";
    default:                                        return "descriptor type " + std::to_string(static_cast<int>(type));
    }
}
} // namespace

// Lesson 30's Allocate(layout) comes before this in your file.

//@@ step 9
Result<VkDescriptorSet> DescriptorAllocator::Allocate(const DescriptorSetLayout& layout, uint32_t variableCount)
{
    const auto fail = [](Error error) {
        LogError() << LogCategoryName{"DescriptorAllocator"} << error << End();
        return error;
    };
    std::map<VkDescriptorType, uint32_t> need;                  // what one set of this layout takes, by type
    for (const DescriptorBinding& b : layout.Bindings())
        need[b.type] += b.count;
    std::map<VkDescriptorType, uint32_t> budget;                // what one pool holds, by type
    for (const VkDescriptorPoolSize& size : MakeDescriptorPoolSizes(desc_))
        budget[size.type] += size.descriptorCount;
    for (const auto& [type, count] : need)
        if (count > budget[type])                               // no pool of this description could ever hold it
            return fail(Error(ErrorCode::OutOfMemory, "one set of this layout needs " + std::to_string(count) + " " +
                              DescriptorTypeName(type) + " descriptors, and a pool holds " + std::to_string(budget[type]) +
                              ": raise it with DescriptorAllocatorBuilder::SetDescriptorsPerSet"));
    const auto fits = [&](size_t pool) {
        if (setsInPool_[pool] + 1u > desc_.setsPerPool)
            return false;
        for (const auto& [type, count] : need)
        {
            const auto used = usedInPool_[pool].find(type);
            if ((used == usedInPool_[pool].end() ? 0u : used->second) + count > budget[type])
                return false;
        }
        return true;
    };
    while (currentPool_ < pools_.size() && !fits(currentPool_))
        ++currentPool_;                                         // full by the engine's own count: the next one
    if (currentPool_ == pools_.size())
    {
        const std::vector<VkDescriptorPoolSize> sizes = MakeDescriptorPoolSizes(desc_);
        VkDescriptorPoolCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        info.pNext = LinkExtensionStructs(desc_.extensionStructs);
        info.flags = desc_.flags;
        info.maxSets = desc_.setsPerPool;
        info.poolSizeCount = static_cast<uint32_t>(sizes.size());
        info.pPoolSizes = sizes.data();
        VkDescriptorPool pool = VK_NULL_HANDLE;
        if (const VkResult result = vkCreateDescriptorPool(device_->Handle(), &info, nullptr, &pool); result < 0)
            return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateDescriptorPool", result));
        pools_.emplace_back(pool, PoolDeleter{device_->Handle()});
        setsInPool_.push_back(0u);
        usedInPool_.emplace_back();
        LogDebug() << LogCategoryName{"DescriptorAllocator"} << "Descriptor pool " << static_cast<uint64_t>(pools_.size())
                   << " created: " << desc_.setsPerPool << " sets" << End();
    }
    const VkDescriptorSetLayout handle = layout.Handle();
    VkDescriptorSetVariableDescriptorCountAllocateInfo variable{};   // the variable binding's size: lives until the call returns
    variable.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_VARIABLE_DESCRIPTOR_COUNT_ALLOCATE_INFO;
    variable.descriptorSetCount = 1u;
    variable.pDescriptorCounts = &variableCount;
    VkDescriptorSetAllocateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    info.pNext = variableCount != 0u ? &variable : nullptr;      // 0: no variable binding, nothing to chain
    info.descriptorPool = pools_[currentPool_].Get();
    info.descriptorSetCount = 1u;
    info.pSetLayouts = &handle;
    VkDescriptorSet set = VK_NULL_HANDLE;
    if (const VkResult result = vkAllocateDescriptorSets(device_->Handle(), &info, &set); result < 0)
        return fail(Error(ErrorCode::VulkanCallFailed, "vkAllocateDescriptorSets", result));
    ++setsInPool_[currentPool_];
    for (const auto& [type, count] : need)
        usedInPool_[currentPool_][type] += count;
    return set;
}
//@@ end

} // namespace FRG::Descriptors
