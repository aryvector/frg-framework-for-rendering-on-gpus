"""Lesson 11's figures. cases (Take's four outcomes) and allocate (Allocate's path) are no longer on the page since the
fourth shape (27 November): they drew the structure and order of a function's checks, which the learner now finds; Step
10's table of further cases gives Take's outcomes as inputs and outputs instead."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402


def route():
    s = Svg(760, 92, 'l11-route')
    s.box(6, 22, 140, 50, ['Steps 1 to 8', 'blocks, ranges, files'], 'purple', 11, bold_first=True)
    s.arrow(147, 47, 157, 47)
    s.box(158, 22, 140, 50, ['Steps 9 to 11', 'the free list'], 'blue', 11, bold_first=True)
    s.arrow(299, 47, 309, 47)
    s.box(310, 22, 140, 50, ['Step 12', 'what Vulkan is told'], 'blue', 11, bold_first=True)
    s.arrow(451, 47, 461, 47)
    s.box(462, 22, 140, 50, ['Steps 13 to 15', 'the allocator'], 'blue', 11, bold_first=True)
    s.arrow(603, 47, 613, 47)
    s.box(614, 22, 140, 50, ['Step 16', '23 of 23'], 'green', 11, bold_first=True)
    return s.html()


def _bar(s, x, y, w, h, total, parts, label_size=11):
    """parts: (start, size, kind, text) in bytes of a block of `total` bytes; kind 'used', 'free' or 'pad'."""
    scale = w / total
    for start, size, kind, text in parts:
        col = {'used': 'blue', 'free': 'green', 'pad': 'amber'}[kind]
        px = x + start * scale
        pw = size * scale
        s.rect(px, y, pw, h, col, rx=2)
        if text:
            s.text(px + pw / 2, y + h / 2 + 4, text, label_size, '#1A202C', 'middle')


def block():
    """One block: three allocations in it, and the free ranges between them."""
    s = Svg(760, 130, 'l11-block')
    s.text(20, 22, 'one block of device memory, 64 MiB, from one vkAllocateMemory', 13, '#2D3748', bold=True)
    _bar(s, 20, 34, 720, 40, 100, [(0, 18, 'used', 'buffer A'), (18, 10, 'free', 'free'), (28, 22, 'used', 'image B'),
                                   (50, 8, 'used', 'buffer C'), (58, 42, 'free', 'free')])
    s.text(20, 98, 'The free list (Step 2) holds only the green ranges, sorted by offset: {18, 10} and {58, 42} here.', 12, '#2D3748')
    s.text(20, 118, '(Sizes in this picture are in hundredths of the block, for drawing; the code counts bytes.)', 12, '#4A5568')
    return s.html()


def align():
    """The test's example: a free range starting at 10, a request of 64 bytes aligned to 256."""
    s = Svg(760, 174, 'l11-align')
    s.text(20, 22, 'a 300-byte block after Take(10, 1): free from 10 to 300, 290 bytes', 13, '#2D3748', bold=True)
    _bar(s, 20, 34, 720, 34, 300, [(0, 10, 'used', ''), (10, 290, 'free', '290 bytes free')])
    s.text(20, 92, 'Take(64, 256): the start must be a multiple of 256, so it moves from 10 to 256', 13, '#2D3748', bold=True)
    _bar(s, 20, 104, 720, 34, 300, [(0, 10, 'used', ''), (10, 246, 'pad', '246 bytes skipped'), (256, 44, 'free', '44')])
    s.text(20, 162, '64 bytes do not fit in the 44 left: refused. Take(44, 256) fits exactly.', 12, '#2D3748')
    return s.html()


def cases():
    """What Take does to the range it uses, in its four cases."""
    s = Svg(760, 232, 'l11-cases')
    s.text(20, 20, 'the range used, before and after; blue is the allocation', 13, '#2D3748', bold=True)
    rows = [('padding, and some left after', [(0, 20, 'pad', 'free'), (20, 40, 'used', 'taken'), (60, 40, 'free', 'free')],
             'two ranges: padding, and one after'),
            ('padding, nothing after', [(0, 30, 'pad', 'free'), (30, 70, 'used', 'taken')], 'the range shrinks to the padding'),
            ('no padding, some left after', [(0, 55, 'used', 'taken'), (55, 45, 'free', 'free')], 'the range starts later'),
            ('no padding, nothing after', [(0, 100, 'used', 'taken')], 'the range is erased')]
    for i, (name, parts, result) in enumerate(rows):
        y = 34 + i * 48
        s.text(20, y + 22, name, 12, '#2D3748')
        _bar(s, 214, y + 4, 240, 28, 100, parts)
        s.text(468, y + 22, result, 12, '#2D3748')
    return s.html()


