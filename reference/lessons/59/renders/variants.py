# Lesson 59: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl says.
# Read by frgtools/traces.py 59. Each wrong version is one change to one of the lesson's answer files (answer/src),
# which are linked before the reference engine, so the answer's definitions are the ones that run.
Q = 'answer:src/Devices/Queues.cpp'
CMD = 'answer:src/Commands/Command.cpp'
SY = 'answer:src/Sync/Sync.cpp'
DEV = 'answer:src/Devices/Device.cpp'
DFS = 'answer:src/Devices/DeviceFeatureSet.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 11
    ('compute_one_pass', Q,
     '    for (const QueueFamily& family : families)                                  // queues of its own, beside the frame\'s\n'
     '        if ((family.flags & VK_QUEUE_COMPUTE_BIT) && !(family.flags & VK_QUEUE_GRAPHICS_BIT))\n'
     '            return family.index;\n', ''),
    ('transfer_compute_alone', Q,
     'if ((family.flags & VK_QUEUE_TRANSFER_BIT) && !(family.flags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)))',
     'if ((family.flags & VK_QUEUE_TRANSFER_BIT) && !(family.flags & VK_QUEUE_GRAPHICS_BIT))'),
    ('graphics_no_present', Q, 'if ((family.flags & VK_QUEUE_GRAPHICS_BIT) && family.supportsPresent)',
     'if (family.flags & VK_QUEUE_GRAPHICS_BIT)'),
    ('graphics_or_present', Q, 'if ((family.flags & VK_QUEUE_GRAPHICS_BIT) && family.supportsPresent)',
     'if ((family.flags & VK_QUEUE_GRAPHICS_BIT) || family.supportsPresent)'),
    ('compute_none_is_zero', Q,
     '        if (family.flags & VK_QUEUE_COMPUTE_BIT)\n            return family.index;\n    return std::nullopt;',
     '        if (family.flags & VK_QUEUE_COMPUTE_BIT)\n            return family.index;\n    return 0u;'),
    ('transfer_bit_only', Q, 'if (family.flags & (VK_QUEUE_TRANSFER_BIT | VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT))',
     'if (family.flags & VK_QUEUE_TRANSFER_BIT)'),
    # Step 12
    ('pool_family_lost', CMD,
     '    info.flags = desc.flags;\n    info.queueFamilyIndex = desc.queueFamily;\n    return info;',
     '    info.flags = desc.flags;\n    return info;'),
    ('pool_chain_lost', CMD,
     '    info.pNext = LinkExtensionStructs(desc.extensionStructs);\n    info.flags = desc.flags;\n'
     '    info.queueFamilyIndex = desc.queueFamily;\n    return info;',
     '    info.flags = desc.flags;\n    info.queueFamilyIndex = desc.queueFamily;\n    return info;'),
    ('inheritance_lost', CMD, '    info.pInheritanceInfo = inheritance;                                // null for a primary buffer\n', ''),
    ('yours_lost', SY, '        typeStorage.pNext = info.pNext;\n', ''),
    ('binary_chains_type', SY,
     '        info.pNext = &typeStorage;\n    }\n    return info;',
     '        info.pNext = &typeStorage;\n    }\n    else\n    {\n        typeStorage.pNext = info.pNext;\n'
     '        info.pNext = &typeStorage;\n    }\n    return info;'),
    # Step 13
    ('pool_create_flags_lost', CMD,
     '    const VkCommandPoolCreateInfo info = MakeCommandPoolCreateInfo(desc);   // was filled here: now Step 12\'s, and tested\n',
     '    VkCommandPoolCreateInfo info = MakeCommandPoolCreateInfo(desc);\n    info.flags = 0u;\n'),
    ('fence_create_signalled_lost', SY,
     '    const VkFenceCreateInfo info = MakeFenceCreateInfo(desc);           // was filled here: now Step 12\'s, and tested\n',
     '    VkFenceCreateInfo info = MakeFenceCreateInfo(desc);\n    info.flags = 0u;\n'),
    # Step 14
    ('resettable_cannot_clear', CMD,
     '    if (on)\n        flags |= bit;\n    else\n        flags &= ~VkCommandPoolCreateFlags(bit);',
     '    if (on)\n        flags |= bit;'),
    ('addflags_replaces', CMD, '    desc_.flags |= flags;\n', '    desc_.flags = flags;\n'),
    ('build_default', CMD, '    return CommandPool::Create(device, desc_);', '    return CommandPool::Create(device, CommandPoolDesc{});'),
    # Step 15
    ('no_completion', CMD,
     '            return from == RecordingState::Recording || from == RecordingState::Pending;\n',
     '            return from == RecordingState::Recording;\n'),
    ('reset_anything', CMD, '            return from != RecordingState::Pending;\n', '            return true;\n'),
    # Step 16
    ('reset_while_pending', CMD,
     '    if (!IsLegalTransition(state_, RecordingState::Initial))\n        return Error(ErrorCode::InvalidArgument, "Reset on a pending',
     '    if (false)\n        return Error(ErrorCode::InvalidArgument, "Reset on a pending'),
    ('complete_always_executable', CMD, '? RecordingState::Invalid : RecordingState::Executable;',
     '? RecordingState::Executable : RecordingState::Executable;'),
    ('complete_always_invalid', CMD, '? RecordingState::Invalid : RecordingState::Executable;',
     '? RecordingState::Invalid : RecordingState::Invalid;'),
    ('usage_not_kept', CMD, '    usage_ = usage;                                                     // MarkComplete needs ONE_TIME_SUBMIT\n', ''),
    ('reset_keeps_state', CMD,
     '    FRG_CHECK(vkResetCommandBuffer(handle_, flags));\n    state_ = RecordingState::Initial;',
     '    FRG_CHECK(vkResetCommandBuffer(handle_, flags));'),
    ('invalid_needs_no_reset', CMD,
     'const bool needsReset = state_ == RecordingState::Executable || state_ == RecordingState::Invalid;',
     'const bool needsReset = state_ == RecordingState::Executable;'),
    ('submitted_from_anything', CMD, '    if (legal)\n        state_ = RecordingState::Pending;', '    state_ = RecordingState::Pending;'),
    ('submitted_no_assert', CMD, '    FRG_ASSERT(legal, "MarkSubmitted on a command buffer that was not executable");\n', ''),
    # Step 17
    ('initial_lost', SY,
     '    desc.initialValue = initialValue;\n    VkSemaphoreTypeCreateInfo type{};\n', '    VkSemaphoreTypeCreateInfo type{};\n'),
    ('signal_no_call', SY, '    FRG_CHECK(vkSignalSemaphore(device_, &info));\n    return {};', '    return {};'),
    ('timeout_logged', SY,
     '    if (result == VK_TIMEOUT)                                           // not there yet: not logged\n'
     '        return Error(ErrorCode::Timeout, "the timeline did not reach " + std::to_string(value) + " in time", result);\n',
     '    if (result == VK_TIMEOUT)\n    {\n'
     '        Error timeout(ErrorCode::Timeout, "the timeline did not reach " + std::to_string(value) + " in time", result);\n'
     '        LogError() << LogCategory() << timeout << End();\n        return timeout;\n    }\n'),
    ('settimeline_value_lost', SY, '    desc_.timeline = true;\n    desc_.initialValue = initialValue;\n    return *this;',
     '    desc_.timeline = true;\n    return *this;'),
    # Step 18
    ('signal_value_lost', SY, '    desc_.signals.push_back(SemaphoreAt(semaphore, stages, value));',
     '    desc_.signals.push_back(SemaphoreAt(semaphore, stages, 0u));'),
    ('wait_twice', SY, '        if (wait.semaphore == semaphore)\n', '        if (false)\n'),
    ('waits_not_counted', SY, '    info.waitSemaphoreInfoCount = static_cast<uint32_t>(desc.waits.size());',
     '    info.waitSemaphoreInfoCount = 0u;'),
    ('submit_not_logged', SY,
     '    if (!sent)\n        LogError() << LogCategory() << sent.GetError() << End();       // a lost device shows here first\n', ''),
    ('submit_cb_not_added', SY, '    desc_.commandBuffers.push_back(info);\n', ''),
    # Step 19
    ('separate_graphics_not_skipped', Q,
     'if (family.index != graphicsFamily && (family.flags & VK_QUEUE_COMPUTE_BIT) && !(family.flags & VK_QUEUE_GRAPHICS_BIT))',
     'if ((family.flags & VK_QUEUE_COMPUTE_BIT) && !(family.flags & VK_QUEUE_GRAPHICS_BIT))'),
    ('separate_no_preference', Q,
     '    for (const QueueFamily& family : families)                                  // compute alone, and not the device\'s own\n'
     '        if (family.index != graphicsFamily && (family.flags & VK_QUEUE_COMPUTE_BIT) && !(family.flags & VK_QUEUE_GRAPHICS_BIT))\n'
     '            return family.index;\n', ''),
    ('separate_fallback_takes_graphics', Q,
     '        if (family.index != graphicsFamily && (family.flags & VK_QUEUE_COMPUTE_BIT))\n',
     '        if (family.flags & VK_QUEUE_COMPUTE_BIT)\n'),
    ('separate_none_is_graphics', Q, '    return std::nullopt;                                                        // one queue it is',
     '    return graphicsFamily;'),
    ('infos_no_second', DEV, '    if (computeFamily && *computeFamily != desc.queueFamilyIndex)   // each family once (02802)',
     '    if (false)'),
    ('infos_graphics_twice', DEV, '    if (computeFamily && *computeFamily != desc.queueFamilyIndex)   // each family once (02802)',
     '    if (computeFamily)'),
    # Step 20
    ('hasasync_always', DEV, 'bool Device::HasAsyncComputeQueue() const noexcept\n{\n    return computeQueue_.Handle() != VK_NULL_HANDLE;',
     'bool Device::HasAsyncComputeQueue() const noexcept\n{\n    return true;'),
    ('computequeue_own', DEV, '    return computeQueue_.Handle() != VK_NULL_HANDLE ? computeQueue_ : graphicsQueue_;',
     '    return computeQueue_;'),
    ('log_always_compute', DEV, '(computeFamily ? ", compute queue family " + std::to_string(*computeFamily) : std::string())',
     '(", compute queue family " + std::to_string(computeFamily.value_or(desc.queueFamilyIndex)))'),
    ('applyto_drops', DFS, '.SetComputeRequired(compute_).SetAsyncCompute(asyncCompute_);', '.SetComputeRequired(compute_);'),
]

