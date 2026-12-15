/**
 * @file    TransformFeedback.hpp
 * @brief   Vertices captured into buffers as the GPU makes them (VK_EXT_transform_feedback): what the device supports,
 *          how many vertices and bytes a draw writes, the rules of a capture buffer, the extension's commands, and a
 *          capture drawn again by its own byte count.
 * @details Design discussion: lessons/87-transform-feedback.html
 *
 *          Between vkCmdBeginTransformFeedbackEXT and its end, inside a rendering, every whole primitive drawn writes
 *          the outputs its shader marks with xfb_buffer and xfb_offset into the buffer bound at that binding. Strips and
 *          fans are written as separate primitives: "Individual lines or triangles of a strip or fan primitive will be
 *          extracted and recorded separately." Only whole primitives are written: "Incomplete primitives are not
 *          recorded", and a primitive that does not fit is not written at all (Lesson 87, Step 3). Which of a primitive's
 *          vertices is written first is the implementation's to choose, the winding kept ("all subsequent vertices for
 *          that primitive must be written out in a consistent winding order"), unless the
 *          transformFeedbackPreservesProvokingVertex feature of VK_EXT_provoking_vertex is enabled, which this engine
 *          does not do; the course's GPU wrote each in the order Lesson 22's PrimitiveVertices lists (Lesson 87, Step 2).
 */
#pragma once

#include <Rasterizer/PrimitiveAssembly.hpp>
#include <Core/Result.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <string>
#include <vector>

namespace FRG::Devices
{
class Device;
} // namespace FRG::Devices

namespace FRG::Rasterizer
{


/// @brief What the device supports of transform feedback.
struct TransformFeedbackSupport final
{
    bool         extension{false};          ///< the device has VK_EXT_transform_feedback
    bool         transformFeedback{false};  ///< the feature: capture at all
    bool         geometryStreams{false};    ///< the feature: more than one stream from a geometry shader
    uint32_t     maxBuffers{0u};            ///< maxTransformFeedbackBuffers: bindings 0 to maxBuffers - 1
    VkDeviceSize maxBufferSize{0u};         ///< maxTransformFeedbackBufferSize: the largest size a binding may have
    uint32_t     maxBufferDataStride{0u};   ///< maxTransformFeedbackBufferDataStride: the largest stride, and vertexStride
    bool         queries{false};            ///< transformFeedbackQueries: VK_QUERY_TYPE_TRANSFORM_FEEDBACK_STREAM_EXT
    bool         draw{false};               ///< transformFeedbackDraw: vkCmdDrawIndirectByteCountEXT
};

/// @brief What @p physical supports; the features and limits are asked for only when it has the extension.
[[nodiscard]] TransformFeedbackSupport QueryTransformFeedback(VkPhysicalDevice physical);

/// @brief How many vertices one captured primitive of @p topology is written as: 1 for points, 2 for lines (a list or a
///        strip), 3 for triangles (a list, a strip or a fan). 0 for any other topology (adjacency, patches): this
///        engine does not capture those.
[[nodiscard]] uint32_t CapturedVerticesPerPrimitive(VkPrimitiveTopology topology) noexcept;

/// @brief The bytes a capture of a draw of @p vertexCount vertices of @p topology writes, at @p stride bytes a vertex:
///        its primitives (Lesson 22's PrimitiveCount) x the vertices each is captured as x the stride, in 64 bits. A
///        strip of 5 vertices makes 3 triangles, captured as 9 vertices: 144 bytes at a stride of 16 (Lesson 87, Step 2).
[[nodiscard]] VkDeviceSize CapturedBytes(VkPrimitiveTopology topology, uint32_t vertexCount, uint32_t stride) noexcept;

/// @brief How many whole primitives of @p topology fit in @p room bytes at @p stride bytes a vertex: the capture writes
///        those and no part of the next. 0 when @p stride is 0 or the topology is not captured. Clamped to the largest
///        uint32_t, 0xFFFFFFFF: @p room is 64 bits and the count 32, so 2^40 bytes of points at 1 byte each is
///        0xFFFFFFFF, not the 0 that cutting the quotient to 32 bits would give.
[[nodiscard]] uint32_t PrimitivesThatFit(VkPrimitiveTopology topology, VkDeviceSize room, uint32_t stride) noexcept;

/// @brief The vertex count vkCmdDrawIndirectByteCountEXT draws, as the specification gives it:
///        `floor(max(0, (counterValue - counterOffset)) / vertexStride)`. 0 when @p vertexStride is 0. (Lesson 87,
///        Step 4: with a counterOffset past the counter, the course's GPU drew 9 vertices where this gives 0.)
[[nodiscard]] uint32_t ByteCountVertices(uint32_t counterValue, uint32_t counterOffset, uint32_t vertexStride) noexcept;

/**
 * @brief   What is wrong with binding @p bufferSize bytes made with @p usage at capture binding @p binding, from
 *          @p offset, @p size bytes (VK_WHOLE_SIZE: to the end); empty when nothing. Each problem ends with the VUID
 *          the layer gives it (Lesson 87, Step 6), all of vkCmdBindTransformFeedbackBuffersEXT, except a size above the
 *          buffer's, which ends pSizes-02362, a VUID the 1.4.357 registry does not have (layer 1.4.357 reports
 *          that binding as pOffsets-02363):
 *          * the binding not below @p support's maxBuffers (firstBinding-02356; the layer adds 02357, for the first
 *            binding plus the count, which for one binding is the same rule, so the engine reports one);
 *          * the usage without VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT (pBuffers-02360);
 *          * an offset that is not a multiple of 4 (pOffsets-02359);
 *          * an offset not below the buffer's size (pOffsets-02358);
 *          * a size, not VK_WHOLE_SIZE, above the buffer's size (pSizes-02362), or past its end from the offset
 *            (pOffsets-02363).
 */
[[nodiscard]] std::vector<std::string> ValidateCaptureBuffer(const TransformFeedbackSupport& support, uint32_t binding,
                                                             VkBufferUsageFlags usage, VkDeviceSize bufferSize,
                                                             VkDeviceSize offset, VkDeviceSize size);

/// @brief The extension's commands, from the device: a device made without it has none of them.
class TransformFeedback final
{
public:
    /// @return FeatureUnsupported when the device was made without VK_EXT_transform_feedback.
    [[nodiscard]] static Core::Result<TransformFeedback> Load(const Devices::Device& device);

