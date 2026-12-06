"""Writes Lesson 113's planted bugs, testing/113-*/planted/NN.cpp, each the subject with one change, and judge.txt's bug
lines: python3 plant.py COURSE. Each search string must occur once in the subject."""
import sys
from pathlib import Path
T = next((Path(sys.argv[1]) / 'testing').glob('113-*'))
SUBJECT = (T / 'subject' / 'QueryCopy.cpp').read_text()
BUGS = [
    ('checks dstOffset and stride against 4 even when the values are 64-bit',
     '    const VkDeviceSize align = wide ? 8u : 4u;', '    const VkDeviceSize align = 4u;'),
    ('works out the bytes a copy needs as queryCount whole strides',
     '    return copy.dstOffset + steps * copy.stride + last;', '    return copy.dstOffset + VkDeviceSize(copy.queryCount) * copy.stride;'),
    ('leaves the availability value out of the bytes of a query\'s result',
     '    const VkDeviceSize values = (flags & VK_QUERY_RESULT_WITH_AVAILABILITY_BIT) ? 2u : 1u;', '    const VkDeviceSize values = 1u;'),
    ('refuses a copy whose last query is the pool\'s last',
     '    if (uint64_t(copy.firstQuery) + copy.queryCount > copy.poolQueries)', '    if (uint64_t(copy.firstQuery) + copy.queryCount >= copy.poolQueries)'),
    ('names the offset\'s rule, 00819, for a buffer too small',
     '            "dstBuffer-00824");', '            "dstOffset-00819");'),
    ('asks for a stride that is not 0 even for one query',
     '    if (copy.queryCount > 1u && copy.stride == 0u)', '    if (copy.queryCount > 0u && copy.stride == 0u)'),
    ('does not check the buffer\'s usage',
     '    if ((copy.bufferUsage & VK_BUFFER_USAGE_TRANSFER_DST_BIT) == 0u)\n        say("the buffer was not made for VK_BUFFER_USAGE_TRANSFER_DST_BIT", "dstBuffer-00825");\n', ''),
    ('records the copy before it checks it, so a copy it refuses is recorded all the same, and one it accepts is recorded twice',
     '''    const std::vector<std::string> problems = QueryCopyProblems(copy);
    if (!problems.empty())''', '''    vkCmdCopyQueryPoolResults(cb, pool, copy.firstQuery, copy.queryCount, buffer, copy.dstOffset, copy.stride, copy.flags);
    const std::vector<std::string> problems = QueryCopyProblems(copy);
    if (!problems.empty())'''),
    ('records the copy without VK_QUERY_RESULT_64_BIT, so 64-bit results are written as 32-bit ones',
     'buffer, copy.dstOffset, copy.stride, copy.flags);\n    return {};', 'buffer, copy.dstOffset, copy.stride,\n                              copy.flags & ~VkQueryResultFlags(VK_QUERY_RESULT_64_BIT));\n    return {};'),
    ('adds up where the copy ends without checking that the sum fits in 64 bits, so a huge stride wraps round to a small end',
     '''    const VkDeviceSize steps = copy.queryCount - 1u, last = QueryResultBytes(copy.flags), most = ~VkDeviceSize(0);
    if (copy.dstOffset > most - last || (steps != 0u && copy.stride > (most - last - copy.dstOffset) / steps))
        return most;   // past the end of any buffer, rather than wrapped round to a small number
''', '''    const VkDeviceSize steps = copy.queryCount - 1u, last = QueryResultBytes(copy.flags);
'''),
    ('counts an availability value in each query\'s result whether or not the flags ask for one',
     '    const VkDeviceSize values = (flags & VK_QUERY_RESULT_WITH_AVAILABILITY_BIT) ? 2u : 1u;', '    const VkDeviceSize values = 2u;'),
    ('refuses VK_QUERY_RESULT_PARTIAL_BIT on every pool, not only on a timestamp pool',
     '    if (copy.type == VK_QUERY_TYPE_TIMESTAMP && (copy.flags & VK_QUERY_RESULT_PARTIAL_BIT))', '    if (copy.flags & VK_QUERY_RESULT_PARTIAL_BIT)'),
    ('checks the stride\'s alignment only for 64-bit values, so a 32-bit copy\'s stride goes unchecked',
     '    if (copy.dstOffset % align != 0u || copy.stride % align != 0u)', '    if (copy.dstOffset % align != 0u || (wide && copy.stride % align != 0u))'),
    ('records the copy from query 0, whatever firstQuery says',
     '    vkCmdCopyQueryPoolResults(cb, pool, copy.firstQuery, copy.queryCount, buffer,', '    vkCmdCopyQueryPoolResults(cb, pool, 0u, copy.queryCount, buffer,'),
    ('records every query from firstQuery to the pool\'s last, whatever queryCount says',
     '    vkCmdCopyQueryPoolResults(cb, pool, copy.firstQuery, copy.queryCount, buffer, copy.dstOffset, copy.stride, copy.flags);',
     '    vkCmdCopyQueryPoolResults(cb, pool, copy.firstQuery, copy.poolQueries - copy.firstQuery, buffer, copy.dstOffset,\n'
     '                              copy.stride, copy.flags);'),
]
lines = []
for k, (what, a, b) in enumerate(BUGS, 1):
    assert SUBJECT.count(a) == 1, (k, a)
    code = SUBJECT.replace(a, b)
    head = (f"// Lesson 113's planted bug {k:02d}. Read it after the judge has named it, not before: your tests are meant to find it.\n"
            f"// It {what}.\n")
    code = code.replace("// Lesson 113's subject, as it should be. MyTests.cpp must pass on this.\n", head)
    assert code.startswith(head)
    (T / 'planted' / f'{k:02d}.cpp').write_text(code)
    lines.append(f'bug: {k:02d} | {what}')
print('\n'.join(lines))
