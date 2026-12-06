#include "Pch.hpp"   // the standard library, for this module (frg/src/Commands/Pch.hpp)
#include <Commands/ConditionalRendering.hpp>

#include <Devices/Device.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;

namespace FRG::Commands
{

//@@ step 7
ConditionalSupport QueryConditionalRendering(VkPhysicalDevice physical)
{
    ConditionalSupport support;
    uint32_t count = 0u;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, extensions.data());
    for (const VkExtensionProperties& e : extensions)
        if (std::strcmp(e.extensionName, VK_EXT_CONDITIONAL_RENDERING_EXTENSION_NAME) == 0) support.extension = true;
    if (!support.extension) return support;
    VkPhysicalDeviceConditionalRenderingFeaturesEXT conditional{};
    conditional.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CONDITIONAL_RENDERING_FEATURES_EXT;
    VkPhysicalDeviceFeatures2 features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features.pNext = &conditional;
    vkGetPhysicalDeviceFeatures2(physical, &features);
    support.conditionalRendering = conditional.conditionalRendering == VK_TRUE;
    support.inheritedConditionalRendering = conditional.inheritedConditionalRendering == VK_TRUE;
    return support;
}

bool Executes(uint32_t predicate, bool inverted) noexcept
{
    return (predicate != 0u) != inverted;   // the flag turns the test round
}
//@@ end

//@@ step 8
std::vector<std::string> ValidatePredicate(VkBufferUsageFlags usage, VkDeviceSize bufferSize, VkDeviceSize offset,
                                           bool writtenByCopy)
{
    std::vector<std::string> problems;
    if ((usage & VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT) == 0u)
        problems.push_back("the buffer was made without VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT "
                           "(VUID-VkConditionalRenderingBeginInfoEXT-buffer-01982)");
    if (offset % 4u != 0u)
        problems.push_back("an offset of " + std::to_string(offset) + ", not a multiple of 4 "
                           "(VUID-VkConditionalRenderingBeginInfoEXT-offset-01984)");
    if (offset > bufferSize || bufferSize - offset < 4u)   // no 32-bit value fits from the offset
        problems.push_back("an offset of " + std::to_string(offset) + " in a buffer of " + std::to_string(bufferSize) +
                           " bytes: no 32-bit value fits (VUID-VkConditionalRenderingBeginInfoEXT-offset-01983)");
    if (writtenByCopy && (usage & VK_BUFFER_USAGE_TRANSFER_DST_BIT) == 0u)   // RecordPredicateFromOcclusion copies into it
        problems.push_back("the buffer was made without VK_BUFFER_USAGE_TRANSFER_DST_BIT, which a copy into it needs "
                           "(VUID-vkCmdCopyQueryPoolResults-dstBuffer-00825)");
    return problems;
}
//@@ end

//@@ step 9
Result<ConditionalRendering> ConditionalRendering::Load(const Device& device)
{
    ConditionalRendering out;
    out.begin_ = reinterpret_cast<PFN_vkCmdBeginConditionalRenderingEXT>(
        vkGetDeviceProcAddr(device.Handle(), "vkCmdBeginConditionalRenderingEXT"));
    out.end_ = reinterpret_cast<PFN_vkCmdEndConditionalRenderingEXT>(
        vkGetDeviceProcAddr(device.Handle(), "vkCmdEndConditionalRenderingEXT"));
    if (out.begin_ == nullptr || out.end_ == nullptr)
        return Error(ErrorCode::FeatureUnsupported, "the device was made without VK_EXT_conditional_rendering");
    return out;
}

void ConditionalRendering::Begin(VkCommandBuffer cmd, VkBuffer buffer, VkDeviceSize offset, bool inverted) const
{
    if (begin_ == nullptr)
    {
        FRG_ASSERT(begin_ != nullptr, "ConditionalRendering::Begin on an object Load did not make");
        return;   // a call through null would end the program here
    }
    VkConditionalRenderingBeginInfoEXT info{};
    info.sType = VK_STRUCTURE_TYPE_CONDITIONAL_RENDERING_BEGIN_INFO_EXT;
    info.buffer = buffer;
    info.offset = offset;
    info.flags = inverted ? VkConditionalRenderingFlagsEXT(VK_CONDITIONAL_RENDERING_INVERTED_BIT_EXT) : 0u;
    begin_(cmd, &info);
}

void ConditionalRendering::End(VkCommandBuffer cmd) const
{
    if (end_ == nullptr)
    {
        FRG_ASSERT(end_ != nullptr, "ConditionalRendering::End on an object Load did not make");
        return;
    }
    end_(cmd);
}
//@@ end

//@@ step 10
void RecordPredicateFromOcclusion(VkCommandBuffer cmd, VkQueryPool pool, uint32_t query, VkBuffer predicate, VkDeviceSize offset)
{
    // 32 bits, the predicate's size; WAIT: the copy waits on the GPU for the query's result, not the CPU.
    vkCmdCopyQueryPoolResults(cmd, pool, query, 1u, predicate, offset, 4u, VK_QUERY_RESULT_WAIT_BIT);
    VkMemoryBarrier2 barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
    barrier.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
    barrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    barrier.dstStageMask = VK_PIPELINE_STAGE_2_CONDITIONAL_RENDERING_BIT_EXT;
    barrier.dstAccessMask = VK_ACCESS_2_CONDITIONAL_RENDERING_READ_BIT_EXT;
    VkDependencyInfo dependency{};
    dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependency.memoryBarrierCount = 1u;
    dependency.pMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(cmd, &dependency);
}
//@@ end

} // namespace FRG::Commands
