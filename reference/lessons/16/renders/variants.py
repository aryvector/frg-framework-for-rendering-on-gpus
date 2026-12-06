# Lesson 16: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 16. Every function changed here is one this lesson's answer defines, so each wrong version is one
# text change to the answer's own file (C8), the same mistake as the mutation of that name in renders/mutations.py
# where there is one.
A = 'answer:src/GpuMemory/MemoryAllocator.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

OWNED = ('    if (!device_ || allocation.blockIndex >= blocks_.size() || !allocation.memory\n'
         '        || blocks_[allocation.blockIndex].memory != allocation.memory)\n')
FLUSH_HEAD = ('Result<void> MemoryAllocator::Flush(const Allocation& allocation, VkDeviceSize offset, VkDeviceSize size) const\n'
              '{\n')

VARIANTS = [
    # Step 9, By hand
    ('align_atom_only', A,
     'return hostVisible && !coherent ? std::max(alignment, atomSize) : alignment;',
     'return hostVisible && !coherent ? atomSize : alignment;'),
    ('align_coherent_too', A,
     'return hostVisible && !coherent ? std::max(alignment, atomSize) : alignment;',
     'return hostVisible ? std::max(alignment, atomSize) : alignment;'),
    # Step 10, By hand
    ('range_whole_first', A,
     '    if (offset >= memorySize)\n'
     '    {\n'
     '        range.size = 0u;                                        // nothing of the memory is in range: not for Vulkan\n'
     '        return range;\n'
     '    }\n'
     '    if (size == VK_WHOLE_SIZE)\n'
     '    {\n'
     '        range.size = VK_WHOLE_SIZE;                             // from there to the end of the mapping\n'
     '        return range;\n'
     '    }\n',
     '    if (size == VK_WHOLE_SIZE)\n'
     '    {\n'
     '        range.size = VK_WHOLE_SIZE;\n'
     '        return range;\n'
     '    }\n'
     '    if (offset >= memorySize)\n'
     '    {\n'
     '        range.size = 0u;\n'
     '        return range;\n'
     '    }\n'),
    ('range_round_unclamped', A,
     'roundedEnd = atom - rest > memorySize - end ? memorySize : end + (atom - rest);', 'roundedEnd = end + (atom - rest);'),
    ('range_add_atom_minus_1', A,
     '    VkDeviceSize roundedEnd = end;\n'
     '    if (const VkDeviceSize rest = end % atom; rest != 0u)\n'
     '        roundedEnd = atom - rest > memorySize - end ? memorySize : end + (atom - rest);\n',
     '    VkDeviceSize roundedEnd = (end + atom - 1u) / atom * atom;\n'
     '    if (roundedEnd > memorySize) roundedEnd = memorySize;\n'),
    ('range_sum_then_clamp', A,
     'const VkDeviceSize end = size > memorySize - offset ? memorySize : offset + size;',
     'const VkDeviceSize end = offset + size > memorySize ? memorySize : offset + size;'),
    # Step 11
    ('alloc_not_raised', A,
     '    alignment = MappedAlignment(alignment, properties, device_->Properties().limits.nonCoherentAtomSize);\n', ''),
    ('alloc_flags_not_kept', A,
     '    block.properties = properties;                              // Lesson 16: what IsCoherent reads\n', ''),
    # Step 12
    ('flush_coherent_anyway', A, '    if (bytes == 0u || coherent)\n', '    if (bytes == 0u)\n'),
    ('flush_whole_handed_on', A,
     '    const VkDeviceSize bytes = size == VK_WHOLE_SIZE ? allocation.size - offset : size;\n',
     '    const VkDeviceSize bytes = size;\n'),
    ('ownership_index_only', A, FLUSH_HEAD + OWNED, FLUSH_HEAD + '    if (!device_ || allocation.blockIndex >= blocks_.size())\n'),
    ('flush_bounds_sum', A,
     '    if (offset > allocation.size || (size != VK_WHOLE_SIZE && size > allocation.size - offset))\n',
     '    if (size != VK_WHOLE_SIZE ? offset + size > allocation.size : offset > allocation.size)\n'),
]

COMPILES = []