def merge():
    """Three neighbours freed in the order a, c, b: the last one joins all three."""
    s = Svg(760, 214, 'l11-merge')
    s.text(20, 20, 'a block of 1024 bytes, three ranges of 256 taken; given back in the order a, c, b', 13, '#2D3748', bold=True)
    steps = [('taken', [(0, 25, 'used', 'a'), (25, 25, 'used', 'b'), (50, 25, 'used', 'c'), (75, 25, 'free', 'free')], '1 free range'),
             ('Give(a)', [(0, 25, 'free', 'a'), (25, 25, 'used', 'b'), (50, 25, 'used', 'c'), (75, 25, 'free', 'free')], '2: a touches no free range'),
             ('Give(c)', [(0, 25, 'free', 'a'), (25, 25, 'used', 'b'), (50, 50, 'free', 'c + the rest')], '2: c joined the one after'),
             ('Give(b)', [(0, 100, 'free', 'one range, 1024 bytes')], '1: b joined both')]
    for i, (name, parts, note) in enumerate(steps):
        y = 32 + i * 44
        s.text(20, y + 20, name, 12, '#2D3748', bold=True)
        _bar(s, 100, y + 2, 360, 28, 100, parts)
        s.text(474, y + 20, note, 12, '#2D3748')
    return s.html()


def chain():
    """What one block's vkAllocateMemory is given."""
    s = Svg(760, 90, 'l11-chain')
    s.box(10, 20, 200, 56, ['VkMemoryAllocateInfo', 'size, memory type'], 'blue', 12, bold_first=True)
    s.arrow(211, 48, 233, 48)
    s.box(234, 20, 230, 56, ['VkMemoryAllocateFlagsInfo', 'only if there are flags'], 'purple', 12, bold_first=True)
    s.arrow(465, 48, 487, 48)
    s.box(488, 20, 262, 56, ['your structures, in order', 'VkMemoryPriorityAllocateInfoEXT ...'], 'amber', 12, bold_first=True)
    return s.html()


def dangling():
    """Why flagsStorage is an argument: a structure pointing into itself breaks when copied."""
    s = Svg(760, 168, 'l11-dangling')
    s.text(20, 20, 'If the flags were a member of what MakeMemoryAllocateInfo returns:', 13, '#2D3748', bold=True)
    s.box(20, 32, 300, 50, ['the original', 'pNext -> its own flags member'], 'grey', 12)
    s.path('M180,82 C180,96 250,96 250,84')
    s.box(420, 32, 320, 50, ['a copy of it', "pNext -> the original's flags"], 'red', 12)
    s.arrow(321, 57, 418, 57)
    s.text(370, 50, 'copied', 11, '#4A5568', 'middle')
    s.text(20, 116, "A copy keeps the pointer, so it points at the original's flags, not at its own.", 12, '#742A2A')
    s.text(20, 136, 'Once the original is gone (a local of the function), that is a dangling pointer, and nothing complains.', 12, '#742A2A')
    s.text(20, 158, 'As an argument, the flags live in the caller, for as long as the caller says.', 12, '#1C4532')
    return s.html()


def allocate():
    return flow('l11-allocate', [
        ('start', ['Allocate(size, alignment, typeBits, usage)']),
        ('if', ['0 bytes asked for?'], ['a bug: an assertion,', 'then InvalidArgument'], 'red', 'exit'),
        ('if', ["no memory type suits", "the usage's preferences?"], ['NotSupported, naming', 'the usage'], 'red', 'exit'),
        ('if', ['a block of that type has room', 'once aligned?'], ['that range: return it'], 'green', 'exit'),
        ('do', ['a new block: the block size, or size if larger', '(a Warning then); its slot and its free list ready']),
        ('do', ['the memory allocated; host-visible?', 'mapped now, for good']),
        ('end', ['into the slot, an empty one or the end; then', 'the allocation at offset 0 of the new block']),
    ], note='A failed vkAllocateMemory or vkMapMemory leaves to the right as well: logged, then returned.')
