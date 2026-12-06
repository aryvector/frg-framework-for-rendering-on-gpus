#include "Pch.hpp"   // the standard library, for this module (frg/src/Rasterizer/Pch.hpp)
#include <Rasterizer/TransformFeedback.hpp>

#include <Devices/Device.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;

namespace FRG::Rasterizer
{

//@@ step 9
TransformFeedbackSupport QueryTransformFeedback(VkPhysicalDevice physical)
{
    TransformFeedbackSupport support;
    uint32_t count = 0u;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, extensions.data());
    for (const VkExtensionProperties& e : extensions)
        if (std::strcmp(e.extensionName, VK_EXT_TRANSFORM_FEEDBACK_EXTENSION_NAME) == 0) support.extension = true;
    if (!support.extension) return support;
    VkPhysicalDeviceTransformFeedbackFeaturesEXT features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_FEATURES_EXT;
    VkPhysicalDeviceFeatures2 features2{};
    features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features2.pNext = &features;
    vkGetPhysicalDeviceFeatures2(physical, &features2);
    VkPhysicalDeviceTransformFeedbackPropertiesEXT properties{};
    properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_PROPERTIES_EXT;
    VkPhysicalDeviceProperties2 properties2{};
    properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    properties2.pNext = &properties;
    vkGetPhysicalDeviceProperties2(physical, &properties2);
    support.transformFeedback = features.transformFeedback == VK_TRUE;
    support.geometryStreams = features.geometryStreams == VK_TRUE;
    support.maxBuffers = properties.maxTransformFeedbackBuffers;
    support.maxBufferSize = properties.maxTransformFeedbackBufferSize;
    support.maxBufferDataStride = properties.maxTransformFeedbackBufferDataStride;
    support.queries = properties.transformFeedbackQueries == VK_TRUE;
    support.draw = properties.transformFeedbackDraw == VK_TRUE;
    return support;
}
//@@ end

//@@ step 10
uint32_t CapturedVerticesPerPrimitive(VkPrimitiveTopology topology) noexcept
{
    switch (topology)
    {
        case VK_PRIMITIVE_TOPOLOGY_POINT_LIST: return 1u;
        case VK_PRIMITIVE_TOPOLOGY_LINE_LIST:
        case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP: return 2u;
        case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST:
        case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP:
        case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN: return 3u;
        default: return 0u;                                    // adjacency and patches: not captured here
    }
}

VkDeviceSize CapturedBytes(VkPrimitiveTopology topology, uint32_t vertexCount, uint32_t stride) noexcept
{
    // Lesson 22's count of the primitives; each written whole, as 1, 2 or 3 vertices, whatever it shared in the draw
    return VkDeviceSize(PrimitiveCount(topology, vertexCount)) * CapturedVerticesPerPrimitive(topology) * stride;
}

uint32_t PrimitivesThatFit(VkPrimitiveTopology topology, VkDeviceSize room, uint32_t stride) noexcept
{
    const VkDeviceSize primitiveBytes = VkDeviceSize(CapturedVerticesPerPrimitive(topology)) * stride;
    if (primitiveBytes == 0u) return 0u;
    const VkDeviceSize fit = room / primitiveBytes;                // whole primitives only
    return fit > 0xFFFFFFFFu ? 0xFFFFFFFFu : uint32_t(fit);
}

uint32_t ByteCountVertices(uint32_t counterValue, uint32_t counterOffset, uint32_t vertexStride) noexcept
{
    if (vertexStride == 0u || counterOffset >= counterValue) return 0u;   // max(0, ...) before the division
    return (counterValue - counterOffset) / vertexStride;
}
//@@ end

//@@ step 11
std::vector<std::string> ValidateCaptureBuffer(const TransformFeedbackSupport& support, uint32_t binding,
                                               VkBufferUsageFlags usage, VkDeviceSize bufferSize, VkDeviceSize offset,
                                               VkDeviceSize size)
{
    std::vector<std::string> problems;
    if (binding >= support.maxBuffers)
        problems.push_back("binding " + std::to_string(binding) + ", with maxTransformFeedbackBuffers " +
                           std::to_string(support.maxBuffers) + " (VUID-vkCmdBindTransformFeedbackBuffersEXT-firstBinding-02356)");
    if ((usage & VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT) == 0u)
        problems.push_back("the buffer was made without VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT "
                           "(VUID-vkCmdBindTransformFeedbackBuffersEXT-pBuffers-02360)");
    if (offset % 4u != 0u)
        problems.push_back("an offset of " + std::to_string(offset) + ", not a multiple of 4 "
                           "(VUID-vkCmdBindTransformFeedbackBuffersEXT-pOffsets-02359)");
    if (offset >= bufferSize)
        problems.push_back("an offset of " + std::to_string(offset) + " in a buffer of " + std::to_string(bufferSize) +
                           " bytes (VUID-vkCmdBindTransformFeedbackBuffersEXT-pOffsets-02358)");
    if (size != VK_WHOLE_SIZE && size > bufferSize)
        problems.push_back("a size of " + std::to_string(size) + " in a buffer of " + std::to_string(bufferSize) +
                           " bytes (VUID-vkCmdBindTransformFeedbackBuffersEXT-pSizes-02362)");
    else if (size != VK_WHOLE_SIZE && (offset > bufferSize || size > bufferSize - offset))   // offset + size, without wrapping
        problems.push_back("a size of " + std::to_string(size) + " from offset " + std::to_string(offset) +
                           " runs past the buffer's " + std::to_string(bufferSize) +
                           " bytes (VUID-vkCmdBindTransformFeedbackBuffersEXT-pOffsets-02363)");
    return problems;
}
//@@ end

