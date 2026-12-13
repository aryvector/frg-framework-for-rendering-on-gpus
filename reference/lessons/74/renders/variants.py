# Lesson 74: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl says.
# Read by frgtools/traces.py 74. Each wrong version is one change to the answer's Streaming.cpp.
A = 'answer:src/GpuMemory/Streaming.cpp'
WALK = '    while (level + 1u < mipLevels && std::max(baseSize >> (level + 1u), 1u) >= screenPixels) ++level;'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 7, By hand
    ('inflight_ge', A, 'return item.lastUsedFrame + framesInFlight > currentFrame;',
     'return item.lastUsedFrame + framesInFlight >= currentFrame;'),
    ('fit_strict', A, '    return bytes <= budgetBytes;', '    return bytes < budgetBytes;'),
    # Step 8, By hand
    ('room_never_checked', A, '    if (room >= neededBytes) return {true, {}};', '    (void)room;'),
    ('room_wraps', A, '    const uint64_t room = budgetBytes > used ? budgetBytes - used : 0u;',
     '    const uint64_t room = budgetBytes - used;'),
    ('short_no_overspend', A, '    const uint64_t short_ = used + neededBytes - budgetBytes;',
     '    const uint64_t short_ = neededBytes - room;'),
    ('no_never_fit', A,
     '    if (!CanEverFit(neededBytes, budgetBytes) || EvictableBytes(resident, currentFrame, framesInFlight) < short_)',
     '    if (EvictableBytes(resident, currentFrame, framesInFlight) < short_)'),
    # Step 8, further cases: 300 short and exactly 300 evictable is refused
    ('refuse_at_equal', A, 'EvictableBytes(resident, currentFrame, framesInFlight) < short_)',
     'EvictableBytes(resident, currentFrame, framesInFlight) <= short_)'),
    ('take_needed', A, '        if (freed >= short_) break;', '        if (freed >= neededBytes) break;'),
    # Step 9, By hand
    ('mip_no_floor', A, WALK,
     '    while (level + 1u < mipLevels && (baseSize >> (level + 1u)) >= screenPixels) ++level;'),
    ('mip_this_level', A, WALK,
     '    while (level < mipLevels && std::max(baseSize >> (level + 1u), 1u) >= screenPixels) ++level;'),
    # Step 10, By hand
    ('not_chained', A, '    properties.pNext = &budget;', '    (void)budget;'),
    ('heap_too_many', A, '    for (uint32_t h = 0; h < properties.memoryProperties.memoryHeapCount; ++h)',
     '    for (uint32_t h = 0; h <= properties.memoryProperties.memoryHeapCount; ++h)'),
    ('usage_as_budget', A, 'budget.heapBudget[h], budget.heapUsage[h]});', 'budget.heapUsage[h], budget.heapUsage[h]});'),
]

COMPILES = [
    # Step 7, By hand: a definition without the noexcept the header declares
    ('noexcept_left_off',
     '#include <cstdint>\nstruct Streamable { uint64_t lastUsedFrame; };\n'
     'bool InFlight(const Streamable& item, uint64_t currentFrame, uint32_t framesInFlight) noexcept;\n'
     'bool InFlight(const Streamable& item, uint64_t currentFrame, uint32_t framesInFlight)\n'
     '{\n    return item.lastUsedFrame + framesInFlight > currentFrame;\n}\n',
     'error', "error C2382: 'InFlight': redefinition; different exception specifications"),
]