VK = '#include <vulkan/vulkan.h>\n'
COMPILES = [
    # Step 14: clearing one bit. With parentheses, a cast; with braces, a narrowing conversion, which braces refuse
    ('clear_with_parentheses', VK + 'void f(VkCommandPoolCreateFlags& flags, VkCommandPoolCreateFlagBits bit) '
     '{ flags &= ~VkCommandPoolCreateFlags(bit); }\n', 'ok', ''),
    ('clear_with_braces', VK + 'void f(VkCommandPoolCreateFlags& flags, VkCommandPoolCreateFlagBits bit) '
     '{ flags &= ~VkCommandPoolCreateFlags{bit}; }\n', 'error', 'error C2397'),
    # the page's example: the same with VkQueueFlags
    ('queue_clear_with_parentheses', VK + 'void f(VkQueueFlags& mask, VkQueueFlagBits one) { mask &= ~VkQueueFlags(one); }\n',
     'ok', ''),
    ('queue_clear_with_braces', VK + 'void f(VkQueueFlags& mask, VkQueueFlagBits one) { mask &= ~VkQueueFlags{one}; }\n',
     'error', 'error C2397'),
    # Step 15: a switch over every value of an enum class, with no return after it: cl at /W3 says nothing
    ('switch_no_return', 'enum class S { A, B };\nbool f(S s)\n{\n    switch (s)\n    {\n        case S::A: return true;\n'
     '        case S::B: return false;\n    }\n}\n', 'ok', ''),
]
