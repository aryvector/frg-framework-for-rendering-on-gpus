# Lesson 81: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl says.
# Read by frgtools/traces.py 81. Each wrong version is one change to the answer's Queries.cpp.
A = 'answer:src/Profiling/Queries.cpp'
INDEX = '    return StatisticsCount(flags & (statistic - 1u));'
AVAIL = '        if (at[values_] != 0u) results[q] = std::vector<uint64_t>(at, at + values_);'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 7, By hand
    ('bit_itself', A, INDEX, '    return StatisticsCount(flags & ((statistic << 1u) - 1u));'),
    ('absent_not_refused', A, '    if ((flags & statistic) == 0u) return std::nullopt;\n', ''),
    # Step 8, By hand
    ('values_1', A, '    out.values_ = StatisticsCount(statistics);', '    out.values_ = 1u;'),
    # Step 9
    ('no_answer_hides', A, '    if (!samples) return true;', '    if (!samples) return false;'),
    ('strict', A, '    return *samples >= threshold;', '    return *samples > threshold;'),
    # Step 10
    ('not_ready_error', A, '    if (r != VK_SUCCESS && r != VK_NOT_READY) return', '    if (r != VK_SUCCESS) return'),
    ('one_too_many', A, '    std::vector<std::optional<std::vector<uint64_t>>> results(count_);',
     '    std::vector<std::optional<std::vector<uint64_t>>> results(count_ + 1u);'),
    ('precise_passed', A, '    const bool exact = precise && type_ == VK_QUERY_TYPE_OCCLUSION;', '    const bool exact = precise;'),
    ('avail_ignored', A, AVAIL, '        results[q] = std::vector<uint64_t>(at, at + values_);'),
    # Step 11
    ('stride_no_avail', A, '    return VkDeviceSize(values_ + 1u) * sizeof(uint64_t);', '    return VkDeviceSize(values_) * sizeof(uint64_t);'),
    ('align_4', A, '    const bool aligned = offset % 8u == 0u;', '    const bool aligned = offset % 4u == 0u;'),
    ('none_let_through', A, '    const bool inPool = firstQuery < count_ && n >= 1u && n <= count_ - firstQuery;',
     '    const bool inPool = firstQuery < count_ && n <= count_ - firstQuery;'),
    ('fit_sum', A, '    const bool fits = offset <= buffer.Size() && bytes <= buffer.Size() - offset;',
     '    const bool fits = offset + bytes <= buffer.Size();'),
]

COMPILES = [
    # Step 7, Also required: a definition without its declaration's noexcept
    ('noexcept_dropped', '#include <cstdint>\nuint32_t F(uint32_t x) noexcept;\nuint32_t F(uint32_t x) { return x; }\n'
     'int main() { return int(F(1u)); }\n', 'error', "error C2382: 'F': redefinition; different exception specifications"),
    # Step 9, Also required: the default argument given again in the definition
    ('default_twice', '#include <cstdint>\nbool G(uint64_t s, uint64_t t = 1u) noexcept;\n'
     'bool G(uint64_t s, uint64_t t = 1u) noexcept { return s >= t; }\nint main() { return G(1u) ? 0 : 1; }\n', 'error',
     "error C2572: 'G': redefinition of default argument: parameter 1"),
]
