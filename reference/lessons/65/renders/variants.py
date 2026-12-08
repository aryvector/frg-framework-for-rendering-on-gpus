# Lesson 65: the page blocks that are not run, and the wrong versions its By-hand answers and further notes describe.
# Read by frgtools/traces.py 65. Each wrong version is one change to the answer's RenderGraph.cpp.
A = 'answer:src/FrameGraph/RenderGraph.cpp'
EDGE = 'if (mine.resource == theirs.resource && (Writes(mine.access) || Writes(theirs.access)))'
OUT_THEN_IN = '''        for (const ResourceUse& use : passes[i].uses)            // overwritten here: the value before is not needed
            if (use.access == Access::Write)
                live.erase(std::remove(live.begin(), live.end(), use.resource), live.end());
        for (const ResourceUse& use : passes[i].uses)            // read here: the value before is needed
            if (use.access != Access::Write && !isLive(use.resource))
                live.push_back(use.resource);'''
IN_THEN_OUT = '''        for (const ResourceUse& use : passes[i].uses)
            if (use.access != Access::Write && !isLive(use.resource))
                live.push_back(use.resource);
        for (const ResourceUse& use : passes[i].uses)
            if (use.access == Access::Write)
                live.erase(std::remove(live.begin(), live.end(), use.resource), live.end());'''

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8, By hand
    ('deps_their_write_only', A, EDGE, 'if (mine.resource == theirs.resource && Writes(theirs.access))'),
    ('deps_later_too', A,
     '    for (uint32_t earlier = 0; earlier < pass; ++earlier)        // only earlier passes: every edge points forward\n'
     '    {\n        bool edge = false;',
     '    for (uint32_t earlier = 0; earlier < passes.size(); ++earlier)\n'
     '    {\n        if (earlier == pass)\n            continue;\n        bool edge = false;'),
    ('deps_per_pair', A, '                    edge = true;                                 // one resource, and at least one write',
     '                    dependencies.push_back(earlier);'),
    ('deps_write_only', A, EDGE,
     'if (mine.resource == theirs.resource && (mine.access == Access::Write || theirs.access == Access::Write))'),
    # Step 9, By hand
    ('topo_first_ready', A, '        const uint32_t pass = ready.back();\n        ready.pop_back();',
     '        const uint32_t pass = ready.front();\n        ready.erase(ready.begin());'),
    ('valid_no_length', A, '    if (order.size() != passes.size())                           // every pass, once\n        return false;\n', ''),
    ('valid_no_seen', A, 'if (order[i] >= passes.size() || seen[order[i]])', 'if (order[i] >= passes.size())'),
    ('valid_skip_out_of_range', A, '        if (order[i] >= passes.size() || seen[order[i]])\n            return false;',
     '        if (order[i] >= passes.size())\n            continue;\n        if (seen[order[i]])\n            return false;'),
    # Step 10, By hand
    ('needed_in_first', A, OUT_THEN_IN, IN_THEN_OUT),
    ('needed_unneeded_changes', A,
     '        if (!need)\n            continue;                                            // not needed: it changes nothing\n'
     '        needed[i] = true;', '        needed[i] = need;'),
    ('needed_forward', A, '    for (size_t i = passes.size(); i-- > 0;)                     // from the last pass back',
     '    for (size_t i = 0; i < passes.size(); ++i)'),
    ('needed_write_only', A, '            if (Writes(use.access) && isLive(use.resource))',
     '            if (use.access == Access::Write && isLive(use.resource))'),
    # Step 11, By hand
    ('life_pass_number', A,
     '                lifetime = Lifetime{position, position};\n            else\n                lifetime->last = position;',
     '                lifetime = Lifetime{order[position], order[position]};\n            else\n                lifetime->last = order[position];'),
    ('life_largest_over_order', A,
     '    for (const PassDescription& pass : passes)\n        for (const ResourceUse& use : pass.uses)\n            largest = std::max(largest, use.resource);',
     '    for (uint32_t p : order)\n        for (const ResourceUse& use : passes[p].uses)\n            largest = std::max(largest, use.resource);'),
    # Step 12, By hand and Also required
    ('slots_by_id', A,
     '    std::stable_sort(resources.begin(), resources.end(),        // by first use; by id for a tie\n'
     '                     [&](uint32_t a, uint32_t b) { return lifetimes[a]->first < lifetimes[b]->first; });\n', ''),
    ('slots_touching', A, 'fits = fits && CanAlias(*lifetimes[r], *lifetimes[other]);',
     'fits = fits && (lifetimes[r]->last <= lifetimes[other]->first || lifetimes[other]->last <= lifetimes[r]->first);'),
    ('slots_first_only', A,
     '            for (uint32_t other : slots[slot])\n                fits = fits && CanAlias(*lifetimes[r], *lifetimes[other]);',
     '            fits = CanAlias(*lifetimes[r], *lifetimes[slots[slot][0]]);'),
    ('slots_tie_higher', A, 'return lifetimes[a]->first < lifetimes[b]->first; });',
     'return lifetimes[a]->first < lifetimes[b]->first || (lifetimes[a]->first == lifetimes[b]->first && a > b); });'),
    ('slots_sort', A, '    std::stable_sort(resources.begin(), resources.end(),', '    std::sort(resources.begin(), resources.end(),'),
]

COMPILES = []
