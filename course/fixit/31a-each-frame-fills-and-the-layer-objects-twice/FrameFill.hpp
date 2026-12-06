// FrameFill.hpp - a colleague's code. One frame of the fill pass: the set both frames share bound and the dispatch
// recorded, then the frame's own output buffer written into that set, then the submit. "The buffer for a frame is
// only known once the frame's commands are ready, so the set is written last, just before the submit."
#pragma once
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <vulkan/vulkan.h>

inline bool RunFrame(const FRG::Devices::Device& device, VkCommandBuffer cb, VkPipeline pipeline, VkPipelineLayout pipelineLayout,
                     VkDescriptorSet set, VkBuffer output, uint32_t groups)
{
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (vkBeginCommandBuffer(cb, &begin) != VK_SUCCESS) return false;
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipelineLayout, 0u, 1u, &set, 0u, nullptr);
    vkCmdDispatch(cb, groups, 1u, 1u);
    VkMemoryBarrier2 toHost{};                                   // the shader's writes, for the CPU's read (Lesson 26)
    toHost.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
    toHost.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT; toHost.srcAccessMask = VK_ACCESS_2_SHADER_WRITE_BIT;
    toHost.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT; toHost.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
    VkDependencyInfo dep{};
    dep.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO; dep.memoryBarrierCount = 1u; dep.pMemoryBarriers = &toHost;
    vkCmdPipelineBarrier2(cb, &dep);
    if (vkEndCommandBuffer(cb) != VK_SUCCESS) return false;

    FRG::Descriptors::DescriptorWriter writer;                                // the frame's buffer, now that it is known
    writer.WriteBuffer(0u, output, 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(device, set);

    VkSubmitInfo submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO; submit.commandBufferCount = 1u; submit.pCommandBuffers = &cb;
    if (vkQueueSubmit(device.GraphicsQueue().Handle(), 1u, &submit, VK_NULL_HANDLE) != VK_SUCCESS) return false;
    return vkQueueWaitIdle(device.GraphicsQueue().Handle()) == VK_SUCCESS;
}
