# Lesson 41: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl says.
# Read by frgtools/traces.py 41. Each wrong version is one change to the lesson's answer,
# answer/src/Descriptors/BindlessIndex.cpp.
A = 'answer:src/Descriptors/BindlessIndex.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8
    ('ctor_no_fif', A,
     ': capacity_{capacity}, framesInFlight_{framesInFlight}, held_(capacity, false)',
     ': capacity_{capacity}, held_(capacity, false)'),
    ('inuse_ever', A, '    return inUse_;', '    return nextUnused_;'),
    ('pending_free', A, 'return static_cast<uint32_t>(pending_.size());', 'return static_cast<uint32_t>(free_.size());'),
    # Step 9
    ('acq_from1', A, 'index = nextUnused_++;', 'index = ++nextUnused_;'),
    ('acq_full_past', A,
     'return std::nullopt;                    // full: an ordinary answer the caller must handle',
     'return capacity_;'),
    ('acq_new_first', A,
     '    if (!free_.empty())                         // a reclaimed slot first: the table stays as small as it can\n'
     '    {\n        index = free_.back();\n        free_.pop_back();\n    }\n'
     '    else if (nextUnused_ < capacity_)           // then one never handed out\n'
     '    {\n        index = nextUnused_++;\n    }\n',
     '    if (nextUnused_ < capacity_)\n    {\n        index = nextUnused_++;\n    }\n'
     '    else if (!free_.empty())\n    {\n        index = free_.back();\n        free_.pop_back();\n    }\n'),
    ('acq_left_on', A, '        index = free_.back();\n        free_.pop_back();\n', '        index = free_.back();\n'),
    ('acq_no_held', A, '    held_[index] = true;\n    ++inUse_;\n', '    ++inUse_;\n'),
    # Step 10
    ('rel_no_heldcheck', A, 'if (index >= capacity_ || !held_[index])', 'if (index >= capacity_)'),
    ('rel_no_dec', A, '    held_[index] = false;\n    --inUse_;\n', '    held_[index] = false;\n'),
    ('rel_always_pending', A, 'if (frame_ >= frame_ + framesInFlight_)', 'if (false)'),
    ('rel_frame0', A, 'pending_.push_back(PendingSlot{index, frame_});', 'pending_.push_back(PendingSlot{index, 0u});'),
    # Step 11
    ('ef_count_after', A,
     '    ++frame_;                                   // the next frame starts\n'
     '    std::vector<PendingSlot> still;\n'
     '    for (const PendingSlot& slot : pending_)\n'
     '    {\n'
     '        if (frame_ >= slot.releasedOnFrame + framesInFlight_)   // every frame that could hold it has finished\n'
     '            free_.push_back(slot.index);\n'
     '        else\n'
     '            still.push_back(slot);\n'
     '    }\n'
     '    pending_.swap(still);\n',
     '    std::vector<PendingSlot> still;\n'
     '    for (const PendingSlot& slot : pending_)\n'
     '    {\n'
     '        if (frame_ >= slot.releasedOnFrame + framesInFlight_)\n'
     '            free_.push_back(slot.index);\n'
     '        else\n'
     '            still.push_back(slot);\n'
     '    }\n'
     '    pending_.swap(still);\n'
     '    ++frame_;                                   // counted after the comparison\n'),
    ('ef_gt', A,
     'if (frame_ >= slot.releasedOnFrame + framesInFlight_)',
     'if (frame_ > slot.releasedOnFrame + framesInFlight_)'),
    ('ef_lost', A, '            free_.push_back(slot.index);\n', '            ;\n'),
    ('ef_inuse', A, '            free_.push_back(slot.index);\n',
     '        {\n            free_.push_back(slot.index);\n            --inUse_;\n        }\n'),
    ('ef_erase', A,
     '    std::vector<PendingSlot> still;\n'
     '    for (const PendingSlot& slot : pending_)\n'
     '    {\n'
     '        if (frame_ >= slot.releasedOnFrame + framesInFlight_)   // every frame that could hold it has finished\n'
     '            free_.push_back(slot.index);\n'
     '        else\n'
     '            still.push_back(slot);\n'
     '    }\n'
     '    pending_.swap(still);\n',
     '    for (auto it = pending_.begin(); it != pending_.end(); ++it)   // the entry after an erased one is skipped\n'
     '        if (frame_ >= it->releasedOnFrame + framesInFlight_)\n'
     '        {\n'
     '            free_.push_back(it->index);\n'
     '            it = pending_.erase(it);\n'
     '            if (it == pending_.end()) break;\n'
     '        }\n'),
]

COMPILES = [
    # Step 8: held_ made with braces, as a member initialiser
    ('held_braces',
     '#include <cstdint>\n#include <vector>\n'
     'struct Slots {\n    std::vector<bool> held_;\n'
     '    explicit Slots(uint32_t capacity) : held_{capacity, false} {}\n};\n'
     'int main() { Slots s{4u}; return static_cast<int>(s.held_.size()); }\n',
     'error', "error C2398: Element '1': conversion from 'uint32_t' to 'bool' requires a narrowing conversion"),
]
