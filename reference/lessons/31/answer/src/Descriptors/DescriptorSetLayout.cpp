#include "Pch.hpp"   // the standard library, for this module (frg/src/Descriptors/Pch.hpp)
#include <Descriptors/DescriptorSetLayout.hpp>

#include <Devices/Device.hpp>

using namespace FRG::Devices;

namespace FRG::Descriptors
{
namespace
{
// Lesson 30's, Step 18: in your file already, above this lesson's functions.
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
//@@ step 10

std::vector<std::string> ValidateDescriptorWrites(const std::vector<DescriptorBinding>& layout,
                                                  const std::vector<PlannedWrite>& writes)
{
    std::vector<std::string> problems;
    uint32_t highest = 0u;
    for (const DescriptorBinding& b : layout)
        highest = std::max(highest, b.binding);
    // A SAMPLER binding with immutable samplers holds its samplers from allocation, and may not be written (02752).
    const auto fixedSamplers = [](const DescriptorBinding& b) {
        return b.type == VK_DESCRIPTOR_TYPE_SAMPLER && !b.immutableSamplers.empty();
    };
    // How many descriptors the bindings after this one hold, one of count 0 holding none: Vulkan carries the rest of a
    // write into them (Step 4), and a write that runs past them all has nowhere to go (00321).
    const auto roomAfter = [&](uint32_t binding) {
        uint64_t room = 0u;
        for (const DescriptorBinding& b : layout)
            if (b.binding > binding)
                room += b.count;
        return room;
    };
    std::map<uint32_t, std::vector<std::pair<uint64_t, uint64_t>>> written;   // binding -> [first, end) of each write
    for (const PlannedWrite& w : writes)
    {
        const std::string name = "binding " + std::to_string(w.binding);
        const auto found = std::find_if(layout.begin(), layout.end(),
                                        [&](const DescriptorBinding& b) { return b.binding == w.binding; });
        if (found == layout.end() || found->count == 0u)
        {
            const char* vuid = layout.empty()          ? " (VUID-VkWriteDescriptorSet-dstBinding-10009)"
                               : w.binding > highest   ? " (VUID-VkWriteDescriptorSet-dstBinding-00315)"
                                                       : " (VUID-VkWriteDescriptorSet-dstBinding-00316)";
            problems.push_back("a write to " + name + ", which the set layout does not declare" +
                               (found == layout.end() ? "" : " with any descriptors") + vuid);
            continue;                                         // kept out of `written`: it wrote nothing that counts
        }
        if (w.count == 0u)
        {
            problems.push_back("a write to " + name + " of no descriptors (VUID-VkWriteDescriptorSet-descriptorCount-arraylength)");
            continue;
        }
        if (found->type != w.type)
            problems.push_back(name + " is a " + DescriptorTypeName(found->type) + " in the set layout, and the write a " +
                               DescriptorTypeName(w.type) + " (VUID-VkWriteDescriptorSet-descriptorType-00319)");
        if (fixedSamplers(*found) && w.type == VK_DESCRIPTOR_TYPE_SAMPLER)
            problems.push_back(name + " has immutable samplers, which a write may not replace "
                               "(VUID-VkWriteDescriptorSet-descriptorType-02752)");
        const uint64_t first = w.arrayElement;
        const uint64_t end = first + w.count;                  // 64 bits: element plus count cannot wrap
        if (end > found->count)
            problems.push_back("the write of elements " + std::to_string(first) + " to " + std::to_string(end - 1u) + " of " +
                               name + " runs past its " + std::to_string(found->count) + ": one write, one binding" +
                               (end - found->count <= roomAfter(w.binding)
                                    ? " (Vulkan would carry the rest into the bindings after it, if they match)"
                                    : " (VUID-VkWriteDescriptorSet-dstArrayElement-00321)"));
        for (const auto& [otherFirst, otherEnd] : written[w.binding])
            if (first < otherEnd && otherFirst < end)
            {
                problems.push_back(name + " has elements written twice: the second write wins");
                break;
            }
        written[w.binding].emplace_back(first, end);
    }
    for (const DescriptorBinding& b : layout)
    {
        if (b.count == 0u || (b.flags & VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT) != 0u || fixedSamplers(b))
            continue;                                          // nothing to write, allowed gaps, or filled at allocation
        auto ranges = written[b.binding];
        std::sort(ranges.begin(), ranges.end());
        uint64_t covered = 0u, missing = 0u, firstMissing = b.count;   // walk [0, count) along the sorted ranges
        for (const auto& [rangeFirst, rangeEnd] : ranges)
        {
            if (rangeFirst > covered)
            {
                missing += std::min<uint64_t>(rangeFirst, b.count) - covered;
                firstMissing = std::min(firstMissing, covered);
            }
            covered = std::max(covered, std::min<uint64_t>(rangeEnd, b.count));
            if (covered >= b.count)
                break;
        }
        if (covered < b.count)
        {
            missing += b.count - covered;
            firstMissing = std::min(firstMissing, covered);
        }
        if (missing == b.count)
            problems.push_back("binding " + std::to_string(b.binding) +
                               " is never written: a dispatch or draw whose shader uses it is invalid "
                               "(VUID-vkCmdDispatch-None-08114, for a dispatch)");
        else if (missing != 0u)
            problems.push_back("binding " + std::to_string(b.binding) + " has " + std::to_string(missing) + " of its " +
                               std::to_string(b.count) + " elements never written, the first at element " +
                               std::to_string(firstMissing) + ": a shader that uses the array uses them all, unless the "
                               "binding is PARTIALLY_BOUND");
    }
    return problems;
}
//@@ end
//@@ step 11

DescriptorWriter& DescriptorWriter::WriteImages(uint32_t binding, std::span<const VkDescriptorImageInfo> images,
                                                VkDescriptorType type, uint32_t firstElement)
{
    writes_.push_back(PendingWrite{binding, type, firstElement, static_cast<uint32_t>(images.size()), Kind::Image,
                                   imageInfos_.size()});
    imageInfos_.insert(imageInfos_.end(), images.begin(), images.end());     // copied: the caller's span may go
    return *this;
}

DescriptorWriter& DescriptorWriter::WriteImage(uint32_t binding, VkImageView view, VkSampler sampler, VkImageLayout layout,
                                               VkDescriptorType type, uint32_t arrayElement)
{
    const VkDescriptorImageInfo info{sampler, view, layout};
    return WriteImages(binding, std::span<const VkDescriptorImageInfo>(&info, 1u), type, arrayElement);
}

DescriptorWriter& DescriptorWriter::WriteBuffers(uint32_t binding, std::span<const VkDescriptorBufferInfo> buffers,
                                                 VkDescriptorType type, uint32_t firstElement)
{
    writes_.push_back(PendingWrite{binding, type, firstElement, static_cast<uint32_t>(buffers.size()), Kind::Buffer,
                                   bufferInfos_.size()});
    bufferInfos_.insert(bufferInfos_.end(), buffers.begin(), buffers.end());
    return *this;
}

DescriptorWriter& DescriptorWriter::WriteBuffer(uint32_t binding, VkBuffer buffer, VkDeviceSize offset, VkDeviceSize range,
                                                VkDescriptorType type, uint32_t arrayElement)
{
    const VkDescriptorBufferInfo info{buffer, offset, range};
    return WriteBuffers(binding, std::span<const VkDescriptorBufferInfo>(&info, 1u), type, arrayElement);
}

DescriptorWriter& DescriptorWriter::WriteTexelBuffer(uint32_t binding, VkBufferView view, VkDescriptorType type,
                                                     uint32_t arrayElement)
{
    writes_.push_back(PendingWrite{binding, type, arrayElement, 1u, Kind::TexelBuffer, texelViews_.size()});
    texelViews_.push_back(view);
    return *this;
}

DescriptorWriter& DescriptorWriter::WriteAccelerationStructure(uint32_t binding, VkAccelerationStructureKHR structure,
                                                               uint32_t arrayElement)
{
    writes_.push_back(PendingWrite{binding, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, arrayElement, 1u,
                                   Kind::AccelerationStructure, structures_.size()});
    structures_.push_back(structure);
    return *this;
}

std::vector<VkWriteDescriptorSet> DescriptorWriter::MakeWrites(VkDescriptorSet set) const &
{
    size_t structureCount = 0u;
    for (const PendingWrite& w : writes_)
        structureCount += w.kind == Kind::AccelerationStructure ? 1u : 0u;
    structureWrites_.assign(structureCount, VkWriteDescriptorSetAccelerationStructureKHR{});   // sized before any pointer into it
    std::vector<VkWriteDescriptorSet> out;
    out.reserve(writes_.size());
    size_t nextStructure = 0u;
    for (const PendingWrite& w : writes_)
    {
        VkWriteDescriptorSet write{};
        write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet = set;
        write.dstBinding = w.binding;
        write.dstArrayElement = w.arrayElement;
        write.descriptorCount = w.count;
        write.descriptorType = w.type;
        switch (w.kind)
        {
        case Kind::Image:       write.pImageInfo = imageInfos_.data() + w.first; break;
        case Kind::Buffer:      write.pBufferInfo = bufferInfos_.data() + w.first; break;
        case Kind::TexelBuffer: write.pTexelBufferView = texelViews_.data() + w.first; break;
        case Kind::AccelerationStructure:
        {
            VkWriteDescriptorSetAccelerationStructureKHR& s = structureWrites_[nextStructure++];
            s.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR;
            s.accelerationStructureCount = 1u;
            s.pAccelerationStructures = structures_.data() + w.first;
            write.pNext = &s;                                    // the structure rides in pNext, not in a pointer of its own
            break;
        }
        }
        out.push_back(write);
    }
    return out;
}
//@@ end
//@@ step 12

std::vector<PlannedWrite> DescriptorWriter::Planned() const
{
    std::vector<PlannedWrite> planned;
    planned.reserve(writes_.size());
    for (const PendingWrite& w : writes_)
        planned.push_back(PlannedWrite{w.binding, w.type, w.count, w.arrayElement});
    return planned;
}

DescriptorWriter& DescriptorWriter::Reset() noexcept
{
    imageInfos_.clear();
    bufferInfos_.clear();
    texelViews_.clear();
    structures_.clear();
    structureWrites_.clear();
    writes_.clear();
    return *this;
}
//@@ end
//@@ step 13

void DescriptorWriter::Update(const Device& device, VkDescriptorSet set)
{
    const std::vector<VkWriteDescriptorSet> writes = MakeWrites(set);
    vkUpdateDescriptorSets(device.Handle(), static_cast<uint32_t>(writes.size()), writes.data(), 0u, nullptr);
}
//@@ end

} // namespace FRG::Descriptors
