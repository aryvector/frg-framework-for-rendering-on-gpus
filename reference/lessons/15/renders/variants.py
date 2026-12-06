# Lesson 15: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 15. Each wrong version is one change to one of the lesson's answer files (answer/src), which are
# linked before the reference engine, so the answer's definitions are the ones that run.
B = 'answer:src/Resources/Buffer.cpp'
D = 'answer:src/Devices/Device.cpp'
S = 'answer:src/Sync/Sync.cpp'
C = 'answer:src/Commands/Command.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 9
    ('route_sum', B, '    if (query.byteCount > query.bufferSize - query.offset)\n',
     '    if (query.offset + query.byteCount > query.bufferSize)\n'),
    ('route_host_first', B, '    if (query.offset > query.bufferSize)\n        return UploadPath::Rejected;',
     '    if (query.hostVisible)\n        return UploadPath::Direct;\n    if (query.offset > query.bufferSize)\n        return UploadPath::Rejected;'),
    ('route_empty_first', B, '    if (query.offset > query.bufferSize)\n        return UploadPath::Rejected;',
     '    if (query.byteCount == 0u)\n        return UploadPath::Direct;\n    if (query.offset > query.bufferSize)\n        return UploadPath::Rejected;'),
    ('route_strict', B, '    if (query.byteCount > query.bufferSize - query.offset)\n',
     '    if (query.byteCount >= query.bufferSize - query.offset)\n'),
    # Step 10
    ('usage_replaced', B, '    desc_.usage |= usage;', '    desc_.usage = usage;'),
    ('concurrent_one', B, '    if (desc.queueFamilies.size() >= 2u)', '    if (desc.queueFamilies.size() >= 1u)'),
    # Step 11
    ('name_empty_kept', D, '    if (name.empty() || handle == 0u)', '    if (handle == 0u)'),
    ('name_null_handle', D, '    if (name.empty() || handle == 0u)', '    if (name.empty())'),
    # Step 12
    ('timeout_is_failure', S,
     '    if (result == VK_TIMEOUT)\n        return Error(ErrorCode::Timeout, "the fence was not signalled in time", result);   // an answer: not logged\n',
     ''),
    ('signalled_ignored', S,
     '    info.flags = desc.signalled ? VkFenceCreateFlags{VK_FENCE_CREATE_SIGNALED_BIT} : VkFenceCreateFlags{0u};',
     '    info.flags = VkFenceCreateFlags{0u};'),
    # Step 13
    ('secondary_is_primary', C,
     'return AllocateBuffers(device_->Handle(), pool_.Get(), VK_COMMAND_BUFFER_LEVEL_SECONDARY, count);',
     'return AllocateBuffers(device_->Handle(), pool_.Get(), VK_COMMAND_BUFFER_LEVEL_PRIMARY, count);'),
    # Step 14
    ('move_keeps_source', B,
     '    other.allocator_ = nullptr;                                 // the source returns nothing when it is destroyed\n'
     '    other.allocation_ = {};\n    other.size_ = 0u;\n    other.usage_ = 0u;\n',
     ''),
    ('assign_keeps_old', B,
     '        buffer_.Reset();                                        // what this buffer held goes first, as in the destructor\n'
     '        if (allocator_)\n            allocator_->Free(allocation_);\n',
     ''),
    ('assign_no_self_check', B, '    if (this != &other)\n', '    if (true)\n'),
    # Step 15
    ('write_mapping_first', B,
     '    if (data.empty())\n        return {};                                              // nothing to write: fine whatever the memory (Step 9)\n'
     '    if (!allocation_.mapped)\n        return Error(ErrorCode::InvalidArgument, "this buffer is not host visible: write it with a staging copy");',
     '    if (!allocation_.mapped)\n        return Error(ErrorCode::InvalidArgument, "this buffer is not host visible: write it with a staging copy");\n'
     '    if (data.empty())\n        return {};'),
    ('host_visible_always', B, '    return allocation_.mapped != nullptr;                       // what the memory is, not what was asked for',
     '    return true;'),
    # Step 16
    ('submit_drops_fence', D, 'FRG_CHECK(vkQueueSubmit2(handle_, 1u, &submit, fence));',
     'FRG_CHECK(vkQueueSubmit2(handle_, 1u, &submit, VK_NULL_HANDLE));'),
    # Step 17
    ('staging_no_src', B, '    desc.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;', '    desc.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;'),
    # Step 18
    ('address_asked_anyway', B, '    if (!(usage_ & VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT))\n', '    if (false)\n'),
]