//@@ step 12
Result<TransformFeedback> TransformFeedback::Load(const Device& device)
{
    TransformFeedback out;
    const VkDevice d = device.Handle();
    out.bind_ = reinterpret_cast<PFN_vkCmdBindTransformFeedbackBuffersEXT>(vkGetDeviceProcAddr(d, "vkCmdBindTransformFeedbackBuffersEXT"));
    out.begin_ = reinterpret_cast<PFN_vkCmdBeginTransformFeedbackEXT>(vkGetDeviceProcAddr(d, "vkCmdBeginTransformFeedbackEXT"));
    out.end_ = reinterpret_cast<PFN_vkCmdEndTransformFeedbackEXT>(vkGetDeviceProcAddr(d, "vkCmdEndTransformFeedbackEXT"));
    out.beginQuery_ = reinterpret_cast<PFN_vkCmdBeginQueryIndexedEXT>(vkGetDeviceProcAddr(d, "vkCmdBeginQueryIndexedEXT"));
    out.endQuery_ = reinterpret_cast<PFN_vkCmdEndQueryIndexedEXT>(vkGetDeviceProcAddr(d, "vkCmdEndQueryIndexedEXT"));
    out.drawByteCount_ = reinterpret_cast<PFN_vkCmdDrawIndirectByteCountEXT>(vkGetDeviceProcAddr(d, "vkCmdDrawIndirectByteCountEXT"));
    if (!out.bind_ || !out.begin_ || !out.end_ || !out.beginQuery_ || !out.endQuery_ || !out.drawByteCount_)
        return Error(ErrorCode::FeatureUnsupported, "the device was made without VK_EXT_transform_feedback");
    return out;
}

void TransformFeedback::Bind(VkCommandBuffer cmd, uint32_t binding, VkBuffer buffer, VkDeviceSize offset,
                             VkDeviceSize size) const
{
    bind_(cmd, binding, 1u, &buffer, &offset, &size);
}

void TransformFeedback::Begin(VkCommandBuffer cmd, VkBuffer resumeFrom, VkDeviceSize resumeOffset) const
{
    if (resumeFrom == VK_NULL_HANDLE) begin_(cmd, 0u, 0u, nullptr, nullptr);   // binding 0 starts at its offset
    else begin_(cmd, 0u, 1u, &resumeFrom, &resumeOffset);                    // binding 0 continues from the counter
}

void TransformFeedback::End(VkCommandBuffer cmd, VkBuffer counter, VkDeviceSize counterOffset) const
{
    if (counter == VK_NULL_HANDLE) end_(cmd, 0u, 0u, nullptr, nullptr);
    else end_(cmd, 0u, 1u, &counter, &counterOffset);
}

void TransformFeedback::BeginQuery(VkCommandBuffer cmd, VkQueryPool pool, uint32_t query, uint32_t stream) const
{
    beginQuery_(cmd, pool, query, 0u, stream);
}

void TransformFeedback::EndQuery(VkCommandBuffer cmd, VkQueryPool pool, uint32_t query, uint32_t stream) const
{
    endQuery_(cmd, pool, query, stream);
}

void TransformFeedback::DrawByteCount(VkCommandBuffer cmd, VkBuffer counter, VkDeviceSize counterOffset,
                                      uint32_t vertexStride, uint32_t bytesBefore) const
{
    drawByteCount_(cmd, 1u, 0u, counter, counterOffset, bytesBefore, vertexStride);
}
//@@ end

//@@ step 13
void RecordCaptureBarrier(VkCommandBuffer cmd)
{
    VkMemoryBarrier2 barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
    barrier.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFORM_FEEDBACK_BIT_EXT;
    barrier.srcAccessMask = VK_ACCESS_2_TRANSFORM_FEEDBACK_WRITE_BIT_EXT | VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_WRITE_BIT_EXT;
    barrier.dstStageMask = VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT | VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT |
                           VK_PIPELINE_STAGE_2_TRANSFORM_FEEDBACK_BIT_EXT | VK_PIPELINE_STAGE_2_HOST_BIT;
    barrier.dstAccessMask = VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT |
                            VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_READ_BIT_EXT |
                            VK_ACCESS_2_TRANSFORM_FEEDBACK_WRITE_BIT_EXT | VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_WRITE_BIT_EXT |
                            VK_ACCESS_2_HOST_READ_BIT;
    VkDependencyInfo dependency{};
    dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependency.memoryBarrierCount = 1u;
    dependency.pMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(cmd, &dependency);
}
//@@ end

} // namespace FRG::Rasterizer
