#include "Pch.hpp"   // the standard library, for this module (frg/src/Descriptors/Pch.hpp)
#include <Descriptors/BindlessTable.hpp>

#include <Devices/Device.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;

namespace FRG::Descriptors
{

//@@ step 8
VkDescriptorBindingFlags RequiredBindingFlags() noexcept
{
    return VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT                 // slots nobody has written yet
         | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT               // Add while a frame that binds the table is recorded
         | VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT     // Add while a frame that binds it is in flight
         | VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT;      // the size chosen when the set is allocated
}

std::vector<WriteRun> GroupWrites(std::vector<BindlessUpdate> updates)
{
    std::vector<WriteRun> runs;
    if (updates.empty())
        return runs;
    std::sort(updates.begin(), updates.end(),
              [](const BindlessUpdate& a, const BindlessUpdate& b) { return a.index < b.index; });
    WriteRun run{updates.front().index, 1u};
    for (size_t i = 1; i < updates.size(); ++i)
    {
        const uint32_t index = updates[i].index;
        if (index == run.firstIndex + run.count - 1u)    // the same slot again: the run does not grow
            continue;
        if (index == run.firstIndex + run.count)         // the next slot: the run grows by one
        {
            ++run.count;
            continue;
        }
        runs.push_back(run);                             // a gap: this run ends, a new one starts
        run = WriteRun{index, 1u};
    }
    runs.push_back(run);
    return runs;
}
//@@ end

//@@ step 10
std::string MissingDescriptorIndexing(const VkPhysicalDeviceVulkan12Features& enabled)
{
    const std::pair<VkBool32, const char*> needed[] = {   // the order of the header, which the message keeps
        {enabled.runtimeDescriptorArray, "runtimeDescriptorArray"},
        {enabled.descriptorBindingPartiallyBound, "descriptorBindingPartiallyBound"},
        {enabled.descriptorBindingSampledImageUpdateAfterBind, "descriptorBindingSampledImageUpdateAfterBind"},
        {enabled.descriptorBindingUpdateUnusedWhilePending, "descriptorBindingUpdateUnusedWhilePending"},
        {enabled.descriptorBindingVariableDescriptorCount, "descriptorBindingVariableDescriptorCount"},
        {enabled.shaderSampledImageArrayNonUniformIndexing, "shaderSampledImageArrayNonUniformIndexing"},
    };
    std::string missing;
    for (const auto& [on, name] : needed)
        if (on != VK_TRUE) missing += (missing.empty() ? "" : ", ") + std::string(name);
    return missing;
}

Result<BindlessTable> BindlessTable::Create(const Device& device, uint32_t capacity, uint32_t framesInFlight)
{
    const auto fail = [](Error error) {
        LogError() << LogCategoryName{"Bindless"} << error << End();
        return error;
    };
    // What the device was made with, however it was asked for: DeviceBuilder's setter or a DeviceFeatureSet.
    const std::string missing = MissingDescriptorIndexing(device.EnabledVulkan12Features());
    if (!missing.empty())
        return fail(Error(ErrorCode::FeatureUnsupported, "a bindless table needs descriptor indexing; the device was made without " +
                                                             missing + ": DeviceFeatureSet::DescriptorIndexing(), or DeviceBuilder::SetDescriptorIndexing(true)"));
    if (capacity == 0u)
        return fail(Error(ErrorCode::InvalidArgument, "a bindless table of capacity 0"));
    BindlessTable table;
    table.device_ = device.Handle();
    table.capacity_ = capacity;
    table.slots_ = BindlessIndexAllocator{capacity, framesInFlight};
    auto layout = DescriptorSetLayoutBuilder()
                      .AddBinding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_ALL, capacity)
                      .SetBindingFlags(RequiredBindingFlags())
                      .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT)
                      .Build(device);
    if (!layout)
        return layout.GetError();                        // Build has logged it
    table.layout_ = std::move(layout).Value();
    auto sets = DescriptorAllocatorBuilder()
                    .SetSetsPerPool(1u)
                    .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, capacity)
                    .AddFlags(VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT)
                    .Build(device);
    if (!sets)
        return sets.GetError();
    table.sets_.emplace(std::move(sets).Value());
    auto set = table.sets_->Allocate(table.layout_, capacity);
    if (!set)
        return set.GetError();                           // Allocate has logged it
    table.set_ = *set;
    return table;
}

VkDescriptorSet BindlessTable::Handle() const noexcept
{
    return set_;
}

VkDescriptorSetLayout BindlessTable::Layout() const noexcept
{
    return layout_.Handle();
}

uint32_t BindlessTable::Capacity() const noexcept
{
    return capacity_;
}
//@@ end

//@@ step 11
Result<uint32_t> BindlessTable::Add(VkImageView view, VkSampler sampler)
{
    const std::optional<uint32_t> index = slots_.Acquire();
    if (!index)
    {
        Error error(ErrorCode::OutOfMemory, "the bindless table is full: " + std::to_string(capacity_) + " slots, " +
                                                std::to_string(slots_.InUse()) + " in use and " + std::to_string(slots_.Pending()) +
                                                " removed and waiting for the frames in flight");
        LogError() << LogCategoryName{"Bindless"} << error << End();
        return error;
    }
    const VkDescriptorImageInfo image{sampler, view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet write{};
    write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet = set_;
    write.dstBinding = 0u;
    write.dstArrayElement = *index;                      // the slot is the array element
    write.descriptorCount = 1u;
    write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.pImageInfo = &image;
    vkUpdateDescriptorSets(device_, 1u, &write, 0u, nullptr);
    return *index;
}

bool BindlessTable::Remove(uint32_t index)
{
    return slots_.Release(index);                        // the descriptor stays until the slot is given out again
}

void BindlessTable::EndFrame()
{
    slots_.EndFrame();
}

uint32_t BindlessTable::Used() const noexcept
{
    return slots_.InUse();
}

uint32_t BindlessTable::Pending() const noexcept
{
    return slots_.Pending();
}
//@@ end

} // namespace FRG::Descriptors