    /// @brief Records @p buffer, from @p offset, @p size bytes, as capture binding @p binding. Outside a capture.
    void Bind(VkCommandBuffer cmd, uint32_t binding, VkBuffer buffer, VkDeviceSize offset,
              VkDeviceSize size = VK_WHOLE_SIZE) const;
    /// @brief Records the start of a capture, inside a rendering. With @p resumeFrom, binding 0 continues where the
    ///        capture that wrote that counter, at @p resumeOffset, ended; without it, binding 0 starts at its offset.
    void Begin(VkCommandBuffer cmd, VkBuffer resumeFrom = VK_NULL_HANDLE, VkDeviceSize resumeOffset = 0u) const;
    /// @brief Records the end of the capture; with @p counter, binding 0's byte count is written there, at @p counterOffset.
    void End(VkCommandBuffer cmd, VkBuffer counter = VK_NULL_HANDLE, VkDeviceSize counterOffset = 0u) const;
    /// @brief Records a query of @p stream's primitives written and needed, around draws inside a capture.
    void BeginQuery(VkCommandBuffer cmd, VkQueryPool pool, uint32_t query, uint32_t stream = 0u) const;
    void EndQuery(VkCommandBuffer cmd, VkQueryPool pool, uint32_t query, uint32_t stream = 0u) const;
    /// @brief Records one instance of a draw whose vertex count is ByteCountVertices of the counter at @p counterOffset
    ///        of @p counter, @p bytesBefore and @p vertexStride: a capture drawn again with no CPU read. The counter's
    ///        buffer needs VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT too (VUID-vkCmdDrawIndirectByteCountEXT-counterBuffer-02290).
    void DrawByteCount(VkCommandBuffer cmd, VkBuffer counter, VkDeviceSize counterOffset, uint32_t vertexStride,
                       uint32_t bytesBefore = 0u) const;

private:
    PFN_vkCmdBindTransformFeedbackBuffersEXT bind_{nullptr};
    PFN_vkCmdBeginTransformFeedbackEXT begin_{nullptr};
    PFN_vkCmdEndTransformFeedbackEXT end_{nullptr};
    PFN_vkCmdBeginQueryIndexedEXT beginQuery_{nullptr};
    PFN_vkCmdEndQueryIndexedEXT endQuery_{nullptr};
    PFN_vkCmdDrawIndirectByteCountEXT drawByteCount_{nullptr};
};

/**
 * @brief   Records, outside any rendering, the barrier after a capture: its writes and its counter's, from the
 *          TRANSFORM_FEEDBACK stage, made visible to what reads them next: a vertex input (VERTEX_ATTRIBUTE_READ), a
 *          counter read by a draw by byte count (INDIRECT_COMMAND_READ at DRAW_INDIRECT, the read of an indirect
 *          drawing command) or by a capture resumed from it (TRANSFORM_FEEDBACK_COUNTER_READ, "read when
 *          vkCmdBeginTransformFeedbackEXT executes"), another capture's writes, and the host. The specification asks for
 *          one between an end that writes a counter and a begin that reads it; the course's GPU did without, and
 *          layer 1.4.357 (synchronization validation on, in a program whose messenger returns VK_FALSE) said nothing
 *          there, nor about the draw by byte count's barrier (Lesson 87, Step 4).
 */
void RecordCaptureBarrier(VkCommandBuffer cmd);

} // namespace FRG::Rasterizer