# Lesson 11: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 11. Each wrong version is one text change to the answer's MemoryAllocator.cpp, the
# same mistake as the mutation of that name in renders/mutations.py where there is one.
A = 'answer:src/GpuMemory/MemoryAllocator.cpp'   # every wrong version changes the lesson's own answer (C8)

NOT_CODE = {
    'cd frg': 'commands for the terminal (Windows)',
}

VARIANTS = [
    # Step 9, By hand 1 and 2
    ('largest_is_last', A, '        largest = std::max(largest, range.size);', '        largest = range.size;'),
    ('ctor_always_range', A, '    if (blockSize > 0u)\n        ranges_.push_back({0u, blockSize});',
     '    ranges_.push_back({0u, blockSize});'),
    # Step 10, By hand 1 to 3
    ('size_before_align', A, '        if (padding > range.size || size > range.size - padding)', '        if (size > range.size)'),
    ('one_sum', A, '        if (padding > range.size || size > range.size - padding)', '        if (padding + size > range.size)'),
    ('zero_range_kept', A,
     '            ranges_.erase(ranges_.begin() + static_cast<std::ptrdiff_t>(i));   // used exactly: no range left',
     '            range.offset = start + size;\n            range.size = 0u;'),
    # Step 10, Also required: the rest put at the end of the list (mutations.py's mistake of that name)
    ('rest_at_end', A,
     '                ranges_.insert(ranges_.begin() + static_cast<std::ptrdiff_t>(i) + 1, Range{start + size, after});',
     '                ranges_.push_back(Range{start + size, after});'),
    # Step 11, By hand 1 and 2
    ('merge_after_only', A,
     '    if (i > 0 && ranges_[i - 1].offset + ranges_[i - 1].size == ranges_[i].offset)\n    {\n'
     '        ranges_[i - 1].size += ranges_[i].size;\n'
     '        ranges_.erase(ranges_.begin() + static_cast<std::ptrdiff_t>(i));\n    }\n', ''),
    ('merge_untouching', A,
     '    if (i + 1 < ranges_.size() && ranges_[i].offset + ranges_[i].size == ranges_[i + 1].offset)\n    {\n'
     '        ranges_[i].size += ranges_[i + 1].size;\n'
     '        ranges_.erase(ranges_.begin() + static_cast<std::ptrdiff_t>(i) + 1);\n    }\n'
     '    // The range before: if it ends exactly where this one starts, this one joins it.\n'
     '    if (i > 0 && ranges_[i - 1].offset + ranges_[i - 1].size == ranges_[i].offset)',
     '    if (i + 1 < ranges_.size())\n    {\n'
     '        ranges_[i].size += ranges_[i + 1].size;\n'
     '        ranges_.erase(ranges_.begin() + static_cast<std::ptrdiff_t>(i) + 1);\n    }\n'
     '    if (i > 0)'),
    # Step 12, By hand 1
    ('clear_all_flags', A,
     '        desc_.allocateFlags &= ~static_cast<VkMemoryAllocateFlags>(VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT);',
     '        desc_.allocateFlags = 0u;'),
    # Step 13, By hand 1 and 2
    ('destructor_frees_nothing', A, '    if (!device_)\n        return;                                                 // moved from: it owns nothing',
     '    return;'),
    ('assign_no_self_check', A, '    if (this != &other)\n    {\n        MemoryAllocator old(std::move(*this));',
     '    {\n        MemoryAllocator old(std::move(*this));'),
    # Step 14, By hand 2 and 3
    ('block_type_unset', A, '    block.memoryTypeIndex = *typeIndex;\n', ''),
    ('live_not_counted', A, '        ++block.liveCount;\n', ''),
    # Step 14, Also required: the mapped pointer without the offset (mutations.py's mistake of that name)
    ('mapped_without_offset', A,
     '        allocation.mapped = block.mapped ? static_cast<char*>(block.mapped) + *offset : nullptr;',
     '        allocation.mapped = block.mapped;'),
    # Step 15, By hand 1
    ('trim_erases', A,
     '        block = Block{};                                        // an empty slot: the other blocks keep their indices\n    }\n}',
     '        block = Block{};\n    }\n'
     '    blocks_.erase(std::remove_if(blocks_.begin(), blocks_.end(), [](const Block& x) { return !x.memory; }), blocks_.end());\n}'),
]

COMPILES = [
    # Step 14's last nudge: two const char* cannot be added
    ('char_plus_char_refused', 'const char* f(const char* u) { return "no memory type suits " + u; }\n', 'error',
     'cannot add two pointers'),
    # Step 14's nudge: standard C++ does no arithmetic on a void*; MSVC 19.51 refuses it (error C2036), as the page says
    ('void_pointer_refused', 'void* f(void* p) { return p + 64; }\n', 'error', "error C2036: 'void *': unknown size"),
    # Step 14's nudge: a lambda returning std::nullopt on one path and an Allocation on another needs its return type
    ('lambda_without_return_type', '#include <optional>\nstruct A { int x; };\n'
     'auto f(bool b) { auto carve = [&]() { if (b) return std::nullopt; return A{1}; }; return carve(); }\n', 'error',
     'all return expressions must deduce to the same type'),
]
