# Lesson 60: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl says.
# Read by frgtools/traces.py 60. Each wrong version is one change to the lesson's answer file (answer/src), which is
# linked before the reference engine, so the answer's definitions are the ones that run.
A = 'answer:src/Commands/CommandPoolSet.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8
    ('plan_neighbours_only', A,
     'for (size_t j = i + 1; j < plan.size(); ++j)                  // every pair, once',
     'for (size_t j = i + 1; j < plan.size() && j == i + 1; ++j)'),
    ('plan_same_slot_reported', A,
     '            else if (a.frame != b.frame)                               // two slots in flight together',
     '            else'),
    ('plan_pools_not_compared', A,
     '            if (a.pool != b.pool)\n                continue;\n', ''),
    ('plan_slot_own_if', A,
     '            else if (a.frame != b.frame)                               // two slots in flight together',
     '            if (a.frame != b.frame)'),
    # Step 9
    ('create_threads_only', A,
     'for (uint32_t i = 0; i < set.Count(); ++i)', 'for (uint32_t i = 0; i < set.Threads(); ++i)'),
    ('create_resettable_left', A,
     '                                       .SetResettable(false)           // reset whole, never a buffer alone\n', ''),
    ('create_failure_skipped', A,
     '            return pool.GetError();                                    // the pools made so far go with the vector',
     '            continue;'),
    ('create_family_ignored', A,
     '                                       .SetQueueFamily(queueFamily)\n', ''),
    # Step 10
    ('reset_no_size_check', A, '    if (pools.size() != set.Count())', '    if (false)'),
    ('reset_thread0_only', A,
     'for (uint32_t thread = 0; thread < set.Threads(); ++thread)       // this frame\'s pool of every thread',
     'for (uint32_t thread = 0; thread < 1u; ++thread)'),
    ('reset_both_slots', A,
     'pools[set.IndexFor(thread, frame)].Reset(); !reset)',
     'pools[set.IndexFor(thread, frame)].Reset(); !reset || !pools[set.IndexFor(thread, frame + 1u)].Reset())'),
    ('reset_nothing', A,
     '        if (Result<void> reset = pools[set.IndexFor(thread, frame)].Reset(); !reset)\n            return reset;\n',
     '        (void)thread;\n'),
    ('reset_failure_skipped', A, '            return reset;', '            continue;'),
]

COMPILES = []
