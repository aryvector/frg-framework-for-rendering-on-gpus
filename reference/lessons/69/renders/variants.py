# Lesson 69: the page blocks that are not run, and the wrong versions its By-hand answers and further notes describe.
# Read by frgtools/traces.py 69. Each wrong version is one change to the lesson's answer file (answer/src), which is
# linked before the reference engine, so the answer's definitions are the ones that run.
A = 'answer:src/Sync/Events.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8
    ('event_not_device_only', A,
     '    info.flags = VK_EVENT_CREATE_DEVICE_ONLY_BIT;               // commands only: never set by the host\n', ''),
    # Step 9
    ('src_access_lost', A, '    m.srcAccessMask = barrier.srcAccess;\n', ''),
    ('one_level', A, 'm.subresourceRange = {aspect, 0u, VK_REMAINING_MIP_LEVELS, 0u, VK_REMAINING_ARRAY_LAYERS};',
     'm.subresourceRange = {aspect, 0u, 1u, 0u, VK_REMAINING_ARRAY_LAYERS};'),
    ('count_lost', A, '    info.imageMemoryBarrierCount = static_cast<uint32_t>(barriers.size());\n', ''),
    ('set_nothing', A, '    vkCmdSetEvent2(commandBuffer, event.Handle(), &info);',
     '    (void)commandBuffer; (void)event; (void)info;'),
    ('wait_nothing', A, '    vkCmdWaitEvents2(commandBuffer, 1u, &handle, &info);       // the same info as the set\'s',
     '    (void)handle; (void)info;'),
    ('reset_none', A, '    vkCmdResetEvent2(commandBuffer, event.Handle(), stage);',
     '    vkCmdResetEvent2(commandBuffer, event.Handle(), VK_PIPELINE_STAGE_2_NONE); (void)stage;'),
    # Step 10
    ('wait_lowers', A, ' with another dependency info than its set\'s");\n            break;',
     ' with another dependency info than its set\'s");\n            e.set = false;\n            break;'),
    ('second_set_replaces', A,
     '            if (e.set)                                           // a set of an event already set has no effect:\n'
     '                messages.push_back("sets event " + n + " again before a reset");\n'
     '            else                                                 // the event keeps the info of the set that set it\n',
     '            if (e.set)\n                messages.push_back("sets event " + n + " again before a reset");\n'),
    ('one_state', A, 'State& e = events[step.event];', 'State& e = events[0u];'),
    ('reset_ignored', A, '        case EventCommand::Reset:\n            e.set = false;\n            break;',
     '        case EventCommand::Reset:\n            break;'),
    ('both_messages', A, '            else if (e.info != step.info)', '            if (e.info != step.info)'),
    ('end_not_by_number', A, '        for (const auto& [id, e] : events)\n',
     '        for (const auto& [id, e] : std::vector<std::pair<uint32_t, State>>(events.rbegin(), events.rend()))\n'),
    ('reverse', A,'    return messages;\n}', '    std::reverse(messages.begin(), messages.end());\n    return messages;\n}'),
    # Step 11
    ('numbers_not_positions', A, 'bool room = position[reader] > position[writer] + 1u;', 'bool room = reader > writer + 1u;'),
    ('wraps', A, 'bool room = position[reader] > position[writer] + 1u;', 'bool room = position[reader] - position[writer] > 1u;'),
    ('only_split', A, '                plan.push_back(SplitPoint{writer, reader, resource, room});',
     '                if (room) plan.push_back(SplitPoint{writer, reader, resource, room});'),
    ('swapped', A, 'plan.push_back(SplitPoint{writer, reader, resource, room});', 'plan.push_back(SplitPoint{reader, writer, resource, room});'),
    ('writers_unsorted', A,
     '        std::sort(writers.begin(), writers.end(), [&](uint32_t x, uint32_t y) { return position[x] < position[y]; });\n', ''),
    ('resources_unsorted', A, '            std::sort(shared.begin(), shared.end());\n', ''),
    ('read_read', A, '(r.access != Access::Read || w.access != Access::Read) &&', ''),
    ('between_ignored', A, '                            room = false;                        // work between touches what the event guards',
     '                            (void)0;'),
]

COMPILES = []
