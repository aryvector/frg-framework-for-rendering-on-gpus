#include "Pch.hpp"   // the standard library, for this module (frg/src/Descriptors/Pch.hpp)
#include <Descriptors/DescriptorSetLayout.hpp>

#include <Devices/Device.hpp>
#include <Devices/FeatureChain.hpp>
#include <Core/Log.hpp>
#include <Shaders/SpirvReflection.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Shaders;

namespace FRG::Descriptors
{
//@@ step 10
std::vector<PoolRequirement> ComputePoolRequirements(const std::vector<DescriptorBinding>& bindings, uint32_t setCount)
{
    std::vector<PoolRequirement> requirements;
    for (const DescriptorBinding& binding : bindings)
    {
        const uint32_t total = binding.count * setCount;
        if (total == 0u)
            continue;                                           // Vulkan allows no pool size of 0
        auto same = std::find_if(requirements.begin(), requirements.end(),
                                 [&](const PoolRequirement& r) { return r.type == binding.type; });
        if (same != requirements.end())
            same->count += total;                               // one entry per type, not per binding
        else
            requirements.push_back(PoolRequirement{binding.type, total});
    }
    return requirements;
}
//@@ end
//@@ step 11

DescriptorBinding* DescriptorSetLayoutBuilder::Last(std::string_view what)
{
    if (desc_.bindings.empty())
    {
        AssertionFailed("a binding added first", std::string(what) + " called before any AddBinding");
        return nullptr;
    }
    return &desc_.bindings.back();
}

DescriptorSetLayoutBuilder& DescriptorSetLayoutBuilder::AddBinding(uint32_t binding, VkDescriptorType type,
                                                                   VkShaderStageFlags stages, uint32_t count)
{
    DescriptorBinding added;
    added.binding = binding;
    added.type = type;
    added.stages = stages;
    added.count = count;
    desc_.bindings.push_back(std::move(added));
    return *this;
}

DescriptorSetLayoutBuilder& DescriptorSetLayoutBuilder::SetBindingFlags(VkDescriptorBindingFlags flags)
{
    if (DescriptorBinding* last = Last("SetBindingFlags"))
        last->flags = flags;
    return *this;
}

DescriptorSetLayoutBuilder& DescriptorSetLayoutBuilder::SetImmutableSamplers(std::vector<VkSampler> samplers)
{
    if (DescriptorBinding* last = Last("SetImmutableSamplers"))
        last->immutableSamplers = std::move(samplers);
    return *this;
}

DescriptorSetLayoutBuilder& DescriptorSetLayoutBuilder::AddFlags(VkDescriptorSetLayoutCreateFlags flags)
{
    desc_.flags |= flags;
    return *this;
}

DescriptorSetLayoutBuilder& DescriptorSetLayoutBuilder::AddExtensionStruct(void* structure)
{
    AppendExtensionStruct(desc_.extensionStructs, structure);
    return *this;
}

DescriptorSetLayoutBuilder& DescriptorSetLayoutBuilder::SetDebugName(std::string name)
{
    desc_.debugName = std::move(name);
    return *this;
}
//@@ end
//@@ step 12

void AssembleDescriptorSetLayout(const DescriptorSetLayoutDesc& desc, DescriptorSetLayoutAssembly& out)
{
    out.bindings.clear();
    out.bindingFlags.clear();
    bool anyFlags = false;
    for (const DescriptorBinding& b : desc.bindings)
    {
        VkDescriptorSetLayoutBinding binding{};
        binding.binding = b.binding;
        binding.descriptorType = b.type;
        binding.descriptorCount = b.count;
        binding.stageFlags = b.stages;
        binding.pImmutableSamplers = b.immutableSamplers.empty() ? nullptr : b.immutableSamplers.data();
        out.bindings.push_back(binding);
        out.bindingFlags.push_back(b.flags);
        anyFlags = anyFlags || b.flags != 0u;
    }
    void* yours = LinkExtensionStructs(desc.extensionStructs);

    out.flagsInfo = {};
    out.flagsInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO;
    out.flagsInfo.pNext = yours;
    out.flagsInfo.bindingCount = static_cast<uint32_t>(out.bindingFlags.size());   // one entry per binding, or none
    out.flagsInfo.pBindingFlags = out.bindingFlags.data();

    out.info = {};
    out.info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    out.info.pNext = anyFlags ? static_cast<void*>(&out.flagsInfo) : yours;          // the flags structure only when needed
    out.info.flags = desc.flags;
    out.info.bindingCount = static_cast<uint32_t>(out.bindings.size());
    out.info.pBindings = out.bindings.data();
}
//@@ end
//@@ step 13

std::vector<std::string> ValidateDescriptorSetLayout(const DescriptorSetLayoutDesc& desc)
{
    std::vector<std::string> problems;
    uint32_t highest = 0u;
    for (const DescriptorBinding& b : desc.bindings)
        highest = std::max(highest, b.binding);
    for (size_t i = 0; i < desc.bindings.size(); ++i)
    {
        const DescriptorBinding& b = desc.bindings[i];
        const std::string name = "binding " + std::to_string(b.binding);
        for (size_t j = i + 1; j < desc.bindings.size(); ++j)
            if (desc.bindings[j].binding == b.binding)
                problems.push_back(name + " is declared twice (VUID-VkDescriptorSetLayoutCreateInfo-binding-00279)");
        if (!b.immutableSamplers.empty())
        {
            if (b.type != VK_DESCRIPTOR_TYPE_SAMPLER && b.type != VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
                problems.push_back(name + " has immutable samplers but its type takes no sampler: Vulkan would ignore them");
            else if (b.immutableSamplers.size() != b.count)
                problems.push_back(name + " needs one immutable sampler per descriptor, and has " +
                                   std::to_string(b.immutableSamplers.size()) + " for " + std::to_string(b.count) +
                                   " (VUID-VkDescriptorSetLayoutBinding-descriptorType-00282)");
        }
        if ((b.flags & VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT) != 0u && b.binding != highest)
            problems.push_back(name + " has a variable descriptor count but is not the highest-numbered binding "
                                      "(VUID-VkDescriptorSetLayoutBindingFlagsCreateInfo-pBindingFlags-03004)");
        if ((b.flags & VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT) != 0u &&
            (desc.flags & VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT) == 0u)
            problems.push_back(name + " is update-after-bind but the layout lacks UPDATE_AFTER_BIND_POOL "
                                      "(VUID-VkDescriptorSetLayoutCreateInfo-flags-03000)");
    }
    return problems;
}
//@@ end
//@@ step 14

void DescriptorSetLayout::LayoutDeleter::operator()(VkDescriptorSetLayout handle) const noexcept
{
    if (handle != VK_NULL_HANDLE && owner != VK_NULL_HANDLE)
        vkDestroyDescriptorSetLayout(owner, handle, nullptr);
}

VkDescriptorSetLayout DescriptorSetLayout::Handle() const noexcept
{
    return layout_.Get();
}

const std::vector<DescriptorBinding>& DescriptorSetLayout::Bindings() const noexcept
{
    return bindings_;
}

Result<DescriptorSetLayout> DescriptorSetLayoutBuilder::Build(const Device& device) const
{
    if (const auto problems = ValidateDescriptorSetLayout(desc_); !problems.empty())
    {
        std::string all;
        for (const std::string& p : problems)
            all += "\n  " + p;
        Error error(ErrorCode::InvalidArgument, "the descriptor set layout is not valid:" + all);
        LogError() << LogCategory() << error << End();
        return error;
    }
    DescriptorSetLayoutAssembly assembly;                       // lives until vkCreateDescriptorSetLayout has read it
    AssembleDescriptorSetLayout(desc_, assembly);
    VkDescriptorSetLayout handle = VK_NULL_HANDLE;
    if (const VkResult result = vkCreateDescriptorSetLayout(device.Handle(), &assembly.info, nullptr, &handle); result < 0)
    {
        Error error(ErrorCode::VulkanCallFailed, "vkCreateDescriptorSetLayout", result);
        LogError() << LogCategory() << error << End();
        return error;
    }
    DescriptorSetLayout layout;
    layout.layout_ = UniqueHandle<VkDescriptorSetLayout, DescriptorSetLayout::LayoutDeleter>(
        handle, DescriptorSetLayout::LayoutDeleter{device.Handle()});
    layout.bindings_ = desc_.bindings;                          // kept: the allocator counts them, the writer checks them
    device.SetObjectName(VK_OBJECT_TYPE_DESCRIPTOR_SET_LAYOUT, reinterpret_cast<uint64_t>(handle), desc_.debugName);
    return layout;
}
//@@ end
//@@ step 15

DescriptorSetLayoutBuilder& DescriptorSetLayoutBuilder::AddFromReflection(const ReflectionResult& reflection, uint32_t set)
{
    const VkShaderStageFlags stage = ToVulkan(reflection.stage);
    for (const ReflectedBinding& reflected : reflection.bindings)
    {
        if (reflected.set != set)
            continue;
        auto same = std::find_if(desc_.bindings.begin(), desc_.bindings.end(),
                                 [&](const DescriptorBinding& b) { return b.binding == reflected.binding; });
        if (same != desc_.bindings.end())
            same->stages |= stage;                              // another stage declared it first: one binding, both stages
        else
            AddBinding(reflected.binding, reflected.type, stage, reflected.count);
    }
    return *this;
}
//@@ end
//@@ step 17

std::vector<VkDescriptorPoolSize> MakeDescriptorPoolSizes(const DescriptorPoolDesc& desc)
{
    std::vector<VkDescriptorPoolSize> sizes;
    for (const PoolRequirement& perSet : desc.perSet)
    {
        if (perSet.count == 0u)
            continue;
        auto same = std::find_if(sizes.begin(), sizes.end(), [&](const VkDescriptorPoolSize& s) { return s.type == perSet.type; });
        if (same != sizes.end())
            same->descriptorCount += perSet.count * desc.setsPerPool;
        else
            sizes.push_back(VkDescriptorPoolSize{perSet.type, perSet.count * desc.setsPerPool});
    }
    return sizes;
}

DescriptorAllocatorBuilder& DescriptorAllocatorBuilder::SetSetsPerPool(uint32_t sets)
{
    if (sets == 0u)
    {
        AssertionFailed("sets per pool > 0", "a descriptor pool of 0 sets");
        return *this;
    }
    desc_.setsPerPool = sets;
    return *this;
}

DescriptorAllocatorBuilder& DescriptorAllocatorBuilder::SetDescriptorsPerSet(VkDescriptorType type, uint32_t count)
{
    if (!replacedDefaults_)
    {
        desc_.perSet.clear();                                   // the first call replaces the defaults
        replacedDefaults_ = true;
    }
    for (PoolRequirement& r : desc_.perSet)
        if (r.type == type)
        {
            r.count = count;                                    // a type set twice is set, not added
            return *this;
        }
    desc_.perSet.push_back(PoolRequirement{type, count});
    return *this;
}

DescriptorAllocatorBuilder& DescriptorAllocatorBuilder::AddFlags(VkDescriptorPoolCreateFlags flags)
{
    desc_.flags |= flags;
    return *this;
}

DescriptorAllocatorBuilder& DescriptorAllocatorBuilder::AddExtensionStruct(void* structure)
{
    AppendExtensionStruct(desc_.extensionStructs, structure);
    return *this;
}
//@@ end
//@@ step 18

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

void DescriptorAllocator::PoolDeleter::operator()(VkDescriptorPool handle) const noexcept
{
    if (handle != VK_NULL_HANDLE && owner != VK_NULL_HANDLE)
        vkDestroyDescriptorPool(owner, handle, nullptr);
}

Result<DescriptorAllocator> DescriptorAllocator::Create(const Device& device, const DescriptorPoolDesc& desc)
{
    if (desc.setsPerPool == 0u)                                 // every pool would hold nothing, and Vulkan allows no 0
    {
        Error error(ErrorCode::InvalidArgument, "a descriptor pool of 0 sets: setsPerPool must be above 0");
        LogError() << LogCategoryName{"DescriptorAllocator"} << error << End();
        return error;
    }
    DescriptorAllocator allocator;
    allocator.device_ = &device;
    allocator.desc_ = desc;                                     // pools are made when the first set needs one
    return allocator;
}

Result<DescriptorAllocator> DescriptorAllocatorBuilder::Build(const Device& device) const
{
    return DescriptorAllocator::Create(device, desc_);
}

Result<VkDescriptorSet> DescriptorAllocator::Allocate(const DescriptorSetLayout& layout)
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
        ++currentPool_;                                         // full by FRG's own count: the next one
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
    VkDescriptorSetAllocateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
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
//@@ step 19

void DescriptorAllocator::ResetPools()
{
    for (const auto& pool : pools_)
        vkResetDescriptorPool(device_->Handle(), pool.Get(), 0u);
    std::fill(setsInPool_.begin(), setsInPool_.end(), 0u);     // the allocator's counts go back with the pools
    for (auto& used : usedInPool_)
        used.clear();
    currentPool_ = 0u;
}
//@@ end

} // namespace FRG::Descriptors
