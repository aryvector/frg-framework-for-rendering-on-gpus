# Lesson 98: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl says.
# Read by frgtools/traces.py 98. Each wrong version is one change to the answer's FramePlan.cpp.
A = 'answer:src/FrameGraph/FramePlan.cpp'
LIVE_OUT = ('        for (const ResourceUse& u : passes[i].uses)   // first what it overwrites: no longer needed from before it\n'
            '            if (u.access == Access::Write) needed.erase(u.resource);\n')
LIVE_IN = ('        for (const ResourceUse& u : passes[i].uses)   // then what it reads: needed from before it\n'
           '            if (u.access != Access::Write) needed.insert(u.resource);\n')
SIDE = 'std::find(sideEffectPasses.begin(), sideEffectPasses.end(), uint32_t(i)) != sideEffectPasses.end()'
CHECK_READS = ('        for (const ResourceUse& u : passes[p].uses)\n'
               '            if (u.access != Access::Write && !written.count(u.resource))\n'
               '                problems.push_back("pass \'" + passes[p].name + "\' reads resource " + std::to_string(u.resource) +\n'
               '                                   ", which no live pass before it writes");\n')
CHECK_WRITES = ('        for (const ResourceUse& u : passes[p].uses)\n'
                '            if (u.access != Access::Read) written.insert(u.resource);\n')
PAIRS = ('    for (size_t x = 0; x < n; ++x)\n'
         '        for (size_t y = x + 1; y < n; ++y)\n'
         '        {\n'
         '            if (!known[x] || !known[y] || plan.slotOf[x] != plan.slotOf[y]) continue;\n'
         '            const uint32_t from = std::max(t[x].firstPass, t[y].firstPass), to = std::min(t[x].lastPass, t[y].lastPass);\n'
         '            if (from <= to)\n'
         '                problems.push_back("resources " + std::to_string(x) + " and " + std::to_string(y) + " share slot " +\n'
         '                                   std::to_string(plan.slotOf[x]) + " and are both live in pass \'" + passes[plan.order[from]].name + "\'");\n'
         '        }\n')
HISTORY = ('    for (size_t x = 0; x < n; ++x)\n'
           '    {\n'
           '        if (!known[x] || !t[x].loadsPreviousContents) continue;\n'
           '        for (size_t y = 0; y < n; ++y)\n'
           '            if (y != x && known[y] && plan.slotOf[y] == plan.slotOf[x])\n'
           '                problems.push_back("history resource " + std::to_string(x) + " shares slot " + std::to_string(plan.slotOf[x]) +\n'
           '                                   " with resource " + std::to_string(y) + ": what it held last frame is lost");\n'
           '    }\n')

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 4 and Step 7
    ('reads_before_writes', A, LIVE_OUT + LIVE_IN, LIVE_IN + LIVE_OUT),
    ('read_only_live', A, '            if (u.access != Access::Read && needed.count(u.resource)) isLive = true;',
     '            if (needed.count(u.resource)) isLive = true;'),
    ('first_forward', A, 'for (size_t i = passes.size(); i-- > 0;)', 'for (size_t i = 0; i < passes.size(); ++i)'),
    ('side_effects_ignored', A, '        bool isLive = ' + SIDE + ';', '        bool isLive = false;'),
    ('side_reads_not_in', A, LIVE_IN, '        if (' + SIDE + ') continue;\n' + LIVE_IN),
    ('not_live_changes_set', A, '        if (!isLive) continue;\n        live[i] = true;', '        live[i] = isLive;'),
    # Step 8
    ('output_to_last_write', A,
     '        if (std::find(outputs.begin(), outputs.end(), r) != outputs.end()) t.lastPass = end;   // read after the frame\n', ''),
    ('positions_as_numbers', A, 'TargetLifetime t{lives[r]->first, lives[r]->last, bytes[r], false};',
     'TargetLifetime t{plan.order[lives[r]->first], plan.order[lives[r]->last], bytes[r], false};'),
    ('history_ignored', A,
     '        if (std::find(history.begin(), history.end(), r) != history.end()) t.loadsPreviousContents = true;\n', ''),
    ('lengths_from_lifetimes', A, '    const size_t n = bytes.size();', '    const size_t n = lives.size();'),
    # Step 9
    ('plans_lives', A,
     '        t[r] = TargetLifetime{lives[r]->first, lives[r]->last, 0u, false};\n'
     '        if (std::find(outputs.begin(), outputs.end(), uint32_t(r)) != outputs.end()) t[r].lastPass = end;\n'
     '        if (std::find(history.begin(), history.end(), uint32_t(r)) != history.end()) t[r].loadsPreviousContents = true;\n',
     '        t[r] = plan.lifetimes[r];\n'),
    ('overlap_strict', A, '            if (from <= to)', '            if (from < to)'),
    ('pass_by_number', A, 'passes[plan.order[from]].name', 'passes[from].name'),
    ('writes_before_reads', A, CHECK_READS + CHECK_WRITES, CHECK_WRITES + CHECK_READS),
    ('history_before_pairs', A, PAIRS + HISTORY, HISTORY + PAIRS),
]

COMPILES = []
