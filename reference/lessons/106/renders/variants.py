# Lesson 106: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl says.
# Read by frgtools/traces.py 106. Each wrong version is one change to the answer's SceneUpdate.cpp. Wrong versions that
# shift by 32 show what this build (MSVC 19.51, x64) did with a shift C++ leaves undefined.
A = 'answer:src/GpuDriven/SceneUpdate.cpp'
MASK = '    staleSlots_[object] = framesInFlight_ == 32u ? ~0u : (1u << framesInFlight_) - 1u;'
STALE = '    return object < objectCount_ && slot < framesInFlight_ && ((staleSlots_[object] >> slot) & 1u) != 0u;'
PAIR = '            if (from - a.offset < a.size && from - b.offset < b.size)'
PAST = '        if (r.size > bufferSize || r.offset > bufferSize - r.size)   // offset + size > bufferSize, without the sum: it can wrap'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 7
    ('no_32_case', A, MASK, '    staleSlots_[object] = (1u << framesInFlight_) - 1u;'),
    ('stale_slot_unchecked', A, STALE, '    return object < objectCount_ && ((staleSlots_[object] >> slot) & 1u) != 0u;'),
    ('mark_flips', A, MASK, '    staleSlots_[object] ^= framesInFlight_ == 32u ? ~0u : (1u << framesInFlight_) - 1u;'),
    ('mark_skipped_while_stale', A, '    if (object >= objectCount_) return false;\n',
     '    if (object >= objectCount_) return false;\n    if (staleSlots_[object] != 0u) return true;\n'),
    # Step 8
    ('grow_by_one', A,
     "            ranges.back().size = (VkDeviceSize(o) + 1u) * objectSize - ranges.back().offset;   // to this object's end",
     "            ranges.back().size += objectSize;   // to this object's end"),
    ('clears_every', A, '        staleSlots_[o] &= ~(1u << slot);', '        staleSlots_[o] = 0u;'),
    ('take_slot_unchecked', A, '    if (slot >= framesInFlight_) return ranges;\n', ''),
    # Step 9
    ('second_not_asked', A, PAIR, '            if (from - a.offset < a.size)'),
    ('end_wraps', A, PAST, '        if (r.offset + r.size > bufferSize)'),
    ('carry_dropped', A, "    return std::to_string(1844674407370955161u + sum / 10u + last / 10u) + char('0' + last % 10u);",
     "    return std::to_string(1844674407370955161u + sum / 10u) + std::to_string(last);"),
    ('touching', A, PAIR, '            if (from - a.offset <= a.size && from - b.offset <= b.size)'),
]

COMPILES = []
