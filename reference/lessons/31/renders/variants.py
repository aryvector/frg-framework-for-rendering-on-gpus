# Lesson 31: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl (MSVC
# 19.51, TestEngine.bat's flags) says about the lines the page says it refuses. Read by frgtools/traces.py 31.
# Each wrong version is one change to the lesson's answer (C8); most are mutations.py's mistakes, made in the answer.
A = 'answer:src/Descriptors/DescriptorSetLayout.cpp'

NOT_CODE = {
    '#version 450': "GLSL, not C++: the tests' sample.comp, as frg/tests/RawCompute.hpp quotes it above its SPIR-V "
                    "(lines 49-54); make.py's runs of it are renders/make.out",
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 10
    ('highest_skips_count0', A,
     '        highest = std::max(highest, b.binding);',
     '        if (b.count != 0u) highest = std::max(highest, b.binding);'),
    ('count0_declared', A,
     'if (found == layout.end() || found->count == 0u)',
     'if (found == layout.end())'),
    ('room_any_binding', A,
     'end - found->count <= roomAfter(w.binding)',
     'roomAfter(w.binding) != 0u'),
    ('end_in_32_bits', A,
     'const uint64_t end = first + w.count;',
     'const uint64_t end = uint32_t(w.arrayElement + w.count);'),
    ('overlap_no_break', A,
     'the second write wins");\n                break;\n',
     'the second write wins");\n'),
    ('overlap_by_binding', A,
     'if (first < otherEnd && otherFirst < end)',
     'if (first < otherEnd || otherFirst < end)'),
    ('walk_unsorted', A,
     '        std::sort(ranges.begin(), ranges.end());\n',
     ''),
    ('walk_uncapped', A,
     'missing += std::min<uint64_t>(rangeFirst, b.count) - covered;',
     'missing += rangeFirst - covered;'),
    ('walk_partially_bound', A,
     '(b.flags & VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT) != 0u || ',
     ''),
    # Step 11
    ('first_after_copy', A,
     '    writes_.push_back(PendingWrite{binding, type, firstElement, static_cast<uint32_t>(buffers.size()), Kind::Buffer,\n'
     '                                   bufferInfos_.size()});\n'
     '    bufferInfos_.insert(bufferInfos_.end(), buffers.begin(), buffers.end());\n',
     '    bufferInfos_.insert(bufferInfos_.end(), buffers.begin(), buffers.end());\n'
     '    writes_.push_back(PendingWrite{binding, type, firstElement, static_cast<uint32_t>(buffers.size()), Kind::Buffer,\n'
     '                                   bufferInfos_.size()});\n'),
    ('images_count_1', A,
     'static_cast<uint32_t>(images.size()), Kind::Image',
     '1u, Kind::Image'),
    ('buffer_ignores_first', A,
     'write.pBufferInfo = bufferInfos_.data() + w.first;',
     'write.pBufferInfo = bufferInfos_.data();'),
    ('texel_ignores_first', A,
     'write.pTexelBufferView = texelViews_.data() + w.first;',
     'write.pTexelBufferView = texelViews_.data();'),
    ('one_structure', A,
     'structureWrites_[nextStructure++]',
     'structureWrites_[nextStructure]'),
    # Step 12
    ('planned_swapped', A,
     'PlannedWrite{w.binding, w.type, w.count, w.arrayElement}',
     'PlannedWrite{w.binding, w.type, w.arrayElement, w.count}'),
    ('reset_keeps_writes', A,
     '    writes_.clear();\n',
     ''),
    # Step 13
    ('update_first_only', A,
     'static_cast<uint32_t>(writes.size()), writes.data(), 0u, nullptr',
     'writes.empty() ? 0u : 1u, writes.data(), 0u, nullptr'),
]

H = '#include <Descriptors/DescriptorSetLayout.hpp>\nusing namespace FRG::Descriptors;\n'
COMPILES = [
    # Step 11: MakeWrites on a temporary writer is deleted
    ('temporary_writer', H + 'void f(VkDescriptorSet set) { auto writes = DescriptorWriter().MakeWrites(set); (void)writes; }\n',
     'error', 'error C2280'),
    # Step 11: a chain that ends in MakeWrites compiles: WriteBuffer returns a reference
    ('chain_compiles', H + 'void f(VkDescriptorSet set, VkBuffer b) {\n'
     '    auto writes = DescriptorWriter().WriteBuffer(0u, b, 0u, 64u).MakeWrites(set); (void)writes; }\n',
     'ok', ''),
    # Step 11: the image info in WriteImage's order, view before sampler
    ('info_in_call_order', '#include <vulkan/vulkan.h>\n'
     'VkDescriptorImageInfo f(VkImageView view, VkSampler sampler, VkImageLayout layout) { return VkDescriptorImageInfo{view, sampler, layout}; }\n',
     'error', 'error C2440'),
    # Step 11: a span's size, a size_t, in braces where a uint32_t is wanted
    ('narrowing', '#include <cstdint>\n#include <span>\nstruct P { uint32_t binding; uint32_t count; };\n'
     'P f(std::span<const int> s) { return P{0u, s.size()}; }\n',
     'error', 'error C2397'),
]
