# Lesson 87: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl says.
# Read by frgtools/traces.py 87. Each wrong version is one change to the answer's TransformFeedback.cpp.
A = 'answer:src/Rasterizer/TransformFeedback.cpp'
BYTES = '    return VkDeviceSize(PrimitiveCount(topology, vertexCount)) * CapturedVerticesPerPrimitive(topology) * stride;'
FIT = '    const VkDeviceSize fit = room / primitiveBytes;'
TAIL = '(offset > bufferSize || size > bufferSize - offset))'

NOT_CODE = {
    '#version 450': 'GLSL: capture.vert, quoted whole from the comment above its SPIR-V in frg/tests/Test87Spirv.hpp, '
                    'which the tests and traces.cpp run',
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 9
    ('stride_from_size', A, '    support.maxBufferDataStride = properties.maxTransformFeedbackBufferDataStride;',
     '    support.maxBufferDataStride = uint32_t(properties.maxTransformFeedbackBufferSize);'),
    ('no_stype', A, '    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_FEATURES_EXT;\n', ''),
    # Step 10
    ('draw_vertices', A, BYTES,
     '    return CapturedVerticesPerPrimitive(topology) == 0u ? 0u : VkDeviceSize(vertexCount) * stride;'),
    ('bytes_32', A, BYTES,
     '    return VkDeviceSize(PrimitiveCount(topology, vertexCount) * CapturedVerticesPerPrimitive(topology) * stride);'),
    ('first_product_32', A, BYTES,
     '    return VkDeviceSize(PrimitiveCount(topology, vertexCount) * CapturedVerticesPerPrimitive(topology)) * stride;'),
    ('line_strip_1', A, '        case VK_PRIMITIVE_TOPOLOGY_LINE_LIST:\n        case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP: return 2u;',
     '        case VK_PRIMITIVE_TOPOLOGY_LINE_LIST: return 2u;\n        case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP: return 1u;'),
    ('fit_part', A, FIT, '    const VkDeviceSize fit = (room + primitiveBytes - 1u) / primitiveBytes;'),
    ('no_clamp', A, '    return fit > 0xFFFFFFFFu ? 0xFFFFFFFFu : uint32_t(fit);', '    return uint32_t(fit);'),
    ('no_max', A, '    if (vertexStride == 0u || counterOffset >= counterValue) return 0u;',
     '    if (vertexStride == 0u) return 0u;'),
    # Step 11
    ('first_only', A, ' (VUID-vkCmdBindTransformFeedbackBuffersEXT-firstBinding-02356)");\n',
     ' (VUID-vkCmdBindTransformFeedbackBuffersEXT-firstBinding-02356)");\n    if (!problems.empty()) return problems;\n'),
    ('offset_end_allowed', A, '    if (offset >= bufferSize)', '    if (offset > bufferSize)'),
    ('also_after_02362', A, '    else if (size != VK_WHOLE_SIZE && (offset > bufferSize',
     '    if (size != VK_WHOLE_SIZE && (offset > bufferSize'),
    ('wraps', A, TAIL, 'offset + size > bufferSize)'),
    # Step 12
    ('load_no_check', A,
     '    if (!out.bind_ || !out.begin_ || !out.end_ || !out.beginQuery_ || !out.endQuery_ || !out.drawByteCount_)',
     '    if (false)'),
    ('size_ignored', A, '    bind_(cmd, binding, 1u, &buffer, &offset, &size);',
     '    const VkDeviceSize whole = VK_WHOLE_SIZE;\n    bind_(cmd, binding, 1u, &buffer, &offset, &whole);'),
    # Step 13 (its trace's second capture)
    ('never_resumes', A, '    else begin_(cmd, 0u, 1u, &resumeFrom, &resumeOffset);',
     '    else begin_(cmd, 0u, 0u, nullptr, nullptr);'),
]

COMPILES = [
    # Step 10, Also required: a definition without the header's noexcept
    ('noexcept_dropped', 'unsigned PerPrimitive(int topology) noexcept;\n'
     'unsigned PerPrimitive(int topology) { return topology == 0 ? 1u : 3u; }\n'
     'int main() { return int(PerPrimitive(0)); }\n', 'error',
     "error C2382: 'PerPrimitive': redefinition; different exception specifications"),
]
